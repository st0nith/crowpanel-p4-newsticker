# Amiga HD20.4 – fünf ADF-Plätze

Im Ticker-Webinterface unter Amiga 500 **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Ticker HD20 bleibt unverändert. Den Amiga-Sketch nicht direkt mit Arduino hochladen.

## Bedienung

1. Im Amiga-Menü ROM und ADF-Dateien auswählen: **DF0, DF1, DF2, DF3** und **RESERVE**. Antippen schaltet durch die Dateien und LEER. Dieselbe Datei wird nicht gleichzeitig in mehreren Plätzen angeboten.
2. Mit **START / NEU STARTEN** booten.
3. Für einen Diskettenwechsel oberen Rand antippen und **MENU** wählen. Das pausiert den Amiga und speichert Änderungen.
4. **RESERVE <-> DF0 (OHNE NEUSTART)** tauscht beide Dateien. Mit **MENU** das Programm fortsetzen. Nicht START drücken, wenn die laufende Sitzung erhalten bleiben soll.

Auch DF0–DF3 lassen sich bei pausierter Sitzung durch Antippen direkt wechseln. Der Reserveplatz ist kein fünftes Hardwarelaufwerk. Manche Spiele nutzen ausschließlich DF0 und fordern dort weiterhin Diskettenwechsel an. Der Reserveplatz muss dazu eine ADF enthalten. Schreibzugriff, Vollbild, KEYS-Tastatur und Audio-Fix bleiben enthalten.

ADF-Dateien werden direkt verändert. Schreibfehler verhindern das Auswerfen einer noch ungespeicherten Diskette. Wird ein Wechsel abgelehnt, die Fehlermeldung prüfen. Nach SD-Neueinlesen bleibt die Auswahl anhand der Dateinamen erhalten.

Prüfstand: Kompilierung für ESP32-P4 Before v3 / Arduino-ESP32 4.0.0; echter A500-Core unter ASan/UBSan mit Schreib- und Persistenztests für alle vier Laufwerke; Menügrenzen in drei Themes und beiden Ausrichtungen geprüft. Kein physischer Board-/Spieletest dieser Version.
