# Dokumentation Wasserstand ESP V07

Diese Seite ist der zentrale Einstiegspunkt für die technische Dokumentation
des Projekts.

> **Die automatische Pumpensteuerung hängt allein vom ESP32 ab.**
> Fällt er aus, übernimmt keine unabhängige Rückfallebene die Steuerung.
> Siehe [Ausfall und Wiederanlauf](Systembetrieb_und_Diagnose.md#ausfall-und-wiederanlauf).

## Hardware und Anschlüsse

- [Pinbelegung](Pinbelegung.md)  
  Übersicht über die Ein- und Ausgänge, GPIOs und externen Anschlüsse.

- [Pumpenausgänge GPIO32 und GPIO33](Pumpenausgaenge_GPIO32_GPIO33.md)  
  Beschreibung der Pumpenausgänge, ihrer Betriebsarten und Ansteuerlogik.

- [Pegelgrenzen](Pegel.md)  
  Übersicht der konfigurierten Wasserstands- und Alarmschwellen.

## Bedienung und Kommunikation

- [Webserver und Datenkommunikation](Webserver_und_Datenkommunikation.md)  
  Lokale Weboberfläche, Messwerthistorie sowie Senden und Empfangen von Daten.

- [SerialLink](SerialLink_README.md)  
  Serielle Kommunikation zwischen dem Wasserstand-ESP32 und einem zweiten ESP32.

- [SerialLink auf ESP32-CAM](SerialLink_ESP32CAM_Setup.md)  
  Einrichtung, Verkabelung und Beispielintegration für einen ESP32-CAM.

## Alarmierung und Betrieb

- [Alarmierung und Benachrichtigung](Alarmierung_und_Benachrichtigung.md)  
  Ermittlung des Alarmzustands sowie Benachrichtigung per E-Mail und WhatsApp.

- [Systembetrieb und Diagnose](Systembetrieb_und_Diagnose.md)  
  WLAN, Zeitsynchronisation, Watchdog, OTA, Diagnose und Build-Konfigurationen.

- [Persistenz und Fehlerprotokoll](Persistenz_und_Fehlerprotokoll.md)  
  LittleFS, dauerhafte Pumpenwerte und rotierendes Fehlerprotokoll.

## Test

- [Test und Simulation](Test_und_Simulation.md)  
  Simulation von Pegelzuständen, Kommunikationsfehlern und Watchdog-Timeouts.

