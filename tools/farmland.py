#!/usr/bin/env python3
"""Verteilt Felder, Höfe, Vieh und Obstbäume auf freie, flache Stellen einer Karte.

Aufruf im Projektordner: python3 tools/farmland.py adorf    (die nachgebauten Level rufen farm() selbst auf)
Nur Tiere und Dorfbewohner neu verteilen: python3 tools/farmland.py osterburg leben
Schreibt world.landscape.fields und world.landscape.scenery in die Leveldatei; gleiche Saat, gleiches Ergebnis.
Abstand halten: Häuser, Straßen, Flüsse, alles Bespielbare. Bäume räumt die Engine selbst weg.
"""
import heapq
import json
import math
import sys

import numpy as np
from PIL import Image

from clear_ways import clear
from ground import level_ground
from level_kit import ROOT, to_line

CROPS = ["strips"] * 7 + ["wheat", "wheat", "rye", "rye", "stubble", "flowers"]


class Map:
    def __init__(self, level):
        world = level["world"]
        assets = {a["id"]: a["path"] for a in json.loads((ROOT / "project.json").read_text(encoding="utf-8"))["assets"]}
        path = ROOT / assets[world["heightmapAsset"]]
        info = json.loads(path.with_suffix(".json").read_text(encoding="utf-8"))
        self.height = np.array(Image.open(path)).astype(float) / 65535 * (info["maxMeters"] - info["minMeters"])
        self.size, self.n = world["worldSize"], self.height.shape[0] - 1
        features = json.loads((ROOT / assets[world["featuresAsset"]]).read_text(encoding="utf-8"))
        real = lambda points: [(p[0] / self.n * self.size - self.size / 2, p[1] / self.n * self.size - self.size / 2) for p in points]
        # Sperrkarte im Raster von 2 m: Abstand in Metern je Art
        self.cell = 2.0
        side = np.arange(-self.size / 2, self.size / 2 + 1, self.cell)
        self.x, self.z = np.meshgrid(side, side)
        self.taken = np.zeros(self.x.shape, dtype=bool)
        self.road = np.full(self.x.shape, 1e9)
        for r in features["roads"]:
            self.road = np.minimum(self.road, to_line(self.x, self.z, real(r["points"]))[0])
        self.streets = [real(r["points"]) for r in features["roads"]]
        self.taken |= self.road < 5
        self.walls = np.zeros(self.x.shape, dtype=bool)  # Häuser und Wasser, knapp: hier steht keine Laterne
        for r in features["rivers"]:
            if not r["tunnel"]:
                water = to_line(self.x, self.z, real(r["points"]))[0]
                self.taken |= water < max(r["width"], 4) / 2 + 6
                self.walls |= water < max(r["width"], 4) / 2 + 2
        for ring in [real(b["ring"]) for b in features["buildings"]] + [real(r) for l in features["lakes"] for r in l["rings"]]:
            xs, zs = [p[0] for p in ring], [p[1] for p in ring]
            near = (self.x > min(xs) - 6) & (self.x < max(xs) + 6) & (self.z > min(zs) - 6) & (self.z < max(zs) + 6)
            self.taken |= near
            self.walls |= (self.x > min(xs) - 1.5) & (self.x < max(xs) + 1.5) & (self.z > min(zs) - 1.5) & (self.z < max(zs) + 1.5)
        spots = [o["transform"]["translation"] for o in level["authored"]]
        for x, _, z in spots:
            self.taken |= np.hypot(self.x - x, self.z - z) < 17
        way = [next(o for o in level["authored"] if o["id"] == i)["transform"]["translation"] for i in ("zombie-spawn", "waypoint-1", "waypoint-2", "base")]
        places = {o["id"]: o["transform"]["translation"] for o in level["authored"]}
        self.route = [(places[i][0], places[i][2]) for i in ("zombie-spawn", *(f"waypoint-{n}" for n in range(1, 5)), "base") if i in places]
        self.spots = [(p[0], p[2]) for p in spots]
        self.taken |= to_line(self.x, self.z, [(p[0], p[2]) for p in way])[0] < 24
        gz, gx = np.gradient(self.height, self.size / self.n)
        pick = np.clip(((side + self.size / 2) / self.size * self.n).round().astype(int), 0, self.n)
        self.slope = np.hypot(gx, gz)[np.ix_(pick, pick)]
        self.level = self.height[np.ix_(pick, pick)]

    def lights(self, yards):
        """Fackeln am Weg der Horde, Laternen an Straßen und Höfen rund um das Spielfeld: [(Modell, x, z, Drehung)]."""
        found = []

        def stand(model, x, z, turn, apart):
            if abs(x) > self.size / 2 - 12 or abs(z) > self.size / 2 - 12:
                return
            i, k = int(round((z + self.size / 2) / self.cell)), int(round((x + self.size / 2) / self.cell))
            if self.walls[i, k] or any(math.dist((x, z), s) < 5.5 for s in self.spots) or any(math.dist((x, z), f[1:3]) < apart for f in found):
                return
            found.append((model, x, z, turn))

        def along(line, every, aside, model, apart, reach):
            at, side = every / 2, 1
            for a, b in zip(line, line[1:]):
                metres = math.dist(a, b)
                while at < metres and metres > 0:
                    ux, uz = (b[0] - a[0]) / metres, (b[1] - a[1]) / metres
                    x, z = a[0] + ux * at - uz * side * aside, a[1] + uz * at + ux * side * aside
                    if float(to_line(np.array([x]), np.array([z]), self.route)[0][0]) < reach:
                        # Der Arm der Laterne (+X im Modell ist der Pfahl) zeigt zur Straße.
                        stand(model, x, z, math.degrees(math.atan2(-ux * side, -uz * side)), apart)
                    at, side = at + every, -side
                at -= metres

        for x, z in yards:
            stand("lantern", x, z, 0, 10)
        along(self.route, 12, 4.2, "torch", 9, 400)
        for line in self.streets:
            along(line, 24, 3.4, "lantern", 17, 125)
        return found

    def inside(self, x, z, width, length, turn, margin=0.0):
        c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
        across, along = c * (self.x - x) - s * (self.z - z), s * (self.x - x) + c * (self.z - z)
        return (np.abs(across) <= width / 2 + margin) & (np.abs(along) <= length / 2 + margin)

    def fits(self, x, z, width, length, turn, steepest):
        reach = math.hypot(width, length) / 2 + 6
        if abs(x) + reach > self.size / 2 or abs(z) + reach > self.size / 2:
            return False
        area = self.inside(x, z, width, length, turn, 1.5)
        return not self.taken[area].any() and self.slope[area].max() < steepest

    def take(self, x, z, width, length, turn, margin):
        self.taken |= self.inside(x, z, width, length, turn, margin)

    def way(self, start, goals, blocked):
        """Weg vom Hof zu einem der Ziele (Dijkstra im 4-m-Raster): um Häuser, Felder und Bäche herum, möglichst flach."""
        step = 2
        cost = (1 + 14 * self.slope)[::step, ::step]
        closed = blocked[::step, ::step]
        at = lambda p: (int(np.clip(round((p[1] + self.size / 2) / self.cell / step), 0, cost.shape[0] - 1)),
                        int(np.clip(round((p[0] + self.size / 2) / self.cell / step), 0, cost.shape[1] - 1)))
        ends, first = {at(g) for g in goals}, at(start)
        best, before, queue = {first: 0.0}, {}, [(0.0, first)]
        while queue:
            far, here = heapq.heappop(queue)
            if here in ends and here != first:
                line = [here]
                while line[-1] in before:
                    line.append(before[line[-1]])
                real = [(round(k * step * self.cell - self.size / 2, 1), round(i * step * self.cell - self.size / 2, 1)) for i, k in reversed(line)]
                # Nur jeden dritten Punkt: Die Engine rundet die Kurven, so entsteht kein Treppenmuster.
                return [real[0], *real[3:-2:3], real[-1]]
            if far > best[here]:
                continue
            for di, dk in ((0, 1), (1, 0), (0, -1), (-1, 0), (1, 1), (1, -1), (-1, 1), (-1, -1)):
                there = (here[0] + di, here[1] + dk)
                if not (0 <= there[0] < cost.shape[0] and 0 <= there[1] < cost.shape[1]):
                    continue
                if closed[there] and there not in ends and math.dist(there, first) > 5:
                    continue
                total = far + math.hypot(di, dk) * cost[there]
                if total < best.get(there, 1e9) and total < 170:
                    best[there], before[there] = total, here
                    heapq.heappush(queue, (total, there))
        return None

    def road_turn(self, x, z):
        """Drehung, bei der +Z zur nächsten Straße zeigt, und deren Abstand."""
        i, j = int(round((z + self.size / 2) / self.cell)), int(round((x + self.size / 2) / self.cell))
        around = [(self.road[np.clip(i + round(12 * math.cos(a)), 0, self.road.shape[0] - 1), np.clip(j + round(12 * math.sin(a)), 0, self.road.shape[1] - 1)], a)
                  for a in np.arange(0, 2 * math.pi, math.pi / 12)]
        return round(math.degrees(min(around)[1])), float(self.road[i, j])


