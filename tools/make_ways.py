#!/usr/bin/env python3
"""Baut die kleinen Dungeons am Weg (assets/reise.json, `ways`): levels/<name>.json und die Liste in project.json.

Räume, Möbel und Licht erzeugt die Engine aus dem Seed. Die Plätze stehen von Hand in freien Ecken der Räume;
nach einem anderen Seed mit einem Bild prüfen: --level NAME --pick look:lair-1:14.

    python3 tools/make_ways.py
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# Seed, Epoche, Ankunft, Treppe, zwei Kammern und der Hüter: x, z, Drehung
WAYS = {
    "raubritterkeller": ("Raubritterkeller (erfunden): Hier lagert noch Beute.", 24, "medieval", (-1.95, -1.95), (.8, 1.6),
                         ((-1.7, -10.4, 0), (-8.95, -9.6, 0), (-9.0, 9.6, 180))),
    "versunkene-kapelle": ("Versunkene Kapelle (erfunden): Unten brennt noch Licht.", 28, "antique", (-1.95, -1.95), (.8, 1.6),
                           ((-9.6, -1.7, 90), (1.2, -9.6, 0), (-9.2, -9.4, 0))),
    "alter-stollen": ("Alter Stollen (erfunden): Es riecht nach Erz und Moder.", 23, "medieval", (-.45, -1.45), (.8, 1.6),
                      ((-1.7, -10.4, 0), (-9.4, -1.7, 90), (-9.4, 9.0, 90))),
}


def put(name, x, z, turn=0, prefab="waypoint"):
    return {"id": name, "prefabAsset": prefab, "variantAsset": None, "transform": {"translation": [x, 0, z], "rotation-degrees": [0, turn, 0], "scale": [1, 1, 1]}}


def main():
    project = json.loads((ROOT / "project.json").read_text(encoding="utf-8"))
    for name, (text, seed, era, arrive, stairs, places) in WAYS.items():
        objects = [put("spawn", *arrive, prefab="spawn_point"), put("kamera", -4, 0), put("treppe", *stairs), put("ankunft", *arrive),
                   *(put(f"lair-{n + 1}", *place) for n, place in enumerate(places))]
        level = {"formatVersion": 2, "id": name, "mode": "authored", "authored": objects, "generator": None, "overrides": [],
                 "world": {"kind": "dungeon", "seed": seed, "era": era, "gridWidth": 3, "gridDepth": 3, "roomCount": 4, "loops": 0, "largeRoomChance": .3,
                           "cellSize": 9, "doorChance": 0, "furnish": True, "ornate": True},
                 "logic": {"variables": [], "timers": [], "rules": [{"id": "level-start", "when": {"event": "start"}, "then": [{"do": "message", "text": text}]}]}}
        (ROOT / f"levels/{name}.json").write_text(json.dumps(level, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        if f"levels/{name}.json" not in project["levels"]:
            project["levels"].append(f"levels/{name}.json")
    (ROOT / "project.json").write_text(json.dumps(project, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(len(WAYS), "Dungeons am Weg")


if __name__ == "__main__":
    main()
