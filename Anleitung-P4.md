# CrowPanel 9 Zoll: News und Sportübersicht

Für CrowPanel Advanced ESP32-P4 9.0 V1.2, AP074 / DHE04209D. Firmware: **CROWPANEL-P4-9-V12-HD20**.

## Neue kombinierte Übersicht

Die bisherigen Einzelseiten der Favoritenteams und die alte Favoritenübersicht sind durch **News + Sport** ersetzt. Auf einem Bildschirm erscheinen alle sechs verwendeten Ligen: NHL, DEL, DEL2, Bundesliga, NFL und NBA. Jede Karte zeigt beide Teamlogos, das Ergebnis und Datum/Status. Laufende Spiele stehen vorn; danach folgen die neuesten abgeschlossenen Spiele. Jeder Ligaabschnitt zeigt vier Ergebnisse gleichzeitig und sein Ligawappen als Hintergrund. Weitere Ergebnisse wechseln in Vierergruppen alle acht Sekunden. Gibt es keine Ergebnisse, zeigt die Karte den nächsten verfügbaren Termin bzw. einen Lade-/Fehlerhinweis.

Unter den sechs Ergebniskarten laufen **zwei unterschiedliche RSS-Quellen gleichzeitig**. Beide Lauftexte scrollen unabhängig vollständig durch. Hintergrundabrufe und wechselnde Ergebniskarten setzen die Texte nicht zurück. Mindestens zwei Quellen müssen Meldungen liefern; andernfalls erscheint ein Wartehinweis. Die separate Newsseite zeigt vier parallele Laufzeilen mit vier unterschiedlichen Quellen.

Die Übersicht verwendet den vorhandenen Ligacache; separate Favoritenteam-Abrufe entfallen. Die Mannschaftsauswahl und das frühere Favoriten-Abrufintervall sind aus dem Webinterface entfernt. Dort gibt es nun die direkte Taste **Display: News + Sport** und eine Auswahl unter **News + Sport · Übersicht → Startseite nach dem Einschalten**.

## Update und gespeicherte Einstellungen

Den bisherigen Sketchordner vollständig durch den neuen ersetzen, damit entfernte Dateien nicht liegen bleiben. Beim normalen Arduino-Upload bleiben WLAN, Admin-Passwort, Feeds, Drehung und Farben erhalten. Die Startseiten werden einmalig übernommen: bisherige Teamkarte oder Favoritenübersicht → neue kombinierte Übersicht; gespeicherte Ligaseiten behalten dieselbe Liga. Veraltete Kameradaten werden weiterhin entfernt; Home Assistant auf dem NAS wird nicht verändert.

## Arduino: diese Einstellungen beibehalten

Dein Startprotokoll `esp32p4-eco2-20240710` und der zuvor falsche Bootloader wurden bereits eingegrenzt. Die funktionierende Einstellung für dein Exemplar bleibt **Before v3.00**. Die aufgedruckte Platinenrevision V1.2 ist nicht die Siliziumrevision.

1. ZIP vollständig entpacken und **NewsTickerP4/NewsTickerP4.ino** öffnen. Alle mitgelieferten `.h`- und `.c`-Dateien im selben Ordner lassen.
2. Boardpaket **esp32 by Espressif Systems 4.0.0** verwenden.
3. Board: **ESP32P4 Dev Module**.
4. **Chip Variant: Before v3.00**, **PSRAM: Enabled**, **Flash Size: 16MB**.
5. **Neu für HD10: Partition Scheme → Custom**. Die mitgelieferte `NewsTickerP4/partitions.csv` muss neben der INO-Datei bleiben. Sie reserviert zwei 4-MiB-App-Partitionen im 16-MB-Flash. Die bisherige 3-MB-App ist zu klein. NVS und App-Startadresse bleiben gleich; für das normale USB-Update keinen vollständigen Flash-Erase ausführen.
6. **USB Mode: USB-OTG (TinyUSB)**, **USB CDC On Boot: Disabled**, **Upload Mode: UART0 / Hardware CDC**.
7. Zusätzlich **Sketch → Bibliothek einbinden → .ZIP-Bibliothek hinzufügen** wählen und `Bibliotheken/ESP32-audioI2S-CrowPanel-HD19.zip` aus diesem Paket installieren. Weitere Bibliotheken: **Adafruit GFX Library 1.13.0**, **Adafruit BusIO 1.17.4**, **ArduinoJson 7.4.3**. Der EK79007-Displaytreiber ist mitgeliefert. LVGL, ST7789, ILI9341 oder XPT2046 werden nicht benötigt.
8. Normal kompilieren und hochladen, **ohne den Flash vollständig zu löschen**. Dabei bleiben die auf dem P4 gespeicherten WLAN-, Feed-, Passwort- und Anzeigeeinstellungen erhalten.

Zum Upload die USB-C-Buchse **UART0** verwenden. Bei einem Verbindungsproblem BOOT halten, RESET kurz drücken, den Upload starten und BOOT beim Verbindungsaufbau loslassen. Danach RESET ohne BOOT drücken. Das vorhandene ESP32-C6-WLAN-Programm wird nicht überschrieben.

Die vorgefertigte Binärdatei unter `Firmware/Before-v3/` ist optional und für eine komplette Erstinstallation gedacht. Sie enthält leere Speicherbereiche; beim Schreiben des Gesamtimages gehen P4-Einstellungen verloren. Für ein normales Update mit Erhalt deiner Einstellungen den Arduino-Weg verwenden.

## Einrichtung und Bedienung

