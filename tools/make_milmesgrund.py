#!/usr/bin/env python3
"""Baut das Tutorial-Level „Am Milmesgrund“ in Plauen aus offenen Geodaten.

    python3 tools/make_milmesgrund.py [ORDNER]     ORDNER: Ergebnis von tools/fetch_street_geo.py, sonst geo-raw/milmesgrund

Schreibt Höhenkarte und Kartendaten (assets/geo/milmesgrund*), Häuser und Gärten (assets/geo/milmesgrund_haeuser.json,
gelesen von siedlung.hpp) und das Level. x zeigt nach Osten, z nach Süden, 1 Einheit = 1 m, die Mitte liegt auf der Straße.
Hausnummern, Namen und Autos echter Leute kommen nicht vor: Fahrzeuge, Farben der Wände und alles in den Gärten sind erfunden.
"""
import json
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

import ground
import level_kit
from level_kit import ROOT, SIZE, Objects, outcome, smooth, to_line

HALF = SIZE / 2
SOURCE = ("Am Milmesgrund, Plauen: © OpenStreetMap contributors (ODbL); Gelände, Gebäude: GeoSN, dl-de/by-2-0, Daten verändert")


def utm33(lat, lon):
    """WGS84 nach EPSG:25833, auf Zentimeter genau genug."""
    a, f, k0 = 6378137.0, 1 / 298.257222101, .9996
    e2 = f * (2 - f)
    ep = e2 / (1 - e2)
    p, l = math.radians(lat), math.radians(lon - 15)
    n = a / math.sqrt(1 - e2 * math.sin(p) ** 2)
    t, c, q = math.tan(p) ** 2, ep * math.cos(p) ** 2, l * math.cos(p)
    m = a * ((1 - e2 / 4 - 3 * e2 ** 2 / 64 - 5 * e2 ** 3 / 256) * p - (3 * e2 / 8 + 3 * e2 ** 2 / 32 + 45 * e2 ** 3 / 1024) * math.sin(2 * p) +
             (15 * e2 ** 2 / 256 + 45 * e2 ** 3 / 1024) * math.sin(4 * p) - (35 * e2 ** 3 / 3072) * math.sin(6 * p))
    x = k0 * n * (q + (1 - t + c) * q ** 3 / 6 + (5 - 18 * t + t * t + 72 * c - 58 * ep) * q ** 5 / 120) + 500000
    y = k0 * (m + n * math.tan(p) * (q * q / 2 + (5 - t + 9 * c + 4 * c * c) * q ** 4 / 24 + (61 - 58 * t + t * t + 600 * c - 330 * ep) * q ** 6 / 720))
    return x, y


