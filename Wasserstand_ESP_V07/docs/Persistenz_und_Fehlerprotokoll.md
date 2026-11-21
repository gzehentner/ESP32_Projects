# Persistenz und Fehlerprotokoll

## LittleFS

Der ESP32 verwendet LittleFS als internes Flash-Dateisystem. Beim Start wird
das Dateisystem eingebunden. Schlägt dies fehl, versucht das Programm eine
Formatierung und anschließend ein erneutes Einbinden.

Die Hilfsfunktionen in `MyLittleFSLib` unterstützen Lesen, Schreiben,
Anhängen, Umbenennen, Löschen und Größenabfrage von Dateien.

## Persistente Pumpenkonfiguration

Die Datei `/setup.ini` enthält Werte, die einen Neustart überstehen müssen:

```ini
pump1_operationTime=<Wert>;
pump2_operationTime=<Wert>;
linkPump=<Wert>;
```

Gespeichert werden die Laufzeiten der beiden physischen Pumpen und die
Zuordnung der logischen Pumpen A/B zu Pumpe 1/2. Fehlt die Datei beim Start,
wird sie mit den aktuellen Standardwerten angelegt. Änderungen an den
Laufzeiten oder an der Zuordnung werden wieder in die Datei geschrieben.

## Fehlerprotokoll

`/error.log` sammelt zeitgestempelte Diagnoseereignisse. Dazu gehören unter
anderem:

- auffällige Neustartursachen
- Fehler bei der HTTPS-Übertragung
- Anzahl wiederholt gleicher Kommunikationsfehler
- Start des täglichen Pumpentests
- Wiederherstellung der WLAN-Verbindung

Die Weboberfläche zeigt den Inhalt des aktuellen Protokolls an. Außerdem kann
die Datei dort gelöscht werden.

## Protokollrotation

Überschreitet `/error.log` die konfigurierte Maximalgröße, wird eine eventuell
vorhandene `/error.1.log` gelöscht und die aktuelle Datei dorthin umbenannt.
Danach beginnt ein neues `/error.log`. Es existieren somit höchstens ein
aktuelles und ein vorheriges Fehlerprotokoll.

Die Größenbegrenzung beträgt in den aktuellen Build-Konfigurationen 2048 Byte.

