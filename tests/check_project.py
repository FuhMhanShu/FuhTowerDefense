#!/usr/bin/env python3
"""Prüft ohne Engine, ob Projekt, Level und Prefabs zusammenpassen."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
load = lambda p: json.loads((root / p).read_text(encoding="utf-8"))

project = load("project.json")
assets = {a["id"]: a["path"] for a in project["assets"]}
assert len(assets) == len(project["assets"]), "Asset-IDs doppelt"
for i, p in assets.items():
    assert (root / p).is_file(), f"Asset {i} fehlt: {p}"
    if p.startswith("prefabs/"):
        assert load(p)["id"] == i, f"Prefab-ID passt nicht: {p}"

level = load(project["startLevel"])
half = level["world"]["worldSize"] / 2  # Welt ist um den Ursprung zentriert
ids = [o["id"] for o in level["authored"]]
assert len(ids) == len(set(ids)), "Objekt-IDs doppelt"
for o in level["authored"]:
    assert o["prefabAsset"] in assets, f"{o['id']}: unbekanntes Prefab"
    x, _, z = o["transform"]["translation"]
    assert abs(x) <= 0.9 * half and abs(z) <= 0.9 * half, f"{o['id']}: außerhalb der Welt"

assert "native.tower-defense" in project["modules"], "Spielmodul fehlt"

# Was M1 braucht
for i in ["spawn", "zombie-spawn", "base", "waypoint-1", "tower-slot-1", "chest-1", "chest-2", "chest-3"]:
    assert i in ids, f"{i} fehlt im Level"
variables = {v["id"] for v in load(project["game"])["variables"]}
assert {"gold", "lives", "wave", "day"} <= variables, "HUD-Variablen fehlen"
print(f"OK: {len(assets)} Assets, {len(ids)} Objekte")
