#!/bin/sh
# Holt die Engine im festgepinnten Stand (engine.commit) und baut Player und Editor.
# Aufruf: tools/build_engine.sh [Zielordner] [weitere CMake-Optionen]
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
dir=${1:-"$root/../FuhGameEngine"}
[ $# -gt 0 ] && shift
[ -d "$dir/.git" ] || git clone https://github.com/FuhMhanShu/FuhGameEngine.git "$dir"
git -C "$dir" fetch -q origin
git -C "$dir" checkout -q "$(cat "$root/engine.commit")"
cmake -S "$dir" -B "$dir/build" -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build "$dir/build" --parallel 4 --target ${TARGETS:-fuhgame_player fuhgame_editor}
