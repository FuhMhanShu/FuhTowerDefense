# Spielintro – Prototyp 02: Der Ruf der Ahnen

> **Status: zweiter audiovisueller Startsequenz-Prototyp**, 28.12.2026. Comic-Abenteuer statt düsterem Historienfilm. Kein finaler Store-Trailer, keine Aufzeichnung des Gameplays.

**[Neues Spielintro (MP4)](../media/trailers/Call_of_the_Vogt_Spielintro_02.mp4)** · [Archiv: Prototyp 01](spielintro-prototyp-01.md)

## Regie und Figuren

Der neue Film orientiert sich an [Stilblatt](stil.md), [Wilmas Aussehen](held.md#aussehen) und der [Story](story.md). Er zeigt eine hochwertige stilisierte 3D-Ästhetik mit warmen Farben und ausdrucksstarken Gesichtern, nicht fotorealistischen Horror. Wilma (19) trägt kupferrote Zöpfe, geflügelten Reif, rot-goldenen Umhang, blaue Wangenzeichen, Hammer, Bandmaß und moderne Armbanduhr. Ihre Begeisterung für Belagerungsmaschinen wirkt sowohl in Plauen 2026 als auch im Jahr 1354 ungewöhnlich. Die Figuren bleiben sympathisch; der Witz geht nicht auf Kosten der bedrohten Menschen.

Die bestehende deutsche Erzählerstimme wird mit wärmerer, verschmitzter Regie neu aufgenommen. Gezupfte Streicher, Holzbläser, Laute und ein abenteuerlicher Orchestersatz ersetzen die düstere Musik. Die Ahnenerscheinung bleibt ein emotionaler Wendepunkt; Identität des Königs, göttlicher Funke und Zeitreiseschleife werden nicht enthüllt.

## Szenen und Ton

| Zeit | Bild und Regie |
| --- | --- |
| 00:00–00:13 | Plauen 2026: Wilma baut ein Katapult in ihrem Garten. |
| 00:13–00:31 | Überdimensionierter Bogenschützenturm und ein verdutzter Nachbar; Wilmas handwerklicher Eifer wird zum Running Gag. |
| 00:31–00:42 | Der Riss öffnet sich; eine Ahnin erscheint. Wilma folgt freiwillig. |
| 00:42–00:56 | Adorf im Jahr 1354: skeptische Blicke auf ihre ungewöhnliche Ausrüstung und Baupläne. |
| 00:56–01:07 | Wilma organisiert die Verteidigung: Türme, Palisaden und Katapult. |
| 01:07–01:20 | Untote rücken nachts an; die Abenteuerspannung steigt. |
| 01:20–01:30 | Wilma blickt entschlossen über das Vogtland; Titel. |

Der Film ist ein Motion-Comic aus sieben eigens erzeugten, hochwertigen stilisierten Konzeptgrafiken, 13 Kameraschnitten und einem neu komponierten und gemischten Ton. Figuren sind nicht vollständig geriggte und animierte 3D-Modelle. Die Schauplätze sind künstlerische Interpretationen.

## Wiedergabe

- 90 Sekunden, 1280 × 720, 24 Bilder/s, H.264 / AAC im MP4 mit optionaler deutscher Untertitelspur (Skriptfassung).
- Native Laufzeitfassung in `assets/startup/` (MPEG-1 und Ogg Vorbis). Die vorhandenen ersten beiden Splash-Screens bleiben unverändert.
- Derselbe MIT-Decoder PL_MPEG und die vorhandene Audio-Engine; keine neuen Laufzeitbibliotheken.
- Leertaste, Enter und Escape überspringen den aktuellen Abschnitt.
- Wer ihn beim Start gesehen hat, findet ihn im Pausemenü unter **Szenen** wieder: `scenes/vorspann.cinematic.json`, Bild und Ton aus `assets/startup/`. `cinema.hpp` meldet den Decoder dafür über `NativeModule::media` an. Zum Prüfen: `VOGT_SZENE=vorspann`.
- Offline-Konvertierung über `python tools/make_startup_media.py <master.mp4>`.

## Technische Integration und Abnahme


- `startup/sequence.hpp`: separat testbarer Zustandsautomat und Animation mit fester virtueller 1280×720-Leinwand.
- `startup/splash.cpp`: bestehende FuhGLCore-Fenster und FuhGlGraphics-Batch2D; keine weiteren Grafik- oder Animationsbibliotheken.
- `startup/movie.cpp`: [PL_MPEG](https://github.com/phoboslab/pl_mpeg), MIT, fest gepinnter unveränderter Header. MPEG-1/PS, 1280×720 bei 24 fps. Der Stream liegt byteweise in mehreren Teilen unter `assets/startup/`. Neue deutsche Tonspur als Ogg Vorbis, 48 kHz stereo; keine neue Audiobibliothek.
- FFmpeg wird **nur** zur Offline-Konvertierung benötigt: `python tools/make_startup_media.py /pfad/zum/original.mp4`. Keine FFmpeg-DLL, kein externer Player, keine Internetverbindung beim Start.
- Für den Prototyp wird vor dem normalen Player ein eigenes Fenster geöffnet und anschließend vollständig freigegeben. Ein nahtloser Übergang im selben Fenster und die plattformspezifische Release-Abnahme bleiben offen.
- `--no-splash`: direkt zum Spiel; Editor und bekannte automatisierte CLI-Aufrufe überspringen die Sequenz ebenfalls. `--splash-only`: nur Splash. `--splash-preview <ordner>`: fünf reproduzierbare PPM-Bilder.
- Test: `cmake --build build --target startup_test`, danach `ctest --test-dir build -R startup_sequence --output-on-failure`. Testet Zustände, Überspringen, Logo-Position, Seitenverhältnis, fehlende Ressource und vollständiges Dekodieren.
- Bei Auslieferung alle Dateien aus `assets/startup/` und die Lizenztexte mitliefern. Die Hinweise im Splash ersetzen nicht die Lizenztexte. Die MIT-Lizenz gestattet kommerzielle Nutzung des Decoders; die Rechte an den Medien, eigene Engine-Lizenz und sonstige Abhängigkeiten sind separat zu prüfen.

### Noch offen
- Figurenanimation, detaillierte Kamerainszenierung und Abgleich mit dem spielbaren Tutorial.
- Hörabnahme der Sprecherleistung und Mischung auf Zielgeräten, vollständiger Windows-Test.
- Untertitel in der nativen Wiedergabe und weitere Lokalisierung, abschließende Rechteprüfung für den Verkauf.
