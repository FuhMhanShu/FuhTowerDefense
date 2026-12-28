#!/usr/bin/env python3
"""Baut die Level aus echten Karten, die nur eine Beschreibung brauchen: Plauen, Greiz, Voigtsberg, Mylau, Pöhl und die Orte der Sagen.

    git archive origin/geo/storyline geo-raw | tar -xf - -C /tmp     # nur wenn der Ausschnitt neu entstehen soll
    python3 tools/make_orte.py --roh /tmp/geo-raw plauen greiz       # schneidet aus und baut
    python3 tools/make_orte.py                                       # baut alle aus assets/geo neu

Gelände und Straßen sind echt (assets/geo/<ort>.*). Erfunden sind das geebnete Schlachtfeld samt Fahrweg, die Burg und einzelne Höfe; Neubauten fallen
weg. x zeigt nach Osten, z nach Süden. Das Schlachtfeld läuft längs (der Horde entgegen) und quer; die Wegsuche der Engine
deckt 192 x 192 m ab, darum bleiben alle Platzierungen zwischen -66 und 112 m längs und höchstens 62 m quer.
"""
import argparse
import json
import math
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

from level_kit import ROOT, Objects, smooth, to_line, write_level

SIZE = 800
NEW = {"garage", "garages", "shed", "carport", "industrial", "commercial", "warehouse", "retail", "apartments", "school", "kindergarten", "greenhouse", "office", "civic",
       "transformer_tower", "train_station", "fire_station", "public", "allotment_house", "bungalow", "hut", "service", "roof", "parking", "hospital", "university", "sports_hall", "hotel", "castle"}

