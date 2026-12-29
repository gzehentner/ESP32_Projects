# Empfohlene Reihenfolge

Dieser Plan folgt aus der statischen Prüfung. Er beschreibt spätere Änderungen. Im Review wurden keine Korrekturen umgesetzt.

| Schritt | Arbeit | Nachweis vor Abschluss |
|---|---|---|
| 1 · Schutzfunktion festlegen | F01–F04 priorisieren. Die fehlende unabhängige Rückfallebene berücksichtigen. Externe Verriegelungen und Rückmeldungen prüfen und dokumentieren. | Freigegebene Zustandstabelle mit Wiederanlauf und Fristen. |
| 2 · Testbasis herstellen | Q02, Q05. Hosttests von Arduino und LittleFS trennen, Versionen festhalten. Die beiden Puffergrenzen Q03 und Z04 vor weiteren Geräteversuchen korrigieren. | T10, T15 sowie reproduzierbare Ist-Fälle aus T01–T07. |
| 3 · Lokalbetrieb sichern | Z01, Z02, S01–S05, S10, Q01. Ausgänge und Messung vor Netzabhängigkeiten initialisieren. Eine zentrale Ausgabeentscheidung einführen, Diagnose isolieren und langsame Dienste zeitlich entkoppeln. | T01–T03, T05, T08 mit protokollierter maximaler Latenz, auch bei kombinierten Fehlern. |
| 4 · Schalt- und Meldeverhalten korrigieren | S06–S08, S11, Z05. F05–F06 umsetzen. Hysterese, Zeitbasis und Meldeereignisse getrennt prüfen. | T04, T06, T07 mit allen Sprüngen und Kanalfehlern. |
| 5 · Betriebsdaten absichern | S09, Z03, Z07–Z09. Wirksame Befehle zählen, Zustände mit Einheit sichern, Loggrenzen bei jedem Schreiber einhalten. | T09, T11–T13 einschließlich unterbrochenem Speichern. |
| 6 · Diagnose und Dokumentation angleichen | A01, Q04, S12, Z06, D01–D03. Schnittstellen abstimmen und geprüfte Profilwerte in Betriebsunterlagen übernehmen. | T02, T06, T08, T14 und erneuter Abgleich beider Profile. |

## Spätere Abnahme

Nach den isolierten Tests an einem getrennten Prüfstand die Kontaktpolarität, Startzustände, reale Schaltzeiten und Wiederanläufe überprüfen. Dabei GPIO-Befehl, Schütz und Förderwirkung getrennt beobachten. Unter wiederholten Netz- und Dateifehlern zusätzlich größten freien Heapblock, maximale Schleifenzeit, Resetgründe und Loggröße aufzeichnen. Ein bestandener Hosttest allein belegt keine Anlagenwirkung.
