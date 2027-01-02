# 02 · Steuerungslogik und funktionale Risiken

**Stand 01.01.2027.** Die ursprünglichen Befunde mit ihren damaligen Zeilennummern dienen als Vergleich. Der lokale Firmwarestand enthält die bestätigten Änderungen. Die [Pumpendokumentation](../Pumpenausgaenge_GPIO32_GPIO33.md) beschreibt den aktuellen Ablauf. Prüfstand und echte Zustellung sind noch offen.

Die Analyse folgt dem Signalweg im Live-Build (`platformio.ini:33–37`). Erst danach wurden die Aussagen in den bestehenden Dokumenten geprüft. Die Beispiele sind statisch hergeleitete Kontrollflüsse. Alle Testvorschläge verwenden virtuelle Zeit, simulierte Eingaben, aufgezeichnete GPIO-Befehle und lokale Versandattrappen. Eine 1 bezeichnet den Softwarebefehl. Relaispolarität, Verdrahtung, Förderleistung und externe Verriegelungen sind ungeprüft.

| Gesamtstufe | Automatik A/B | Einschränkung |
|---|---|---|
| 2 oder 3 | 0/0 | Löscht die bisherige Anforderung |
| 4 | unverändert | Zustand vor dem Eintritt entscheidet |
| 5 | A an, B nach fünf Minuten ohne Pegelrückgang oder bereits an | Jeder Rückgang startet die Frist neu |
| 6 | 1/1 | Nur vom Analogpfad erreichbar |

Grundlage sind `src/EvaluateSensor.cpp:186–317`, `src/pumpControl.cpp:72–118,273–335` und `src/Wasserstand_V7.cpp:1038–1043`. Nach der Zuordnung A/B zu 1/2 entscheidet die Reihenfolge Handbetrieb, aktiver Pumpentest, Automatik über die Ausgänge. Die Testpause lässt die Automatik durch. Das Maximum der beiden Sensorstufen schützt vor einem einzelnen zu niedrigen Wert, soweit der andere Pfad die benötigte Stufe erreichen kann.

## S01 · Vorrang und zeitliche Begrenzung des Handbetriebs

**Priorität geklärt. Der aktive Handbetrieb übersteuert alle anderen Pumpenbefehle, auch beim Pumpentest und bei Stufe 6.**

`src/server.cpp:102–104,1052–1110` (`handleCommand`), `src/Wasserstand_V7.cpp:743–745` (`loop`), `src/pumpControl.cpp:273–292` (`manualPumpOperation`). Beim Aktivieren sind beide Handwerte zunächst null. Nach Übernahme in die Schleife verdrängen sie auch A/B = 1/1. Im ursprünglichen Stand gab es keine zeitliche Rücknahme. Bei steigender Flut kann die automatische Förderung vollständig ausbleiben. Die Priorität ist in `docs/Pumpenausgaenge_GPIO32_GPIO33.md:33–49` ausdrücklich beschrieben.

**Umgesetzt.** Der ESP überwacht eine gemeinsame Frist für beide Pumpen. Die Dauer ist in `waterlevel_defines.h` einstellbar und beträgt standardmäßig 60 Minuten. Die Zeitmessung erfolgt lokal mit `millis()` und überlaufsicherer Differenzbildung, unabhängig von Browser, WLAN und Zeitsynchronisation.

- Einschalten des Handbetriebs startet die Frist. Jeder angenommene manuelle Schaltbefehl für Pumpe 1 oder 2 startet sie erneut. Seitenaufrufe und Statusabfragen verlängern sie nicht.
- Beim manuellen Beenden oder beim Ablauf beide Handfreigaben löschen und die reguläre Steuerung unmittelbar neu auswerten. Nach einem Neustart in Automatik beginnen.
- Die Webseite zeigt die verbleibende Zeit als Minuten und Sekunden an. Ab 05:00 blinkt die Anzeige rot. Bei Rückkehr zur Automatik endet die Anzeige.
- Eine LED und eine WhatsApp-Nachricht bei automatischer Rückstellung bleiben optionale spätere Erweiterungen.

