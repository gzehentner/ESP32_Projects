# Test und Simulation

## Zweck

Der Simulationsbetrieb erlaubt die Prüfung von Alarmierung, Weboberfläche,
Pumpensteuerung und Fehlerbehandlung, ohne den realen Wasserstand verändern zu
müssen. Die Bedienung erfolgt im Diagnosebereich der lokalen Weboberfläche.

## Versand im Entwicklungsprofil

Im Profil `esp32devkitC_dev` sind E-Mail und WhatsApp beim Kompilieren
ausgeschlossen. Auch der Schalter für die Test-/Livekennzeichnung kann
den Versand dort nicht aktivieren. Der serielle Monitor meldet beim Start
`DEV: Email and WhatsApp disabled`.

Der Messdatenversand ist nach jedem Start ausgeschaltet. Wird er über die
Weboberfläche aktiviert, verwendet das Dev-Profil `/Wasserstand/dev/data_sql.php`
für die Tabelle `WasserstandAllDevelop`. Das Live-Profil verwendet
`/Wasserstand/live/data_sql.php` für `WasserstandAllLive`.

## Automatischer Test der Pumpensteuerung am PC

Im Projektverzeichnis mit PowerShell und MinGW-G++ ausführen

```powershell
.\test\run_pump_tests.ps1
```

Der Test kompiliert `src/pumpControl.cpp` jeweils für Dev und Live mit
den Zeitwerten aus `waterlevel_defines.h`. Die Ersatzfunktionen unter
`test/host` liefern die virtuelle Uhr und erfassen GPIO-Befehle sowie
Speicheranforderungen. Der Test greift auf keine angeschlossene Anlage zu.
Ein Fehler in einem der Profile ergibt einen fehlgeschlagenen Testlauf.

Für jede der 3.125 möglichen Folgen von fünf Alarmstufen aus 2 bis 6
werden beide A/B-Zuordnungen und drei Zeitabstände geprüft. Das ergibt
18.750 Abläufe je Profil mit konstanten Betriebszeitzählern. Der Test
vergleicht nach jedem Schritt die logischen Anforderungen, beide
GPIO-Befehle, die Betriebsart und den letzten Historieneintrag.

| Alarmfolge | Sollverhalten im Automatikbetrieb |
|---|---|
| 3 → 4 | Beide bleiben AUS. |
| 3 → 5 → 4 vor Zuschaltung | Nur A bleibt angefordert. B bleibt auch nach Fristablauf in Stufe 4 AUS. Die physische Zuordnung darf wechseln. |
| 5 → 4 → 5 nach Ablauf der Frist | Die zweite Pumpe kommt bei Rückkehr zu 5 hinzu. |
| 5 mit beiden Pumpen → 4 | Beide bleiben EIN. |
| 3 → 6 oder 5 → 6 | Beide sofort angefordert. |
| 6 → 5 → 4 → 3 | Beide bleiben bis einschließlich 4 EIN, bei 3 beide AUS. |
| Beliebiger Zustand → 2 oder 3 | Beide AUS. Die Wartezeit für B beginnt beim nächsten Anlauf neu. |

Zusätzliche Fälle prüfen die Millisekunde vor und an der Zeitgrenze,
den Überlauf der 32-Bit-Uhr, den Laufzeitausgleich, alle 128 Kombinationen
der sieben binären Eingänge der Ausgangsauswahl und die Phasen des
Tageslaufs. Ein eigener Test führt beim Übergang 5 → 4 auch die
Betriebszeitzählung in der Reihenfolge von `loop()` aus. Für 5 → 4 und
5 → 5 prüft er beide Zuordnungen mit 0, 19 und 20 Einheiten Vorsprung
vor dem nächsten Zählschritt. Nur bei 20 → 21 muss die Hauptpumpe wechseln.

Bei gleichen Anfangszählern und anhaltender Einzelanforderung in Stufe 4
werden 105 Zählschritte simuliert. Erwartet werden Wechsel bei Schritt
21, 63 und 105. Nach jedem Wechsel muss die neue Hauptpumpe zuerst den
Rückstand von 21 Einheiten aufholen und danach selbst 21 Einheiten
Vorsprung erreichen. Dabei bleibt pro Durchlauf genau ein Ausgang EIN.

