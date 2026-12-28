# Spielintro – Trailer-Prototyp 01: Der Ruf der Ahnen

> **Status: erster audiovisueller Trailer-Prototyp für das Spielintro**, erstellt am 27.12.2026. Historischer erster Konzeptfilm; der aktive Splash wurde durch Prototyp 02 ersetzt. Kein finaler Release-Trailer und kein Mitschnitt des Gameplays.

**[Trailer-Prototyp 01 als MP4 ansehen oder herunterladen](../media/trailers/Call_of_the_Vogt_Spielintro.mp4)**

## Ziel und Inszenierung

Der erste Prototyp vermittelt in 90 Sekunden die düstere Atmosphäre von *Call of the Vogt*, erklärt den erzählerischen Einstieg und weckt Neugier auf die Kampagne im Vogtland des Jahres 1354. Er dient als Regie- und Stilreferenz für die spätere Produktion des eigentlichen Spielintros.

Die Bilder wechseln vom mittelalterlichen Vogtland zur Gegenwart in Plauen und folgen Wilma durch den Zeitriss. Das Intro endet mit der Ankunft im Mittelalter und der Titeleinblendung. Es verrät weder die Identität des Untotenkönigs noch Wilmas wahre Natur oder die Auflösung der Zeitreiseschleife. Maßgeblich für die weitere Handlung bleibt die [Story](story.md).

## Dramaturgie

| Zeit | Szene | Erzählerische Funktion |
| --- | --- | --- |
| 00:00–00:16 | Vogtland 1354, Burglandschaft und Glocke | Heimat und Schutzversprechen etablieren, die Stille bedrohlich machen |
| 00:16–00:32 | Hornruf, Untotenheer, bedrohte Stadt | Gefahr sichtbar machen, ohne die Identität des Königs aufzudecken |
| 00:32–00:51 | Plauen in der Gegenwart, Wilmas Werkstatt | Wilmas Herkunft, ihre Verbundenheit mit den Ahnen und ihr Handwerk zeigen |
| 00:51–01:10 | Zeitriss und Erscheinung einer Ahnin | Die beiden Welten verbinden und Wilmas Motivation für die Reise begründen |
| 01:10–01:25 | Wilma tritt durch den Riss und erreicht das Mittelalter | Ihre eigene Entscheidung als Wendepunkt der Geschichte inszenieren |
| 01:25–01:30 | Titel: Call of the Vogt – Der Ruf der Ahnen | Spannung in den Beginn des Spiels überleiten |

## Technische Daten

| Eigenschaft | Wert |
| --- | --- |
| Dateiname | Call_of_the_Vogt_Spielintro.mp4 |
| Version | Prototyp 01 |
| Format | MP4, H.264 (High Profile), AAC-Stereo |
| Auflösung und Bildrate | 1280 × 720, 24 Bilder/s (2.160 Bilder) |
| Länge | 1:30 Minuten |
| Dateigröße | 11.337.818 Byte (ca. 10,8 MiB) |
| Sprache | Deutsch, dunkle und ruhige fiktionale Erzählerstimme |
| Ton | Eigens generierte orchestrale Musik, Erzählerstimme und Atmosphäre/Geräusche |
| Bild | Eigens generierte fotorealistische Konzeptgrafiken, Kamerafahrten, Parallaxe, Nebel, Regen, Licht- und Partikeleffekte |

Die Repository-Fassung ist eine stark komprimierte Vorschaufassung für die Projektdokumentation. Auflösung (720p), Bildrate, Schnitt, Dauer und AAC-Audiospur sind unverändert; das ursprüngliche MP4 mit höherer Bildbitrate bleibt die Qualitätsreferenz. Die Vorschaufassung ist nicht als finales Auslieferungsmedium gedacht. Das MP4 wurde technisch vollständig dekodiert und geprüft; die visuelle Stichprobenkontrolle ist erfolgt. Die Sprachverständlichkeit, Aussprache und Audiomischung müssen noch durch Hören überprüft werden. Es handelt sich nicht um vollständig animierte 3D-Charaktere. Die Schauplätze sind künstlerische Interpretationen, keine exakten historischen Rekonstruktionen.

## Nächste Schritte zur finalen Fassung