def alive(level, seed, keep=()):
    """Lässt das Vieh umhergehen und verteilt Dorfbewohner, Hunde, Schafherden und Rehe. Ersetzt nur, was es selbst gesetzt hat."""
    land, rng = Map(level), np.random.default_rng(seed)
    for x, z, radius in keep:
        land.take(x, z, 2 * radius, 2 * radius, 0, 0)
    landscape = level["world"]["landscape"]
    own = ("villager", "villager-woman", "dog", "sheep-one", "deer", "stag")
    scenery = [s for s in landscape["scenery"] if s["model"] not in own]
    paddocks = [s for s in scenery if s["model"] == "paddock"]
    for s in scenery:
        if s["model"] in ("cow", "cow-brown"):
            fence = min((math.dist((s["x"], s["z"]), (p["x"], p["z"])) for p in paddocks), default=99)
            s.update(roam=1.4 if fence < 8 else 3.0, speed=.55, walk=s["model"] + "-walk")  # im Gatter bleibt sie im Gatter
    middle = (float(np.mean([p[0] for p in land.spots])), float(np.mean([p[1] for p in land.spots])))
    cell = lambda x, z: (int(round((z + land.size / 2) / land.cell)), int(round((x + land.size / 2) / land.cell)))
    count = {}

    def put(model, x, z, roam, speed, day=False):
        item = {"model": model, "x": round(float(x), 1), "z": round(float(z), 1), "turn": round(float(rng.uniform(0, 360)), 1), "roam": roam, "speed": speed, "walk": model + "-walk"}
        if day:
            item["day"] = True
        scenery.append(item)
        count[model] = count.get(model, 0) + 1

    def place(wanted, near, far, fits, action):
        done, spots = 0, []
        for _ in range(30000):
            if done == wanted:
                break
            angle, reach = rng.uniform(0, 2 * math.pi), rng.uniform(near, far)
            x, z = middle[0] + reach * math.cos(angle), middle[1] + reach * math.sin(angle)
            if max(abs(x), abs(z)) > land.size / 2 - 25 or land.walls[cell(x, z)] or any(math.dist((x, z), s) < 14 for s in spots) or not fits(x, z):
                continue
            spots.append((x, z))
            action(x, z, done)
            done += 1

    def in_town(x, z):  # an der Straße, nicht auf Bauplätzen
        return land.road[cell(x, z)] < 3 and land.slope[cell(x, z)] < .3 and all(math.dist((x, z), s) > 5 for s in land.spots)

    def folk(x, z, n):
        put("villager" if n % 2 else "villager-woman", x, z, 13, 1.0, True)
        if n % 4 == 0:
            put("dog", x + 1.5, z + 1, 11, 1.7, True)

    def flock(x, z, n):
        for i in range(5):
            put("sheep-one", x + 2.2 * math.cos(1.26 * i), z + 2.2 * math.sin(1.26 * i), 6, .5)

    def deer(x, z, n):
        for i in range(3):
            put("stag" if i == 0 else "deer", x + 3 * math.cos(2.1 * i), z + 3 * math.sin(2.1 * i), 12, .9)

    meadow = lambda x, z: land.fits(x, z, 14, 14, 0, .3)
    place(12, 5, 75, in_town, folk)
    place(3, 30, 130, meadow, flock)
    place(3, 70, 170, meadow, deer)
    landscape["scenery"] = scenery
    # Drei Vogelschwärme über dem Ort, größer als in Wirklichkeit, weil die Kamera weit weg steht.
    landscape["flocks"] = [{"x": round(middle[0] + dx, 1), "z": round(middle[1] + dz, 1), "height": high, "radius": 26, "count": 13, "size": 1.8}
                           for dx, dz, high in ((-22, -14, 22), (30, 24, 27), (6, -52, 32))]
    print("Leben:", ", ".join(f"{n}x {m}" for m, n in count.items()), f"und {sum(s['model'] in ('cow', 'cow-brown') for s in scenery)} Kühe")