- **Hauptseite:** Neun Schaltflächen öffnen News, News + Sport, NHL, DEL, DEL2, Bundesliga, NFL, NBA oder Podcasts direkt. Auf jeder Unterseite führt **Hauptseite** oben rechts zurück. **BOOT** führt von Unterseiten zur Hauptseite; auf der Hauptseite öffnet BOOT die Newsseite.
- Alle acht Seiten sind im Webinterface direkt erreichbar und als Startseite wählbar.
- In **Nachrichtenquellen · RSS / Atom** bleiben acht konfigurierbare Feeds mit je bis zu sechs Meldungen verfügbar.
- Bei der ersten Einrichtung zeigt das Display das WLAN **NewsTicker-P4-…** und ein zufälliges Gerätepasswort. Mit diesem WLAN verbinden, **http://192.168.4.1** öffnen und als **admin** mit dem angezeigten Passwort anmelden. Dann das Heimnetz speichern.
- Im Heimnetz die IP-Adresse des Displays öffnen. Das Admin-Passwort kann im Webinterface geändert werden; es gilt auch für das Einrichtungs-WLAN.
- Displaydrehung 0°/90°/180°/270°, Farbkorrektur und das Abschalten des Einrichtungs-WLANs bleiben im Webinterface verfügbar.

## Gestaltung und Logos

Native Darstellung mit **1024 × 600** bzw. **600 × 1024 Pixeln** im Division-Stil: warme Anthrazitflächen, Orange, helle schmale Schrift und Segmentleisten. Die Schrift ist geglättet und liegt samt Lizenz im Paket. 140 Teamlogos werden als native 40-Pixel-Grafiken ohne Download dargestellt. Die früheren großen Favoritenlogos werden nicht mehr mitgeliefert.

## Prüfstand und Diagnose

Arduino-ESP32 **4.0.0**, **Before v3.00**, PSRAM Enabled und das bisherige 16-MB-Profil wurden erfolgreich kompiliert. Softwareprüfungen decken Kartenlayout, beide Schriftgrößen der Lauftexte bis 4096 Zeichen, zwischengespeicherte Daten, Navigation mit Hauptseite und neun Unterseiten und die Startseitenmigration ab. Vorschauen wurden im Hoch- und Querformat mit den tatsächlichen Zeichenfunktionen erstellt. Ein Test dieser Version auf deinem Board steht noch aus.

Unter **Gerätediagnose → Diagnose als Text öffnen** bzw. `/diagnostics` stehen Firmwarekennung, Resetgrund, Abrufphase, Speicher- und Stackwerte. Anmeldung ist erforderlich. Serieller Monitor: **115200 Baud** über UART0. HTTPS-Zertifikate werden wie im Vorgänger nicht geprüft.

## Ligaseiten (HD9)

Sechs zusätzliche Seiten zeigen NHL, DEL, DEL2, Bundesliga (1. Fußball-Bundesliga), NFL und NBA. Auf jeder Seite stehen Spiele mit beiden Teamlogos und die vollständige Tabelle mit Teamlogos. Im Querformat stehen Ergebnisse und Tabelle nebeneinander, im Hochformat untereinander. Die Listen blättern unabhängig alle acht Sekunden weiter; Seitenzähler zeigen den Fortschritt. Die Schaltfläche **Hauptseite** oben rechts oder BOOT führt zum Hauptmenü. Dort die gewünschte Liga antippen. Im Webinterface gibt es sechs direkte Ligatasten und alle zehn Seiten als Startseite.

- Ergebnisse: letzte sieben Tage, laufende Spiele und bereits im Antwortzeitfenster enthaltene anstehende Spiele. Kein komplettes Saisonarchiv. DEL/DEL2 berücksichtigen zusätzlich bis zu drei kommende Tage im Saisonspielplan.
- Sichtbare Liga oder kombinierte Übersicht: Ergebnisabruf etwa alle 60 Sekunden; andere Ligen etwa alle drei Minuten. Tabellen werden etwa alle fünf Minuten angefordert. Netzwerkdauer kann die Intervalle verlängern. Beim ersten Laden werden ESPN-Tagesantworten nacheinander geladen; der initiale Aufbau kann daher dauern. Heute und gestern werden regelmäßig aktualisiert, ältere Ergebnisse alle 15 Minuten.
- NFL: AFC/NFC mit Setzplatz des Anbieters, Siegen, Niederlagen, Unentschieden (T) und Siegquote. NBA: Eastern/Western Conference mit Siegen, Niederlagen und Quote (PCT). NHL: Conference-Setzplätze, Spiele und Punkte. Bundesliga: Rang, Spiele, Punkte sowie S/U/N. DEL/DEL2: Rang, Spiele, Punkte und S/N/OT. OT bezeichnet Niederlagen nach Verlängerung/Penalty.
- Footer E/T: Alter des letzten erfolgreichen Ergebnis-/Tabellenabrufs in Sekunden. Bei Fehlern bleiben alte Daten stehen. OFFLINE, TEILABRUF und ALT/LIVE? kennzeichnen unbestätigte Daten. Maximal 128 Spiele und 40 Tabellenzeilen pro Liga; bei Überschreitung erscheint LIMIT.
- 140 Teamlogos der aktuell erkannten Ligateams sind als native 40-Pixel-Grafiken eingebettet. Vereinswechsel, Auf-/Abstiege oder geänderte Anbieter-IDs können einen Firmware-/Logoexport erfordern. Unbekannte Teams erhalten ein Fragezeichen statt eines falschen Logos.
- Ligadaten und Arbeitskopien belegen rund 106 KiB PSRAM. Ohne PSRAM bleibt die Anzeige der bisherigen Seiten verfügbar und die Ligaseite meldet den fehlenden Speicher. **PSRAM Enabled bleibt erforderlich.**

Datenquellen: ESPN-Scoreboards und Standings für NHL, Bundesliga, NFL und NBA; DEL-Saisonspielplan und Hauptrundentabelle aus dem öffentlichen hokejovyzapis-Datenfeed; DEL2-Spielplan und Tabelle von der offiziellen Website. Nicht offiziell garantierte Schnittstellen können sich ändern; Echtzeit ohne Verzögerung ist nicht zugesichert. Die Quellen und Logo-Adressen stehen in `Liga-Datenquellen.json`.

## Ligalogos und acht Ergebnisse (HD9)

