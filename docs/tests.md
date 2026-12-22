# Plattform-Tests – FuhTowerDefense

Das Spiel muss auf verschiedenen Plattformen laufen und getestet werden.

## Zielplattformen

| Plattform | Tier | Grafik | Status | Test |
| --- | --- | --- | --- | --- |
| **Raspberry Pi 5** | L (Low) | GL 3.1 / GLES 3.1 (V3D) | 🎯 Referenz | `tests/pi5_smoke.sh` |
| **Linux x64 Desktop** | M/H | GL 3.3+ | ✅ CI | `tests/desktop_smoke.sh` |
| **Linux ARM64** | L/M | GL 3.1+ | geplant | `tests/arm64_smoke.sh` |
| **macOS** | M/H | GL 3.3/4.1 | geplant | `tests/macos_smoke.sh` |
| **Windows** | M/H | GL 3.3+ | geplant | `tests/windows_smoke.sh` |
| **Browser (WebGL 2)** | L/M | WebGL 2 via WASM | geplant (W2) | `tests/web_smoke.sh` |

## Automatisierte Smoke-Tests

Jede Plattform führt den gleichen Headless-Test aus:

```sh
./fuhgame_player <projekt> --once --screenshot test.ppm
```

Der Test prüft:
1. Projekt lädt ohne Fehler
2. Level-Welt wird gebaut (800×800 Einheiten)
3. Ein Frame wird gerendert (Screenshot nicht leer)
4. Game-Logik läuft (Variablen gesetzt, Regeln feuern)

## Pi 5 Test (Tier L)

```sh
# Auf dem Pi 5:
FUHGL_BACKEND=surfaceless ./fuhgame_player ../FuhTowerDefense --once --screenshot pi5.ppm
# Prüfen: 30 FPS, < 500 MB RAM, GL 3.1 erkannt
```

## Manuelle Tests

- [ ] Spiel startet auf Pi 5 mit 30 FPS
- [ ] Zombies laufen dem Pfad entlang
- [ ] Türme schießen auf Zombies
- [ ] Tag-Nacht-Wechsel sichtbar
- [ ] Comic-Look aktiv
- [ ] Speichern/Laden funktioniert
- [ ] Keine Abstürze bei Wellen 1-10

## CI (GitHub Actions)

```yaml
# .github/workflows/test.yml
- Desktop x64: build + smoke test
- ARM64: Cross-Compile + QEMU smoke test
- Pi 5: self-hosted runner (optional)
```
