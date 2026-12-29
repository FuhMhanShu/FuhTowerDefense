#!/usr/bin/env python3
"""Baut die offene Welt: das ganze Vogtland im Maßstab 1:8, geteilt in begehbare Abschnitte.

    python3 tools/make_land.py --roh ORDNER [--bild karte.png] [--nur land-0305 …]

ORDNER enthält vogtland/vogtland.png, vogtland.json und region.json.gz (geo-raw, siehe docs/concepts/offene-welt.md).
Schreibt levels/land-SSZZ.json, assets/geo/land-SSZZ.png/.json/_features.json und assets/land.json. Gleiche Daten, gleiches Ergebnis.

Alles entsteht zuerst einmal für das ganze Land in gemeinsamen Metern (x nach Osten, z nach Süden) und wird dann zugeschnitten.
Jeder Abschnitt ist 640 m breit und zeigt ringsum 80 m seiner Nachbarn: Beim Wechsel steht dort genau dasselbe.
"""
import argparse
import gzip
import json
import math
from pathlib import Path

import cv2
import numpy as np
from PIL import Image
from scipy import ndimage
from skimage.graph import MCP_Geometric
from skimage.morphology import skeletonize

ROOT = Path(__file__).resolve().parents[1]
SCALE, UP = 8.0, 4.0             # waagerecht und senkrecht so viel kleiner als in echt: Berge bleiben Berge
CORE, RIM, CELL = 640, 80, 2     # Meter
FULL = CORE + 2 * RIM
HEIGHTS = "Terrain Tiles (AWS Open Data, Mapzen/Tilezen): SRTM, EU-DEM and others, see https://github.com/tilezen/joerd/blob/master/docs/attribution.md; verkleinert"
OSM = "(c) OpenStreetMap contributors, ODbL (https://www.openstreetmap.org/copyright), verkleinert und vereinfacht"
MODERN = ("talsperre", "stausee", "speicher")  # gab es im Mittelalter nicht
rng = np.random.default_rng(1288)


def chaikin(points, rounds=2):
    for _ in range(rounds):
        out = [points[0]]
        for a, b in zip(points, points[1:]):
            out += [(a[0] * .75 + b[0] * .25, a[1] * .75 + b[1] * .25), (a[0] * .25 + b[0] * .75, a[1] * .25 + b[1] * .75)]
        points = out + [points[-1]]
    return points


def simplified(points, tolerance):
    line = np.array(points, np.float32).reshape(-1, 1, 2)
    return [(float(p[0][0]), float(p[0][1])) for p in cv2.approxPolyDP(line, tolerance, False)]


def resampled(points, step):
    out, left = [points[0]], step
    for a, b in zip(points, points[1:]):
        d, at = math.dist(a, b), left
        while at < d:
            out.append((a[0] + (b[0] - a[0]) * at / d, a[1] + (b[1] - a[1]) * at / d))
            at += step
        left = at - d
    return out + [points[-1]]


def clipped(points, half, middle):
    """Stücke eines Linienzugs im Quadrat, in dessen Koordinaten."""
    pieces, piece = [], []
    for a, b in zip(points, points[1:]):
        a, b = (a[0] - middle[0], a[1] - middle[1]), (b[0] - middle[0], b[1] - middle[1])
        t0, t1, dx, dz = 0.0, 1.0, b[0] - a[0], b[1] - a[1]
        for p, q in ((-dx, a[0] + half), (dx, half - a[0]), (-dz, a[1] + half), (dz, half - a[1])):
            if p == 0:
                if q < 0:
                    t0 = 2
            elif p < 0:
                t0 = max(t0, q / p)
            else:
                t1 = min(t1, q / p)
        if t0 >= t1:
            if len(piece) > 1:
                pieces.append(piece)
            piece = []
            continue
        start, end = (a[0] + dx * t0, a[1] + dz * t0), (a[0] + dx * t1, a[1] + dz * t1)
        if not piece:
            piece = [start]
        piece.append(end)
        if t1 < 1:
            pieces.append(piece)
            piece = []
    if len(piece) > 1:
        pieces.append(piece)
    return pieces


class Land:
    def __init__(self, raw, places):
        info = json.loads((raw / "vogtland/vogtland.json").read_text(encoding="utf-8"))
        west, south, east, north = info["bbox"]
        wide, high = info["width"], info["height"]
        mercator = lambda lat: math.log(math.tan(math.pi / 4 + math.radians(lat) / 2))
        top, bottom = mercator(north), mercator(south)
        self.per = info["metersPerPixel"] / SCALE
        self.pixel = lambda lon, lat: ((lon - west) / (east - west) * (wide - 1), (top - mercator(lat)) / (top - bottom) * (high - 1))
        real = np.asarray(Image.open(raw / "vogtland/vogtland.png")).astype(np.float32) / 65535 * (info["maxMeters"] - info["minMeters"]) / UP
        at = {p["id"]: self.pixel(p["lon"], p["lat"]) for p in places}
        xs, zs = [p[0] * self.per for p in at.values()], [p[1] * self.per for p in at.values()]
        self.columns, self.rows = math.ceil((max(xs) - min(xs) + 300) / CORE), math.ceil((max(zs) - min(zs) + 300) / CORE)
        # Gemeinsamer Nullpunkt: linke obere Ecke des ersten Abschnitts, die Orte liegen in der Mitte
        self.west = (min(xs) + max(xs) - self.columns * CORE) / 2
        self.north = (min(zs) + max(zs) - self.rows * CORE) / 2
        self.wide, self.deep = self.columns * CORE, self.rows * CORE
        # Inverse of the terrain projection; all map pins use these same coordinates.
        lon_per_meter = (east - west) / ((wide - 1) * self.per)
        mercator_per_meter = -(top - bottom) / ((high - 1) * self.per)
        self.projection = {"lonOrigin": west + self.west * lon_per_meter,
                           "lonPerMeter": lon_per_meter,
                           "mercatorOrigin": top + self.north * mercator_per_meter,
                           "mercatorPerMeter": mercator_per_meter}
        self.shape = (self.deep + 2 * RIM) // CELL + 1, (self.wide + 2 * RIM) // CELL + 1
        gz, gx = np.mgrid[0:self.shape[0], 0:self.shape[1]].astype(np.float32)
        smooth = cv2.GaussianBlur(real, (0, 0), 1.3)
        self.height = cv2.remap(smooth, (gx * CELL - RIM + self.west) / self.per, (gz * CELL - RIM + self.north) / self.per, cv2.INTER_CUBIC, borderMode=cv2.BORDER_REPLICATE)
        self.height = np.round((self.height - self.height.min()) * 20) / 20  # 5 cm genügen
        sz, sx = np.gradient(self.height, CELL)
        self.slope = np.hypot(sx, sz)
        self.places = {k: self.world(*p) for k, p in at.items()}

    def world(self, px, pz):
        return px * self.per - self.west, pz * self.per - self.north

    def geo(self, points):
        return [self.world(*self.pixel(*p)) for p in points]

    def cell(self, x, z):
        return int(np.clip(round((z + RIM) / CELL), 0, self.shape[0] - 1)), int(np.clip(round((x + RIM) / CELL), 0, self.shape[1] - 1))

    def inside(self, x, z, more=0):
        return -RIM - more < x < self.wide + RIM + more and -RIM - more < z < self.deep + RIM + more

    def drawn(self, lines, width=1, closed=False):
        image = np.zeros(self.shape, np.uint8)
        paths = [np.round((np.array(l) + RIM) / CELL * 16).astype(np.int32).reshape(-1, 1, 2) for l in lines]
        if closed:
            for p in paths:
                cv2.fillPoly(image, [p], 1, shift=4)
        else:
            cv2.polylines(image, paths, False, 1, width, cv2.LINE_8, 4)
        return image

    def distance(self, mask):
        return cv2.distanceTransform((mask == 0).astype(np.uint8), cv2.DIST_L2, 5) * CELL


