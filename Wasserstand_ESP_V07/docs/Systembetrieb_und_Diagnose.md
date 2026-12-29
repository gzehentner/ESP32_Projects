# Systembetrieb und Diagnose

## Ausfall und Wiederanlauf

Nach Angabe des Anlagenbetreibers vom 29.12.2026 steuert ausschließlich der
ESP32 beide Pumpen. Bei einem Ausfall des ESP32 fällt die automatische
Pumpensteuerung aus. Es gibt keine unabhängige Rückfallebene. Auch die
Pegelschalter benötigen für die automatische Ansteuerung den ESP32.

Die Firmware wertet die lokalen Eingänge aus und schreibt die Pumpenbefehle,
bevor sie den ersten WLAN-Verbindungsversuch startet. Das gilt auch nach
einer Stromunterbrechung. Der elektrische Zustand der Ausgänge während des
Resets und die reale Anlaufzeit müssen am Prüfstand verifiziert werden.

## WLAN-Verbindung

Das Gerät arbeitet als WLAN-Station. Die Hauptschleife wartet weder auf
die Anmeldung noch auf die Zuweisung einer IP-Adresse. Fehlendes WLAN
löst keinen Neustart aus. Die lokale Messung und Pumpensteuerung laufen
auch ohne Verbindung.

- Nach zehn Sekunden ohne Verbindung meldet die Firmware den Offlinebetrieb.
  Sie versucht die Anmeldung alle 30 Sekunden ab dem ersten Versuch erneut.
- Beim Verlust einer bestehenden Verbindung startet sofort ein neuer Versuch.
  Bei weiterem Ausfall gilt wieder der 30-Sekunden-Abstand.
- Sobald die Verbindung steht, startet die Firmware Webserver, mDNS und
  NTP und gibt die IP-Adresse seriell aus. Bei erneutem Verbindungsaufbau
  werden die Dienste wieder gestartet.
- Ausfall und Wiederherstellung erscheinen seriell und bei verfügbarem
  LittleFS einmal je Zustandswechsel in `/error.log`. Ohne gültige Uhrzeit
  enthält der WLAN-Eintrag die Sekunden seit dem Start.
- Offline entfallen POST, E-Mail und WhatsApp. Die Firmware holt dabei
  ausgefallene Alarmmeldungen nicht automatisch nach.

Nach sechs aufeinanderfolgenden negativen POST-Ergebnissen stößt
`restartWiFi()` eine Neuverbindung ohne Warteschleife an. Bei bestehendem
WLAN können Netzwerkaufrufe weiterhin die Pumpenausgabe verzögern (Z02).

Die WLAN-Zugangsdaten sind derzeit als Konstanten im Header hinterlegt. Für
eine veröffentlichte oder gemeinsam genutzte Codebasis sollten sie in eine
nicht versionierte lokale Konfiguration ausgelagert werden.

## Zeitsynchronisation

Datum und Uhrzeit werden per NTP von `at.pool.ntp.org` bezogen. Die konfigurierte
Zeitzone enthält die Regeln für mitteleuropäische Sommer- und Winterzeit.

Die Uhrzeit wird benötigt für:

- Zeitstempel der Messwerthistorie
- Einträge im Fehlerprotokoll
- Datenübertragung zum externen Webservice
- täglichen Pumpentest

Solange noch keine plausible NTP-Zeit vorliegt, wird der zeitgesteuerte
Pumpentest nicht ausgelöst.

## Watchdog und Neustartdiagnose

Der ESP32 Task-Watchdog ist mit einem Timeout von 20 Sekunden aktiviert. Die
Hauptschleife setzt ihn regelmäßig zurück. Blockiert die Programmausführung zu
lange, löst der Watchdog einen Neustart aus.

Beim nächsten Start liest das Programm die ESP32-Neustartursache. Unerwartete
Ursachen werden mit dem Zeitpunkt und dem numerischen Grund in `/error.log`
geschrieben. Watchdog-Neustarts werden zusätzlich auf der seriellen
Schnittstelle hervorgehoben.

## OTA-Firmwareupdate

ElegantOTA ist in den lokalen Webserver eingebunden. Die Updateoberfläche ist
unter `/update` erreichbar; `ElegantOTA.loop()` wird fortlaufend in der
Hauptschleife bearbeitet.

Das Projekt enthält einen älteren Codehinweis, dass ein OTA-Update wegen zu
wenig freiem Programmspeicher fehlschlagen kann. Die Funktion sollte deshalb
auf der konkret verwendeten Partitionierung praktisch geprüft werden.

## Serielle Wartungsbefehle

Die USB-/Debug-Schnittstelle arbeitet mit 115200 Baud. Neben den laufenden
Diagnoseausgaben werden einfache Texteingaben ausgewertet:

| Befehl | Wirkung |
| --- | --- |
| `rm` | setzt die erfassten Laufzeit-Maximalwerte zurück |
| `reboot` | startet den ESP neu |

Die Eingabe wird als vollständige Zeichenkette gelesen. Abhängig vom
Terminalprogramm können angehängte Zeilenendezeichen verhindern, dass ein
Befehl exakt erkannt wird.

## Laufzeit- und Systemdiagnose

Das Programm misst Laufzeiten wichtiger Abschnitte und merkt sich jeweilige
Maximalwerte. Die lokale Hauptseite zeigt unter anderem folgende Informationen:

- aktuelle und maximale Programmlaufzeiten
- Laufzeit der externen Datenübertragung
- freien Heap-Speicher
- WLAN-Signalstärke und lokale IP-Adresse
- Kommunikations- und Empfangsstatistiken
- Softwareversion und Entwicklungs-/Livezustand

Diese Angaben dienen hauptsächlich der Fehlersuche und der Beurteilung, ob die
Hauptschleife rechtzeitig weiterläuft.

## Build-Konfigurationen

`platformio.ini` definiert drei Umgebungen:

| Umgebung | Zweck |
| --- | --- |
| `esp32devkitC_dev` | ESP32-Entwicklungssystem mit kurzen Testintervallen |
| `esp32devkitC_live` | Livegerät mit produktiven Intervallen und Zielpfad |
| `native` | native Umgebung für ausgewählte Tests ohne ESP32-Hardware |

Die ESP32-Umgebungen verwenden das Arduino-Framework, einen ADS1115 und eine
eigene Partitionstabelle. Der Build-Schalter `isLiveSystem` bestimmt unter
anderem Sendeintervall, externen Zielpfad und die anfängliche Freigabe der
Datenübertragung.