Jede der sechs Ligaseiten hat ihr eigenes Ligawappen als großflächigen, abgedunkelten Hintergrund. Die Originalfarben bleiben dezent erkennbar. Die Hintergrundgrafiken sind mit 400 × 400 Pixeln und einer kompakten 16-Farben-Palette eingebettet; ein Download beim Anzeigen entfällt. Teamlogos und Tabellen bleiben lesbar darüber. Die kombinierte News-/Sportübersicht hat ebenfalls sechs Ligahintergründe und vier Ergebnisse pro Liga.

Auf jeder Ligaseite erscheinen **acht Spiele gleichzeitig**, sofern mindestens acht Spiele im verfügbaren Zeitfenster vorliegen. Das gilt im Hoch- und Querformat. Weitere Spiele werden in Achtergruppen alle acht Sekunden weitergeblättert. Die letzte Gruppe überlappt bei Bedarf mit der vorherigen, sodass bei mindestens acht vorhandenen Spielen auch dort acht echte Einträge sichtbar bleiben. Bei weniger Spielen werden nur die vorhandenen Einträge gezeigt. Die Tabellen blättern weiterhin unabhängig weiter.

## Vier Ergebnisse pro Liga auf News + Sport (HD9)

Die kombinierte Übersicht zeigt bis zu **24 Spiele gleichzeitig**: vier je Liga mit beiden Teamlogos, Kürzeln, Spielstand und Datum/Status. Die Schrift ist dafür als geglättete native 14-Pixel-Schrift eingebettet, die Teamlogos sind 14 Pixel groß. Jeder Ligaabschnitt verwendet sein eigenes abgedunkeltes Ligawappen im Hintergrund.

Laufende Spiele stehen vorn, anschließend die jüngsten abgeschlossenen Spiele. Weitere Ergebnisse wechseln alle acht Sekunden in Vierergruppen. Die letzte Gruppe überlappt bei Bedarf, damit bei mindestens vier vorhandenen Spielen auch dort vier Einträge sichtbar bleiben. Bei weniger Spielen erscheinen nur vorhandene Einträge. Gibt es noch keine Ergebnisse, werden verfügbare anstehende Spiele mit START und ohne Spielstand angezeigt. Die beiden Newszeilen laufen unabhängig weiter; auf den einzelnen Ligaseiten bleiben acht Ergebnisse pro Seite sichtbar.

## Vier parallele Newsfeeds (HD9)

Die Newsseite zeigt vier unterschiedliche RSS-Quellen gleichzeitig, mit eigener Quellenanzeige und Fortschrittsbalken. Jede Zeile scrollt vollständig und unabhängig durch; erst danach wählt sie die nächste verfügbare Quelle. Die native 36-Pixel-Schrift ist für vier Laufzeilen im Hoch- und Querformat ausgelegt.

Für vier belegte Zeilen müssen unter **Nachrichtenquellen · RSS / Atom** mindestens vier unterschiedliche Quellen eingerichtet sein und Meldungen liefern. Die bisherige Standardauswahl enthält drei Quellen; eine vierte kannst du in einem freien der acht Plätze ergänzen. Fehlende Quellen werden als WARTE angezeigt und nach erfolgreichem Abruf automatisch belegt. Die Vorschau zeigt für die vierte Quelle ausdrücklich Beispieldaten. News + Sport behält zwei Newszeilen.

## Podcasts hören (HD10)

**Seite 9: Podcasts** folgt auf NBA. Das Startabo **Sharkbite – der Podcast über die Kölner Haie** ist voreingestellt. Beim ersten Online-Start lädt das Board bis zu 24 Audiofolgen. Es startet keine Folge automatisch. Eine Internetverbindung ist erforderlich; Audio wird gestreamt, nicht auf SD gespeichert.

- **Am Display:** Mit `< FOLGE` und `FOLGE >` die Auswahl ändern, dann **PLAY**. Während eine Folge läuft, pausiert PLAY/PAUSE diese Folge bzw. setzt sie fort. Um eine andere ausgewählte Folge zu starten, zuerst **STOP**, dann **PLAY** drücken. Die orange Statuszeile zeigt die tatsächlich laufende Folge.
- **VOL − / VOL +:** Lautstärke in 5-%-Schritten; Vorgabe 20 %. Die Einstellung bleibt gespeichert.
- **−30 SEK / +30 SEK:** Sprung in der laufenden Folge, soweit der Anbieter Byte-Range-Sprünge unterstützt. In Pause oder während des Ladens kann ein Sprung nicht verfügbar sein.
- **ABO WECHSELN:** Zum nächsten eingetragenen Abo wechseln und dessen Folgen laden. Laufendes Audio bleibt unverändert, bis du es stoppst oder eine neue Folge startest.
- **FEEDS LADEN:** Aktive Folgenliste erneut abrufen. Automatisch wird das aktive Abo alle 15 Minuten aktualisiert. Andere Abos laden beim Auswählen.
- **HAUPTSEITE** (oben rechts oder unten links) oder **BOOT:** Zur Hauptseite zurückkehren. Audio spielt weiter; zum Stoppen die Podcastseite oder das Webinterface verwenden.
- **Webinterface → Podcasts · Lautsprecher:** Vier RSS-Abos mit Namen und Feedadresse verwalten, das aktive Abo wählen, eine Folge ausdrücklich abspielen, pausieren/stoppen und die Lautstärke einstellen. Leere Namen und URLs entfernen ein Abo. Spotify-Webseiten sind keine RSS-Feedadressen. Der Status wird beim Neuladen der Webansicht aktualisiert.

Der Startfeed lautet `https://anchor.fm/s/f22de04/podcast/rss`. Abos werden lokal auf dem Board gespeichert; es wird kein Spotify- oder Apple-Konto verknüpft und dort kein Abo angelegt. Bestehende Geräte erhalten den Sharkbite-Standard, solange der erste Podcastplatz noch nie gespeichert wurde.

**Audiohardware:** Die angeschlossenen Board-Lautsprecher werden über I2S1 angesteuert: BCLK GPIO22, LRCLK GPIO21, Daten GPIO23, Verstärkerfreigabe GPIO30 (LOW = an). Kein zusätzliches DAC-Modul nötig. WLAN-Modul und Touch bleiben auf ihren bisherigen Pins. Bluetooth-/AirPlay-Ausgabe ist nicht enthalten.

