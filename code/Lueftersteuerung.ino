/*
 * Projekt: Temperaturmanagementsystem für Serverschränke (ESP32 & Joy-Pi Advanced)
 * Auftraggeber: Antlantec GmbH
 * Autoren: Goga Mikeladze, David Reich
 * Beschreibung: Kontinuierliche Temperaturüberwachung per DS18B20, Lüftersteuerung
 *               mit Hysterese, OLED-Verlaufsdiagramm mit Auto-Standby sowie
 *               optische (8x8 NeoPixel-Matrix) und akustische (Buzzer) Warnstufen.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_NeoPixel.h>

// OLED-Display Abmessungen (in Pixeln)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Pin-Definitionen am ESP32
#define ONE_WIRE_BUS 16   // DS18B20 Temperatursensor (Data)
#define FAN_PIN 14        // Lüfter-Steuerung (Digital Out)
#define MATRIX_PIN 17     // 8x8 RGB-LED-Matrix (NeoPixel Data)
#define NUM_LEDS 64       // Anzahl der LEDs auf der Matrix
#define BUZZER_PIN 13     // Aktiver Buzzer für akustischen Alarm

// Regelparameter für die Lüftersteuerung
float sollTemp = 25.0;    // Zieltemperatur in °C
float hysterese = 1.0;    // Schalthysterese (±1,0 °C -> Ein bei >= 26 °C, Aus bei <= 24 °C)

// Statusvariablen
bool fanState = false;    // Aktueller Zustand des Lüfters (true = AN, false = AUS)
bool blinkState = false;  // Hilfsvariable für das Blinken bei kritischer Temperatur

// Initialisierung der Hardware-Objekte
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_NeoPixel matrix(NUM_LEDS, MATRIX_PIN, NEO_GRB + NEO_KHZ800);
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Spitzenwert- und Display-Standby-Variablen
float maxTemp = -100.0;                 // Speichert die höchste gemessene Temperatur
unsigned long lastDisplayActivity = 0;  // Zeitstempel der letzten relevanten Temperaturänderung
bool displayOn = true;                  // Aktueller Status des OLED-Displays

// Speicher für das Echtzeit-Liniendiagramm (128 Werte = ca. 2 Minuten)
const int HISTORY_SIZE = 128;
float tempHistory[HISTORY_SIZE];
float lastTemp = -100.0;                // Referenzwert für die Standby-Erkennung

void setup() {
  Serial.begin(115200);

  // Ausgangspins konfigurieren und sicher ausschalten
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, LOW);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // I2C-Bus (SDA = GPIO 21, SCL = GPIO 22) und Temperatursensor starten
  Wire.begin(21, 22);
  sensors.begin();

  // 8x8 RGB-Matrix initialisieren
  matrix.begin();
  matrix.setBrightness(178); // Ca. 70 % Helligkeit (178 von 255)
  matrix.clear();
  matrix.show();

  // OLED-Display starten (I2C-Adresse 0x3C)
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED Fehler");
    while (true); // Programm anhalten, falls Display nicht gefunden wird
  }

  // Verlaufsarray zum Start mit dem Sollwert vorfüllen
  for (int i = 0; i < HISTORY_SIZE; i++) {
    tempHistory[i] = sollTemp;
  }

  display.clearDisplay();
  display.display();
  lastDisplayActivity = millis();
}

void loop() {
  // 1. Temperatur vom DS18B20-Sensor abfragen
  sensors.requestTemperatures();
  float istTemp = sensors.getTempCByIndex(0);

  // Diagnose: Sensorfehler abfangen (-127 °C = Kabelbruch, 85 °C = Initialisierungsfehler)
  if (istTemp == -127.0 || istTemp == 85.0) {
    if (!displayOn) {
      display.ssd1306_command(SSD1306_DISPLAYON);
      displayOn = true;
    }
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Sensorfehler!");
    display.display();

    delay(1000);
    return;
  }

  // 2. Maximaltemperatur aktualisieren
  if (istTemp > maxTemp) {
    maxTemp = istTemp;
  }

  // 3. Lüftersteuerung mit Hysterese-Regelung
  if (!fanState && istTemp >= sollTemp + hysterese) {
    fanState = true;   // Einschalten ab 26,0 °C
  }
  if (fanState && istTemp <= sollTemp - hysterese) {
    fanState = false;  // Ausschalten ab 24,0 °C
  }
  digitalWrite(FAN_PIN, fanState);

  // 4. Optische & akustische Warnstufen (RGB-Matrix & Buzzer)
  if (istTemp >= 30.0) {
    // Kritische Übertemperatur (>= 30,0 °C): Matrix blinkt Rot (100 %), Buzzer aktiv
    matrix.setBrightness(255);
    blinkState = !blinkState;

    if (blinkState) {
      for (int i = 0; i < NUM_LEDS; i++) {
        matrix.setPixelColor(i, matrix.Color(255, 0, 0));
      }
      digitalWrite(BUZZER_PIN, HIGH);
    } else {
      for (int i = 0; i < NUM_LEDS; i++) {
        matrix.setPixelColor(i, matrix.Color(0, 0, 0));
      }
      digitalWrite(BUZZER_PIN, LOW);
    }
  } 
  else if (istTemp >= 25.0) {
    // Vorwarnstufe (25,0 °C - 29,9 °C): Matrix leuchtet dauerhaft Gelb, Buzzer aus
    matrix.setBrightness(178);
    for (int i = 0; i < NUM_LEDS; i++) {
      matrix.setPixelColor(i, matrix.Color(255, 255, 0));
    }
    digitalWrite(BUZZER_PIN, LOW);
  } 
  else {
    // Normalbetrieb (< 25,0 °C): Matrix leuchtet dauerhaft Grün, Buzzer aus
    matrix.setBrightness(178);
    for (int i = 0; i < NUM_LEDS; i++) {
      matrix.setPixelColor(i, matrix.Color(0, 255, 0));
    }
    digitalWrite(BUZZER_PIN, LOW);
  }
  matrix.show();

  // 5. Temperaturverlauf um eine Position nach links verschieben und neuen Wert anhängen
  for (int i = 0; i < HISTORY_SIZE - 1; i++) {
    tempHistory[i] = tempHistory[i + 1];
  }
  tempHistory[HISTORY_SIZE - 1] = istTemp;

  // 6. Auto-Standby-Logik für das OLED-Display
  if (abs(istTemp - lastTemp) > 0.2) {
    if (!displayOn) {
      display.ssd1306_command(SSD1306_DISPLAYON);
      displayOn = true;
    }
    lastDisplayActivity = millis();
    lastTemp = istTemp;
  }

  // Display nach 30 Sekunden ohne Temperaturänderung (> 0,2 °C) abschalten
  if (millis() - lastDisplayActivity > 30000) {
    if (displayOn) {
      display.ssd1306_command(SSD1306_DISPLAYOFF);
      displayOn = false;
    }
  }

  // 7. Anzeige und Verlaufsdiagramm auf dem OLED-Display zeichnen
  if (displayOn) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);

    // Obere Statuszeilen (Ist-, Soll-, Maximaltemperatur & Lüfterstatus)
    display.setCursor(0, 0);
    display.print("Ist: ");
    display.print(istTemp, 1);
    display.print(" C");

    display.setCursor(70, 0);
    display.print("Soll: ");
    display.print(sollTemp, 1);

    display.setCursor(0, 10);
    display.print("Max: ");
    display.print(maxTemp, 1);
    display.print(" C");

    display.setCursor(0, 20);
    display.print(fanState ? "Luefter: AN" : "Luefter: AUS");

    // Rahmen für das Liniendiagramm (unterer Bereich: y = 32 bis 62)
    int graphTop = 32;
    int graphHeight = 30;
    display.drawRect(0, graphTop, 128, graphHeight, WHITE);

    // Wertebereich des Diagramms: Sollwert ±10 °C
    float minTemp = sollTemp - 10;
    float maxGraphTemp = sollTemp + 10;

    for (int i = 1; i < HISTORY_SIZE; i++) {
      int y1 = map(tempHistory[i - 1] * 10, minTemp * 10, maxGraphTemp * 10, graphTop + graphHeight - 1, graphTop + 1);
      int y2 = map(tempHistory[i] * 10, minTemp * 10, maxGraphTemp * 10, graphTop + graphHeight - 1, graphTop + 1);
      display.drawLine(i - 1, y1, i, y2, WHITE);
    }

    display.display();
  }

  // 8. Debug-Ausgabe über die serielle Schnittstelle
  Serial.print("Temperatur: ");
  Serial.print(istTemp);
  Serial.print(" C | Luefter: ");
  Serial.println(fanState ? "AN" : "AUS");

  delay(1000); // Messintervall: 1 Sekunde
}
