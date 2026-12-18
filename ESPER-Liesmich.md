# Theme "Esper" (Tuerkis)

Neues fuenftes Theme neben Division, Blade Runner, Cyberpunk und Dashboard. Auswahl im Webinterface unter *Design / Theme*.

## Was es aendert
- **Liga-Seiten:** 8 Spiele als 4x2-Kacheln (Logos, Spielstand, Status), darunter die Tabelle als Reihe von 6 Rang-Kacheln. Live-Spiele pink umrandet.
- **Meine Teams:** 3x3 Kacheln mit Logo, Name, grossem Ergebnis (Live oder letztes Spiel) und dem naechsten Spiel.
- **News:** 2x2 Kacheln mit umbrochener Schlagzeile statt der vier Laufbaender. Der Fortschrittsbalken zeigt die Anzeigedauer (ca. 15 s bei Tempo 2), die Kacheln wechseln zeitversetzt.
- Kopfzeile mit Zielring, Teilstrich-Skala und Eck-Klammern an allen Rahmen (auch Hauptseite, Podcasts).

## Grenzen
- Nur Querformat 1024x600. Im Hochformat gelten die bisherigen Ansichten (mit Esper-Farben).
- Meine Teams zeigt nur das letzte Ergebnis (oder Live) und das naechste Spiel; das zweite letzte Spiel (L2) entfaellt.
- Die Seite "Dashboard" (News + Sport) und das Webinterface nutzen im Esper-Theme die bestehenden Layouts bzw. das Blade-Runner-Webdesign.
- Kein Scanline- oder Leucht-Effekt, nur flache Flaechen (spart Rechenzeit). Der Dunst am unteren Rand ist ein schwacher Verlauf.
- Software-geprueft: die Ansichten wurden auf dem PC mit der echten Schrift und den echten Logos in Pixel gerendert. **Nicht** mit Arduino kompiliert und **nicht** auf dem Board getestet.

Dateien: `EsperView.h` (neu), Aenderungen in `DisplayTheme.h`, `HudTheme.h`, `LeagueView.h`, `FavoritesView.h`, `NewsTickerP4.ino`.