**Grenzen:** Öffentliche RSS-Feeds mit Audio-Enclosures, geprüft mit Sharkbite-MP3. Die Audiobibliothek unterstützt weitere Formate wie AAC, diese sind in diesem Projekt nicht mit einem echten Stream geprüft. Keine DRM-/Login-Feeds, kein Offline-Download, keine automatische nächste Folge. Nach Neustart ist die Wiedergabe gestoppt; der Abspielstand wird nicht dauerhaft gespeichert. Die Laufzeitberechnung und Sprunggenauigkeit können bei variabler Bitrate abweichen. Neue Folgen ersetzen den Katalog, unterbrechen aber keine laufende Folge. Bei Abruffehlern bleiben alte Folgen erhalten.

**Wenn kein Ton kommt:** Zuerst 20–40 % Lautstärke und PLAY prüfen; nach dem Verbinden einige Sekunden warten. Die Lautsprecher müssen am Board angeschlossen sein. Statusmeldung und WLAN prüfen; nach einer Störung STOP und erneut PLAY. Der Diagnose-Text enthält zusätzliche Stackreserven für Podcast-Audio und Podcast-RSS. Zum HTTPS-Streaming muss die Geräteuhr über NTP gestellt sein. Die bestehenden beliebigen RSS-Feedabrufe verwenden weiterhin unvalidiertes HTTPS; der Audiostream nutzt die Zertifikatsprüfung der Audiobibliothek.

**Prüfstand:** Firmware unter Arduino-ESP32 4.0.0 kompiliert. 24 echte Sharkbite-Folgen einschließlich Audioadressen und Laufzeiten geprüft; neueste Audioadresse lieferte HTTP 206 / audio/mpeg. Parser, native Darstellung und vier Touch-Drehungen auf dem Host unter AddressSanitizer/UndefinedBehaviorSanitizer geprüft. Lautsprecherton, lange Wiedergabe, Pause und Sprünge müssen auf deinem Exemplar bestätigt werden.

## Titelbilder (HD11)

Die Podcastseite zeigt das Bild der ausgewählten Folge. Fehlt im RSS-Eintrag ein Folgenbild, wird das allgemeine Podcast-Titelbild verwendet. Unterstützt sind `itunes:image`, direkte Media-Thumbnails sowie das klassische RSS-Element `channel/image/url`. Im Webinterface erscheint ebenfalls das Bild zur aktuellen Auswahl.

Die Bilder werden bei Bedarf im Hintergrund geladen und das zuletzt geladene Bild im PSRAM gehalten. Audio und Seitennavigation laufen weiter. Beim Wechsel zu einer neuen Bildadresse wird zunächst ein Ladehinweis angezeigt; ein verspätetes Ergebnis des vorherigen Abos ersetzt kein neues Cover. Kann ein Folgenbild nicht geladen werden, versucht das Display das Podcast-Cover. Ohne lesbares Bild bleibt ein Platzhalter. Mit **FEEDS LADEN** kann ein fehlgeschlagener Bildabruf erneut angestoßen werden.

Darstellung: 192 × 192 Pixel im Querformat, 288 × 288 im Hochformat, Seitenverhältnis bleibt erhalten. Der integrierte JPEG-Decoder skaliert große Baseline-JPEGs während des Decodierens herunter (maximal 4096 Pixel pro Seite). PNG und progressive JPEGs werden bis 1024 Pixel pro Seite verarbeitet. Bilddownloads sind auf 2 MiB begrenzt. WebP, AVIF und SVG sind auf dem Board nicht unterstützt. Fehlende/ungeeignete Bilder beeinflussen die Audiowiedergabe nicht.

**Installation bleibt wie bei HD10:** Partition Scheme **Custom**, mitgelieferte `partitions.csv`, 16-MB-Flash, PSRAM und Before v3.00. Keine weitere Arduino-Bibliothek nötig. Der JPEG-Decoder ist im Boardpaket enthalten, der zusätzliche Bilddecoder samt Lizenz im Sketch. Neue Firmware und Softwareprüfungen sind abgeschlossen; Bildanzeige und Audiowiedergabe sind auf deinem Board zu bestätigen.

## Hauptseite und direkte Navigation (HD12)

Die Hauptseite bietet neun große Schaltflächen im Division-Stil: **News**, **News + Sport**, **NHL**, **DEL**, **DEL2**, **Bundesliga**, **NFL**, **NBA** und **Podcasts**. Im Querformat stehen sie in drei Spalten, im Hochformat in zwei Spalten. Die Podcast-Schaltfläche nutzt dort die gesamte letzte Zeile.

Auf jeder Unterseite sitzt dieselbe Schaltfläche **HAUPTSEITE oben rechts**, unter der Uhr. Nur diese Schaltfläche navigiert zurück; Berührungen im normalen Nachrichten-/Ergebnisbereich wechseln keine Seite. Auf der Podcastseite bleiben die Player-Tasten aktiv, zusätzlich gibt es unten links eine zweite Hauptseiten-Taste. Eine laufende Podcastfolge spielt beim Wechsel zur Hauptseite weiter.

**BOOT als Rückweg:** Kurzer Druck führt von jeder Unterseite zur Hauptseite. Auf der Hauptseite öffnet ein kurzer Druck die Newsseite. Ohne Touch lassen sich die anderen Unterseiten weiterhin über das Webinterface direkt öffnen.

**Startseite:** Bei neu eingerichteten Geräten ist die Hauptseite voreingestellt. Bereits gespeicherte Startseiten bleiben beim Update erhalten. Im Webinterface unter **News + Sport · Übersicht → Startseite nach dem Einschalten** kann **Hauptseite** gewählt und gespeichert werden. Die direkte Webtaste **Display: Hauptseite** schaltet sofort um, ohne die gespeicherte Startseite zu ändern.

