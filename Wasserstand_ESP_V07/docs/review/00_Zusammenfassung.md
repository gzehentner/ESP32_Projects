# Review der Wasserstandsüberwachung ESP32 V07

Stand 29.12.2026 · Statische Prüfung des vorliegenden Arbeitsstands

> **Nachtrag zu Z01 und Q03.** Die folgenden Befunde und Zeilennummern beschreiben den ursprünglichen Prüfstand des Codes. Die Firmware startet den WLAN-Aufbau inzwischen nach der ersten Pumpenausgabe und verwendet einen Hostnamen ohne festen Kopierpuffer. Der [Betriebsablauf](../Systembetrieb_und_Diagnose.md#wlan-verbindung) ist aktualisiert. Der Anlagentest steht aus.

**Die lokale Pumpensteuerung erreicht bei einem Start ohne WLAN ihre Hauptschleife nicht.** Das ist der wichtigste Befund für den unbeaufsichtigten Betrieb. Bei Stromwiederkehr kann der Router später verfügbar sein als die Steuerung. Bleibt die Verbindung aus, wiederholt sich der Neustart. Laut [Anlagenbetreiber](../Systembetrieb_und_Diagnose.md#ausfall-und-wiederanlauf) gibt es keine unabhängige Rückfallebene für die automatische Pumpensteuerung.

## Gemeinsame Risikobewertung

| Priorität | Anzahl | Bedeutung im Review |
|---|---:|---|
| P0 | 5 | Schutzfunktion kann ausfallen oder übersteuert werden |
| P1 | 12 | Wichtige Funktion gefährdet, darunter auch ein reines Dev-Problem |
| P2 | 12 | Zuverlässigkeit, Diagnose oder Betriebsdaten eingeschränkt |
| P3 | 1 | Reproduzierbarkeit der Builds |
| P4 | 0 | Keine rein optionale Optimierung separat erfasst |

30 Befunde einschließlich drei eigener Dokumentationsbefunde. Die Priorität bewertet die mögliche Auswirkung. Sie sagt weder etwas über die Eintrittshäufigkeit noch über die Sicherheit des Nachweises aus. Die fünf P0-Fälle sind keine fünf nachgewiesenen Programmierfehler.

| P0 | Auslöser | Ergebnis und Einschränkung |
|---|---|---|
| Z01 | Start ohne WLAN | Neustart vor lokaler Pumpeninitialisierung. Verbindungsverlust im laufenden Betrieb hat einen anderen Pfad. |
| S01 | Handbetrieb mit beiden Befehlen aus | Vorrang vor Pumpentest und Automatik auch bei Stufe 6 bestätigt. Geplant ist die Rückkehr zur Automatik 60 Minuten nach Aktivierung oder letztem manuellen Pumpenbefehl. |
| S02 | Tagesprüfung bei laufenden Pumpen | Für später vorgesehen. Läuft mindestens eine Pumpe, entfällt die Prüfung. Erst zum nächsten regulären Termin nach Ende des Pumpbetriebs wieder prüfen. |
| S03 | Simulation bei angeschlossener Anlage | Die Relais-Eingänge können laut Betreiber bei vorhandener Beschaltung ohne elektrische Folgen als Ausgänge arbeiten. Simulierte Sensorwerte beeinflussen weiterhin die realen Pumpenbefehle. |
| S04 | Unbrauchbarer Analogwert und inkonsistente Kontakte | Bei einem fehlerhaft niedrigen Analogwert und fehlendem AH löst AHH allein keinen Pumpenstart aus. Künftig soll AHH allein in der Automatik einen Pumpenstart auslösen können. |

## Weitere entscheidende Ergebnisse

- Die Modulaufteilung erleichtert die Prüfung. Gemeinsame globale Zustände und synchrone Kommunikation vor der Ausgabe erschweren verbindliche Reaktionszeiten. Zwischen zwei vollständigen Mittelwerten liegen im Livebetrieb mindestens 60,6 Sekunden. Der Betreiber akzeptiert die Verzögerung durch die Mittelwertbildung.
- Bei Stufe 5 soll B nach fünf Minuten ohne Pegelrückgang zuschalten. Jeder gemessene Rückgang startet die Frist neu. Bei Stufe 6 sofort beide Pumpen anfordern (S07).
- Aktuell kann die Meldung bei Stufe 6 fehlen. Künftig gilt bei jedem Eintritt in Stufe 6 und beim Start mit Stufe 6 einmalig Höchstalarm (S08). Zu beheben (Z05) ist der Ausfall des WhatsApp-Versuchs bei Fehlern der SMTP-Verbindung oder Anmeldung.
- Der Entwicklungsschalter deleteSetupFile ist vertauscht. Aktuell löscht 0 die setup.ini, vorgesehen ist 1 (Z03). Laufzeitzähler und POST sollen künftig die endgültigen GPIO-Schaltbefehle verwenden (S09).

**Empfehlung:** Zuerst Reaktionsfristen, Wartungssperren, Sensorersatz und Wiederanlauf festlegen. Danach lokale Steuerung vom Netzwerk unabhängig machen und die Betriebsarten anhand der endgültigen GPIO-Befehle prüfen.

## Wegweiser

| Bericht | Inhalt |
|---|---|
| [Architektur](01_Architektur.md) | Ablauf, Zusammenwirken, A01 |
| [Steuerungslogik](02_Steuerungslogik.md) | S01–S12 |
| [Zuverlässigkeit](03_Zuverlaessigkeit.md) | Z01–Z09 |
| [Codequalität](04_Codequalitaet.md) | Q01–Q05 |
| [Dokumentationsprüfung](05_Dokumentationspruefung.md) | D01–D03 und bestätigte Aussagen |
| [Testmatrix](06_Testmatrix.md) | Modellrechnungen und 15 geplante Prüfungen |
| [Offene Anforderungen](07_Offene_Anforderungen.md) | Acht fachliche Entscheidungen |
| [Maßnahmenplan](08_Massnahmenplan.md) | Reihenfolge und Abnahme |

## Vorgehen und Grenzen

Drei parallele Fachprüfungen untersuchten zuerst den Quellcode. Die Hauptprüfung verfolgte die Pfade über Modulgrenzen, prüfte Gegenbeispiele und glich die Befunde mit den Markdown-Unterlagen ab. Im Fokus standen die ESP32-Profile, eigene Firmwaremodule, Header, PlatformIO-Konfiguration und vorhandenen Pumpentests. Bibliotheksinternas, Hilfsskripte, historische Artefakte und Gegenstellen wurden nicht vollständig geprüft.

Kein Firmware-Build, keine Ausführung der C++-Tests, keine Uploads, keine Hardware- oder Produktivzugriffe. Die Modellrechnungen prüfen ausgewählte Bedingungen. Reale Latenzen, Heapentwicklung, elektrische Pegel, tatsächliche Pumpenleistung und externe Verriegelungen bleiben ungemessen. Der Bericht ist keine Freigabe für den Anlagenbetrieb.
