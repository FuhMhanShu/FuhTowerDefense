#!/usr/bin/env python3
"""Import the BKG/geoBoundaries border and move existing quest anchors inside it.

Usage (on the committed terrain, no regeneration needed):
    python3 tools/land_border.py /path/to/geoBoundaries-DEU-ADM0.geojson
All stable quest, stop and spot identifiers are preserved. The nearest available
German settlement anchors are used as starting points for the relocation.
"""
import json
import math
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
SOURCE = "https://www.geoboundaries.org/data/snapshots/1c423398df24ddf6e730b116567d2181c9782778d0459c3f3b76ca2f9f12b6bc/gbOpen/DEU/ADM0/geoBoundaries-DEU-ADM0.geojson"


def mercator(latitude):
    return math.asinh(math.tan(math.radians(latitude)))


def clip(poly, axis, edge, sign):
    """Clip the national polygon against one edge of the buffered world."""
    result = []
    for first, second in zip(poly[-1:] + poly[:-1], poly):
        a = (first[axis] - edge) * sign >= 0
        b = (second[axis] - edge) * sign >= 0
        if a != b:
            share = (edge - first[axis]) / (second[axis] - first[axis])
            result.append(tuple(first[i] + share * (second[i] - first[i]) for i in range(2)))
        if b:
            result.append(second)
    return result


def inside(point, polygon):
    x, z = point
    return sum((a[1] > z) != (b[1] > z)
               and x < a[0] + (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1])
               for a, b in zip(polygon[-1:] + polygon[:-1], polygon)) % 2 == 1


