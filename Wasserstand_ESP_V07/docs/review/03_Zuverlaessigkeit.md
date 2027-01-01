# Zuverlässigkeit und Langzeitbetrieb

Statische Prüfung der ESP32-Pfade. Alle CPP-Dateien liegen in `src/`, die Header in `include/`. Die Tests sind Vorschläge für lokale Testdoppel. Zeitangaben aus dem Code beschreiben programmierte Wartezeiten. Die tatsächliche Reaktionszeit der Anlage, der freie Heap und die Wirksamkeit des Watchdogs wurden nicht gemessen.

| ID | Priorität | Kategorie | Sicherheit |
|---|---|---|---|
| Z01 | P0 | Nachgewiesener logischer Fehler | Hoch für den Programmablauf, keine unabhängige Rückfallebene laut Betreiber |
| Z02 | P1 | Designschwäche | Hoch für die Blockade, konkrete Zeitfolgen offen |
| Z03 | Offen | Löschbedingung vertauscht | Nur bei deleteSetupFile == 1 löschen |
| Z04 | P1 | Nachgewiesener Programmierfehler | Hoch für den Grenzübertritt, Folge offen |
| Z05 | P1 | Designschwäche | Hoch für den Ausfall beider Versandversuche beim Verbindungsfehler |
| Z06 | P2 | Nachgewiesener logischer Fehler | Hoch für die Fehlerbehandlung |
| Z07 | P2 | Designschwäche | Hoch für den Formatierungsversuch, Datenrettung im Einzelfall offen |
| Z08 | P2 | Nachgewiesener logischer Fehler | Hoch für die Zeitrechnung |
| Z09 | P2 | Designschwäche | Hoch für das Wachstum, mittel für Speicherprobleme |

## Z01 · Ohne WLAN bleibt der lokale Regelbetrieb nach Neustart aus

> **Stand nach Umsetzung von Variante C.** Die Startschleife und die Wartezeiten in der WLAN-Wiederverbindung aus Z02 sind entfernt. Die Zeitsteuerung in `include/WifiSchedule.h` ist mit `test/test_wifi_schedule.cpp` am Host geprüft. T01 am Prüfstand bleibt offen. Die folgenden Belege beziehen sich auf die ursprüngliche Firmware.

**Beleg.** `Wasserstand_V7.cpp:461,509–517,553,728–729` (`setup`), `myWiFiLib.cpp:15–46` (`connectWifi`).

Nach 20 erfolglosen Wartezyklen zu je 500 ms startet der ESP neu. Die Initialisierung von Pumpenpins, Sensor und Schleifen-Watchdog liegt dahinter. Nach einem gemeinsamen Stromausfall von Router und Steuerung entsteht bei dauerhaft fehlendem WLAN eine Neustartschleife. Selbst bei hohem Wasserstand gibt die Anwendung dann keine regulären Pumpenbefehle aus. Der elektrische Zustand vor der GPIO-Initialisierung ist daraus nicht ableitbar. Bei später verfügbarer Verbindung kann der nächste Start gelingen.

**Abhilfe und Prüfung.** Den lokal festzulegenden sicheren Startzustand zuerst herstellen und die Messung unabhängig vom Netz starten. WLAN zeitgesteuert im Hintergrund aufbauen. Beim simulierten Kaltstart mit dauerhaft getrenntem WLAN Hochwasser einspeisen und die lokale Schaltfolge prüfen. Danach WLAN freigeben und die Erholung ohne Neustart prüfen.

## Z02 · Kommunikation und Flash verzögern die Pumpenausgabe

