#!/usr/bin/env python3
"""Bildtafeln der Geschichte (assets/hud/tafel-*.png): echte Spielszenen, eingefärbt und gerahmt wie Seiten aus Anselms Chronik.

    python3 tools/make_story_plates.py [--spiel build/fuh_tower_defense] [--szenen ORDNER] [NAME...]

Mit --szenen bleiben die rohen Bilder liegen und werden beim nächsten Mal wiederverwendet.
"""
import argparse
import json
import os
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
SIZE = (1080, 720)
KEEP = {"journey": {"held": {p: 1 for p in ("adorf", "syrau", "osterburg", "elsterberg", "markneukirchen")}, "bell": 1, "gift": 0}}
# Rohbild: Level, Kamera. Nacht heißt: Spiel bei Nacht, sonst am Morgen.
SHOTS = {
    "glocke": ("adorf", "look:47/-20:17,view:20/35/50,wait:2"),
    "burg": ("plauen", "look:-150/20:60,view:13/90/52,wait:2"),
    "tor": ("plauen", "look:-120/0:46,view:11/90/50,wait:2"),
    "sturm": ("osterburg", "look:waypoint-2:62,view:12/20/52,wait:2"),
    "strasse": ("milmesgrund", "look:52/4:26,view:16/60/50,wait:2"),
}
# Tafel: Rohbild, Farbe in den Schatten, Farbe im Licht, wie stark, Helligkeit, Himmelskörper (x, y, Radius, Farbe)
PLATES = {
    "glocke": ("glocke", (26, 26, 64), (255, 214, 130), .55, .92, (860, 110, 40, (255, 240, 200))),
    "enthuellung": ("burg", (40, 6, 14), (255, 120, 70), .74, .86, (250, 140, 86, (225, 48, 30))),
    "wahl": ("tor", (34, 14, 62), (255, 190, 140), .62, .82, (540, 120, 60, (235, 110, 80))),
    "entlassen": ("burg", (84, 44, 40), (255, 236, 170), .52, 1.12, (800, 160, 70, (255, 246, 200))),
    "horn": ("burg", (14, 34, 84), (222, 226, 214), .66, .92, (300, 120, 50, (250, 250, 235))),
    "sturm": ("sturm", (8, 30, 34), (196, 232, 150), .66, .80, (780, 120, 52, (214, 240, 190))),
    "epilog": ("strasse", (60, 46, 40), (255, 244, 214), .28, 1.10, None),
}


def shoot(game, folder, name):
    level, view = SHOTS[name]
    target = folder / f"{name}.ppm"
    if target.exists():
        return Image.open(target).convert("RGB")
    env = dict(os.environ, FUHGAME_SAVE_DIR=str(folder / f"stand-{name}"))
    base = [str(game), str(ROOT), "--skip-scenes", "--level", level, "--ticks", "1"]
    if level != "milmesgrund":  # ein Spielstand, in dem die Glocke schon hängt
        subprocess.run([*base, "--quality", "standard", "--pick", "wait:30,save"], env=env, check=True, stdout=subprocess.DEVNULL)
        path = next((folder / f"stand-{name}").glob("*/quick.json"))
        data = json.loads(path.read_text(encoding="utf-8"))
        kept = data["game"]["modules"]["native.tower-defense"]
        kept["journey"].update(KEEP["journey"])
        path.write_text(json.dumps(data), encoding="utf-8")
        view = "load,wait:200," + view
    else:
        view = "wait:100," + view
    subprocess.run([*base, "--quality", "high", "--size", f"{SIZE[0]}x{SIZE[1]}", "--no-hud", "--pick", view, "--screenshot", str(target)], env=env, check=True, stdout=subprocess.DEVNULL)
    return Image.open(target).convert("RGB")


