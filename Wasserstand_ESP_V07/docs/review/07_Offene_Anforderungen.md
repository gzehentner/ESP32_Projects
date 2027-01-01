# Offene fachliche Entscheidungen

Die IDs bündeln Entscheidungen zu den Befunden. Die Werte im Code sind Beobachtungen. Die Freigabe der Betriebsregeln liegt beim Anlagenverantwortlichen.

| ID | Zu entscheiden | Warum die Antwort die Umsetzung ändert |
|---|---|---|
| F01 | Wie viel Zeit darf vom realen Pegelanstieg bis zum ersten und zweiten wirksamen Pumpenbefehl verstreichen, auch beim Start? | S05, Z01, Z02. Für die Frist fehlen maximaler Zufluss, nutzbares Restvolumen und Anlaufzeit. Die Filterverzögerung ist akzeptiert. Die maximale Gesamtzeit einschließlich Start und Netzwerkzugriffen bleibt offen. |
| F02 | Geklärt ist der Vorrang des Handbetriebs vor allen anderen Pumpenbefehlen. Offen bleibt, wann Test und Simulation enden oder gesperrt sein müssen. | S01–S03, Q01. Hand-Aus gilt auch bei Stufe 6 bis zur Rückstellung. Geplant sind 60 Minuten ab Aktivierung oder letztem manuellen Pumpenbefehl. |
| F03 | Welche Kontaktmuster sind physisch möglich? Welche Strombereiche, Messalter und Ersatzreaktionen gelten bei widersprüchlichen Signalen? | S04, S12, D03. Drahtbruch, echter Niedrigstand und fehlende Messung sind zu unterscheiden. Trockenlaufschutz klären. Eine unabhängige Pumpensteuerung steht laut Betreiber nicht zur Verfügung. |
| F04 | Geklärt. Nach Stromausfall darf A bei Stufe 4 aus bleiben, auch wenn sie vorher lief. | S10, T01. Ohne Neustart läuft A beim Übergang von 5 auf 4 wie bisher weiter. |
| F05 | Was gilt ohne gültigen Messwert? | S07, D01. Bei Stufe 5 nach fünf Minuten ohne Pegelrückgang B zuschalten. Jeder Rückgang startet die Frist neu. Bei Stufe 6 sofort beide anfordern. Der Betriebszeitausgleich während der Förderung bleibt gewünscht. |
| F06 | S08 regelt Stufe 6 einschließlich Neustart und Rückgang auf 5 oder 4. Welche Empfänger und Regeln gelten für die übrigen Startfälle und Entwarnungen? Wie lange sind Wiederholungen sinnvoll? | S08, S11, Z05. Versandversuch und bestätigte Zustellung sind getrennte Kriterien. |
| F07 | Geklärt sind die GPIO-Befehle als Grundlage der Laufzeiten und das Zurücksetzen nur bei deleteSetupFile = 1. | S09, Z03, Z07. Motorlauf erfordert Rückmeldung. Für gespeicherte Werte sind Einheit und Profilwechsel festzulegen. |
| F08 | Für UART zum zweiten ESP ist cm festgelegt. Wie wird die Gültigkeit signalisiert und welche Anforderungen gelten für POST? Wie groß dürfen Logs und Speicherbedarf werden? | A01, Z06, Z09. Änderungen am Datenformat und an der Aufbewahrung mit den Nutzern abstimmen. |

Zuerst F01–F03 mit Schaltplan und Anlagenbetrieb klären. Für die Abnahme je Betriebsart, Alarmstufe und Störfall beide zulässigen Ausgangswerte, die maximale Reaktionszeit und die Rückkehrbedingung festhalten.
