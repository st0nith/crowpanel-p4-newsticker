# Amiga 500 auf CrowPanel P4 – HD20.10

Eigenständige experimentelle A500-Anwendung für Elecrow CrowPanel Advanced 9 Zoll V1.2 / AP074, ESP32-P4 Before v3. Die Anwendung läuft in app1; der Ticker belegt app0. Ein einzelner Neustart beim Wechsel der Anwendungen ist vorgesehen.

## Einrichten

1. **Firmware/Before-v3/Amiga500P4-app.bin** ausschließlich über die Amiga-Installation im Ticker-Webinterface einspielen.
2. FAT32-SD-Karte: eigenes Kickstart-ROM nach **/amiga/roms/** und ADF-Dateien nach **/amiga/disks/** kopieren. Es wird nicht automatisch formatiert.
3. ROM im Amiga-Menü auswählen. DF0–DF3 und optional RESERVE belegen, dann **START / NEU STARTEN**.

Das mitgelieferte eigene CC0-ROM CrowPanel-Test.rom erzeugt ein blaues Bild und prüft nur den grundlegenden Emulatorbetrieb. Kickstart, Workbench und Spiele sind nicht enthalten. Eigene rechtmäßig verfügbare ROMs benötigen eine gültige Prüfsumme und 256/512 KiB Nutzgröße. Bytevertauschte, identisch wiederholte oder leer aufgefüllte Abbilder bis 1 MiB werden normalisiert. AMIROMTYPE1-Dateien benötigen die eigene passende rom.key im selben Ordner; Quelldateien bleiben unverändert. Optional AROS: aros.rom und passende aros-ext.rom mit je 512 KiB; dabei ECS/2 MiB Chip-RAM, am Board nicht geprüft.

## Bedienung

- **Oberer Rand (28 Pixel):** Leiste ein-/ausblenden; Ausblenden schließt auch die Tastatur. Die Amiga-Grafik nutzt die volle Displayfläche und wird auf deren Proportionen skaliert.
- **HOME:** Änderungen speichern und zum Ticker zurückkehren.
- **MENU:** pausiertes Auswahlmenü öffnen; die Kachel FORTSETZEN setzt die Sitzung ohne Neustart fort.
- **RST:** Amiga zurücksetzen. **START / NEU STARTEN** bootet ebenfalls neu.
- **KEYS:** Bildschirmtastatur ein-/ausblenden, US-Belegung; SHIFT schaltet Großbuchstaben.
- **Touch-Maus:** ziehen bewegt den Zeiger, kurzes Antippen ist Linksklick. **L / R** halten die jeweilige Maustaste während einer Berührung.
- **V- / V+:** Amiga-Lautstärke. JOY schaltet den bestehenden Joystickmodus um; es wird kein externer Tastaturtreiber bereitgestellt.
- **BOOT:** Menü öffnen; bei fehlgeschlagenem Displaystart Rückkehr zum Ticker versuchen.

## Disketten

Vier gleichzeitig sichtbare Laufwerke DF0–DF3, ein fünfter ADF-Platz als Reserve. Dieselbe Datei wird nicht in mehreren Plätzen angeboten. Im pausierten Menü die Laufwerkszeile antippen und die ADF direkt aus dem Dropdown wählen. LEER / AUSWERFEN entfernt die Diskette; ZURUECK und WEITER blättern. Bereits anderswo eingelegte Dateien sind als belegt markiert. Alternativ die Kachel DISK WECHSELN für RESERVE/DF0 nutzen, anschließend FORTSETZEN wählen. Manche Spiele nutzen nur DF0 und verlangen dort weiterhin Diskettenwechsel.

ADFs werden direkt zum Lesen und Schreiben geöffnet, bei fehlendem Schreibzugriff schreibgeschützt. Änderungen werden regelmäßig und beim Pausieren/Auswerfen/Verlassen gespeichert. Bei Schreibfehlern wird eine noch ungespeicherte Diskette nicht ausgeworfen. Vorher Kopien anlegen, wenn Originale unverändert bleiben sollen. Stromverlust kann ungespeicherte Änderungen verlieren. Bis zu 32 ROMs und 32 ADFs, Dateinamen bis 95 Zeichen; RP9/HDF werden im Menü nicht angeboten.

## Pebble Mouse 2 M350s über Bluetooth

Kanaltaste der Maus etwa drei Sekunden halten (schnell blinkende LED). Im Menü **BLE: PEBBLE SUCHEN / VERBINDEN** wählen. Kopplung wird gespeichert; Gespeicherte Kopplungen werden nach normalem Start automatisch wiederverbunden; bei Erstkopplung die große Kachel MAUS VERBINDEN wählen. Details zur Suche, Wiederverbindung und Diagnose stehen in **HD20-7-Liesmich.md**. Die C6-Firmware muss Bluetooth über ESP-Hosted unterstützen. Sie wird nicht automatisch verändert. USB-Host-Unterstützung ist ab HD20.9 entfernt.

## Arduino und Technik

Arduino-ESP32 **4.0.0**, **ESP32P4 Dev Module**, ChipVariant **Before v3**, PSRAM aktiviert, 16 MiB Flash, bestehende custom-Partitionstabelle. Die mit Core 4.0.0 gebündelte BLE-Bibliothek verwenden, keine zusätzliche NimBLE-Arduino-Bibliothek erforderlich. Amiga500P4.ino öffnen und kompilieren; nur die normale Anwendungsdatei über das Webinterface installieren. Ein direkter Arduino-Upload würde app0 und damit den Ticker ersetzen.

A500 OCS mit Musashi-Interpreter, kein JIT/A1200; 512 KiB Chip-RAM und 512 KiB Slow-RAM, optionale AROS-Konfiguration. Vier ADF-Laufwerke, native Paula-Audioausgabe 44100 Hz stereo. Große Emulator-/Grafikpuffer liegen in PSRAM. Display und Touch werden gemäß Ticker-Rotation und Theme initialisiert. Während der Amiga läuft, sind Ticker-Netzwerkabrufe und Podcasts pausiert.

SD-Karte: SDMMC **Slot 0**, CLK43/CMD44/D0=39, 1 Bit/10 MHz. C6: SDIO **Slot 1**, CLK18/CMD19/D0=17/D1=16/D2=15/D3=14, Reset32. Unterschiedliche Slotnummern werden beim Kompilieren geprüft. Display/Touch starten vor den optionalen Funk- und Emulatortasks. Initialisierungsschritte und letzte Reset-Phase werden gespeichert.

## Prüfstand

Kompilierung und Image-Prüfung, Softwaretests für Emulator-Grundfunktion, ADF-Schreibzugriff, Menügrenzen, ROM-Lader, Audioübergänge, synthetische BLE-Berichte und Webinstallation. Keine physisch bestätigte Performance, Spielkompatibilität oder M350s-Kopplung. Bei Fehlern den Menütext Letzter Fehler und die serielle Ausgabe bei 115200 Baud melden. Aktueller Änderungs- und Prüfstand: HD20-7-Liesmich.md und HD20-7-Pruefstand.json. Herkunft und Lizenzen: Fremdquellen.json und Lizenzen/.


## Performance ab HD20.9

Skalierungstabellen, Wiederverwendung von Quellzeilen und Unterdrücken unveränderter Bilder reduzieren Ausgabeaufwand. Zeilenkopien unterstützen Farboptionen und Rotation ohne Koordinatenumrechnung pro Pixel. Heiße Interpreterfunktionen laufen aus IRAM. Nach zehn Sekunden Emulation zeigt das Menü TEMPO; 100 % bedeutet zeitliche Echtzeit des emulierten Amiga. Bei langsamen Spielen Titel, TEMPO und AMIGA PERF melden. Details: HD20-8-Liesmich.md. Geschwindigkeitsgewinn am physischen Board noch nicht gemessen.


## Menü und Bildausgabe ab HD20.9

Fünf Floppy-Zeilen und große Aktionskacheln mit kleinerer Schrift, Boingball-Hintergrund und Hoch-/Querformat-Layout. Geräteidentität der Pebble wird gespeichert und bei normalem Folgestart nach Menübereitschaft erneut verbunden. LCD-Ausgabe über zwei DSI-Puffer mit Frame-Complete-Freigabe statt Schreiben in den aktiven Scanout. Details und neue Bedienung: HD20-9-Liesmich.md. Bildfehler und Bluetooth-Wiederverbindung müssen am Board bestätigt werden.


## Disketten-Dropdown ab HD20.10

DF0–DF3 und RESERVE öffnen jeweils eine Auswahlliste statt durch die Dateinamen zu schalten. Die Liste beginnt auf der Seite der aktuellen Auswahl, bietet LEER sowie bis zu 32 ADFs auf mehreren Seiten und wird nach erfolgreicher Auswahl geschlossen. X oder Antippen außerhalb bricht ab. Die kleinere Kachelschrift und das Boingball-Menü bleiben erhalten.

## HD21 – Dashboard-Theme

Diese App ist auf HD21 aktualisiert. Sie liest das im Ticker-Webinterface gespeicherte Theme beim Start. Dashboard ergänzt die bisherigen drei Designs: runde Karten und Schaltflächen, proportionale Schrift, gedämpfter Boingball, weiterhin fünf breite Disketten-Dropdowns und große Aktionskacheln. Die übrigen Funktionen bleiben wie oben beschrieben. Installation: HD21-Ticker über Arduino, anschließend diese Amiga500P4-app.bin über dessen Webinterface. Siehe ../HD21-Liesmich.md. Kein physischer Test dieser Revision erfolgt.

## HD21.1 – Dashboard-Palette

Dashboard verwendet jetzt dieselben Grundfarben wie Blade Runner mit etwas kräftigerem Pink-Schimmer. Menüaufbau, Boingball, Disketten, BLE und Emulator bleiben unverändert. Aktuelle Installationshinweise: ../HD21-1-Liesmich.md.

## HD21.2 – Textausrichtung

Aktionskacheln, ROM-/Diskettenfelder, Dropdowns, Bildschirmtastatur und Leiste werden im Dashboard-Theme anhand der sichtbaren Schriftmaße zentriert. Farben und Bedienung bleiben erhalten. Siehe ../HD21-2-Liesmich.md.
