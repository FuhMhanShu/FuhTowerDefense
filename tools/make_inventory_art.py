#!/usr/bin/env python3
"""Hintergrund der Ausrüstungstafel (assets/hud/wilma.png): Wilma aus dem Fotostudio von make_images.py, freigestellt von der Wiese
und vor einen warmen Lichtschein gesetzt. Neu laufen lassen, wenn sich die Figur geändert hat:

    python3 tools/make_inventory_art.py --spiel build/fuh_tower_defense"""
import argparse
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from make_images import figure, studio

ROOT = Path(__file__).resolve().parent.parent
W, H = 640, 780


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--spiel", type=Path, default=ROOT / "build/fuh_tower_defense")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        place, shot = Path(folder) / "studio", Path(folder) / "wilma.ppm"
        place.mkdir()
        studio(place)
        options = figure("hero-idle", 2.3, 12)[1]
        subprocess.run([str(args.spiel.resolve()), ".", "--screenshot", str(shot), "--size", "1600x1600", *options], cwd=place, check=True, capture_output=True)
        photo = Image.open(shot).convert("RGB")
    a = np.asarray(photo).astype(float)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    grass = (g > r * 1.08) & (g > b * 1.25)
    # Grüne Augen und Knöpfe sind keine Wiese: Kleine grüne Flecken bleiben.
    meadow = Image.fromarray(np.where(grass, 255, 0).astype("uint8")).filter(ImageFilter.MedianFilter(7))
    for x in range(0, photo.width, 12):
        for y in range(photo.height // 4, photo.height, 12):  # unterhalb des Gesichts: auch die Lücken zwischen Arm und Körper
            if meadow.getpixel((x, y)) == 255 and np.asarray(meadow)[y - 8:y + 9, max(0, x - 8):x + 9].min() == 255:
                ImageDraw.floodfill(meadow, (x, y), 128)
    mask = meadow.point(lambda v: 0 if v == 128 else 255)
    # nur das zusammenhängende Stück in der Mitte
    small = np.asarray(mask.resize((400, 400), Image.BILINEAR)) > 127
    seen, queue = np.zeros_like(small), [(y, 200) for y in range(120, 280) if small[y, 200]]
    for spot in queue:
        seen[spot] = True
    while queue:
        y, x = queue.pop()
        for q in ((y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)):
            if 0 <= q[0] < 400 and 0 <= q[1] < 400 and small[q] and not seen[q]:
                seen[q] = True
                queue.append(q)
    near = Image.fromarray((seen * 255).astype("uint8")).resize(photo.size, Image.BILINEAR).filter(ImageFilter.MaxFilter(9))
    alpha = Image.fromarray(np.minimum(np.asarray(mask), np.asarray(near))).filter(ImageFilter.MinFilter(3)).filter(ImageFilter.GaussianBlur(1.2))
    left, top, right, bottom = alpha.point(lambda v: 255 if v > 128 else 0).getbbox()
    scale = (H - 50) / (bottom - top)
    size = (round((right - left) * scale), H - 50)
    girl, cut = photo.crop((left, top, right, bottom)).resize(size, Image.LANCZOS), alpha.crop((left, top, right, bottom)).resize(size, Image.LANCZOS)
    y, x = np.mgrid[0:H, 0:W]
    glow = np.exp(-(((x - W / 2) / (W * .36)) ** 2 + ((y - H * .42) / (H * .42)) ** 2))[..., None]
    ground = np.exp(-(((x - W / 2) / (W * .26)) ** 2 + ((y - H + 34) / 20.) ** 2))[..., None]
    back = np.array([58., 50., 66.]) * (1 - glow) + np.array([214., 176., 118.]) * glow
    out = Image.fromarray((back * (1 - .6 * ground)).clip(0, 255).astype("uint8"))
    out.paste(girl, ((W - size[0]) // 2, 22), cut)
    out.save(ROOT / "assets/hud/wilma.png")
    print("assets/hud/wilma.png", size)


if __name__ == "__main__":
    main()
