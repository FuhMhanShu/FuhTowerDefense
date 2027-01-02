# Zwischenszenen

Kurze Filme aus der laufenden Spielwelt. Das Format, der Editor und alle Möglichkeiten stehen in der Engine: [Cinematics](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/cinematics.md). Hier steht nur, was dieses Spiel daraus macht.

![Ankunft in Adorf: Flug über die Dächer mit Ortsangabe](../images/szene-adorf.jpg)

| Szene | Wann | Inhalt |
| --- | --- | --- |
| `szene-milmesgrund` | Beginn des Tutorials | Flug über den Milmesgrund zu Wilma, Titel „Plauen, Am Milmesgrund / heute“, 11 s |
| `szene-adorf` | Beginn von Adorf | Flug über Burg und Dächer zu Wilma, Titel „Adorf im Vogtland / im Jahr 1354“, 11 s. Danach beginnt das Gespräch mit Marga. |
| `szene-vorspann` | nur im Pausemenü | der [Film vom Programmstart](spielintro.md), nachdem er einmal lief |

- **Einmal:** Jede kommt je Spieler nur einmal von selbst. Danach: Pausemenü → „Szenen“. Im Endlosmodus kommen keine.
- **Überspringen:** zweimal Leertaste oder Klick, oder im Pausemenü (Escape).
- **Keine Vorwegnahme:** Die Szenen zeigen nur, was Wilma zu diesem Zeitpunkt selbst sieht ([Story](story.md)).

## Ändern

Die Szenen schreibt `tools/make_scenes.py` nach `assets/szenen/`. Kameras hängen an Platzierungen des Levels (`held`, `burg`, `riss`), nicht an festen Koordinaten. Die Texte stehen in `texts/*/spiel.json` unter `scene.`.
Wer im Editor arbeitet (Reiter „Szenen“), trägt die Werte danach im Skript nach; `make_scenes.py --check` prüft das in der CI.

Wann eine Szene kommt, steht in `cinema.hpp`. Testläufe ohne Fenster spielen ohne Szenen, weil sie die Zeit anhalten. Zum Ansehen und Prüfen:

```bash
VOGT_SZENEN=1 build/fuh_tower_defense . --level adorf --once --ticks 1 --pick wait:250 --screenshot bild.ppm
VOGT_SZENEN=szene-vorspann build/fuh_tower_defense .
```

## Vorspann

Der Film bleibt, wie er ist. `cinema.hpp` meldet den vorhandenen Decoder PL_MPEG über `NativeModule::media` als Bildquelle an; es kommt weder ein Codec noch eine Bibliothek dazu. Der Ton führt, das Bild folgt.

## Rechte

Nicht prüfpflichtig: neue Inhalte mit eigenen Modellen, eigenen Texten und dem schon enthaltenen Film. Zum Verfahren der Tiefenunschärfe steht die vorläufige Vorprüfung samt offenen Punkten in der Engine.
