# Pinbelegung

Dieses Dokument beschreibt die Ein- und Ausgänge der aktuell in
`platformio.ini` konfigurierten Umgebungen `esp32devkitC_dev` und
`esp32devkitC_live`.

Beide Umgebungen verwenden ein ESP32 DevKitC mit einem externen ADS1115:

```ini
-DMyUSE_ADC=1
-DMyBoardIsDevC=1
```

## Ein- und Ausgänge ESP32

| Name im Code | Pin / Anschluss | Name auf der Platine | Name Klemme Platine | Sub-D-Pin | Richtung | Funktion / Hinweis | Bemerkung Schaltung <-> ESP32 |
| --- | ---: | --- | --- | ---: | --- | --- | --- |
| | | +5V | J1-1 | | Pwr | Spannungsversorgung -5V | |
| | | GND | J1-2 | | GND | Spannungsversorgung 0V | |
| `Analog Out` | |   | J2-1 | 5 | Ausgang | | Zur Auswerteelektronik T80 |
| `Ain_Level` | ADS1115-Kanal A0 | Analog In | J2-2 | 5 | Eingang | Analoger Wasserstandsensor; kein ESP32-GPIO | Vom Sensor |
| SerialLink RX | GPIO  4 | RX | J3-1 | 8 | Eingang | UART-Verbindung zu einem zweiten ESP32 | |
| SerialLink TX | GPIO 27 | TX | J3-2 | 9 | Ausgang | UART-Verbindung zu einem zweiten ESP32 | |
| `GPout_pump1` | GPIO 32 | `Pumpe 1` | J4-1 | 6 | Ausgang | Steuerung Pumpe 1 | LED gelb |
| `GPout_pump2` | GPIO 33 | `Pumpe 2` | J4-2 | 7 | Ausgang | Steuerung Pumpe 2 | LED blau |
`GPin_AHHH` | GPIO 20 |  |  | n.a. | Eingang, zeitweise Ausgang | Höchster Pegelschalter; normalerweise `INPUT_PULLUP`, im Simulationsmodus Ausgang | |
| `GPin_AHH` | GPIO 19 | `Alarm High (AHH)` | T80-15 | 1 | Eingang, zeitweise Ausgang | Test AHH| Pegelschalter AHH; normalerweise `INPUT_PULLUP`, im Simulationsmodus Ausgang |
| `GPin_AH` | GPIO 18 | `Warning High (AH)` | T80-17  | 2 | Eingang, zeitweise Ausgang | Pegelschalter AH; normalerweise `INPUT_PULLUP`, im Simulationsmodus Ausgang | |
| `GPin_AL` | GPIO 17 | `Warning Low (AL)` | T80-19 | 3 | Eingang, zeitweise Ausgang | Pegelschalter AL; normalerweise `INPUT_PULLUP`, im Simulationsmodus Ausgang | |
| | | `T80-0V` | T80-14 | | Ausgang | | 0V Leitung für T80 |
| `builtin_led` | GPIO 26 | | | n.a. | Ausgang | Status- und Blink-LED |  |
| `I2C_SDA` | GPIO 21 | | | n.a. | Ein-/Ausgang | I²C-Datenleitung zum ADS1115 | |
| `I2C_SCL` | GPIO 22 | | | n.a. | Ausgang, technisch bidirektional | I²C-Taktleitung zum DS1115 | |
| USB-/Debug-UART RX | GPIO 3 | | n.a. | Eingang | Standard-`Serial`-Schnittstelle des ESP32 | |
| USB-/Debug-UART TX | GPIO 1 | |  | n.a. | Ausgang | Standard-`Serial`-Schnittstelle des ESP32 | |



## Hinweise

- GPIO 20 ist beim klassischen ESP32/ESP32-DevKitC normalerweise nicht
  vorhanden beziehungsweise nicht herausgeführt. Im Quellcode wird der Pin
  dennoch mit `pinMode()` initialisiert. Die Definition sollte deshalb geprüft
  werden.
- `SIM_VALUES` ist aktuell aktiviert. Im Simulationsbetrieb werden die
  Pegelschalter vorübergehend von Eingängen auf Ausgänge umgeschaltet.
- Durch `MyUSE_ADC=1` wird der externe ADS1115 verwendet. `Ain_Level = 0`
  bezeichnet daher dessen Kanal A0 und nicht GPIO 0 des ESP32.
- Im Quellcode sind weitere Pinbelegungen für ESP32-CAM und ESP8266 enthalten.
  Diese sind in den derzeitigen PlatformIO-Umgebungen nicht aktiv.
- Eine Zuordnung der Signale zu den Kontakten des Sub-D-Steckers ist im
  Projekt derzeit n.a.. Die entsprechenden Tabellenfelder sind
  deshalb als `n.a.` gekennzeichnet und müssen anhand der
  tatsächlichen Verdrahtung ergänzt werden.

## Sinnvolle zukünftige Ergänzungen

Für eine vollständige Verdrahtungsdokumentation könnten zusätzlich folgende
Angaben aufgenommen werden:

- angeschlossenes Gerät und Kabelfarbe,
- elektrische Logik (`aktiv HIGH` oder `aktiv LOW`),
- verwendeter Pull-up- oder Pull-down-Widerstand,
- sicherer Startzustand nach dem Einschalten,
- besondere Pin-Eigenschaften, beispielsweise Boot-Pin, nur Eingang oder
  nicht auf dem Board herausgeführt.

Insbesondere die aktive Logik und der sichere Startzustand der Pumpenausgänge
sollten dokumentiert werden, damit beim Einschalten oder bei einem
Softwarefehler keine Pumpe unbeabsichtigt startet.
