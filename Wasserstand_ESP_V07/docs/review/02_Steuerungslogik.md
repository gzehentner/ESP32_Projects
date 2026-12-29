# 02 · Steuerungslogik und funktionale Risiken

Die Analyse folgt dem Signalweg im Live-Build (`platformio.ini:33–37`). Erst danach wurden die Aussagen in den bestehenden Dokumenten geprüft. Die Beispiele sind statisch hergeleitete Kontrollflüsse. Alle Testvorschläge verwenden virtuelle Zeit, simulierte Eingaben, aufgezeichnete GPIO-Befehle und lokale Versandattrappen. Eine 1 bezeichnet den Softwarebefehl. Relaispolarität, Verdrahtung, Förderleistung und externe Verriegelungen sind ungeprüft.

| Gesamtstufe | Automatik A/B | Einschränkung |
|---|---|---|
| 2 oder 3 | 0/0 | Löscht die bisherige Anforderung |
| 4 | unverändert | Zustand vor dem Eintritt entscheidet |
| 5 | A an, B nach Zeit oder bereits an | Zeit zählt auch während Stufe 4 bei laufendem A |
| 6 | 1/1 | Nur vom Analogpfad erreichbar |

Grundlage sind `src/EvaluateSensor.cpp:186–317`, `src/pumpControl.cpp:72–118,273–335` und `src/Wasserstand_V7.cpp:1038–1043`. Nach der Zuordnung A/B zu 1/2 entscheidet die Reihenfolge Handbetrieb, aktiver Pumpentest, Automatik über die Ausgänge. Die Testpause lässt die Automatik durch. Das Maximum der beiden Sensorstufen schützt vor einem einzelnen zu niedrigen Wert, soweit der andere Pfad die benötigte Stufe erreichen kann.

## S01 · Handbetrieb kann beide Ausgänge bei Höchstalarm dauerhaft abschalten

**P0 · Unklare Anforderung · Sicherheit hoch für die Priorität, offen für das zulässige Verhalten.**

`src/server.cpp:102–104,1052–1110` (`handleCommand`), `src/Wasserstand_V7.cpp:743–745` (`loop`), `src/pumpControl.cpp:273–292` (`manualPumpOperation`). Beim Aktivieren sind beide Handwerte zunächst null. Nach Übernahme in die Schleife verdrängen sie auch A/B = 1/1. Bricht die Bedienverbindung ab, gibt es keine zeitliche Rücknahme. Bei steigender Flut kann die automatische Förderung vollständig ausbleiben. Die Priorität ist in `docs/Pumpenausgaenge_GPIO32_GPIO33.md:33–49` ausdrücklich beschrieben.

**Vorschlag und Test.** Wartungssperre und zeitlich begrenzte Handbedienung fachlich trennen. Festlegen, wann ein automatischer Wiederanlauf zulässig ist. Handbetrieb bei Stufe 6 einschalten, Bedienverbindung verlieren und Ablauf sowie Rückkehr zur Automatik gegen die freigegebene Matrix prüfen.

## S02 · Täglicher Test verdrängt eine angeforderte Pumpe

**P0 · Designschwäche · Sicherheit hoch.**

`src/pumpControl.cpp:134–199,254–269,281–292` (`checkPump`, `checkDailyTrigger`, `manualPumpOperation`), `include/waterlevel_defines.h:325`. Bei Stufe 6 um 01:00 werden ohne Handbetrieb aus 1/1 nacheinander 1/0, 1/1 in der Pause und 0/1. Die aktiven Phasen enden erst nach jeweils mehr als 5 s und einem weiteren Schleifendurchlauf zur Auswertung. Bei Stufe 5 kann der Test die bereits laufende Hauptpumpe durch die andere ersetzen. Wenn diese ausfällt, entfällt zeitweise die gesamte Förderung.

**Vorschlag und Test.** Test bei Förderbedarf verschieben oder abbrechen. Stufe 6 vor und während jeder Phase setzen und lückenlos beide Ausgangsbefehle prüfen. Zusätzlich bei Stufe 5 beide Zuordnungen testen. Ein Reset innerhalb der Triggerminute setzt den Tagesspeicher zurück (`src/pumpControl.cpp:24`) und kann bei rechtzeitiger Zeitsynchronisation erneut auslösen.

## S03 · Simulation ersetzt reale Messungen und erreicht reale Ausgänge

**P0 · Designschwäche · Sicherheit hoch für den Softwarepfad, elektrische Folgen offen.**

