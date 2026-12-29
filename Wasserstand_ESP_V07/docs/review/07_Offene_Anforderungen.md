# Offene fachliche Entscheidungen

Die IDs bündeln Entscheidungen zu den Befunden. Die Werte im Code sind Beobachtungen. Die Freigabe der Betriebsregeln liegt beim Anlagenverantwortlichen.

| ID | Zu entscheiden | Warum die Antwort die Umsetzung ändert |
|---|---|---|
| F01 | Wie viel Zeit darf vom realen Pegelanstieg bis zum ersten und zweiten wirksamen Pumpenbefehl verstreichen, auch beim Start? | S05, Z01, Z02. Für die Frist fehlen maximaler Zufluss, nutzbares Restvolumen und Anlaufzeit. „Sofort“ nach dem Filtern kann bereits zu spät sein. |
| F02 | Ist Hand-Aus eine Wartungssperre? Wer darf sie aufheben? Wann müssen Test und Simulation enden oder gesperrt sein? | S01–S03, Q01. Ein erzwungener Start bei Wartung und ein blockierter Start bei Hochwasser haben unterschiedliche Folgen. Vor einer Prioritätsänderung die unabhängigen Sperren klären. |
| F03 | Welche Kontaktmuster sind physisch möglich? Welche Strombereiche, Messalter und Ersatzreaktionen gelten bei widersprüchlichen Signalen? | S04, S12, D03. Drahtbruch, echter Niedrigstand und fehlende Messung sind zu unterscheiden. Trockenlaufschutz klären. Eine unabhängige Pumpensteuerung steht laut Betreiber nicht zur Verfügung. |
| F04 | Wie soll die Anlage bei Stufe 4 nach Spannungswiederkehr reagieren? Darf ein früherer Lauf fortgesetzt werden? | S10, Z01. Der alte Haltezustand fehlt. Ein Start allein aus gespeicherten Werten ist fachlich nicht abgesichert. |
| F05 | Soll B nach fünf Minuten Daueralarm, fünf Minuten Lauf von A oder einer anderen Frist starten? Ist ein Wechsel unter Last zulässig? | S07, D01. Bei 5→4→5 liefern beide Zeitbasen verschiedene Ergebnisse. Mindestlaufzeiten und Schalthäufigkeit festlegen. |
| F06 | Welche Ereignisse müssen beim Start, bei Stufe 6 und bei Entwarnung an welche Empfänger gehen? Wie lange sind Wiederholungen sinnvoll? | S08, S11, Z05. Versandversuch und bestätigte Zustellung sind getrennte Kriterien. |
| F07 | Wird Automatikzeit, wirksame Befehlszeit oder tatsächliche Motorlaufzeit benötigt? Welcher Verlust beim Reset ist tolerierbar? | S09, Z03, Z07. Motorlauf erfordert Rückmeldung. Für gespeicherte Werte sind Einheit und Profilwechsel festzulegen. |
| F08 | Welche Gegenstellen nutzen UART und POST, welche Einheiten und Gültigkeitsmerkmale erwarten sie? Wie groß dürfen Logs und Speicherbedarf werden? | A01, Z06, Z09. Änderungen am Datenformat und an der Aufbewahrung mit den Nutzern abstimmen. |

Zuerst F01–F04 mit Schaltplan und Anlagenbetrieb klären. Für die Abnahme je Betriebsart, Alarmstufe und Störfall beide zulässigen Ausgangswerte, die maximale Reaktionszeit und die Rückkehrbedingung festhalten.
