# Pi 5 Smoke-Test

Testet das Spiel auf Raspberry Pi 5 (Tier L, GL 3.1).

```sh
#!/bin/sh
FUHGL_BACKEND=surfaceless ./fuhgame_player ../FuhTowerDefense --once --screenshot pi5-test.ppm
echo "Exit code: $?"
# Prüfen: Screenshot nicht leer, 30 FPS, GL 3.1
```
