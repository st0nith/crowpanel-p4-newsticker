# Amiga HD20.9 – Bildpuffer, gespeicherte Maus, Kachelmenü

## Installation

Im Ticker-Webinterface unter Amiga 500 **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Der Ticker bleibt HD20; den Amiga-Sketch nicht direkt mit Arduino hochladen. Vorherige Versionen bleiben als eigene ZIP-Dateien erhalten.

## Neues Menü

Die fünf ADF-Plätze bleiben breite Zeilen mit größeren Dateinamen: DF0–DF3 und RESERVE. Antippen schaltet durch die vorhandenen Dateien und LEER. Das Kickstart-ROM wird über die breite Kachel über der Liste gewählt.

Alle Aktionen haben große Kacheln: STARTEN, FORTSETZEN, RESET, DISK WECHSELN, MAUS VERBINDEN, MAUS LOESCHEN, SD EINLESEN, HAUPTSEITE. Titel nutzen eine eigene geglättete 18-Pixel-Schrift, Zusatztexte 14 Pixel und bei Bedarf zwei Zeilen. Die Floppy-Schrift bleibt größer. Hoch- und Querformat haben eigene Anordnungen. Im Hintergrund steht ein eigens erzeugter rot-weißer Amiga-Boingball; die Bedienelemente sind zur Lesbarkeit abgedunkelt.

STARTEN bootet neu; FORTSETZEN kehrt ohne Neustart zur pausierten Sitzung zurück. DISK WECHSELN tauscht RESERVE mit DF0. MENU in der eingeblendeten oberen Spielleiste pausiert und öffnet dieses Menü. Die Spielleiste erscheint nach Berührung der oberen 28 Pixel; ihre Tasten sind nun 62 Pixel hoch. KEYS schaltet die Bildschirmtastatur um.

## Maus merken und wiederverbinden

Nach erfolgreicher Pebble-Verbindung werden Geräteidentität und Adresstyp zusätzlich zur bestehenden BLE-Schlüsselablage gespeichert. Bei normalem nächsten Amiga-Start beginnt die Wiederverbindung nach 1,5 Sekunden, sobald das Menü bereit ist. Bereits vorhandene Bonds werden beim ersten Start dieser Version übernommen, soweit sie vom BLE-Stack bereitgestellt werden.

Die Maus einschalten, denselben Easy-Switch-Kanal wählen und zum Aufwecken bewegen/anklicken. Erneutes langes Drücken der Kopplungstaste ist im Normalfall nicht nötig. Zuerst wird die gemerkte Adresse versucht, danach bei Bedarf erneut nach Pebble/M350 gesucht. Der Menüstatus zeigt den Fortschritt.

Falls keine Kopplung vorhanden ist: Kanal-Taste etwa drei Sekunden halten, bis die LED schnell blinkt, dann MAUS VERBINDEN wählen. MAUS LOESCHEN deaktiviert die Wiederverbindung und löscht die gespeicherte Geräteauswahl sowie die BLE-Bonds. Ist BLE noch nicht gestartet, wird die Schlüssellöschung bei der nächsten manuellen Initialisierung ausgeführt. Nach Panic/Watchdog/Brownout unterbleibt die automatische Funkinitialisierung in diesem Start, um eine mögliche Absturzschleife zu vermeiden; manuelles Verbinden bleibt möglich.

## Bildausgabe

Die LCD-DMA liest nicht mehr aus dem Puffer, in den die Anwendung gerade schreibt. Es gibt eine private Zeichenfläche und zwei vollständige DSI-Bildpuffer. Nur ein inaktiver Puffer wird mit einem fertigen Bild gefüllt; anschließend wird sein Index beim Treiber eingereicht. Vor der Wiederverwendung des vorherigen Puffers werden zwei Frame-Complete-Ereignisse abgewartet. Die Anwendung wartet dabei nicht blockierend und kann weiter Touch/Bluetooth behandeln. Eine zusätzliche Bildfläche benötigt etwa 1,23 MB PSRAM.

Das vermeidet gleichzeitiges Überschreiben des aktuell ausgelesenen Bildes. Die beobachteten schwarzen Linien können damit zusammenhängen; ohne Hardwaremessung ist ihre konkrete Ursache nicht abschließend bestätigt. Ein möglicher DSI-/PSRAM-Bandbreitenfehler benötigt weiterhin die serielle Diagnose. Die Skalierungsoptimierungen und IRAM-Funktionen aus HD20.8 bleiben erhalten.

## Prüfen und Diagnose

Ein Spiel einige Zeit laufen lassen und auf schwarze Linien sowie TEMPO achten. Nach Rückkehr zur Hauptseite oder Aus-/Einschalten die automatische Wiederverbindung auf demselben Mauskanal prüfen. Falls Bildfehler bleiben: Ausrichtung, Spieltitel, TEMPO und serielle AMIGA PERF-/Display-/underrun-Meldungen bei 115200 Baud melden. Falls die Maus nicht automatisch zurückkehrt: BLE-Status und AMIGA BLE-Zeilen melden.

Softwareprüfung: Arduino-ESP32 4.0.0 / P4 Before v3 kompiliert, Image und vorhandener Webinstaller geprüft. Bildpuffer-Freigabe einschließlich Zählerüberlauf und 100.000 Wechseln simuliert. Menü in drei Themes und beiden Ausrichtungen gerendert; Treffflächen, Überschneidungen und vollständige Kachelbeschriftungen unter ASan/UBSan geprüft. Gespeicherte Identität/Adresstyp und verzögerte Wiederverbindung anhand der tatsächlichen Codeabschnitte mit simuliertem NVS/Reset geprüft. Kein physischer Bild-/Bluetooth-/Performance-Test dieser Version.

Schrift: Share Tech Mono, SIL OFL (Lizenzen/ShareTechMono-OFL.txt). Boingball-Grafik: eigene prozedurale Erzeugung, CC0. USB-Host bleibt entfernt; SD-Karte auf Slot 0, C6 auf Slot 1.
