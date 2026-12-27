#!/usr/bin/env python3
"""Baut die Drachenhöhle unter Syrau: levels/drachenhoehle.json. Kammern, See, Kristalle und Licht erzeugt die Engine aus dem Seed.

Die Plätze stehen von Hand; nach einem anderen Seed neu setzen (Höhe = Höhlenboden) und mit einem Bild prüfen.

    python3 tools/make_drachenhoehle.py
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SEED = 2
# x, Höhe, z, Drehung. Kammer 2 und 3 mit den Resten der Schatzsucher, in der hintersten Halle liegt der Drache auf dem Erz.
PLACES = {"spawn": (-1, -.65, -1, 0), "ankunft": (-1, -.65, -1, 0), "treppe": (-4.4, -.6, -4.6, 222), "kamera": (0, 0, 0, 0),
          "lair-1": (-20.5, -.5, .5, 90), "lair-2": (15.5, -.4, 31, 180), "lair-3": (70, -.55, -13, 270), "schlafplatz": (70, -.2, -13, 280)}


def main():
    objects = [{"id": name, "prefabAsset": "spawn_point" if name == "spawn" else "waypoint", "variantAsset": None,
                "transform": {"translation": [x, y, z], "rotation-degrees": [0, turn, 0], "scale": [1, 1, 1]}} for name, (x, y, z, turn) in PLACES.items()]
    level = {"formatVersion": 2, "id": "drachenhoehle", "mode": "authored", "authored": objects, "generator": None, "overrides": [],
             "world": {"kind": "dungeon", "seed": SEED, "era": "medieval", "gridWidth": 5, "gridDepth": 5, "roomCount": 7, "loops": 1, "largeRoomChance": .4,
                       "cellSize": 9, "doorChance": 0, "furnish": True, "ornate": True, "grandRooms": 2, "cave": 1, "rugged": 1, "water": .45,
                       "crystals": .35, "fungi": .2, "decay": .7, "gloom": .85},
             "logic": {"variables": [], "timers": [], "rules": [{"id": "level-start", "when": {"event": "start"}, "then": [
                 {"do": "message", "text": "Drachenhöhle Syrau (Verlauf erfunden): Warmer Wind weht dir entgegen. Er atmet."}]}]}}
    (ROOT / "levels/drachenhoehle.json").write_text(json.dumps(level, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    path = ROOT / "project.json"
    project = json.loads(path.read_text(encoding="utf-8"))
    if "levels/drachenhoehle.json" not in project["levels"]:
        project["levels"].append("levels/drachenhoehle.json")
    if not any(a["id"] == "hoehlen-schein" for a in project["assets"]):
        at = next(i for i, a in enumerate(project["assets"]) if a["id"] == "gruft-schein")
        project["assets"].insert(at + 1, {"id": "hoehlen-schein", "path": "effects/hoehlen-schein.vfx.json"})
    path.write_text(json.dumps(project, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print("Drachenhöhle gebaut")


if __name__ == "__main__":
    main()
