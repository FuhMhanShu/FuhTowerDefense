#!/usr/bin/env python3
"""Baut das Level Syrau: echtes Dorf und echte Höhen, das Schlachtfeld ist die Wiese nördlich der Kirche.

Aufruf im Projektordner: python3 tools/make_syrau.py

Karte: assets/geo/syrau.*, ausgeschnitten mit crop_geo.py (Mitte 450 400). Erfunden sind die beiden Kalkrippen: Sie machen aus der Wiese einen
Hohlweg, der zum Straßennamen „An der Hohle“ passt. Neubauten und Gewerbe fallen weg. x zeigt nach Osten, z nach Süden.
Der Hohlweg läuft von West nach Ost; at() rechnet in Metern längs (nach Westen, der Horde entgegen) und quer (nach Norden).
"""
import json
import math

import numpy as np
from PIL import Image

from level_kit import ROOT, Objects, smooth, write_level

NAME, SIZE = "syrau", 800
MIDDLE, TILT = (-6.0, -128.0), 184.0  # Mitte des Hohlwegs, Richtung der Horde in Grad
C, S = math.cos(math.radians(TILT)), math.sin(math.radians(TILT))
NEW = {"garage", "garages", "shed", "carport", "industrial", "commercial", "warehouse", "retail", "apartments", "school", "kindergarten", "greenhouse",
       "transformer_tower", "train_station", "fire_station", "public", "allotment_house", "bungalow", "hut"}


def at(along, across):
    return round(MIDDLE[0] + C * along - S * across, 2), round(MIDDLE[1] + S * along + C * across, 2)


def local(x, z):
    x, z = x - MIDDLE[0], z - MIDDLE[1]
    return C * x + S * z, -S * x + C * z


