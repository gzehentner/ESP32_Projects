# Architektur und Schnittstellen

## Ablauf der ESP32-Steuerung

Die lokale Pumpensteuerung startet auch ohne WLAN. In beiden ESP32-Profilen laufen Messung, Bedienung, Kommunikation und Pumpenausgabe in einer gemeinsamen Schleife. Die erste Pumpenausgabe erfolgt vor dem ersten WLAN-Verbindungsversuch. Bei bestehender Verbindung können POST und Alarmversand die nächste Ausgabe verzögern.

Das Diagramm zeigt den aktuellen Code. Die vorgemerkten Änderungen stehen weiter unten.

```mermaid
flowchart TD
  Boot["Start und Initialisierung von GPIO, ADC, SerialLink, LittleFS und Watchdog"] --> Start["Handwerte übernehmen, Zeit und Simulation aktualisieren"]
  Start --> Web["Bei WLAN: POST und Webanfragen bearbeiten"]
  Web --> OTA["OTA bedienen"]
  OTA --> ADC["Analogpegel oder Simulation auswerten"]
  OTA --> R["Relaiskontakte AHH, AH und AL auswerten"]
  ADC --> M["Höhere der beiden Alarmstufen übernehmen"]
  R --> M
  M --> N["Meldung vorbereiten und bei WLAN gegebenenfalls versenden"]
  N --> T["Tagesprüfung und Automatik A/B auswerten"]
  T --> L["Laufzeiten erfassen, A/B den Pumpen 1/2 zuordnen"]
  L --> G["Vorrang: Handbetrieb vor Pumpentest vor Automatik"]
  G --> P["GPIO32 und GPIO33 schalten"]
  P --> W["WLAN-Verbindung prüfen und bei Bedarf aufbauen"]
  W --> U["Serielle Bedienung und SerialLink"]
  U --> Start
```

## WLAN und lokale Regelung

`serviceWifi()` ruft nach der Pumpenausgabe den Verbindungsplaner `WifiSchedule` auf. Dieser steuert die Verbindungsversuche. `connectWifi()` startet den Aufbau ohne Warteschleife. Sobald die Verbindung steht oder wiederkehrt, richtet die Firmware die Zeitsynchronisation ein und startet mDNS und Webserver.

- **Kaltstart ohne WLAN.** Die lokale Schleife läuft weiter. Der frühere Befund einer Neustartschleife allein wegen fehlenden WLANs (Z01) beschreibt einen älteren Codezustand.
- **Verbindungsverlust.** Solange `wifiReady()` falsch ist, entfallen POST, Webbedienung und der Versand über E-Mail und WhatsApp. Die lokale Messung und Pumpenausgabe bleiben aktiv.
- **Langsame Gegenstelle.** Bei bestehendem WLAN liegen POST und Alarmversand vor der Pumpenausgabe. Während eines blockierenden Aufrufs bleibt der letzte GPIO-Befehl bestehen. Dadurch können sich Ein- und Ausschalten sowie das Ende einer Testphase verzögern.

