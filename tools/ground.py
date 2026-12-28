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
SCENERY = {"farmhouse": 6.5, "barn": 7, "stable": 5.5, "windmill": 3, "haystack": 2, "garden": 4, "riesengeige": 4.2, "musikpavillon": 4.2, "drei-kreuze": 3.4, "topasfelsen": 6.4, "hoher-stein": 7.4, "dorflinde": 2.6, "brunnenhaus": 3.8, "berghuette": 4.6}
# Am Milmesgrund liegen Gehwege und Einfahrten als eigene Flächen auf dem vermessenen Gelände. Dort ebnet terraces() die
# Höhenkarte selbst und lässt alles Gepflasterte, wie es ist.
OWN_MAP = {"milmesgrund": ("tower-slot", "wall-1", "wall-4", "chest")}
SETTLE = {"milmesgrund": .4}  # die Pfeile des Tutorials schweben über dem Boden


def base(name):
    return name.rstrip("0123456789").rstrip("-")


def terraces(level):
    """Ebnet Plätze in der Höhenkarte, bündig mit dem nächsten Pflaster."""
    import numpy as np
    from PIL import Image

    name = level["id"]
    file = ROOT / f"assets/geo/{name}.png"
    info = json.loads(file.with_suffix(".json").read_text(encoding="utf-8"))
    low, high = info["minMeters"], info["maxMeters"]
    raw = np.asarray(Image.open(file)).astype(float)
    ground = raw / 65535 * (high - low)
    side = np.arange(ground.shape[0]) - (ground.shape[0] - 1) / 2
    x, z = np.meshgrid(side, side)
    # Abstand zum nächsten Pflaster, aus den Kanten der Gehwege und Einfahrten.
    stones = [((a[0] * (1 - t) + b[0] * t), (a[2] * (1 - t) + b[2] * t)) for p in paving(name) for a, b in zip(p[::2], p[1::2]) for t in (0, .5, 1)]
    stones = np.array(stones)
    result, count = ground.copy(), 0
    for o in level["authored"]:
        if not o["id"].startswith(OWN_MAP[name]):
            continue
        radius, (px, _, pz) = PLACES[base(o["id"])], o["transform"]["translation"]
        near = np.hypot(x - px, z - pz) < radius + 5
        beside = np.min(np.hypot(x[near][:, None] - stones[:, 0], z[near][:, None] - stones[:, 1]), axis=1)
        away = np.hypot(x[near] - px, z[near] - pz)
        flush = (away < radius + .5) & (beside < 2.2) & (beside > .8)  # Streifen gleich neben dem Pflaster
        target = float(np.mean(ground[near][flush])) if flush.any() else float(np.mean(ground[near][away < radius]))
        weight = np.clip((radius + 3.5 - away) / 2.8, 0, 1) * np.clip((beside - 1.) / .8, 0, 1)
        result[near] += (target - result[near]) * weight
        o["transform"]["translation"][1] = round(target, 2)
        count += 1
    Image.fromarray(np.round(result / (high - low) * 65535).clip(0, 65535).astype(np.uint16)).save(file)
    print(f"{name}: {count} ebene Plätze in der Höhenkarte")


def paving(name):
    """Kanten des Pflasters in Weltkoordinaten: je Paar links und rechts."""
    for part in json.loads((ROOT / f"assets/geo/{name}_haeuser.json").read_text(encoding="utf-8"))["paving"]:
        for band in part["bands"]:
            yield [(part["x"] + p[0], p[1], part["z"] + p[2]) for p in band["points"]]


def level_ground(level):
    landscape = level["world"]["landscape"]
    pads = []
    if level["id"] in OWN_MAP:
        terraces(level)
        landscape["settle"] = SETTLE[level["id"]]
        return
    for o in level["authored"]:
        radius = PLACES.get(base(o["id"]))
        if radius:
            x, _, z = o["transform"]["translation"]
            pads.append({"x": x, "z": z, "radius": radius})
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
