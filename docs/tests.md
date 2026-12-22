# Plattform-Tests – FuhTowerDefense

## Heute automatisiert (`.github/workflows/ci.yml`)

- JSON-Dateien sind gültig
- Linux x64: Player lädt Adorf, Welt 800 × 800 (GL 3.1, surfaceless)
- Doku-Dateien sind vorhanden

Spiellogik, Pi 5 und andere Plattformen werden noch nicht getestet.

## Zielplattformen

| Plattform | Tier | Grafik | Status | Testanleitung |
| --- | --- | --- | --- | --- |
| Raspberry Pi 5 | L | GL/GLES 3.1 | Ziel, ungetestet | `tests/pi5_smoke.sh` |
| Linux x64 | M/H | GL 3.3+ | CI-Smoke | `tests/desktop_smoke.sh` |
| Linux ARM64, macOS, Windows | L–H | GL 3.1+ | geplant | – |
| Browser (WebGL 2) | L/M | WASM | geplant (Engine W2) | `tests/web_smoke.sh` |

## Manuell (Pi 5)

```sh
FUHGL_BACKEND=surfaceless ./fuhgame_player ../FuhTowerDefense --once --screenshot pi5.ppm
```

Ein Einzelbild belegt keine FPS. Messungen folgen mit TD-08.