# mitte: Mitte des Ausschnitts in Pixeln der Rohkarte. feld: Mitte des Schlachtfelds in Metern von dort, richtung: wohin die Horde herkommt (0 = Osten, 90 = Süden).
# burg: (x, z, Drehung, Größe) auf geebnetem Grund. wahrzeichen: (Modell, längs, quer, Drehung) am Schlachtfeld. see: Stauseen von heute werden wieder Tal.
WIESE = [("blumenwiese", a, q, 40 * k) for k, (a, q) in enumerate(((-30, 24), (4, -25), (36, 25), (52, -22), (88, 20), (96, -18), (-66, -24)))]  # Blumen am Rand des Schlachtfelds
PLACES = {
    "plauen": {"name": "Plauen", "mitte": (385, 520), "feld": (-60, -6), "richtung": 0, "burg": (-215, 40, 90, "gross"), "saat": 1122, "kirche": (-170, -75),
               "gruss": "Plauen: Der letzte Ruf. Haltet die Stadt!", "wald": {"trees": 2600, "bushes": 2600}, "mauer": True, "dorf": 150,
               "himmel": {"weather": "clear", "timeOfDay": 17, "wind": 0.45}, "kulisse": {"fields": 6, "farms": 1, "herds": 1, "orchards": 2}},
    "greiz": {"name": "Greiz", "mitte": (372, 372), "feld": (-134, 6), "richtung": 180, "burg": (62, 0, 0, "gross"), "saat": 1209,
              "gruss": "Greiz: Haltet die Furt unter dem Oberen Schloss!", "wald": {"trees": 4300, "bushes": 4200}, "dorf": 60,
              "himmel": {"weather": "clear", "timeOfDay": 15, "wind": 0.3}, "kulisse": {"fields": 5, "farms": 2, "herds": 2, "orchards": 2}},
    "voigtsberg": {"name": "Voigtsberg", "mitte": (421, 566), "feld": (0, 0), "richtung": 0, "burg": (-150, 0, 90, "klein"), "saat": 1249,
                   "gruss": "Schloss Voigtsberg: Haltet den Burgweg!", "wald": {"trees": 5200, "bushes": 5200}, "dorf": 70,
                   "himmel": {"weather": "cloudy", "timeOfDay": 14, "wind": 0.45}, "kulisse": {"fields": 14, "farms": 3, "herds": 4, "orchards": 3}},
    "mylau": {"name": "Mylau", "mitte": (510, 455), "feld": (18, -30), "richtung": 0, "burg": (-118, -62, 60, "klein"), "saat": 1212,
              "gruss": "Mylau: Haltet die Straße zur Burg!", "wald": {"trees": 6000, "bushes": 5000}, "dorf": 60,
              "himmel": {"weather": "clear", "timeOfDay": 16, "wind": 0.35}, "kulisse": {"fields": 9, "farms": 2, "herds": 3, "orchards": 3}},
    "poehl": {"name": "Pöhl", "mitte": (585, 470), "feld": (0, -40), "richtung": 0, "saat": 1964, "see": True, "kirche": (-120, 30),
              "gruss": "Pöhl: Haltet das Dorf im Tal!", "wald": {"trees": 6000, "bushes": 6500}, "dorf": 0, "hoefe": 34,
              "himmel": {"weather": "rain", "timeOfDay": 11, "wind": 0.3}, "kulisse": {"fields": 18, "farms": 5, "herds": 6, "orchards": 5}},
    "schoeneck": {"name": "Schöneck", "mitte": (470, 500), "feld": (-100, -120), "richtung": 210, "saat": 1370, "wahrzeichen": [("drei-kreuze", -72, 17, 90)],
                  "gruss": "Schöneck: Der Wilde Jäger reitet. Haltet die drei Kreuze!", "wald": {"trees": 7000, "bushes": 5500, "conifers": .85}, "dorf": 70,
                  "himmel": {"weather": "clear", "timeOfDay": 16, "wind": 0.55}, "kulisse": {"fields": 7, "farms": 2, "herds": 3, "orchards": 1}},
    "schneckenstein": {"name": "Schneckenstein", "mitte": (583, 523), "feld": (20, -160), "richtung": 165, "saat": 1535, "wahrzeichen": [("topasfelsen", -84, -23, 40)],
                       "gruss": "Schneckenstein: Im Felsen weint es. Haltet die Bergleute und die Nixen am Leben!", "wald": {"trees": 8500, "bushes": 6000, "conifers": .92}, "dorf": 0, "hoefe": 14,
                       "himmel": {"weather": "cloudy", "timeOfDay": 13, "wind": 0.4}, "kulisse": {"fields": 2, "farms": 1, "herds": 1, "orchards": 0}},
    "erlbach": {"name": "Erlbach", "mitte": (600, 480), "feld": (-160, 80), "richtung": 255, "saat": 1303, "wahrzeichen": [("hoher-stein", -84, 25, 0)],
                "gruss": "Erlbach: Unterm Hohen Stein singt einer. Haltet das Tal!", "wald": {"trees": 6500, "bushes": 6000, "conifers": .6}, "dorf": 70,
                "himmel": {"weather": "clear", "timeOfDay": 17, "wind": 0.3}, "kulisse": {"fields": 8, "farms": 3, "herds": 3, "orchards": 3}},
    "landwuest": {"name": "Landwüst", "mitte": (270, 700), "feld": (-20, 20), "richtung": 210, "saat": 1968, "wahrzeichen": [*WIESE],
                  "gruss": "Landwüst: Kuchen, Kühe und drei Nächte Arbeit.", "baum": (-78, 20, 17), "wald": {"trees": 2600, "bushes": 3200, "conifers": 0}, "dorf": 60,
                  "himmel": {"weather": "clear", "timeOfDay": 9, "wind": 0.2}, "kulisse": {"fields": 16, "farms": 4, "herds": 7, "orchards": 6}},
    "badelster": {"name": "Elster", "mitte": (500, 600), "feld": (-160, -60), "richtung": 30, "saat": 1669, "wahrzeichen": [("brunnenhaus", -78, 17, 0), *WIESE],
                  "gruss": "Elster: Haltet die Quelle sauber!", "wald": {"trees": 5200, "bushes": 5200, "conifers": .5}, "dorf": 45,
                  "himmel": {"weather": "clear", "timeOfDay": 10, "wind": 0.15}, "kulisse": {"fields": 9, "farms": 3, "herds": 4, "orchards": 5}},
    "aschberg": {"name": "Aschberg", "mitte": (720, 560), "feld": (-200, 200), "richtung": 195, "saat": 1591, "wahrzeichen": [("berghuette", -80, 19, 90), *WIESE],
                 "gruss": "Aschberg: Hier oben antwortet der Berg.", "wald": {"trees": 6800, "bushes": 4200, "conifers": .9}, "dorf": 22,
                 "himmel": {"weather": "clear", "timeOfDay": 8, "wind": 0.35}, "kulisse": {"fields": 3, "farms": 2, "herds": 6, "orchards": 1}},
}


