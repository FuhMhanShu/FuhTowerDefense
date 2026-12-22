# Entwickler-Doku

## Heutiger Stand

Das Repo enthält nur Projektdaten, noch keinen C++-Code. Die Spiellogik kommt in M1 als
natives Modul ([ADR-003](adr/003-natives-modul.md)). Der Engine-Stand steht in
`engine.commit`; ein Update ist ein eigener PR.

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
tools/build_engine.sh            # Player und Editor
```

Weitere Tests: [Plattform-Tests](tests.md).