def farm(level, seed, look, fields=16, farms=5, herds=6, orchards=3, spread=1.0, keep=()):
    """`look`: Mitte der Blickrichtung der Startkamera, dort liegt am meisten. `keep`: Kreise (x, z, Radius), die frei bleiben, etwa um eine Burg."""
    wide = spread
    land, rng = Map(level), np.random.default_rng(seed)
    for x, z, radius in keep:
        land.take(x, z, 2 * radius, 2 * radius, 0, 0)
    out_fields, scenery, yards, gates, lamps, tracks, drives = [], [], [], [], [], [], []
    solid = land.taken.copy()  # für die Feldwege: Häuser und Flüsse, ohne die Straßen selbst
    solid &= land.road >= 5
    put = lambda model, x, z, turn=0.0: scenery.append({"model": model, "x": round(float(x), 1), "z": round(float(z), 1), "turn": round(float(turn) % 360, 1)})

    def spot(spread):
        return look[0] + rng.normal(0, spread * wide), look[1] + rng.normal(0, spread * wide)

    def group(x, z, turn, items):
        c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
        for model, dx, dz, extra in items:
            put(model, x + c * dx + s * dz, z + c * dz - s * dx, turn + extra)

    placed = 0
    for _ in range(9000):  # Höfe zuerst, sie brauchen am meisten Platz
        if placed == farms:
            break
        x, z = spot(land.size * .28)
        if abs(x) > land.size / 2 - 30 or abs(z) > land.size / 2 - 30:
            continue
        turn, road = land.road_turn(x, z)
        if not 14 < road < 60 or not land.fits(x, z, 44, 36, turn, .22):
            continue
        land.take(x, z, 44, 36, turn, 3)
        solid |= land.inside(x, z, 40, 26, turn)
        front = math.radians(turn)
        spot_of = lambda dx, dz: [round(x + math.cos(front) * dx + math.sin(front) * dz, 1), round(z + math.cos(front) * dz - math.sin(front) * dx, 1)]
        yards.append(tuple(spot_of(0, 17)))
        lamps.append(tuple(spot_of(3.4, 15)))
        # Im Hof: von der Haustür zur Einfahrt, dazu je ein Abzweig zu Scheune und Stall.
        drives.append([spot_of(0, -1), spot_of(0, 5), spot_of(0, 11)])
        tracks += [{"width": 2.6, "points": [spot_of(-10, 1), spot_of(-5, 3), spot_of(-1, 8), spot_of(0, 12)]},
                   {"width": 2.2, "points": [spot_of(10.5, -1), spot_of(5, 3), spot_of(1, 8), spot_of(0, 12)]}]
        house = ["farmhouse", "farmhouse-2", "farmhouse-3"][placed % 3]
        group(x, z, turn, [(house, 0, -6, 0), ("barn", -15, 1, 90), ("stable", 14, -1, -90), ("garden", 1, -14.5, 180), ("chickens", 2, 5, 0),
                           ("hay-cart", -6, 10, 35), ("field-tools", 7, 11, 200), ("haystack", 16, 11, 0), ("cow" if placed % 2 else "cow-brown", 9, 3, 150),
                           ("apple-tree", -12, -13, 0), ("blossom-tree", 13, -13, 0), ("apple-tree", -17, 13, 0)])
        placed += 1
    count = placed
    placed = 0
    for _ in range(20000):
        if placed == fields:
            break
        x, z = spot(land.size * .30)
        if abs(x) > land.size / 2 - 20 or abs(z) > land.size / 2 - 20:
            continue
        crop = CROPS[int(rng.integers(len(CROPS)))]
        big = placed < fields * .6
        width, length = (rng.uniform(34, 58), rng.uniform(55, 95)) if big else (rng.uniform(18, 30), rng.uniform(30, 55))
        turn, road = land.road_turn(x, z)
        turn += 90 * int(rng.integers(2)) + rng.uniform(-6, 6)
        if not land.fits(x, z, width, length, turn, .36):
            continue
        land.take(x, z, width, length, turn, 7)
        solid |= land.inside(x, z, width, length, turn, 1)
        gates.append((x + (width / 2 + 4) * math.cos(math.radians(turn)), z - (width / 2 + 4) * math.sin(math.radians(turn))))
        out_fields.append({"crop": crop, "x": round(x, 1), "z": round(z, 1), "width": round(width, 1), "length": round(length, 1),
                           "turn": round(turn % 360, 1), "seed": int(rng.integers(1, 9999))})
        # Hecken an ein oder zwei Seiten, mit Lücken: So wächst der Acker in die Landschaft.
        for side in (-1, 1):
            if rng.random() < .62:
                for step in np.arange(-length / 2 + 4, length / 2 - 3, 7.6):
                    if rng.random() < .72:
                        group(x, z, turn, [("hedge-2" if rng.random() < .3 else "hedge", side * (width / 2 + 2.4 + rng.uniform(-.4, .4)), step + rng.uniform(-.6, .6), 90 + rng.uniform(-8, 8))])
        if placed % 3 == 0:
            group(x, z, turn, [("scarecrow", width * .2, 0, 90)])
        if crop in ("wheat", "stubble", "strips") and placed % 2 == 0:
            group(x, z, turn, [("hay-cart", width / 2 + 2.6, -length * .2, 0)])
        placed += 1
    grazing = 0
    for _ in range(9000):
        if grazing == herds:
            break
        x, z = spot(land.size * .26)
        if abs(x) > land.size / 2 - 20 or abs(z) > land.size / 2 - 20 or not land.fits(x, z, 20, 17, 0, .24):
            continue
        turn = float(rng.uniform(0, 360))
        land.take(x, z, 20, 20, 0, 2)
        solid |= land.inside(x, z, 16, 16, 0)
        gates.append((x, z + 12))
        cows = grazing % 2 == 0
        herd = [("cow", -3, 1, 40), ("cow-brown", 2.5, -2, 200), ("cow", 3.5, 2.5, 300)] if cows else [("sheep", -3, .5, 0), ("sheep", 2.8, -.8, 140)]
        group(x, z, turn, [("paddock", 0, 0, 0), *herd, ("haystack", 10.5, -4, 0)])
        grazing += 1
    trees = 0
    for _ in range(9000):  # Streuobstwiesen
        if trees == orchards:
            break
        x, z = spot(land.size * .24)
        if abs(x) > land.size / 2 - 20 or abs(z) > land.size / 2 - 20 or not land.fits(x, z, 26, 20, 0, .34):
            continue
        land.take(x, z, 26, 20, 0, 2)
        for i in range(4):
            for k in range(3):
                put("blossom-tree" if (i + k + trees) % 3 == 0 else "apple-tree", x - 10.5 + 7 * i + rng.uniform(-1, 1), z - 7 + 7 * k + rng.uniform(-1, 1), rng.uniform(0, 360))
        put("sheep", x + 3.5, z - 3.5, 30)
        trees += 1
    best = None
    for _ in range(4000):  # die Mühle steht hoch und frei
        x, z = spot(land.size * .24)
        if abs(x) > land.size / 2 - 20 or abs(z) > land.size / 2 - 20 or not land.fits(x, z, 18, 18, 0, .3):
            continue
        rank = land.level[int(round((z + land.size / 2) / land.cell)), int(round((x + land.size / 2) / land.cell))] - .06 * math.dist((x, z), look)
        if best is None or rank > best[0]:
            best = (rank, x, z)
    if best:
        gates.append((best[1], best[2] + 6))
        put("windmill", best[1], best[2], math.degrees(math.atan2(look[0] - best[1], look[1] - best[2])) + 25)
    # Feldwege: von jedem Hof zur Straße, von jedem Feld, jeder Weide und der Mühle zum nächsten Weg.
    street = [(float(a), float(b)) for a, b in zip(land.x[(land.road < 1.6)], land.z[(land.road < 1.6)])]
    paths, reached = tracks, list(street)
    for start in yards + sorted(gates, key=lambda g: min((math.dist(g, y) for y in yards), default=0)):
        line = land.way(start, reached, solid)
        if line and len(line) > 1:
            drive = drives[yards.index(start)] if start in yards else []  # in einem Zug von der Haustür zur Straße
            paths.append({"width": 2.8 if drive else 2.2, "points": drive + [list(p) for p in line]})
            reached += line
            reached += [((a[0] + b[0]) / 2, (a[1] + b[1]) / 2) for a, b in zip(line, line[1:])]
    lights = land.lights(lamps)
    for model, x, z, turn in lights:
        put(model, x, z, turn)
    level["world"]["landscape"].update(colour=1.14, mood=1, fields=out_fields, paths=paths, scenery=scenery)
    print(f"{len(out_fields)} Felder, {count} Höfe, {grazing} Weiden, {trees} Obstwiesen, {'eine' if best else 'keine'} Mühle, {len(paths)} Feldwege, {len(lights)} Lichter, {len(scenery)} Teile")
    assets = {a["id"]: a["path"] for a in json.loads((ROOT / "project.json").read_text(encoding="utf-8"))["assets"]}
    clear(level, json.loads((ROOT / assets[level["world"]["featuresAsset"]]).read_text(encoding="utf-8")))  # kein Feld auf einem Weg
    alive(level, seed + 1, keep)
    level_ground(level)


if __name__ == "__main__":
    file = ROOT / f"levels/{sys.argv[1]}.json"
    data = json.loads(file.read_text(encoding="utf-8"))
    if sys.argv[2:] == ["leben"]:
        alive(data, 1201)
    else:
        farm(data, 1200, (-170, 10), fields=22, farms=5, herds=4, orchards=3, spread=1.2)
    file.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
