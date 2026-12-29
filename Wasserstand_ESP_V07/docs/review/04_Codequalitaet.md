# 04 · Codequalität und Testbarkeit

Die Firmware trennt Messung, Pumpensteuerung und Kommunikation in eigene Dateien. An den Modulgrenzen bleiben wichtige Abhängigkeiten verborgen. So ändert der Webserver globale Schalter aus `include/server.h:16–34`, die Hauptschleife kopiert drei davon in `PumpControl` (`src/Wasserstand_V7.cpp:743–745`), während der Webclient andere direkt ausliest. Wer eine Betriebsart beendet, muss daher wissen, welche Teilzustände andere Module noch auswerten. Q01 zeigt eine konkrete Folge.

| ID | Priorität | Kategorie | Gegenstand |
|---|---|---|---|
| Q01 | P1 | Designschwäche | Fehlerdiagnose im Liveprofil |
| Q02 | P2 | Designschwäche | Native Tests der Pumpenzuordnung |
| Q03 | P1 | Nachgewiesener Programmierfehler | Hostname im Entwicklungsprofil |
| Q04 | P2 | Nachgewiesener logischer Fehler | Pegelaussage auf der Statusseite |
| Q05 | P3 | Designschwäche | Reproduzierbarkeit der Builds |

Die Befunde beruhen auf statischer Analyse. Der Abgleich mit den Betriebsunterlagen erfolgte anschließend. Die folgenden Tests sind Vorschläge, soweit nicht ausdrücklich als durchgeführt gekennzeichnet.

## Q01 · Fehlerdiagnose wirkt im Liveprofil über den Simulationsbetrieb hinaus

**Beleg.** `platformio.ini:33–39`, `src/Wasserstand_V7.cpp:536,728–729,756–761,829–844` (`setup`, `loop`), `src/server.cpp:393–410,916–945,998–1046` (`handlePage`, `handleCommand`), `src/ProjClient.cpp:184–212,273–284` (`sendPost`), `include/waterlevel_defines.h:174,263`, `src/myWiFiLib.cpp:49–70` (`restartWiFi`).

**Ablauf und Auswirkung.** Auch das Liveprofil bindet die Testkommandos ein. Der Handler verlangt zum Einschalten der Fehlersimulation den Simulationsmodus. Beim Verlassen ändert er nur `debugLevelSwitches`. Bleibt `simError` aktiv, wird bei eingeschaltetem Versand und stabilen Messwerten weiterhin ein echter POST ausgeführt. Danach ersetzt die Firmware selbst eine erfolgreiche Antwort durch einen negativen Testcode. Vom Zählerstand null aus löst der sechste solche Versand einen WLAN-Neustart mit Wartezeiten aus. Die Anlage kann wiederholt die Verbindung verlieren und die lokale Regelung verzögern. Der separate Watchdog-Test lässt die Hauptschleife bis zu einem Reset oder dem Ende der vorgesehenen 21 Sekunden warten.

**Sicherheit der Einschätzung.** Hoch für Zustandsübergang und Aufrufpfade. Ob und wann der Watchdog tatsächlich zurücksetzt, wurde nicht gemessen. Die Oberfläche zeigt den Fehlerstatus separat an und erlaubt manuelles Abschalten. `docs/Test_und_Simulation.md:24–30,38–43` beschreibt wiederkehrende Fehler und den gewollten Watchdog-Test. Ob diese Funktionen im Liveprofil verfügbar bleiben müssen, ist offen.

**Vorschlag.** Fehlererzeugung standardmäßig auf den Entwicklungsbuild begrenzen. Falls ein Servicemodus benötigt wird, seine Freigabe und Laufzeit festlegen und beim Verlassen alle zugehörigen Zustände gemeinsam beenden. Im simulierten Transport den realen Versand durch einen Testadapter ersetzen.

**Verifikation.** Beide Profile mit simuliertem Transport, Uhr und WLAN prüfen. Fehlersimulation aktivieren, Simulation beenden, sechs erfolgreiche Übertragungen vorgeben. Danach müssen Testcodes und WLAN-Neustarts ausbleiben. Im Liveprofil zusätzlich prüfen, dass ein unzulässiger Watchdog-Test keine Wartezeit startet.

## Q02 · Die vorhandenen Pumpentests sind im nativen Profil nicht eigenständig ausführbar

**Beleg.** `platformio.ini:41–43`, `test/test_pumpControl.cpp:1–36` (beide Testfälle), `include/pumpControl.h:12–16`, `src/pumpControl.cpp:12–18,296–335` (`selectPump`), `src/Wasserstand_V7.cpp:1320–1334` (`putSetupIni`).

**Ablauf und Auswirkung.** Das native Profil nennt nur UrlEncode als Bibliothek. Test und Pumpenheader benötigen Arduino. Im Projekt fehlen ein nativer Arduino-Ersatz und ein für diese Fälle eingerichteter doctest-Einstiegspunkt. Selbst mit passenden Headern bindet der Wechselzweig die Speicherfunktion aus dem Hauptprogramm ein. Der erste Test mit 200 gegen 50 erreicht genau diesen Zweig. Beide Fälle prüfen ausschließlich `linkPump` ausgehend von 0. Eine Vertauschung der physischen Ausgänge trotz richtiger Zuordnungsvariable bliebe unentdeckt. Das erhöht das Regressionsrisiko bei Änderungen der Pumpenauswahl.

**Sicherheit der Einschätzung.** Hoch für die fehlenden Bestandteile im Projekt und die Lücken der Assertions. Kein Buildversuch, keine Aussage über zusätzliche externe Testumgebungen. `docs/Test_und_Simulation.md:3–19` beschreibt einen anderen Prüfweg über die laufende Firmware.

