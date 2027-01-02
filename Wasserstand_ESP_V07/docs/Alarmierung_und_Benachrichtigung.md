# Alarmierung und Benachrichtigung

## Ermittlung des Alarmzustands

Das Programm ermittelt zwei voneinander unabhängige Alarmzustände:

1. Der Relaiszustand wird aus den digitalen Eingängen AHH, AH und AL gebildet.
2. Der Pegelzustand wird aus dem analog gemessenen Wasserstand und den
   konfigurierten Pegelgrenzen gebildet.

Für die Pegelauswertung wird eine Hysterese verwendet. Ein bereits erreichter
Alarmzustand wird dadurch erst verlassen, wenn der Messwert ausreichend unter
die zugehörige Schwelle gefallen ist. Dies verhindert häufiges Umschalten bei
Messwerten nahe einer Grenze.

`calculateWorstCaseAlarmState()` vergleicht beide Ergebnisse. Der jeweils
kritischere Zustand wird als globaler Alarmzustand verwendet. Dieser Zustand
beeinflusst die Pumpensteuerung und die Benachrichtigungen.

## Zustandsabhängige Benachrichtigungen

Die folgenden Versandregeln gelten für das Live-Profil. Im Dev-Profil
bleiben die lokale Alarmauswertung und die Pumpensteuerung aktiv.
Die Firmware verschickt dort weder E-Mails noch WhatsApp-Nachrichten.

Beim Start wird nur für Stufe 6 eine Meldung vorbereitet. Fehlt WLAN,
bleibt der Höchstalarm bis zur Verbindung vorgemerkt, solange Stufe 6
weiter besteht. Ein unveränderter Zustand löst keine Wiederholung aus.
Im Handbetrieb warnt der Text vor der übersteuerten Automatik.

Die derzeit vorgesehenen Übergänge sind:

| Änderung | Benachrichtigung |
| --- | --- |
| Wechsel auf 6 oder Start bei 6 | Höchstalarm |
| 6 → 5 oder 6 → 4 | Rückgang auf Alarmstufe 5 bzw. Warnstufe 4 |
| Anstieg in den Warnbereich | Warnung mit Verweis auf die externe Pegelanzeige |
| Anstieg in den Alarmbereich | Alarm und Aufforderung, eine Pumpe in Betrieb zu nehmen |
| Rückgang vom Alarm- in den Warnbereich | Information über den sinkenden Pegel |
| Rückgang in den Normalbereich | Entwarnung |

## E-Mail

E-Mails werden mit der Bibliothek `ESP Mail Client` über SMTP versendet. Das
Programm bereitet einen HTML- und einen Textinhalt vor; an die E-Mail wird im
aktuellen Stand jedoch nur der HTML-Inhalt übergeben. Der Textinhalt wird für
die WhatsApp-Nachricht verwendet. Der Betreff wird für jede Meldung neu erstellt.
Der Zusatz „Übung“ gilt nur bei aktivem Testversand.

Versandfehler werden über die serielle Diagnose ausgegeben. Der eigentliche
Versand erfolgt in der Hauptschleife, nachdem die Alarmzustandsauswertung eine
Nachricht angefordert hat.

## WhatsApp

Nach dem E-Mail-Versuch wird zusätzlich `sendWhatsAppMessage()` aufgerufen,
sofern zuvor die SMTP-Verbindung und Anmeldung erfolgreich waren. Der Aufruf
erfolgt auch dann, wenn das eigentliche Senden der E-Mail einen Fehler meldet.
Die Nachricht wird URL-kodiert und über die HTTP-Schnittstelle des externen
Dienstes CallMeBot verschickt.

Die WhatsApp-Funktion hängt damit von einem Drittanbieter, einer gültigen
Telefonnummer und einem gültigen API-Schlüssel ab. Diese Zugangsdaten sind im
aktuellen Quellcode hinterlegt und sollten bei einer Überarbeitung in eine
nicht versionierte Konfiguration verschoben werden.

