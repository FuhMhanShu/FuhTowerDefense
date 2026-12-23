#!/usr/bin/env python3
"""Schneidet aus einer Geokarte (Höhen + OSM) ein Quadrat in echten Metern aus.

Aufruf: python3 tools/crop_geo.py assets/geo/adorf 615 592 800 assets/geo/adorf-markt
        QUELLE MITTE_X MITTE_Y (Pixel der Höhenkarte) KANTE_IN_METERN ZIEL
Die Höhen werden auf das Doppelte verfeinert, damit das Gelände nicht eckig wirkt.
"""
import json
import sys

import numpy as np
from PIL import Image

FINER = 2


def points(feature):
    if "points" in feature:
        return [feature["points"]]
    return feature["rings"] if "rings" in feature else [feature["ring"]]


def along(chain, count):
    """`count` Punkte in gleichen Abständen auf einem Linienzug."""
    chain = np.array(chain, dtype=float)
    step = np.r_[0, np.cumsum(np.hypot(*np.diff(chain, axis=0).T))]
    at = np.linspace(0, step[-1], count)
    return np.stack([np.interp(at, step, chain[:, k]) for k in (0, 1)], axis=1)


def as_river(lake, height, meters_per_pixel):
    """Lange, schmale Wasserflächen sind Flüsse: OSM kennt die Weiße Elster hier nur als Fläche.
    Die Engine legt eine Fläche flach wie einen See an; ein Flusslauf hat Gefälle, Bett und Strömung."""
    if len(lake["rings"]) != 1:
        return None
    ring = np.array(lake["rings"][0], dtype=float)
    if np.allclose(ring[0], ring[-1]):
        ring = ring[:-1]
    x, y = ring.T
    area = abs(np.dot(x, np.roll(y, -1)) - np.dot(y, np.roll(x, -1))) / 2
    length = np.hypot(*(ring - np.roll(ring, -1, axis=0)).T).sum() / 2
    width = area / length
    if length < 15 * width:
        return None
    distance = np.hypot(x[:, None] - x[None], y[:, None] - y[None])
    a, b = sorted(np.unravel_index(distance.argmax(), distance.shape))  # Quelle und Mündung
    count = max(8, int(length * meters_per_pixel / 8))
    left = along(ring[a:b + 1], count)
    right = along(np.r_[ring[b:], ring[:a + 1]][::-1], count)
    # Gegenüberliegende Ufer: Die Bögen sind verschieden lang, deshalb der nächste Punkt statt des gleichen Anteils.
    opposite = right[np.hypot(left[:, None, 0] - right[None, :, 0], left[:, None, 1] - right[None, :, 1]).argmin(axis=1)]
    middle = (left + opposite) / 2
    inside = lambda p: height[int(np.clip(p[1], 0, height.shape[0] - 1)), int(np.clip(p[0], 0, height.shape[1] - 1))]
    tenth = max(2, count // 10)
    if np.mean([inside(p) for p in middle[:tenth]]) < np.mean([inside(p) for p in middle[-tenth:]]):
        middle = middle[::-1]  # OSM zeichnet Flüsse mit der Strömung, also bergab
    return {"waterway": "river", "name": lake.get("name") or "", "width": round(width * meters_per_pixel, 1),
            "tunnel": False, "points": middle.tolist()}


def main():
    source, cx, cy, meters, target = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), float(sys.argv[4]), sys.argv[5]
    info = json.load(open(source + ".json", encoding="utf-8"))
    osm = json.load(open(source + "_osm.json", encoding="utf-8"))
    height = np.array(Image.open(source + ".png")).astype(np.float32)
    span = info["maxMeters"] - info["minMeters"]
    real = info["minMeters"] + height / 65535.0 * span

    half = round(meters / info["metersPerPixel"] / 2)
    x0, y0 = cx - half, cy - half
    if x0 < 0 or y0 < 0 or cx + half >= info["width"] or cy + half >= info["height"]:
        sys.exit("Der Ausschnitt ragt über die Karte hinaus")
    cut = real[y0:y0 + 2 * half + 1, x0:x0 + 2 * half + 1]
    size = (cut.shape[0] - 1) * FINER + 1
    # Ecken bleiben Ecken: Pixel k der neuen Karte liegt bei k / FINER der alten.
    grid = np.arange(size) / FINER
    old = np.arange(cut.shape[0])
    rows = np.stack([np.interp(grid, old, row) for row in cut])
    fine = np.stack([np.interp(grid, old, column) for column in rows.T]).T
    for _ in range(2):  # Knicke zwischen den alten Pixeln glätten
        p = np.pad(fine, 1, mode="edge")
        fine = (p[:-2, 1:-1] + p[2:, 1:-1] + p[1:-1, :-2] + p[1:-1, 2:] + 4 * fine) / 8
    low, high = float(fine.min()), float(fine.max())
    Image.fromarray(np.round((fine - low) / (high - low) * 65535).astype(np.uint16)).save(target + ".png")

    west, south, east, north = info["bbox"]
    lon = lambda x: west + (east - west) * x / info["width"]
    lat = lambda y: north - (north - south) * y / info["height"]
    box = [round(v, 6) for v in (lon(x0), lat(y0 + 2 * half), lon(x0 + 2 * half), lat(y0))]
    out = {k: info[k] for k in ("encoding", "projection", "source", "attribution") if k in info}
    out.update(minMeters=low, maxMeters=high, metersPerPixel=info["metersPerPixel"] / FINER, width=size, height=size, bbox=box)
    json.dump(out, open(target + ".json", "w", encoding="utf-8"), indent=2, ensure_ascii=False)

    margin = 20  # Pixel: Straßen und Flüsse sollen bis über den Rand laufen
    move = lambda ring: [[round((x - x0) * FINER, 2), round((y - y0) * FINER, 2)] for x, y in ring]
    lakes = []
    for lake in osm["lakes"]:
        river = as_river(lake, real, info["metersPerPixel"])
        if river is None:
            lakes.append(lake)
            continue
        # Nur das Stück auf der Karte, sonst fehlen dort die Höhen.
        river["points"] = [p for p in river["points"] if x0 - 2 < p[0] < x0 + 2 * half + 2 and y0 - 2 < p[1] < y0 + 2 * half + 2]
        if len(river["points"]) > 2:
            print("Fluss aus Fläche:", river["width"], "m breit,", len(river["points"]), "Punkte")
            osm["rivers"].append(river)
    osm["lakes"] = lakes
    for kind in ("rivers", "lakes", "roads", "buildings", "landuse"):
        kept = []
        for feature in osm[kind]:
            every = [p for ring in points(feature) for p in ring]
            xs, ys = [p[0] for p in every], [p[1] for p in every]
            if max(xs) < x0 - margin or min(xs) > x0 + 2 * half + margin or max(ys) < y0 - margin or min(ys) > y0 + 2 * half + margin:
                continue
            for key in ("points", "ring"):
                if key in feature:
                    feature[key] = move(feature[key])
            if "rings" in feature:
                feature["rings"] = [move(ring) for ring in feature["rings"]]
            kept.append(feature)
        osm[kind] = kept
        print(kind, len(kept))
    osm.update(heightmapWidth=size, heightmapHeight=size, bbox=box)
    json.dump(osm, open(target + "_osm.json", "w", encoding="utf-8"), separators=(",", ":"), ensure_ascii=False)
    print(f"{size} x {size} Pixel, {(size - 1) * info['metersPerPixel'] / FINER:.1f} m, Höhe {low:.1f} bis {high:.1f} m")


if __name__ == "__main__":
    main()