**Update:** Sketchordner vollständig ersetzen. **Custom**, mitgelieferte `partitions.csv`, **Before v3.00**, **PSRAM Enabled**, **Flash Size 16MB** beibehalten; keine neue Bibliothek nötig. Normaler Arduino-Upload ohne vollständiges Löschen erhält die Einstellungen. Bisherige Seiten-IDs und Podcast-Abos bleiben unverändert.

**Prüfstand:** Alle neun Hauptseitenziele, sämtliche Zurück-Tasten und gespeicherte Seiten-IDs wurden im Hosttest geprüft. Touchflächen überlappen sich nicht und passen bei allen vier Drehungen zum Framebuffer. Die Zurück-Taste wurde in den tatsächlichen Zeichenfunktionen von News, Übersicht, sechs Ligen und Podcastseite auf Sichtbarkeit geprüft. Hardwaretest nach dem Upload steht aus.

## Ruhigere Anzeige (HD13)

Die Hauptseite wird nach dem Öffnen nicht mehr jede Sekunde vollständig gelöscht und neu gezeichnet. Nur eine geänderte Uhrzeit oder Verbindung aktualisiert den betreffenden kleinen Bereich. Identische Daten lösen dort keine Zeichenoperationen aus.

Alle Seiten zeichnen ihre Änderungen zusätzlich in einen separaten PSRAM-Puffer. Erst die fertigen, tatsächlich geänderten Bildzeilen werden in den vom Display gelesenen Speicher übernommen. Das Panel sieht dadurch keine Zwischenzustände beim Löschen und Wiederaufbauen. Das betrifft auch Podcast-Zeitangaben, News und Ligaseiten. Die Display-Timings und die Touch-Bedienung bleiben gleich.

Der zusätzliche Zeichenpuffer belegt rund 1,17 MiB PSRAM. **PSRAM Enabled**, **Before v3.00**, **Flash Size 16MB** und **Partition Scheme: Custom** bleiben erforderlich. Keine zusätzliche Bibliothek und keine neue Einstellung nötig. Firmware erfolgreich kompiliert; Zeilenvergleich, begrenzte Teilupdates und pixelgleiche Teil-/Vollzeichnung der Hauptseite sind bei allen vier Drehungen unter ASan/UBSan geprüft. Die sichtbare Verbesserung ist nach dem Upload am Board zu bestätigen.

## Stabile Podcast-Wiedergabe (HD20)

**Für dieses Update muss die Audiobibliothek ersetzt werden.** Die Datei `Bibliotheken/ESP32-audioI2S-CrowPanel-HD19.zip` über **Sketch → Bibliothek einbinden → .ZIP-Bibliothek hinzufügen** installieren. Die bisherige ESP32-audioI2S-Version entfernen bzw. ersetzen; keine zwei verschiedenen Versionen installiert lassen. Danach den gesamten neuen Sketchordner übernehmen und mit **Custom**, **Before v3.00**, **PSRAM Enabled**, **Flash Size 16MB** kompilieren. Erkennt der Compiler die Erweiterung nicht, nennt er das benötigte ZIP ausdrücklich.

Die vorherige Bibliothek konnte bei einem leeren Eingabepuffer oder bestimmten MP3-Decoderfehlern automatisch erneut die Datei ab Byte 0 anfordern. Im Podcastmodus sind diese automatischen Neustarts unterbunden. Die Wiederverbindung wird vom Audioworker außerhalb der Decoder-Sperren durchgeführt und fordert dieselbe Datei ab der bisherigen Netzwerk-Byteposition an; bereits gepufferte Audiodaten bleiben erhalten.

**Sichere Fortsetzung:** Der Server muss HTTP 206 und einen zum angefragten Bereich passenden Content-Range mit derselben Gesamtdateigröße liefern. HTTP 200 vom Dateianfang, eine andere Datei oder unpassende Bereiche werden abgelehnt. Die verbleibende HTTP-Content-Length ersetzt nicht mehr die Gesamtdateigröße. Gibt es keine sichere Fortsetzung, stoppt die Wiedergabe mit einem Hinweis anstatt unbemerkt von vorn zu beginnen. Automatisch höchstens sechs Versuche, insgesamt höchstens etwa 90 Sekunden zuzüglich einer bereits laufenden Verbindung/Antwort.

Der Eingabepuffer liegt nun mit **2 MiB** im PSRAM. Bei weniger als 256 KiB gepufferten Daten bzw. während einer Wiederverbindung warten neue RSS-, Liga- und Titelbildabrufe; sie laufen anschließend wieder. Bereits laufende Abrufe können noch abschließen. Während **VERBINDE** bleibt der aktuelle Abspielstand sichtbar; STOP funktioniert weiterhin. PLAY auf einer bereits laufenden Folge beginnt diese nicht nochmals. STOP und anschließendes PLAY startet die ausgewählte Folge bewusst neu. Nach einem echten Board-Neustart startet weiterhin keine Folge automatisch.

**Diagnose nach einem weiteren Abbruch:** Im Webinterface **Gerätediagnose → Diagnose als Text öffnen** und den vollständigen Text sichern, möglichst vor erneutem PLAY. Firmwarekennung HD20, Reset-Grund und Laufzeit unterscheiden Board-Neustarts von Audioabbrüchen. Neu sind explizite Starts, Fortsetzungsversuche, Netzwerkposition/Gesamtdateigröße, Pufferfüllstand, größte Audio-Loop-Pause und letzte Audiomeldung. Vorzeitiges Folgenende und abgelehnte Fortsetzung werden gesondert angezeigt.

**Prüfstand:** Firmware erfolgreich kompiliert. Die tatsächlichen geänderten Recovery-/HTTP-Range-Zweige und der Audioworker wurden in einem Host-Test mit simulierten Verbindungsabbrüchen, falschen Serverantworten, wiederholtem PLAY und längerem WLAN-Ausfall unter ASan/UBSan geprüft. Kein Ersatz für einen längeren Test auf deinem ESP32-P4; dessen Tonausgabe und Stabilität sind nach dem Upload zu bestätigen.


## Design / Theme wechseln (HD20)

