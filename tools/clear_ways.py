#!/usr/bin/env python3
"""Hält Wege frei: Felder und Beete dürfen auf keiner Straße und keinem Feldweg liegen.

`shortfalls(level, features)` nennt, was auf einem Weg liegt (nutzt tests/check_project.py), `clear(level, features)`
kürzt Felder auf ihre größte freie Fläche. Aufruf ohne Argumente: alle Level prüfen, mit --schreiben auch kürzen."""
import json
import math
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
GARDEN = (8.2, 6.2)  # Breite und Länge des Modells „garden“ (farm.hpp)


def ways(level, features):
    """Alle Wege als Punkte alle halbe Meter: x, z, halbe Breite."""
    size, w, h = level["world"]["worldSize"], features["heightmapWidth"] - 1, features["heightmapHeight"] - 1
    lines = [([(x / w * size - size / 2, z / h * size - size / 2) for x, z in r["points"]],
              max(r.get("width", 0) / 2, 1.2 if r["highway"] in ("footway", "path", "track", "steps") else 2.4)) for r in features["roads"] if not r.get("tunnel")]
    lines += [(p["points"], p["width"] / 2) for p in level["world"]["landscape"].get("paths", [])]
    out = [np.empty((0, 3))]
    for points, half in lines:
        for a, b in zip(points, points[1:]):
            t = np.linspace(0, 1, max(2, int(math.dist(a, b) * 2) + 1))[:, None]
            line = np.array(a) + t * (np.array(b) - np.array(a))
            out.append(np.column_stack([line, np.full(len(line), half)]))
    return np.concatenate(out)


def local(points, x, z, turn):
    """Punkte in den Achsen eines gedrehten Rechtecks: quer (Breite) und längs."""
    c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    dx, dz = points[:, 0] - x, points[:, 1] - z
    return c * dx - s * dz, s * dx + c * dz


def depth(points, x, z, width, length, turn):
    """Wie weit ein Weg in das Rechteck ragt, in Metern (negativ: Abstand)."""
    a, b = local(points, x, z, turn)
    ox, oz = np.abs(a) - width / 2, np.abs(b) - length / 2
    away = np.hypot(np.maximum(ox, 0), np.maximum(oz, 0)) + np.minimum(np.maximum(ox, oz), 0)
    return float((points[:, 2] - away).max(initial=-99))


def shortfalls(level, features):
    look, points = level["world"]["landscape"], ways(level, features)
    things = [("Beet", s["x"], s["z"], *GARDEN, s.get("turn", 0)) for s in look.get("scenery", []) if s["model"] == "garden"]
    things += [("Feld", f["x"], f["z"], f["width"], f["length"], f.get("turn", 0)) for f in look.get("fields", [])]
    return [f"{t[0]} bei {t[1]:.0f}/{t[2]:.0f} ragt {d:.1f} m auf einen Weg" for t in things if (d := depth(points, *t[1:])) > .05]


def largest(free):
    """Größtes freies Rechteck in einem Raster: Zeile von/bis, Spalte von/bis (bis ausschließlich)."""
    best, high = (0, 0, 0, 0, 0), np.zeros(free.shape[1], int)
    for row in range(free.shape[0]):
        high = np.where(free[row], high + 1, 0)
        stack = []
        for k, h in enumerate([*high, 0]):
            start = k
            while stack and stack[-1][1] >= h:
                start, tall = stack.pop()
                best = max(best, (tall * (k - start), row + 1 - tall, row + 1, start, k))
            stack.append((start, h))
    return best[1:]


def clear(level, features, gap=.5):
    look, points, kept, cut = level["world"]["landscape"], ways(level, features), [], 0
    for f in look.get("fields", []):
        if depth(points, f["x"], f["z"], f["width"], f["length"], f.get("turn", 0)) <= .05:
            kept.append(f)
            continue
        cut += 1
        cell, a, b = .5, *local(points, f["x"], f["z"], f.get("turn", 0))
        free = np.ones((int(f["length"] / cell), int(f["width"] / cell)), bool)
        gz, gx = np.mgrid[:free.shape[0], :free.shape[1]]
        gx, gz = (gx + .5) * cell - f["width"] / 2, (gz + .5) * cell - f["length"] / 2
        for px, pz, half in zip(a, b, points[:, 2]):
            if abs(px) < f["width"] and abs(pz) < f["length"]:
                free &= np.hypot(gx - px, gz - pz) > half + gap
        r0, r1, c0, c1 = largest(free)
        width, length = (c1 - c0) * cell, (r1 - r0) * cell
        if min(width, length) < 8:
            continue  # ein Rest lohnt nicht
        across, along = (c0 + c1) / 2 * cell - f["width"] / 2, (r0 + r1) / 2 * cell - f["length"] / 2
        c, s = math.cos(math.radians(f.get("turn", 0))), math.sin(math.radians(f.get("turn", 0)))
        kept.append({**f, "x": round(f["x"] + c * across + s * along, 1), "z": round(f["z"] - s * across + c * along, 1), "width": round(width, 1), "length": round(length, 1)})
    dropped = len(look.get("fields", [])) - len(kept)
    if cut:
        look["fields"] = kept
    return cut, dropped


if __name__ == "__main__":
    project = json.loads((ROOT / "project.json").read_text())
    assets = {a["id"]: a["path"] for a in project["assets"]} if isinstance(project["assets"], list) else project["assets"]
    for path in project["levels"]:
        text = (ROOT / path).read_text()
        level = json.loads(text)
        if "featuresAsset" not in level["world"] or "landscape" not in level["world"]:
            continue
        features = json.loads((ROOT / assets[level["world"]["featuresAsset"]]).read_text())
        if "--schreiben" in sys.argv:
            cut, dropped = clear(level, features)
            if cut:
                indent = 2 if text.startswith("{\n") else None
                (ROOT / path).write_text(json.dumps(level, ensure_ascii=False, indent=indent) + ("\n" if text.endswith("\n") else ""))
                print(f"{path}: {cut} Felder gekürzt, davon {dropped} entfallen")
        for line in shortfalls(level, features):
            print(f"{path}: {line}")
