# HD21.2 – Texte in ihren Boxen zentrieren

Korrigiert den nach oben versetzten Text im **Dashboard-Theme**, auf dem Display und im Webinterface. Die Blade-Runner-Farben mit dem kräftigeren Pink-Schimmer aus HD21.1 bleiben erhalten.

## Display und Amiga

Die bisherige Zentrierung verwendete pauschale Schriftfeldhöhen. Die tatsächlich sichtbaren Buchstaben sind kleiner und lagen dadurch zu weit oben. Jetzt werden die sichtbaren Ober- und Unterkanten der vorhandenen Bitmap-Schrift berücksichtigt. Schriftgrafiken und Schriftgrößen sind unverändert.

Schaltflächen, Zurück-/Hauptseiten-Knöpfe, Feed-Kennungen, Nachrichten-Laufzeilen, Ergebniszeilen und Livescores erhalten eine passende vertikale Ausrichtung. Mehrzeilige Kartenbeschriftungen und Amiga-Aktionen werden als zusammengehöriger Textblock zentriert. Die breiten ROM-/Diskettenfelder und Dropdown-Dateinamen werden ebenfalls ausgerichtet. Bedienelemente mit einer einzelnen Beschriftung sind zusätzlich horizontal zentriert; Listen und Inhaltskarten bleiben zur besseren Lesbarkeit linksbündig.

Positionen und Trefferflächen der Boxen, Funktionen, Farben, gespeicherte Einstellungen und die drei älteren Themes bleiben erhalten.

## Webinterface

Dashboard-Schaltflächen verwenden explizite vertikale und horizontale Zentrierung. Eingabefelder und Auswahllisten bekommen eine einheitliche Höhe und passende Innenabstände. Dateiauswahl und Checkboxen behalten ihre besonderen Abmessungen. Die Beschriftungen im zweispaltigen Feed-Raster sind vertikal mit ihren Feldern ausgerichtet. Die Korrektur der überlagernden Formularbereiche aus HD21.1 bleibt bestehen.

## Aktualisieren

1. Das vollständige ZIP entpacken. **NewsTickerP4/NewsTickerP4.ino** öffnen; **partitions.csv** liegt daneben.
2. Arduino-ESP32 **4.0.0**, **ESP32P4 Dev Module**, **Before v3.00**, **PSRAM Enabled**, **16 MB Flash**, **Custom-Partitionen**, **Erase All Flash Disabled** verwenden. Den Ticker normal hochladen.
3. Im Ticker-Webinterface zusätzlich die neue **Firmware/Before-v3/Amiga500P4-app.bin** installieren, um auch das separate Amiga-Menü zu aktualisieren. Nicht den Amiga-Sketch direkt mit Arduino hochladen.
4. Webinterface neu laden und die Ausrichtung prüfen.

**NewsTickerP4-gesamt.bin** bleibt ausschließlich für eine vollständige Neuinstallation vorgesehen; es überschreibt Einstellungen und den Amiga-Bereich. Ein gezieltes app0-Abbild liegt als **NewsTickerP4-app.bin** für Adresse **0x10000** bei. Partitionstabelle und Adressen wurden nicht verändert.

Weitere Einrichtung und Bibliotheken: [Anleitung-P4.md](Anleitung-P4.md). Details und Grenzen der Prüfungen: [HD21-2-Pruefstand.json](HD21-2-Pruefstand.json).

## Prüfstand

Beide Apps wurden mit der strikten Grenze von 4.194.304 Byte je Anwendung für **Before v3.00** kompiliert. Softwareprüfungen messen die sichtbare Textausrichtung über unterschiedliche Schriftgrößen, Groß-/Kleinbuchstaben, Unterlängen und zweizeilige Dateinamen. Render- und Touch-Prüfungen decken alle vier Themes und beide Displayformate ab. Aktuelle Vorschauen stehen in [Vorschau-Dashboard](Vorschau-Dashboard/).

Ein physischer Test dieser Revision und ein visueller Browsertest stehen aus. Die Webanpassungen wurden im Quellcode geprüft; die HTML-Vorschau enthält dieselben CSS-Regeln mit Beispieldaten.
