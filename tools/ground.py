#!/usr/bin/env python3
"""Ebene Standplätze: schreibt world.landscape.pads und settle, damit nichts schief im Hang versinkt.

    python3 tools/ground.py [LEVEL …]     ohne Angabe: alle Level mit Gelände

Die Engine ebnet beim Laden den Boden unter jedem Platz und lässt ihn am Rand auslaufen (docs/concepts/levels.md der Engine).
Nach dem Verschieben von Bauplätzen, Mauern oder Höfen noch einmal aufrufen; die Level-Generatoren tun es selbst.
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# Halbe Breite dessen, was dort steht, in Metern (Name der Platzierung ohne Nummer).
PLACES = {"tower-slot": 3.4, "wall": 3.5, "ditch": 3.5, "boulder": 2.2, "beam": 2.8, "barrel": 1, "chest": 1, "lair": 3, "lair-rock": 4.2,
          "gruft": 3.4, "burg": 3.4, "base": 3.6, "zombie-spawn": 3.4, "fackel": 1}
SCENERY = {"farmhouse": 6.5, "barn": 7, "stable": 5.5, "windmill": 3, "haystack": 2, "garden": 4}
# Am Milmesgrund folgen Straße, Einfahrten und Häuser schon dem vermessenen Gelände: nur eben machen, was daneben steht.
ONLY = {"milmesgrund": ("tower-slot", "wall-1", "wall-4", "chest")}
SETTLE = {"milmesgrund": .4}  # die Pfeile des Tutorials schweben über dem Boden


def base(name):
    return name.rstrip("0123456789").rstrip("-")


def level_ground(level):
    landscape = level["world"]["landscape"]
    only = ONLY.get(level["id"])
    pads = []
    for o in level["authored"]:
        radius = PLACES.get(base(o["id"]))
        if radius and (not only or o["id"].startswith(only)):
            x, _, z = o["transform"]["translation"]
            pads.append({"x": x, "z": z, "radius": radius})
    if not only:
        pads += [{"x": s["x"], "z": s["z"], "radius": SCENERY[base(s["model"])]} for s in landscape.get("scenery", []) if base(s["model"]) in SCENERY]
    landscape["settle"] = SETTLE.get(level["id"], 2)
    landscape["pads"] = pads
    print(f"{level['id']}: {len(pads)} ebene Plätze")


if __name__ == "__main__":
    for name in sys.argv[1:] or [f.stem for f in sorted((ROOT / "levels").glob("*.json"))]:
        file = ROOT / f"levels/{name}.json"
        data = json.loads(file.read_text(encoding="utf-8"))
        if data["world"]["kind"] == "geo":
            level_ground(data)
            file.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
