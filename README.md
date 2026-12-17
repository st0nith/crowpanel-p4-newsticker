# CrowPanel P4 NewsTicker & Amiga 500

Firmware für das **Elecrow CrowPanel Advanced 9 Zoll V1.2 / AP074**, ESP32-P4 Before v3 mit ESP32-C6 und 1024 × 600 Pixeln.

## Neues Dashboard-Theme

HD21.2 korrigiert im Dashboard-Theme die Textzentrierung auf Display, Amiga und im Webinterface. Die Ausrichtung berücksichtigt die sichtbaren Buchstaben statt der größeren Schriftzellen. Ein- und zweizeilige Beschriftungen sind in ihren unveränderten Boxen ausgerichtet. Farben und Funktionen bleiben wie HD21.1. [Update-Anleitung](HD21-2-Liesmich.md) · [Vorschau](Vorschau-Dashboard/Podcast.png). Beide Anwendungen aktualisieren; das 16-MB-Gesamtabbild ist nur für eine Neuinstallation vorgesehen und überschreibt Amiga sowie Einstellungen. Softwareprüfungen erfolgreich; physischer Test und visueller Web-Browsertest stehen aus.

## Aktueller Stand

- **NewsTicker HD21.2:** RSS-Feeds und Webverwaltung, Sportübersichten/Favoriten, Podcasts, mehrere Themes und Startseite.
- **Amiga HD21.2:** separate A500-Anwendung mit vier beschreibbaren ADF-Laufwerken und Reserve, Disketten-Dropdowns, Vollbild, Bildschirmtastatur, Pebble-M350s-Bluetooth, Boingball-Menü und optimierter Ausgabe. USB-Host wurde entfernt.

Das Projekt ist ein experimenteller Hobby-Port. Der Nutzer hat den Emulator und die Pebble-Verbindung in HD20.7 sowie eine Geschwindigkeitsverbesserung in HD20.8 bestätigt. Bildpuffer, automatische Wiederverbindung und die aktuelle Dropdown-Version sind softwareseitig geprüft; ihre Funktion am Board ist noch nicht vollständig bestätigt.

## Inhalt

| Ordner / Datei | Inhalt |
| --- | --- |
| `NewsTickerP4/` | Arduino-Projekt des Tickers (app0) |
| `Amiga500P4/` | separates Arduino-Projekt des Emulators (app1) |
| `Firmware/Before-v3/` | vorbereitete Firmware für ESP32-P4 Before v3 |
| `Bibliotheken/` | mitgelieferte angepasste Audiobibliothek |
| `SD-Karte/` | Verzeichnisvorlage und eigenes CC0-Test-ROM |
| `Audio-Dateien/` | Projekt-Sounds |
| `Vorschau-Dashboard/` | neue HD21-Oberfläche, gerenderte Bilder und lokale HTML-Vorschau |
| `HD21-2-Liesmich.md` | aktuelle Textzentrierung auf Display und im Webinterface |
| `HD21-1-Liesmich.md` | aktuelles Farbupdate und Korrektur der Webformulare |
| `HD21-Liesmich.md` | Update beider Anwendungen, neues Theme, Prüfgrenzen |
| `Vorschau-Amiga/` | gerenderte Menü- und Dropdown-Vorschauen |
| `Anleitung-P4.md` | Einrichtung des Gesamtprojekts mit Versionsnachträgen |
| `HD20-10-Liesmich.md` | Installation und Bedienung des älteren Amiga-Stands |
| `Amiga500P4/LIESMICH-AMIGA.md` | Amiga-Einrichtung, Steuerung und Grenzen |

Ältere HD20.x-Hinweise und Prüfnachweise dokumentieren die Entwicklung. Für den aktuellen Stand beider Anwendungen gelten die Hinweise in HD21-2-Liesmich.md. Das PDF-Handbuch beschreibt den älteren HD20-Grundstand; spätere Amiga-Änderungen stehen in den Markdown-Dokumenten.

## Einrichten

Arduino-ESP32 **4.0.0**, Board **ESP32P4 Dev Module**, Chipvariante **Before v3**, PSRAM aktiviert, **16 MB Flash** und die mitgelieferte **custom-Partitionstabelle** verwenden. Weitere Bibliotheken und Einstellungen stehen in `Anleitung-P4.md`.

1. Den Ticker gemäß Anleitung installieren und WLAN/Webinterface einrichten.
2. **Amiga500P4-app.bin ausschließlich über die Amiga-Installation im Ticker-Webinterface** einspielen. Der direkte Arduino-Upload des Amiga-Sketches würde den Ticker überschreiben.
3. Eigene ROMs unter `/amiga/roms/`, ADFs unter `/amiga/disks/` auf einer FAT32-SD-Karte ablegen.

Die SD-Karte verwendet SDMMC-Slot 0, die C6-Funkanbindung Slot 1. Dieses Detail ist für gleichzeitigen SD-/Bluetooth-Betrieb erforderlich.

## Zugangsdaten und ROMs

WLAN, Admin-Passwort und Bluetooth-Schlüssel werden auf dem Gerät gespeichert. Persönliche Kickstart-ROMs, Disketten, Schlüsseldateien und lokale Entwicklungsumgebungen gehören nicht ins Repository. `CrowPanel-Test.rom` ist das eigens erzeugte CC0-Test-ROM und kein Kickstart-Ersatz.

## Lizenzen und Herkunft

Fremdquellen und Änderungen sind in `Amiga500P4/Fremdquellen.json` und `Amiga500P4/Lizenzen/` beschrieben. Weitere Hinweise liegen bei Schrift und Bibliotheken. Die enthaltenen Logos, Sounds und Drittanbieterkomponenten behalten ihre jeweiligen Rechte; dieses Repository erteilt keine pauschale Lizenz an diesen Bestandteilen. Die Boingball-Grafik und das eigene Test-ROM sind als CC0 gekennzeichnet.

## Prüfstand

Die versionsbezogenen `*-Pruefstand.json`-Dateien enthalten Softwareprüfungen und Grenzen. Kompilierung und Host-Tests ersetzen keinen Hardwaretest. `build-manifest.json` hält Quell- und Firmwarestände fest.