**Folgen.** Hand-Aus kann selbst bei Stufe 6 bis zum Ablauf die Förderung verhindern. Danach können Pumpen selbsttätig anlaufen. Der Handbetrieb eignet sich daher nicht als Wartungssperre. Siehe [Bedienablauf](../Pumpenausgaenge_GPIO32_GPIO33.md) und [Prüffälle T03b und T03c](06_Testmatrix.md).

## S02 · Täglicher Test verdrängt eine angeforderte Pumpe

**P0 · Designschwäche · Sicherheit hoch.**

`src/pumpControl.cpp:134–199,254–269,281–292` (`checkPump`, `checkDailyTrigger`, `manualPumpOperation`), `include/waterlevel_defines.h:325`. Bei Stufe 6 um 01:00 werden ohne Handbetrieb aus 1/1 nacheinander 1/0, 1/1 in der Pause und 0/1. Die aktiven Phasen enden erst nach jeweils mehr als 5 s und einem weiteren Schleifendurchlauf zur Auswertung. Bei Stufe 5 kann der Test die bereits laufende Hauptpumpe durch die andere ersetzen. Wenn diese ausfällt, entfällt zeitweise die gesamte Förderung.

**Umgesetzt.** Bei Handbetrieb und automatischer Anforderung entfällt die Prüfung ebenfalls. Ein laufender Test wird in diesen Fällen abgebrochen. Läuft zum Prüftermin mindestens eine Pumpe, entfällt die Tagesprüfung für diesen Tag. Die Steuerung holt sie beim Abschalten der letzten Pumpe nicht nach. Erst beim nächsten regulären Prüftermin nach Ende des Pumpbetriebs findet die Tagesprüfung wieder statt.

**Test.** Stufe 6 vor und während jeder Phase setzen und lückenlos beide Ausgangsbefehle prüfen. Zusätzlich bei Stufe 5 beide Zuordnungen testen. Ein Reset innerhalb der Triggerminute setzt den Tagesspeicher zurück (`src/pumpControl.cpp:24`) und kann bei rechtzeitiger Zeitsynchronisation erneut auslösen.

## S03 · Simulation ersetzt reale Messungen und erreicht reale Ausgänge

**P0 · Designschwäche · Sicherheit hoch für den Softwarepfad.**

`src/Wasserstand_V7.cpp:536,786–823,846–860,1038–1043` (`setup`, `loop`), `src/server.cpp:916–970,1145` (`handleCommand`), `src/EvaluateSensor.cpp:96–109,422–443` (`Current2Waterlevel`, `setPegelforSimulation`). Der Laufzeitschalter ist auch im Live-Build erreichbar. Die Schleife schaltet Sensorpins auf Ausgang und ersetzt Analogwerte durch den Testpegel. Die normale Pumpenausgabe bleibt aktiv. Ein simulierter niedriger Stand kann einen realen Anstieg verdecken, ein hoher Stand Pumpen anfordern. Nach Angabe des Betreibers können die Relais-Eingänge bei der vorhandenen Beschaltung ohne elektrische Folgen als Ausgänge betrieben werden. Die Warnung in `docs/Test_und_Simulation.md:39–41` verhindert die Umschaltung nicht.

**Vorschlag und Test.** Simulation über virtuelle Eingaben und eine getrennte Ausgabeschicht führen. Im Live-Profil die Testbefehle sperren. Mit GPIO-Attrappen nachweisen, dass Testbefehle im Live-Profil weder Pinrichtung noch Messquelle ändern und ein reiner Simulationstest keine realen Stellbefehle ausgibt.

## S04 · Ungültige Messwerte und widersprüchliche Kontakte bleiben unerkannt

**P0 · Designschwäche · Sicherheit hoch für die Auswertung, reale Ausfallsignale offen.**

