# Klänge und Musik

Alles, was im Spiel passiert, ist zu hören. Das Spiel liefert Dateien und Zuordnung, die Engine spielt ab
([Klänge und Musik der Engine](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/audio.md)).

| Wo | Was |
| --- | --- |
| `audio.json` | welcher Klang bei welchem Ereignis, Lautstärke, Reichweite, Mischung |
| `assets/audio/` | 110 kurze Klänge und acht Musikstücke, OGG, zusammen rund 6 MB |
| `audio.hpp` | meldet, was nur das Spiel weiß: Kiste, Tor, Stufe, Fund, Horn, König, Musikwechsel |
| `tools/make_audio.py`, `tools/audio/` | erzeugt alle Dateien |

## Musik

Alle Stücke sind eigene Kompositionen über dasselbe Motiv (d f g a), damit sie zusammengehören.

| Stück | Wann | Charakter |
| --- | --- | --- |
| `thema` | Startbildschirm | Laute, Horn, Chor |
| `tag` | Tag | Dreivierteltakt, Laute, Blockflöte, leichte Trommel |
| `daemmerung` | Dämmerung | Bordun, Herzschlag, Streicher |
| `nacht` | Nacht | treibende Bässe, Kriegstrommeln, Horn |
| `koenig` | solange der Zombie-König lebt | schneller, mit Chor |
| `gruft` | in der Gruft | Wind, Tropfen, ferne Stimmen, Glocken |
| `sieg`, `niederlage` | Ende | hell in Dur, leise in Moll |

## Klänge

Schüsse, Einschläge, Schläge, Schritte, Verletzte und Besiegte erkennt die Engine an den Modellnamen, etwa `shot.frost-shot` oder `struck.palisade`.
Für einen neuen Gegner reicht oft nichts: `death.hexe` fällt auf `death` zurück. Einen eigenen Klang bekommt er mit einem Eintrag in `audio.json`.

Jeder häufige Klang hat zwei bis sechs Varianten und schwankt etwas in Höhe und Lautstärke.

## Ändern

```sh
python3 tools/make_audio.py            # alles neu, rund drei Minuten; braucht numpy, scipy und ffmpeg
python3 tools/make_audio.py schwert    # nur die Klänge mit diesem Namen
```

- **Leiser oder lauter:** `gain` in `audio.json`, ganze Gruppen unter `buses`.
- **Eigene Aufnahme:** Datei gleichen Namens nach `assets/audio/` legen, Herkunft und Lizenz in [CREDITS.md](../../CREDITS.md) eintragen und den Klang aus `tools/audio/` entfernen.
- **Anhören ohne Spielen:** `build/fuh_tower_defense . --quality standard --pick key:n --ticks 6500 --audio nacht.wav`

## Grenzen

Die Klänge sind berechnet, nicht aufgenommen. Für Stimmen (Stöhnen, Kriegsruf) sind Aufnahmen später der größte Gewinn. Es gibt noch keine gesprochenen Texte und keinen eigenen Klang für Vieh und Dorfbewohner.
