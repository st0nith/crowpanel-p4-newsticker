# HD21.1 – Dashboard in Blade-Runner-Farben und Webinterface-Korrektur

Das Dashboard verwendet jetzt die Palette des vorhandenen Blade-Runner-Themes: dunkelblauer Hintergrund, Cyan-Akzente, hellblaue Texte und ein etwas kräftigerer pinkfarbener Schimmer. Layout, Schrift, Grafiken, Navigation und Funktionen der Display-Seiten bleiben wie in HD21. Die drei älteren Themes bleiben unverändert. Die Auswahl heißt weiterhin **Dashboard**; gespeicherte Einstellungen werden nicht zurückgesetzt.

Im Dashboard-Webinterface ist die feste Höhe von 100 % an den Formularbereichen entfernt. Besonders das Formular mit mehreren Bereichen für RSS, Anzeige und WLAN konnte dadurch über seine Rasterzeile hinausragen und folgende Elemente überlagern. Die Bereiche wachsen nun mit ihrem Inhalt, mit Abstand zwischen aufeinanderfolgenden Abschnitten. Mindest- und Maximalbreiten sowie Umbrüche für lange Inhalte verhindern zusätzlich seitliches Herauslaufen. Die Routen, Formularfelder und Speicherfunktionen bleiben unverändert.

## Aktualisieren

1. Vollständiges ZIP entpacken und **NewsTickerP4/NewsTickerP4.ino** öffnen; **partitions.csv** muss daneben liegen.
2. Arduino-ESP32 **4.0.0**, **ESP32P4 Dev Module**, **Chip Variant: Before v3.00**, **PSRAM: Enabled**, **Flash Size: 16 MB**, **Partition Scheme: Custom**. **Erase All Flash: Disabled**. Die Chipvariante ist für dein ECO2-Board entscheidend; die Arduino-Voreinstellung „v3.00 or newer“ passt nicht.
3. Ticker normal über Arduino hochladen. Danach das Webinterface neu laden.
4. Für dieselben Farben im Amiga-Menü über das Ticker-Webinterface zusätzlich **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Den Amiga-Sketch nicht direkt mit Arduino hochladen.

Das vollständige 16-MB-Abbild **NewsTickerP4-gesamt.bin** ist nur für eine Neuinstallation vorgesehen und überschreibt Einstellungen und den Amiga-Bereich. Ein gezieltes app0-Abbild liegt als **NewsTickerP4-app.bin** bei (Adresse 0x10000). Die Partitionstabelle und Adressen wurden nicht verändert.

Die restliche Einrichtung und benötigten Bibliotheken stehen in [Anleitung-P4.md](Anleitung-P4.md), die HD21-Basis in [HD21-Liesmich.md](HD21-Liesmich.md).

## Prüfung

Beide Apps sind mit der tatsächlichen Grenze von **4.194.304 Byte je Anwendung** kompiliert. Vorhandene Render-/Touch-Prüfungen laufen für alle vier Themes in Quer- und Hochformat ohne Zeichenfehler außerhalb des Displays durch. Firmware-Prüfsummen und Partitionsadressen sind geprüft. Die CSS-Korrektur wurde im Quellcode geprüft; ein visueller Test im Browser und ein physischer Test dieser Farbänderung stehen aus. Der Nutzer hat den HD21-Start nach Korrektur der Board-Einstellungen bestätigt.

Aktuelle Vorschauen mit Beispieldaten: [Vorschau-Dashboard](Vorschau-Dashboard/). Prüfstand mit den tatsächlichen Größen: [HD21-1-Pruefstand.json](HD21-1-Pruefstand.json).