`src/Wasserstand_V7.cpp:581–596` (`setup`), `src/NoiascaCurrentLoop.cpp:89–92,161–172` (`getValueUnfiltered`), `src/EvaluateSensor.cpp:105–127,192–217,306–317` (`Current2Waterlevel`, `SetAlarmState_from_relais`, `calculateWorstCaseAlarmState`). Eine fehlgeschlagene ADC-Initialisierung wird protokolliert, aber kein Gültigkeitszustand weitergegeben. Liefert der ADC dauerhaft 0, wird der berechnete negative Pegel auf 0 begrenzt und nach dem Filterfenster als stabil behandelt. Bei AHH = 0, AH = 1 und AL = 1 ergibt der Relaispfad nur 3. Zusammen stoppen beide Anforderungen trotz aktivem AHH. Bei AH = 0 und AHH = 0 greift dagegen weiterhin Stufe 5. Umgekehrt kann ein dauerhaft zu hoher Rohwert den Maximalalarm festhalten.

**Umgesetzt.** In der Automatik kann AHH allein einen Pumpenstart auslösen, auch wenn AH inaktiv ist und der Analogwert fehlerhaft niedrig bleibt. Der Handbetrieb behält Vorrang (S01).

**Vorschlag und Test.** Rohwert, Alter, Initialisierungsstatus und Kontaktplausibilität vor der Fusion bewerten. Zulässige Kombinationen und Rückfallbetrieb mit dem Anlagenverantwortlichen festlegen. Alle acht Kontaktmuster mit gültigem Pegel, Unterbereich, Überbereich und fehlendem Messwert kombinieren. Störung und Stellentscheidung separat prüfen.

## S05 · Das Blockmittel verzögert den Höchstalarm und vermischt Messquellen

**Der Betreiber akzeptiert die Filterverzögerung und bewertet die Vermischung von simulierten und realen Messwerten als unkritisch.**

`include/waterlevel_defines.h:181–204,218–226`, `src/EvaluateSensor.cpp:75–127,171–173` (`Current2Waterlevel`), `src/Wasserstand_V7.cpp:786–823,855–860` (`loop`). Live liegen zwischen zwei vollständigen Blöcken mindestens 600 × 101 ms = 60,6 s. Das erste Sample kann beim Start sofort anfallen. Ein Sprung von 150 auf 200 cm nach 300 Messungen ergibt zunächst 175 cm. Stufe 6 kommt erst nach weiteren 600 hohen Werten, also frühestens rund 91 s nach dem Sprung. Kontakte können vorher Stufe 5 liefern. Beim Verlassen der Simulation werden weder Teilsumme noch letzter Mittelwert verworfen. Ein künstlicher Pegel kann somit weiter auf die Automatik wirken.

**Vorschlag und Test.** Die bestehende Mittelwertbildung beibehalten. Beim Wechsel zwischen Simulation und Realbetrieb sollten möglichst beide Pumpen unmittelbar vor und nach dem Umschalten stillstehen. Das ist ein Bedienwunsch und kein Befehl zum Abschalten laufender Pumpen. Sprünge an Blockposition 0, 300 und 599 sowie Wechsel in beide Richtungen mit virtueller Uhr prüfen.

## S06 · Beim Absinken aus Stufe 6 wird Stufe 5 übersprungen

**P2 · Nachgewiesener logischer Fehler · Sicherheit hoch.**

`src/EvaluateSensor.cpp:230–276,306–317,363–388` (`SetAlarmState_from_level`, `calculateWorstCaseAlarmState`, `prepareSendMail`), `include/waterlevel_defines.h:269–277`. Bei bisheriger Analogstufe 6 und 190 cm scheitern die beiden Prüfungen auf Stufe 5 am alten Zustand (weder kleiner noch gleich 5). Es folgt 4, beim nächsten Aufruf mit unverändertem Wert 5. Bei Relaisstufe ≤ 4 entstehen Warnung und erneuter Alarm. Die Pumpen bleiben dabei an. Bei Relaisstufe 5 maskiert die Maximumsbildung den Zwischenzustand.