| Pfad | Beleg und Wirkung |
|---|---|
| Telemetrie | `Wasserstand_V7.cpp:829–860` (`loop`), `ProjClient.cpp:184–192,273–284` (`sendPost`), `waterlevel_defines.h:263`, `myWiFiLib.cpp:49–71` (`restartWiFi`). POST und Ausgabe der Antwort laufen vor der Messung. Beim sechsten negativen Ergebnis kommen 1 s Pause und bis zu 20 × 500 ms Warten hinzu, auch wenn nur der Zielserver gestört ist. |
| Alarm | `Wasserstand_V7.cpp:862–940,1038–1043` (`loop`), `ProjClient.cpp:308–341` (`sendWhatsAppMessage`). SMTP und gegebenenfalls ein weiterer POST liegen zwischen Alarmentscheidung und Pumpensteuerung. Das TCP-Leselimit von 10 s ist keine Obergrenze für den gesamten Zyklus. |
| Pumpenwechsel | `pumpControl.cpp:296–334,273–292` (`selectPump`, `manualPumpOperation`), `Wasserstand_V7.cpp:1320–1335` (`putSetupIni`), `MyLittleFSLib.cpp:28–42` (`writeFile`). Bei erfolgreichem Öffnen wartet der Schreibpfad 2 s vor dem Schließen, noch vor der Ausgabe der neuen Zuordnung. |
| UART | `Wasserstand_V7.cpp:1063–1067,1094–1099` (`loop`), `SerialLink.cpp:42–50,128–191` (`waitForByte`, `receiveMessage`), `SerialLink.h:32–33`. Der Diagnoseport liest synchron. Beim zweiten Port beginnt das 100-ms-Limit für jedes Byte neu. Ein langsam eintreffender Rahmen kann mehrere Sekunden bis zur nächsten Messung beanspruchen. |

**Fehlerkette.** Fällt ein Alarm mit einer Wiederverbindung zusammen, bleibt der letzte Ausgangsbefehl während der Wartezeit bestehen. Start oder Stopp können sich verzögern. Der Schleifen-Watchdog wird einmal je Durchlauf bedient (`Wasserstand_V7.cpp:728–729,756–761`, `waterlevel_defines.h:174`). Seine Einrichtung und Rücksetzaufrufe werden nicht auf Erfolg geprüft. Bei wirksamer Überwachung und ausreichender Gesamtdauer ist ein Reset möglich, anschließend gegebenenfalls Z01. Ob die Verzögerung schon allein gefährlich ist, hängt von der zulässigen Reaktionszeit ab.

**Abhilfe und Prüfung.** Lokale Regelung mit eigenem Zeitbudget ausführen, Versand und Persistenz über begrenzte Warteschlangen entkoppeln, die künstliche Schreibpause entfernen und UART schrittweise verarbeiten. Watchdog-Rückgaben prüfen. Mit virtueller Uhr den sechsten POST-Fehler, langsames SMTP, Pumpenwechsel und verzögerte UART-Bytes einzeln und gemeinsam nachstellen. Maximale Abstände zwischen GPIO-Aktualisierungen und Watchdog-Aufrufen gegen die freizugebenden Grenzen prüfen.

## Z03 · Gespeicherte Pumpenzuordnung wird beim Start gelöscht

**Beleg.** `waterlevel_defines.h:208`, `Wasserstand_V7.cpp:407,657–665,1234–1245,1320–1335` (`setup`, `getSetupIni`, `putSetupIni`), `pumpControl.cpp:39–70,296–325` (`measureOperatingTime`, `selectPump`).

Bei `deleteSetupFile == 0` wird die Datei vor dem Lesen gelöscht. Nach erfolgreichem Löschen erzeugt die Anwendung sie aus dem mit Nullen initialisierten Zustand. Nach einem Wechsel auf Pumpe 2 und anschließendem Reset beginnt sie wieder mit Zuordnung 0. Das beeinträchtigt den Laufzeitausgleich. Auch bei erhaltener Datei würden seit dem letzten Wechsel hinzugekommene Laufzeiten fehlen. Die laufende Zählung aktualisiert nur den Arbeitsspeicher.

**Entscheidung.** Die Löschoption für die Entwicklung bleibt erhalten. Gemäß include/waterlevel_defines.h:207–208 soll nur der Wert 1 löschen. In src/Wasserstand_V7.cpp:745 steht derzeit der umgekehrte Vergleich. Keine zusätzlichen Speicherintervalle vorsehen.

