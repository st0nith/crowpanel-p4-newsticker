# Amiga HD20.3 – Audio-Fix 1

Im Ticker-Webinterface unter Amiga 500 **Firmware/Before-v3/Amiga500P4-app.bin** installieren. Ticker HD20 unverändert; Amiga nicht direkt mit Arduino hochladen.

Die Ausgabe sammelt vor dem Start etwa 93 ms Audiodaten. Größerer I2S-Puffer, vollständige Behandlung von Teilübertragungen und sanfte Übergänge bei Datenlücken sollen Knacken reduzieren. Die Übergabe zwischen Emulator und Audiotask verwendet atomare Pufferpositionen. Vollbild, KEYS-Tastatur, beschreibbare ADFs und ROM-Fix bleiben enthalten.

Wenn der Ton weiter kratzt, bitte bei 115200 Baud zwei aufeinanderfolgende Zeilen **AMIGA AUDIO** und den Namen des Spiels/Programms melden. **underruns** zählt Datenlücken nach Wiedergabestart, **write_errors** Ausgabefehler; die Werte sind kumulativ. Ein dauerhaft zu langsamer Emulator kann trotz Pufferung keinen lückenlosen Ton liefern.

Prüfstand: Kompiliert für Arduino-ESP32 4.0.0 / ESP32-P4 Before v3. Audioübergänge und Lautstärke unter ASan/UBSan geprüft, tatsächlicher A500-Core inklusive ADF-Schreibtests erneut geprüft. ESP-Image validiert. Kein physischer Hörtest; Behebung am Gerät noch zu bestätigen.