Im Webinterface anmelden und unter **Design / Theme** zwischen **Division** und **Blade Runner** wählen. **Theme übernehmen** speichert die Auswahl und aktualisiert Display und Webinterface sofort. Es ist kein Neustart erforderlich; laufende Podcasts werden dabei nicht neu gestartet. Die Auswahl bleibt nach dem Ausschalten erhalten. Ohne gespeicherte Auswahl bleibt Division aktiv.

Blade Runner verwendet dunkle Blau-Violett-Flächen, Cyan und Magenta, ein dezentes Raster und technische Rahmen. Alle zehn Seiten, einschließlich Hauptseite, Nachrichten, Ligen und Podcaststeuerung, verwenden das gewählte Design. Teamlogos und Podcast-Titelbilder behalten ihre Originalfarben. Displaydrehung, Abos und Zugangsdaten bleiben erhalten.

Die Bibliothek **ESP32-audioI2S-CrowPanel-HD19.zip** bleibt auch für HD20 erforderlich. Bei bereits installiertem HD14 sind keine neuen Bibliotheken nötig. Gesamten Sketchordner ersetzen; weiterhin **Before v3.00**, **PSRAM Enabled**, **16 MB** und **Custom** verwenden. Per Arduino hochladen, um Einstellungen zu erhalten. Kompilierung und Softwareprüfungen erfolgreich; ein Test am physischen Board steht aus.


## Cyberpunk: drittes Design (HD20)

Im Webinterface unter **Design / Theme → Cyberpunk → Theme übernehmen** auswählen. Das neue Design wird sofort aktiv und bleibt nach Neustarts gespeichert. Division und Blade Runner sind weiter verfügbar; die bestehenden Auswahlwerte bleiben gültig.

Cyberpunk ist eine eigene Gestaltung mit asymmetrischer Hauptseite (zwei große Einstiegskacheln, darunter sieben Sport-/Podcastziele), angeschnittenen Panels, Chip-Emblem, Datenleitungen, Barcodes und selbst gezeichneten Signal-/Wellenform-Symbolen. Im Hochformat steht News als breite Kachel über den weiteren Zielen. Die Podcastseite setzt im Querformat das Titelbild rechts und die Episodeninformationen links; Ligaseiten erhalten breitere Ergebnis- und schmalere Tabellenspalten. Türkis, Signalrot und nahezu schwarze Flächen bestimmen die Optik. Die Grafiken werden nativ und ohne zusätzlichen Bildpuffer gezeichnet. Teamlogos und Podcastcover bleiben in Originalfarben.

Es gelten dieselben Arduino-Einstellungen und dieselbe Audiobibliothek **ESP32-audioI2S-CrowPanel-HD19.zip**. Beim Arduino-Update den gesamten Sketchordner ersetzen; Einstellungen bleiben erhalten. Auf dem physischen Board noch nicht getestet.


## Liga-Logos auf der Hauptseite (HD20)

Die sechs Sportkacheln zeigen jetzt die jeweiligen Logos von NHL, DEL, DEL2, Bundesliga, NFL und NBA in allen drei Themes. Die Logos liegen mit transparentem Hintergrund direkt in der Firmware und behalten ihre Originalfarben; es ist kein zusätzlicher Download erforderlich.


## Meine Teams: Favoritenübersicht (HD20)

Auf der Hauptseite **Meine Teams** antippen oder im Webinterface **Display: Meine Teams** wählen. Über **HAUPTSEITE** oben rechts geht es zurück. Die Seite kann auch als Startseite gespeichert werden. Die bisherigen Seiten-IDs und Einstellungen bleiben erhalten; Meine Teams ist Seite 10.

Alle neun Mannschaften erscheinen gemeinsam: Kölner Haie, Düsseldorfer EG, 1. FC Nürnberg, Schalke 04, Chicago Bulls, New York Mets, Pittsburgh Penguins, Seattle Kraken und Pittsburgh Steelers. Jede Karte enthält das Teamlogo sowie vier Zeilen:

- **L1:** jüngstes beendetes Spiel.
- **L2:** davor beendetes Spiel.
- **LIVE:** laufendes Spiel mit Zwischenstand und Spielphase, sofern geliefert. Ohne laufendes Spiel erscheint ein entsprechender Hinweis.
- **N:** nächstes veröffentlichtes Spiel mit lokalem Datum und Uhrzeit. Bei noch offenem Termin steht ZEIT OFFEN; ohne gelieferten Spielplan KEINE DATEN.

**H** bedeutet Heimspiel, **A** Auswärtsspiel. Es wird das Kürzel des Gegners angezeigt. Der Spielstand ist immer aus Sicht des Favoriten geschrieben: zuerst dessen Tore/Punkte/Runs, danach die des Gegners. **LIVE** bedeutet regelmäßig abgerufener Zwischenstand, keinen Videostream. Die Datenquelle kann verzögert sein.

Beim ersten Öffnen lädt das Board die Teams nacheinander. Angestrebt sind Abrufe etwa jede Minute auf der Favoritenseite, etwa alle fünf Minuten im Hintergrund nach dem ersten Öffnen. Abrufe und Podcastpuffer können die Aktualisierung verzögern. Lange Saisonspielpläne werden zwischengespeichert; für die laufende Aktualisierung der US-Ligen werden die kompakteren Tages-Spielstände abgefragt. Beim Saisonwechsel wird bei Bedarf die vorherige Saison einbezogen. Für Nürnberg und Schalke werden vereinsbezogene Ergebnisse und kommende Termine abgerufen.

Bei Abruffehlern bleiben alte Daten erhalten und heißen **DATEN VERALTET**; ein alter Live-Zwischenstand heißt **ALT**. Auch bei WLAN-Ausfall oder mehr als drei Minuten ohne erfolgreiche Aktualisierung werden Daten als veraltet markiert. Fehlende Ergebnisse werden nicht als 0:0 erfunden. Nach dem Neustart werden die Daten neu geladen. Das Webinterface **Jetzt aktualisieren** stößt auch die Favoriten an.

