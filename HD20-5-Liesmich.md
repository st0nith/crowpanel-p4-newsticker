# Amiga HD20.5 – Logitech Pebble Mouse 2 M350s (BLE)

## Installation

Im Ticker-Webinterface unter Amiga 500 **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Die Ticker-Firmware bleibt HD20. Den separaten Amiga-Sketch nicht direkt mit Arduino hochladen.

## Erstes Koppeln

1. Pebble einschalten und unten einen Easy-Switch-Kanal auswählen. Den Knopf etwa drei Sekunden halten, bis die LED schnell blinkt. Für das CrowPanel möglichst einen freien Kanal nutzen.
2. Amiga-Menü öffnen: oberen Bildschirmrand antippen, dann MENU.
3. **BLE: PEBBLE SUCHEN / VERBINDEN** antippen. Der Status unten wechselt über C6 STARTET, SUCHE PEBBLE und KOPPELT zu VERBUNDEN.
4. Mit START booten oder eine laufende Sitzung mit MENU fortsetzen.

Die Suche läuft 15 Sekunden und wird bei aktivierter Funktion mit Pausen wiederholt. Es werden nur Geräte mit Pebble/M350 im Bluetooth-Namen ausgewählt. Bei mehreren Mäusen nur die gewünschte in Kopplungsbereitschaft versetzen. Die Firmware nutzt HID-Reportmodus, wertet Tasten und relative X/Y-Bewegungen aus und ignoriert das Mausrad. USB und Touch bleiben verfügbar. Ein Logi-Bolt-Empfänger ist für diese Bluetooth-Verbindung nicht nötig.

Nach erfolgreicher Kopplung werden die Schlüssel gespeichert. Auf demselben Mauskanal kann die Verbindung nach Aufwecken erneut aufgebaut werden. **BLE: KOPPLUNG LOESCHEN / AUS** deaktiviert die Wiederverbindung und löscht die von dieser Amiga-Anwendung verwendeten BLE-Bonds. Für neues Koppeln wieder die Suche starten und die Maus in Kopplungsbereitschaft setzen.

## Voraussetzungen und Diagnose

Arduino-ESP32 **4.0.0**, Board **ESP32P4 Dev Module / Before v3**, PSRAM an und bestehende 4-MiB-Amiga-Partition. Die mit Core 4.0.0 ausgelieferte **BLE**-Bibliothek wird verwendet; keine zusätzliche NimBLE-Arduino-Bibliothek installieren. CrowPanel-C6-SDIO-Pins: 18/19/17/16/15/14, Reset 32. Bluetooth wird erst nach Auswahl der Suchfunktion initialisiert, nach Aktivierung auch bei späteren Amiga-Starts.

Die auf dem C6 vorhandene ESP-Hosted-Firmware muss Bluetooth-HCI unterstützen. Funktionierendes WLAN allein bestätigt dies nicht. Es wird keine C6-Firmware automatisch überschrieben. Bei FEHLER bitte bei 115200 Baud die Zeilen **AMIGA BLE** sowie Hosted-/HCI-Fehler melden. Bei NICHT GEFUNDEN den Mauskanal und das schnelle Blinken prüfen; eine bestehende Verbindung zu einem anderen Rechner vorher trennen. Während der Suche bleibt das Menü bedienbar.

## Prüfstand

Für ESP32-P4 Before v3 mit Arduino-ESP32 4.0.0 kompiliert. HID-Auswertung mit synthetischen 12-Bit-Mausberichten, Tasten, verkürzten Daten und 20.000 zufälligen Deskriptoren unter ASan/UBSan geprüft. Menügrenzen in drei Themes sowie Hoch-/Querformat geprüft. Image-Prüfsumme und Installationsmarker validiert. Kein physischer C6-/Kopplungs-/M350s-Test: Unterstützung ist experimentell, Gerätekompatibilität noch zu bestätigen. Alle bisherigen Amiga-Erweiterungen bleiben enthalten.
