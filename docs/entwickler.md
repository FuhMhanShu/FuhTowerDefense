# Entwickler-Doku

## Heutiger Stand

`main.cpp` ist der eigene Host mit dem Modul `native.tower-defense` (noch ohne Spiellogik).
Der Engine-Stand steht in `engine.commit`; ein Update ist ein eigener PR. Der Standard-Player
der Engine lehnt das Projekt ab. Speichern, Laden und Export gehen mit Modulen noch nicht.

## Detailstufen (LOD)

Fernes Gelände zeichnet die Engine automatisch gröber, das Spiel braucht dafür keinen Code.
`--object-lod 2` oder `3` vereinfacht auch Gebäude und Pflanzen (experimentell: Löcher in
Dächern, mehr Ladezeit und Speicher). Für eigene Meshes gibt es `makeLodMesh`. Einzelheiten:
[LOD in der Engine](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/lod.md).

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

## Türme bauen (M1.5, M1.6)

Erster Klick wählt einen Bauplatz, zweiter Klick baut (100 Gold). Ein Turm: 14 m Reichweite,
1 Schaden je Sekunde. Zombies haben 6 Leben, jeder besiegte bringt 10 Gold.

## Looten (M1.7)

Am Tag gibt ein Klick auf eine Kiste 30 Gold. Mit jedem neuen Tag sind die Kisten wieder voll (`loot.hpp`, Inhalt in `balance.json`).

## Tag und Nacht (M1.8)

90 s Tag, 10 s Dämmerung, dann Nacht bis die Welle vorbei ist (`daycycle.hpp`). Taste N
startet die Dämmerung sofort. Welle n hat 8 + 4·(n−1) Gegner, alle 3 s einer; Mischung und Abstand stehen in
[`balance.json`](concepts/balance.md).

## Sieg und Niederlage (M1.9)

Nach drei überstandenen Nächten gewinnt Adorf, bei 0 Leben ist es gefallen (Regeln in
`game.json`). Die CI spielt beide Ausgänge durch.
