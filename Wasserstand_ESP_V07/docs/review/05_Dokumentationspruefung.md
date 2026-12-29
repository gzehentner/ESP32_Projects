# Abgleich mit den Betriebsunterlagen

Die Markdown-Dateien in docs beschreiben teils direkt die Implementierung. Übereinstimmung belegt keine fachliche Freigabe. Die folgenden IDs ergänzen die technischen Befunde um eigenständige Aussagen der Dokumentation.

## D01 · Zeitangaben vermischen Entwicklungs- und Liveprofil

**P1 · Dokumentationsfehler · Sicherheit hoch.** Pumpenausgaenge_GPIO32_GPIO33.md 136–155 gegenüber include/waterlevel_defines.h 307–316 und src/pumpControl.cpp 85, 308–323 (`controlPump`, `selectPump`).

| Größe | Beschreibung | Dev | Live |
|---|---|---|---|
| Zeiteinheit | 1 s | 1 s | 60 s |
| Start B bei durchgehend 5 | ca. 10 s | ab 11 s | ab 360 s |
| Wechsel bei Laufzeitdifferenz | über 10 Einheiten | über 20 s gezählt | über 20 min gezählt |

Die Division erfolgt ganzzahlig vor dem strikten Vergleich. Bezug ist der letzte Timer-Reset bei ausgeschalteter A. Wer nach zehn Sekunden beide Pumpen erwartet, beurteilt die Reserve bei steigendem Pegel falsch. Profilwerte und tatsächlich wirksame Grenzen getrennt ausweisen. T04 und T09 gegen beide Builds prüfen.

## D02 · Persistenz und Loggrenze werden zu weit zugesichert

**P2 · Dokumentationsfehler · Sicherheit hoch.** Persistenz_und_Fehlerprotokoll.md 14–25, 43–48 gegenüber src/Wasserstand_V7.cpp 657–665 (`setup`), src/pumpControl.cpp 57–66, 311–324 (`measureOperatingTime`, `selectPump`) und src/ProjClient.cpp 213–239 (`sendPost`).

Bei Neustart ohne Pumpenwechsel fehlt schon der laufende Zählerstand im Flash. Auch der letzte gespeicherte Stand wird bei erfolgreichem Löschen verworfen. Ohne Transportfehler können tägliche Einträge über 2048 Byte hinauswachsen. Damit sind Wartungsplanung und Speicherabschätzung anhand der Anleitung unzuverlässig. Speicheranlässe, Löschbedingung und Rotationsauslöser ausdrücklich beschreiben und mit T09/T12 abgleichen.

## D03 · AHHH als physischer Kontakt missverständlich

**P2 · Dokumentationsfehler · Sicherheit hoch für den Code, Verdrahtung ungeprüft.** Pinbelegung.md 26 bezeichnet GPIO20 als höchsten Pegelschalter. Pumpenausgaenge_GPIO32_GPIO33.md 108–115 beschreibt ihn als unverdrahtet. In src/EvaluateSensor.cpp 186–216, 422–444 (`SetAlarmState_from_relais`, `setPegelforSimulation`) existiert AHHH nur im zweiten dieser Auswertewege.

Bei ADC-Ausfall könnte ein Betreiber einen sofortigen Doppelstart durch einen weiteren Kontakt erwarten. Die digitale Auswertung erreicht höchstens 5. In der Pintabelle Simulation, reale Kontakte und analoge Schwelle trennen. T02 und Abgleich mit dem freigegebenen Schaltplan vorsehen.

## Bestätigte Aussagen mit Einschränkungen

| Unterlage | Ergebnis |
|---|---|
| Alarmierung_und_Benachrichtigung.md 22–32, 48–52 | Erste Unterdrückung und SMTP-Abhängigkeit stimmen. Für 6 fehlt eine eigene Nachricht. Der Start mit bestehendem Hochwasser bleibt fachlich offen. |
| Test_und_Simulation.md 11–19, 39–44 | Reale Pinumschaltung und Ausgangswirkung sind ausdrücklich beschrieben. Das Risiko besteht auch bei korrekter Bedienung. |
| Systembetrieb_und_Diagnose.md 5–12 | Neustart bei erfolglosem Verbindungsaufbau bestätigt. Ein Wiederanlauf ohne Netz ist damit nicht belegt. |
| SerialLink_README.md 80, 140–141 und SerialLink_ESP32CAM_Setup.md 107 | Beide erwarten mm wie der Header. Der Sender weicht ab (A01). |
| Pegel.md 5–6 | Die Beschreibung „sofort“ lässt offen, ob die reale Schwellenüberschreitung oder der bereits gefilterte Alarm gemeint ist. 187 cm plus 8 cm ergeben 195 cm bzw. 1,95 m. |
