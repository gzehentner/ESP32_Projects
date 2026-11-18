# Pumpenausgänge GPIO32 und GPIO33

## Zweck und Umfang

Diese Dokumentation beschreibt die beiden zentralen Pumpenausgänge des Projekts
`Wasserstand_ESP_V07`, die Funktionen, die diese Ausgänge beeinflussen, sowie
die dafür verwendeten Eingänge und internen Zustände.

Die Analyse basiert auf dem aktuellen Quellcode, insbesondere auf:

- `include/waterlevel_defines.h`
- `src/Wasserstand_V7.cpp`
- `src/EvaluateSensor.cpp`
- `src/pumpControl.cpp`
- `src/server.cpp`

## Übersicht der Ausgänge

| Physischer Ausgang | Symbol im Programm | Funktion | Einschaltlogik |
|---|---|---|---|
| GPIO32 | `GPout_pump1` | Pumpe 1 | `HIGH` / `1` = ein |
| GPIO33 | `GPout_pump2` | Pumpe 2 | `HIGH` / `1` = ein |

Die Pins werden in `setup()` zunächst mit `digitalWrite(..., 0)` auf AUS gesetzt
und anschließend als Ausgänge konfiguriert. Damit ist der vorgesehene sichere
Startzustand beider Pumpen AUS.

Die einzige aktive Ausgabe auf GPIO32 und GPIO33 erfolgt in
`manualPumpOperation()`. Der Name ist etwas missverständlich, weil diese
Funktion nicht nur den Handbetrieb, sondern auch den täglichen Test und den
Automatikbetrieb auf die physischen Ausgänge schreibt.

## Priorität der Betriebsarten

`manualPumpOperation()` wählt in jedem Schleifendurchlauf genau eine der
folgenden Quellen aus:

1. **Handbetrieb** – höchste Priorität
2. **Täglicher Pumpentest**
3. **Automatikbetrieb nach Wasserstand** – niedrigste Priorität

| Priorität | Bedingung | GPIO32 / Pumpe 1 | GPIO33 / Pumpe 2 |
|---:|---|---|---|
| 1 | `manualPumpControl == 1` | `manPump1Enabled` | `manPump2Enabled` |
| 2 | `checkPump1 == 1` oder `checkPump2 == 1` | `checkPump1` | `checkPump2` |
| 3 | sonst | `pump1_op` | `pump2_op` |

Wichtig: Der Handbetrieb übersteuert sowohl die automatische
Wasserstandssteuerung als auch den täglichen Testlauf. Der Pumpentest
übersteuert die automatische Wasserstandssteuerung.

## 1. Automatikbetrieb nach Wasserstand

### Verarbeitungskette

```text
Analoger Pegelsensor (ADS1115, Kanal 0) ----> alarmStateLevel --+
                                                               +--> alarmState
Digitale Pegelschalter ---------------------> alarmStateRelais -+       |
                                                                       v
                                                                controlPump()
                                                                       |
                                                          logische Pumpen A/B
                                                                       |
                                                                 selectPump()
                                                                       |
                                                        physische Pumpen 1/2
                                                                       |
                                                        manualPumpOperation()
                                                                       |
                                                            GPIO32 / GPIO33
```

### Verwendete Eingänge

#### Analoger Pegelsensor

In der aktuellen ESP32-Konfiguration wird ein externer ADS1115 verwendet:

- ADC-Eingang: Kanal 0 (`ads.readADC_SingleEnded(0)`)
- I²C-Pins beim ESP32 DevKitC: SDA GPIO21, SCL GPIO22
- Verarbeitung: `Current2Waterlevel()`
- Gefilterter Wasserstand: `myValueFilteredAct`

Der Messwert wird gemittelt und anschließend in `SetAlarmState_from_level()`
mit den Pegelgrenzen verglichen.

| Alarmzustand | Einschaltgrenze steigend | Haltegrenze durch Hysterese | Bedeutung für Pumpen |
|---:|---:|---:|---|
| 6 | `> 195 cm` (`Level_AHHH`) | `> 193 cm` | Beide logischen Pumpen sofort ein |
| 5 | `> 185 cm` (`Level_AHH`) | `> 183 cm` | Erste Pumpe ein, zweite zeitverzögert |
| 4 | `> 170 cm` (`Level_AH`) | `> 168 cm` | Warnung; bestehender Pumpenzustand bleibt erhalten |
| 3 | `> 155 cm` (`Level_AL`) | `> 153 cm` | Beide Pumpen aus |
| 2 | darunter | – | Beide Pumpen aus |

