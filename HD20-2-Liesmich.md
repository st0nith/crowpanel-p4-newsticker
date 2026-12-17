# Amiga HD20.2 – Vollbild und ADF-Schreibzugriff

Im Ticker-Webinterface unter Amiga 500 die Datei **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Die Ticker-Firmware bleibt HD20; den Amiga-Sketch nicht direkt mit Arduino hochladen.

- Vollbild nach dem Start, auf die gesamte Displayfläche skaliert.
- Obere 28 Pixel antippen: Bedienleiste ein-/ausblenden. Ausblenden schließt auch die Bildschirmtastatur.
- ADFs werden zum Lesen und Schreiben geöffnet; bei fehlendem Schreibzugriff wird auf Lesen zurückgefallen.
- Speichern etwa alle zwei Sekunden, beim Öffnen des Menüs und vor HOME/Neustart. ADF-Originaldateien werden verändert; für unveränderte Originale zuvor Kopien verwenden.
- ROM-FIX-1 ist weiterhin enthalten.

Prüfstand: Kompilierung für ESP32-P4 Before v3 / Arduino-ESP32 4.0.0 sowie Softwaretests. Kein physischer Boardtest dieser Version.
