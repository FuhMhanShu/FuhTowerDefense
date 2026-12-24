#!/usr/bin/env python3
"""Baut das Level Osterburg (Weida): Gelände, Stadt, Flüsse und Platzierungen.

Aufruf im Projektordner: python3 tools/make_osterburg.py

Das Gelände ist frei nachgebaut, keine Vermessungsdaten: ein Bergsporn mit der Burg, darunter Stadt und Fluss.
Später können echte Daten assets/geo/osterburg.* ersetzen, das Level nennt nur die Dateien.
x zeigt nach Osten, z nach Süden, 1 Einheit = 1 m, die Kartenmitte ist (0, 0).
"""
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SIZE = 600            # Meter, ein Pixel je Meter
TOP = 27.0            # Burgplateau
SOURCE = "Gelände und Stadtplan der Osterburg: frei nachgebaut für FuhTowerDefense, keine Vermessungsdaten"

# Weg der Horde mit Höhen: Burgauffahrt, dann durch beide Tore zum Bergfried.
ROUTE = [(-92, 98, 8.0), (-83, 73, 11.5), (-74, 50, 16.5), (-66, 24, 22.0), (-61, -2, 25.8), (-48, 0, 26.6), (-36, 0, TOP), (62, 0, TOP)]
WEIDA = [(-330, 232), (-240, 222), (-150, 232), (-60, 226), (40, 214), (130, 220), (220, 206), (330, 212)]
AUMA = [(-330, 292), (-250, 284), (-190, 262), (-158, 233)]
STREETS = [
    [(-300, 128), (-200, 124), (-130, 118), (-92, 98)],
    [(-92, 98), (-60, 122), (0, 134), (70, 130), (150, 134), (300, 122)],
    [(-300, 176), (-160, 172), (-40, 178), (60, 174), (170, 178), (300, 168)],
    [(-160, 121), (-160, 172)], [(-60, 122), (-52, 177)], [(20, 134), (24, 176)], [(110, 131), (112, 176)], [(200, 130), (202, 176)],
    [(-232, 126), (-228, 174)], [(-110, 118), (-106, 175)], [(155, 134), (157, 177)], [(250, 126), (252, 171)],
    [(-160, 146), (-56, 150)], [(111, 154), (201, 153)],
]
BRIDGE = [(-20, 178), (-24, 204), (-26, 236), (-28, 262)]
SOUTH = [(-28, 262), (-120, 276), (-300, 296)], [(-28, 262), (100, 260), (300, 268)]