Die Hysterese beträgt 2 cm (`Level_HIST`).

#### Digitale Pegelschalter

Die Eingänge sind als `INPUT_PULLUP` konfiguriert und damit überwiegend
aktiv LOW:

| Eingang | GPIO (ESP32 DevKitC) | Auswertung |
|---|---:|---|
| `GPin_AHH` | GPIO19 | zusammen mit `GPin_AH == LOW`: Alarmzustand 5 |
| `GPin_AH` | GPIO18 | `LOW`: Alarmzustand 4; zusammen mit AHH: Zustand 5 |
| `GPin_AL` | GPIO17 | `HIGH`: Zustand 3, `LOW`: Zustand 2 |
| `GPin_AHHH` | GPIO20 laut Definition | bewusst nicht verdrahtet und nicht ausgewertet |

`GPin_AHHH` ist nicht verdrahtet und wird für die Standardfunktion nicht
benötigt. Die digitale Absicherung der Pumpensteuerung wird durch die
verdrahteten Eingänge `GPin_AHH`, `GPin_AH` und `GPin_AL` sichergestellt. Der
digitale Zweig erzeugt damit maximal Alarmzustand 5 und fordert bei Hochwasser
mindestens eine Pumpe an. Alarmzustand 6 für den sofortigen Start beider Pumpen
wird aus dem analogen Pegelwert gebildet.

`calculateWorstCaseAlarmState()` bildet aus `alarmStateLevel` und
`alarmStateRelais` den jeweils höheren, also kritischeren Wert. Dieser Wert
steht als globaler `alarmState` für die Pumpensteuerung zur Verfügung.

### Ausgeführte Funktionen

#### `controlPump()`

Die Funktion erzeugt die Zustände der logischen Haupt- und Zusatzpumpe:

- Bei `alarmState >= 6` werden Pumpe A und Pumpe B sofort eingeschaltet.
- Bei `alarmState >= 5` wird zuerst Pumpe A eingeschaltet.
- Bleibt der Zustand mindestens 5, wird Pumpe B nach `timeToSecondPump`
  zusätzlich eingeschaltet.
- Bei `alarmState <= 3` werden beide Pumpen ausgeschaltet.
- Bei Alarmzustand 4 wird kein Pumpenzustand verändert. Dadurch bleiben
  bereits laufende Pumpen beim Absinken von Zustand 5 zunächst an und werden
  erst bei Zustand 3 oder niedriger ausgeschaltet.

In der aktuellen Entwicklungs- und Live-Konfiguration ist
`timeToSecondPump = 10` bei `timeUnit_opTime = 1000 ms`; die zweite Pumpe
startet daher nach ungefähr 10 Sekunden. Der Vergleich verwendet `> 10`,
sodass der reale Start abhängig von der Schleifenlaufzeit geringfügig später
erfolgen kann.

#### `selectPump()`

Die automatische Steuerung unterscheidet zwischen logischen und physischen
Pumpen:

- Pumpe A ist die bevorzugte Hauptpumpe.
- Pumpe B ist die zweite Pumpe.
- `linkPump == 0`: A → Pumpe 1/GPIO32, B → Pumpe 2/GPIO33
- `linkPump == 1`: A → Pumpe 2/GPIO33, B → Pumpe 1/GPIO32

Die Zuordnung wird anhand der gespeicherten Betriebszeiten gewechselt. Ist
die Differenz größer als `opTimeToExchange` (aktuell 10 Zeiteinheiten), wird
die Pumpe mit der geringeren bisherigen Betriebszeit zur Hauptpumpe A. Die
Zuordnung und Betriebszeiten werden in `setup.ini` gespeichert.

#### `measureOperatingTime()`

Diese Funktion addiert die Laufzeit der physischen Pumpen anhand von
`pump1_op` und `pump2_op`. In der aktuellen Konfiguration entspricht eine
Zeiteinheit einer Sekunde. Gezählt wird der automatische physische
Pumpenzustand; Handbetrieb und täglicher Test werden dabei nicht gesondert in
die Betriebszeit aufgenommen.

## 2. Handbetrieb über den Webserver

### Verwendete Eingänge

Der Handbetrieb besitzt keine eigenen Hardwareeingänge. Er wird über
HTTP-Aufrufe der Weboberfläche gesteuert:

