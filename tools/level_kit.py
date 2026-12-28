"""Gemeinsames für nachgebaute Level (make_osterburg.py, make_elsterberg.py): Gelände, Häuser, Dateien.

x zeigt nach Osten, z nach Süden, 1 Einheit = 1 m, die Kartenmitte ist (0, 0).
"""
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SIZE = 600  # Meter, ein Pixel je Meter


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


def houses(terrain, streets, others, rivers, route, church, seed):
    """Häuserzeilen an `streets`, mit Abstand zu allen Straßen, Flüssen, Kirche und dem Weg der Horde. Wo es steil ist, steht nichts."""
    found, centres = [], []
    lines = streets + others
    rng = np.random.default_rng(seed)
    for line in streets:
        for a, b in zip(line, line[1:]):
            length = math.dist(a, b)
            ux, uz = (b[0] - a[0]) / length, (b[1] - a[1]) / length
            for side in (-1, 1):
                at = 9.0
                while at < length - 9:
                    width, depth = rng.uniform(7, 16), rng.uniform(7.5, 10)  # Bürgerhäuser: ein bis zwei Giebel, nicht größer als ein Hof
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
                    if min(float(to_line(x, z, w)[0]) for x, z in probe for w in rivers) < 13:
                        continue
                    if min(float(to_line(x, z, route)[0]) for x, z in probe) < 20 or math.dist((cx, cz), church) < 26:
                        continue
                    levels = [float(terrain(x, z)) for x, z in corners]
                    if max(levels) - min(levels) > 3.4 or any(math.dist((cx, cz), c) < (r + max(width, depth)) * .56 for c, r in centres):
                        continue
                    centres.append(((cx, cz), max(width, depth)))
                    found.append({"building": "house" if rng.random() < .88 else "shed", "name": "", "levels": 0, "height": 0.0,
                                  "roofShape": "", "ring": corners + corners[:1]})
    x, z = church
    found.append({"building": "church", "name": "Stadtkirche", "levels": 0, "height": 0.0, "roofShape": "",
                  "ring": [(x - 15, z - 7), (x + 15, z - 7), (x + 15, z + 7), (x - 15, z + 7), (x - 15, z - 7)]})
    return found


def pixels(points):
    return [[round(p[0] + SIZE / 2, 2), round(p[1] + SIZE / 2, 2)] for p in points]


def road(points, highway="residential", width=6.0, bridge=False):
    return {"highway": highway, "name": "", "bridge": bridge, "tunnel": False, "layer": int(bridge), "width": width, "lanes": 0,
            "surface": "", "footway": "", "points": pixels(points)}


def box(x0, z0, x1, z1):
    return [pixels([(x0, z0), (x1, z0), (x1, z1), (x0, z1), (x0, z0)])]


def river(name, points, width):
    return {"waterway": "river", "name": name, "width": width, "tunnel": False, "points": pixels(points)}


