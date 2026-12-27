#!/bin/sh
# Holt die Engine im festgepinnten Stand (engine.commit) und baut das Spiel.
# Aufruf: tools/build.sh [weitere CMake-Optionen]
# Engine-Ordner über FUHGAME_ENGINE_DIR, sonst ../FuhGameEngine.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
engine=${FUHGAME_ENGINE_DIR:-"$root/../FuhGameEngine"}
[ -d "$engine/.git" ] || git clone https://github.com/FuhMhanShu/FuhGameEngine.git "$engine"
git -C "$engine" fetch -q origin
git -C "$engine" checkout -q "$(cat "$root/engine.commit")"
# -U: Bibliotheksversionen der Engine nehmen, nicht die alten aus dem CMake-Cache
cmake -S "$root" -B "$root/build" -U '*FUHGL*_GIT_TAG' -DCMAKE_BUILD_TYPE=Release -DFUHGAME_ENGINE_DIR="$engine" "$@"
cmake --build "$root/build" --parallel 4 --target fuh_tower_defense