class Source:
    def __init__(self, folder):
        self.info = json.loads((folder / "lage.json").read_text(encoding="utf-8"))
        self.radius = self.info["radius"]
        self.ground = np.asarray(Image.open(folder / "gelaende.png")).astype(float) / 100
        self.above = np.asarray(Image.open(folder / "oberflaeche.png")).astype(float) / 100 - self.ground
        self.photo = np.asarray(Image.open(folder / "luftbild.jpg")).astype(float)
        self.buildings = json.loads((folder / "gebaeude.json").read_text())
        elements = json.loads((folder / "osm.json").read_text(encoding="utf-8"))["elements"]
        cx, cy = self.info["center"]
        self.nodes = {}
        for e in elements:
            if e["type"] == "node":
                x, y = utm33(e["lat"], e["lon"])
                self.nodes[e["id"]] = (round(x - cx, 2), round(cy - y, 2))
        self.ways = {e["id"]: e for e in elements if e["type"] == "way"}
        self.points = lambda way: [self.nodes[i] for i in way["nodes"] if i in self.nodes]
        self.street = max((w for w in self.ways.values() if w["tags"].get("name") == "Am Milmesgrund"), key=lambda w: len(w["nodes"]))

    def height(self, x, z):
        """Gelände in Metern über dem tiefsten Punkt, zwischen den Pixeln gemittelt."""
        u, v = np.asarray(x, float) + self.radius - .5, np.asarray(z, float) + self.radius - .5
        n = self.ground.shape[0]
        i, k = np.clip(np.floor(v).astype(int), 0, n - 2), np.clip(np.floor(u).astype(int), 0, n - 2)
        a, b = np.clip(v - i, 0, 1), np.clip(u - k, 0, 1)
        g = self.ground
        return (g[i, k] * (1 - b) + g[i, k + 1] * b) * (1 - a) + (g[i + 1, k] * (1 - b) + g[i + 1, k + 1] * b) * a

    def colour(self, ring):
        """Mittlere Farbe im Luftbild innerhalb eines Umrisses."""
        size = self.photo.shape[0] / (2 * self.radius)
        xs, zs = zip(*ring)
        found = []
        for x in np.arange(min(xs) + .6, max(xs) - .5, .6):
            for z in np.arange(min(zs) + .6, max(zs) - .5, .6):
                if inside(x, z, ring):
                    found.append(self.photo[min(self.photo.shape[0] - 1, int((z + self.radius) * size)), min(self.photo.shape[1] - 1, int((x + self.radius) * size))])
        return np.median(found, axis=0) if found else np.array([120., 120., 120.])


def inside(x, z, ring):
    hit = False
    for (ax, az), (bx, bz) in zip(ring, ring[1:] + ring[:1]):
        if (az > z) != (bz > z) and x < (bx - ax) * (z - az) / (bz - az) + ax:
            hit = not hit
    return hit


def area(ring):
    return abs(sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(ring, ring[1:] + ring[:1]))) / 2


def along(line, step, start=0.):
    """Punkte im Abstand `step` auf einem Linienzug: (x, z, Richtung x, Richtung z, Weg)."""
    way, target = 0., start
    for a, b in zip(line, line[1:]):
        length = math.dist(a, b)
        while target <= way + length:
            t = (target - way) / length
            yield a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1]), (b[0] - a[0]) / length, (b[1] - a[1]) / length, target
            target += step
        way += length


def turn_to(dx, dz):
    """Drehung, mit der die Vorderseite (+z) in diese Richtung schaut."""
    return round(math.degrees(math.atan2(dx, dz)), 1)


def steep(face, limit=.985):
    """Geneigte Dachfläche wie in siedlung.hpp: bekommt Ziegel."""
    n = np.zeros(3)
    for a, b in zip(face, face[1:] + face[:1]): n += np.cross(np.array(a) - np.array(face[0]), np.array(b) - np.array(face[0]))
    size = np.linalg.norm(n)
    return size > .5 and .12 < abs(n[1]) / size < limit


