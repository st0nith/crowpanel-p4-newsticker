# Amiga HD20.1 – ROM-FIX-1

1. Am Display mit HOME zum Ticker zurückkehren.
2. Das Webinterface des Tickers öffnen und unter Amiga 500 die Amiga-Anwendung installieren/aktualisieren. Dazu **Amiga500P4-app.bin** aus diesem Paket wählen.
3. Anschließend die Amiga-Seite erneut starten und **kick13.rom** auswählen.

Die Ticker-Firmware bleibt HD20. Die Amiga-Datei ausschließlich über dessen Webinstallation einspielen, nicht als normalen Arduino-Sketch hochladen: Sie gehört in die zweite Anwendungs-Partition.

Der Lader erkennt bytevertauschte ROMs, identische Wiederholungen und leere Auffüllungen bis 1 MiB. Das normalisierte ROM muss 256 oder 512 KiB haben und eine gültige Prüfsumme besitzen. Die Originaldatei auf der SD-Karte bleibt unverändert. Ein verschlüsseltes AMIROMTYPE1-ROM benötigt die eigene passende **rom.key** unter **/amiga/roms/rom.key**.

Falls es weiter nicht startet: Den genauen neuen Displaytext und die seriellen Zeilen **ROM READ** und **ROM CHECK** bei 115200 Baud melden. Zum Vergleich kann das mitgelieferte **CrowPanel-Test.rom** gewählt werden; es zeigt nur ein blaues Bild und ist kein Kickstart-Ersatz.

Der persönliche Inhalt von kick13.rom wurde nicht geprüft, da nur der Dateiname vorliegt. Kompilierung und Softwaretests sind geprüft; ein physischer Boardtest steht aus.