## Z04 · Text mit 64 Nutzbytes überschreitet den Empfangspuffer

**Beleg.** `SerialLink.h:32`, `SerialLink.cpp:128–170` (`receiveMessage`), `Wasserstand_V7.cpp:1094–1117` (`loop`).

Ein gültiger Textrahmen darf genau 64 Byte enthalten. Der Puffer hat die Indizes 0 bis 63. Das anschließende Nullzeichen landet dann außerhalb des Arrays. Damit ist das Verhalten undefiniert. Eine Störung der laufenden Steuerung ist möglich, ein bestimmter Absturz ist nicht belegt.

**Abhilfe und Prüfung.** Text längenbegrenzt ausgeben oder ein zusätzliches Byte für den Abschluss vorsehen. Empfang mit 0, 63 und 64 Nutzbytes in einem lokalen Test mit Speicherüberwachung prüfen. Länge 65 muss abgewiesen werden.

## Z05 · SMTP-Verbindungsfehler unterdrückt den zweiten Meldeweg

**Beleg.** `Wasserstand_V7.cpp:899–936` (`loop`), `EvaluateSensor.cpp:306–317,335–374,408–412` (`calculateWorstCaseAlarmState`, `prepareSendMail`).

**Reparatur für später festgelegt.** Bei jeder für beide Kanäle vorgesehenen Meldung muss die Steuerung den WhatsApp-Versand auch dann versuchen, wenn die SMTP-Verbindung, die Anmeldung oder der E-Mail-Versand fehlschlägt.

Beim Übergang von Stufe 4 auf 5 löst die Software eine Meldung aus. Schlägt die SMTP-Verbindung oder Anmeldung fehl, überspringt der Sprung zu `exit` auch WhatsApp. Bleibt Stufe 5 bestehen, löscht der nächste Durchlauf den Sendeauftrag. So kann selbst bei erreichbarem WhatsApp-Dienst die gesamte Fernmeldung ausfallen. Ein Fehler erst in `sendMail` lässt dagegen den WhatsApp-Versuch zu.

**Abhilfe und Prüfung.** Gewünschte Unabhängigkeit und Gültigkeitsdauer einer Meldung klären. Versandstatus je Kanal getrennt führen und begrenzt wiederholen. Die Sequenz 4 → 5 → 5 mit getrennten Fehlern bei Verbindung, Anmeldung und Versand durchspielen. Aufrufzahlen beider Kanäle sowie die Behandlung einer späteren Entwarnung prüfen.

## Z06 · Abgelehnte Telemetrie setzt den Fehlerzähler zurück

**Beleg.** `ProjClient.cpp:184–192,213–219,273–305` (`sendPost`).

Nur negative Ergebnisse laufen durch den Fehlerzweig. Bei wiederholtem HTTP 503 wird der Kommunikationszähler jeweils gelöscht. Die serielle Ausgabe zeigt den Status, im regulären Fehlerprotokoll fehlt der Hinweis auf die Ablehnung. Die externe Darstellung kann veralten, obwohl die Verbindung funktioniert.

**Abhilfe und Prüfung.** Transportfehler, HTTP-Ablehnung und bestätigte Annahme separat erfassen. Nur passende Verbindungsfehler sollten eine WLAN-Neuverbindung auslösen. Mit simulierten Antworten 200, 400, 503 und negativem Transportergebnis die Diagnose, Wiederholung und Erholung prüfen. Das genaue Erfolgskriterium mit dem Empfänger abstimmen.

## Z07 · Ein fehlgeschlagenes Einbinden löst einen Formatierungsversuch aus

**Beleg.** `Wasserstand_V7.cpp:619–665,705–729` (`setup`).

Schon auf den ersten Mountfehler folgt `LittleFS.format()`. Bei einem vorübergehenden Fehler kann eine erfolgreiche Formatierung noch verwertbare Protokolle und Pumpendaten beseitigen. Bei dauerhaftem Fehler läuft die Initialisierung weiter, auch das spätere Protokollieren einer Neustartursache liegt außerhalb der Prüfung von `fsOK`. Ob eine leere Erstinstallation oder ein zuvor genutzter Speicher vorliegt, wird nicht unterschieden.