def network(land, lines, water):
    """Straßennetz neu verlegt: folgt den echten Straßen, meidet Wasser und Hänge, quert Flüsse geradewegs."""
    mask = land.drawn(lines, 1)
    mask = cv2.morphologyEx(cv2.dilate(mask, np.ones((3, 3), np.uint8)), cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (9, 9)))
    bones = skeletonize(mask > 0)
    around = cv2.filter2D(bones.astype(np.uint8), -1, np.ones((3, 3), np.uint8), borderType=cv2.BORDER_CONSTANT) * bones
    crossing = around > 3
    labels, count = ndimage.label(crossing, np.ones((3, 3)))
    middles = [(int(round(a)), int(round(b))) for a, b in ndimage.center_of_mass(crossing, labels, range(1, count + 1))]
    pieces, pieceCount = ndimage.label(bones & ~crossing, np.ones((3, 3)))
    grown = cv2.dilate(np.where(crossing, labels, 0).astype(np.float32), np.ones((3, 3), np.uint8)).astype(int)
    # Knoten aus dem Wasser schieben
    dry = water > 9
    nearest = ndimage.distance_transform_edt(~dry, return_distances=False, return_indices=True)
    out = lambda p: (int(nearest[0][p]), int(nearest[1][p]))
    edges = []
    for number, box in enumerate(ndimage.find_objects(pieces), 1):
        part = pieces[box] == number
        cells = np.argwhere(part) + (box[0].start, box[1].start)
        ends = [tuple(c) for c in cells if around[tuple(c)] <= 2]
        nodes = sorted({int(grown[tuple(c)]) for c in cells if grown[tuple(c)] > 0})
        if len(nodes) >= 2:
            start, end = middles[nodes[0] - 1], middles[nodes[-1] - 1]
        elif len(nodes) == 1 and ends:
            free = max(ends, key=lambda c: math.dist(c, middles[nodes[0] - 1]))
            if len(cells) < 14 and land.inside(free[1] * CELL - RIM, free[0] * CELL - RIM, -20):
                continue  # Stummel
            start, end = middles[nodes[0] - 1], free
        elif len(ends) >= 2:
            start, end = ends[0], max(ends, key=lambda c: math.dist(c, ends[0]))
        else:
            continue
        if len(cells) >= 4 or len(nodes) >= 2:
            edges.append((out(start), out(end), cells))
    cost0 = 1 + 14 * land.slope ** 1.5 + 60 * (water < 0.5) + 4 * np.clip(1 - water / 9, 0, 1)
    roads, used = [], np.zeros(land.shape, bool)
    for start, end, cells in sorted(edges, key=lambda e: -len(e[2])):
        roads.append(routed(land, cost0, used, start, end, np.vstack([cells, [start], [end]])))
    return [r for r in roads if r]


def routed(land, cost0, used, start, end, along=None):
    if start == end:
        return None
    cells = np.array([start, end]) if along is None else along
    low, high = np.maximum(cells.min(0) - 30, 0), np.minimum(cells.max(0) + 31, land.shape)
    window = (slice(low[0], high[0]), slice(low[1], high[1]))
    cost = cost0[window].copy()
    if along is not None:
        away = np.ones(cost.shape, np.uint8)
        away[along[:, 0] - low[0], along[:, 1] - low[1]] = 0
        cost += .10 * cv2.distanceTransform(away, cv2.DIST_L2, 5)
    cost[used[window]] *= .5  # lieber eine Straße mitbenutzen als eine zweite daneben
    search = MCP_Geometric(cost)
    search.find_costs([tuple(np.array(start) - low)], [tuple(np.array(end) - low)])
    path = np.array(search.traceback(tuple(np.array(end) - low))) + low
    fresh = ~used[path[:, 0], path[:, 1]]
    used[path[:, 0], path[:, 1]] = True
    if not fresh.any():
        return None
    first, last = int(np.argmax(fresh)), len(fresh) - int(np.argmax(fresh[::-1]))
    path = path[max(0, first - 1):last + 1]
    if len(path) < 2:
        return None
    return [(p[1] * CELL - RIM, p[0] * CELL - RIM) for p in path]


def watermills(land, rivers, paved, wet, settled, cost0, tracks):
    """Mühlen am Ufer: das Rad im Wasser, die Tür zum Land, dazu ein Weg zur nächsten Straße."""
    mills = []
    options = []
    for r in rivers:
        line = resampled(r["points"], 6.0)
        for n in range(3, len(line) - 3):
            a, b = line[n - 2], line[n + 2]
            length = math.dist(a, b)
            if length < 22:  # nur an geraden Stellen, sonst steht das Haus im Fluss
                continue
            ux, uz = (b[0] - a[0]) / length, (b[1] - a[1]) / length
            for side in (-1, 1):
                nx, nz = -uz * side, ux * side  # vom Wasser weg
                away = r["width"] / 2 + 4.0
                x, z = line[n][0] + nx * away, line[n][1] + nz * away
                door = (x + nx * 9, z + nz * 9)
                if not (30 < x < land.wide - 30 and 30 < z < land.deep - 30) or min(abs((v + CORE / 2) % CORE - CORE / 2) for v in (x, z)) < 24:
                    continue
                cell, front = land.cell(x, z), land.cell(*door)
                levels = [land.height[land.cell(x + ux * i + nx * k, z + uz * i + nz * k)] for i in (-6, 0, 6) for k in (-3, 4, 10)]
                near = paved[front]
                if not 9 < near < 70 or paved[cell] < 12 or max(levels) - min(levels) > 2.2 or wet[front] < 7:
                    continue
                options.append((max(levels) - min(levels) + abs(near - 22) * .03 + rng.uniform(0, .6), x, z, nx, nz, door))
    for _, x, z, nx, nz, door in sorted(options):
        if any(math.dist((x, z), m["house"]) < 420 for m in mills) or any(math.dist((x, z), (s["x"], s["z"])) < 60 for s in settled if s["size"]):
            continue
        village = min((s for s in settled if s["size"]), key=lambda s: math.dist((x, z), (s["x"], s["z"])))
        used = land.drawn(tracks) > 0
        away, near = ndimage.distance_transform_edt(paved > 1, return_indices=True)
        start = land.cell(*door)
        path = routed(land, cost0, used, start, (int(near[0][start]), int(near[1][start])))
        if path:
            tracks.append(path)
        mills.append({"id": f"muehle-{len(mills) + 1}", "mill": True, "name": "Mühle bei " + village["name"], "x": door[0], "z": door[1], "size": 0, "house": (x, z), "face": math.atan2(nx, nz)})
    return mills


