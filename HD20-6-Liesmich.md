# Amiga HD20.6 – Start-Fix und Startdiagnose

## Installation und erster Test

Im Ticker-Webinterface unter Amiga 500 **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Den separaten Amiga-Sketch nicht direkt mit Arduino hochladen. Der Ticker bleibt HD20.

1. Amiga-Seite öffnen. Ein einzelner Neustart beim Wechsel der Anwendungen ist vorgesehen; danach soll das Amiga-Menü erscheinen.
2. Zunächst ROM wählen und **START / NEU STARTEN** drücken, ohne vorher Bluetooth oder USB zu aktivieren.
3. Wenn der Amiga läuft, Menü öffnen und die benötigte Mausfunktion aktivieren: **BLE: PEBBLE SUCHEN / VERBINDEN** oder **USB: MAUS / TASTATUR STARTEN**. Eine vorher gespeicherte BLE-Kopplung bleibt erhalten; die Bluetooth-Initialisierung wird pro Amiga-Sitzung ausdrücklich gestartet. Innerhalb dieser Sitzung versucht Bluetooth bei Verbindungsverlust eine Wiederverbindung.
4. Beim Pebble-Koppeln auf schnell blinkende LED achten (Kanal-Taste etwa drei Sekunden halten). Während C6-Start und Kopplung wird ein gleichzeitiger Emulator-Neustart abgewiesen; danach erneut START beziehungsweise MENU wählen.

## Änderungen

Das Öffnen des Menüs startet keine USB-, BLE-, Audio- oder Emulatortasks mehr. Die BLE-Aufgabe wird erst nach Auswahl der Suchfunktion angelegt, USB erst nach seinem Menüpunkt. Große Emulatorpuffer und Emulatortask werden erst beim eigentlichen Start angelegt; Audio erst danach. Scheitert die Audiotask-Anlage, wird I2S sauber freigegeben. Ein fehlgeschlagenes Display-Setup wird im Loop abgefangen.

Nach einem Panic-/Watchdog-Reset versucht diese Version das Amiga-Menü erneut zu öffnen, statt den Fehler durch sofortige Rückkehr zum Ticker zu verdecken. Nach fehlgeschlagenem Displaystart kann BOOT zum Ticker zurückführen.

Die letzte Startphase wird vor den wichtigen Initialisierungen im NVS gespeichert. Nach Panic/Watchdog/Brownout ab Eintritt in setup zeigt die Meldungszeile im Menü **Letzter Fehler: … / Reset …**. Diese Zeile bezeichnet die zuletzt aufgezeichnete Phase, nicht zwingend die Ursache. Sie bleibt als historische Meldung gespeichert. Ausfälle vor Eintritt in setup oder ein nicht mehr startendes Display benötigen weiterhin die serielle Ausgabe.

## Wenn weiterhin ein Neustart auftritt

Den genauen Menütext **Letzter Fehler** melden. Zusätzlich hilfreich: bei 115200 Baud die Zeilen **AMIGA RESET**, **AMIGA START** mit Speicherwerten sowie **Guru Meditation / panic / Backtrace** ab dem Start. Bei Bluetooth zusätzlich **AMIGA BLE** und Hosted/HCI-Meldungen. Bitte angeben, ob der Neustart beim Öffnen, bei START, bei USB-Start oder bei BLE-Suche erfolgt.

## Prüfstand und Grenzen

Arduino-ESP32 4.0.0, ESP32-P4 Before v3, 16 MiB Flash und bestehende 4-MiB-Amiga-Partition. Kompiliert; ESP32-P4-Image einschließlich Prüfsumme und Installationsmarker geprüft. Softwaretests unter ASan/UBSan: Speicherung der letzten Phase und Reset-Gründe über simulierte Neustarts, zwölf Menüzeilen in allen drei Themes und beiden Ausrichtungen, bestehende Webinstallation gegen das neue Image einschließlich Fehlerfällen.

Die konkrete Absturzursache ist ohne Reset-Protokoll nicht bestätigt. Kein physischer Board-/Neustart-/Bluetooth-Test dieser Version. ROM-Fix, Vollbild, KEYS-Tastatur, vier beschreibbare Laufwerke plus Reserve und Audio-Fix bleiben enthalten. Die C6-Firmware wird nicht automatisch verändert.
