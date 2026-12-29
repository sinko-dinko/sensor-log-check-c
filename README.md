# Sensor Log Check

Ein kleines Kommandozeilenprogramm in C11, das Messprotokolle aus einem
Mikrocontroller überprüft. Es meldet fehlerhafte Zeilen mit ihrer Nummer,
wertet gültige Daten mit konstantem Speicherbedarf aus und braucht
keine externen Bibliotheken. Das Beispiel stammt aus der VoltWatch-Simulation,
nicht aus einer Messung am Arduino.

## Start

Unter Linux/macOS oder in WSL mit C-Compiler und Make:

```sh
make
./sensor-log-check voltwatch-demo.csv
make test
```

Alternativ unter Windows mit GCC (z. B. MinGW-w64) in PowerShell:

```powershell
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic sensor_log_check.c -o sensor-log-check.exe
.\sensor-log-check.exe voltwatch-demo.csv
```

Erwartete Ausgabe für die Beispieldaten:

```text
Messzeilen: 26
Zeitspanne (ms): 2500
Geglaettet min/max (mV): 1701 / 3001
Geglaettet Mittel (mV): 2416.46
Alarmepisoden: 1
Messzeilen mit Alarm: 7
```

## Format und Auswertung

Die erste Zeile muss genau `time_ms,adc,raw_mv,mean_mv,alarm` lauten.
`time_ms` enthält streng ansteigende Zeitstempel im Bereich eines
32-Bit-Zählers; einen Überlauf des Zeitstempels muss man vor der Auswertung
in separate Dateien aufteilen. `adc` liegt zwischen 0 und 1023,
`raw_mv` und `mean_mv` zwischen 0 und 5000 und `alarm` ist 0 oder 1.
Leerzeilen, Anführungszeichen und Leerzeichen in Feldern sind nicht Teil
dieses Geräteformats. LF und CRLF werden akzeptiert.

Das Programm zählt zusammenhängende Folgen von `alarm=1` als einzelne
Episoden. Beginnt das Protokoll während eines Alarms, zählt auch diese erste
sichtbare Episode. Die Zeitspanne ist letzter minus erster Zeitstempel,
nicht die Alarmdauer. Der Mittelwert gewichtet jede Messzeile gleich.
Das Programm kontrolliert die Form und Wertebereiche, berechnet aber
nicht den Filter oder Alarmzustand des Arduino neu.

## Tests und nächster Schritt

`make test` startet die CLI mit repräsentativen CSV-Dateien. Die Tests
prüfen auch CRLF, die letzte Zeile ohne Zeilenumbruch, eine einzelne
Messzeile, leere oder beschädigte Dateien, ungültige Werte, Zeitstempel
und mehrere Alarmepisoden. Bei einem Fehler endet die CLI mit einem
Fehlerstatus und gibt keine Teilauswertung aus.

Eigenes Experiment: Ändere einen Alarmwert in der Beispieldatei und erkläre,
warum sich entweder die Zahl der Alarm-Messzeilen oder die Episodenzahl ändert.
