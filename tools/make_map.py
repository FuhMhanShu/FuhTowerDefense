#!/usr/bin/env python3
"""Malt den Grund der Tafeln: assets/hud/reisekarte.png und aspekte.png. Selbst gezeichnet, keine Kartendaten.

Die Lage der Orte ist ungefähr und steht auch in journey.hpp (`places`): place(lon, lat) gibt sie aus.

    python3 tools/make_map.py
"""
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[1] / "assets/hud"
W, H, S = 1080, 720, 2
PLACES = {"Adorf": (12.26, 50.32), "Elsterberg": (12.17, 50.607), "Osterburg": (12.06, 50.77), "Syrau": (12.08, 50.54), "Plauen": (12.14, 50.495)}
ELSTER = [(12.33, 50.235), (12.27, 50.31), (12.18, 50.41), (12.15, 50.45), (12.135, 50.50), (12.19, 50.555), (12.165, 50.60), (12.20, 50.65), (12.13, 50.70), (12.08, 50.765), (12.09, 50.84)]
INK = (62, 40, 26)


def place(lon, lat):
    """0..1 von links oben, Norden oben."""
    return (lon - 11.80) / .72, 1 - (lat - 50.26) / .57


def smooth(points, steps=14):
    """Catmull-Rom durch alle Punkte."""
    p = [points[0], *points, points[-1]]
    out = []
    for i in range(1, len(p) - 2):
        a, b, c, d = (np.array(q, float) for q in p[i - 1:i + 3])
        for t in np.linspace(0, 1, steps, endpoint=False):
            out.append(tuple(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)))
    return [*out, tuple(points[-1])]