def footbridges(land, rivers, paved, mills):
    """Wo weit und breit keine Brücke ist, führt ein Steg hinüber: Kein Fluss soll zum langen Umweg werden."""
    piers = []
    for r in rivers:
        line = resampled(r["points"], 4.0)
        near = np.array([paved[land.cell(*p)] for p in line])
        crossings = [i for i in range(len(line)) if near[i] < 3]
        while True:
            gaps = sorted(((b - a, a, b) for a, b in zip([0] + crossings, crossings + [len(line) - 1])), reverse=True)
            if not gaps or gaps[0][0] * 4 < 190:
                break
            _, a, b = gaps[0]
            best = None
            for i in range(a + (b - a) // 3, b - (b - a) // 3 + 1):
                p, q = line[max(0, i - 2)], line[min(len(line) - 1, i + 2)]
                length = math.dist(p, q) or 1
                nx, nz = -(q[1] - p[1]) / length, (q[0] - p[0]) / length
                reach = r["width"] / 2 + 10
                ends = [(line[i][0] + s * nx * reach, line[i][1] + s * nz * reach) for s in (-1, 1)]
                banks = [land.height[land.cell(line[i][0] + s * nx * k, line[i][1] + s * nz * k)] for s in (-1, 1) for k in (r["width"] / 2 + 2, reach)]
                cost = max(banks) - min(banks) + 3 * (min(paved[land.cell(*e)] for e in ends) < 6) + 9 * any(math.dist(line[i], m["house"]) < 30 for m in mills) + .5 * abs(length - 16)
                if best is None or cost < best[0]:
                    best = (cost, i, ends)
            if best is None:
                break
            crossings = sorted(crossings + [best[1]])
            if best[0] < 5 and all(land.inside(*e) for e in best[2]):
                piers.append(best[2])
    return piers


def smoothRoad(points):
    return simplified(chaikin(simplified(points, 2.2)), .35)


def main():
    args = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    args.add_argument("--roh", type=Path, required=True)
    args.add_argument("--bild", type=Path)
    args.add_argument("--nur", nargs="*", default=[])
    args.add_argument("--ohne", action="store_true", help="nur das Übersichtsbild")
    args = args.parse_args()
    journey = json.loads((ROOT / "assets/reise.json").read_text(encoding="utf-8"))
    land = Land(args.roh, journey["places"])
    region = json.load(gzip.open(args.roh / "vogtland/region.json.gz", "rt", encoding="utf-8"))
    print(f"{land.columns} x {land.rows} Abschnitte, {land.wide / 1000:.1f} x {land.deep / 1000:.1f} km, Höhen bis {land.height.max():.0f} m")

    # Wasser
    rivers = []
    for r in region["rivers"]:
        points = land.geo(r["points"])
        if not any(land.inside(*p, 50) for p in points):
            continue
        name = r.get("name", "")
        rivers.append({"name": name, "width": 8.0 if "Elster" in name else 5.0, "points": simplified(chaikin(simplified(points, 1.5), 1), .5)})
    # Aus vielen Stücken je Fluss lange Züge machen
    merged = []
    for name in sorted({r["name"] for r in rivers}):
        lines = [r["points"] for r in rivers if r["name"] == name]
        width = next(r["width"] for r in rivers if r["name"] == name)
        joined = True
        while joined:
            joined = False
            for i in range(len(lines)):
                for k in range(len(lines)):
                    if i != k and lines[i] and lines[k] and math.dist(lines[i][-1], lines[k][0]) < 3:
                        lines[i] = lines[i] + lines[k][1:]
                        lines[k] = None
                        joined = True
            lines = [l for l in lines if l]
        merged += [{"name": name, "width": width, "points": l} for l in lines if sum(math.dist(a, b) for a, b in zip(l, l[1:])) > 60]
    rivers = merged
    wet = np.full(land.shape, 1e9, np.float32)
    for width in (5.0, 8.0):
        wet = np.minimum(wet, land.distance(land.drawn([r["points"] for r in rivers if r["width"] == width])) - width / 2)
    lakes = []
    for l in region["lakes"]:
        name = l.get("name", "") if isinstance(l, dict) else ""
        if any(m in name.lower() for m in MODERN):
            continue
        for ring in l["rings"] if isinstance(l, dict) else [l]:
            points = land.geo(ring)
            area = abs(sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(points, points[1:] + points[:1]))) / 2
            if 120 < area < 5000 and all(land.inside(*p) for p in points):
                lakes.append({"name": name, "ring": points})
    if lakes:
        wet = np.minimum(wet, land.distance(land.drawn([l["ring"] for l in lakes], closed=True)))

    # Straßen
    lines = [p for p in (land.geo(r["points"]) for r in region["roads"]) if any(land.inside(*q) for q in p)]
    roads = network(land, lines, wet)
    cost0 = 1 + 14 * land.slope ** 1.5 + 60 * (wet < 0.5) + 4 * np.clip(1 - wet / 9, 0, 1)
    used = land.drawn(roads) > 0

    # Orte und Dörfer: die größten zuerst, mit Abstand
    settled = [{"id": "tor-" + k, "place": k, "name": next(p["name"] for p in journey["places"] if p["id"] == k), "x": x, "z": z, "size": 13} for k, (x, z) in land.places.items()]
    ways = [{"id": "weg-" + w["id"], "way": w["id"], "name": w["name"], "x": 0, "z": 0, "size": 0} for w in journey["ways"]]
    for w, raw in zip(ways, journey["ways"]):
        w["x"], w["z"] = land.geo([(raw["lon"], raw["lat"])])[0]
    settled += ways
    people = lambda p: int(p["people"]) if str(p.get("people") or "").isdigit() else 0
    kinds = {"city": 0, "town": 0, "village": 1, "suburb": 3, "hamlet": 2}
    known = {s["name"] for s in settled}
    candidates = sorted((p for p in region["places"] if p["kind"] in kinds and p.get("name")), key=lambda p: (kinds[p["kind"]], -people(p), p["name"]))
    for p in candidates:
        x, z = land.geo([p["at"]])[0]
        if not (24 < x < land.wide - 24 and 24 < z < land.deep - 24) or p["name"] in known or any(c.isdigit() for c in p["name"]):
            continue
        reach = 200 if kinds[p["kind"]] < 2 else 250
        if any(math.dist((x, z), (s["x"], s["z"])) < reach for s in settled):
            continue
        known.add(p["name"])
        settled.append({"id": f"dorf-{len(settled) - len(ways) - len(land.places) + 1}", "name": p["name"], "x": x, "z": z,
                        "size": 12 if kinds[p["kind"]] == 0 else int(np.clip(5 + people(p) / 120, 5, 10))})
    # Jeder Mittelpunkt liegt trocken, flach und an einer Straße; sonst führt ein Weg hin
    tracks, index = [], ndimage.distance_transform_edt(~used, return_distances=True, return_indices=True)
    for s in settled:
        i, k = land.cell(s["x"], s["z"])
        reach = 28 if s["size"] else 12
        area = (slice(max(0, i - reach), i + reach + 1), slice(max(0, k - reach), k + reach + 1))
        gz, gx = np.mgrid[area]
        # Nicht an der Naht: Ein Dorf soll ganz in einen Abschnitt passen
        seam = np.minimum(np.abs((gx * CELL - RIM + CORE / 2) % CORE - CORE / 2), np.abs((gz * CELL - RIM + CORE / 2) % CORE - CORE / 2))
        value = 30 * cv2.blur(land.slope[area].astype(np.float32), (9, 9))
        value = value + 40 * (wet[area] < 16) + .12 * np.hypot(gz - i, gx - k) + np.abs(index[0][area] * CELL - (0 if s["size"] else 14)) * .1 + 20 * (seam < 34)
        best = np.unravel_index(np.argmin(value), value.shape)
        cell = (int(gz[best]), int(gx[best]))
        s["x"], s["z"] = cell[1] * CELL - RIM, cell[0] * CELL - RIM
        if index[0][cell] * CELL > 5:
            goal = (int(index[1][0][cell]), int(index[1][1][cell]))
            path = routed(land, cost0, used, cell, goal)
            if path:
                tracks.append(path)
    print(len(roads), "Straßen,", len(tracks), "Wege,", len(settled), "Orte und Dörfer,", len(rivers), "Flüsse,", len(lakes), "Teiche")
    # Alles muss zusammenhängen: Inseln im Netz bekommen einen Weg zur Hauptstraße
    for _ in range(40):
        labels, count = ndimage.label(land.drawn(roads + tracks, 2) > 0, np.ones((3, 3)))
        sizes = ndimage.sum_labels(np.ones(land.shape), labels, range(1, count + 1))
        main_ = 1 + int(np.argmax(sizes))
        wanted = {int(labels[land.cell(s["x"], s["z"])]) for s in settled} - {0, main_}
        if not wanted:
            break
        away, near = ndimage.distance_transform_edt(labels != main_, return_indices=True)
        for part in sorted(wanted):
            cells = np.argwhere(labels == part)
            start = tuple(int(v) for v in cells[np.argmin(away[cells[:, 0], cells[:, 1]])])
            path = routed(land, cost0, np.zeros(land.shape, bool), start, (int(near[0][start]), int(near[1][start])))
            if path:
                tracks.append(path)
    else:
        print("Nicht alles hängt zusammen")
    mills = watermills(land, rivers, land.distance(land.drawn(roads + tracks)), wet, settled, cost0, tracks)
    settled += mills
    piers = footbridges(land, rivers, land.distance(land.drawn(roads + tracks)), mills)
    print(len(mills), "Wassermühlen,", len(piers), "Stege")
    roads, tracks = [smoothRoad(r) for r in roads], [smoothRoad(t) for t in tracks] + piers
    paved = land.distance(land.drawn(roads + tracks))

    # Häuser an den Straßen, Giebel oder Traufe zur Straße
    blocked = (paved < 4.2) | (wet < 5)
    houses, churches = [], []

    def stand(x, z, width, depth, turn, margin, steep):
        c, s = math.cos(turn), math.sin(turn)
        corners = [(x + c * a * width / 2 - s * b * depth / 2, z + s * a * width / 2 + c * b * depth / 2) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        cells = [land.cell(x + c * a * (width / 2 + margin) - s * b * (depth / 2 + margin), z + s * a * (width / 2 + margin) + c * b * (depth / 2 + margin))
                 for a in np.linspace(-1, 1, 7) for b in np.linspace(-1, 1, 7)]
        rows, columns = np.array(cells).T
        if blocked[rows, columns].any():
            return None
        levels = land.height[rows, columns]
        if levels.max() - levels.min() > steep:
            return None
        return corners

    def take(corners):
        cv2.fillPoly(shade := np.zeros(land.shape, np.uint8), [np.round((np.array(corners) + RIM) / CELL).astype(np.int32)], 1)
        blocked[shade > 0] = True

    for m in mills:
        c, t = math.cos(m["face"]), math.sin(m["face"])
        take([(m["house"][0] + c * a * 7 + t * b * 6, m["house"][1] - t * a * 7 + c * b * 6) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
    clear = land.distance((paved < 1).astype(np.uint8))
    gz_, gx_ = np.gradient(cv2.GaussianBlur(clear, (0, 0), 1.5))
    for s in settled:
        if not s["size"]:
            continue
        x0, z0 = s["x"], s["z"]
        i, k = land.cell(x0, z0)
        blocked[max(0, i - 4):i + 5, max(0, k - 4):k + 5] = True  # der Dorfplatz bleibt frei
        if s["size"] >= 9:
            for _ in range(200):
                a, r = rng.uniform(0, 2 * math.pi), rng.uniform(16, 34)
                corners = stand(x0 + r * math.cos(a), z0 + r * math.sin(a), 20, 9, 0, 3, 3)
                if corners:
                    take(corners)
                    churches.append(corners)
                    break
        found = 0
        for tries in range(900):
            r = 9 + 52 * (tries / 900) ** .7 + rng.uniform(0, 8)
            a = rng.uniform(0, 2 * math.pi)
            x, z = x0 + r * math.cos(a), z0 + r * math.sin(a)
            cell = land.cell(x, z)
            near = paved[cell]
            if near > (15 if tries < 500 else 40):
                continue
            width, depth = rng.uniform(8, 14), rng.uniform(7.5, 9.5)
            turn = math.atan2(gz_[cell], gx_[cell]) + math.pi / 2  # Traufe zur Straße
            if tries < 500:  # an die Straße rücken
                push = depth / 2 + 5.4 - near
                x, z = x + push * gx_[cell] / (math.hypot(gx_[cell], gz_[cell]) + 1e-6), z + push * gz_[cell] / (math.hypot(gx_[cell], gz_[cell]) + 1e-6)
            corners = stand(x, z, width, depth, turn, 1.6 if tries < 700 else .8, 2.6 if tries < 700 or found > 2 else 4.5)
            if corners:
                take(corners)
                houses.append(("shed" if rng.random() < .15 else "house", corners))
                found += 1
                if found >= s["size"]:
                    break
        s["houses"] = found
    built = land.distance(blocked & (paved >= 4.2) & (wet >= 5))
    print(len(houses), "Häuser,", len(churches), "Kirchen, kleinstes Dorf:", min(s["houses"] for s in settled if s["size"]))

    # Wald, Felder
    forest = [land.geo(r) for r in (ring for f in region["forest"] for ring in (f["rings"] if isinstance(f, dict) else [f]))]
    forest = [f for f in forest if any(land.inside(*p) for p in f)]
    wood = land.drawn(forest, closed=True)
    towns = np.ones(land.shape, np.uint8)
    for s in settled:
        towns[land.cell(s["x"], s["z"])] = 0
    town = cv2.distanceTransform(towns, cv2.DIST_L2, 5) * CELL
    fields, crops = [], ["strips"] * 5 + ["wheat", "wheat", "rye", "stubble", "flowers"]
    busy = (paved < 6) | (wet < 7) | (built < 5) | (land.slope > .16)
    for _ in range(26000):
        x, z = rng.uniform(0, land.wide), rng.uniform(0, land.deep)
        cell = land.cell(x, z)
        if busy[cell] or wood[cell] or not 30 < town[cell] < 190:
            continue
        width, length = rng.uniform(16, 34), rng.uniform(24, 50)
        turn = math.degrees(math.atan2(gx_[cell], gz_[cell])) + (0 if rng.random() < .7 else 90)
        c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
        rows, columns = np.array([land.cell(x + c * a * width / 2 + s * b * length / 2, z - s * a * width / 2 + c * b * length / 2)
                                  for a in np.linspace(-1.1, 1.1, 9) for b in np.linspace(-1.1, 1.1, 11)]).T
        if busy[rows, columns].any() or wood[rows, columns].any():
            continue
        corners = [(x + c * a * width / 2 + s * b * length / 2, z - s * a * width / 2 + c * b * length / 2) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        cv2.fillPoly(shade := np.zeros(land.shape, np.uint8), [np.round((np.array(corners) + RIM) / CELL).astype(np.int32)], 1)
        busy |= cv2.dilate(shade, np.ones((3, 3), np.uint8)) > 0
        fields.append({"crop": crops[int(rng.integers(len(crops)))], "x": round(x, 1), "z": round(z, 1), "width": round(width, 1), "length": round(length, 1),
                       "turn": round(float(turn) % 360, 1), "seed": int(rng.integers(1, 9999))})
    print(len(fields), "Felder")

    # Rudel der Untoten, Verstecke mit Beute: abseits der Dörfer, erreichbar, flach
    spots = []
    good = (wet > 9) & (built > 9) & (land.slope < .30) & (town > 75) & ~busy
    seam = lambda v: abs((v + CORE / 2) % CORE - CORE / 2)
    for kind, share, low, high, apart in (("rudel", 5.2, 7, 45, 95), ("truhe", 1.6, 25, 120, 160)):
        wanted, number = int(share * land.columns * land.rows), 0
        for _ in range(60000):
            x, z = rng.uniform(20, land.wide - 20), rng.uniform(20, land.deep - 20)
            cell = land.cell(x, z)
            if not good[cell] or not low < paved[cell] < high or seam(x) < 26 or seam(z) < 26:
                continue
            if any(math.dist((x, z), (s["x"], s["z"])) < (apart if s["kind"] == kind else 30) for s in spots):
                continue
            number += 1
            spots.append({"id": f"{kind}-{number}", "kind": kind, "x": round(x, 1), "z": round(z, 1), "wood": bool(wood[cell])})
            if number == wanted:
                break
    print({k: sum(s["kind"] == k for s in spots) for k in ("rudel", "truhe")})

    if args.bild:
        shade = np.clip(150 + 260 * (np.roll(land.height, 1, 1) - land.height + np.roll(land.height, 1, 0) - land.height) / CELL / 2, 40, 230)
        image = np.stack([shade * .82, shade * .95, shade * .62], -1)
        image[wood > 0] *= (.55, .78, .5)
        image[wet < 0] = (70, 120, 210)
        image = image.astype(np.uint8)
        put = lambda l, colour, width: cv2.polylines(image, [np.round((np.array(p) + RIM) / CELL).astype(np.int32) for p in l], False, colour, width, cv2.LINE_AA)
        put(roads, (235, 215, 150), 2)
        put(tracks, (190, 150, 95), 1)
        for _, h in houses:
            cv2.fillPoly(image, [np.round((np.array(h) + RIM) / CELL).astype(np.int32)], (170, 50, 40))
        for f in fields:
            cv2.circle(image, land.cell(f["x"], f["z"])[::-1], 6, (215, 200, 90), -1)
        for c in range(land.columns + 1):
            cv2.line(image, (land.cell(c * CORE, 0)[1], 0), (land.cell(c * CORE, 0)[1], land.shape[0]), (90, 90, 90), 1)
        for r in range(land.rows + 1):
            cv2.line(image, (0, land.cell(0, r * CORE)[0]), (land.shape[1], land.cell(0, r * CORE)[0]), (90, 90, 90), 1)
        for m in mills:
            cv2.circle(image, land.cell(*m["house"])[::-1], 7, (255, 140, 0), 2)
        for s in spots:
            cv2.circle(image, land.cell(s["x"], s["z"])[::-1], 4, (200, 0, 200) if s["kind"] == "rudel" else (255, 220, 0), -1)
        for s in settled:
            i, k = land.cell(s["x"], s["z"])
            text = s["name"].encode("latin-1", "ignore").decode("latin-1").translate(str.maketrans({"ä": "ae", "ö": "oe", "ü": "ue", "ß": "ss", "Ö": "Oe", "Ü": "Ue", "Ä": "Ae"}))
            cv2.putText(image, text, (k + 8, i), cv2.FONT_HERSHEY_SIMPLEX, .75 if "place" in s else .5, (255, 40, 40) if "place" in s else (255, 255, 255) if "way" not in s else (240, 90, 255), 2 if "place" in s else 1, cv2.LINE_AA)
        Image.fromarray(image).save(args.bild)
    if args.ohne:
        return
    write(land, args.nur, rivers, lakes, roads, tracks, houses, churches, forest, fields, spots, settled, wood, paved, wet, built, busy)


def polygon(ring, half, middle):
    """Fläche auf das Quadrat beschnitten (Sutherland-Hodgman)."""
    points = [(x - middle[0], z - middle[1]) for x, z in ring]
    for axis, sign in ((0, 1), (0, -1), (1, 1), (1, -1)):
        out = []
        for a, b in zip(points, points[1:] + points[:1]):
            da, db = half - sign * a[axis], half - sign * b[axis]
            if da >= 0:
                out.append(a)
            if (da >= 0) != (db >= 0):
                t = da / (da - db)
                out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
        points = out
        if len(points) < 3:
            return []
    return points


def with_bridges(land, line, wet):
    """Teilt eine Straße in Stücke, die über Wasser führen (dort steht eine Brücke), und den Rest."""
    points = resampled(line, 2.0)
    over = np.array([wet[land.cell(*p)] < 1.5 for p in points])
    over = ndimage.binary_dilation(over, iterations=2)
    runs, start = [], 0
    for i in range(1, len(points)):
        if over[i] != over[start] or i == len(points) - 1:
            runs.append((bool(over[start]), points[start:i + 1]))
            start = i
    return [(bridge, [p[0], p[-1]] if bridge else simplified(p, .3)) for bridge, p in runs if len(p) > 1]


def write(land, only, rivers, lakes, roads, tracks, houses, churches, forest, fields, spots, settled, wood, paved, wet, built, busy):
    pick = lambda options: options[int(rng.integers(len(options)))]
    clear = land.distance((paved < 1).astype(np.uint8))
    gz, gx = np.gradient(cv2.GaussianBlur(clear, (0, 0), 1.5))
    facing = lambda cell: math.degrees(math.atan2(-gx[cell], -gz[cell])) % 360  # Blick zur Straße
    scenery, taken = [], [(s["x"], s["z"]) for s in spots]

    def near(x, z, low, high, test, tries=250, apart=3.0):
        """Freie Stelle im Abstand low bis high, die `test` besteht."""
        for _ in range(tries):
            a, r = rng.uniform(0, 2 * math.pi), rng.uniform(low, high)
            px, pz = x + r * math.cos(a), z + r * math.sin(a)
            cell = land.cell(px, pz)
            if test(cell) and all(math.dist((px, pz), t) > apart for t in taken):
                return px, pz, cell
        return None

    field = np.zeros(land.shape, np.uint8)  # Felder mit ihrer ganzen Fläche
    for f in fields:
        c, s = math.cos(math.radians(f["turn"])), math.sin(math.radians(f["turn"]))
        corners = [(f["x"] + c * a * f["width"] / 2 + s * b * f["length"] / 2, f["z"] - s * a * f["width"] / 2 + c * b * f["length"] / 2) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        cv2.fillPoly(field, [np.round((np.array(corners) + RIM) / CELL).astype(np.int32)], 1)
    crops = land.distance(field)
    # So weit reicht ein Ding um seinen Mittelpunkt: Niemand stellt sein Beet auf den Weg
    REACH = {"garden": 5.4, "hay-cart": 3.2, "planwagen": 3.4, "kobelwagen": 3.6, "haystack": 2.6, "apple-tree": 2.2, "blossom-tree": 2.2, "chickens": 1.6, "windmill": 5.5, "dorflinde": 3.4, "brunnenhaus": 4.4, "water-mill": 7.0}

    def room(model, more=lambda c: True):
        r = REACH[model]
        near_house = r + 5 if model == "garden" else 1e9  # der Bauerngarten liegt am Haus
        return lambda c: built[c] < near_house and paved[c] > 3.7 + r and built[c] > r + .8 and wet[c] > r + 2.5 and crops[c] > r and land.slope[c] < .22 and more(c)

    def put(model, x, z, turn=None, **more):
        scenery.append({"model": model, "x": round(float(x), 1), "z": round(float(z), 1), "turn": round(float(rng.uniform(0, 360) if turn is None else turn), 1), **more})

    verge = lambda c: 3.6 < paved[c] < 7 and built[c] > 3.5 and wet[c] > 5 and land.slope[c] < .3
    street = lambda c: 3.0 < paved[c] < 4.4 and built[c] > 1.2 and wet[c] > 4
    meadow = lambda c: paved[c] > 9 and built[c] > 7 and wet[c] > 7 and land.slope[c] < .2 and not busy[c] and not wood[c]
    wagons = []  # wo Pferde schnauben
    for s in settled:
        x, z = s["x"], s["z"]
        if "place" in s:  # das Tor steht auf der Straße
            row, column = land.cell(x, z)
            area = paved[row - 12:row + 13, column - 12:column + 13]
            i, k = np.unravel_index(np.argmin(area + .02 * np.hypot(*np.mgrid[-12:13, -12:13])), area.shape)
            s["gate"] = ((column - 12 + int(k)) * CELL - RIM, (row - 12 + int(i)) * CELL - RIM)
            taken.append(s["gate"])
        if "mill" in s:
            hx, hz = s["house"]
            for part in ("water-mill", "mill-wheel"):  # Haus und Rad, das sich dreht
                put(part, hx, hz, math.degrees(s["face"]) % 360)
            taken += [(hx, hz), (s["x"], s["z"])]
            c, t = math.cos(s["face"]), math.sin(s["face"])
            s["x"], s["z"] = hx - 2.9 * c + 6.6 * t, hz + 2.9 * t + 6.6 * c  # neben der Tür
            s["turn"] = math.degrees(s["face"]) % 360
            for model, low, high in (("hay-cart", 9, 20), ("haystack", 14, 30), ("lantern", 6, 12), ("garden", 12, 26), ("apple-tree", 12, 30)):
                test = street if model == "lantern" else room(model)
                if spot := near(s["x"], s["z"], low, high + 8, test, 300, 4 + REACH.get(model, 1)):
                    put(model, spot[0], spot[1], facing(spot[2]) if model == "garden" else None)
                    taken.append(spot[:2])
            continue
        if "way" in s:
            found = near(x, z, 0, 40, lambda c: 9 < paved[c] < 22 and wet[c] > 8 and land.slope[c] < .3, 2000)
            s["x"], s["z"], cell = found if found else (x, z, land.cell(x, z))
            s["turn"] = facing(cell)
            taken.append((s["x"], s["z"]))
            continue
        found = near(x, z, 2, 16, verge, 600, 7) or near(x, z, 0, 40, lambda c: 2.5 < paved[c] < 14 and built[c] > 3.5 and wet[c] > 4, 3000, 6)
        s["x"], s["z"], cell = found if found else (x, z, land.cell(x, z))
        s["turn"] = facing(cell)
        taken.append((s["x"], s["z"]))
        if "place" in s:  # vor den großen Orten warten drei Leute
            s["more"] = []
            for _ in range(2):
                spot = near(s["x"], s["z"], 5, 24, verge, 900, 4.5) or near(s["x"], s["z"], 3, 30, lambda c: built[c] > 1.5 and wet[c] > 4, 2000, 4)
                s["more"].append((*spot[:2], facing(spot[2])))
                taken.append(spot[:2])
        if s["size"] >= 7 and (spot := near(x, z, 6, 32, room(centre := pick(["dorflinde", "brunnenhaus", "dorflinde"]), lambda c: paved[c] < 16), 500, 7)):
            put(centre, spot[0], spot[1], facing(spot[2]))
            taken.append(spot[:2])
        for _ in range(4):
            if spot := near(x, z, 4, 40, street, 120, 12):
                put("lantern", spot[0], spot[1], (facing(spot[2]) - 90) % 360)
                taken.append(spot[:2])
        for n in range(3):
            if spot := near(x, z, 3, 26, verge, 80, 2.5):
                kind = pick(["villager", "villager-woman"])
                put(kind, spot[0], spot[1], roam=9, speed=1.0, walk=kind + "-walk")
                taken.append(spot[:2])
        for model, low, high in (("chickens", 8, 30), ("hay-cart", 8, 34), ("haystack", 24, 60), ("haystack", 24, 70), ("garden", 14, 40), ("apple-tree", 14, 44), ("blossom-tree", 14, 44), ("apple-tree", 14, 50)):
            if rng.random() < .75 and (spot := near(x, z, low, high + 8, room(model), 220, 3.5 + REACH[model])):
                put(model, spot[0], spot[1], facing(spot[2]) if model == "garden" else None)
                taken.append(spot[:2])
        # Fuhrwerk am Straßenrand, längs zum Weg, zwei Pferde davor: Händler im Dorf, Reisekutsche vor den großen Orten
        for model in ["kobelwagen", "planwagen"] if "place" in s else ["planwagen"] if rng.random() < .3 else ["kobelwagen"] if rng.random() < .06 else []:
            pull = lambda c: 4.4 < paved[c] < 8 and built[c] > 4.6 and wet[c] > 7 and crops[c] > 4 and land.slope[c] < .16
            for _ in range(40):
                if not (spot := near(x, z, 6, 60, pull, 60, 8)):
                    break
                turn = facing(spot[2]) + pick([90, -90])
                ahead = lambda far, side=0.0: (spot[0] + far * math.sin(math.radians(turn)) + side * math.cos(math.radians(turn)), spot[1] + far * math.cos(math.radians(turn)) - side * math.sin(math.radians(turn)))
                if all(paved[c := land.cell(*ahead(far, side))] > 3.4 and built[c] > 1.6 and wet[c] > 4 and crops[c] > 1 for far in (-2.6, 0, 2.5, 5) for side in (-1.3, 1.3)) and all(math.dist(ahead(4), t) > 4 for t in taken):
                    put(model, spot[0], spot[1], turn % 360)
                    for side in (-.62, .62):
                        px, pz = ahead(4.15, side)
                        put(pick(["horse-team", "horse-team-2"]), px, pz, turn % 360)
                    taken += [spot[:2], ahead(4)]
                    wagons.append([round(v, 1) for v in ahead(4.1)])
                    break
        if rng.random() < .7 and (spot := near(x, z, 40, 95, meadow, 150, 10)):
            kind = pick(["cow", "cow-brown", "sheep-one", "sheep-one", "horse", "horse-grey"])
            for _ in range(4):
                if one := near(spot[0], spot[1], 1.5, 8, meadow, 40, 2.2):
                    put(kind, one[0], one[1], roam=5, speed=.5, walk=kind + "-walk")
                    taken.append(one[:2])
        if rng.random() < .14 and (spot := near(x, z, 45, 110, room("windmill", meadow), 300, 14)):
            put("windmill", spot[0], spot[1])
            taken.append(spot[:2])
    for _ in range(land.columns * land.rows * 2):  # Rehe
        x, z = rng.uniform(0, land.wide), rng.uniform(0, land.deep)
        if near(x, z, 0, 1, lambda c: paved[c] > 20 and built[c] > 40 and wet[c] > 8 and land.slope[c] < .3, 2):
            for kind in ("stag", "deer", "deer"):
                if one := near(x, z, 1, 9, lambda c: wet[c] > 8 and paved[c] > 10, 30, 2.5):
                    put(kind, one[0], one[1], roam=12, speed=.9, walk=kind + "-walk")

    project = json.loads((ROOT / "project.json").read_text(encoding="utf-8"))
    project["assets"] = [a for a in project["assets"] if not a["id"].startswith("land-")]
    project["levels"] = [l for l in project["levels"] if not l.startswith("levels/land-")]
    index = {"formatVersion": 1, "projection": land.projection, "scale": SCALE, "size": CORE, "rim": RIM, "columns": land.columns, "rows": land.rows, "low": {}, "stops": [], "spots": []}
    for s in settled:
        stop = {"id": s["id"], "name": s["name"], "x": round(s["x"], 1), "z": round(s["z"], 1), "y": round(float(land.height[land.cell(*s.get("gate", (s["x"], s["z"])))]), 2)}
        for key in ("place", "way", "mill"):
            if key in s:
                stop[key] = s[key]
        if "house" in s:
            stop["wheel"] = [round(float(v), 1) for v in s["house"]]
        if "gate" in s:
            stop["gate"] = [round(v, 1) for v in s["gate"]]
        index["stops"].append(stop)
    index["wagons"] = wagons
    index["spots"] = [{"id": s["id"], "x": s["x"], "z": s["z"]} for s in spots]
    for old in [*(ROOT / "levels").glob("land-*.json"), *(ROOT / "assets/geo").glob("land-*")]:
        if not only:
            old.unlink()
    for row in range(land.rows):
        for column in range(land.columns):
            section(land, f"land-{column:02d}{row:02d}", column, row, only, index, project, rivers, lakes, roads, tracks, houses, churches, forest, fields, spots, settled, scenery, wet, paved, gx, gz)
    (ROOT / "assets/land.json").write_text(json.dumps(index, ensure_ascii=False, separators=(",", ":")).replace('{"id"', '\n{"id"') + "\n", encoding="utf-8")
    (ROOT / "project.json").write_text(json.dumps(project, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def section(land, name, column, row, only, index, project, rivers, lakes, roads, tracks, houses, churches, forest, fields, spots, settled, scenery, wet, paved, gx, gz):
    half, side = FULL / 2, FULL // CELL + 1
    middle = ((column + .5) * CORE, (row + .5) * CORE)
    part = land.height[row * CORE // CELL:row * CORE // CELL + side, column * CORE // CELL:column * CORE // CELL + side]
    low, high = float(part.min()), float(part.max())
    index["low"][name] = round(low, 2)
    project["assets"] += [{"id": f"{name}-heightmap", "path": f"assets/geo/{name}.png"}, {"id": f"{name}-features", "path": f"assets/geo/{name}_features.json"}]
    project["levels"].append(f"levels/{name}.json")
    if only and name not in only:
        return
    geo = ROOT / "assets/geo"
    steps = np.round((part - low) * 20).astype(np.uint16)  # in 5 cm: klein als PNG und genau genug
    span = max(1, int(steps.max()))
    Image.fromarray((steps.astype(np.uint32) * (65535 // span)).astype(np.uint16)).save(geo / f"{name}.png", optimize=True)
    info = {"encoding": "gray16", "projection": "local", "source": "terrarium", "attribution": HEIGHTS, "minMeters": 0.0, "maxMeters": 65535 / (65535 // span) / 20,
            "metersPerPixel": float(CELL), "width": side, "height": side}
    (geo / f"{name}.json").write_text(json.dumps(info, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    px = lambda points: [[round(float(p[0] + half) / CELL, 2), round(float(p[1] + half) / CELL, 2)] for p in points]
    within = lambda x, z, edge: abs(x - middle[0]) < edge and abs(z - middle[1]) < edge
    ways = []
    for lines, highway, width in ((roads, "tertiary", 5.0), (tracks, "track", 3.2)):
        for line in lines:
            for piece in clipped(line, half - 1, middle):
                if sum(math.dist(a, b) for a, b in zip(piece, piece[1:])) < 4:
                    continue
                for bridge, points in with_bridges(land, [(p[0] + middle[0], p[1] + middle[1]) for p in piece], wet):
                    ways.append({"highway": highway, "name": "", "bridge": bridge, "tunnel": False, "layer": int(bridge), "width": width, "lanes": 0, "surface": "", "footway": "",
                                 "points": px([(p[0] - middle[0], p[1] - middle[1]) for p in points])})
    buildings = [{"building": kind, "name": "", "levels": 0, "height": 0.0, "roofShape": "", "ring": px([(p[0] - middle[0], p[1] - middle[1]) for p in ring + ring[:1]])}
                 for kind, ring in [*houses, *(("church", c) for c in churches)] if all(within(*p, half - 3) for p in ring)]
    streams = [{"waterway": "river", "name": r["name"], "width": r["width"], "tunnel": False, "points": px(piece)}
               for r in rivers for piece in clipped(r["points"], half - .5, middle)]
    ponds = [{"name": l["name"], "water": "", "rings": [px([(p[0] - middle[0], p[1] - middle[1]) for p in l["ring"] + l["ring"][:1]])]} for l in lakes if all(within(*p, half - 4) for p in l["ring"])]
    woods = [{"kind": "farmland", "rings": [px([(-half, -half), (half, -half), (half, half), (-half, half), (-half, -half)])]}]  # was kein Wald ist
    woods += [{"kind": "forest", "rings": [px(ring + ring[:1])]} for ring in (polygon(f, half + 8, middle) for f in forest) if ring]
    features = {"format": "fuhgl-geo-features", "version": 1, "coordinates": "heightmap-pixels", "heightmapWidth": side, "heightmapHeight": side, "attribution": OSM,
                "rivers": streams, "lakes": ponds, "roads": ways, "buildings": buildings, "landuse": woods}
    (geo / f"{name}_features.json").write_text(json.dumps(features, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")

    objects = []

    def place(id_, prefab, x, z, turn=0.0):
        y = float(land.height[land.cell(x, z)]) - low
        objects.append({"id": id_, "prefabAsset": prefab, "variantAsset": None, "transform": {
            "translation": [round(x - middle[0], 1), round(y, 2), round(z - middle[1], 1)], "rotation-degrees": [0, round(float(turn), 1), 0], "scale": [1, 1, 1]}})

    core = lambda x, z: column * CORE <= x < (column + 1) * CORE and row * CORE <= z < (row + 1) * CORE
    # Wer das Level einzeln öffnet, beginnt auf der Straße nahe der Mitte
    r0, c0 = land.cell(*middle)
    area = paved[r0 - 100:r0 + 101, c0 - 100:c0 + 101] * 4 + .1 * np.hypot(*np.mgrid[-100:101, -100:101]) + 30 * (wet[r0 - 100:r0 + 101, c0 - 100:c0 + 101] < 8)
    i, k = np.unravel_index(np.argmin(area), area.shape)
    start = ((c0 - 100 + int(k)) * CELL - RIM, (r0 - 100 + int(i)) * CELL - RIM)
    place("spawn", "spawn_point", *start)
    place("kamera", "waypoint", *start)
    place("held", "waypoint", *start)
    pads = []
    for s in settled:
        if core(s["x"], s["z"]):
            place(s["id"], "waypoint", s["x"], s["z"], s.get("turn", 0))
            pads.append({"x": round(s["x"] - middle[0], 1), "z": round(s["z"] - middle[1], 1), "radius": 3.4 if "way" in s else 1.5})
        for n, (x, z, turn) in enumerate(s.get("more", [])):
            if core(x, z):
                place(f"{s['id']}-{n + 2}", "waypoint", x, z, turn)
        if "gate" in s and core(*s["gate"]):
            cell = land.cell(*s["gate"])
            line = min((r for r in roads + tracks), key=lambda r: min(math.dist(p, s["gate"]) for p in r))
            nearest = min(range(len(line)), key=lambda n: math.dist(line[n], s["gate"]))
            a, b = line[max(0, nearest - 1)], line[min(len(line) - 1, nearest + 1)]
            place("tor-" + s["place"] + "-bogen", "waypoint", *s["gate"], math.degrees(math.atan2(b[0] - a[0], b[1] - a[1])) % 360)
    for s in spots:
        if core(s["x"], s["z"]):
            place(s["id"], "waypoint", s["x"], s["z"], (s["x"] * 7 + s["z"] * 3) % 360)
            pads.append({"x": round(s["x"] - middle[0], 1), "z": round(s["z"] - middle[1], 1), "radius": 2.4})
    pads += [{"x": round(g["x"] - middle[0], 1), "z": round(g["z"] - middle[1], 1), "radius": 5.2} for g in scenery if g["model"] == "garden" and within(g["x"], g["z"], half - 10)]  # Beete liegen eben
    move = lambda thing: {**thing, "x": round(thing["x"] - middle[0], 1), "z": round(thing["z"] - middle[1], 1)}
    mean = float(part.mean())
    landscape = {"era": "medieval", "trees": 6000, "bushes": 5000, "treeSpacing": 4, "climate": "temperate", "conifers": round(min(.75, .3 + mean / 300), 2), "treeSize": 1.5, "variants": 3,
                 "grass": 150000, "flowers": 15000, "clearRadius": 7, "wind": 5, "windDirection": 60, "life": True, "roadWear": 1, "colour": 1.14, "mood": 1, "settle": 3, "walkAll": True,
                 "fields": [move(f) for f in fields if within(f["x"], f["z"], half - 34)], "scenery": [move(m) for m in scenery if within(m["x"], m["z"], half - 10)], "pads": pads}
    level = {"formatVersion": 2, "id": name, "mode": "authored", "authored": objects, "generator": None, "overrides": [],
             "world": {"kind": "geo", "heightmapAsset": f"{name}-heightmap", "featuresAsset": f"{name}-features", "seed": 100 + column + 20 * row, "grid": side, "worldSize": FULL, "landscape": landscape},
             "logic": {"variables": [], "timers": [], "rules": []}, "ambience": {"weather": "clear", "timeOfDay": 14, "wind": 0.25}}
    (ROOT / f"levels/{name}.json").write_text(json.dumps(level, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