Belege im Code sind [WLAN-Verwaltung](../../src/Wasserstand_V7.cpp#L423), [Verbindungsaufbau](../../src/myWiFiLib.cpp#L9) und [Aufruf nach der Pumpenausgabe](../../src/Wasserstand_V7.cpp#L1128).

## Messung, Bedienung und Pumpenausgabe

| Bereich | Aktuelles Verhalten | Code |
|---|---|---|
| Messung | Die Steuerung wertet die Kontakte in jedem Durchlauf aus. Im Livebetrieb liegen zwischen vollständigen Analogmittelwerten mindestens 60,6 s. Ein Fehler beim Start des ADS1115 wird protokolliert. | [ADC-Start](../../src/Wasserstand_V7.cpp#L668), [Pegelauswertung](../../src/EvaluateSensor.cpp#L75) |
| Bedienung | Die Schleife übernimmt Handwerte und setzt die Pinrichtung vor der Webbedienung. Ein Webkommando kann die Messquelle noch im selben Durchlauf ändern. Pinrichtung und Handwerte folgen im nächsten Durchlauf. | [Beginn der Schleife](../../src/Wasserstand_V7.cpp#L828) |
| Pumpenzuordnung | A und B bezeichnen Haupt- und Zusatzpumpe. Die Zuordnung legt fest, welche physische Pumpe welche Rolle übernimmt. Beim Wechsel kann das Speichern die Ausgabe um die Schreibpause von zwei Sekunden verzögern. | [Zuordnung](../../src/pumpControl.cpp#L296), [Dateizugriff](../../src/MyLittleFSLib.cpp#L28) |
| Schaltbefehle | Handbetrieb hat auch bei Stufe 6 Vorrang. Danach folgen aktive Testphasen und Automatik. In der Testpause greift ohne Handbetrieb die Automatik. Die GPIO-Befehle belegen keinen tatsächlichen Motorlauf. | [Ausgabe](../../src/pumpControl.cpp#L273) |
| Laufzeit und POST | Beide verwenden derzeit die Automatikwerte. POST läuft vor der neuen Messung und Ausgabe. Die Zähler werden vor der neuen Pumpenzuordnung aktualisiert. | [POST](../../src/ProjClient.cpp#L164), [Zählung](../../src/pumpControl.cpp#L39) |
| Entwicklungsstart | Bei `deleteSetupFile == 0` wird `/setup.ini` vor dem Einlesen gelöscht. Nach erfolgreichem Löschen starten Zuordnung und Laufzeitzähler bei null. Die Bedingung ist vertauscht. Vorgesehen ist, dass nur `deleteSetupFile == 1` die Datei löscht und `0` sie erhält (Z03). | [Startlogik](../../src/Wasserstand_V7.cpp#L745) |

## A01 · Wasserstand über UART in Zentimetern

**Aktuell unkritisch.** Die UART-Verbindung zum zweiten ESP wird vor Ort derzeit nicht genutzt. Die ESP32-Firmware initialisiert SerialLink dennoch mit 9600 Baud auf GPIO4 (RX) und GPIO27 (TX). Sie versucht regelmäßig zu senden, unabhängig von WLAN, POST und dem Abschluss des ersten Filterblocks.

Der Sender schreibt den Zahlenwert in Zentimetern unverändert in das als Millimeter deklarierte Feld `WaterLevelData.level_mm`. So könnte ein Empfänger den Wert 190 für 190 cm als 190 mm interpretieren. Die lokale Steuerung rechnet weiterhin in Zentimetern.

**Vor Inbetriebnahme des zweiten ESP** auf beiden Seiten `level_cm` verwenden und die Protokollbeschreibung anpassen. Der Zahlenwert bleibt unverändert. [Test T14](06_Testmatrix.md) prüft, dass der Empfänger vor dem ersten gültigen Messwert keinen scheinbaren Nullpegel anzeigt und anschließend 190 cm als 190 cm erhält.

Belege im Code sind [Initialisierung](../../src/Wasserstand_V7.cpp#L697), [Sendepfad](../../src/Wasserstand_V7.cpp#L1263) und [Datenformat](../../include/SerialLink.h#L50).

## Festlegungen für spätere Änderungen

| Bezug | Festlegung |
|---|---|
| S01 · Handbetrieb | Höchste Priorität beibehalten. Lokaler Countdown von 60 Minuten ab Aktivierung oder letzter manueller Pumpenschaltung. Restzeit im Web anzeigen, letzte fünf Minuten rot blinkend. Danach automatisch zurückschalten. |
| S02 · Tagesprüfung | Läuft mindestens eine Pumpe, entfällt der Termin. Erst zum nächsten regulären Termin nach Ende des Pumpbetriebs wieder prüfen. |
| S03, S05 · Simulation | Laut Betreiber ist der Richtungswechsel der Relais-Eingänge elektrisch unkritisch. Simulierte Sensorwerte beeinflussen die realen Pumpenbefehle. Filterverzögerung und gemischte Messblöcke sind akzeptiert. Vor und nach dem Wechsel sollten beide Pumpen möglichst stillstehen. Keine Zwangsabschaltung. |
| S04 · Relais | Derzeit kann bei fehlerhaft niedrigem Analogwert und inaktivem AH der Kontakt AHH allein keinen Start auslösen. Künftig soll AHH allein in der Automatik dafür ausreichen. |
| S08 · Höchstalarm | Bei jedem Eintritt in Stufe 6 und beim Start mit Stufe 6 einmalig per E-Mail und WhatsApp alarmieren. Bei unveränderter Stufe keine Wiederholung. Meldung an den Handbetrieb anpassen und Rückgänge auf 5 oder 4 melden. |
| Z05 · Versand | WhatsApp auch bei fehlgeschlagener SMTP-Verbindung, Anmeldung oder E-Mail-Übertragung versuchen. |
| S09 · Laufzeit und POST | Für beide ausschließlich die Datenquelle auf die zuletzt ausgegebenen GPIO-Befehle aus `lastPumpOutputs()` umstellen. Zählintervalle, Pumpenwechsel, Speicherung und POST-Format beibehalten. |

Die Meldungstexte und Schaltfälle stehen in der [Steuerungslogik](02_Steuerungslogik.md), die Versandfehler unter [Z05](03_Zuverlaessigkeit.md) und die Prüffälle in der [Testmatrix](06_Testmatrix.md).