**Umgesetzt.** In `SetAlarmState_from_level()` nur die Haltebedingung von `alarmStateLevel == 5` auf `alarmStateLevel >= 5` ändern. Die Hysterese bleibt bei 2 cm. Aus 6 die Werte 194, 193, 190, 185, 184 und 183 cm jeweils zweimal auswerten. Bei 190 cm muss die Folge nach Korrektur 5, 5 ergeben.

## S07 · Zusatzpumpe B einschalten, wenn A den Pegel nicht senkt

**P1 · Ursprüngliches Verhalten.** Bei anhaltender Stufe 5 entscheidet bisher nur die Zeit. Der Code prüft auf mehr als fünf volle Minuten. Deshalb fordert die Automatik B erst nach sechs Minuten an, selbst wenn der Pegel bereits sinkt.

**Umgesetzt.** Pumpe A muss den Pegel senken. Ein gleichbleibender Pegel reicht nicht aus. Die Beobachtungszeit beginnt mit dem Einschalten von A. Jeder gemessene Pegelrückgang startet die fünf Minuten im Minutenraster neu.

| Situation bei laufender A und ausgeschalteter B | Reaktion der Automatik |
|---|---|
| Stufe 5, aktuelle Beobachtungszeit läuft noch | A läuft allein weiter. |
| Stufe 5, Pegel sinkt | B bleibt aus. Neue fünf Minuten beginnen. |
| Stufe 5, fünf volle Minuten ohne Pegelrückgang | B zuschalten. |
| Stufe 6, auch schon nach zwei Minuten oder beim Neustart | Sofort beide Pumpen anfordern. |

**Messgrundlage.** Jede Abnahme des gefilterten Zentimeterwerts gegenüber dem vorigen Wert setzt die Frist zurück. Ohne neuen Messwert läuft sie weiter. Nach Handbetrieb beginnt für eine noch nicht angeforderte B eine neue Frist. Im Entwicklungsprofil beträgt sie zehn Sekunden.

**Beispiel.** A startet bei 190 cm. Nach fünf Minuten bleibt B bei 188 cm aus. Bei 190 oder 192 cm schaltet B zu. In allen drei Fällen liegt weiterhin Stufe 5 vor. Die Alarmstufe allein reicht für diese Entscheidung also nicht aus.

**Beispiel für einen späteren Stillstand.** A startet um 12:00 Uhr bei 190 cm. Um 12:03 Uhr sinkt der Pegel auf 188 cm und bleibt dort. B startet um 12:08 Uhr. Ein weiterer Rückgang um 12:06 Uhr würde den frühesten Start in Stufe 5 auf 12:11 Uhr verschieben.

**Wenige Schaltzyklen.** Die bisherige Abschaltregel bleibt erhalten. Nach dem Zuschalten laufen beide Pumpen in Stufe 5 und 4 weiter. Erst bei Stufe 3 oder darunter schaltet die Automatik beide aus.