def shape():
    """Setzt die Kalkrippen ins Gelände und räumt die Karte auf, einmal je Ausschnitt."""
    path = ROOT / f"assets/geo/{NAME}.png"
    info = json.loads(path.with_suffix(".json").read_text(encoding="utf-8"))
    if info.get("shaped"):
        return
    height = np.array(Image.open(path)).astype(float) / 65535 * (info["maxMeters"] - info["minMeters"]) + info["minMeters"]
    n = height.shape[0] - 1
    side = np.arange(n + 1) / n * SIZE - SIZE / 2
    x, z = np.meshgrid(side, side)
    along, across = local(x, z)
    ragged = 2.2 * np.sin(along / 7.3) + 1.5 * np.sin(along / 3.1 + 2) + 1.2 * np.sin(across / 5 + along / 11)
    inside = np.abs(across) - 20.5 - .5 * ragged  # innen steil wie ein Fels, außen läuft die Rippe aus
    ridge = smooth(inside / 4.0) * smooth((46 + ragged - np.abs(across)) / 17)
    ends = smooth((along + 34) / 14) * smooth((78 - along) / 14)
    height = height + ridge * ends * (7.5 + .8 * ragged)
    low, high = float(height.min()), float(height.max())
    Image.fromarray(np.round((height - low) / (high - low) * 65535).astype(np.uint16)).save(path)
    info.update(minMeters=low, maxMeters=high, shaped=True)
    path.with_suffix(".json").write_text(json.dumps(info, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    path = ROOT / f"assets/geo/{NAME}_features.json"
    data = json.loads(path.read_text(encoding="utf-8"))
    metre = lambda p: (p[0] / n * SIZE - SIZE / 2, p[1] / n * SIZE - SIZE / 2)
    kept = []
    for b in data["buildings"]:
        ring = [metre(p) for p in b["ring"]]
        cx, cz = (sum(p[k] for p in ring) / len(ring) for k in (0, 1))
        area = abs(sum(a[0] * c[1] - c[0] * a[1] for a, c in zip(ring, ring[1:]))) / 2
        a, q = local(cx, cz)
        if b["building"] in NEW or (area > 320 and b["building"] != "church") or area < 30 or (-110 < a < 175 and abs(q) < 62):
            continue
        kept.append(b)
    print(len(data["buildings"]) - len(kept), "Neubauten weggelassen,", len(kept), "Häuser bleiben")
    data["buildings"] = kept
    data["roads"] = [r for r in data["roads"] if r["highway"] not in ("service", "footway", "steps", "path")
                     and not any(-90 < local(*metre(p))[0] < 90 and abs(local(*metre(p))[1]) < 48 for p in r["points"])]
    # Der Fahrweg durch die Hohle, vom Waldrand bis zur nächsten Dorfstraße.
    pixel = lambda p: [round((v + SIZE / 2) / SIZE * n, 2) for v in p]
    way = [at(a, q) for a, q in ((230, 6), (170, -3), (124, 0), (94, 2), (46, 3.5), (8, 0), (-20, -3.5), (-58, 0), (-90, -4))]
    street = [metre(p) for r in data["roads"] if r["highway"] in ("residential", "primary", "tertiary", "unclassified") for p in r["points"]]
    way.append(min(street, key=lambda p: math.dist(p, way[-1])))
    data["roads"].append({"highway": "residential", "name": "An der Hohle", "bridge": False, "tunnel": False, "layer": 0, "width": 5.0, "lanes": 0, "surface": "",
                          "footway": "", "points": [pixel(p) for p in way]})
    path.write_text(json.dumps(data, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")


def ground():
    path = ROOT / f"assets/geo/{NAME}.png"
    info = json.loads(path.with_suffix(".json").read_text(encoding="utf-8"))
    height = np.array(Image.open(path)).astype(float) / 65535 * (info["maxMeters"] - info["minMeters"])
    n = height.shape[0] - 1

    def terrain(x, z):
        px, pz = (x + SIZE / 2) / SIZE * n, (z + SIZE / 2) / SIZE * n
        x0, z0 = int(np.clip(px, 0, n - 1)), int(np.clip(pz, 0, n - 1))
        fx, fz = px - x0, pz - z0
        a, b, c, d = height[z0, x0], height[z0, x0 + 1], height[z0 + 1, x0], height[z0 + 1, x0 + 1]
        return (a * (1 - fx) + b * fx) * (1 - fz) + (c * (1 - fx) + d * fx) * fz
    return terrain


def main():
    shape()
    objects = Objects(ground(), 0.0)

    def place(name, prefab, along, across, turn=0.0):
        objects.place(name, prefab, *at(along, across), round((turn - TILT) % 360, 1))

    place("spawn", "spawn_point", 20, 2)
    place("zombie-spawn", "spawn_point", 112, 1)
    for i, (a, b) in enumerate([(86, 2), (46, 3.5), (8, 0), (-20, -3.5)], 1):
        place(f"waypoint-{i}", "waypoint", a, b)
    place("base", "base", -58, 0, 90)
    place("burg", "waypoint", -58, 0, 90)
    place("held", "waypoint", -44, 5, 90)
    place("kamera", "waypoint", -4, 0, 95)
    for i, (a, b) in enumerate([(60, -11), (28, 12), (14, -12), (-22, 12), (-34, -11)], 1):
        place(f"tower-slot-{i}", "tower_slot", a, b)
    for row, along in enumerate((38, -10)):  # von Rippe zu Rippe; der dritte Abschnitt liegt auf dem Weg der Horde
        for i in range(5):
            place(f"wall-{row * 5 + i + 1}", "wall_section", along, -14 + 7 * i, 90)
            if i != 2:
                place(f"ditch-{row * 5 + i + 1}", "wall_section", along + 6, -14 + 7 * i, 90)
    place("boulder-1", "waypoint", 28, 1.5, 270)  # rollt nach Westen, der Horde entgegen
    place("boulder-2", "waypoint", -20, 0, 270)
    for i, (a, b) in enumerate([(90, -3), (84, 5), (56, 1), (51, 8)], 1):
        place(f"barrel-{i}", "waypoint", a, b)
    place("beam-1", "waypoint", 52, -4)
    place("beam-2", "waypoint", 2, -5)
    for i, (a, b) in enumerate([(20, -16), (-40, 16), (70, 15)], 1):
        place(f"chest-{i}", "loot_chest", a, b)
    place("gruft", "waypoint", -64, -40, 90)  # der Eingang zur Drachenhöhle, südlich der Basis am Fuß der Rippe; alles muss in 192 x 192 m passen (Wegsuche der Engine)
    for name, a, b, turn in (("lair-1", -62, 36, 20), ("lair-2", 12, 66, 0), ("lair-3", 54, -62, 180), ("lair-rock", 54, -65.4, 180)):
        place(name, "waypoint", a, b, turn)
    place("fackel-1", "waypoint", -52, -7)
    place("fackel-2", "waypoint", -52, 7)
    write_level(NAME, objects, 1928, {"trees": 5500, "bushes": 6000, "clearRadius": 10, "wind": 6, "windDirection": 100},  # Saat: Jahr, in dem die Höhle entdeckt wurde
                ["Syrau, An der Hohle: Halte den Hohlweg! Unter dem Dorf grollt es."], {"weather": "clear", "timeOfDay": 15, "wind": 0.35}, look=at(-60, 0), size=SIZE,
                fields=16, farms=3, herds=4, orchards=3, spread=1.1)


if __name__ == "__main__":
    main()
