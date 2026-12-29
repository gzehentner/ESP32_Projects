# Testmatrix

**Durchgeführt** wurde eine statische Pfadprüfung mit ergänzender Modellrechnung. Die folgenden drei Rechnungen liefen im Arbeitsspeicher mit nachgebildeten Bedingungen aus src/EvaluateSensor.cpp 202–216, 243–296 und src/pumpControl.cpp 85. Sie prüfen die Herleitung unabhängig von der Hardware. Sie führen keinen kompilierten Firmwarecode aus.

| Modell | Beobachtung |
|---|---|
| Alle acht Bitsätze AHH, AH, AL in Binärreihenfolge 000 bis 111 | Stufen 5, 5, 2, 3, 4, 4, 2, 3. Nur 000 und 001 erreichen 5. |
| Aus 6 jeden ganzzahligen Pegel 0 bis 250 zweimal konstant anwenden | Genau bei 186 bis 193 cm unterscheiden sich die beiden Ergebnisse. Bei 190 cm folgen 4 und 5. |
| A an, B aus, Stufe 5, Zeit ab Timerbasis | Live 300000/359999/360000 ms und Dev 10000/10999/11000 ms liefern jeweils falsch, falsch, wahr für die Zeitbedingung. |

## Vorgeschlagene Regressionstests

Alle folgenden Tests sind **noch offen**. Zunächst Uhr, Flash, UART, Netzwerk, ADC und GPIO durch lokale Testdoppel ersetzen. Pro Schritt Messalter, Alarmquellen, Anforderung A/B, Zuordnung, finale Pins und Meldeereignisse erfassen. Bei offenen Sollwerten zuerst die verlinkte fachliche Entscheidung treffen.

| ID | Befunde | Reiz und Beobachtung | Abnahmekriterium nach Änderung |
|---|---|---|---|
| T01 | Z01, S10 | Kaltstart ohne WLAN bei aktiven AH/AHH. Reset in Haltestufe 4 mit zuvor laufender A. | Kein endloser Neustart. Lokale Ausgabe innerhalb F01 und Wiederanlauf nach F04. |
| T02 | S04, S12, D03 | Acht Kontaktmuster mit ADC normal, fehlend, fest, unter und über Bereich kombinieren. | Diagnose und Ersatzbetrieb gemäß F03. Kein erfundener AHHH-Kontakt. |
| T03 | S01–S03 | Stufen 3 bis 6 gegen Hand 00/01/10/11, Test 1, Pause, Test 2 und Automatik kreuzen. Auch Moduswechsel im Zyklus. | Beide Pins entsprechen F02. Simulation bleibt von Anlagenpins getrennt. |
| T04 | S07, D01 | Zeitpunkte aus Modell plus 5→4→5, Sprung auf 6 und Überlauf während A läuft. | B folgt der vereinbarten Frist F05. Stufe 6 ohne Timerwartezeit. |
| T05 | S05 | 150→200 cm bei Blockposition 0, 300 und 599 sowie Wechsel Simulation→real. | Frist F01 eingehalten, keine gemischten Blöcke. |
| T06 | S06, Q04 | Abstieg 6→190 cm zweimal, Relais 3 und 5. Danach 186→184 cm. | Keine künstliche Zwischenwarnung. Anzeige trennt Messwert und Alarm. |
| T07 | S08, S11, Z05 | 0→5, 3→6, 3→5→6 und 3→4→2. SMTP-Verbindung, Anmeldung oder Versand einzeln scheitern lassen. Übung beenden. | Ereignisse gemäß F06, keine alten Texte oder Übungsmarkierung im Realbetrieb. |
| T08 | Z02, Z06, Q01 | Sechs Transportfehler, HTTP 500, langsames SMTP, langsame UART und Flashpause während Pegelsprung. Simulation beenden. | Lokale Frist unabhängig vom Netz. Ablehnung sichtbar. Testflags zurückgesetzt. |
| T09 | S09, Z03, D01–D02 | Laufzeitdifferenz 20/21 in beiden Richtungen, Hand und Test, Neustart vor und nach Wechsel. | Zuordnung und gespeicherte Zeit gemäß F07. POST zeigt den wirksamen Befehl. |
| T10 | Z04, Q03 | UART-Text 0/63/64 Byte, unzulässige Länge 65, beide Hostnamen mit überwachten Puffergrenzen. | Gültige Texte vollständig, ungültige Länge abgewiesen, kein Schreibzugriff außerhalb. |
| T11 | Z07 | Mountfehler und unterbrochenes Schreiben bei vorhandener gültiger Konfiguration. | Daten bleiben wiederherstellbar, Störung sichtbar. |
| T12 | Z09, D02 | Nur Tagesmeldungen ohne POST bis über 2048 Byte, danach Logansicht mehrfach aufrufen. | Vereinbarte Dateigrenze und Speicherbudget eingehalten. |
| T13 | Z08 | Virtuelle Uhr von 0xFFFFFF00 über Null führen. Sende- und Empfangsalter verfolgen. | Keine verfrühte Sendung oder unrealistische Altersanzeige. |
| T14 | A01 | Vor erstem Filterblock, dann 190 cm an UART-Testempfänger. | Ungültigkeit erkennbar, danach 1900 mm bei bestehendem Vertrag. |
| T15 | Q02, Q05 | Sauberer Testaufbau ohne Board, zwei identische Abhängigkeitsauflösungen, absichtlich fehlschlagende Probe. | Beide bestehenden Fälle laufen, Fehler führt zu negativem Testergebnis, Versionen reproduzierbar. |
