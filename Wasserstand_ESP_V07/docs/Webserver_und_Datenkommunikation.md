# Webserver und Datenkommunikation

## Überblick

Der ESP32 arbeitet gleichzeitig als lokaler Webserver und als HTTPS-Client.
Der lokale Webserver dient zur Anzeige und Bedienung. Als Client überträgt das
Gerät regelmäßig Mess- und Betriebsdaten an einen externen Webservice.

Die Netzwerkverbindung erfolgt im aktuellen Projekt über **WLAN**. Eine
kabelgebundene Ethernet-Schnittstelle ist nicht implementiert.

## Lokaler Webserver

Der Webserver läuft auf Port 80. Die HTML-Seiten werden zur Laufzeit im ESP32
erzeugt; es werden keine vollständigen Webseiten aus dem Dateisystem geladen.

| Pfad | Funktion |
| --- | --- |
| `/` und `/0.htm` | Hauptseite mit Wasserstand, Alarm-, Pumpen- und Diagnosewerten |
| `/graph.htm` | Diagramm der kurzfristig gespeicherten Wasserstände |
| `/filtered.htm` | Liste der gefilterten Wasserstands- und ADC-Werte |
| `/json` | Aktuelle Werte im JSON-Format |
| `/j.js` | JavaScript für die zyklische Aktualisierung der Hauptseite |
| `/f.css` | Stylesheet der Weboberfläche |
| `/c.php` | Verarbeitung von Bedien- und Testkommandos |
| `/d.php` | Empfang von Messdaten eines anderen Boards |
| `/r.htm` | Anzeige der zuletzt empfangenen Daten eines anderen Boards |
| `/update` | ElegantOTA-Weboberfläche für Firmwareupdates |

Nicht bekannte Pfade liefern eine 404-Seite, auf der zu Diagnosezwecken auch
die übergebenen HTTP-Parameter angezeigt werden.

## Messwertaktualisierung und Messwerthistorie

Der analoge Messwert wird mehrfach erfasst und gemittelt. Nach jeder
abgeschlossenen Mittelwertbildung werden Zeitstempel, Wasserstand und ADC-Wert
in Ringpuffern abgelegt. Ist der Puffer voll, werden die ältesten Werte
überschrieben.

Die Ringpuffer versorgen zwei Darstellungen:

- `/filtered.htm` zeigt die gespeicherten Werte als Tabelle.
- `/graph.htm` erzeugt daraus ein kurzfristiges Wasserstandsdiagramm.

Die Hauptseite ruft über JavaScript regelmäßig `/json` ab. Dadurch können sich
die angezeigten Werte aktualisieren, ohne die gesamte Seite neu zu laden.

## Übertragung zum externen Webservice

`sendPost()` überträgt die Betriebsdaten mit einem HTTPS-POST an einen bei
`bplaced.net` gehosteten Webservice. Die Nutzdaten werden als
`application/x-www-form-urlencoded` gesendet.

Übertragen werden:

- Board-ID
- aktueller gefilterter Wasserstand
- Status des Simulationsbetriebs
- Zustände der Pegelschalter AHH, AH und AL
- Zustände von Pumpe 1 und Pumpe 2
- Unix-Zeitstempel
- aufsummierte Laufzeiten beider Pumpen

Für Entwicklung und Livebetrieb existieren unterschiedliche Zielpfade und
Sendeintervalle. Der Livebetrieb sendet standardmäßig alle 60 Sekunden, die
Entwicklungsumgebung alle 10 Sekunden. Die Übertragung kann über die lokale
Weboberfläche ein- und ausgeschaltet werden.

Die TLS-Verbindung prüft den Server anhand eines im Programm hinterlegten
Root-Zertifikats. Bei wiederholten Übertragungsfehlern wird die WLAN-Verbindung
neu aufgebaut. Die Fehler werden zusätzlich protokolliert.

## Empfang von Daten anderer Boards

Der Endpunkt `/d.php` nimmt HTTP-Parameter eines entfernten Boards entgegen.
Aktuell werden Board-ID, Wasserstand, Simulationsstatus sowie die Zustände AHH,
AH und AL ausgewertet. `/r.htm` zeigt die zuletzt empfangenen Werte und einfache
Empfangsstatistiken an.

Diese HTTP-Kommunikation ist unabhängig von `SerialLink`: `/d.php` verwendet
das WLAN, während `SerialLink` eine direkte UART-Verbindung zwischen zwei
ESP32 beschreibt.

## Wichtige Einschränkungen

- Der lokale Webserver verwendet keine Anmeldung oder Zugriffskontrolle.
- Bedien-, Simulations-, Neustart- und OTA-Funktionen sind daher für alle
  Teilnehmer erreichbar, die Netzwerkzugriff auf das Gerät haben.
- Der Empfänger `/d.php` prüft derzeit weder Absender noch Authentizität der
  empfangenen Werte.