def make_houses(src, street):
    """Häuser mit den Dachflächen der Landesvermessung, zu Gruppen gefasst. Ergebnis: Gruppen und Umrisse für Kollision."""
    rng = np.random.default_rng(1902)
    walls = [(.93, .90, .82), (.95, .93, .88), (.90, .82, .62), (.88, .86, .83), (.93, .80, .66), (.82, .86, .78), (.86, .74, .60), (.80, .83, .87), (.95, .91, .74)]
    groups, solid, rings = {}, [], []
    for b in src.buildings:
        if not b["ground"] or not b["roofs"]: continue
        flip = lambda face: [(p[0], round(-p[1], 2), p[2]) for p in (face[:-1] if face[0] == face[-1] else face)]
        base = max((flip(f) for f in b["ground"]), key=lambda f: area([p[:2] for p in f]))
        ring = [p[:2] for p in base]
        cx, cz = np.mean([p[0] for p in ring]), np.mean([p[1] for p in ring])
        if max(abs(cx), abs(cz)) > HALF - 8 or area(ring) < 5: continue
        away = float(to_line(cx, cz, street)[0])
        ground = [float(src.height(x, z)) for x, z in ring]
        roofs = [flip(f) for f in b["roofs"] if len(f) > 3]
        top = max(p[2] for f in roofs for p in f)
        r, g, blue = src.colour(ring)
        red = r > g * 1.07
        light = (r + g + blue) / 3
        if red: roof = [round(float(v), 2) for v in np.array([.47, .23, .16]) * np.clip(light / 125, .75, 1.2)]
        elif light < 95: roof = [.20, .21, .24]
        else: roof = [round(float(np.clip(light / 330, .3, .5)), 2)] * 3
        size = area(ring)
        kind = "haus" if size > 45 and top - np.mean(ground) > 4.2 else "garage" if size > 14 and b.get("function") == "31001_2463" else "schuppen"
        # Vorderseite: zur nächsten Straße
        best = min(((float(to_line(cx, cz, line)[0]), line) for line in src.lines), key=lambda t: t[0])
        point = min(along(best[1], 1.), key=lambda p: math.dist(p[:2], (cx, cz)), default=(cx, cz + 1))
        front = np.array([point[0] - cx, point[1] - cz])
        front = front / max(1e-6, np.hypot(*front))
        cell = 48 if away < 60 else 90
        key = (cell, math.floor(cx / cell), math.floor(cz / cell))
        groups.setdefault(key, []).append({"kind": kind, "near": 0 if away < 45 else 1 if away < 120 else 2, "ground": [round(min(ground), 2), round(float(np.mean(ground)), 2)],
            "front": [round(float(v), 3) for v in front], "roof": roof, "red": bool(red), "wall": list(walls[rng.integers(len(walls))]), "seed": int(rng.integers(1 << 30)), "roofs": roofs})
        rings.append((ring, kind, away))
        if size > 30 and min(p[2] for f in roofs for p in f) - min(ground) > 3.1: # in die Karte nur, was im Weg steht: etwas kleiner, das Bild kommt von siedlung.hpp
            mx, mz = float(cx), float(cz)
            pull = lambda p: (mx + (p[0] - mx) * (1 - 1.1 / max(2., math.dist(p, (mx, mz)))), mz + (p[1] - mz) * (1 - 1.1 / max(2., math.dist(p, (mx, mz)))))
            solid.append({"building": "garage", "name": "", "levels": 1, "height": 0.0, "roofShape": "flat", "ring": [pull(p) for p in ring + ring[:1]]})
    out = []
    for i, key in enumerate(sorted(groups)):
        members = groups[key]
        points = [p for m in members for f in m["roofs"] for p in f]
        gx, gz = round(float(np.mean([p[0] for p in points])), 1), round(float(np.mean([p[1] for p in points])), 1)
        level = float(src.height(gx, gz))
        for m in members:
            m["roofs"] = [[[round(p[0] - gx, 2), round(p[2] - level, 2), round(p[1] - gz, 2)] for p in f] for f in m["roofs"]]
            m["ground"] = [round(v - level, 2) for v in m["ground"]]
        out.append({"model": f"siedlung-{i + 1}", "x": gx, "z": gz, "houses": members})
    return out, solid, rings


