# Amiga HD20.7 – Bluetooth-/SDIO-Korrektur, USB entfernt

## Installation

Im Ticker-Webinterface unter Amiga 500 **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Den separaten Amiga-Sketch nicht direkt mit Arduino hochladen. Der Ticker bleibt HD20.

## Bluetooth testen

1. Amiga-Menü öffnen.
2. An der Logitech Pebble Mouse 2 M350s einen freien Kanal wählen und die Kanaltaste etwa drei Sekunden halten, bis die LED schnell blinkt.
3. **BLE: PEBBLE SUCHEN / VERBINDEN** antippen. Der Status soll von C6 STARTET über SUCHE PEBBLE und KOPPELT zu VERBUNDEN wechseln.
4. ROM/ADF auswählen und START drücken; eine bereits gestartete Sitzung mit MENU fortsetzen.

Bluetooth wird in jeder Amiga-Sitzung bewusst gestartet. Kopplungsschlüssel bleiben erhalten; Wiederverbindung nach Unterbrechung wird innerhalb der aktivierten Sitzung versucht. KOPPLUNG LOESCHEN / AUS schaltet die Funktion aus. Ist BLE noch nicht initialisiert, werden die gespeicherten Schlüssel bei der nächsten manuellen Initialisierung gelöscht, bevor erneut gesucht wird. Es werden nur Geräte mit Pebble/M350 im Bluetooth-Namen ausgewählt. Bei mehreren Mäusen nur die gewünschte in Kopplungsbereitschaft versetzen.

## Korrektur

In HD20.6 verwendete die SD-Karte den Standard-SDMMC-Slot 1. Die Arduino-ESP32-4.0.0-Konfiguration reserviert denselben Slot für die SDIO-Verbindung zum C6. Das ist ein belegter Konfigurationskonflikt; er passt zum Neustart beim Aktivieren von Bluetooth. Ohne serielles Absturzprotokoll ist nicht bestätigt, ob weitere Ursachen beteiligt sind.

HD20.7 weist die SD-Karte ausdrücklich **Slot 0** zu (CLK43, CMD44, D0=39, 1 Bit, 10 MHz). Der C6 nutzt **Slot 1** mit den bisherigen CrowPanel-SDIO-Pins 18/19/17/16/15/14 und Reset 32. Ein static_assert verhindert eine Kompilierung bei erneut identischen Slotnummern. Die Datenpins der SD-Karte bleiben unverändert. Damit kann der C6 initialisiert werden, ohne denselben Slot wie die bereits eingebundene ROM-/ADF-Karte zu beanspruchen.

USB-Maus-/Tastaturmodus, Menüpunkt und vendorte HID-Host-Quellen sind entfernt. Touch-Maus und KEYS-Bildschirmtastatur bleiben verfügbar. Vollbild, vier beschreibbare Laufwerke plus Reserve, ROM-Fix und Audio-Fix sind enthalten.

## Diagnose

Falls wieder ein türkises Bild und das Amiga-Menü erscheinen, den Text **Letzter Fehler: … / Reset …** melden. Bei 115200 Baud sind die Zeilen **AMIGA BUSES**, **AMIGA START**, **AMIGA RESET**, **AMIGA BLE** sowie panic/Backtrace hilfreich. Die Version protokolliert nach erfolgreichem C6-Start dessen Firmware-Version und unterscheidet BLE-Initialisierung, Verbindung, Kopplung und HID-Erkennung. Die letzte gespeicherte Phase ist ein Hinweis auf den Zeitpunkt, kein vollständiger Absturzbericht.

Die vorhandene C6-Firmware muss Bluetooth-HCI unterstützen. Sie wird nicht automatisch überschrieben. Ein fehlender oder fehlerhafter C6-Bluetooth-Stack kann weiterhin eine separate Diagnose erfordern.

## Prüfstand

Für Arduino-ESP32 4.0.0 / ESP32-P4 Before v3 mit 16 MiB Flash und bestehender 4-MiB-Amiga-Partition kompiliert. Tatsächlicher Slot-Konflikt anhand der mitgelieferten SDMMC-Standardkonfiguration und der ESP-Hosted-SDK-Konfiguration geprüft; neue Trennung durch compile-time-Prüfung abgesichert. Menügrenzen, Startdiagnose und HID-Parser unter ASan/UBSan geprüft. Neue Binärdatei gegen vorhandenen Ticker-Installer getestet; ESP32-P4-Image geprüft. Im ELF sind USB-Host-/HID-Host-Einstiegspunkte nicht mehr enthalten.

Kein physischer Board-/SD-/C6-/M350s-Kopplungstest dieser Version. Die Behebung des beobachteten Neustarts muss am Gerät bestätigt werden.
