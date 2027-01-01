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
| T01 | Z01, S10 | Kaltstart ohne WLAN bei aktiven AH/AHH. Reset in Haltestufe 4 mit zuvor laufender A. | Kein endloser Neustart. Lokale Ausgabe innerhalb F01. Bei 5 → 4 ohne Reset läuft A weiter. Nach Reset bei 4 bleibt A aus und wird bei Stufe 5 wieder angefordert (F04). |
| T02 | S04, S12, D03 | Acht Kontaktmuster mit ADC normal, fehlend, fest, unter und über Bereich kombinieren. AHHH bei niedrigem und hohem Pegel im Realbetrieb und in der Simulation prüfen. | Bei AHH/AH/AL = 0/1/1 und fehlerhaft niedrigem Analogwert in der Automatik einen Pumpenstart prüfen. Diagnose und Ersatzbetrieb gemäß F03. AHHH im Realbetrieb als „nicht verfügbar“ anzeigen. In der Simulation den Wert aus `simVal_AHHH` als „simuliert“ kennzeichnen. |
| T03 | S01–S03 | Stufen 3 bis 6 gegen Hand 00/01/10/11, Test 1, Pause, Test 2 und Automatik kreuzen. Auch Moduswechsel im Zyklus. | Bei aktivem Handbetrieb folgen beide Pins immer den Handbefehlen (F02). Simulation bleibt von Anlagenpins getrennt. |
| T03a | S02 | Zum Prüftermin nur Pumpe 1, nur Pumpe 2 oder beide laufen lassen. Letzte Pumpe noch in der Triggerminute abschalten. Beim nächsten Termin stehen beide still. | Kein Test während des Pumpbetriebs oder unmittelbar danach. Die Tagesprüfung startet erst zum nächsten regulären Termin. |
| T03b | S01 | Virtuelle Uhr verwenden. Bei Stufe 6 Hand-Aus wählen. Bei 05:01 und 05:00 Anzeige prüfen, dann beide Pumpentasten einzeln ein und aus schalten. Webseite neu laden. | Rot blinkend ab 05:00. Jeder Pumpenbefehl setzt auf 60:00 zurück. Neuladen ändert die Frist nicht. Handbefehle behalten Vorrang. |
| T03c | S01 | Hand-Aus bei Stufe 6 ohne Pumpentest. Browser schließen, WLAN trennen, bis kurz vor und genau bis zum Ablauf vorspulen. Auch über millis()-Überlauf, mit manuellem Abbruch und mit Neustart prüfen. | Bis zum Ablauf bleiben beide Ausgänge aus. Bei Ablauf oder Abbruch beide Handfreigaben löschen und bei Stufe 6 beide Pumpen anfordern. Nach Neustart ist Handbetrieb aus. |
| T04 | S07, D01 | A bei 190 cm starten. Bei Stufe 5 nach 4:59 und 5:00 Minuten getrennt mit 188, 190 und 192 cm prüfen. Zusätzlich nach zwei Minuten auf 6 wechseln. | Vor 5:00 bleibt B in Stufe 5 aus. Bei 5:00 bleibt B nur bei 188 cm aus. Bei 190 und 192 cm startet B. Stufe 6 fordert beide sofort an. |
| T04a | S07 | Stufe 5, A startet bei 190 cm. Nach 3 Minuten Rückgang auf 188 cm, danach konstant. Wiederholen mit weiterem Rückgang auf 187 cm in Minute 6. | B startet im ersten Fall nach insgesamt 8 Minuten, im zweiten nach 11 Minuten. Stufe 6 hat weiterhin sofort Vorrang. |
| T05 | S05 | 150→200 cm bei Blockposition 0, 300 und 599 sowie Wechsel zwischen Simulation und Realbetrieb in beide Richtungen. | Frist F01 prüfen. Pumpenzustände unmittelbar vor und nach dem Wechsel protokollieren. Gewünscht ist jeweils Stillstand beider Pumpen. Gemischte Messblöcke sind zulässig. |
| T06 | S06, Q04 | Jeweils aus Analogstufe 6 die Werte 194, 193, 190, 185, 184 und 183 cm zweimal prüfen, mit Relaisstufe 3 und 5. Zusätzlich 186→184 cm. | Analogstufen in beiden Durchläufen jeweils 6, 5, 5, 5, 5, 4. Bei 190 cm keine künstliche Zwischenwarnung. Anzeige trennt Messwert und Alarm. |
| T07 | S08, S11, Z05 | 0→5, 3→6, 3→5→6 und 3→4→2. SMTP-Verbindung, Anmeldung oder Versand einzeln scheitern lassen. Nach einem Testversand Testmodus und Simulation beenden. Ohne Neustart einen regulären Alarm auslösen. | Bei jedem der drei SMTP-Fehler WhatsApp-Versuch für die aktuelle Meldung nachweisen. Ereignisse gemäß F06, keine alten Texte. Die erste reguläre Alarmmail geht an die regulären Empfänger und trägt keinen Zusatz „Übung“ im Betreff. |
| T07a | S08 | Start und Neustart bei 6, 3→6, 4→6, 5→6, 6→6, 6→5→6 und 6→4 in Automatik und Handbetrieb. | Je Eintritt und Start bei 6 ein Höchstalarm je Kanal mit passendem Text gemäß S08. Keine Wiederholung bei unveränderter Stufe. Bei Rückgang die neue Stufe melden. |
| T08 | Z02, Z06, Q01 | Sechs Transportfehler, HTTP 500, langsames SMTP, langsame UART und Flashpause während Pegelsprung. Simulation beenden. | Lokale Frist unabhängig vom Netz. Ablehnung sichtbar. Testflags zurückgesetzt. |
| T09 | S09, Z03, D01–D02 | Laufzeitdifferenz 20/21 in beiden Richtungen, Hand und Test, Neustart vor und nach Wechsel. | Bei deleteSetupFile = 0 gespeicherte Werte übernehmen, bei 1 nach erfolgreichem Löschen Zuordnung und Zähler auf null setzen. Zähler und POST folgen den GPIO-Befehlen einschließlich Handbetrieb und Test. |
| T10 | Z04, Q03 | UART-Text 0/63/64 Byte, unzulässige Länge 65, beide Hostnamen mit überwachten Puffergrenzen. | Gültige Texte vollständig, ungültige Länge abgewiesen, kein Schreibzugriff außerhalb. |
| T11 | Z07 | Mountfehler und unterbrochenes Schreiben bei vorhandener gültiger Konfiguration. | Daten bleiben wiederherstellbar, Störung sichtbar. |
| T12 | Z09, D02 | Nur Tagesmeldungen ohne POST bis über 2048 Byte, danach Logansicht mehrfach aufrufen. | Vereinbarte Dateigrenze und Speicherbudget eingehalten. |
| T13 | Z08 | Virtuelle Uhr von 0xFFFFFF00 über Null führen. Sende- und Empfangsalter verfolgen. | Keine verfrühte Sendung oder unrealistische Altersanzeige. |
| T14 | A01 | Vor erstem Filterblock, dann 190 cm an UART-Testempfänger. | Ungültigkeit erkennbar, danach 190 cm am Empfänger. |
| T15 | Q02, Q05 | Sauberer Testaufbau ohne Board, zwei identische Abhängigkeitsauflösungen, absichtlich fehlschlagende Probe. | Beide bestehenden Fälle laufen, Fehler führt zu negativem Testergebnis, Versionen reproduzierbar. |