`src/Wasserstand_V7.cpp:536,786–823,846–860,1038–1043` (`setup`, `loop`), `src/server.cpp:916–970,1145` (`handleCommand`), `src/EvaluateSensor.cpp:96–109,422–443` (`Current2Waterlevel`, `setPegelforSimulation`). Der Laufzeitschalter ist auch im Live-Build erreichbar. Die Schleife schaltet Sensorpins auf Ausgang und ersetzt Analogwerte durch den Testpegel. Die normale Pumpenausgabe bleibt aktiv. Ein simulierter niedriger Stand kann einen realen Anstieg verdecken, ein hoher Stand Pumpen anfordern. Bei extern getriebenen Leitungen hängt ein möglicher elektrischer Konflikt von der Beschaltung ab. Die Warnung in `docs/Test_und_Simulation.md:39–41` verhindert die Umschaltung nicht.

**Vorschlag und Test.** Simulation über virtuelle Eingaben und eine getrennte Ausgabeschicht führen. Im Live-Profil die Testbefehle sperren. Mit GPIO-Attrappen nachweisen, dass Testbefehle im Live-Profil weder Pinrichtung noch Messquelle ändern und ein reiner Simulationstest keine realen Stellbefehle ausgibt.

## S04 · Ungültige Messwerte und widersprüchliche Kontakte bleiben unerkannt

**P0 · Designschwäche · Sicherheit hoch für die Auswertung, reale Ausfallsignale offen.**

`src/Wasserstand_V7.cpp:581–596` (`setup`), `src/NoiascaCurrentLoop.cpp:89–92,161–172` (`getValueUnfiltered`), `src/EvaluateSensor.cpp:105–127,192–217,306–317` (`Current2Waterlevel`, `SetAlarmState_from_relais`, `calculateWorstCaseAlarmState`). Eine fehlgeschlagene ADC-Initialisierung wird protokolliert, aber kein Gültigkeitszustand weitergegeben. Liefert der ADC dauerhaft 0, wird der berechnete negative Pegel auf 0 begrenzt und nach dem Filterfenster als stabil behandelt. Bei AHH = 0, AH = 1 und AL = 1 ergibt der Relaispfad nur 3. Zusammen stoppen beide Anforderungen trotz aktivem AHH. Bei AH = 0 und AHH = 0 greift dagegen weiterhin Stufe 5. Umgekehrt kann ein dauerhaft zu hoher Rohwert den Maximalalarm festhalten.

**Vorschlag und Test.** Rohwert, Alter, Initialisierungsstatus und Kontaktplausibilität vor der Fusion bewerten. Zulässige Kombinationen und Rückfallbetrieb mit dem Anlagenverantwortlichen festlegen. Alle acht Kontaktmuster mit gültigem Pegel, Unterbereich, Überbereich und fehlendem Messwert kombinieren. Störung und Stellentscheidung separat prüfen.

## S05 · Das Blockmittel verzögert den Höchstalarm und vermischt Messquellen

**P1 · Designschwäche · Sicherheit hoch für die Zeituntergrenze, zulässige Reaktionszeit offen.**

`include/waterlevel_defines.h:181–204,218–226`, `src/EvaluateSensor.cpp:75–127,171–173` (`Current2Waterlevel`), `src/Wasserstand_V7.cpp:786–823,855–860` (`loop`). Live liegen zwischen zwei vollständigen Blöcken mindestens 600 × 101 ms = 60,6 s. Das erste Sample kann beim Start sofort anfallen. Ein Sprung von 150 auf 200 cm nach 300 Messungen ergibt zunächst 175 cm. Stufe 6 kommt erst nach weiteren 600 hohen Werten, also frühestens rund 91 s nach dem Sprung. Kontakte können vorher Stufe 5 liefern. Beim Verlassen der Simulation werden weder Teilsumme noch letzter Mittelwert verworfen. Ein künstlicher Pegel kann somit weiter auf die Automatik wirken.

**Vorschlag und Test.** Reaktionsfrist vereinbaren, schnelle validierte Schutzmessung von der Trendmittelung trennen und Quellenwechsel mit expliziter Gültigkeit behandeln. Sprünge an Blockposition 0, 300 und 599 sowie Wechsel in beide Richtungen mit virtueller Uhr prüfen.

## S06 · Beim Absinken aus Stufe 6 wird Stufe 5 übersprungen

**P2 · Nachgewiesener logischer Fehler · Sicherheit hoch.**

