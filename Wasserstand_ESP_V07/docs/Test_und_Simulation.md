# Test und Simulation

## Zweck

Der Simulationsbetrieb erlaubt die Prüfung von Alarmierung, Weboberfläche,
Pumpensteuerung und Fehlerbehandlung, ohne den realen Wasserstand verändern zu
müssen. Die Bedienung erfolgt im Diagnosebereich der lokalen Weboberfläche.

## Simulation der Pegelschalter

Im Simulationsmodus werden die Anschlüsse der Pegelschalter zeitweise als
Ausgänge betrieben. AHHH, AHH, AH und AL können über die Weboberfläche
umgeschaltet werden. Aus der Kombination dieser Zustände erzeugt
`setPegelforSimulation()` einen künstlichen Wasserstand knapp oberhalb oder
unterhalb der entsprechenden Pegelgrenze.

Die normale Sensormessung verwendet dann diesen simulierten Pegel anstelle des
ADC-Ergebnisses. Dadurch durchläuft der Wert weiterhin die Mittelwertbildung,
Alarmzustandsberechnung und Pumpenlogik.

## Weitere Testfunktionen

Über die Weboberfläche lassen sich außerdem folgende Funktionen beeinflussen:

- Versand an den externen Webservice ein- oder ausschalten
- wiederkehrende HTTPS-Fehlercodes simulieren
- einen Watchdog-Timeout erzwingen
- Test-/Livekennzeichnung für Benachrichtigungen umschalten
- Handbetrieb der Pumpen aktivieren und einzelne Pumpen schalten
- Fehlerprotokoll löschen
- Gerät neu starten

Der tägliche Pumpentest besitzt zusätzlich eine optionale Compile-Time-
Debugkonfiguration, mit der sich die Zeitabläufe für Entwicklung und Prüfung
verkürzen lassen.

## Sicherheits- und Betriebshinweise

- Der Simulationsmodus verändert reale GPIO-Richtungen und kann dadurch an
  angeschlossener Hardware elektrische Signale erzeugen.
- Handbetrieb und simulierte Pegel können reale Pumpenausgänge beeinflussen.
- Der Watchdog-Test führt absichtlich zu einem Neustart.
- Die Diagnoseoberfläche besitzt derzeit keine Anmeldung. Testfunktionen
  sollten deshalb nur in einem vertrauenswürdigen Netzwerk erreichbar sein.

