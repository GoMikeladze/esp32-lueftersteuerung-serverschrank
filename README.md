# Temperaturmanagementsystem für Serverschränke (ESP32 & Joy-Pi Advanced)

## Gruppenmitglieder
* Goga Mikeladze
* David Reich

## Projektübersicht & Auftrag
Im Auftrag der Antlantec GmbH wurde ein funktionsfähiger Prototyp für eine serverschrankbasierte Lüftersteuerung auf Basis eines **ESP32** und des **Joy-Pi Advanced** entwickelt. Ziel ist es, durch aktives Temperaturmanagement mit Lüftern auf eine energieintensive Klimatisierung des gesamten Serverraums zu verzichten. Das System erfasst kontinuierlich die Ist-Temperatur im Serverschrank, zeigt Ist- und Sollwert an, visualisiert den Temperaturverlauf und steuert Lüfter sowie optische/akustische Warnsignale bedarfsgerecht an.

---

## Funktionsbeschreibung & Konzept

### 1. Temperaturerfassung & Fehlererkennung
* **Sensor:** Die Temperaturmessung erfolgt digital über einen **DS18B20-Temperatursensor** (OneWire-Bus an **GPIO 16**).
* **Diagnose:** Ungültige Messwerte (`-127.0 °C` bei Verbindungsabbruch oder `85.0 °C` bei Initialisierungsfehlern) werden automatisch abgefangen und als `Sensorfehler!` auf dem Display ausgegeben.
* **Spitzenwertspeicher:** Das System speichert dauerhaft die gemessene Maximaltemperatur (`maxTemp`) seit Systemstart.

### 2. Lüftersteuerung mit Hysterese-Regelung
* **Sollwert & Hysterese:** Der Zielwert (`sollTemp`) liegt bei **25,0 °C** mit einer Hysterese von **±1,0 °C**.
* **Schaltlogik (GPIO 14):**
  * **Einschalten:** Steigt die Ist-Temperatur auf **≥ 26,0 °C** (`sollTemp + hysterese`), wird der Lüfter aktiviert.
  * **Ausschalten:** Sinkt die Temperatur wieder auf **≤ 24,0 °C** (`sollTemp - hysterese`), schaltet der Lüfter ab.
* **Begründung:** Die Hysterese verhindert ein ständiges Ein- und Ausschalten (Flattern) des Lüfters im Grenzbereich und schont dadurch die Hardware.

### 3. Anzeige & Energiesparmodus (OLED-Display)
* **Hardware:** 0,96" OLED-Display (`SSD1306`, 128×64 Pixel) über I²C (**SDA: GPIO 21, SCL: GPIO 22**, Adresse `0x3C`).
* **Darstellung:** Im oberen Bereich werden **Ist-Temperatur**, **Soll-Temperatur**, **Maximaltemperatur** sowie der aktuelle **Lüfterstatus** (`AN` / `AUS`) angezeigt.
* **Live-Temperaturverlauf:** Im unteren Bereich (`y = 32` bis `62`) zeichnet das Display ein Echtzeit-Liniendiagramm der letzten **128 Messwerte** (entspricht ca. 2 Minuten Verlauf) im Bereich `Sollwert ±10 °C`.
* **Auto-Standby:** Ändert sich die Temperatur für **30 Sekunden** um nicht mehr als `0,2 °C`, schaltet sich das Display automatisch ab, um Strom zu sparen und ein Einbrennen zu verhindern. Bei einer Temperaturänderung > `0,2 °C` wacht es sofort wieder auf.

### 4. Optische & akustische Warnstufen (RGB-Matrix & Buzzer)
Zur schnellen Statuserkennung am Serverschrank nutzt das System eine 8×8 NeoPixel RGB-Matrix (**GPIO 17**, 64 LEDs) und einen aktiven Buzzer (**GPIO 13**):
* **Normalbetrieb (< 25,0 °C):** Matrix leuchtet dauerhaft **Grün**, Buzzer ist aus.
* **Vorwarnstufe (25,0 °C – 29,9 °C):** Matrix leuchtet dauerhaft **Gelb**, Buzzer ist aus.
* **Kritische Übertemperatur (≥ 30,0 °C):** Matrix **blinkt Rot** im Sekundentakt und der **Buzzer gibt ein akustisches Warnsignal** ab.

---

## Hardware-Pinbelegung (ESP32)

| Komponente | Schnittstelle / Pin | GPIO |
| :--- | :--- | :--- |
| **Temperatursensor (DS18B20)** | OneWire Data | GPIO 16 |
| **OLED-Display (SSD1306)** | I²C (SDA / SCL) | GPIO 21 / GPIO 22 |
| **Lüfter-Steuerung** | Digital Out | GPIO 14 |
| **8×8 RGB-LED-Matrix** | NeoPixel Data | GPIO 17 |
| **Buzzer (Alarmsignal)** | Digital Out | GPIO 13 |

---

## Verwendete Bibliotheken (`/lib`)
* `Wire` (I²C-Kommunikation)
* `Adafruit_GFX` & `Adafruit_SSD1306` (Ansteuerung des OLED-Displays)
* `OneWire` & `DallasTemperature` (Auslesen des DS18B20-Sensors)
* `Adafruit_NeoPixel` (Steuerung der 8×8 RGB-Matrix)

---

## Aufbau der Schaltung

Die Gesamtschaltung ist auf dem **Joy-Pi Advanced**-Experimentierboard rund um den **ESP32** aufgebaut. Alle Komponenten nutzen eine gemeinsame Masse (**GND**) und werden über die geregelten **3,3-V-** bzw. **5-V-Versorgungsleitungen** des Boards betrieben:

- **Temperatursensor (DS18B20):** Über den 1-Wire-Datenbus an **GPIO 16** angeschlossen (inkl. 4,7-kΩ-Pull-up-Widerstand zwischen Datenleitung und 3,3 V).
- **OLED-Display (SSD1306):** Über die I²C-Schnittstelle mit **SDA (GPIO 21)** und **SCL (GPIO 22)** verbunden (Adresse `0x3C`, Versorgung mit 3,3 V).
- **Lüftersteuerung:** Das Steuersignal liegt an **GPIO 14** und schaltet den Lüfter über die Treiberstufe des Joy-Pi Advanced.
- **8×8 RGB-LED-Matrix (WS2812B):** Die Datenleitung (`DIN`) ist mit **GPIO 17** verbunden; die Spannungsversorgung erfolgt über 5 V und GND.
- **Aktiver Buzzer:** Wird direkt über **GPIO 13** und **GND** angesteuert.

## Schaltplan

![Schaltplan des Temperaturmanagementsystems](docs/schaltplan.png)

---

## Repository-Struktur
* `/code` – Quellcode des ESP32-Projekts (`.ino`-Datei)
* `/lib` – Verwendete Arduino-Bibliotheken
* `/docs` – Datenblätter der verwendeten Komponenten (ESP32, DS18B20, SSD1306, WS2812B/NeoPixel)