Der Test beginnt bei der berechneten Alarmstufe. Sensorverarbeitung,
elektrische Schaltwirkung, lokale Uhrzeit für den Tagesstart und der
tatsächliche Inhalt von LittleFS sind nicht Teil dieses Tests.

## Simulation der Pegelschalter

Im Simulationsmodus werden die Anschlüsse der Pegelschalter zeitweise als
Ausgänge betrieben. AHHH, AHH, AH und AL können über die Weboberfläche
umgeschaltet werden. Aus der Kombination dieser Zustände erzeugt
`setPegelforSimulation()` einen künstlichen Wasserstand knapp oberhalb oder
unterhalb der entsprechenden Pegelgrenze.

Die normale Sensormessung verwendet dann diesen simulierten Pegel anstelle des
ADC-Ergebnisses. Dadurch durchläuft der Wert weiterhin die Mittelwertbildung,
Alarmzustandsberechnung und Pumpenlogik.

### Devboard-Test vom 02.01.2027 · AHH bei 160 cm (S04)

Nach dem Rückgang auf 160 cm und vor dem Anstieg auf 200 cm wurde AHH gezielt kurz geschaltet. AH blieb dabei inaktiv und der simulierte Analogpegel konstant bei 160 cm.

| Testschritt | Alarmstufe | Pumpe A (P1) | Pumpe B (P2) |
|---|---|---|---|
| Rückgang auf 160 cm, AHH aus | 3 | AUS | AUS |
| AHH allein einschalten | 5 | EIN | AUS |
| AHH wieder ausschalten | 3 | AUS | AUS |

Dieser Test erklärt den kurzen Einschaltimpuls von Pumpe 1 im Diagramm bei 160 cm.

## Weitere Testfunktionen

Über die Weboberfläche lassen sich außerdem folgende Funktionen beeinflussen:

- Versand an den externen Webservice ein- oder ausschalten
- wiederkehrende HTTPS-Fehlercodes simulieren
- einen Watchdog-Timeout erzwingen
- Test-/Livekennzeichnung für Benachrichtigungen umschalten
- Handbetrieb der Pumpen aktivieren und einzelne Pumpen schalten
- Fehlerprotokoll löschen
- Gerät neu starten

Der tägliche Pumpentest besitzt zusätzlich eine optionale Compile-Time-
Debugkonfiguration, mit der sich die Zeitabläufe für Entwicklung und Prüfung
verkürzen lassen.

## Z01 · Start ohne WLAN und Wiederverbindung

Der eigenständige Hosttest benötigt einen C++11-Compiler. In PowerShell
aus dem Projektverzeichnis bei vorhandenem PlatformIO-Ordner `.pio` ausführen.

```powershell
g++ -std=c++11 -Wall -Wextra -Iinclude test/test_wifi_schedule.cpp -o .pio/z01-test.exe
if ($LASTEXITCODE -eq 0) { & .\.pio\z01-test.exe }
```

Exitcode 0 bestätigt die geprüften Zustandswechsel einschließlich
Millisekundenüberlauf. Der Test simuliert die Rückmeldung des WLAN-Treibers.
Er prüft weder die Funkverbindung noch die reale Schaltwirkung.

### Verfügbare Teststeuerung mit offenen Eingängen

Für den WLAN-Test genügt die separate Steuerung mit offenem Analogeingang
und offenen Relaiskontakten. Die Pumpenausgänge müssen dabei von realen
Pumpen getrennt bleiben. Ein offener Analogeingang liefert keinen definierten
Pegel. Die Kontaktpins sind als `INPUT_PULLUP` konfiguriert. Weder ein
bestimmter Alarm noch ein bestimmter Pumpenbefehl ist das Prüfkriterium.

1. Dev-Profil und seriellen Monitor mit 115200 Baud verwenden. Nur den
   Testaufbau vom konfigurierten WLAN trennen. Den Anlagenrouter weiter
   betreiben. Für den Verbindungstest ein isoliertes Testnetz ohne
   Internetzugang vorsehen, damit keine echten Alarmmeldungen hinausgehen.
2. Kalt starten und mindestens 90 Sekunden beobachten. Einmal
   `WiFi unavailable at startup`, fortlaufende Ausgaben zur fehlenden
   Zeitsynchronisation und keine wiederholte Bootmeldung erwarten.
