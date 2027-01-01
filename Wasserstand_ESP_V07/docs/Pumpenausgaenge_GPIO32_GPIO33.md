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
und anschließend als Ausgänge konfiguriert. Der elektrische Zustand während
des Resets und vor der Initialisierung ist damit nicht belegt.

Im laufenden Betrieb schreibt `manualPumpOperation()` die ausgewählten
Befehle auf GPIO32 und GPIO33. Der erste Aufruf erfolgt vor dem ersten
WLAN-Verbindungsversuch. `lastPumpOutputs()` liefert die Befehle und die
wirksame Betriebsart für die Webanzeige und die serielle Dev-Diagnose.
`pumpHistory` speichert den Anfangszustand und Änderungen der Ausgangswerte
für das [Diagramm](Webserver_und_Datenkommunikation.md#wasserstand-und-pumpen).
Diese Anzeigen belegen weder Motorlauf noch Förderleistung.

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

Der Handbetrieb hat auch bei Höchstalarm Vorrang. Der Test übersteuert die
Automatik nur während der beiden Einschaltphasen. In der Pause sind beide
Prüfsignale 0 und ohne Handbetrieb entscheidet die Automatik.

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
- Bei Stufe 5 wird B zugeschaltet, wenn A bereits angefordert ist und die
  Zeitbedingung erfüllt ist. Stufe 6 umgeht diese Verzögerung.
- Bei `alarmState <= 3` werden beide Pumpen ausgeschaltet.
- Bei Alarmzustand 4 bleiben die logischen Anforderungen A und B erhalten.
  War nur A angefordert, bleibt B auch nach Ablauf der Wartezeit aus.
  Waren beide angefordert, bleiben beide an. Für die physischen Ausgänge
  ist zusätzlich die Zuordnung in `selectPump()` entscheidend.

| Profil | `timeUnit_opTime` | `timeToSecondPump` | Zeitbedingung erstmals erfüllt |
|---|---:|---:|---:|
| Dev | 1.000 ms | 10 | 11 Sekunden |
| Live | 60.000 ms | 5 | 6 Minuten |

`controlPump()` teilt die verstrichenen Millisekunden ganzzahlig durch
die Zeiteinheit und vergleicht mit `>`. Bezugspunkt ist der letzte
Durchlauf mit ausgeschalteter logischer Pumpe A. Deshalb kann die Zeit
zwischen den tatsächlichen Ausgangsbefehlen abweichen. Bei 5 → 4 → 5
läuft die Zeit weiter, solange A angefordert bleibt.

#### `selectPump()`

Die automatische Steuerung unterscheidet zwischen logischen und physischen
Pumpen:

- Pumpe A ist die bevorzugte Hauptpumpe.
- Pumpe B ist die zweite Pumpe.
- `linkPump == 0`: A → Pumpe 1/GPIO32, B → Pumpe 2/GPIO33
- `linkPump == 1`: A → Pumpe 2/GPIO33, B → Pumpe 1/GPIO32

Die Zuordnung wird anhand der gespeicherten Betriebszeiten gewechselt. Ist
die Differenz größer als `opTimeToExchange` (20 gezählte Sekunden im
Dev-Profil bzw. 20 gezählte Minuten im Live-Profil), wird
die Pumpe mit der geringeren bisherigen Betriebszeit zur Hauptpumpe A. Die
Zuordnung und Betriebszeiten werden beim Wechsel in `setup.ini` gespeichert.
Beim Start löscht `setup()` die Datei mit der derzeitigen Einstellung
`deleteSetupFile == 0` vor dem Einlesen. Bei erfolgreichem Löschen gehen
die gespeicherten Werte verloren (Review Z03).

**Betriebszeitausgleich im laufenden Betrieb.** Die Zuordnung soll auch
bei aktiver Förderung wechseln, sobald die bisherige Hauptpumpe die
Wechselgrenze gegenüber der anderen Pumpe überschreitet. Stufe 4 hält
die Anzahl der automatisch angeforderten Pumpen konstant.

| Übergang 5 → 4 bei A = Pumpe 1, B aus | GPIO32 | GPIO33 |
|---|---|---|
| Pumpe 1 hat höchstens 20 Einheiten Vorsprung | EIN | AUS |
| Vorsprung steigt von 20 auf 21 Einheiten | AUS | EIN |

Für A = Pumpe 2 gilt das spiegelbildlich. Sind A und B gleichzeitig
angefordert, bleiben beide Ausgänge bei einer Neuzuordnung eingeschaltet.
Der [Automatiktest](Test_und_Simulation.md#automatischer-test-der-pumpensteuerung-am-pc)
prüft die Befehle nach jedem Durchlauf. Eine unterbrechungsfreie
hydraulische Förderung lässt sich daraus nicht ableiten.

#### `measureOperatingTime()`

Die Zähler verwenden `pump1_op` und `pump2_op` aus der letzten
Automatikzuordnung. Ein reiner Testlauf bei normalem Wasserstand erhöht
sie daher nicht. Umgekehrt können sie weiterzählen, wenn der Handbetrieb
oder der Test eine automatisch angeforderte Pumpe ausschaltet.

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

### Geplant · Automatische Rückkehr nach 60 Minuten

**Die aktuelle Firmware beendet den Handbetrieb noch nicht automatisch.** Bis zur Umsetzung muss der Bediener ihn selbst ausschalten.

| Bedienung oder Ereignis | Geplantes Verhalten |
|---|---|
| Handbetrieb einschalten | Die Restzeit beginnt bei 60:00 Minuten. Der Handbetrieb hat auch bei Höchstalarm Vorrang. |
| Pumpe 1 oder 2 von Hand ein- oder ausschalten | Jeder vom ESP angenommene Schaltbefehl setzt die Restzeit für beide Pumpen gemeinsam auf 60:00 zurück. |
| Webseite öffnen, aktualisieren oder schließen | Die Restzeit läuft unverändert weiter, auch bei WLAN-Ausfall. |
| Handbetrieb ausschalten oder Zeit abgelaufen | Beide Handfreigaben löschen und die reguläre Steuerung sofort neu auswerten. Pumpen können selbsttätig anlaufen. |
| ESP neu starten | In Automatik starten. Der alte Countdown entfällt. |

Die Webseite zeigt die Restzeit gut sichtbar in Minuten und Sekunden an. Ab **05:00** blinkt sie rot. Nach der Rückstellung zeigt die Seite wieder Automatik an. Eine LED ist dafür nicht erforderlich.

**Für Wartungsarbeiten beachten:** Der Handbetrieb ist keine dauerhafte Einschaltsperre. Umgekehrt kann bei manuell ausgeschalteten Pumpen die automatische Förderung bis zum Ablauf ausbleiben. Jede erneute Betätigung einer Pumpentaste verlängert diese Frist.

## 3. Täglicher Pumpentest

### Auslösung und Wiederanlauf

`checkDailyTrigger()` löst in beiden Profilen beim ersten Durchlauf
zwischen **01:00:00 und 01:00:59 Uhr Ortszeit** aus. Die Zeitzone
berücksichtigt die mitteleuropäische Sommerzeit. Die Firmware prüft, ob die
Systemzeit mindestens dem 1. Januar 2020 UTC entspricht. Sie prüft dabei
weder die aktuelle WLAN-Verbindung noch eine erfolgreiche NTP-Abfrage.
Nach einer Synchronisierung kann der Test daher auch offline starten.

- Liegt während der gesamten Minute keine plausible Uhrzeit vor, entfällt
  der Tageslauf. Es gibt keinen automatischen Nachholtermin.
- `lastTriggeredYDay` verhindert eine zweite Auslösung am selben Tag im
  laufenden Betrieb. Nach einem Neustart innerhalb der Auslöseminute kann
  der Test erneut beginnen. Eine unterbrochene Phase wird nicht fortgesetzt.
- Die optionale Einstellung `DEBUG_DAILY_TRIGGER` ist in beiden Profilen
  deaktiviert. Aktiviert prüft sie auf Sekunde 0 jeder Minute. Der
  Debug-Schalter der Weboberfläche ändert diesen Zeitplan nicht.

### Phasen und wirksame Ausgänge

`checkPump()` prüft zuerst die physische Pumpe 1, dann Pumpe 2.
Die A/B-Zuordnung durch `selectPump()` ändert diese Reihenfolge nicht.
In beiden Profilen gilt `DAILY_PUMP_RUN_TIME = 5000` ms.

| Phase | Prüfsignale 1 / 2 | Ohne Handbetrieb bei Stufe 3 | Ohne Handbetrieb bei Stufe 6 |
|---|---|---|---|
| Pumpe 1 prüfen | 1 / 0 | P1 EIN, P2 AUS | P1 EIN, P2 AUS |
| Pause | 0 / 0 | beide AUS | beide EIN |
| Pumpe 2 prüfen | 0 / 1 | P1 AUS, P2 EIN | P1 AUS, P2 EIN |
| Test beendet | 0 / 0 | beide AUS | beide EIN |

Die drei Testphasen dauern zusammen rund 15 Sekunden. Jede Phase endet
beim ersten Aufruf mit mehr als 5000 ms seit ihrem Beginn. Die Zeitmessung
verwendet `millis()`. Verzögerte Schleifendurchläufe können die Phasen
verlängern. Die Zeit bis zum nächsten Wechsel beginnt dann neu.

**Bei Höchstalarm kann der Test eine angeforderte Pumpe abschalten**
(Review S02). Während der Pause und nach dem Test gilt wieder die aktuelle
Automatik. Im Handbetrieb läuft die Zeitfolge im Hintergrund weiter.
Wird der Handbetrieb während des Tests beendet, wirkt die dann aktive
Phase. Eine zuvor übersteuerte Phase wird nicht wiederholt.

### Prüfung an der separaten Teststeuerung

1. Bei getrennten Pumpen den Handbetrieb ausschalten, Stufe 3 herstellen
   und die lokale Uhrzeit kontrollieren. Vor 01:00 Uhr den seriellen
   Monitor im Dev-Profil öffnen (115200 Baud).
2. Auf `trigger check pump` und die Folge P1 EIN → beide AUS → P2 EIN →
   beide AUS achten. Die Diagnose zeigt während der Pause `Automatik`.
3. Nach dem Durchlauf `/graph.htm` aktualisieren und die letzten fünf
   Minuten wählen. Bei Stufe 3 müssen ein gelber und anschließend ein
   blauer Abschnitt mit etwa fünf Sekunden Abstand zu sehen sein.
   Die aktuellen LEDs allein können kurze Phasen zwischen zwei Abrufen
   verpassen.
4. Im Fehlerprotokoll nach `daily check pump triggered` suchen. Dieser
   Eintrag dokumentiert nur die Auslösung. Auch bei aktivem Handbetrieb
   kann er erscheinen, ohne dass ein Testbefehl am Ausgang wirksam wurde.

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