**Abhilfe und Prüfung.** Erstinbetriebnahme und Störfall trennen, erneutes Einbinden ohne Datenverlust versuchen und einen eingeschränkten Betrieb sichtbar machen. Mit einem Dateisystem-Doppel zuerst einen einmaligen, dann einen dauerhaften Mountfehler liefern. Prüfen, dass Daten erhalten bleiben, die lokale Steuerung weiterläuft und der Fehler erkennbar ist.

## Z08 · Überlauf der Millisekundenuhr verfälscht Sekundenintervalle

**Beleg.** `Wasserstand_V7.cpp:205,219,255–256,829–844,1140–1148` (`loop`), `server.cpp:1194,1243` (`handleData`, `handlePageR`).

Die Division durch 1000 erfolgt vor der Differenzbildung. Beim 32-Bit-Überlauf nach rund 49,7 Tagen fällt der Sekundenwert von 4 294 967 auf 0. Die vorzeichenlose Differenz ergibt dann 4 290 672 329 statt einer kurzen Zeitspanne. Telemetrie und UART können einmal vorzeitig senden. Das angezeigte Alter der letzten Fremdmeldung bleibt bis zur nächsten Aktualisierung falsch. Für die direkte Millisekundendifferenz etwa in `loop` Zeile 766 gilt dieser Befund nicht.

**Abhilfe und Prüfung.** Zeitabstände zuerst in vorzeichenlosen Millisekunden bilden, anschließend umrechnen. Für längere Laufzeitangaben eine erweiterte Uhr vorsehen. Eine virtuelle Uhr von 4 294 967 000 ms auf 704 ms wechseln lassen. Es ist genau eine Sekunde vergangen, weder das 5-s- noch das 60-s-Intervall ist fällig.

## Z09 · Fehlerprotokoll wächst trotz konfigurierter Größenbegrenzung

**Beleg.** `waterlevel_defines.h:311,316`, `ProjClient.cpp:213–240` (`sendPost`), `pumpControl.cpp:145–158` (`checkPump`), `Wasserstand_V7.cpp:698–723` (`setup`), `server.cpp:482–570` (`handlePage`).

Die Prüfung auf mehr als 2048 Byte läuft nur bei negativem POST-Ergebnis. Bei störungsfreier Telemetrie oder deaktiviertem Versand sammeln sich beispielsweise tägliche Testeinträge ohne Rotation. Beim Start wird das aktuelle Protokoll seriell ausgegeben. Die Webseite baut beide Dateien vollständig in einen dynamischen String ein. Mit wachsendem Protokoll steigen Startaufwand und Speicherbedarf. Ein konkretes Speicherleck oder Heap-Fragmentierung lässt sich daraus nicht nachweisen.

**Abhilfe und Prüfung.** Größenprüfung an allen Schreibwegen zentralisieren, Rotation auf Erfolg prüfen und die Webausgabe begrenzen oder stückweise senden. Bei ausschließlich erfolgreichen POSTs mehrere Tausend Testeinträge simulieren. Dateigrößen, Erhalt der jüngsten Einträge und Antwortgröße prüfen. In einem späteren isolierten Dauertest freien Heap und größten zusammenhängenden Block bei wiederholten Seitenabrufen beobachten.

## Abgleich nach der Quellcodeanalyse

Die Neustartstrategie und die SMTP-Abhängigkeit stehen auch in `Systembetrieb_und_Diagnose.md:9–12` und `Alarmierung_und_Benachrichtigung.md:48–49`. Die SMTP-Abhängigkeit soll gemäß Z05 entfallen. Die 64 Nutzbytes in `SerialLink_README.md:38` liegen innerhalb des beschriebenen Protokolls. Den Angaben zur Wiederherstellung und Größenbegrenzung in `Persistenz_und_Fehlerprotokoll.md:14–24,43–48` stehen Z03 und Z09 entgegen.