[Zeitberechnung](../../src/pumpControl.cpp#L72) · [Zeitvorgaben](../../include/waterlevel_defines.h#L307)

## S08 · Bei Stufe 6 fehlt die passende Alarmmeldung

**P1 · Fehler bei der Auswahl der Meldung.** Für Stufe 6 gibt es bisher keinen eigenen Meldungstext. Bei einem direkten Sprung von 3 auf 6 kann die Nachricht ganz ausbleiben. Bei 3 → 5 → 6 in aufeinanderfolgenden Durchläufen kann stattdessen der Alarm für Stufe 5 zweimal versendet werden. Der alte Sendeauftrag bleibt aktiv. So kann auch bei 3 → 4 → 2 die Warnung für Stufe 4 erneut erscheinen.

**Umgesetzt für E-Mail und WhatsApp.** Bei fehlendem WLAN bleibt ein anstehender Höchstalarm bis zur Verbindung vorgemerkt, solange Stufe 6 besteht. Die SMTP-Abhängigkeit Z05 bleibt offen.

| Ereignis | Gewünschte Meldung |
|---|---|
| Wechsel auf 6, auch im Handbetrieb oder nach einem Rückgang | Einmal Höchstalarm je Kanal |
| Stufe bleibt auf 6 | Keine Wiederholung |
| Erste Auswertung nach Start oder Neustart ergibt 6 | Höchstalarm senden. Eine Doppelmeldung nach Neustart ist akzeptiert. |
| 6 → 5 | „Rückgang auf Alarmstufe 5“ |
| 6 → 4 | „Rückgang auf Warnstufe 4“ |

**Meldungstext im Automatikbetrieb**

> **HÖCHSTALARM – Wasserstand Zehentner**  
> Der Wasserstand hat Alarmstufe 6 erreicht.  
> Beide Pumpen werden automatisch angefordert.  
> Bitte Pumpenbetrieb umgehend überprüfen.

**Im Handbetrieb** den Satz zur automatischen Anforderung durch diesen Hinweis ersetzen.

> **Achtung, Handbetrieb aktiv!** Die Handbefehle übersteuern die Automatik. Bitte Stellung beider Pumpen prüfen.

**Umsetzung und Prüfung T07/T07a.** Jeden Durchlauf ohne alten Sendeauftrag beginnen. Die Folgen oben mit und ohne zusätzlichen Durchlauf bei unveränderter Stufe prüfen. Anzahl und Text der Nachrichten vergleichen. Offen bleiben die direkte Entwarnung und weitere Startfälle, etwa ein Neustart bei Stufe 5. Derzeit bleibt es dann still.

[Meldung vorbereiten](../../src/EvaluateSensor.cpp#L340) · [Versand](../../src/Wasserstand_V7.cpp#L951)

## S09 · Laufzeitzähler und Webserver können den falschen Pumpenzustand zeigen

**P2 · Frühere Datenquelle.** Beide verwenden die Anforderung der Automatik. Handbetrieb und Pumpentest können den Schaltbefehl danach noch ändern.

| Beispiel | Befehl am Ausgang | Was Zähler und Webserver derzeit melden |
|---|---|---|
| Stufe 6, beide Pumpen von Hand ausgeschaltet | Beide aus | Beide Zähler laufen weiter, beide Pumpen erscheinen als eingeschaltet. |
| Stufe 2, Pumpe 1 von Hand eingeschaltet | Pumpe 1 ein | Der Zähler für Pumpe 1 steht, der Webserver zeigt sie als ausgeschaltet. |

**Umgesetzt.** Für Laufzeiten und Datenübertragung (POST) die letzten Schaltbefehle für GPIO32 und GPIO33 aus `lastPumpOutputs()` verwenden. Das zeigt, was der ESP geschaltet hat. Ob der Motor läuft, kann er ohne Rückmeldung nicht erkennen.

Zählintervalle, Pumpenwechsel, Speicherung und POST-Format bleiben unverändert. Kurze Einsätze zwischen zwei Zählungen können weiterhin fehlen. Bei mehr als 20 Zeiteinheiten Unterschied darf die Hauptpumpe auch während der Förderung wechseln.

**Prüfung T09.** Zähler und POST in Automatik, Handbetrieb und Pumpentest mit den aufgezeichneten GPIO-Befehlen vergleichen.

[Laufzeitzähler](../../src/pumpControl.cpp#L39) · [Schaltbefehle](../../src/pumpControl.cpp#L273) · [POST](../../src/ProjClient.cpp#L164)

## S10 · Nach einem Stromausfall bleibt die Hauptpumpe bei Stufe 4 aus

**Geklärt · Bestehendes Verhalten akzeptiert.** Stufe 4 behält den bisherigen Pumpenzustand bei. Nach einem Neustart kennt der ESP diesen Zustand nicht mehr.

| Gleicher Pegelverlauf | Verhalten der Automatik |
|---|---|
| Stufe 5 → 4 ohne Neustart | Hauptpumpe A bleibt eingeschaltet. |
| Stufe 5 → 4, dann Neustart bei Stufe 4 | A bleibt aus, bis mindestens Stufe 5 erreicht wird. |

Bei einem Neustart auf Stufe 5 fordert die Automatik A wieder an. Die Wartezeit für B beginnt von vorn. Gespeicherte Betriebszeiten und Pumpenzuordnung ändern daran nichts.

**Entscheidung (F04).** Nach einem Stromausfall darf A bei Stufe 4 ausgeschaltet bleiben, auch wenn sie zuvor lief. Die Steuerung muss den früheren Pumpenzustand nicht wiederherstellen.

**Prüfung T01.** Beide Fälle aus der Tabelle vergleichen. Zusätzlich bei Stufe 5 und 6 mit verzögertem Analogwert starten.

[Pumpensteuerung](../../src/pumpControl.cpp#L91) · [Gespeicherte Werte](../../src/Wasserstand_V7.cpp#L1357)

## S11 · Ein echter Alarm kann im E-Mail-Betreff als „Übung“ erscheinen

**P1 · Fehler im Betreff.** Beim Testversand setzt die Software den Zusatz „Übung - “. Nach dem Test bleibt er bis zum Neustart erhalten. So können die regulären Empfänger einen echten Alarm für eine Übung halten.

**Umgesetzt · Prüfung (T07).** Den Betreff für jede Nachricht aus dem aktuellen Betriebsmodus neu bilden. Den Testversand einen Durchlauf lang aktivieren, dann Testversand und Simulation beenden. Beim nächsten Alarm müssen die regulären Empfänger eine E-Mail ohne „Übung“ erhalten.

[Betreff erstellen](../../src/EvaluateSensor.cpp#L348) · [Versand](../../src/Wasserstand_V7.cpp#L958)

## S12 · Die Webseite zeigt den unverdrahteten Kontakt AHHH als aktiv

**P2 · Anzeigefehler.** Selbst bei niedrigem Wasserstand zeigt die Rohdatenansicht einen aktiven Höchstkontakt. Die Software liest AHHH nicht ein. Der Anzeigewert bleibt deshalb auf 0, was die Webseite als „aktiv“ deutet. Die Anzeige allein schaltet keine Pumpe ein.

**Umgesetzt · Prüfung (T02).** AHHH im Realbetrieb als „nicht verfügbar“ anzeigen. In der Simulation den getrennten Wert `simVal_AHHH` ausdrücklich als simuliert kennzeichnen. Beide Ansichten bei niedrigem und hohem Pegel prüfen.

[Rohdatenanzeige](../../src/server.cpp#L241) · [Relaisauswertung](../../src/EvaluateSensor.cpp#L186) · [Simulation](../../src/EvaluateSensor.cpp#L422)

## Abgleich mit den Betriebsunterlagen

- [Pumpenausgänge](../Pumpenausgaenge_GPIO32_GPIO33.md) beschreibt den Vorrang des Handbetriebs und das Verhalten bei Stufe 4. Für die Wartezeit von B gelten die Unterschiede zwischen Live- und Entwicklungsprofil aus S07.
- [Alarmierung](../Alarmierung_und_Benachrichtigung.md) beschreibt die bisherige Unterdrückung der ersten Nachricht. Die Ausnahme für Stufe 6 steht in S08.
- [Test und Simulation](../Test_und_Simulation.md) erläutert, wie simulierte Werte die realen Ausgänge beeinflussen. Die Prüffälle aus S07 bis S12 stehen in der [Testmatrix](06_Testmatrix.md).
