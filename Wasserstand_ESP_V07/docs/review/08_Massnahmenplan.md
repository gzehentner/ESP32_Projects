# Empfohlene Reihenfolge

Dieser Plan folgt aus der statischen Prüfung. Er beschreibt spätere Änderungen. Im Review wurden keine Korrekturen umgesetzt.

| Schritt | Arbeit | Nachweis vor Abschluss |
|---|---|---|
| 1 · Schutzfunktion festlegen | F01–F03 priorisieren. Die fehlende unabhängige Rückfallebene berücksichtigen. Externe Verriegelungen und Rückmeldungen prüfen und dokumentieren. | Freigegebene Zustandstabelle mit Wiederanlauf und Fristen. |
| 2 · Testbasis herstellen | Q02, Q05. Hosttests von Arduino und LittleFS trennen, Versionen festhalten. Die beiden Puffergrenzen Q03 und Z04 vor weiteren Geräteversuchen korrigieren. | T10, T15 sowie reproduzierbare Ist-Fälle aus T01–T07. |
| 3 · Lokalbetrieb sichern | Z01, Z02, S01–S05, Q01. S10 gemäß F04 unverändert beibehalten. Ausgänge und Messung vor Netzabhängigkeiten initialisieren. Handbetrieb mit lokalem Countdown und Restzeitanzeige umsetzen. Eine zentrale Ausgabeentscheidung einführen, Diagnose isolieren und langsame Dienste zeitlich entkoppeln. | T01–T03c, T05, T08 mit protokollierter maximaler Latenz, auch bei kombinierten Fehlern. |
| 4 · Schalt- und Meldeverhalten korrigieren | S06–S08, S11, Z05. S06 gemäß TODO unten korrigieren. S07 umsetzen. Bei Stufe 5 nach fünf Minuten ohne Pegelrückgang B zuschalten. Bei jedem Rückgang die Frist neu starten. Bei Stufe 6 sofort beide anfordern. F05 und F06 klären. WhatsApp-Versand vom SMTP-Erfolg entkoppeln. Hysterese, Zeitbasis und Meldeereignisse getrennt prüfen. | T04, T04a, T06, T07 und T07a mit allen Sprüngen und Kanalfehlern. |
| 5 · Betriebsdaten absichern | S09, Z07–Z09. Für Zähler und POST nur die Datenquelle auf die endgültigen GPIO-Befehle umstellen, Zustände mit Einheit sichern, Loggrenzen bei jedem Schreiber einhalten. | T09, T11–T13 einschließlich unterbrochenem Speichern. |
| 6 · Diagnose und Dokumentation angleichen | A01, Q04, S12, Z06, D01–D03. Schnittstellen abstimmen und geprüfte Profilwerte in Betriebsunterlagen übernehmen. | T02, T06, T08, T14 und erneuter Abgleich beider Profile. |

## Spätere Abnahme

Nach den isolierten Tests an einem getrennten Prüfstand die Kontaktpolarität, Startzustände, reale Schaltzeiten und Wiederanläufe überprüfen. Dabei GPIO-Befehl, Schütz und Förderwirkung getrennt beobachten. Unter wiederholten Netz- und Dateifehlern zusätzlich größten freien Heapblock, maximale Schleifenzeit, Resetgründe und Loggröße aufzeichnen. Ein bestandener Hosttest allein belegt keine Anlagenwirkung.

## Stand der Umsetzung aus Review 00–02

Die Häkchen beziehen sich auf die lokale Firmware. Die Tests am Gerät und die Zustellung an echte Empfänger stehen aus. Z03 und Z05 sind bis zur Durchsicht von 03 zurückgestellt.

- [x] A01 · UART in cm ab dem ersten Filterwert. Empfängerbeispiele angepasst.
- [x] S01, S02 · Handbetrieb mit Zeitlimit und Restzeitanzeige. Tagesprüfung bei Pumpenbetrieb überspringen.
- [x] S03, S05 · Bedienhinweis beim Simulationswechsel. Keine Zwangsabschaltung.
- [x] S04 · AHH allein löst Stufe 5 aus.
- [x] S07 · B nach fünf Minuten ohne Pegelrückgang zuschalten. Stufe 6 hat in der Automatik sofort Vorrang.
- [x] S09 · Zähler und POST verwenden die GPIO-Befehle.
- [x] S10 · Wiederanlauf bei Stufe 4 unverändert, im Hosttest geprüft.

## TODO zu Schritt 4

- [x] **S06 · Hysterese beim Abstieg von Stufe 6.** In `src/EvaluateSensor.cpp` in `SetAlarmState_from_level()` bei der Haltebedingung für Stufe 5 `alarmStateLevel == 5` durch `alarmStateLevel >= 5` ersetzen. Mit T06 prüfen, dass 190 cm zweimal direkt Stufe 5 ergeben.
- [x] **S08 · Alarmversand reparieren (P1).** Alte Sendeaufträge vor jeder Auswertung zurücksetzen. Bei jedem Wechsel auf Stufe 6 und beim Start oder Neustart mit Stufe 6 einmalig per E-Mail und WhatsApp alarmieren. Bei unveränderter Stufe keine Wiederholung. Handbetrieb im Text berücksichtigen und Rückgänge auf 5 oder 4 melden. Meldungstexte gemäß [S08](02_Steuerungslogik.md) mit [T07 und T07a](06_Testmatrix.md) prüfen.
- [x] **S11 · E-Mail-Betreff korrigieren (P1).** Den Betreff für jede Nachricht aus dem aktuellen Ereignis und Betriebsmodus neu bilden. Mit T07 prüfen, dass nach Testende ohne Neustart die erste echte Alarmmail die regulären Empfänger ohne den Betreffzusatz „Übung“ erreicht.

## TODO zu Schritt 6

- [x] **S12 · Rohdatenanzeige für AHHH korrigieren (P2).** Im Realbetrieb den unverdrahteten Kontakt als „nicht verfügbar“ anzeigen. In der Simulation `simVal_AHHH` anzeigen und als „simuliert“ kennzeichnen. Beide Ansichten mit T02 bei niedrigem und hohem Pegel prüfen.