`src/EvaluateSensor.cpp:230–276,306–317,363–388` (`SetAlarmState_from_level`, `calculateWorstCaseAlarmState`, `prepareSendMail`), `include/waterlevel_defines.h:269–277`. Bei bisheriger Analogstufe 6 und 190 cm scheitern die beiden Prüfungen auf Stufe 5 am alten Zustand (weder kleiner noch gleich 5). Es folgt 4, beim nächsten Aufruf mit unverändertem Wert 5. Bei Relaisstufe ≤ 4 entstehen Warnung und erneuter Alarm. Die Pumpen bleiben dabei an. Bei Relaisstufe 5 maskiert die Maximumsbildung den Zwischenzustand.

**Vorschlag und Test.** Haltegrenze der Stufe 5 auch beim Abstieg von oben anwenden. Aus 6 die Werte 194, 193, 190, 185, 184 und 183 cm jeweils zweimal auswerten. Bei 190 cm muss die Folge nach Korrektur 5, 5 ergeben.

## S07 · Zeit bis zur Zusatzpumpe weicht vom Parameter ab

**P1 · Nachgewiesener logischer Fehler · Sicherheit hoch für die Berechnung, fachlicher Startpunkt offen.**

`src/pumpControl.cpp:72–118` (`controlPump`), `include/waterlevel_defines.h:307–315`. Ganzzahlige Division vor dem strikten Vergleich ergibt live erstmals bei 360 000 ms einen Quotienten größer 5, in Entwicklung bei 11 000 ms einen Quotienten größer 10. Gemessen wird ab dem letzten Aufruf mit A aus. Die reale Laufzeit kann kürzer sein, etwa nach langer Blockade vor dem Start. Bei unzureichender Förderleistung verzögert sich im regelmäßigen Betrieb die Unterstützung um fast eine Minute gegenüber fünf Minuten. Bei 5 → 4 → 5 zählt die Zeit in 4 weiter, da A eingeschaltet bleibt. Stufe 6 umgeht den Timer.

**Vorschlag und Test.** Festlegen, ob durchgehende Alarmdauer oder Laufzeit von A zählt. Den gewählten Zustandsübergang speichern und die Millisekundendifferenz direkt mit der Frist vergleichen. Live 299 999, 300 000, 359 999 und 360 000 ms sowie Unterbrechung durch 4 und Überlauf der Uhr prüfen.

## S08 · Höchstalarm kann ohne Nachricht bleiben oder eine alte Nachricht wiederholen

**P1 · Nachgewiesener logischer Fehler · Sicherheit hoch.**

`src/EvaluateSensor.cpp:335–413` (`prepareSendMail`), `src/Wasserstand_V7.cpp:248,858–869,924–940` (`loop`). Für 6 fehlt ein eigener Anstiegszweig. Bei 3 → 6 mit zuvor inaktivem Versand entsteht keine Meldung. Bei 3 → 5 → 6 in direkt aufeinanderfolgenden Schleifen bleiben Versandflag und Text von 5 bestehen. Entsprechend kann 3 → 4 → 2 die Warnung wiederholen. Ein unveränderter Zwischenzyklus löscht das Flag. Beim Start mit bereits aktiven Kontakten 0 → 5 → 5 wird bewusst keine Meldung erzeugt. Ob dies nach Stromausfall zulässig ist, bleibt offen.

**Vorschlag und Test.** Pro Auswertung ein neues, standardmäßig leeres Meldeereignis bilden. Erstzustand und alle Sprünge einschließlich direkter Entwarnung abstimmen. Die genannten Folgen jeweils mit und ohne konstanten Zwischenzyklus ausführen und Anzahl, Zielstufe sowie Text prüfen.

## S09 · Laufzeit und Fernstatus folgen der Automatik auch bei abweichenden Ausgängen

**P2 · Designschwäche · Sicherheit hoch.**

`src/pumpControl.cpp:39–68,273–335` (`measureOperatingTime`, `manualPumpOperation`, `selectPump`), `src/Wasserstand_V7.cpp:1038–1043` (`loop`), `src/ProjClient.cpp:164–181` (`sendPost`). Bei Stufe 6 und Hand-Aus zählen beide Automatikwerte weiter. Bei Stufe 2 und Hand-Ein zählt keiner. Dieselben Automatikwerte werden als Pumpenstatus übertragen. Zudem wird das gesamte Zeitintervall nur anhand seines Endzustands vor der Neuzuordnung verbucht. Kurze Einsätze zwischen den Zählpunkten können fehlen. Überschreitet die Differenz 20 Einheiten, darf die Zuordnung auch während laufender Einzelanforderung wechseln. Das kann die falsche Pumpe bevorzugen und die Ferndiagnose täuschen.

