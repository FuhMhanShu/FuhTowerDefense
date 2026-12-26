#!/usr/bin/env python3
"""Baut das Level Markneukirchen: echter Stadtkern aus OpenStreetMap und Höhendaten, der Markt als Schlachtfeld.

Aufruf im Projektordner: python3 tools/make_markneukirchen.py

Karte: assets/geo/markneukirchen.*, ausgeschnitten mit crop_geo.py. Zwei neuere Häuser mitten auf dem Markt fallen weg, dort stehen
Riesengeige und Pavillon. x zeigt nach Osten, z nach Süden. Der Markt liegt leicht schräg, deshalb rechnet at() in Metern
längs (nach Osten, der Horde entgegen) und quer (nach Süden).
"""
import json
import math

import numpy as np
from PIL import Image

from level_kit import ROOT, Objects, write_level

NAME, SIZE = "markneukirchen", 800
MIDDLE, TILT = (-60.0, -72.0), 6.2  # Mitte des Marktes, Neigung der Häuserzeilen in Grad
C, S = math.cos(math.radians(TILT)), math.sin(math.radians(TILT))


def at(along, across):
    return round(MIDDLE[0] + C * along - S * across, 2), round(MIDDLE[1] + S * along + C * across, 2)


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
    return terrain, n


def clear_market(n):
    """Häuser, deren Mitte auf dem freien Markt liegt, gab es früher nicht."""
    path = ROOT / f"assets/geo/{NAME}_features.json"
    data = json.loads(path.read_text(encoding="utf-8"))
    kept = []
    for b in data["buildings"]:
        x = sum(p[0] for p in b["ring"]) / len(b["ring"]) / n * SIZE - SIZE / 2 - MIDDLE[0]
        z = sum(p[1] for p in b["ring"]) / len(b["ring"]) / n * SIZE - SIZE / 2 - MIDDLE[1]
        along, across = C * x + S * z, -S * x + C * z
        if not (-50 < along < 85 and abs(across) < 17):
            kept.append(b)
    if len(kept) < len(data["buildings"]):
        print(len(data["buildings"]) - len(kept), "Häuser vom Markt genommen")
        data["buildings"] = kept
        path.write_text(json.dumps(data, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")


def main():
    terrain, n = ground()
    clear_market(n)
    objects = Objects(terrain, 0.0)

    def place(name, prefab, along, across, turn=0.0):
        objects.place(name, prefab, *at(along, across), round((turn - TILT) % 360, 1))

    place("spawn", "spawn_point", 20, 2)
    place("zombie-spawn", "spawn_point", 118, 0)
    for i, (a, b) in enumerate([(92, 1), (50, 4.4), (10, 0), (-14, -3.8)], 1):
        place(f"waypoint-{i}", "waypoint", a, b)
    place("base", "base", -42, 0, 90)
    place("burg", "waypoint", -42, 0, 90)
    place("held", "waypoint", -30, 4, 90)
    place("kamera", "waypoint", 2, 0, 95)
    for i, (a, b) in enumerate([(62, -10), (24, 11), (14, -12), (-22, 11), (-24, -13)], 1):
        place(f"tower-slot-{i}", "tower_slot", a, b)
    # Zwei Reihen quer über den Markt; in jeder steht eine Kulisse, die Mauern schließen den Rest.
    # Der dritte Abschnitt liegt auf dem Weg der Horde, davor kommt kein Graben hin.
    for row, (along, sections) in enumerate(((38, (-17.9, -10.9, 4.4, 11.4, 18.4)), (-8, (-17.9, -10.9, -3.9, 11.4, 18.4)))):
        for i, across in enumerate(sections):
            place(f"wall-{row * 5 + i + 1}", "wall_section", along, across, 90)
            if i != 2:
                place(f"ditch-{row * 5 + i + 1}", "wall_section", along + 6, across, 90)
    place("boulder-1", "waypoint", 30, 4.4, 270)  # rollt nach Osten, der Horde entgegen
    place("boulder-2", "waypoint", -16, -3.9, 270)
    for i, (a, b) in enumerate([(98, -3), (92, 5), (56, 1), (51, 8)], 1):
        place(f"barrel-{i}", "waypoint", a, b)
    place("beam-1", "waypoint", 50, -1.5)  # Ruhelage weg vom Weg
    place("beam-2", "waypoint", 4, -9)
    for i, (a, b) in enumerate([(18, 17), (-34, -17), (74, -13)], 1):
        place(f"chest-{i}", "loot_chest", a, b)
    for name, x, z, turn in (("lair-1", 20, -122, 0), ("lair-2", 36, -14, 90), ("lair-3", -28, 44, -40), ("lair-rock", -30.2, 46.6, -40)):
        objects.place(name, "waypoint", x, z, turn)
    place("fackel-1", "waypoint", -36, -7)
    place("fackel-2", "waypoint", -36, 7)
    place("lichtung", "waypoint", 38, -3.2)
    place("lichtung-2", "waypoint", -8, 3.8)

    geige, buehne = at(38, -3.2), at(-8, 3.8)
    write_level(NAME, objects, 1677, {"trees": 6000, "bushes": 6500, "clearRadius": 10, "wind": 5, "windDirection": 250},  # Saat: Gründung der Geigenmacher-Innung
                ["Neukirchen, Markt: Halte die Kirche. Und hör nicht hin!"], {"weather": "clear", "timeOfDay": 15, "wind": 0.3}, look=(-60, 60), size=SIZE,
                scenery=[("riesengeige", *geige, 90 - TILT), ("musikpavillon", *buehne, 90 - TILT)], fields=18, farms=4, herds=4, orchards=4, spread=1.15)


if __name__ == "__main__":
    main()
