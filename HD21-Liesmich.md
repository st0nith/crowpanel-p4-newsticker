# HD21 – Dashboard für Display, Amiga und Webinterface

**Aktueller Farbstand: HD21.1.** Dashboard verwendet nun Blade-Runner-Farben mit stärkerem Pink-Schimmer; Webformular-Überlagerungen sind korrigiert. Aktuelle Schritte: [HD21-1-Liesmich.md](HD21-1-Liesmich.md). Die folgenden Designbeschreibungen dokumentieren den ursprünglichen HD21-Stand.

Für Elecrow CrowPanel Advanced 9 Zoll V1.2 / AP074, ESP32-P4 **Before v3**, 1024 × 600. Ticker und separate Amiga-Anwendung tragen jetzt beide HD21.

## Das neue Design

Das Theme **Dashboard** orientiert sich am gezeigten dunklen Dashboard: abgerundete anthrazitfarbene Karten, feine graue Konturen, dezente warme Verläufe, orangefarbene Schaltflächen und eine neue proportionale Schrift. Die Hauptseite hat im Querformat zwei breite Nachrichten-Karten und neun weitere Karten mit den vorhandenen Ligawappen und App-Symbolen. Hochformat verwendet zwei Spalten.

Das Design gilt für Nachrichten, News + Sport, alle Ligaseiten, Meine Teams, Podcasts, Einrichtung, Amiga-Startseite und die separate Amiga-App einschließlich Diskettenauswahl und Bildschirmtastatur. Das Webinterface verwendet dieselbe Gestaltung, auf größeren Bildschirmen mit zwei Spalten, auf dem Smartphone mit einer Spalte. Die Speicher-/Neustart-Bestätigungen sind ebenfalls gestaltet.

Nach dem ersten Start des HD21-Tickers ist Dashboard automatisch gewählt. Danach bleibt die jeweils gewählte Einstellung erhalten. Unter **Webinterface → Design / Theme** stehen weiterhin **Division, Blade Runner, Cyberpunk und Dashboard** bereit. Nach einem Theme-Wechsel im Ticker übernimmt die separate Amiga-Anwendung das ausgewählte Theme beim nächsten Start.

Die vier Nachrichtenzeilen und zwei Nachrichtenzeilen auf News + Sport bleiben bestehen. Die neue Schrift scrollt anhand der tatsächlichen Buchstabenbreiten vollständig durch. Bestehende RSS-Abos, Mannschaften, Podcasts, Drehung, WLAN, Admin-Passwort, Disketten und BLE-Kopplung bleiben erhalten, wenn ohne Löschen des Flashspeichers aktualisiert wird.

## Vorhandenes Board aktualisieren

1. ZIP entpacken. In Arduino **NewsTickerP4/NewsTickerP4.ino** öffnen.
2. Die bisherigen Bibliotheken und Einstellungen verwenden: **Arduino-ESP32 4.0.0**, **ESP32P4 Dev Module**, Chipvariante **Before v3**, **PSRAM aktiviert**, **16 MB Flash**, **Custom-Partitionen** aus dem Sketch; USB-Modus und CDC wie bisher. Die vollständige Modul-/Bibliotheksliste steht in [Anleitung-P4.md](Anleitung-P4.md).
3. **Erase All Flash Before Sketch Upload deaktiviert** lassen. Den Ticker normal über Arduino hochladen. Die Partitionstabelle bleibt unverändert. Damit bleiben app1 und die gespeicherten Einstellungen erhalten.
4. Im Ticker-Webinterface unter **Amiga 500** die neue **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Erst dadurch erhält auch die Amiga-App die neue Oberfläche. Nicht den Amiga-Sketch direkt mit Arduino hochladen: Dies würde den Ticker überschreiben.
5. Hauptseite und Unterseiten testen, danach Amiga starten. Im seriellen Monitor (115200 Baud) steht beim Ticker **CROWPANEL-P4-9-V12-HD21**, beim Amiga **AMIGA DASHBOARD / HD21**.

Für ein gezieltes Update mit einem vorhandenen Flash-Werkzeug liegt zusätzlich **NewsTickerP4-app.bin** bei: ausschließlich an **0x10000** schreiben. Die Amiga-Datei gehört an **0x410000**, bevorzugt über das Webinterface. Bootloader, Partitionen und Einstellungen müssen zur vorhandenen Installation passen.

**NewsTickerP4-gesamt.bin ist ausschließlich für eine vollständige Neuinstallation an Adresse 0x0 vorgesehen.** Dieses 16-MB-Abbild überschreibt auch Einstellungen und den Amiga-Bereich. Nicht als normales Update verwenden. Anschließend WLAN einrichten und Amiga erneut über das Webinterface installieren. Neuinstallation und benötigte Module sind in Anleitung-P4.md beschrieben.

## Amiga-Bedienung

Fünf Diskettenfelder (DF0–DF3 und Reserve) bleiben als breite Liste mit Dropdown-Auswahl erhalten. Alle Aktionen sind große Kacheln. Boingball, Vollbild, die am oberen Rand einblendbare Leiste, Bildschirmtastatur und gespeicherte Pebble-M350s-Kopplung bleiben vorhanden. ADF-Schreibbetrieb, SD-/C6-Slotbelegung, Audio, Emulator und DSI-Pufferlogik sind unverändert.

## Vorschauen und Prüfstand

[Vorschau-Dashboard](Vorschau-Dashboard/) enthält direkt aus den Renderern erzeugte Bilder in 1024 × 600 und 600 × 1024. Sport- und Podcastinhalte sind **Beispieldaten**, keine aktuellen Resultate. Webinterface-Vorschau.html enthält dieselben CSS-Regeln mit Beispiel-Formularen; sie sendet keine Daten an ein Board. Der Browseraufruf lokaler Dateien war in der Arbeitsumgebung gesperrt; ein visueller Browsertest der Weboberfläche steht daher aus.

Beide Apps wurden für Arduino-ESP32 4.0.0 / Before v3 kompiliert und passen in ihre tatsächlichen 4-MiB-Partitionen. Softwaretests prüfen Zeichen-/Touch-Grenzen, alle vier Themes, beide Formate, lange Diskettennamen, vollständiges Scrollen bei proportionaler Schrift und den Amiga-Webinstaller mit den neuen Abbildern. Ein Test auf dem physischen Board steht aus; besonders Darstellung, Scrollgeschwindigkeit und Webinterface bitte am Gerät prüfen. Details: HD21-Pruefstand.json.

## Schrift und Herkunft

Figtree von den Figtree Project Authors (SIL Open Font License 1.1), als kompakte geglättete Bitmap-Schrift eingebunden. Die Lizenz liegt in beiden Sketches unter Lizenzen/Figtree-OFL.txt. Quelle: https://github.com/google/fonts/tree/main/ofl/figtree. Das neue Theme wird ohne zusätzliche heruntergeladene Hintergründe oder RAM-Bildpuffer gezeichnet. Vorhandene Logos und Podcast-Titelbilder behalten ihre bisherigen Quellen und Rechte.
