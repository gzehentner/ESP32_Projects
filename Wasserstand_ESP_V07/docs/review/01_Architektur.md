# Architektur und Schnittstellen

Die beiden ESP32-Profile nutzen denselben kooperativen Ablauf. Die fachliche Trennung in Sensor, Pumpen und Kommunikation ist gut nachvollziehbar. Zeitbudget und Ausfallverhalten hängen jedoch an einer gemeinsamen Schleife. Eine Bibliothek darf intern eigene Tasks nutzen, ohne dass dadurch der aufrufende Steuerungspfad unabhängig wird.

```mermaid
flowchart TD
  Boot --> WLAN
  WLAN -->|Fehler| Boot
  WLAN -->|verbunden| Init[GPIO, ADC, LittleFS, Watchdog]
  Init --> Web[Handwerte kopieren, Zeit, Simulation, POST, Web und OTA]
  Web --> ADC[ADS1115 oder Simulation, Blockmittel]
  Web --> R[AHH, AH, AL]
  ADC --> M[Maximum beider Alarmstufen]
  R --> M
  M --> N[Nachrichten vorbereiten und ggf. senden]
  N --> T[Tagesprüfung und Automatik A/B]
  T --> L[Laufzeit und Zuordnung 1/2]
  L --> G[Auswahl Hand vor Test vor Automatik]
  G --> P[GPIO 32 und 33]
  P --> U[SerialLink]
  U --> Web
```

| Verantwortung | Beleg | Konsequenz für die Prüfung |
|---|---|---|
| Initialisierung | src/Wasserstand_V7.cpp 461–517, 581–595, 623–729 | WLAN entscheidet über den Eintritt in die Regelung. Ein fehlender ADS1115 bewirkt nur eine Diagnose. |
| Datenalter | src/EvaluateSensor.cpp 81–173, 186–216 und src/Wasserstand_V7.cpp 829–862 | POST sieht den vorherigen Stand. Kontakte werden pro Durchlauf gelesen, der Analogwert bleibt zwischen zwei Blöcken konstant. |
| Bedienung | src/Wasserstand_V7.cpp 743–745, 786–823, 846, 855 | Ein Webkommando kann bereits die Messquelle ändern, während die Pinrichtung und die kopierten Handwerte erst im nächsten Durchlauf folgen. |
| Pumpen | src/pumpControl.cpp 39–118, 273–336 | A/B, Zuordnung 1/2 und endgültiger Ausgangsbefehl sind drei verschiedene Zustände. Ein Laufnachweis fehlt in diesem Pfad. |
| Betriebsmittel | src/MyLittleFSLib.cpp 28–43, src/pumpControl.cpp 311–324 | Beim Wechsel liegt das Schreiben inklusive zwei Sekunden Pause vor der Ausgabe. |
| Fernanzeige | src/Wasserstand_V7.cpp 1090–1166 | UART sendet unabhängig von der Freigabe des HTTP-Versands und der ersten vollständigen Filterung. |

## A01 · UART überträgt Zentimeter als Millimeter

**P2 · Nachgewiesener logischer Fehler · Sicherheit hoch** für das Datenformat. Nutzung des Empfangswerts vor Ort unbekannt.

In `loop()` (src/Wasserstand_V7.cpp 1140–1150) geht der Zahlenwert aus `Current2Waterlevel()` (src/EvaluateSensor.cpp 122, 138) unverändert in `WaterLevelData.level_mm` (include/SerialLink.h 50). Die Webgrafik benutzt Zentimeter (src/server.cpp 758–785). Ein Empfänger gemäß Vertrag zeigt bei 190 cm nur 190 mm an. Das verfälscht die Ferndiagnose. Die lokale Entscheidung verwendet weiterhin cm.

**Vorschlag nach dem Review** — Einheit und Gültigkeit mit der Gegenstelle vereinbaren. Für den bestehenden mm-Vertrag am Sender umrechnen und vor dem ersten gültigen Wert keinen scheinbaren Nullpegel melden. T14 prüft beide Fälle.

## Kombinierte Ausfälle

1. Netzverlust im Betrieb erzwingt allein noch keinen Neustart. Kommt ein Reset hinzu, greift der Startpfad Z01. Ein funktionierender Watchdog garantiert deshalb keinen Wiederanlauf.
2. Bei blockiertem Versand bleibt der vorherige GPIO-Befehl bestehen. Je nach Flanke verzögert das Einschalten oder Abschalten. Auch die zeitgesteuerte Testphase kann sich verlängern.
3. Bei unterbrochenem Analogsignal und funktionierendem AH/AHH bleibt Stufe 5 möglich. Bei zusätzlich fehlendem AH kann AHH allein diesen Ersatzweg nicht aktivieren. Der unverdrahtete AHHH ist keine dritte Absicherung.