def write_json(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def main():
    land_path = ASSETS / "land.json"
    land = json.loads(land_path.read_text())
    projection = land["projection"]
    size = land["size"]
    width, depth = land["columns"] * size, land["rows"] * size
    def world(lon, lat):
        return ((lon - projection["lonOrigin"]) / projection["lonPerMeter"],
                (mercator(lat) - projection["mercatorOrigin"]) / projection["mercatorPerMeter"])
    def geographic(x, z):
        return [round(projection["lonOrigin"] + x * projection["lonPerMeter"], 9),
                round(math.degrees(math.atan(math.sinh(projection["mercatorOrigin"] + z * projection["mercatorPerMeter"]))), 9)]

    raw = json.loads(Path(sys.argv[1]).read_text())
    germany = next(f for f in raw["features"] if f["properties"]["shapeISO"] == "DEU")
    mainland = max(germany["geometry"]["coordinates"], key=lambda p: len(p[0]))[0]
    polygon = [world(*point[:2]) for point in mainland]
    for axis, edge, sign in ((0, -100, 1), (0, width + 100, -1), (1, -100, 1), (1, depth + 100, -1)):
        polygon = clip(polygon, axis, edge, sign)
    write_json(ASSETS / "land-grenze.json", {
        "source": SOURCE, "license": "dl-de/by-2-0", "provider": "GeoBasis-DE / Bundesamt für Kartographie und Geodäsie (BKG), 2021; via geoBoundaries",
        "changes": "Auf das Spielgebiet zugeschnitten; Koordinaten gerundet.",
        "polygon": [geographic(*point) for point in polygon],
    })

    def allows(point):
        x, z = point
        return 2 < x < width - 2 and 2 < z < depth - 2 and inside(point, polygon)
    def safe(point, radius=12):
        return all(allows((point[0] + dx, point[1] + dz)) for dx, dz in
                   ((0, 0), (radius, 0), (-radius, 0), (0, radius), (0, -radius)))
    def section(x, z):
        return f"land-{int(x // size):02}{int(z // size):02}"
    def center(level):
        return ((int(level[5:7]) + .5) * size, (int(level[7:9]) + .5) * size)

    paths = {level: ROOT / "levels" / f"{level}.json" for level in land["low"]}
    levels = {level: json.loads(path.read_text()) for level, path in paths.items()}
    anchors = {}
    for level, doc in levels.items():
        mx, mz = center(level)
        for obj in doc["authored"]:
            x, _, z = obj["transform"]["translation"]
            if obj["id"] not in ("spawn", "kamera", "held"):
                anchors[obj["id"]] = (level, obj, (mx + x, mz + z))
    changed = set()
    heights = {}
    def height(level, x, z):
        if level not in heights:
            meta = json.loads((ASSETS / "geo" / f"{level}.json").read_text())
            heights[level] = (Image.open(ASSETS / "geo" / f"{level}.png"), meta)
        image, meta = heights[level]
        mx, mz = center(level)
        # 800 m terrain, its 80 m rim, 2 m height samples.
        px, pz = round((x - mx + 400) / 2), round((z - mz + 400) / 2)
        return image.getpixel((px, pz)) * (meta["maxMeters"] - meta["minMeters"]) / 65535 + meta["minMeters"]
    def move_anchor(identifier, point):
        old_level, obj, _ = anchors[identifier]
        x, z = point
        new_level = section(x, z)
        mx, mz = center(new_level)
        levels[old_level]["authored"].remove(obj)
        obj["transform"]["translation"] = [round(x - mx, 1), round(height(new_level, x, z), 2), round(z - mz, 1)]
        levels[new_level]["authored"].append(obj)
        levels[new_level]["world"]["landscape"]["pads"].append({"x": round(x-mx, 1), "z": round(z-mz, 1), "radius": 3.4})
        changed.update((old_level, new_level))
        anchors[identifier] = (new_level, obj, point)

    # Select positions around existing reachable German villages and spots, not
    # a random point on the border (which could be on a steep slope or in water).
    german = [s for s in land["stops"] if safe((s["x"], s["z"]), 25)]
    occupied = [point for _, _, point in anchors.values() if allows(point)]
    candidates = []
    for stop in german:
        for radius in (12, 18, 24, 32, 40, 50):
            for angle in range(0, 360, 30):
                point = (round(stop["x"] + radius * math.cos(math.radians(angle)), 1),
                         round(stop["z"] + radius * math.sin(math.radians(angle)), 1))
                if safe(point, 18) and min(point[0] % size, size - point[0] % size, point[1] % size, size - point[1] % size) > 20:
                    level = section(*point)
                    y = height(level, *point)
                    if max(abs(height(level, point[0]+dx, point[1]+dz)-y) for dx,dz in ((4,0),(-4,0),(0,4),(0,-4))) <= 1.4:
                        candidates.append((point, stop))
    def choose(old):
        # Exclude existing props, quest anchors and earlier moves.
        for point, stop in sorted(candidates, key=lambda p: math.dist(p[0], old)):
            if all(math.dist(point, other) >= 8 for other in occupied if abs(point[0]-other[0]) < 8 and abs(point[1]-other[1]) < 8):
                occupied.append(point)
                return point, stop
        raise RuntimeError(f"No safe relocation near {old}")

    renamed = {}
    relocated_stops = []
    for stop in land["stops"]:
        identifier = stop["id"]
        group = [key for key in anchors if key == identifier or key == identifier + "-bogen"
                 or (key.startswith(identifier + "-") and key[len(identifier)+1:].isdigit())]
        if all(allows(anchors[key][2]) for key in group) and allows((stop["x"], stop["z"])) and ("gate" not in stop or allows(stop["gate"])):
            continue
        old = (stop["x"], stop["z"])
        point, nearest = choose(old)
        if not stop.get("place") and not stop.get("way"):
            renamed[identifier] = nearest["name"]
            stop["name"] = nearest["name"]
            if "mill" in stop:
                stop.pop("mill")
                stop.pop("wheel", None)
        stop["x"], stop["z"] = point
        if identifier in anchors:
            move_anchor(identifier, point)
        for key in group:
            if key == identifier:
                continue
            target, _ = choose(anchors[key][2])
            # All quest-giver anchors of a settlement must remain in its section.
            if section(*target) != section(*point) or math.dist(target, point) > 90:
                target = (round(point[0]+3*(1+group.index(key)),1), point[1])
                assert safe(target) and section(*target) == section(*point)
            move_anchor(key, target)
            if key == identifier + "-bogen":
                stop["gate"] = list(target)
        at = stop.get("gate", point)
        stop["y"] = round(height(section(*at), *at) + land["low"][section(*at)], 2)
        relocated_stops.append(identifier)
    moved_spots = []
    for spot in land["spots"]:
        old = (spot["x"], spot["z"])
        if allows(old):
            continue
        point, nearest = choose(old)
        # Regression from the full nav-grid land test: the automatically
        # chosen point for this pack stood on unwalkable scenery. This nearby
        # walkable grid centre was measured in the existing terrain.
        if spot["id"] == "rudel-33":
            point = (3999.3, 5982.3)
            assert allows(point)
        move_anchor(spot["id"], point)
        spot["x"], spot["z"] = point
        renamed[spot["id"]] = nearest["name"]
        moved_spots.append(spot["id"])
    tasks_path = ASSETS / "auftraege.json"
    tasks = json.loads(tasks_path.read_text())
    for task in tasks["tasks"]:
        if task["target"] in renamed:
            task["near"] = renamed[task["target"]]
    for level in sorted(changed):
        paths[level].write_text(json.dumps(levels[level], ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    # Match the existing compact generated format and keep the diff focused.
    land_path.write_text(json.dumps(land, ensure_ascii=False, separators=(",", ":")).replace('{"id"', '\n{"id"') + "\n", encoding="utf-8")
    tasks_path.write_text(json.dumps(tasks, ensure_ascii=False, separators=(",", ":")).replace('{"id"', '\n{"id"') + "\n", encoding="utf-8")
    print(f"{len(relocated_stops)} stops, {len(moved_spots)} spots, {len(changed)} sections relocated")


if __name__ == "__main__":
    main()