def write_map(name, source, terrain, rivers, roads, buildings, landuse):
    """Schreibt Höhenkarte, Beschreibung und Kartendaten; gibt die tiefste Höhe zurück (Nullpunkt im Level)."""
    side = np.arange(SIZE + 1) - SIZE / 2
    x, z = np.meshgrid(side, side)
    height = terrain(x, z)
    low, high = float(height.min()), float(height.max())
    geo = ROOT / "assets/geo"
    Image.fromarray(np.round((height - low) / (high - low) * 65535).astype(np.uint16)).save(geo / f"{name}.png")
    info = {"encoding": "gray16", "projection": "local", "source": "handmade", "attribution": source, "minMeters": low, "maxMeters": high,
            "metersPerPixel": 1.0, "width": SIZE + 1, "height": SIZE + 1}
    (geo / f"{name}.json").write_text(json.dumps(info, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    for b in buildings:
        b["ring"] = pixels(b["ring"])
    features = {
        "format": "fuhgl-geo-features", "version": 1, "coordinates": "heightmap-pixels", "heightmapWidth": SIZE + 1,
        "heightmapHeight": SIZE + 1, "attribution": source, "rivers": rivers, "lakes": [], "roads": roads, "buildings": buildings,
        "landuse": landuse}
    (geo / f"{name}_features.json").write_text(json.dumps(features, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")
    print(f"{len(buildings)} Gebäude, Höhe {low:.1f} bis {high:.1f} m")
    return low


class Objects(list):
    """Platzierungen des Levels; die Höhe kommt aus dem Gelände."""

    def __init__(self, terrain, low):
        super().__init__()
        self.terrain, self.low = terrain, low

    def place(self, name, prefab, x, z, turn=0.0):
        y = float(self.terrain(x, z)) - self.low
        self.append({"id": name, "prefabAsset": prefab, "variantAsset": None,
                     "transform": {"translation": [x, round(y, 2), z], "rotation-degrees": [0, turn, 0], "scale": [1, 1, 1]}})


def write_level(name, objects, seed, landscape, messages, ambience, look, size=SIZE, scenery=(), **fields):
    """`scenery`: eigene Kulissen (Modell, x, z, Drehung) zusätzlich zu Höfen und Feldern; `fields` geht an farm()."""
    from farmland import farm  # braucht selbst ROOT und to_line von hier
    from ground import level_ground
    say = lambda text: {"do": "message", "text": text}
    level = {
        "formatVersion": 2, "id": name, "mode": "authored", "authored": objects, "generator": None, "overrides": [],
        "world": {"kind": "geo", "heightmapAsset": f"{name}-heightmap", "featuresAsset": f"{name}-features", "seed": seed, "grid": 401,
                  "worldSize": size,
                  "landscape": {"era": "medieval", "trees": 4500, "bushes": 4500, "treeSpacing": 4, "climate": "temperate", "conifers": 0.35, "treeSize": 1.5, "variants": 3,
                                "grass": 150000, "flowers": 15000, "clearRadius": 9, "wind": 6, "windDirection": 60, "life": True, "roadWear": 1, **landscape}},
        "logic": {"variables": [], "timers": [], "rules": [
            {"id": "level-start", "when": {"event": "start"}, "then": [say(m) for m in messages]}, *outcome()]},
        "ambience": ambience}
    story_places(level)
    register(name)
    farm(level, seed, look, **fields)
    level["world"]["landscape"]["scenery"] += [{"model": m, "x": x, "z": z, "turn": t} for m, x, z, t in scenery]
    level_ground(level)
    (ROOT / f"levels/{name}.json").write_text(json.dumps(level, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(len(objects), "Platzierungen")


def story_places(level):
    """Der Baumstumpf des Moosmanns in jedem Ort, dazu der Platz der Glocke in Adorf und Plauen: neben einer Kiste, dort kommt Wilma sicher hin."""
    objects = level["authored"]
    at = {o["id"]: o["transform"]["translation"] for o in objects}
    pattern = next(o for o in objects if o["id"] == "waypoint-2")
    wanted = {"stumpf": "chest-1", **({"glocke": "chest-2"} if level["id"] in ("adorf", "plauen") else {})}
    level["authored"] = objects = [o for o in objects if o["id"] not in wanted]
    route = [at[k] for k in ("zombie-spawn", "waypoint-1", "waypoint-2", "waypoint-3", "waypoint-4", "base") if k in at]
    for name, beside in wanted.items():
        x, y, z = at[beside]
        near = min(((ax, az, bx, bz) for (ax, _, az), (bx, _, bz) in zip(route, route[1:])), key=lambda s: segment(x, z, *s))
        dx, dz = near[2] - near[0], near[3] - near[1]
        n = math.hypot(dx, dz)
        x, z = round(x + 4.5 * dx / n, 1), round(z + 4.5 * dz / n, 1)  # längs des Weges, dann bleibt der Abstand zur Straße
        place = json.loads(json.dumps(pattern))
        place["id"] = name
        place["transform"]["translation"] = [x, y, z]
        place["transform"]["rotation-degrees"] = [0, round(math.degrees(math.atan2(near[0] - x + dx / 2, near[1] - z + dz / 2)) % 360, 1), 0]
        objects.append(place)


def segment(x, z, ax, az, bx, bz):
    dx, dz = bx - ax, bz - az
    t = max(0, min(1, ((x - ax) * dx + (z - az) * dz) / max(dx * dx + dz * dz, 1e-9)))
    return math.hypot(ax + t * dx - x, az + t * dz - z)


def register(name):
    """Trägt Level, Höhenkarte und Kartendaten in project.json ein, falls sie dort fehlen."""
    path = ROOT / "project.json"
    project = json.loads(path.read_text(encoding="utf-8"))
    assets = {a["id"] for a in project["assets"]}
    missing = [{"id": f"{name}-{kind}", "path": f"assets/geo/{name}{end}"} for kind, end in (("heightmap", ".png"), ("features", "_features.json"))
               if f"{name}-{kind}" not in assets]
    if not missing and f"levels/{name}.json" in project["levels"]:
        return
    project["assets"] += missing
    if f"levels/{name}.json" not in project["levels"]:
        project["levels"].append(f"levels/{name}.json")
    path.write_text(json.dumps(project, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def outcome():
    """Ob ein Ort gehalten oder gefallen ist, entscheidet das Spielmodul (journeymap.hpp); hier steht nur das Ende der Reise."""
    return [{"id": "win", "when": {"event": "variable", "source": "game.journey"}, "if": [{"variable": "game.journey", "compare": ">=", "value": 1}],
             "then": [{"do": "win", "text": "Das Horn schweigt. Das Vogtland atmet auf!"}]}]


if __name__ == "__main__":  # setzt die Plätze der Geschichte in schon gebaute Level
    for place in json.loads((ROOT / "assets/reise.json").read_text(encoding="utf-8"))["places"]:
        path = ROOT / f"levels/{place['id']}.json"
        if path.exists():
            data = json.loads(path.read_text(encoding="utf-8"))
            story_places(data)
            path.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
            print(place["id"], [o["transform"]["translation"] for o in data["authored"] if o["id"] in ("stumpf", "glocke")])