- [ ] Inhalt und Dramaturgie mit der Story sowie dem spielbaren [Tutorial am Milmesgrund](milmesgrund.md) abgleichen, damit der Riss und Wilmas Ankunft nicht doppelt erzählt werden.
- [ ] Sprecherleistung, Musikmischung, Figurenkonsistenz und regionale Bilddetails mit Testspielern prüfen.
- [ ] Bewegungen der Figuren und Kamerainszenierung für die finale Fassung weiterentwickeln.
- [ ] Untertitel und englische Lokalisierung vorsehen; Nutzungsrechte der finalen Medien für den Verkauf prüfen.
- [x] Native Videowiedergabe und überspringbare Startsequenz implementieren.
- [ ] Start, Wiedergabe mit Ton, Übergang ins Hauptmenü und Fensterwechsel auf den Zielplattformen testen.

Das MP4 bleibt als eigenständige Referenz in der Dokumentation erhalten. Die frühere Laufzeitfassung ist durch Prototyp 02 ersetzt; das ursprüngliche MP4 bleibt erhalten. Ein fertiger Werbetrailer für den Store und das veröffentlichungsreife Intro bleiben getrennte Aufgaben der [Release-Planung](../release-1.0.md).

## Dreistufiger Splash Screen

1. **FuhGameEngine (6,5 s):** Ein kleiner Ninja erscheint, schwingt zwei Schwerter mit goldenen Bewegungsspuren und verschwindet. Die Schwerter kreuzen sich exakt entlang der Klingen des bereitgestellten Logos. Das unveränderte PNG wird eingeblendet, gefolgt von Engine-Name, Urheber und Lizenz.
2. **Technologie (8 s):** Engine, Grafik, GL-Core, Bullet, miniaudio, stb_vorbis, PL_MPEG und Comic Relief mit Lizenzangaben; optionale Bibliotheken werden gemäß Build-Konfiguration angezeigt. Auch die Geodaten werden gewürdigt. Vollständige Texte siehe [CREDITS.md](../../CREDITS.md).
3. **Trailer (90 s):** Vollbild innerhalb des Splash-Fensters; Seitenverhältnis bleibt erhalten, deutsche Originaltonspur über die vorhandene Audio-Engine. Danach startet der normale Player mit Hauptmenü.

Leertaste, Enter und Escape überspringen jeweils den aktuellen Abschnitt; Schließen beendet den Start. Fehlende Trailer-Dateien führen nicht zum Abbruch des Spiels. Wenn Audio nicht verfügbar ist, wird der Film stumm abgespielt.

### Technische Integration

- `startup/sequence.hpp`: separat testbarer Zustandsautomat und Animation mit fester virtueller 1280×720-Leinwand.
- `startup/splash.cpp`: bestehende FuhGLCore-Fenster und FuhGlGraphics-Batch2D; keine weiteren Grafik- oder Animationsbibliotheken.
- `startup/movie.cpp`: [PL_MPEG](https://github.com/phoboslab/pl_mpeg), MIT, fest gepinnter unveränderter Header. MPEG-1/PS, 1280×720 bei 24 fps. Der Stream liegt byteweise in vier Teilen unter `assets/startup/`. Originalton als Ogg Vorbis, 48 kHz stereo; keine neue Audiobibliothek.
- FFmpeg wird **nur** zur Offline-Konvertierung benötigt: `python tools/make_startup_media.py /pfad/zum/original.mp4`. Keine FFmpeg-DLL, kein externer Player, keine Internetverbindung beim Start.
- Für den Prototyp wird vor dem normalen Player ein eigenes Fenster geöffnet und anschließend vollständig freigegeben. Ein nahtloser Übergang im selben Fenster und die plattformspezifische Release-Abnahme bleiben offen.
- `--no-splash`: direkt zum Spiel; Editor und bekannte automatisierte CLI-Aufrufe überspringen die Sequenz ebenfalls. `--splash-only`: nur Splash. `--splash-preview <ordner>`: fünf reproduzierbare PPM-Bilder.
- Test: `cmake --build build --target startup_test`, danach `ctest --test-dir build -R startup_sequence --output-on-failure`. Testet Zustände, Überspringen, Logo-Position, Seitenverhältnis, fehlende Ressource und vollständiges Dekodieren.
- Bei Auslieferung alle Dateien aus `assets/startup/` und die Lizenztexte mitliefern. Die Hinweise im Splash ersetzen nicht die Lizenztexte. Die MIT-Lizenz gestattet kommerzielle Nutzung des Decoders; die Rechte an den Medien, eigene Engine-Lizenz und sonstige Abhängigkeiten sind separat zu prüfen.