Die neun Teams sind in dieser Version fest hinterlegt. Quellen: DEL/DEL2-Spielpläne und ESPN-Teamspielpläne bzw. Scoreboards; siehe Favoriten-Datenquellen.json. Alle drei Themes und alle vier Displaydrehungen werden unterstützt. Keine neue Bibliothek nötig. Wie bisher: gesamter Sketchordner, Arduino-ESP32 4.0.0, Before v3.00, PSRAM Enabled, 16 MB, Custom und die mitgelieferte Audio-HD14-Bibliothek. Physischer Board- und Langzeittest stehen aus.


## CHL, Livekarten und Torsounds (HD20)

**Vor dem Hochladen die Audiobibliothek ersetzen:** Bibliotheken/ESP32-audioI2S-CrowPanel-HD19.zip über Sketch → Bibliothek einbinden → .ZIP-Bibliothek hinzufügen installieren. Alte ESP32-audioI2S-Ordner entfernen/ersetzen. Nur den Sketch zu aktualisieren reicht für HD20 nicht. Die bisherige sichere Podcast-Fortsetzung bleibt enthalten.

Die Haie-Karte bezieht zusätzlich die CHL-Partien aus dem offiziellen Vereinsspielplan ein. Historische Kalenderergebnisse und kommende CHL-Termine werden mit den DEL-Partien zeitlich zusammengeführt. Bei einer zeitnah laufenden CHL-Partie wird das offizielle Haie-Gamecenter zur Prüfung von Zwischenstand und Spielstatus hinzugezogen. CHL-Partien sind als CHL gekennzeichnet. Ohne eindeutigen Live-Status wird kein Live-Spiel erfunden.

Sobald ein Spiel als live gemeldet wird, zeigt ausschließlich die zugehörige Teamkarte Gegner, großen Spielstand und Spielphase. L1, L2 und N verschwinden dort vorübergehend. Nach bestätigtem Spielende werden die normalen vier Zeilen wieder eingeblendet. Bei Abruffehlern bleibt ein alter Livewert sichtbar, ausdrücklich als ALT gekennzeichnet; das Board erklärt das Spiel nicht selbst für beendet.

Bei einem neu erkannten Tor in einem der erfassten Eishockeyspiele (Haie einschließlich CHL, DEG, Penguins, Kraken) ertönt **goalhorn.mp3**. Bei Nürnberg oder Schalke ertönt **goal.mp3**. Beide Seiten des Spielstands werden berücksichtigt: auch Gegentore. Für Basketball, Baseball und American Football werden keine Torsounds ausgelöst.

Beim ersten Laden, bei unverändertem Spielstand, nach längeren Datenlücken und bei zurückgenommenen Toren ertönt kein Sound. Derselbe Spielstand löst bei zwei Favoriten im gleichen Spiel keinen doppelten Sound aus. Mehrere Tore zwischen zwei Abrufen oder gleichzeitig eintreffende Meldungen können zu einem Signal zusammengefasst werden. Die Erkennung erfolgt beim Datenabruf, nicht sekundengenau am realen Torzeitpunkt. Für laufende Spiele wird auf der Favoritenseite etwa alle 15 Sekunden ein Abruf angestrebt; andere Mannschaften bleiben bei etwa einer Minute. Das hängt von Netzwerk, Quellen und Podcastpuffer ab. Torsounds laufen nur nach dem ersten Öffnen der Favoritenseite und bei ausreichend frischen Daten.

Die Dateien sind als kompakte Mono-Audioclips direkt in der Firmware eingebettet. Eine SD-Karte oder ein zusätzlicher Dateiupload ist nicht nötig. Die Originaldateien liegen zur Nachvollziehbarkeit in Audio-Dateien/. Die Lautstärke entspricht der eingestellten Podcastlautstärke; bei 0 bleibt der Sound stumm. Eine laufende Podcastausgabe wird für den Clip kurz zurückgestellt und anschließend aus den vorhandenen Daten fortgesetzt. Es wird dafür keine neue Podcastverbindung gestartet. Eine pausierte Folge bleibt pausiert. STOP auf der Podcastseite bricht auch einen laufenden Torsound ab.

Softwareseitig geprüft: offizielle CHL-Seiten, Live-/Ende-Erkennung, Tordifferenzen, doppelte Meldungen, veraltete Daten, beide Tonclips und Livekarten in allen Themes/Ausrichtungen. Kompilierung und 4-MiB-Partitionsgrenze geprüft. Hörtest, CHL-Livebetrieb und längere Podcastwiedergabe auf dem Board stehen aus.


## Amiga 500 mit externer Maus (HD20)

Der Amiga ist ein separater Betriebsmodus in app1. Zunächst NewsTickerP4 wie bisher über Arduino aktualisieren. Danach im Webinterface **Amiga 500 → Firmware/Before-v3/Amiga500P4-app.bin → Amiga-Firmware installieren** wählen. Über die Hauptseite **Amiga 500 → AMIGA STARTEN** öffnen. HOME im Amiga führt zurück zum Ticker. Während der Emulation laufen Podcasts und Sport-/Newsabrufe nicht parallel.

