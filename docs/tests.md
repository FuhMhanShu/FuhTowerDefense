# Plattform-Tests – FuhTowerDefense

## Heute automatisiert (`.github/workflows/ci.yml`)

- Projekt, Level und Prefabs passen zusammen (`tests/check_project.py`)
- Geodaten haben Quellenangaben, auch im Spiel (`tests/check_project.py`)
- Geodaten-Download gegen einen lokalen Testserver (`tests/test_fetch_geo.py`)
- Linux x64: Player lädt Adorf, Zombie hat begehbares Gelände (GL 3.1, surfaceless)

- Hohe und Standard-Qualität rendern, Zeitmessung läuft (llvmpipe, keine echten FPS-Werte)

- Ganze Partien: Wellen, Mauern, Türme, Fallen, Skills, drei Taktiken bis zum Sieg, eine bis zur Niederlage
- Level Osterburg und Elsterberg: Nacht ohne Türme, Rollstein, eine Taktik bis zum Sieg
- Spielwerte (`tests/towers_test.cpp`, `tests/sections_test.cpp`)

Pi 5 und andere Plattformen werden noch nicht getestet.

## Zielplattformen

| Plattform | Tier | Grafik | Status | Testanleitung |
| --- | --- | --- | --- | --- |
| Raspberry Pi 5 | L | GL/GLES 3.1 | Ziel, ungetestet | siehe unten |
| Linux x64 | M/H | GL 3.3+ | CI-Smoke | CI |
| Linux ARM64, macOS, Windows | L–H | GL 3.1+ | geplant | – |
| Browser (WebGL 2) | L/M | WASM | geplant (Engine W2) | – |

## Manuell (Pi 5)

```sh
FUHGL_BACKEND=surfaceless build/fuh_tower_defense . --benchmark 100 --screenshot pi5.ppm
```

Ein Einzelbild belegt keine FPS. Messungen folgen mit TD-08.
