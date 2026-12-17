# Amiga HD20.10 – Disketten-Dropdown

Im Ticker-Webinterface unter Amiga 500 **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Den separaten Amiga-Sketch nicht direkt mit Arduino hochladen.

## Bedienung

- Eine Zeile **DF0–DF3** oder **RESERVE** antippen: Das Dropdown öffnet sich auf der Seite der aktuell ausgewählten Datei.
- Gewünschte ADF antippen: direkt auswählen und Liste schließen. Lange Namen werden auf bis zu zwei Zeilen dargestellt.
- **LEER / AUSWERFEN** entfernt die eingelegte Diskette.
- **ZURUECK / WEITER** blättert bei vielen Dateien. Es gibt bis zu 32 ADF-Dateien plus LEER, mit fünf Einträgen je Seite im Querformat und sechs im Hochformat.
- **X** oder Antippen außerhalb schließt ohne Änderung. Ein solcher Tipp wird nicht an eine darunterliegende Aktion weitergegeben.
- Eine in einem anderen Platz ausgewählte Datei steht grau mit **(belegt)** in der Liste und kann nicht gleichzeitig erneut eingelegt werden.

Bei laufender, pausierter Sitzung wird eine neue DF0–DF3-Auswahl direkt eingelegt; anschließend die große Kachel **FORTSETZEN** verwenden. Der Reserveplatz wird nur vorgemerkt. Ein fehlgeschlagener Schreib-/Lesezugriff behält die bisherige Auswahl bei. Die Aktion zum Auswerfen prüft nun, ob das Laufwerk tatsächlich leer ist, bevor die Anzeige auf LEER wechselt.

ROM-Auswahl, Kacheln, Boingball-Hintergrund, gespeicherte Bluetooth-Maus und Bildpuffer aus HD20.9 bleiben enthalten. Es ist kein C6- oder Ticker-Update erforderlich.

## Prüfstand

Für Arduino-ESP32 4.0.0 / ESP32-P4 Before v3 kompiliert. Softwaretests unter ASan/UBSan: alle Listenlängen von 0 bis 32 ADFs, Seitengrenzen, Erreichbarkeit aller Einträge und aktuelle Auswahl; alle fünf Dropdowns in drei Themes und beiden Ausrichtungen; direkte Auswahl, belegte Disketten, Reserveplatz, unveränderte Auswahl und Rücknahme bei Einlege-/Auswurffehlern. Bildvorschau geprüft. Bestehende Webinstallation und ESP32-P4-Image geprüft. Kein physischer Boardtest dieser Version.
