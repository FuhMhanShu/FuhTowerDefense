# Entwickler-Doku

## Heutiger Stand

`main.cpp` ist der eigene Host mit dem Modul `native.tower-defense` (noch ohne Spiellogik).
Der Engine-Stand steht in `engine.commit`; ein Update ist ein eigener PR. Der Standard-Player
der Engine lehnt das Projekt ab. Speichern, Laden und Export gehen mit Modulen noch nicht.

## Natives Modul

API und Beispiel stehen in der Engine, hier wird nichts dupliziert:

- [Externe native Gameplay-Module](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/native-modules.md)
- Grafischer Host: `FuhGameEngine::fuhgame_hosts`, `fuhgame::host::runPlayer`

Einschränkung laut Engine-Doku: Speichern/Laden und Export gehen mit Modulen noch nicht.

## Wohin gehört Code?

| Spiel-Repo | Engine-Repo |
| --- | --- |
| Wellen, Türme, Kosten, Level, Balancing, Assets | Wiederverwendbare Mechaniken (TD-02 ff.) |

## Build und Test

```sh
python3 tests/check_project.py   # ohne Engine
tools/build.sh                   # Spiel samt Engine
```

Weitere Tests: [Plattform-Tests](tests.md).

## Testwelle (M1.2, M1.4)

Alle 4 s erscheint ein Zombie am Zombie-Spawn und läuft über die Wegpunkte zur Basis
(`waves.hpp`). Jede Ankunft entfernt ihn und kostet ein Leben; bei 0 ist das Spiel
verloren. Die CI simuliert mit `--ticks 4500` und prüft, dass Leben sinken.

## Kamera und Bauplätze (M1.3)

WASD verschiebt die Kamera, Q/E dreht, Mausrad zoomt, Linksklick wählt einen Bauplatz
(`slots.hpp`). Tab wechselt zur Spielfigur und zurück.

## Turm (M1.5)

Ein Startturm auf Bauplatz 2 (Reichweite 14 m, 1 Schaden je Sekunde). Zombies haben 6 Leben;
ein Teil kommt noch durch.