3. Das konfigurierte Test-WLAN verfügbar machen. Nach dem nächsten
   Verbindungsversuch auf `WiFi connected, IP:` und `WiFi reconnected`
   achten. Lokale Statusseite über die ausgegebene IP öffnen. Ohne
   Zeitserver darf die Uhr unsynchronisiert bleiben.
4. Nur das Test-WLAN erneut trennen und zurückbringen. Jeweils eine
   Verlust- und Rückkehrmeldung sowie fortlaufende Betriebszeit prüfen.

### Pumpenbefehle am PC beobachten

Auf der Startseite zeigen beide Profile die zuletzt geschriebenen Befehle
unter **Pumpenausgänge** an. Gelb steht für Pumpe 1 (GPIO32), Blau für
Pumpe 2 (GPIO33). Dunkel bedeutet AUS. Die Anzeige nennt auch die aktive
Betriebsart und Alarmstufe. Sie aktualisiert sich alle fünf Sekunden.
Fehlt die Antwort, erscheinen nach dem Abruf-Timeout Striche statt der
letzten Werte. Kurze Schaltvorgänge können zwischen zwei Abrufen liegen.

Im Dev-Profil zeigt der serielle Monitor an COM4 mit 115200 Baud auch
ohne WLAN Änderungen der Befehle, Betriebsart, Simulation, Alarmstufe,
des gefilterten Pegels oder WLAN-Status an. Beispiel einer Ausgabe

```text
[Pumpen] 00:01:23 | 190 cm | Alarm 5 | P1 EIN | P2 EIN | Automatik (Simulation) | WLAN OFFLINE
```

Die Zeit zählt ab Start. Für die Teststeuerung ohne bestückte LEDs
die folgenden LED-Angaben anhand von P1 und P2 im seriellen Monitor
prüfen. Für den Offlineversuch den Monitor bereits vor dem Einschalten
der Simulation öffnen, da das Öffnen des Ports einen Reset auslösen kann.
Beide Anzeigen zeigen Befehle, keine elektrische Rückmeldung.

### WLAN der Teststeuerung für 60 Sekunden abschalten

Nur im Dev-Profil bei aktivem **Debug** erscheint im Abschnitt Simulation
die Schaltfläche **WLAN für 60 s ausschalten**. Falls sie nach dem
Einschalten von Debug fehlt, die Seite neu laden. Der Router und andere
Geräte bleiben in Betrieb. Der POST-Aufruf `/wifi-pause` wird bei
inaktiver Simulation oder bereits angeforderter Pause abgewiesen.

Etwa eine halbe Sekunde nach dem Klick schaltet die Steuerung ihr Funkmodul
aus. Während der Pause laufen Messung, Simulation und Pumpenautomatik weiter.
Die Weboberfläche ist vorübergehend unerreichbar. Über USB kann man die
Schaltbefehle verfolgen und mit `wifi-on` die Pause vorzeitig beenden.
Der Befehl wird mit Zeilenende oder nach 150 ms Eingabepause ausgewertet.
Bei manueller Eingabe den gesamten Befehl auf einmal senden.

Nach 60 Sekunden startet der erste Verbindungsversuch. Ist der Zugangspunkt
weiterhin unerreichbar, folgen Versuche im Abstand von 30 Sekunden. Nach
erfolgreicher Anmeldung die Statusseite gegebenenfalls neu laden. Bei
geänderter IP-Adresse die serielle Ausgabe beachten. Die Pause wird nicht
gespeichert und endet bei einem Reset.

Dieser Test prüft die lokale Steuerung bei ausgeschaltetem Funkmodul und
den Wiederaufbau der Dienste. Ein Kaltstart ohne Zugangspunkt und ein
unvorhergesehener Verbindungsabbruch bleiben eigene Testfälle.

### Pumpenautomatik bei WLAN-Verlust im Simulationsbetrieb

Auf derselben Teststeuerung können die offenen Relaisanschlüsse als
Ausgänge verwendet werden. Keine externen Signalquellen anschließen.
Die Simulation wirkt auf GPIO32 und GPIO33. Die gelbe und blaue LED
zeigen gemäß [Pinbelegung](Pinbelegung.md) die beiden Ausgangsbefehle an.
Sie belegen keine Förderleistung.

