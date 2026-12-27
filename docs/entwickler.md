# Entwickler-Doku

## Bauen und testen

```sh
tools/build.sh                              # Engine im festgepinnten Stand (engine.commit) und Spiel
python3 tests/check_project.py              # ohne Engine
cmake --build build --target models_test towers_test sections_test growth_test journey_test
build/models_test && build/towers_test && build/sections_test && build/growth_test && build/journey_test
```

Weitere Tests: [Tests](tests.md).

## Aufbau

`main.cpp` ist der eigene Host. Er startet Player oder Editor der Engine mit dem Modul `native.tower-defense`. Die Spiellogik besteht aus kleinen
Systemen, je Thema eine Datei:

| Thema | Dateien |
| --- | --- |
| Zahlen | `balance.json`, geladen und geprüft in `balance.hpp` |
| Heldin und Aspekte | `held.hpp`, `wilma.hpp`, `heromodel.hpp`, `aspects.hpp`, `gear.hpp`, `growth.hpp` |
| Gräber und Höhlen | `lairs.hpp` |
| Reise, Hilferufe und Reisekarte | `assets/reise.json`, `journey.hpp`, `journeymap.hpp` |
| Gruft, Levelwechsel, Spielstand | `crypt.hpp`, `state.hpp`, `kept.hpp` |
| Tag, Wetter, Wellen | `daycycle.hpp`, `sky.hpp`, `waves.hpp`, `enemies.hpp` |
| Wut, Superkräfte und Boni | `rage.hpp`, `powers.hpp`, `powermodels.hpp` |
| Türme, Baupläne und Skills | `slots.hpp`, `towers.hpp`, `plans.hpp`, `skills.hpp`, `skillkinds.hpp` |
| Freies Platzieren und Feuer | `placing.hpp`, `fire.hpp` |
| Mauern, Fallen, Kisten | `walls.hpp`, `sections.hpp`, `traps.hpp`, `trapkinds.hpp`, `loot.hpp` |
| Figuren und Belagerung | `zombie.hpp`, `undead.hpp`, `horde.hpp`, `folk.hpp`, `siege.hpp`, `band.hpp` |
| Bauten und Landschaft | `tower.hpp`, `weapons.hpp`, `barriers.hpp`, `trapmodels.hpp`, `props.hpp`, `farm.hpp`, `osterburg.hpp`, `elsterberg.hpp`, `musikstadt.hpp`, `siedlung.hpp`, `vorstadt.hpp` |
| Einstieg | `tutorial.hpp` |
| Anzeige | `hud.hpp`, `hudart.hpp`, `comicfont.hpp` |
| Ladebildschirm | `loading.hpp`, Texte und Tipps in `assets/laden.json`, Bilder aus `tools/make_loading_pictures.py` |
| Klänge | `audio.json`, `audio.hpp` |
| Werkzeug für Modelle | `kit.hpp`, `lighten.hpp`, `materials.hpp`, Liste aller Modelle in `models.hpp` |

**Wohin gehört Code?** Spielregeln, Level, Zahlen und Modelle ins Spiel, Wiederverwendbares in die
[Engine](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/entwickler.md). Der Export als fertiges Paket geht mit nativen Modulen noch nicht (GE-09).

## Weitere Entwicklung

Die Reise mit fünf Nächten je Ort ist vorhanden. Der [Endlosmodus](concepts/endlosmodus.md) ist noch nicht implementiert: Er soll die vorhandenen Kampfmechaniken wiederverwenden, Wellen über getrennte Anbieter nach dem Strategy-Muster auswählen und Spielstände samt Rekorden von der Kampagne trennen. Die Abnahmekriterien stehen in der [Release-Checkliste](release-1.0.md).

## Szene ohne Maus nachstellen

```sh
build/fuh_tower_defense . --level adorf --pick chest-1,tower-slot-1,tower-slot-1,key:n,wait:3000 --screenshot bild.ppm
```

`--pick` klickt der Reihe nach: Orte aus dem Level, `key:n` drückt eine Taste, `hud:ID` einen Knopf der Anzeige (IDs in `hud.hpp`), `wait:60` wartet eine Sekunde, `look:ID:METER` und
`view:NEIGUNG/DREHUNG/WINKEL` richten die Kamera. `--no-hud` lässt die Anzeige weg. `go:X/Z` schickt Wilma dorthin, `go:foe` gegen den nächsten Gegner, `until:TEXT:TICKS` wartet, bis die Anzeige den Text zeigt (`_` = Leerzeichen).
Ohne Bildschirm hilft `FUHGL_BACKEND=surfaceless`.

## Bilder der Doku

```sh
python3 tools/make_images.py            # alle Bilder neu
python3 tools/make_images.py kampf      # nur Bilder, deren Name so beginnt
```

Was gezeigt wird, steht in `tools/image_list.py`. Alle Bilder kommen aus dem echten Spiel. Porträts entstehen auf einer leeren Wiese, die das
Werkzeug in einem temporären Ordner anlegt. Ausnahme: `images/vision/` (Konzeptbilder).

**Konzeptgrafiken** zu Wilma, Dungeons und Reisekarte: `cmake --build build --target fuh_konzept`, dann `python3 tools/make_konzept_held.py`. Entwürfe
wie der Drache stehen in `tools/konzept_modelle.hpp` und sind nicht im Spiel.

## Nach einer Änderung

- Zahlen geändert: `python3 tools/handbuch_zahlen.py` ausführen.
- Doku geändert: `python3 tests/check_docs.py` ausführen (Verweise, Bilder und generierte Tabellen).
- Aussehen geändert: betroffene Bilder neu rendern.
- Neue Engine: `engine.commit` anheben, eigener PR.