def smooth(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


def to_line(x, z, line):
    """Abstand zu einem Linienzug und Anteil je Abschnitt (für Höhen entlang des Wegs)."""
    best, value = np.full(np.shape(x), 1e9), np.zeros(np.shape(x))
    for a, b in zip(line, line[1:]):
        dx, dz = b[0] - a[0], b[1] - a[1]
        t = np.clip(((x - a[0]) * dx + (z - a[1]) * dz) / (dx * dx + dz * dz), 0, 1)
        d = np.hypot(x - a[0] - t * dx, z - a[1] - t * dz)
        near = d < best
        best = np.where(near, d, best)
        if len(a) > 2:
            value = np.where(near, a[2] + t * (b[2] - a[2]), value)
    return best, value


def terrain(x, z):
    x, z = np.asarray(x, dtype=float), np.asarray(z, dtype=float)
    river, _ = to_line(x, z, WEIDA)
    valley = 2.5 + 7 * smooth((river - 12) / 150)
    hills = 30 * smooth((-z - 90) / 190) + 16 * smooth((z - 262) / 60)
    ground = valley + hills + .8 * np.sin(x / 31) * np.sin(z / 27)
    # Der Sporn: im Osten breit mit der Burg, nach Westen ein schmaler Rücken.
    castle = np.maximum(np.maximum(-46 - x, x - 94), np.abs(z) - 35)
    castle = np.where(castle > 0, np.hypot(np.maximum(np.maximum(-46 - x, x - 94), 0), np.maximum(np.abs(z) - 35, 0)), castle)
    ground = np.maximum(ground, ground + (TOP - ground) * smooth(1 - castle / 48))
    ridge, _ = to_line(x, z, [(-60, -8), (-140, -40), (-260, -95)])
    ground = np.maximum(ground, ground + (24.5 - ground) * smooth(1 - ridge / 62))
    ground = np.where(castle <= 0, TOP, ground)
    path, height = to_line(x, z, ROUTE)
    blend = smooth(1 - (path - 6) / 15)
    return ground * (1 - blend) + height * blend


def houses():
    """Häuserzeilen an den Straßen, mit Abstand zu Kreuzungen, Fluss, Burgberg und Weg der Horde."""
    found, centres = [], []
    lines = STREETS + [BRIDGE] + list(SOUTH)
    rng = np.random.default_rng(1163)  # Baubeginn der Burg
    for number, line in enumerate(STREETS + list(SOUTH)):
        for a, b in zip(line, line[1:]):
            length = math.dist(a, b)
            ux, uz = (b[0] - a[0]) / length, (b[1] - a[1]) / length
            for side in (-1, 1):
                at = 9.0
                while at < length - 9:
                    width, depth = rng.uniform(9, 19), rng.uniform(9, 12)
                    if rng.random() < .05:
                        at += rng.uniform(6, 14)
                        continue
                    away = 5.2 + depth / 2 + rng.uniform(0, 1.2)
                    cx, cz = a[0] + ux * (at + width / 2) - uz * side * away, a[1] + uz * (at + width / 2) + ux * side * away
                    at += width + rng.uniform(.6, 3.5)
                    corners = [(cx + ux * s * width / 2 - uz * t * depth / 2, cz + uz * s * width / 2 + ux * t * depth / 2)
                               for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
                    probe = corners + [(cx, cz)]
                    if any(abs(x) > 290 or abs(z) > 290 for x, z in probe):
                        continue
                    if min(float(to_line(x, z, l)[0]) for x, z in probe for l in lines) < 4.6:
                        continue
                    if min(float(to_line(x, z, w)[0]) for x, z in probe for w in (WEIDA, AUMA)) < 13:
                        continue
                    if min(float(to_line(x, z, ROUTE[1:])[0]) for x, z in probe) < 20 or math.dist((cx, cz), CHURCH) < 26:
                        continue
                    levels = [float(terrain(x, z)) for x, z in corners]
                    if max(levels) - min(levels) > 3.4 or any(math.dist((cx, cz), c) < (r + max(width, depth)) * .56 for c, r in centres):
                        continue
                    centres.append(((cx, cz), max(width, depth)))
                    found.append({"building": "house" if rng.random() < .88 else "shed", "name": "", "levels": 0, "height": 0.0,
                                  "roofShape": "", "ring": corners + corners[:1]})
    x, z = CHURCH
    found.append({"building": "church", "name": "Stadtkirche", "levels": 0, "height": 0.0, "roofShape": "",
                  "ring": [(x - 15, z - 7), (x + 15, z - 7), (x + 15, z + 7), (x - 15, z + 7), (x - 15, z - 7)]})
    return found


CHURCH = (66, 152)


def pixels(points):
    return [[round(p[0] + SIZE / 2, 2), round(p[1] + SIZE / 2, 2)] for p in points]


def road(points, highway="residential", width=6.0, bridge=False):
    return {"highway": highway, "name": "", "bridge": bridge, "tunnel": False, "layer": int(bridge), "width": width, "lanes": 0,
            "surface": "", "footway": "", "points": pixels(points)}


def box(x0, z0, x1, z1):
    return [pixels([(x0, z0), (x1, z0), (x1, z1), (x0, z1), (x0, z0)])]


def write_map():
    side = np.arange(SIZE + 1) - SIZE / 2
    x, z = np.meshgrid(side, side)
    height = terrain(x, z)
    low, high = float(height.min()), float(height.max())
    geo = ROOT / "assets/geo"
    Image.fromarray(np.round((height - low) / (high - low) * 65535).astype(np.uint16)).save(geo / "osterburg.png")
    info = {"encoding": "gray16", "projection": "local", "source": "handmade", "attribution": SOURCE, "minMeters": low, "maxMeters": high,
            "metersPerPixel": 1.0, "width": SIZE + 1, "height": SIZE + 1}
    (geo / "osterburg.json").write_text(json.dumps(info, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    buildings = houses()
    for b in buildings:
        b["ring"] = pixels(b["ring"])
    river = lambda name, points, width: {"waterway": "river", "name": name, "width": width, "tunnel": False, "points": pixels(points)}
    features = {
        "format": "fuhgl-geo-features", "version": 1, "coordinates": "heightmap-pixels", "heightmapWidth": SIZE + 1,
        "heightmapHeight": SIZE + 1, "attribution": SOURCE,
        "rivers": [river("Auma", AUMA, 7.0), river("Weida", WEIDA, 13.0)], "lakes": [],
        "roads": [road([p[:2] for p in ROUTE])] + [road(s) for s in STREETS] +
                 [road(BRIDGE[:2]), road(BRIDGE[1:3], bridge=True), road(BRIDGE[2:])] + [road(s) for s in SOUTH] +
                 [road([(-61, -2), (-140, -42), (-292, -108)], "track", 3.5)],
        "buildings": buildings,
        "landuse": [{"kind": "meadow", "rings": box(-298, 184, 298, 296)}, {"kind": "built", "rings": box(-298, 104, 298, 190)},
                    {"kind": "forest", "rings": box(-298, -298, 298, -70)}, {"kind": "forest", "rings": box(104, -72, 298, 70)},
                    {"kind": "forest", "rings": box(-298, -72, -150, 80)}, {"kind": "built", "rings": box(-58, -34, 97, 82)}]}
    (geo / "osterburg_features.json").write_text(json.dumps(features, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")
    print(f"{len(buildings)} Gebäude, Höhe {low:.1f} bis {high:.1f} m")
    return low


def write_level(low):
    objects = []

    def place(name, prefab, x, z, turn=0.0):
        y = float(terrain(x, z)) - low
        objects.append({"id": name, "prefabAsset": prefab, "variantAsset": None,
                        "transform": {"translation": [x, round(y, 2), z], "rotation-degrees": [0, turn, 0], "scale": [1, 1, 1]}})

    place("spawn", "spawn_point", 0, -4)
    place("zombie-spawn", "spawn_point", -83, 73)
    for i, (x, z) in enumerate([(-74, 50), (-61, -2), (-35, -7), (15, 5)], 1):
        place(f"waypoint-{i}", "waypoint", x, z)
    place("kamera", "waypoint", 8, 2, -50)  # Startansicht: über den Hof, rechts der Bergfried
    place("base", "base", 64, 0)
    for i, (x, z) in enumerate([(-68, -10), (-14, 6), (33, 8), (0, -10), (46, -7)], 1):
        place(f"tower-slot-{i}", "tower_slot", x, z)
    # Rollsteine: der erste die Auffahrt hinunter, der zweite zum inneren Tor hinaus.
    place("boulder-1", "waypoint", -61.5, 6, 160)
    place("boulder-2", "waypoint", 17, 1.5, 90)
    for i, (x, z) in enumerate([(-65.4, 20), (-64.6, 15.5), (-50, -3), (-45.5, -2.3)], 1):
        place(f"barrel-{i}", "waypoint", x, z)
    place("beam-1", "waypoint", -40, -3.4, 0)  # Balkenfallen: Ruhelage weg vom Weg
    place("beam-2", "waypoint", 40, 3.4, 180)
    for i, (x, z) in enumerate([(-16, -13), (40, -14), (-88, -18)], 1):
        place(f"chest-{i}", "loot_chest", x, z)
    # Zwei Reihen quer über den Sporn: vor der Vorburg und vor der Kernburg, dazwischen je ein Tor.
    for row, x in enumerate((-27, 26)):
        for i in range(5):
            place(f"wall-{row * 5 + i + 1}", "wall_section", x, -14 + 7 * i, 90)
        for i in (0, 1, 3, 4):
            place(f"ditch-{row * 5 + i + 1}", "wall_section", x - 6, -14 + 7 * i, 90)
    place("lichtung", "waypoint", -35, 42)  # um Platzierungen wächst kein Baum: freie Sicht für die Startkamera
    # Die Burg: Ringmauer (Außenseite -Z, gedreht), Mauertürme, Schlösser, Bergfried.
    ring = [(-18, -19.4, 0), (-4, -19.4, 0), (10, -19.4, 0), (24, -19.4, 0), (74, -19.4, 0),
            (-18, 19.4, 180), (-4, 19.4, 180), (10, 19.4, 180), (24, 19.4, 180), (60, 19.4, 180), (74, 19.4, 180),
            (81.6, -13, -90), (81.6, 0, -90), (81.6, 13, -90)]
    for i, (x, z, turn) in enumerate(ring, 1):
        place(f"ringmauer-{i}", "castle_wall", x, z, turn)
    for i, (x, z) in enumerate([(-27, -20), (-27, 20), (26, -20), (26, 20), (81.6, -19.4), (81.6, 19.4)], 1):
        place(f"mauerturm-{i}", "castle_tower", x, z)
    place("altes-schloss", "castle_old_palace", 49, -24.6)
    place("neues-schloss", "castle_new_palace", 42, 24.2, 180)
    place("bergfried", "castle_keep", 70, 0)
    place("fackel-1", "waypoint", 60, -6)
    place("fackel-2", "waypoint", 60, 6)

    say = lambda text: {"do": "message", "text": text}
    level = {
        "formatVersion": 2, "id": "osterburg", "mode": "authored", "authored": objects, "generator": None, "overrides": [],
        "world": {"kind": "geo", "heightmapAsset": "osterburg-heightmap", "featuresAsset": "osterburg-features", "seed": 1163, "grid": 401,
                  "worldSize": SIZE,
                  "landscape": {"era": "medieval", "trees": 4500, "bushes": 4500, "treeSpacing": 4, "treeSize": 2, "variants": 3,
                                "grass": 150000, "clearRadius": 9, "wind": 6, "windDirection": 60, "life": True}},
        "logic": {"variables": [], "timers": [], "rules": [
            {"id": "level-start", "when": {"event": "start"}, "then": [
                say("Osterburg, Weida: Halte den Bergfried!"),
                say("Gelände und Stadt: frei nachgebaut, keine Kartendaten")]},
            *outcome("Der Bergfried ist gefallen! Die Zombies haben die Osterburg.", "Drei Nächte überstanden. Die Osterburg hält stand!")]},
        "ambience": {"weather": "clear", "timeOfDay": 14, "wind": 0.35}}
    (ROOT / "levels/osterburg.json").write_text(json.dumps(level, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(len(objects), "Platzierungen")


def outcome(lost, won):
    """Sieg und Niederlage stehen im Level, damit jeder Ort seinen eigenen Text hat."""
    lives = lambda compare: {"variable": "game.lives", "compare": compare, "value": 0}
    return [{"id": "game-over", "when": {"event": "variable", "source": "game.lives"}, "if": [lives("<=")], "then": [{"do": "lose", "text": lost}]},
            {"id": "win", "when": {"event": "variable", "source": "game.nights"},
             "if": [{"variable": "game.nights", "compare": ">=", "value": 3}, lives(">")], "then": [{"do": "win", "text": won}]}]


if __name__ == "__main__":
    write_level(write_map())