def plate(raw, dark, light, strength, bright, body):
    image = raw.filter(ImageFilter.MedianFilter(5))
    if body:
        x, y, r, colour = body
        glow = Image.new("RGB", image.size)
        ImageDraw.Draw(glow).ellipse((x - 2.4 * r, y - 2.4 * r, x + 2.4 * r, y + 2.4 * r), fill=tuple(c // 2 for c in colour))
        glow = np.asarray(glow.filter(ImageFilter.GaussianBlur(r * .9)), float)
        disc = Image.new("L", image.size)
        ImageDraw.Draw(disc).ellipse((x - r, y - r, x + r, y + r), fill=255)
        disc = np.asarray(disc.filter(ImageFilter.GaussianBlur(1.5)), float)[..., None] / 255
    pixels = np.asarray(image, float)
    grey = (pixels @ [.30, .59, .11])[..., None] / 255
    grey = np.clip((grey - .06) * 1.25, 0, 1)
    tone = np.array(dark, float) * (1 - grey) + np.array(light, float) * grey
    out = (pixels * (1 - strength) + tone * strength) * bright
    if body:
        far = np.clip((np.arange(SIZE[1])[::-1, None, None] / SIZE[1] - .45) * 2.2, 0, 1)
        out = out + glow * far * .8
        disc = disc * sky(raw)
        out = out * (1 - disc) + np.array(colour, float) * disc
    edges = np.asarray(image.convert("L").filter(ImageFilter.FIND_EDGES).filter(ImageFilter.GaussianBlur(.8)), float)[..., None] / 255
    out *= 1 - np.clip(edges * 1.6, 0, .55)  # Tusche
    y, x = np.mgrid[-1:1:SIZE[1] * 1j, -1:1:SIZE[0] * 1j]
    out *= (1 - .42 * np.clip(x * x + y * y - .55, 0, 1))[..., None]
    return frame(Image.fromarray(np.clip(out, 0, 255).astype(np.uint8)))


def sky(raw):
    """Was von oben her ohne Kante erreichbar ist: Himmel. Dächer und Bäume stehen davor."""
    small = raw.resize((SIZE[0] // 2, SIZE[1] // 2)).filter(ImageFilter.GaussianBlur(1))
    p = np.asarray(small, float)
    step = np.abs(np.diff(p, axis=0, prepend=p[:1])).max(2)
    clear = np.cumprod(step < 13, axis=0).astype(np.uint8) * 255
    clear[int(np.median((clear > 0).sum(0))) + 4:] = 0  # weiche Hügel haben keine Kante, der Himmel endet am Horizont
    mask = Image.fromarray(clear).filter(ImageFilter.MedianFilter(7)).resize(SIZE, Image.BILINEAR)
    return np.asarray(mask, float)[..., None] / 255


def frame(image):
    draw = ImageDraw.Draw(image)
    w, h = SIZE
    for inset, width, colour in ((0, 12, (58, 34, 22)), (12, 3, (212, 164, 74)), (20, 2, (58, 34, 22))):
        draw.rectangle((inset, inset, w - 1 - inset, h - 1 - inset), outline=colour, width=width)
    for x, y in ((26, 26), (w - 27, 26), (26, h - 27), (w - 27, h - 27)):
        draw.polygon([(x, y - 16), (x + 16, y), (x, y + 16), (x - 16, y)], fill=(212, 164, 74), outline=(58, 34, 22))
    return image


def chronicle():
    """Pergament mit Anselms Skizzen: Glocke, Hügel, Riss und der Wagen ohne Pferde."""
    rng = np.random.default_rng(1354)
    w, h = SIZE
    paper = np.full((h, w, 3), (232, 212, 172), float)
    for size, amount in ((6, 10), (24, 14), (90, 16)):
        noise = Image.fromarray(rng.integers(0, 255, (h // size + 2, w // size + 2), dtype=np.uint8)).resize((w, h), Image.BICUBIC)
        paper += (np.asarray(noise, float)[..., None] / 255 - .5) * amount
    y, x = np.mgrid[-1:1:h * 1j, -1:1:w * 1j]
    paper *= (1 - .28 * np.clip(x * x + y * y - .6, 0, 1))[..., None]
    image = Image.fromarray(np.clip(paper, 0, 255).astype(np.uint8))
    ink = Image.new("L", (w * 2, h * 2))
    d = ImageDraw.Draw(ink)
    def line(points, width=5, strength=120):
        points = [(2 * a + rng.normal(0, 1.4), 2 * b + rng.normal(0, 1.4)) for a, b in points]
        d.line(points, fill=strength, width=width, joint="curve")
    for base, height, phase in ((640, 34, 0), (668, 22, 2)):
        line([(k * 12 + 40, base - height * np.sin(k / 9 + phase) - 10 * np.sin(k / 3.1)) for k in range(84)], 4, 90)
    bell = [(-34, -90), (-52, -40), (-60, 30), (-100, 76), (100, 76), (60, 30), (52, -40), (34, -90), (-34, -90)]
    line([(930 + a * .62, 560 + b * .62) for a, b in bell], 6)
    line([(930 - 40, 578), (930 + 40, 578)], 4)
    line([(150, 600), (150, 548), (170, 530), (262, 530), (282, 556), (282, 600), (150, 600)], 6)  # Wohnmobil
    for a in (178, 254): d.ellipse((2 * a - 24, 2 * 600 - 24, 2 * a + 24, 2 * 600 + 24), outline=120, width=6)
    line([(166, 566), (200, 566), (200, 546), (166, 546), (166, 566)], 4)
    for row in range(7):  # Schrift, nicht lesbar
        for part in range(9):
            a = 372 + part * 38
            line([(a + k * 4, 556 + row * 14 + 3 * np.sin(k * 2.1 + part + row)) for k in range(int(rng.integers(5, 9)))], 3, 80)
    ink = ink.resize((w, h), Image.LANCZOS)
    image.paste((74, 44, 28), mask=ink)
    return frame(image)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("namen", nargs="*")
    parser.add_argument("--spiel", default=ROOT / "build/fuh_tower_defense", type=Path)
    parser.add_argument("--szenen", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as scratch:
        folder = args.szenen or Path(scratch)
        folder.mkdir(parents=True, exist_ok=True)
        for name in args.namen or [*PLATES, "chronik"]:
            image = chronicle() if name == "chronik" else plate(shoot(args.spiel, folder, PLATES[name][0]), *PLATES[name][1:])
            image.quantize(200, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG).convert("RGB").save(ROOT / f"assets/hud/tafel-{name}.png")
            print(name)


if __name__ == "__main__":
    main()
