#!/bin/sh
# Wilma läuft fern jeder Straße über die Grenze zweier Abschnitte. Früher endete das Spiel dort mit „No walkable spawn“.
# Aufruf: tests/querfeldein.sh ABSCHNITT X Z ZIEL_X ZIEL_Z NACHBAR (Meter im Abschnitt, die Grenze liegt bei 320)
set -eu
FUHGAME_SAVE_DIR=$(mktemp -d); export FUHGAME_SAVE_DIR
timeout 300 build/fuh_tower_defense . --skip-scenes --quality standard --level "$1" --pick wait:30,save,wait:5 2>&1 | grep Saved
python3 - "$2" "$3" <<'P'
import glob, json, os, sys
name = glob.glob(os.environ["FUHGAME_SAVE_DIR"] + "/*/quick.json")[0]
save = json.load(open(name))
save["game"]["modules"]["native.tower-defense"]["hero"].update(x=float(sys.argv[1]), z=float(sys.argv[2]))
json.dump(save, open(name, "w"))
P
timeout 400 build/fuh_tower_defense . --skip-scenes --quality standard --level "$1" --pick "load,wait:20,go:$4/$5,live:12,wait:600" > querfeldein.log 2>&1 || { tail -20 querfeldein.log; exit 1; }
grep "^Travel: $6" querfeldein.log
if grep -E "No walkable|standing there anyway" querfeldein.log; then exit 1; fi
