# Entwickler-Doku

## Heutiger Stand

`main.cpp` startet nur `./fuhgame_player` als externen Prozess und enthält keine Spiellogik.
Geplant ist ein natives Modul ([ADR-003](adr/003-natives-modul.md)).

## Natives Modul

API und Beispiel stehen in der Engine, hier wird nichts dupliziert:

- [Externe native Gameplay-Module](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/native-modules.md)
- Grafischer Host: `FuhGameEngine::fuhgame_hosts`, `fuhgame::host::runPlayer`

Einschränkung laut Engine-Doku: Speichern/Laden und Export gehen mit Modulen noch nicht.

## Wohin gehört Code?

| Spiel-Repo | Engine-Repo |
| --- | --- |
| Wellen, Türme, Kosten, Level, Balancing, Assets | Wiederverwendbare Mechaniken (TD-02 ff.) |

## Build

```sh
# im Engine-Repo
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
cmake --install build --prefix "$PWD/build/sdk"

# im Spiel-Repo
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/pfad/zu/FuhGameEngine/build/sdk
cmake --build build --parallel 4
```

Tests: [Plattform-Tests](tests.md).
