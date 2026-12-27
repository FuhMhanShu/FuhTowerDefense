# Klänge und Musik

Alles, was im Spiel passiert, ist zu hören. Das Spiel liefert Dateien und Zuordnung, die Engine spielt ab
([Klänge und Musik der Engine](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/audio.md)).

| Wo | Was |
| --- | --- |
| `audio.json` | welcher Klang bei welchem Ereignis, Lautstärke, Reichweite, Mischung |
| `assets/audio/` | 229 kurze Klänge und neun Musikstücke, OGG, zusammen rund 8 MB |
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
| `totentanz` | Nacht in Markneukirchen (`music` in `assets/reise.json`) | schräger Dreher, zwei Geigen, Tuba, Trommel |
| `koenig` | solange der Zombie-König lebt | schneller, mit Chor |
| `gruft` | in der Gruft | Wind, Tropfen, ferne Stimmen, Glocken |
| `sieg`, `niederlage` | Ende | hell in Dur, leise in Moll |

## Klänge

**Geschichte:** Glockenschlag, Fund eines Glockenteils, Umblättern der Chronik, drei Kreuze im Stumpf und Ranken (`bell.ring`, `story.part`, `story.board`, `moss.mark`, `moss.vines`).

Schüsse, Einschläge, Schläge, Schritte, Verletzte und Besiegte erkennt die Engine an den Modellnamen, etwa `shot.frost-shot` oder `struck.palisade`.
Für einen neuen Gegner reicht oft nichts: `death.hexe` fällt auf `death` zurück. Einen eigenen Klang bekommt er mit einem Eintrag in `audio.json`.

Feuer: `fire.light` beim Zünden, `fire.burn` knistert, solange es brennt.

Wut: `rage.full` (Trommeln und Horn), `power.arrows`, `power.roller`, `power.valkyries`; Boni: `bonus.drops`, `bonus.taken`.

Jeder häufige Klang hat zwei bis sechs Varianten und schwankt etwas in Höhe und Lautstärke.

## Stimmen

| Wer | Klänge | Wann |
| --- | --- | --- |
| Zombies | 16 (`zombie-stoehnen`, `zombie-murmeln`): Stöhnen, Gemurmel in Silben, Blubbern, kurzes Grunzen; Läufer, Kriecher, Seuche, Ritter, Koloss eigene | je mehr in der Nähe, desto dichter |
| Totenkapelle | Geige 5, Trommel 3, Tuba 3, Tusch des Kapellmeisters 2, alle in d-Moll wie der `totentanz` | solange sie leben, bis 100 m: Man hört, wo sie sind |
| Dorfleute | 14 je Mann und Frau: Sätze in einer erfundenen Sprache, Fragen, Rufe, ein Lachen, ein Summen | nur am Tag, bis 34 m |
| Gruß | je 3 | wenn Wilma bis auf 4 m herankommt |
| Hunde, Kühe, Schafe | 3 bis 4 | ab und zu, bis 55 m |

**Nähe:** Bis `near` voll, ab `far` still. In der Betriebsart Wilma hört man, was sie hört, beim Bauen das, worauf die Kamera schaut.
Dorfleute gehen in der Dämmerung heim, dann ist es im Ort still.

## Ändern

```sh
python3 tools/make_audio.py            # alles neu, rund drei Minuten; braucht numpy, scipy und ffmpeg
python3 tools/make_audio.py schwert    # nur die Klänge mit diesem Namen
```

- **Leiser oder lauter:** `gain` in `audio.json`, ganze Gruppen unter `buses`.
- **Eigene Aufnahme:** Datei gleichen Namens nach `assets/audio/` legen, Herkunft und Lizenz in [CREDITS.md](../../CREDITS.md) eintragen und den Klang aus `tools/audio/` entfernen.
- **Anhören ohne Spielen:** `build/fuh_tower_defense . --quality standard --pick key:n --ticks 6500 --audio nacht.wav`

## Grenzen

Die Klänge sind berechnet, nicht aufgenommen. Für Stimmen (Stöhnen, Kriegsruf) sind Aufnahmen später der größte Gewinn. Es gibt noch keine gesprochenen Texte. Am Milmesgrund sind noch keine Leute unterwegs.

## Klangbild

`tools/make_audio.py` schickt jeden Klang durch `brighten` (`tools/audio/synth.py`): weniger Mulm im Bass, dazu Obertöne aus dem Klang selbst und
Rauschen, das seinem Verlauf folgt. Ziel ist ein Anteil über 2 kHz je Art: Stimmen 11 %, Melodien 10 %, Wuchtiges 13 %, Holz, Stein und Eisen
20 %, Musik 7,5 %. Vorher waren es oft unter 2 %, das klang wie hinter einer Wand. `as_loud` hält die Lautheit gleich.
