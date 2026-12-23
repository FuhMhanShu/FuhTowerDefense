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