def noise(rng, cells):
    small = Image.fromarray(rng.normal(0, 1, (cells * 2 // 3 + 2, cells + 2)).astype(np.float32), "F")
    return np.asarray(small.resize((W * S, H * S), Image.BICUBIC))


def aspects():
    """Vier Runensteine unter dem Nachthimmel, je Aspekt einer."""
    rng = np.random.default_rng(3)
    y, x = np.mgrid[0:H * S, 0:W * S].astype(np.float32)
    v = y / (H * S)
    sky = np.array((26, 34, 74), np.float32) * (1 - v[..., None]) + np.array((74, 66, 108), np.float32) * v[..., None]
    wave = v - .20 - .07 * np.sin(x / (W * S) * 7 + 1) - .03 * np.sin(x / (W * S) * 17)
    glow = np.exp(-np.clip(-wave, 0, 1) * 9) * (wave < 0) + np.exp(-np.clip(wave, 0, 1) * 30) * (wave >= 0)  # Nordlicht
    sky += glow[..., None] * np.array((30, 150, 110), np.float32) * (.55 + .25 * noise(rng, 60)[..., None].clip(-1, 1))
    im = Image.fromarray(np.clip(sky, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im, "RGBA")
    for _ in range(170):
        px, py, r = rng.uniform(0, W * S), rng.uniform(0, .5 * H * S), rng.uniform(.6, 1.7) * S
        d.ellipse([px - r, py - r, px + r, py + r], fill=(255, 250, 220, int(rng.uniform(90, 230))))
    d.polygon([(0, H * S), (0, 670 * S), *[(k * W * S / 20, (664 + 10 * math.sin(1.7 * k)) * S) for k in range(21)], (W * S, H * S)], fill=(40, 70, 48), outline=INK)
    tints = ((120, 62, 54), (56, 84, 128), (128, 104, 56), (62, 104, 64))
    for k, tint in enumerate(tints):
        l, r, top, low = (10 + 270 * k) * S, (252 + 270 * k) * S, 26 * S, 700 * S
        rough = lambda n: rng.uniform(-5, 5) * S * n
        shape = [(l + rough(1), low), (l + rough(.6), 300 * S), (l + 10 * S, 96 * S), (l + 60 * S, top + 8 * S + rough(1)), ((l + r) / 2, top + rough(1)), (r - 56 * S, top + 12 * S), (r - 8 * S, 104 * S), (r + rough(.6), 320 * S), (r + rough(1), low)]
        d.polygon([(a + 7 * S, b + 5 * S) for a, b in shape], fill=(0, 0, 0, 90))
        d.polygon(shape, fill=(98, 100, 112), outline=INK)
        d.line([*shape, shape[0]], fill=INK, width=4 * S, joint="curve")
        inner = [((a - (l + r) / 2) * .93 + (l + r) / 2, (b - 362 * S) * .965 + 362 * S) for a, b in shape]
        d.polygon(inner, fill=(*tint, 150))
        d.line([*inner, inner[0]], fill=(*[min(255, 2 * c) for c in tint], 170), width=2 * S, joint="curve")
        for _ in range(26):  # Kerben im Stein
            px, py, a = rng.uniform(l + 20 * S, r - 20 * S), rng.uniform(70 * S, 680 * S), rng.uniform(-.5, .5)
            d.line([(px, py), (px + 14 * S * math.cos(a), py + 14 * S * math.sin(a))], fill=(0, 0, 0, 46), width=2 * S)
        for n in range(9):  # Runen am rechten Rand
            px, py, c = r - 20 * S, (150 + 60 * n) * S, (*[min(255, int(2.1 * q)) for q in tint], 80)
            d.line([(px, py), (px, py + 34 * S)], fill=c, width=3 * S)
            side = -1 if n % 2 else 1
            d.line([(px, py + (4 + 5 * (n % 3)) * S), (px - 11 * S * side * (1 if n % 3 else .6), py + (14 + 5 * (n % 3)) * S)], fill=c, width=3 * S)
            if n % 3:
                d.line([(px, py + 18 * S), (px + 11 * S * side, py + 26 * S)], fill=c, width=3 * S)
    save(im.resize((W, H), Image.LANCZOS), "aspekte.png")


def save(im, name):
    im = im.quantize(255, method=Image.Quantize.MAXCOVERAGE, kmeans=3, dither=Image.Dither.NONE)
    OUT.mkdir(exist_ok=True)
    im.save(OUT / name)
    print(name, (OUT / name).stat().st_size // 1024, "KB")


def main():
    aspects()
    rng = np.random.default_rng(7)
    y, x = np.mgrid[0:H * S, 0:W * S].astype(np.float32)
    u, v = x / (W * S), y / (H * S)
    # Gelände: im Norden heller, nach Südosten steigt das Gebirge an.
    height = .55 * noise(rng, 7) + .30 * noise(rng, 15) + .12 * noise(rng, 40) + 2.2 * np.clip(u + v - 1.05, 0, 1)
    back = np.pad(height, ((3 * S, 0), (3 * S, 0)), "edge")[:H * S, :W * S]
    light = np.clip(1 + 34 * (height - back) / S / 3, .74, 1.24)
    low, mid, high = (np.array(c, np.float32) for c in ((196, 208, 116), (156, 184, 92), (150, 146, 96)))
    t = np.clip((height + 1.1) / 2.2, 0, 1)[..., None]
    ground = np.where(t < .5, low + (mid - low) * t * 2, mid + (high - mid) * (t * 2 - 1))
    # In Stufen wie ein Comic-Druck
    ground = np.round(ground * light[..., None] / 9) * 9 + 2.2 * noise(rng, 420)[..., None]
    im = Image.fromarray(np.clip(ground, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im, "RGBA")
    at = lambda q: (q[0] * W * S, q[1] * H * S)
    near = lambda px, py, points, r: any(math.hypot(px - a, py - b) < r * S for a, b in points)
    spots = [at(place(*q)) for q in PLACES.values()]
    river = [at(place(*q)) for q in smooth(ELSTER)]
    # Felder
    for _ in range(150):
        px, py = rng.uniform(0, W * S), rng.uniform(0, H * S)
        if near(px, py, river[::4], 18) or near(px, py, spots, 26) or px / W + py / H > 2 * 1.32:
            continue
        a, w, h = rng.uniform(0, math.pi), rng.uniform(9, 20) * S, rng.uniform(6, 12) * S
        turn = lambda i, k: (px + i * w * math.cos(a) - k * h * math.sin(a), py + i * w * math.sin(a) + k * h * math.cos(a))
        colour = [(232, 206, 98), (208, 186, 84), (176, 200, 84), (170, 128, 82)][rng.integers(4)]
        d.polygon([turn(-1, -1), turn(1, -1), turn(1, 1), turn(-1, 1)], fill=(*colour, 215), outline=(*INK, 120))
        for k in np.linspace(-.7, .7, 5):
            d.line([turn(-.95, k), turn(.95, k)], fill=(*INK, 50), width=S)
    # Fluss und Bäche
    for lon, lat, to in ((12.40, 50.42, (12.18, 50.41)), (11.93, 50.44, (12.14, 50.47)), (12.36, 50.60, (12.19, 50.63)), (11.90, 50.66, (12.10, 50.735))):
        mid = ((lon + to[0]) / 2, (lat + to[1]) / 2 + .018)
        line = [at(place(*q)) for q in smooth([(lon, lat), mid, to])]
        d.line(line, fill=(*INK, 200), width=5 * S, joint="curve")
        d.line(line, fill=(104, 176, 206), width=3 * S, joint="curve")
    for colour, width in ((INK, 14), ((84, 158, 196), 11), ((132, 200, 222), 4)):
        d.line(river, fill=colour, width=width * S, joint="curve")
    # Berge und Wälder, von hinten nach vorn
    things = []
    for _ in range(1500):
        px, py = rng.uniform(0, W * S), rng.uniform(0, H * S)
        wood = noise_at(height, px, py)
        if near(px, py, river[::3], 17) or near(px, py, spots, 38):
            continue
        if px / (W * S) + py / (H * S) > 1.42 and rng.random() < .16:
            things.append((py, "berg", px, rng.uniform(17, 30) * S))
        elif wood > .28:
            things.append((py, "baum", px, rng.uniform(6.5, 10) * S))
    for py, kind, px, r in sorted(things):
        if kind == "berg":
            d.polygon([(px - r, py), (px - .1 * r, py - 1.15 * r), (px + r, py)], fill=(152, 136, 112), outline=INK, width=2 * S)
            d.polygon([(px - .1 * r, py - 1.15 * r), (px + r * .96, py - S), (px + .12 * r, py - S)], fill=(112, 98, 84))
            d.polygon([(px - .1 * r, py - 1.12 * r), (px - .38 * r, py - .76 * r), (px - .12 * r, py - .84 * r), (px + .14 * r, py - .72 * r), (px + .26 * r, py - .78 * r)], fill=(244, 244, 240))
        else:
            d.ellipse([px - .7 * r, py - .18 * r, px + .9 * r, py + .3 * r], fill=(30, 40, 20, 90))
            for k in (0, 1):
                top, wide = py - (1.0 + .75 * k) * r, (.78 - .2 * k) * r
                d.polygon([(px - wide, py - .55 * k * r), (px, top - .35 * r), (px + wide, py - .55 * k * r)], fill=(58, 108, 56), outline=INK, width=S)
                d.polygon([(px, top - .30 * r), (px + wide * .8, py - .55 * k * r - S), (px + .1 * r, py - .55 * k * r - S)], fill=(38, 80, 46))
    # Dörfchen am Rand der Orte, damit die Scheiben nicht im Leeren liegen
    for n, (px, py) in enumerate(spots):
        for k in range(7):
            a = 2 * math.pi * k / 7 + n
            hx, hy, r = px + 27 * S * math.cos(a), py + 22 * S * math.sin(a), 5.5 * S
            d.rectangle([hx - r, hy - .5 * r, hx + r, hy + .7 * r], fill=(240, 226, 196), outline=INK, width=S)
            d.polygon([(hx - 1.3 * r, hy - .5 * r), (hx, hy - 1.6 * r), (hx + 1.3 * r, hy - .5 * r)], fill=(190, 72, 48), outline=INK, width=S)
    # Kompass
    cx, cy, r = 84 * S, 622 * S, 42 * S
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(248, 236, 204, 235), outline=INK, width=3 * S)
    for k in range(4):
        a = math.pi / 2 * k - math.pi / 2
        tip = (cx + .86 * r * math.cos(a), cy + .86 * r * math.sin(a))
        for side, colour in ((1, (196, 48, 38) if k == 0 else INK), (-1, (238, 112, 90) if k == 0 else (150, 124, 96))):
            b = a + side * math.pi / 4
            d.polygon([(cx, cy), (cx + .2 * r * math.cos(b), cy + .2 * r * math.sin(b)), tip], fill=colour)
    im = im.resize((W, H), Image.LANCZOS)
    a = np.asarray(im, np.float32)
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    edge = np.clip(np.minimum.reduce([xx, yy, W - xx, H - yy]) / 60, 0, 1)
    a = a * (.72 + .28 * edge[..., None])
    save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), "reisekarte.png")
    print({n: tuple(round(c, 3) for c in place(*q)) for n, q in PLACES.items()})


def noise_at(field, px, py):
    return float(field[min(int(py), field.shape[0] - 1), min(int(px), field.shape[1] - 1)])


if __name__ == "__main__":
    main()