**Vorschlag und Test.** Automatikbedarf, ausgegebenen Befehl und gegebenenfalls Laufbestätigung getrennt führen. Schaltzeiten mit Restmillisekunden bilanzieren. Hand-Aus, Testlauf, kurze Impulse und Zählerdifferenzen 20/21 bei laufender A mit dem GPIO-Protokoll abgleichen. Zulässigkeit eines Wechsels unter Last klären.

## S10 · Nach Neustart geht der Haltezustand verloren

**P1 · Unklare Anforderung · Sicherheit hoch für den Zustandsverlust.**

`src/Wasserstand_V7.cpp:407–409,514–517,665,1274–1285` (Initialisierung, `setup`, `getSetupIni`), `src/pumpControl.cpp:91–117` (`controlPump`). Nach 5 → 4 läuft A weiter. Fällt jetzt der Strom aus, starten die Anforderungen mit null. Die gespeicherten Zähler und die Zuordnung stellen den bisherigen Bedarf nicht wieder her. Bei weiterhin 4 bleibt die Förderung aus, bis wieder mindestens 5 erreicht wird. Bei direkt erkanntem Zustand 5 wird A erneut angefordert, die bisherige Wartezeit von B ist jedoch verloren.

**Vorschlag und Test.** Wiederanlaufregel anhand gültiger aktueller Messungen und möglicher Wartungssperren definieren. Dieselbe Eingangsfolge 5 → 4 mit und ohne Reset vergleichen, anschließend Start bei 5 und 6 mit verzögerter Analogmessung prüfen.

## S11 · Übungshinweis bleibt nach dem Test erhalten

**P1 · Nachgewiesener Programmierfehler · Sicherheit hoch.**

`src/server.cpp:1031–1048` (`handleCommand`), `src/EvaluateSensor.cpp:54–55,343–367` (`prepareSendMail`), `src/Wasserstand_V7.cpp:879–890` (`loop`). Das globale Betreffpräfix wird bei aktiviertem Testversand gesetzt und beim Zurückschalten nicht geleert. Selbst bei wieder regulärer Empfängerauswahl kann ein echter Alarm bis zum Neustart als Übung erscheinen. Der Effekt betrifft den E-Mail-Betreff.

**Vorschlag und Test.** Betreff aus dem aktuellen Ereignis und Modus lokal aufbauen. Testversand aktivieren, einen Auswertungszyklus durchführen, Testversand und Simulation beenden und beim nächsten Alarm Empfänger sowie Betreff prüfen.

## S12 · Rohdatenanzeige meldet AHHH dauerhaft aktiv

**P2 · Nachgewiesener Programmierfehler · Sicherheit hoch für das erzeugte HTML.**

`src/server.cpp:60,213–241,367–371` (`handlePage`), `src/EvaluateSensor.cpp:186–195,422–430` (`SetAlarmState_from_relais`, `setPegelforSimulation`). Die globale Variable `val_AHHH` bleibt null. Die HTML-Ausgabe deutet null als aktiv. Die Simulation verwendet separat `simVal_AHHH`. Somit kann die Rohdatenansicht bei niedrigem Stand einen aktiven Höchstkontakt suggerieren. Das erzeugt keinen direkten Pumpenbefehl.

**Vorschlag und Test.** Nicht erfasste Kontakte als nicht verfügbar kennzeichnen und simulierte Anzeigen explizit trennen. Bei niedrigem und hohem Pegel generiertes HTML gegen die tatsächliche Datenquelle prüfen.

## Abgleich mit den Betriebsunterlagen

Die Priorität und das Halten in Stufe 4 entsprechen `docs/Pumpenausgaenge_GPIO32_GPIO33.md:33–49,127–134`. Die Zeitangaben dort in Zeilen 136–163 eignen sich wegen abweichender Live-Parameter nicht als Testgrundlage. `docs/Alarmierung_und_Benachrichtigung.md:21–32` beschreibt die unterdrückte erste Nachricht, lässt Sprünge und Stufe 6 offen. Die Aussagen zur Simulation in `docs/Test_und_Simulation.md:9–16,39–41` bestätigen den Eingriff in GPIOs. Keine dieser Beschreibungen entscheidet, welche Priorität bei Hochwasser und gleichzeitiger Wartung fachlich zulässig ist.