Inhalt von **SD-Karte/** auf eine FAT32-microSD kopieren. Das mitgelieferte **CrowPanel-Test.rom** erzeugt einen blauen Testbildschirm. Für Workbench und Spiele eigene zulässige Kickstart-ROMs nach **amiga/roms/** und ADF-Dateien nach **amiga/disks/** legen. Keine proprietären ROMs oder Spiele enthalten. ADFs werden schreibgeschützt geöffnet.

Standard-USB-HID-Mäuse im Boot-Protokoll werden softwareseitig über **USB2.0** unterstützt. Anschlussadapter und 5-V-Versorgung der Peripherie müssen für das Board passen; ein passiver Adapter allein ist nicht zugesagt. USB, SD, Ton und Spiele wurden nicht am physischen Board getestet. Details und vollständige Bedienung: **Amiga500P4/LIESMICH-AMIGA.md**. Das Projekt **Amiga500P4** nicht direkt per Arduino hochladen, da dies den Ticker in app0 ersetzen würde; nur die Anwendungsdatei über das Webinterface installieren.


## Amiga-Ergänzung HD20.2

Die separate Amiga-Anwendung unterstützt jetzt beschreibbare ADFs und Vollbild. Die oberen 28 Pixel ein zweites Mal antippen, um die eingeblendete Bedienleiste wieder zu schließen. ADF-Änderungen werden regelmäßig und beim Pausieren/Verlassen gespeichert. Frühere Hinweise zum generellen ADF-Schreibschutz gelten für HD20.2 nicht mehr. Die Ticker-Anwendung selbst bleibt HD20. Details: HD20-2-Liesmich.md und Amiga500P4/LIESMICH-AMIGA.md.


## Amiga-Ergänzung HD20.5 – Pebble BLE

Experimentelle Bluetooth-Unterstützung für Logitech Pebble Mouse 2 M350s: Suche, Kopplung und Wiederverbindung im Amiga-Menü. Details und Voraussetzungen stehen in HD20-5-Liesmich.md. Der vorhandene C6 muss Bluetooth-HCI über ESP-Hosted unterstützen; er wird nicht automatisch neu geflasht. Die Ticker-Firmware bleibt HD20.


## Amiga-Ergänzung HD20.6 – Startabsicherung

USB und Bluetooth werden pro Amiga-Sitzung ausdrücklich über das Menü gestartet. Beim Öffnen des Amiga-Menüs werden noch keine Peripherie-/Emulatortasks angelegt. Nach einem Absturz wird die zuletzt gespeicherte Startphase angezeigt. Installation und Testablauf: HD20-6-Liesmich.md. Der Ticker bleibt HD20; eine tatsächliche Fehlerursache ist ohne Reset-Protokoll nicht bestätigt.


## Amiga-Ergänzung HD20.7 – USB entfernt, SDIO korrigiert

Ab HD20.7 ist der USB-Maus-/Tastaturmodus entfernt. SD-Karte und C6 nutzen jetzt verschiedene SDMMC-Slots (Karte 0, C6 1); vorherige Amiga-Versionen wiesen beiden Slot 1 zu. Bluetooth wird über BLE: PEBBLE SUCHEN / VERBINDEN aktiviert. Aktuelle Einrichtung und Diagnose: HD20-7-Liesmich.md und Amiga500P4/LIESMICH-AMIGA.md. Frühere USB-Anschlussanweisungen gelten für diese Amiga-Version nicht mehr. Die Funktion auf physischer Hardware ist noch nicht bestätigt.


## Amiga-Ergänzung HD20.8 – Performance

Bildausgabe mit vorberechneter Skalierung und optimierten RGB565-Zeilenkopien; unveränderte Bilder werden ausgelassen. Heiße Interpreterfunktionen laufen aus IRAM. Nach zehn Sekunden Spielbetrieb zeigt das Menü TEMPO; Diagnose AMIGA PERF bei 115200 Baud. Details: HD20-8-Liesmich.md. Der Geschwindigkeitsgewinn am Board ist noch nicht gemessen. Die vom Nutzer bestätigte Basis HD20.7 mit funktionierendem Emulator und Pebble-Bluetooth bleibt als unverändertes ZIP erhalten.


## Amiga-Ergänzung HD20.9 – Menü, Maus und Bildpuffer

Breite Floppy-Liste, große Aktionskacheln mit kleinerer Schrift, Boingball-Hintergrund. Gespeicherte Mauskopplung verbindet sich nach normalem Start automatisch erneut. Bildausgabe mit zwei DSI-Puffern und Frame-Complete-Freigabe. Bedienung und Grenzen: HD20-9-Liesmich.md. Der physische Bild-/Wiederverbindungstest steht aus.


## Amiga-Ergänzung HD20.10 – Disketten-Dropdown

DF0–DF3 und RESERVE öffnen jetzt direkt eine Dateiauswahl. LEER wirft aus, ZURUECK/WEITER blättert, X oder ein Tipp außerhalb schließt ohne Änderung. Belegte Dateien sind markiert. Details: HD20-10-Liesmich.md.

## HD21 – Dashboard für die gesamte Oberfläche

Ticker und Amiga liegen jetzt beide in HD21 vor. Neues voreingestelltes Dashboard-Theme mit abgerundeten Karten, proportionaler Figtree-Schrift und orangefarbenen Schaltflächen; die bisherigen drei Themes bleiben wählbar. Das Webinterface und die Amiga-Oberfläche verwenden denselben Stil. **Beide Anwendungen aktualisieren**, ohne den Flashspeicher zu löschen: Ticker normal über Arduino, Amiga-app.bin danach über das Ticker-Webinterface. Das Gesamt-Abbild löscht bei vollständigem Flashen auch den Amiga-Bereich und Einstellungen. Aktuelle Update-Schritte, Vorschauen und Prüfgrenzen: [HD21-Liesmich.md](HD21-Liesmich.md). Das ältere PDF dokumentiert weiterhin den HD20-Grundstand.

## HD21.1 – Dashboard-Farben und Webformular

Dashboard übernimmt die Blade-Runner-Palette mit kräftigerem Pink-Schimmer. Display-Anordnung und Funktionen bleiben unverändert. Webbereiche wachsen jetzt ohne feste 100-%-Höhe; Inhaltsbreiten und Abstände sind abgesichert. Einstellungen vollständig beibehalten: **Before v3.00 / PSRAM Enabled / 16 MB / Custom / Erase All Flash Disabled**. Details: [HD21-1-Liesmich.md](HD21-1-Liesmich.md).

## HD21.2 – Textzentrierung

Dashboard-Texte werden anhand der sichtbaren Buchstabenhöhen in ihren Boxen ausgerichtet, einschließlich Amiga, Nachrichten und Sport. Webinterface-Schaltflächen, Eingabefelder und Feed-Beschriftungen sind ebenfalls zentriert. Farben und Funktionen bleiben wie HD21.1. Aktuelle Anleitung: [HD21-2-Liesmich.md](HD21-2-Liesmich.md).