class Field:
    """Längs und quer auf dem Schlachtfeld."""

    def __init__(self, spec):
        self.middle, self.turn = spec["feld"], spec["richtung"]
        self.c, self.s = math.cos(math.radians(self.turn)), math.sin(math.radians(self.turn))

    def at(self, along, across):
        return round(self.middle[0] + self.c * along - self.s * across, 2), round(self.middle[1] + self.s * along + self.c * across, 2)

    def local(self, x, z):
        x, z = x - self.middle[0], z - self.middle[1]
        return self.c * x + self.s * z, -self.s * x + self.c * z


def castle(x, z, turn, kind):
    """Kulisse aus Mauern, Türmen und Bergfried um (x, z); `turn` dreht die ganze Burg."""
    long, deep = (3, 2) if kind == "gross" else (2, 2)
    w, d = long * 14, deep * 14  # Mauerstücke sind 14 m lang
    a = math.radians(turn)
    parts = []

    def put(model, px, pz, own=0.0):
        parts.append((model, round(x + math.cos(a) * px + math.sin(a) * pz, 2), round(z - math.sin(a) * px + math.cos(a) * pz, 2), round((own + turn) % 360, 1)))
    for i in range(long):
        at = -w / 2 + 7 + 14 * i
        put("castle-wall", at, -d / 2, 0)
        if kind != "gross" or i != 1:  # vorn bleibt Platz fürs Tor
            put("castle-wall", at, d / 2, 180)
    for i in range(deep):
        at = -d / 2 + 7 + 14 * i
        put("castle-wall", -w / 2, at, 90)
        put("castle-wall", w / 2, at, -90)
    for px in (-w / 2, w / 2):
        for pz in (-d / 2, d / 2):
            put("castle-tower", px, pz)
    put("castle-keep", w / 2 - 11, -d / 2 + 10)
    put("castle-old-palace", -w / 2 + 15, -d / 2 + 6.5)
    if kind == "gross":
        put("castle-new-palace", -4, d / 2 - 8, 180)
    return parts, math.hypot(w, d) / 2 + 5


