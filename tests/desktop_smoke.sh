# Desktop Smoke-Test (Linux x64)

```sh
#!/bin/sh
./fuhgame_player ../FuhTowerDefense --once --screenshot desktop-test.ppm
echo "Exit code: $?"
# Prüfen: Level lädt, Welt wird gebaut, Screenshot nicht leer
```
