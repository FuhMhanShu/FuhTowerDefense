#!/usr/bin/env python3
"""Verteilt Felder, Höfe, Vieh und Obstbäume auf freie, flache Stellen einer Karte.

Aufruf im Projektordner: python3 tools/farmland.py adorf    (die nachgebauten Level rufen farm() selbst auf)
Schreibt world.landscape.fields und world.landscape.scenery in die Leveldatei; gleiche Saat, gleiches Ergebnis.
Abstand halten: Häuser, Straßen, Flüsse, alles Bespielbare. Bäume räumt die Engine selbst weg.
"""
import json
import math
import sys

import numpy as np
from PIL import Image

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
        self.taken |= self.road < 5
        for r in features["rivers"]:
            if not r["tunnel"]:
                self.taken |= to_line(self.x, self.z, real(r["points"]))[0] < max(r["width"], 4) / 2 + 6
        for ring in [real(b["ring"]) for b in features["buildings"]] + [real(r) for l in features["lakes"] for r in l["rings"]]:
            xs, zs = [p[0] for p in ring], [p[1] for p in ring]
            near = (self.x > min(xs) - 6) & (self.x < max(xs) + 6) & (self.z > min(zs) - 6) & (self.z < max(zs) + 6)
            self.taken |= near
        spots = [o["transform"]["translation"] for o in level["authored"]]
        for x, _, z in spots:
            self.taken |= np.hypot(self.x - x, self.z - z) < 17
        way = [next(o for o in level["authored"] if o["id"] == i)["transform"]["translation"] for i in ("zombie-spawn", "waypoint-1", "waypoint-2", "base")]
        self.taken |= to_line(self.x, self.z, [(p[0], p[2]) for p in way])[0] < 24
        gz, gx = np.gradient(self.height, self.size / self.n)
        pick = np.clip(((side + self.size / 2) / self.size * self.n).round().astype(int), 0, self.n)
        self.slope = np.hypot(gx, gz)[np.ix_(pick, pick)]
        self.level = self.height[np.ix_(pick, pick)]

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

    def road_turn(self, x, z):
        """Drehung, bei der +Z zur nächsten Straße zeigt, und deren Abstand."""
        i, j = int(round((z + self.size / 2) / self.cell)), int(round((x + self.size / 2) / self.cell))
        around = [(self.road[np.clip(i + round(12 * math.cos(a)), 0, self.road.shape[0] - 1), np.clip(j + round(12 * math.sin(a)), 0, self.road.shape[1] - 1)], a)
                  for a in np.arange(0, 2 * math.pi, math.pi / 12)]
        return round(math.degrees(min(around)[1])), float(self.road[i, j])


def farm(level, seed, look, fields=16, farms=5, herds=6, orchards=3, spread=1.0):
    """`look`: Mitte der Blickrichtung der Startkamera, dort liegt am meisten."""
    wide = spread
    land, rng = Map(level), np.random.default_rng(seed)
    out_fields, scenery = [], []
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
        put("windmill", best[1], best[2], math.degrees(math.atan2(look[0] - best[1], look[1] - best[2])) + 25)
    level["world"]["landscape"].update(colour=1.14, fields=out_fields, scenery=scenery)
    print(f"{len(out_fields)} Felder, {count} Höfe, {grazing} Weiden, {trees} Obstwiesen, {'eine' if best else 'keine'} Mühle, {len(scenery)} Teile")


if __name__ == "__main__":
    file = ROOT / f"levels/{sys.argv[1]}.json"
    data = json.loads(file.read_text(encoding="utf-8"))
    farm(data, 1200, (-170, 10), fields=22, farms=5, herds=4, orchards=3, spread=1.2)
    file.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