def shape(ident, spec):
    """Ebnet Schlachtfeld und Burgplatz, räumt Neubauten weg, legt den Fahrweg. Einmal je Ausschnitt."""
    path = ROOT / f"assets/geo/{ident}.png"
    info = json.loads(path.with_suffix(".json").read_text(encoding="utf-8"))
    if info.get("shaped"):
        return
    field = Field(spec)
    height = np.array(Image.open(path)).astype(float) / 65535 * (info["maxMeters"] - info["minMeters"]) + info["minMeters"]
    n = height.shape[0] - 1
    side = np.arange(n + 1) / n * SIZE - SIZE / 2
    x, z = np.meshgrid(side, side)
    path_f = ROOT / f"assets/geo/{ident}_features.json"
    data = json.loads(path_f.read_text(encoding="utf-8"))
    pixel = lambda p: [round((v + SIZE / 2) / SIZE * n, 2) for v in p]
    metre = lambda p: (p[0] / n * SIZE - SIZE / 2, p[1] / n * SIZE - SIZE / 2)
    if spec.get("see"):  # die Talsperre von 1964: Unter dem Wasser lag das Tal der Trieb
        mask = Image.new("L", (n + 1, n + 1))
        draw = ImageDraw.Draw(mask)
        for lake in data["lakes"]:
            for ring in lake.get("rings", []):
                if len(ring) > 2:
                    draw.polygon([tuple(p) for p in ring], fill=255)
        from scipy.ndimage import distance_transform_edt, gaussian_filter
        deep = distance_transform_edt(np.array(mask) > 0) * SIZE / n
        height -= gaussian_filter(np.minimum(26, 26 * (1 - np.exp(-deep / 55))), 6)
        data["lakes"] = []
        # Der Bach folgt dem Talgrund: je Zeile der tiefste Punkt, geglättet.
        rows = np.linspace(n * .02, n * .98, 26).astype(int)
        low = np.array([int(np.argmin(gaussian_filter(height, 3)[r, n // 2:])) + n // 2 for r in rows], dtype=float)
        for _ in range(6):
            low[1:-1] = (low[:-2] + 2 * low[1:-1] + low[2:]) / 4
        if height[rows[0], int(low[0])] < height[rows[-1], int(low[-1])]:
            rows, low = rows[::-1], low[::-1]
        data["rivers"].append({"waterway": "river", "name": "Trieb", "width": 7.0, "tunnel": False, "points": [[float(a), float(b)] for a, b in zip(low, rows)]})
    along, across = field.local(x, z)
    # Quer eben, längs die mittlere Steigung des echten Geländes.
    line = np.arange(-120, 171, 10)
    real = []
    for a in line:
        px = [field.at(a, q) for q in range(-20, 21, 5)]
        real.append(np.mean([height[int(np.clip(pixel(p)[1], 0, n)), int(np.clip(pixel(p)[0], 0, n))] for p in px]))
    slope = np.polyfit(line, real, 1)
    slope[0] = np.clip(slope[0], -.09, .02)
    level = np.polyval([slope[0], np.mean(real) - slope[0] * np.mean(line)], along)
    away = np.hypot(np.maximum(0, np.maximum(along - 118, -72 - along)), np.maximum(0, np.abs(across) - 30))
    height += (level - height) * smooth(1 - away / 45)
    if "burg" in spec:
        bx, bz, _, _ = spec["burg"]
        radius = castle(*spec["burg"])[1]
        gone = np.hypot(x - bx, z - bz)
        top = np.quantile(height[gone < radius], .75)
        height += (top - height) * smooth(1 - (gone - radius) / 30)
    low, high = float(height.min()), float(height.max())
    Image.fromarray(np.round((height - low) / (high - low) * 65535).astype(np.uint16)).save(path)
    info.update(minMeters=low, maxMeters=high, shaped=True)
    path.with_suffix(".json").write_text(json.dumps(info, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    middle = lambda ring: [sum(metre(p)[k] for p in ring) / len(ring) for k in (0, 1)]
    clear = lambda px, pz, more=0: (lambda a, q: -84 - more < a < 128 + more and abs(q) < 34 + more)(*field.local(px, pz)) or (
        "burg" in spec and math.dist((px, pz), spec["burg"][:2]) < castle(*spec["burg"])[1] + 8 + more)
    data["lakes"] = [l for l in data["lakes"] if not any(clear(*metre(p), 10) for ring in l.get("rings", []) for p in ring)]
    kept = []
    for b in data["buildings"]:
        ring = [metre(p) for p in b["ring"]]
        cx, cz = middle(b["ring"])
        area = abs(sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(ring, ring[1:]))) / 2
        church = b["building"] in ("church", "chapel")
        if b["building"] in NEW or area < 28 or (area > 340 and not church) or clear(cx, cz) or spec.get("see"):
            continue
        b["levels"], b["height"] = 0, 0.0
        kept.append(b)
    # Im Mittelalter reichte der Ort nur um den Kern; außerhalb stehen heute Neubauviertel.
    core = spec["feld"]
    if spec.get("dorf"):
        near = sorted(kept, key=lambda b: math.dist(middle(b["ring"]), core))
        kept = near[:spec["dorf"] * 2]
    lanes = [r for r in data["roads"] if r["highway"] in ("residential", "primary", "secondary", "tertiary", "unclassified", "track", "living_street")]
    data["roads"] = [r for r in lanes if not any(clear(*metre(p), 4) for p in r["points"])
                     and (not kept or min(math.dist(metre(p), core) for p in r["points"]) < 330)]
    for r in data["roads"]:
        r["width"], r["lanes"], r["surface"] = min(float(r.get("width") or 5), 5.5), 0, ""
        r["highway"] = "track" if r["highway"] == "track" else "residential"
        r["bridge"], r["tunnel"], r["layer"] = r.get("bridge", False), False, r.get("layer", 0) if r.get("bridge") else 0
    # Fahrweg der Horde, bis zur nächsten Straße hinter der Basis.
    way = [field.at(a, q) for a, q in ((165, 3), (124, 0), (94, 2), (46, 3.5), (8, 0), (-20, -3.5), (-58, 0), (-92, -4))]
    street = [metre(p) for r in data["roads"] for p in r["points"]]
    if street:
        end = min(street, key=lambda p: math.dist(p, way[-1]))
        if math.dist(end, way[-1]) < 160:
            way.append(end)
    lane = lambda name, points, width: {"highway": "residential", "name": name, "bridge": False, "tunnel": False, "layer": 0, "width": width, "lanes": 0, "surface": "", "footway": "", "points": [pixel(p) for p in points]}
    data["roads"].append(lane("Heerweg", way, 5.0))
    rng = np.random.default_rng(spec["saat"])
    if spec.get("hoefe"):  # das alte Dorf, frei nachgebaut: zwei Gassen beiderseits des Schlachtfelds
        lanes = [[field.at(a, q + 5 * math.sin(a / 40)) for a in range(-170, 121, 29)] for q in (58, -58)] + [[field.at(-96, q) for q in (-58, -20, 20, 58)]]
        for k, points in enumerate(lanes):
            data["roads"].append(lane(("Kirchgasse", "Mühlgasse", "Anger")[k], points, 4.5))
        tries = 0
        while len(kept) < spec["hoefe"] and tries < 4000:
            tries += 1
            points = lanes[rng.integers(2)]
            i = rng.integers(len(points) - 1)
            a, b = np.array(points[i]), np.array(points[i + 1])
            u = (b - a) / np.linalg.norm(b - a)
            v = np.array([-u[1], u[0]]) * rng.choice([-1, 1])
            w, d = rng.uniform(9, 15), rng.uniform(7, 9.5)
            c = a + (b - a) * rng.random() + v * (4.5 + d / 2 + rng.uniform(0, 9))
            if clear(*c, 6) or any(math.dist(c, middle(o["ring"])) < 17 for o in kept) or math.dist(c, spec.get("kirche", (9e3, 9e3))) < 26:
                continue
            ring = [c + u * s * w / 2 + v * t * d / 2 for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1))]
            if min(to_line(np.array([p[0]]), np.array([p[1]]), l)[0][0] for p in ring for l in lanes) < 3.4:
                continue
            kept.append({"building": "house", "name": "", "levels": 0, "height": 0.0, "roofShape": "", "ring": [pixel(p) for p in ring]})
    if spec.get("kirche"):
        kx, kz = spec["kirche"]
        kept = [b for b in kept if math.dist(middle(b["ring"]), (kx, kz)) > 24]
        kept.append({"building": "church", "name": "Kirche", "levels": 0, "height": 0.0, "roofShape": "",
                     "ring": [pixel((kx + a, kz + b)) for a, b in ((-14, -6.5), (14, -6.5), (14, 6.5), (-14, 6.5), (-14, -6.5))]})
    data["buildings"] = kept
    data["landuse"] = [u for u in data["landuse"] if u.get("kind") in ("forest", "meadow", "farmland", "orchard", "grass")]
    print(ident, len(kept), "Häuser,", len(data["roads"]), "Straßen")
    path_f.write_text(json.dumps(data, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")


def ground(ident):
    path = ROOT / f"assets/geo/{ident}.png"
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


def build(ident, spec):
    shape(ident, spec)
    field = Field(spec)
    objects = Objects(ground(ident), 0.0)

    def place(name, prefab, along, across, turn=0.0):
        objects.place(name, prefab, *field.at(along, across), round((turn - field.turn) % 360, 1))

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
    for row, along in enumerate((38, -10)):
        for i in range(5):
            place(f"wall-{row * 5 + i + 1}", "wall_section", along, -14 + 7 * i, 90)
            if i != 2:
                place(f"ditch-{row * 5 + i + 1}", "wall_section", along + 6, -14 + 7 * i, 90)
    place("boulder-1", "waypoint", 28, 1.5, 270)
    place("boulder-2", "waypoint", -20, 0, 270)
    for i, (a, b) in enumerate([(90, -3), (84, 5), (56, 1), (51, 8)], 1):
        place(f"barrel-{i}", "waypoint", a, b)
    place("beam-1", "waypoint", 52, -4)
    place("beam-2", "waypoint", 2, -5)
    for i, (a, b) in enumerate([(20, -20), (-40, 20), (70, 19)], 1):
        place(f"chest-{i}", "loot_chest", a, b)
    for name, a, b, turn in (("lair-1", -50, 27, 20), ("lair-2", 24, 28, 0), ("lair-3", 62, -27, 180), ("lair-rock", 62, -30.4, 180)):
        place(name, "waypoint", a, b, turn)
    place("fackel-1", "waypoint", -52, -7)
    place("fackel-2", "waypoint", -52, 7)
    scenery = list(castle(*spec["burg"])[0]) if "burg" in spec else []
    for model, a, b, turn in spec.get("wahrzeichen", ()):
        scenery.append((model, *field.at(a, b), round((turn - field.turn) % 360, 1)))
    if spec.get("mauer"):  # ein Stück Stadtmauer hinter der Basis, der Weg führt durchs Tor
        for i in range(-4, 5):
            if i:
                x, z = field.at(-86, 14 * i + (-7 if i > 0 else 7) + (4.5 if i > 0 else -4.5))
                scenery.append(("castle-wall", x, z, round((-90 - field.turn) % 360, 1)))
        for q in (-5.5, 5.5):
            x, z = field.at(-86, q)
            scenery.append(("castle-tower", x, z, 0.0))
    # Höfe, Weiden und die Mühle halten Abstand von Burg und Stadtmauer
    keep = [(spec["burg"][0], spec["burg"][1], 45)] if "burg" in spec else []
    keep += [(x, z, 14) for model, x, z, _ in scenery if model.startswith("castle-") and spec.get("mauer")]
    keep += [(*field.at(a, b), 14) for _, a, b, _ in spec.get("wahrzeichen", ())] + ([(*field.at(*spec["baum"][:2]), 14)] if "baum" in spec else [])
    tree = {}
    if "baum" in spec:
        a, b, high = spec["baum"]
        x, z = field.at(a, b)
        scenery.append(("dorflinde", round(x - 10, 2), z, 0.0))  # squareAside in oberland.hpp
        tree["plants"] = [dict(zip(("x", "z", "height"), (*field.at(a, b), high)))]
    write_level(ident, objects, spec["saat"], {"clearRadius": 10, "wind": 6, "windDirection": 100, **spec["wald"], **tree}, [spec["gruss"]], spec["himmel"],
                look=field.at(-60, 0), size=SIZE, scenery=scenery, spread=1.1, keep=keep, **spec["kulisse"])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("orte", nargs="*", help="ohne Angabe: alle")
    parser.add_argument("--roh", help="Ordner mit <ort>/<ort>.png, .json und _osm.json: Ausschnitte neu erzeugen")
    args = parser.parse_args()
    for ident in args.orte or PLACES:
        spec = PLACES[ident]
        if args.roh:
            target = ROOT / f"assets/geo/{ident}"
            subprocess.run([sys.executable, str(ROOT / "tools/crop_geo.py"), f"{args.roh}/{ident}/{ident}", *map(str, spec["mitte"]), str(SIZE), str(target)], check=True, stdout=subprocess.DEVNULL)
            (ROOT / f"assets/geo/{ident}_osm.json").replace(ROOT / f"assets/geo/{ident}_features.json")
        build(ident, spec)


if __name__ == "__main__":
    main()
