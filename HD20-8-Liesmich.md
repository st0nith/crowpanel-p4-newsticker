# Amiga HD20.8 – Performance-Optimierung 1

## Installation und Vergleich

Im Ticker-Webinterface unter Amiga 500 **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Der Ticker bleibt HD20; den separaten Amiga-Sketch nicht direkt mit Arduino hochladen.

Dasselbe Spiel und dieselbe Szene wie zuvor mindestens zehn Sekunden laufen lassen. Dann MENU öffnen und den Wert **TEMPO** unten ablesen. **100 %** entspricht der zeitlichen Zielgeschwindigkeit des emulierten Amiga (PAL 50 beziehungsweise NTSC 60 emulierte Bilder/s). Der Wert ist die durchschnittliche Emulationsgeschwindigkeit im letzten Messintervall, nicht die Bildrate des Spiels oder des LCD. Vor der ersten Messung steht --. Nach erneutem Start mindestens zehn Sekunden bis zur nächsten Messung warten.

Falls es langsam bleibt: Spieltitel, TEMPO-Wert und eine Zeile **AMIGA PERF** aus dem seriellen Monitor bei 115200 Baud melden. Darin stehen emu_fps (emulierte Bilder/s), speed (Prozent), core_us (durchschnittliche Emulatorzeit pro Bild), video_us (Zeit für Ausgabe/Flush pro gezeichnetem Bild), draw_fps (tatsächlich neu gezeichnete Bilder/s) und freier interner Heap. Beim unveränderten Bildschirm darf draw_fps niedrig sein, ohne dass der Emulator langsamer läuft. video_us enthält auch Aufrufe, die eine unveränderte Bildsignatur erkennen; der Wert ist deshalb ein Diagnosewert für den gesamten Ausgabepfad.

## Änderungen

- **Unveränderte Bilder:** Der bereits vorhandene Frame-Hash des Kerns wird ausgewertet. Wenn Inhalt, Abmessungen und Einblendungen unverändert sind, wird die Ausgabe übersprungen. Geänderte Oberfläche oder Tastatur erzwingt weiterhin einen vollständigen Neuaufbau.
- **Skalierung:** X-/Y-Zuordnungen werden bei Größenwechsel vorberechnet. Die innere Pixelschleife teilt nicht mehr pro Pixel; wiederholt verwendete Quellzeilen werden wiederverwendet.
- **Farboptionen und Rotation:** RGB565-Zeilen werden über einen vorberechneten Speicherabstand kopiert. Farbumkehr und Rot/Blau-Tausch benötigen keine separate Koordinatenberechnung pro Pixel mehr. Das gilt auch für das bisher langsamere Standard-Farbschema.
- **Interner Codespeicher:** Die 68000-Ausführungsschleife und mit AMI_HOT markierte Funktionen laufen aus IRAM statt aus dem externen Flash. Häufiger Interpretercode konkurriert dadurch weniger um den externen Cache. Dafür wird zusätzlicher interner Speicher verwendet.
- **Disketten:** Die regelmäßige Speicherprüfung ruft den Schreibpfad nur bei tatsächlich veränderten ADFs auf. Speichern beim Pausieren/Auswerfen/Verlassen bleibt erhalten.

Die Zielgeschwindigkeit des emulierten 68000, Audio-Samplerate und Vollbildabmessungen werden nicht verändert. Die Bildausgabe behält ihr bisheriges Limit von bis zu 25 Aktualisierungen/s; die Emulation läuft unabhängig davon. Die Firmware läuft bereits mit der Board-Vorgabe von 400 MHz. Bluetooth-Pebble, SD-Slot-Trennung, Touch, KEYS und vier Laufwerke plus Reserve bleiben enthalten. USB ist weiterhin entfernt.

## Prüfstand und Grenzen

Arduino-ESP32 4.0.0 / ESP32-P4 Before v3 kompiliert. ELF-Adressen bestätigen IRAM-Platzierung der heißen Funktionen. RGB565-Ausgabe gegen die vorherige Pixelberechnung für alle vier Drehungen, Invert-/Swap-Kombinationen und beschnittene Rechtecke verglichen; Skalierung und erneutes Zeichnen nach UI-Änderungen unter ASan/UBSan geprüft. Tatsächlicher A500-Core hat das eigene Test-ROM erneut ausgeführt und die Schreib-/Persistenztests aller vier Laufwerke bestanden. Bestehende Webinstallation und ESP32-P4-Image geprüft. Ein Mac-Host-Vergleich des Zeilenkopierpfads mit Farbumkehr war schneller als der vorherige Referenzpfad; daraus wird keine ESP32-Spielgeschwindigkeit abgeleitet.

Kein physischer Performance-/Audio-/Bluetooth-Test dieser Version; ein Geschwindigkeitsgewinn in einem bestimmten Spiel ist noch nicht gemessen. Der Musashi-Interpreter auf dem P4 kann bei aufwendigen Spielen weiterhin unter Echtzeit bleiben. Die Tempo-/Zeitdiagnose soll die nächste Optimierung gezielt ermöglichen. Es werden keine JIT-, CPU-Übertaktungs- oder Spielkompatibilitätszusagen gemacht.
