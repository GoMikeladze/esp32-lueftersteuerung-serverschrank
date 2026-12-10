# Bibliotheken (`/lib`)

Für den Sketch `code/Lueftersteuerung.ino` werden folgende Arduino-/ESP32-Bibliotheken benötigt:

- **Wire** – Bestandteil des ESP32-Boardpakets (I²C-Kommunikation)
- **Adafruit GFX Library** (`Adafruit_GFX.h`) – Grafikfunktionen für das OLED-Display
- **Adafruit SSD1306** (`Adafruit_SSD1306.h`) – Ansteuerung des 0,96"-OLED-Displays (SSD1306, `0x3C`)
- **OneWire** (`OneWire.h`) – 1-Wire-Bus-Kommunikation
- **DallasTemperature** (`DallasTemperature.h`) – Auslesen des DS18B20-Temperatursensors
- **Adafruit NeoPixel** (`Adafruit_NeoPixel.h`) – Steuerung der 8×8-RGB-LED-Matrix (WS2812B)

## Installation (Arduino IDE)
1. Öffne den **Bibliotheksverwalter** (*Sketch → Bibliothek einbinden → Bibliotheken verwalten…*).
2. Suche nach den oben genannten Namen und installiere sie (inkl. angefragter Abhängigkeiten).
