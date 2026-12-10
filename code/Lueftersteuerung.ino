#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_NeoPixel.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define ONE_WIRE_BUS 16
#define FAN_PIN 14

#define MATRIX_PIN 17
#define NUM_LEDS 64

#define BUZZER_PIN 13

float sollTemp = 25.0;
float hysterese = 1.0;

bool fanState = false;
bool blinkState = false;

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);

Adafruit_NeoPixel matrix(
  NUM_LEDS,
  MATRIX_PIN,
  NEO_GRB + NEO_KHZ800
);

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

float maxTemp = -100;

unsigned long lastDisplayActivity = 0;
bool displayOn = true;

const int HISTORY_SIZE = 128;
float tempHistory[HISTORY_SIZE];

float lastTemp = -100;

void setup() {

  Serial.begin(115200);

  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, LOW);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(21, 22);

  sensors.begin();

  matrix.begin();
  matrix.setBrightness(102);   // 70 %
  matrix.clear();
  matrix.show();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED Fehler");
    while (true);
  }

  for (int i = 0; i < HISTORY_SIZE; i++) {
    tempHistory[i] = sollTemp;
  }

  display.clearDisplay();
  display.display();

  lastDisplayActivity = millis();
}

void loop() {

  sensors.requestTemperatures();
  float istTemp = sensors.getTempCByIndex(0);

  // Sensorfehler
  if (istTemp == -127.0 || istTemp == 85.0) {

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Sensorfehler!");
    display.display();

    delay(1000);
    return;
  }

  // Maximaltemperatur speichern
  if (istTemp > maxTemp) {
    maxTemp = istTemp;
  }

  // Lüftersteuerung mit Hysterese
  if (!fanState && istTemp >= sollTemp + hysterese) {
    fanState = true;
  }

  if (fanState && istTemp <= sollTemp - hysterese) {
    fanState = false;
  }

  digitalWrite(FAN_PIN, fanState);

  // RGB Matrix + Buzzer
  if (istTemp >= 30.0) {

    matrix.setBrightness(102);   // 100 %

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

    matrix.setBrightness(102);   // 70 %

    for (int i = 0; i < NUM_LEDS; i++) {
      matrix.setPixelColor(i, matrix.Color(255, 255, 0));
    }

    digitalWrite(BUZZER_PIN, LOW);
  }
  else {

    matrix.setBrightness(178);   // 70 %

    for (int i = 0; i < NUM_LEDS; i++) {
      matrix.setPixelColor(i, matrix.Color(0, 255, 0));
    }

    digitalWrite(BUZZER_PIN, LOW);
  }

  matrix.show();

  // Verlauf speichern
  for (int i = 0; i < HISTORY_SIZE - 1; i++) {
    tempHistory[i] = tempHistory[i + 1];
  }

  tempHistory[HISTORY_SIZE - 1] = istTemp;

  // Display aktivieren
  if (abs(istTemp - lastTemp) > 0.2) {

    if (!displayOn) {
      display.ssd1306_command(SSD1306_DISPLAYON);
      displayOn = true;
    }

    lastDisplayActivity = millis();
    lastTemp = istTemp;
  }

  // Display nach 30 Sekunden ausschalten
  if (millis() - lastDisplayActivity > 30000) {

    if (displayOn) {
      display.ssd1306_command(SSD1306_DISPLAYOFF);
      displayOn = false;
    }
  }

  if (displayOn) {

    display.clearDisplay();

    display.setTextSize(1);
    display.setTextColor(WHITE);

    display.setCursor(0, 0);
    display.print("Ist: ");
    display.print(istTemp, 1);
    display.print(" C");

    display.setCursor(70, 0);
    display.print("Soll: ");
    display.print(sollTemp);

    display.setCursor(0, 10);
    display.print("Max: ");
    display.print(maxTemp, 1);
    display.print(" C");

    display.setCursor(0, 20);

    if (fanState) {
      display.print("Luefter: AN");
    } else {
      display.print("Luefter: AUS");
    }

    int graphTop = 32;
    int graphHeight = 30;

    display.drawRect(
      0,
      graphTop,
      128,
      graphHeight,
      WHITE
    );

    float minTemp = sollTemp - 10;
    float maxGraphTemp = sollTemp + 10;

    for (int i = 1; i < HISTORY_SIZE; i++) {

      int y1 = map(
        tempHistory[i - 1] * 10,
        minTemp * 10,
        maxGraphTemp * 10,
        graphTop + graphHeight - 1,
        graphTop + 1
      );

      int y2 = map(
        tempHistory[i] * 10,
        minTemp * 10,
        maxGraphTemp * 10,
        graphTop + graphHeight - 1,
        graphTop + 1
      );

      display.drawLine(
        i - 1,
        y1,
        i,
        y2,
        WHITE
      );
    }

    display.display();
  }

  Serial.print("Temperatur: ");
  Serial.print(istTemp);
  Serial.print(" C | Luefter: ");

  if (fanState) {
    Serial.println("AN");
  } else {
    Serial.println("AUS");
  }

  delay(1000);
}