def make_paving(src, street, rings):
    """Gehwege beiderseits der Straße, dazu je Haus eine Einfahrt; Punkte in der Höhe des Geländes."""
    rng = np.random.default_rng(7)
    parts, gates = {}, []
    lift = lambda x, z, up: [x, float(src.height(x, z)) + up, z]
    others = src.roads[1:]

    def band(pairs, tone, up):
        """Je 40 m ein Modell, damit Fernes nicht gezeichnet werden muss."""
        for i in range(0, len(pairs) - 1, 12):
            piece = pairs[i:i + 13]
            x, z = piece[len(piece) // 2][0]
            points = [lift(px, pz, up) for pair in piece for px, pz in pair]
            parts.setdefault((round(x / 50), round(z / 50)), []).append({"colour": tone, "points": points})
    for side in (-1, 1):
        run = []
        for x, z, dx, dz, _ in along(street, 2., 1.):
            inner, outer = (x - dz * side * 2.75, z + dx * side * 2.75), (x - dz * side * 4.15, z + dx * side * 4.15)
            if any(float(to_line(*outer, line)[0]) < width / 2 + .3 for line, width in others): # Einmündung
                if len(run) > 1: band(run, [.50, .49, .47], .07)
                run = []
            else: run.append((inner, outer))
        if len(run) > 1: band(run, [.50, .49, .47], .07)
    steps = list(along(street, .5))
    for ring, kind, away in rings:
        if kind == "schuppen" or not 5 < away < 34: continue
        x, z = np.mean([p[0] for p in ring]), np.mean([p[1] for p in ring])
        near = min(steps, key=lambda p: math.dist(p[:2], (x, z)))
        side = 1 if (x - near[0]) * -near[3] + (z - near[1]) * near[2] > 0 else -1
        shift = 0 if kind == "garage" else rng.choice([-1, 1]) * rng.uniform(1.5, 4)
        ox, oz = -near[3] * side, near[2] * side
        wide = 1.45 if kind == "garage" or rng.random() < .6 else .75
        sx, sz = near[0] + near[2] * shift, near[1] + near[3] * shift
        pairs = []
        for t in np.arange(4.1, 34, 1.):
            px, pz = sx + ox * t, sz + oz * t
            if any(inside(px, pz, r) for r, _, a in rings if a < 50): break
            pairs.append(((px + near[2] * wide, pz + near[3] * wide), (px - near[2] * wide, pz - near[3] * wide)))
        else: continue
        if len(pairs) < 2: continue
        band(pairs, [[.42, .41, .40], [.52, .44, .38], [.36, .36, .37]][int(rng.integers(3))], .05)
        gates.append((sx + ox * 4.7, sz + oz * 4.7, wide + .5))
        gates.append((sx + ox * 9, sz + oz * 9, wide + 1.2))
        gates.append((sx + ox * 14, sz + oz * 14, wide + 1.2))
    out = []
    for i, key in enumerate(sorted(parts)):
        points = [p for b in parts[key] for p in b["points"]]
        gx, gz = round(float(np.mean([p[0] for p in points])), 1), round(float(np.mean([p[2] for p in points])), 1)
        level = float(src.height(gx, gz))
        out.append({"model": f"pflaster-{i + 1}", "x": gx, "z": gz, "bands": [{"colour": b["colour"], "points": [[round(p[0] - gx, 2), round(p[1] - level, 2), round(p[2] - gz, 2)] for p in b["points"]]} for b in parts[key]]})
    return out, gates


def make_scenery(src, street, rings, woods, spots, gates):
    """Gärten und Straßenrand: Bäume und Hecken dort, wo die Oberfläche höher ist als das Gelände."""
    rng = np.random.default_rng(36)
    found, plants = [], []

    def put(model, x, z, turn=0., size=1., **more):
        if abs(x) < HALF - 6 and abs(z) < HALF - 6:
            found.append({"model": model, "x": round(float(x), 1), "z": round(float(z), 1), "turn": round(float(turn) % 360, 1), **({"size": round(float(size), 2)} if size != 1. else {}), **more})

    n = src.above.shape[0]
    taken = np.zeros((n, n), bool)
    yy, xx = np.mgrid[0:n, 0:n]
    px, pz = xx - src.radius + .5, yy - src.radius + .5
    for ring, _, _ in rings:
        x0, x1, z0, z1 = min(p[0] for p in ring) - 1.6, max(p[0] for p in ring) + 1.6, min(p[1] for p in ring) - 1.6, max(p[1] for p in ring) + 1.6
        taken |= (px > x0) & (px < x1) & (pz > z0) & (pz < z1)
    road = np.full((n, n), 1e9)
    for line, width in src.roads: road = np.minimum(road, to_line(px, pz, line)[0] - width / 2)
    away = to_line(px, pz, street)[0]
    free = ~taken & (road > 1.2)
    for x, z, r in list(spots) + gates: free &= np.hypot(px - x, pz - z) > r
    wood = np.zeros((n, n), bool)
    for ring in woods:
        near = [(i, k) for i in range(0, n, 4) for k in range(0, n, 4) if inside(px[i, k], pz[i, k], ring)]
        for i, k in near: wood[i:i + 4, k:k + 4] = True
    # Bäume: Gipfel der Oberfläche
    high = np.where(free & ~wood, src.above, 0)
    trees = []
    order = np.argsort(-high, axis=None)[:60000]
    left = high.copy()
    for index in order:
        i, k = np.unravel_index(index, high.shape)
        h = left[i, k]
        if h < 3.2 or away[i, k] > 190: continue
        reach = int(np.clip(h * .33, 2, 6))
        left[max(0, i - reach):i + reach + 1, max(0, k - reach):k + reach + 1] = 0
        trees.append((away[i, k], i, k, min(h, 20.)))
    trees.sort()
    size = src.photo.shape[0] / n
    for _, i, k, h in trees[:700]:
        r, g, b = src.photo[int((i + .5) * size), int((k + .5) * size)]
        needle = (r + g + b) / 3 < 88 and g >= r * .97  # im März belaubt und dunkel: Nadelbaum
        place = {"x": round(float(px[i, k]), 1), "z": round(float(pz[i, k]), 1)}
        if needle: put("fichte", **place, turn=rng.uniform(0, 360), size=np.clip(h / 11, .35, 1.7))
        elif h < 5.2 and rng.random() < .5: put("blossom-tree" if rng.random() < .6 else "apple-tree", **place, turn=rng.uniform(0, 360), size=np.clip(h / 4.6, .7, 1.2))
        else: plants.append({**place, "height": round(float(np.clip(h, 3.4, 18)), 1)}) # Bäume aus dem Wald der Engine
    def blocked(x, z, r=.8):
        return any(inside(x + ox, z + oz, ring) for ring, _, a in rings if a < 60 for ox, oz in ((0, 0), (r, 0), (-r, 0), (0, r), (0, -r)))
    # Hecken: niedriger Bewuchs, Richtung aus der Umgebung
    low = free & ~wood & (src.above > .8) & (src.above < 2.6) & (away < 62)
    open_cells = low.copy()
    hedges = 0
    for index in np.argsort(np.where(low, away, 1e9), axis=None)[:int(low.sum())]:
        i, k = np.unravel_index(index, low.shape)
        if not open_cells[i, k]: continue
        a, b = np.nonzero(low[max(0, i - 3):i + 4, max(0, k - 3):k + 4])
        if len(a) < 9 or len(a) > 34: continue
        values, axes = np.linalg.eigh(np.cov(np.stack([b, a]).astype(float)))
        if values[1] < 2.2 * max(values[0], .05): continue
        dx, dz = axes[:, 1]
        size = float(np.clip(src.above[i, k] / 1.5, .7, 1.4))
        # Die ganze Hecke muss passen, nicht nur ihre Mitte: weg von Gehweg und Gartenzaun, nicht im Haus, nicht in der Einfahrt
        along_it = [(px[i, k] + dx * t * size, pz[i, k] + dz * t * size) for t in (-1.7, -.85, 0., .85, 1.7)]
        if any(blocked(x, z, .5) or float(to_line(x, z, street)[0]) < 6. or min(float(to_line(x, z, l)[0]) - w / 2 for l, w in src.roads) < 3.
               or any(math.dist((x, z), g[:2]) < g[2] + .6 for g in list(spots) + gates) for x, z in along_it): continue
        put("hecke", px[i, k], pz[i, k], math.degrees(math.atan2(-dz, dx)), size)
        ax, az = px - px[i, k], pz - pz[i, k]
        open_cells &= ~((np.abs(ax * dx + az * dz) < 2.3) & (np.abs(ax * dz - az * dx) < 1.7))
        hedges += 1
        if hedges >= 190: break
    clear = lambda x, z, r: all(math.dist((x, z), (f["x"], f["z"])) > r for f in found) and all(math.dist((x, z), s[:2]) > s[2] for s in spots)
    # Straßenrand: Laternen, Zäune je Grundstück, Tonnen, Briefkästen, Autos
    for i, (x, z, dx, dz, _) in enumerate(along(street, 31., 9.)):
        side = 1 if i % 2 else -1
        if clear(x - dz * side * 4.1, z + dx * side * 4.1, .5): put("strassenlaterne", x - dz * side * 4.1, z + dx * side * 4.1, turn_to(dz * side, -dx * side))
    for side in (-1, 1):
        style, until = 0, 0.
        for x, z, dx, dz, t in along(street, 2.5, 12.):
            if t > until: style, until = int(rng.integers(4)), t + rng.uniform(16, 24)
            fx, fz = x - dz * side * 4.7, z + dx * side * 4.7
            turn = turn_to(dz * side, -dx * side)
            if blocked(fx, fz) or not all(math.dist((fx, fz), s[:2]) > s[2] for s in spots) or min(float(to_line(fx, fz, l)[0]) - w / 2 for l, w in src.roads[1:]) < .8: continue
            if any(math.dist((fx, fz), g[:2]) < g[2] + 1.1 for g in gates[::3]): continue # Einfahrt
            put(("zaun-latten", "zaun-metall", "mauer-niedrig", "hecke")[style], fx, fz, turn)
    for i, (x, z, r) in enumerate(gates[::3]): # neben jeder Einfahrt Briefkasten und oft die Tonnen
        p = min(along(street, .5), key=lambda q: math.dist(q[:2], (x, z)))
        turn = turn_to(p[0] - x, p[1] - z)
        put("briefkasten", x + p[2] * r, z + p[3] * r, turn)
        if i % 3 != 1: put("tonnen", x - p[2] * (r + .6) + (x - p[0]) * .28, z - p[3] * (r + .6) + (z - p[1]) * .28, turn)
        if i % 5 == 2: put(("auto-weiss", "auto-rot", "auto-grau", "auto-blau")[i // 5 % 4], x + (x - p[0]) * .75, z + (z - p[1]) * .75, turn)
    for i, (x, z, dx, dz, _) in enumerate(along(street, 37., 40.)): # parkende Autos: frei erfunden, nicht aus dem Luftbild
        side = 1 if rng.random() < .5 else -1
        x, z = x - dz * side * 3., z + dx * side * 3. # halb auf dem Bordstein, neben Zaun und Hecke
        if clear(x, z, 1.2): put(("auto-rot", "auto-weiss", "auto-blau", "auto-grau")[i % 4], x, z, turn_to(dx, dz) + (180 if side < 0 else 0))
    # Gärten
    things = ["pool", "trampolin", "gewaechshaus", "schaukel", "beet", "beet", "sitzgruppe", "waescheleine", "beet", "sitzgruppe", "garden", "sandkasten", "beet"]
    tries, steps = 0, list(along(street, 7., 3.))
    while tries < 6000 and things:
        tries += 1
        x, z, dx, dz, _ = steps[rng.integers(len(steps))]
        side, reach = rng.choice([-1, 1]), rng.uniform(17, 38)
        x, z = x - dz * side * reach, z + dx * side * reach
        i, k = int(z + src.radius), int(x + src.radius)
        if not (free[i - 2:i + 3, k - 2:k + 3].all() and src.above[i - 2:i + 3, k - 2:k + 3].max() < 1.2 and clear(x, z, 4.)): continue
        if abs(float(src.height(x + 2, z)) - float(src.height(x - 2, z))) + abs(float(src.height(x, z + 2)) - float(src.height(x, z - 2))) > 1.1: continue
        put(things[len(found) % len(things)], x, z, turn_to(dx, dz) + rng.uniform(-12, 12))
        if sum(f["model"] in set(things) for f in found) >= 46: break
    return found, plants


def main():
    folder = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "geo-raw/milmesgrund"
    src = Source(folder)
    street = src.points(src.street)
    widths = {"primary": 7.5, "residential": 5.6, "unclassified": 5.0, "service": 3.0, "track": 2.6}
    roads, src.roads, src.lines = [], [(street, 5.6)], []
    near = lambda line: any(abs(p[0]) < HALF + 40 and abs(p[1]) < HALF + 40 for p in line)
    for way in src.ways.values():
        kind, line = way["tags"].get("highway"), src.points(way)
        if not kind or len(line) < 2 or not near(line): continue
        width = widths.get(kind, 1.6)
        roads.append({**level_kit.road(line, kind, width), "surface": way["tags"].get("surface", "")})
        if way is not src.street: src.roads.append((line, width))
        if kind in ("residential", "service", "unclassified"): src.lines.append(line)
    rivers = [{**level_kit.river(w["tags"].get("name", ""), src.points(w), 1.6), "waterway": "stream", "tunnel": w["tags"].get("tunnel", "no") != "no"}
              for w in src.ways.values() if w["tags"].get("waterway") and near(src.points(w))]
    kinds = {"residential": "built", "allotments": "garden", "forest": "forest", "wood": "forest", "farmland": "farm", "meadow": "meadow", "grass": "meadow", "garages": "built", "commercial": "built"}
    landuse, woods = [], []
    for w in src.ways.values():
        kind = kinds.get(w["tags"].get("landuse") or w["tags"].get("natural"))
        ring = src.points(w)
        if not kind or len(ring) < 4 or not near(ring): continue
        landuse.append({"kind": "built" if kind == "garden" else kind, "rings": [level_kit.pixels(ring)]})
        if kind == "forest": woods.append(ring)
    groups, solid, rings = make_houses(src, street)
    terrain = src.height
    low = level_kit.write_map("milmesgrund", SOURCE, terrain, rivers, roads, solid, landuse)

    info = ROOT / "assets/geo/milmesgrund.json"
    info.write_text(info.read_text(encoding="utf-8").replace('"source": "handmade"', '"source": "geosn"'), encoding="utf-8")

    # Das Spielfeld liegt auf der Straße: unten am Milmesgrund reißt der Riss auf, oben steht die Basis.
    at = {round(p[4]): p for p in along(street, 1.)}
    objects = Objects(terrain, low)
    place = objects.place
    def on_street(name, prefab, t, aside=0., turn=0.):
        x, z, dx, dz, _ = at[t]
        place(name, prefab, round(x - dz * aside, 1), round(z + dx * aside, 1), round(turn_to(-dx, -dz) + turn, 1))  # -z zeigt die Straße hinunter
    on_street("spawn", "spawn_point", 122)
    on_street("zombie-spawn", "spawn_point", 270)
    on_street("riss", "waypoint", 272)
    for i, t in enumerate((248, 226, 205, 185), 1): on_street(f"waypoint-{i}", "waypoint", t)
    on_street("base", "base", 116, 0., 90)
    on_street("held", "waypoint", 128, 1.2)
    on_street("ziel", "waypoint", 143, -1.)
    on_street("kamera", "waypoint", 158)
    on_street("chest-1", "loot_chest", 124, -4.6, 90)
    on_street("chest-2", "loot_chest", 151, 7.6, 90)
    on_street("chest-3", "loot_chest", 199, -7.6, 90)
    on_street("tower-slot-1", "tower_slot", 172, 7.4)
    on_street("tower-slot-2", "tower_slot", 187, -7.4)
    for name, aside in (("wall-1", -7.), ("wall-2", 0.), ("wall-4", 7.)): on_street(name, "wall_section", 203, aside)
    # Zwischenszenen (scenes/prolog-*.cinematic.json) und die Nachbarn im Tutorial
    for name, x, z, turn in (("garten", 54, 14, 0), ("zaun", 45.2, -1.4, 225), ("laterne", -40.8, 94.1, 0), ("nachbarin", 51.2, 6.6, 45), ("freundin", 54.7, 13.1, 70), ("abschied", -47.9, 95., 130)):
        place(name, "waypoint", x, z, turn)
    for i, (name, up) in enumerate((("ziel", .6), ("chest-1", 1.8), ("tower-slot-1", 1.4), ("wall-2", 2.4), ("riss", 8.2)), 1): # Pfeil des Tutorials
        x, y, z = next(o["transform"]["translation"] for o in objects if o["id"] == name)
        place(f"zeiger-{i}", "waypoint", x, z)
        objects[-1]["transform"]["translation"][1] = round(y + up, 2)
    spots = [(o["transform"]["translation"][0], o["transform"]["translation"][2], 4.2 if "slot" in o["id"] or o["id"] == "base" else 2.6) for o in objects]
    paving, gates = make_paving(src, street, rings)
    garden, plants = make_scenery(src, street, rings, woods, spots, gates)
    scenery = [{"model": p["model"], "x": p["x"], "z": p["z"], "turn": 0} for p in paving] + [{"model": g["model"] + part, "x": g["x"], "z": g["z"], "turn": 0} for g in groups for part in ("", "-dach") if not part or any(steep(f, .985 if h["red"] or h["kind"] == "haus" else .93) for h in g["houses"] for f in h["roofs"])] + garden + [
        {"model": "belagerung-blide-1", "x": 56.6, "z": 15.6, "turn": 55}, {"model": "belagerung-schutzwand-1", "x": 52.2, "z": 18.6, "turn": 150}]  # Wilmas Großprojekt
    (ROOT / "assets/geo/milmesgrund_haeuser.json").write_text(json.dumps({"attribution": SOURCE, "groups": groups, "paving": paving}, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")
    say = lambda text: {"do": "message", "text": text}
    level = {
        "formatVersion": 2, "id": "milmesgrund", "mode": "authored", "authored": objects, "generator": None, "overrides": [],
        "world": {"kind": "geo", "heightmapAsset": "milmesgrund-heightmap", "featuresAsset": "milmesgrund-features", "seed": 1902, "grid": 401, "worldSize": SIZE,
                  "landscape": {"era": "modern", "climate": "temperate", "trees": 5200, "bushes": 3800, "treeSpacing": 4, "conifers": 0.2, "treeSize": 1.5, "variants": 3, "grass": 170000, "flowers": 3000, "clearRadius": 5,
                                "wind": 3.5, "windDirection": 70, "life": True, "mood": 1, "colour": 1.12, "scenery": scenery, "plants": plants,
                                "flocks": [{"x": -60, "z": -40, "height": 26, "radius": 40, "count": 14, "size": 1.6}, {"x": 90, "z": 60, "height": 30, "radius": 34, "count": 10, "size": 1.6}]}},
        "logic": {"variables": [], "timers": [], "rules": [{"id": "level-start", "when": {"event": "start"}, "then": [say("Plauen, Am Stillen Grund, heute")]},
                  {"id": "game-over", "when": {"event": "variable", "source": "game.fallen"}, "then": [{"do": "lose", "text": "Die Straße ist verloren! Versuch es noch einmal."}]}]},
        "ambience": {"weather": "clear", "timeOfDay": 17, "wind": 0.2}}
    ground.level_ground(level)
    (ROOT / "levels/milmesgrund.json").write_text(json.dumps(level, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    from collections import Counter
    assert len(scenery) <= 1024 and len(plants) <= 2048
    print(len(plants), "Bäume,", len(groups), "Hausgruppen,", sum(len(g["houses"]) for g in groups), "Gebäude,", len(scenery), "Kulissenteile", dict(Counter(s["model"].split("-")[0] for s in scenery)))


if __name__ == "__main__":
    main()