**Vorschlag.** Zuordnung als hardwareunabhängige Funktion mit expliziter Wechselgrenze und Ergebnis für beide Ausgänge herauslösen. Der Aufrufer speichert bei Änderung. Im nativen Profil diese Funktion mit einem definierten Testläufer einbinden.

**Verifikation.** Auf einem Rechner ohne Arduino-SDK beide vorhandenen Fälle ausführen. Für beide Ausgangszuordnungen Differenzen von 19, 20 und 21 in beiden Richtungen prüfen. Bei 20 bleibt die Zuordnung erhalten. Bei 21 wechselt sie nur, wenn die bisher bevorzugte Pumpe länger gelaufen ist. Zusätzlich beide Ausgangswerte und genau einen Speicherauftrag je Wechsel prüfen.

## Q03 · Der Hostname überschreitet im Entwicklungsprofil den lokalen Puffer

> **Nachtrag zu Z01.** Der neue WLAN-Start übergibt den Hostnamen als zusammengesetztes Stringliteral. Der nachfolgend beschriebene Kopiervorgang entfällt.

**Beleg.** `platformio.ini:25–29,33–39`, `include/waterlevel_defines.h:64–71`, `src/Wasserstand_V7.cpp:461` (`setup`), `src/myWiFiLib.cpp:15–18` (`connectWifi`).

**Ablauf und Auswirkung.** Beim Start hängt `strcat` die Board-ID an das Präfix im lokalen Array an. Die statische Längenprüfung anhand der ausgelesenen Definitionen ergab folgende Werte einschließlich Nullterminator.

| Profil | Hostname | Bedarf | Kapazität | Überschreitung |
|---|---|---:|---:|---:|
| Entwicklung | espDevelop | 11 Byte | 8 Byte | 3 Byte |
| Live | esp174 | 7 Byte | 8 Byte | keine |

Der Schreibzugriff außerhalb des Arrays führt zu undefiniertem Verhalten. Mögliche Folgen sind ein Startabbruch oder verfälschte Ergebnisse bei der Erprobung. Die aktuelle Live-ID passt.

**Sicherheit der Einschätzung.** Sehr hoch für den Größenfehler. Keine konkrete Speicherbeschädigung oder Resetfolge auf Hardware beobachtet.

**Vorschlag.** Präfix und ID als benachbarte Zeichenkettenliterale zusammensetzen und den Compiler die Arraygröße bestimmen lassen.

**Verifikation.** Beide Profile mit Größenprüfung zur Übersetzungszeit prüfen. Zusätzlich mit einer längeren Test-ID kontrollieren, dass die vollständige Zeichenkette samt Abschlusszeichen Platz findet.

## Q04 · Die Weboberfläche leitet aus der Alarmstufe einen falschen Messbereich ab

**Beleg.** `include/waterlevel_defines.h:269–283`, `src/EvaluateSensor.cpp:230–297,306–319` (`SetAlarmState_from_level`, `calculateWorstCaseAlarmState`), `src/server.cpp:284–298` (`handlePage`).

**Ablauf und Auswirkung.** Aus Stufe 3 steigt der gefilterte Pegel auf 186 cm und fällt anschließend auf 184 cm. Bei unauffälligen Relais bleibt Stufe 5 durch die Hysterese erhalten, denn 184 liegt über 183. Die frisch aufgerufene Seite behauptet dennoch einen Wasserstand über 185 cm. Auch ein höherer Relaisalarm kann vom Analogwert abweichen. Das erschwert die Entscheidung, ob der Pegel tatsächlich steigt oder ein Sensor abweicht. Die Textausgabe selbst verändert keinen Pumpenausgang.

**Sicherheit der Einschätzung.** Hoch. Das Gegenbeispiel folgt aus den Vergleichen im Code. Die numerischen Schwellen und die separat gepflegten Textkonstanten stimmen derzeit überein. Ihre Doppelpflege verursacht diesen Fehler nicht.

**Vorschlag.** Messwert, Alarmstufe und auslösende Quelle getrennt anzeigen. Die Einschaltschwelle als solche benennen und aus derselben numerischen Konstante formatieren.

**Verifikation.** Die Folge 186 → 184 → 183 cm einspeisen und die Seite nach jeder Auswertung neu erzeugen. Bei 184 muss sie 184 cm und Stufe 5 widerspruchsfrei anzeigen. Separat einen höheren Relaisalarm bei niedrigem Analogwert vorgeben.

## Q05 · Ein erneuter Build kann andere Abhängigkeiten verwenden

**Beleg.** `platformio.ini:11–24,33–39` (Auflösung von Plattform und Bibliotheken für beide ESP32-Profile).

**Ablauf und Auswirkung.** Die ESP32-Plattform ist ohne Versionsnummer angegeben. Die direkten Bibliotheken verwenden Versionsbereiche. Das Liveprofil erbt diese Auswahl. Eine Neuinstallation kann daher andere Versionen verwenden als der geprüfte Entwicklungsrechner. Abweichendes Verhalten etwa beim Versand ist dann schwerer einer Änderung zuzuordnen. Ein tatsächlicher Versionskonflikt wurde nicht festgestellt.

**Sicherheit der Einschätzung.** Hoch für die Freiheitsgrade der Konfiguration, offen für konkrete Laufzeitfolgen.

**Vorschlag.** Für freigegebene Stände die verwendete Plattform, Toolchain und aufgelösten Bibliotheksversionen erfassen und reproduzierbar festlegen. Aktualisierungen mit den Regressionstests verbinden.

**Verifikation.** Beide Profile in zwei getrennten sauberen Buildumgebungen erstellen und die aufgelösten Paketlisten je Profil vergleichen. Anschließend die gleichen Tests mit dokumentierten Versionen wiederholen.
