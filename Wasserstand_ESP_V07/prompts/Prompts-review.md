# Auftrag: Agentischer Code-Review des gesamten Projekts

Führe einen umfassenden, agentischen Code-Review dieses
ESP32-Projekts durch.

Ziel ist es, Programmierfehler, logische Fehler, Designschwächen,
Probleme im Langzeitbetrieb und Verbesserungspotenziale
systematisch zu identifizieren.

## 1. Organisation

Setze drei spezialisierte Unteragenten parallel ein.

### Agent 1 – Funktionale Sicherheit und Steuerungslogik

Untersuche insbesondere:
- Wasserstandsmessung und Sensorverarbeitung
- Plausibilitätsprüfung der Sensorwerte
- Pumpensteuerung und Pumpenwechsel
- Alarmierung und Alarmgrenzen
- Handbetrieb und Automatikbetrieb
- Simulationsbetrieb
- Verhalten bei Sensorausfällen
- Verhalten bei Neustart und Stromausfall
- Wechselwirkungen zwischen Betriebszuständen

### Agent 2 – Zuverlässigkeit und Langzeitbetrieb

Untersuche insbesondere:
- Blockierende Funktionsaufrufe
- Netzwerkkommunikation und Timeouts
- WLAN-Ausfälle und Wiederverbindungen
- Watchdog und Neustartverhalten
- Speicherverwaltung und Heap-Fragmentierung
- Zeitsteuerungen und millis()-Überlauf
- Dateisystem und Persistenz
- Fehlerbehandlung und Wiederanlauf
- Ressourcenverbrauch

### Agent 3 – Architektur und Codequalität

Untersuche insbesondere:
- Softwarearchitektur und Modularisierung
- Globale Variablen und Abhängigkeiten
- Zustandsverwaltung
- Redundanten und ungenutzten Code
- Wartbarkeit und Erweiterbarkeit
- Testbarkeit und vorhandene Tests
- PlatformIO-Konfiguration
- Trennung von Entwicklungs- und Produktivbetrieb
- Grundsätzliche Designentscheidungen

## 2. Umgang mit der Dokumentation

Die Dokumentation im Verzeichnis docs wurde teilweise durch
KI aus dem bestehenden Quellcode generiert.

Sie ist daher keine unabhängige Anforderungsspezifikation.

Die drei Unteragenten sollen im ersten Durchgang den Quellcode
unabhängig von der Dokumentation analysieren.

Erst nach Abschluss dieser Analyse sollen die Ergebnisse mit
der vorhandenen Dokumentation abgeglichen werden.

Hinterfrage auch konsistent implementiertes und dokumentiertes
Verhalten hinsichtlich seiner fachlichen Plausibilität.

Kennzeichne unklare Anforderungen ausdrücklich.

Erfinde keine Anforderungen und stelle Annahmen nicht als
gesicherte Tatsachen dar.

## 3. Aufgaben des Hauptagenten

Übernimm selbst die Koordination der Unteragenten.

- Verschaffe dir einen Überblick über das Gesamtsystem.
- Untersuche insbesondere modulübergreifende Wechselwirkungen.
- Überprüfe die Befunde der Unteragenten unabhängig.
- Hinterfrage die Schlussfolgerungen der Unteragenten kritisch.
- Suche gezielt nach Gegenbeispielen.
- Sortiere Falschmeldungen aus.
- Fasse doppelte Befunde zusammen.
- Prüfe die Übereinstimmung mit der Dokumentation.
- Identifiziere fehlende oder widersprüchliche Anforderungen.
- Erstelle eine gemeinsame Risikobewertung.

## 4. Klassifizierung der Befunde

Unterscheide zwischen:

- Nachgewiesener Programmierfehler
- Nachgewiesener logischer Fehler
- Begründeter Fehlerverdacht
- Designschwäche
- Verbesserungsvorschlag
- Unklare Anforderung
- Dokumentationsfehler

Bewerte jeden Befund nach seiner Priorität:

P0 – Kritisch: Gefährdung der Schutzfunktion
P1 – Hoch: Ausfall wichtiger Funktionen
P2 – Mittel: Einschränkung der Zuverlässigkeit
P3 – Niedrig: Wartbarkeit und Codequalität
P4 – Optional: Optimierung

## 5. Dokumentation der Befunde

Dokumentiere jeden Befund mit:

- Eindeutiger ID
- Aussagekräftigem Titel
- Kategorie
- Priorität
- Datei und Zeilennummer
- Betroffener Funktion
- Beschreibung des Problems
- Technischer Begründung
- Möglichem Fehlerszenario
- Auswirkungen auf den Anlagenbetrieb
- Sicherheit der Einschätzung
- Lösungsvorschlag
- Vorschlag zur Verifikation oder für einen Testfall

## 6. Ergebnisse

Erstelle im Verzeichnis docs/review/ folgende Dateien:

00_Zusammenfassung.md
01_Architektur.md
02_Steuerungslogik.md
03_Zuverlaessigkeit.md
04_Codequalitaet.md
05_Dokumentationspruefung.md
06_Testmatrix.md
07_Offene_Anforderungen.md
08_Massnahmenplan.md

Erstelle alle Dokumente in deutscher Sprache.

Verwende übersichtliche Tabellen und bei Bedarf
Mermaid-Diagramme zur Darstellung von Abläufen,
Abhängigkeiten und Zustandsübergängen.

## 7. Rahmenbedingungen

- Verändere keinen bestehenden Quellcode.
- Verändere keine bestehenden Konfigurationsdateien.
- Verändere keine bestehende Dokumentation.
- Erstelle neue Dateien ausschließlich unter docs/review/.
- Führe keine Firmware-Uploads durch.
- Führe keine OTA-Updates durch.
- Greife nicht auf angeschlossene Hardware zu.
- Greife nicht auf produktive Webservices zu.
- Führe keine Git-Commits durch.
- Statische Analysen sind erlaubt.
- Hardwareunabhängige Tests sind erlaubt, sofern dadurch
  keine bestehenden Projektdateien verändert werden.

## 8. Arbeitsweise

Arbeite selbstständig und systematisch.

Bevorzuge eine gründliche Analyse gegenüber einer möglichst
großen Anzahl von Befunden.

Untersuche auch seltene Fehlerfälle und Kombinationen
mehrerer gleichzeitig auftretender Fehler.

Berücksichtige insbesondere, dass es sich um eine
ESP32-basierte Wasserstandsüberwachung mit automatischer
Pumpensteuerung handelt, die für einen dauerhaften,
unbeaufsichtigten Betrieb vorgesehen ist.

Führe den vollständigen Review durch, bevor du konkrete
Änderungen am Produktivcode vorschlägst.

Behebe in dieser Phase noch keine Fehler.

Berichte mir anschließend über:
- Die wichtigsten Erkenntnisse
- Die kritischsten Schwachstellen
- Die grundsätzliche Qualität der Architektur
- Die offenen fachlichen Fragen
- Die empfohlene Reihenfolge der weiteren Arbeiten
- Die Grenzen der durchgeführten Analyse