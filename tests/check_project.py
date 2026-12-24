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

# Gegner: Prefab und drei Modelle je Typ; Zombie-Modelle baut models.hpp selbst
meshes = {m["id"]: m for m in project.get("meshes", [])}
for m in meshes.values():
    assert "file" not in m or (root / m["file"]).is_file(), f"Mesh {m['id']} fehlt: {m['file']}"
for i in ["runner", "tank"]:
    assert i in assets, f"Prefab {i} fehlt"
    for mesh in [i, i + "-attack", i + "-death"]:
        assert mesh in meshes, f"Mesh {mesh} fehlt"

for i in ["thrower", "king"]:
    assert i in assets, f"Prefab {i} fehlt"

# Spielwerte: gültige Form, die Zahlen prüfen das Spiel und tests/towers_test.cpp
balance = load("balance.json")
for i in balance["enemies"]:
    assert i in assets, f"Prefab zu {i} aus balance.json fehlt"

# Was M1 braucht
for i in ["spawn", "zombie-spawn", "base", "waypoint-1", "chest-1", "chest-2", "chest-3"] + [f"wall-{n}" for n in range(1, 11)] + ["boulder-1", "boulder-2"] + [f"barrel-{n}" for n in range(1, 5)] + [f"tower-slot-{n}" for n in range(1, 6)] + [f"ditch-{n}" for n in range(1, 11) if n % 5 != 3]:
    assert i in ids, f"{i} fehlt im Level"
variables = {v["id"] for v in load(project["game"])["variables"]}
assert {"gold", "skillpoints", "lives", "wave", "day", "wood", "stone", "iron"} <= variables, "HUD-Variablen fehlen"
# Geodaten brauchen Quellenangaben, auch im Spiel
credits = (root / "CREDITS.md").read_text(encoding="utf-8")
messages = " ".join(a.get("text", "") for r in level["logic"]["rules"] for a in r["then"])
heightmap = assets[level["world"]["heightmapAsset"]]
assert load(Path(heightmap).with_suffix(".json"))["attribution"], "Quellenangabe der Höhenkarte fehlt"
for path in assets.values():
    if path.startswith("assets/geo/"):
        assert path in credits, f"{path} fehlt in CREDITS.md"
assert "Höhendaten:" in messages, "Quelle der Höhendaten fehlt im Level"
if level["world"]["featuresAsset"]:
    assert "OpenStreetMap" in messages, "OSM-Quellenangabe fehlt im Level"

print(f"OK: {len(assets)} Assets, {len(ids)} Objekte")