| Web-Befehl | Variable | Funktion |
|---:|---|---|
| `toggle=20` | `manualPumpControl` | Handbetrieb ein/aus |
| `toggle=21` | `manPump1Enabled` | Pumpe 1 ein/aus |
| `toggle=22` | `manPump2Enabled` | Pumpe 2 ein/aus |

Die globalen Werte aus `server.cpp` werden am Anfang von `loop()` in das
Objekt `pumpControl` kopiert.

### Wirkung auf die Ausgänge

Bei eingeschaltetem Handbetrieb schreibt `manualPumpOperation()` die beiden
Bedienwerte direkt auf GPIO32 und GPIO33. Wird der Handbetrieb ausgeschaltet,
werden beide manuellen Pumpenfreigaben auf 0 gesetzt. Danach übernimmt wieder
der tägliche Test oder die automatische Steuerung.

## 3. Täglicher Pumpentest

### Verwendete Eingänge

Der Test wird nicht von einem GPIO ausgelöst, sondern von der lokalen Uhrzeit:

- Zeitquelle: Systemzeit, typischerweise über NTP synchronisiert
- Zeitzone: `CET-1CEST` mit Sommerzeitregel
- Auslösezeit: einmal täglich um 01:00 Uhr
- Ungültige bzw. noch nicht synchronisierte Zeit verhindert den Test

### Ablauf

`checkDailyTrigger()` erzeugt `triggerCheckPump`. `checkPump()` führt danach
folgende Sequenz aus:

1. Pumpe 1 für `DAILY_PUMP_RUN_TIME` einschalten.
2. Eine Pause derselben Dauer einhalten.
3. Pumpe 2 für dieselbe Dauer einschalten.
4. Beide Prüfsignale wieder ausschalten.

`DAILY_PUMP_RUN_TIME` ist aktuell auf 5000 ms eingestellt. Der Testlauf hat
Vorrang vor der Automatik, aber nicht vor dem Handbetrieb.

## Zusammenfassung je Ausgang

### GPIO32 – Pumpe 1

GPIO32 wird eingeschaltet, wenn mindestens eine der folgenden wirksamen
Bedingungen erfüllt ist:

- Handbetrieb ist aktiv und Pumpe 1 wurde über die Webseite eingeschaltet.
- Der tägliche Test befindet sich in der Testphase für Pumpe 1.
- Die Automatik fordert eine physische Pumpe 1 an. Das hängt vom Wasserstand,
  dem Alarmzustand und der aktuellen A/B-Zuordnung ab.

### GPIO33 – Pumpe 2

GPIO33 wird eingeschaltet, wenn mindestens eine der folgenden wirksamen
Bedingungen erfüllt ist:

- Handbetrieb ist aktiv und Pumpe 2 wurde über die Webseite eingeschaltet.
- Der tägliche Test befindet sich in der Testphase für Pumpe 2.
- Die Automatik fordert eine physische Pumpe 2 an. Das hängt vom Wasserstand,
  dem Alarmzustand und der aktuellen A/B-Zuordnung ab.

Aufgrund der Prioritätsauswahl werden die Bedingungen nicht miteinander
ODER-verknüpft: Es gilt ausschließlich die Quelle der momentan höchstwertigen
Betriebsart.

## Hinweise zur aktuellen Implementierung

- `GPin_AHHH` ist bewusst nicht verdrahtet und wird nicht ausgewertet. Die
  Standardfunktion wird durch die übrigen digitalen Eingänge sichergestellt;
  dies ist kein Fehlerzustand.
- GPIO20 ist beim klassischen ESP32 DevKitC laut Kommentar nur intern und
  nicht auf dem Devboard herausgeführt. Da `GPin_AHHH` nicht benötigt wird,
  hat dies keine Auswirkung auf die Pumpensteuerung.
- Der Name `manualPumpOperation()` beschreibt nur einen Teil der Funktion;
  sie ist tatsächlich die zentrale Ausgabefunktion aller drei Betriebsarten.
- Handbetrieb und Testlauf werden von `measureOperatingTime()` nicht als
  physische Pumpenlaufzeit erfasst, weil dort nur `pump1_op` und `pump2_op`
  ausgewertet werden.
- Bei Alarmzustand 4 behalten die logischen Pumpen ihren vorherigen Zustand.
  Das realisiert eine zusätzliche Rückschalthysterese: Abschalten erfolgt erst
  bei Alarmzustand 3 oder kleiner.