1. Über das isolierte Test-WLAN die Weboberfläche öffnen. Handbetrieb
   ausschalten, keinen Tageslauf abwarten oder auslösen. **Debug**
   einschalten und die Anzeige neu laden. AHHH, AHH, AH und AL inaktiv
   einstellen. Mindestens einen vollständigen frischen Filterblock abwarten.
   Erst bei Stufe 3 und beiden LEDs aus fortfahren.
2. AH aktivieren. Bei Stufe 4 bleiben beide LEDs aus. Anschließend AHH
   aktivieren und AHHH inaktiv lassen. Bei Stufe 5 leuchtet zunächst eine
   LED. Die Pumpenzuordnung bestimmt die Farbe.
3. Sobald die erste Pumpe per USB als EIN gemeldet wird, **WLAN für 60 s
   ausschalten** anklicken. Die serielle Meldung `DEV: WiFi OFF` abwarten. Im Dev-Profil
   muss die zweite LED bei anhaltender Stufe 5 auch offline hinzukommen.
   Im Dev-Profil liegt die Grenze bei zehn Sekunden ohne Rückgang des
   gefilterten Pegels. Die erste LED kann wegen Versandverzögerungen
   später aufleuchten. Nur wenn das WLAN vor der zweiten LED ausfällt,
   belegt der Versuch die Zuschaltung im Offlinebetrieb.
4. Die automatische Wiederverbindung abwarten und prüfen, dass Debug und beide Befehle erhalten
   sind. AHH deaktivieren. Bei Stufe 4 bleiben beide an. AH deaktivieren.
   Sobald auch der gefilterte Pegel Stufe 3 erreicht, gehen beide aus.
5. Optional bei frischem Normalzustand zuerst AHHH, dann AH und AHH
   aktivieren. Der simulierte Analogwert steigt auf 200 cm. Bei Stufe 6
   werden beide Pumpen ohne den Zuschalt-Timer angefordert. Danach die
   drei Signale zurücknehmen und die Rückkehr auf Stufe 3 beobachten.

Die Simulation bleibt bei WLAN-Verlust aktiv. Ohne WLAN lassen sich die
Webschalter nicht ändern. Ein Neustart setzt Debug zurück. Deshalb prüft
dieser Ablauf den laufenden Betrieb und ersetzt keinen Offline-Kaltstart
mit definierten Eingangssignalen. Verzögerungen beim Versand über ein WLAN
ohne Internet getrennt protokollieren (Z02).

### Zusätzlicher Test mit definierten Pegeln

Für den getrennten Prüfstand mit nachgebildeten Eingängen und erfassten
Ausgangsbefehlen ist folgender Ablauf vorgesehen. Die Anlage benötigt
währenddessen eine unabhängige Absicherung.

1. Ohne Zugangspunkt starten. Bei aktivem AH und AHH die erste automatische
   Pumpenanforderung und ihre Latenz ab Start erfassen. Im Automatikbetrieb
   bei Stufe 5 muss zunächst die zugeordnete Hauptpumpe angefordert werden.
2. Mindestens 90 Sekunden offline bleiben. Zwischen Stufe 5 und 3 wechseln
   und beide Ausgänge verfolgen. Keine Neustartschleife und nur ein
   WLAN-Ausfalleintrag im verfügbaren Dateisystem erwarten.
3. Zugangspunkt freigeben. IP-Adresse, Weboberfläche, mDNS und bei
   verfügbarem Zeitserver die Uhrzeit ohne manuellen Reset prüfen.
4. Verbindung erneut unterbrechen und wiederherstellen. Schaltverhalten,
   Laufzeitspitzen und je einen Verlust- und Rückkehreintrag prüfen.
   Eine bestehende WLAN-Verbindung ohne Internet getrennt unter Z02 testen.

## Sicherheits- und Betriebshinweise

- Der Simulationsmodus verändert reale GPIO-Richtungen und kann dadurch an
  angeschlossener Hardware elektrische Signale erzeugen.
- Handbetrieb und simulierte Pegel können reale Pumpenausgänge beeinflussen.
- Der Watchdog-Test führt absichtlich zu einem Neustart.
- Die Diagnoseoberfläche besitzt derzeit keine Anmeldung. Testfunktionen
  sollten deshalb nur in einem vertrauenswürdigen Netzwerk erreichbar sein.

