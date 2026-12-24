#!/usr/bin/env python3
"""Konzeptgrafiken zur Gesamtvision: Held, Beute, Dungeon, Reisekarte. Keine Spielszenen.

Grundlage sind Bilder aus der echten Engine mit Figuren des Spiels und Entwurfsmodellen (tools/konzept_modelle.hpp),
darüber gezeichnete Effekte und Anzeigen.

    cmake --build build --target fuh_konzept
    python3 tools/make_konzept_held.py --spiel build/fuh_konzept [NAME ...]
"""
import argparse
import json
import math
import subprocess
import tempfile
from pathlib import Path

import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from make_images import HELD, rich, spot, studio, tele

OUT = Path(__file__).resolve().parents[1] / "docs/images/vision"
W, H = 1600, 900
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
SERIF = "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf"
RARE = {"gewöhnlich": (205, 205, 205), "magisch": (90, 150, 255), "selten": (255, 215, 60), "einzigartig": (255, 130, 40)}


def font(size, face=FONT):
    return ImageFont.truetype(face, size)


class Scenes:
    """Rendert Szenen mit zusätzlicher Kulisse."""

    def __init__(self, game, folder):
        self.game, self.folder = Path(game).resolve(), folder
        for name, make in (("studio", studio), ("rich", rich)):
            (folder / name).mkdir()
            make(folder / name)

    def shoot(self, place, level, extra, pick, change=lambda level: None):
        root = self.folder / place
        path = root / f"levels/{level}.json"
        before = path.read_text(encoding="utf-8")
        data = json.loads(before)
        look = data["world"]["landscape"]
        look["scenery"] = look.get("scenery", []) + extra
        change(data)
        path.write_text(json.dumps(data))
        shot = self.folder / "shot.ppm"
        options = [] if place == "studio" else ["--level", level]
        run = subprocess.run([str(self.game), ".", *options, "--no-hud", "--size", f"{W}x{H}", "--screenshot", str(shot), "--pick", pick],
                             cwd=root, capture_output=True, text=True)
        path.write_text(before)
        if run.returncode:
            raise SystemExit(run.stdout[-800:] + run.stderr[-800:])
        return Image.open(shot).convert("RGB")


def at(model, x, z, to=None, turn=0.0):
    """Kulisse; mit `to` schaut die Figur dorthin."""
    if to:
        turn = math.degrees(math.atan2(x - to[0], z - to[1]))
    return {"model": model, "x": x, "z": z, "turn": turn}


# ---- Zeichnen ----
def glow(image, draw, colour, blur=14, power=1.0):
    """Leuchtende Form: draw(d) malt weiß auf schwarz."""
    mask = Image.new("L", image.size)
    draw(ImageDraw.Draw(mask))
    soft = np.asarray(mask.filter(ImageFilter.GaussianBlur(blur)), np.float32) / 255
    core = np.asarray(mask.filter(ImageFilter.GaussianBlur(1.2)), np.float32) / 255
    base = np.asarray(image, np.float32)
    lit = base + (soft[..., None] * 1.3 + core[..., None] * .8) * np.array(colour, np.float32) * power
    return Image.fromarray(np.clip(lit, 0, 255).astype(np.uint8))


def grade(image, mul=(1, 1, 1), vignette=.45):
    a = np.asarray(image, np.float32) * np.array(mul, np.float32)
    y, x = np.mgrid[0:image.height, 0:image.width].astype(np.float32)
    r = np.hypot((x / image.width - .5) * 1.25, (y / image.height - .5) * 1.25)
    return Image.fromarray(np.clip(a * (1 - vignette * np.clip(r * 1.6 - .35, 0, 1))[..., None], 0, 255).astype(np.uint8))


def text(d, xy, value, size, fill=(255, 240, 210), anchor="mm", face=FONT, stroke=3):
    d.text(xy, value, font=font(size, face), fill=fill, anchor=anchor, stroke_width=stroke, stroke_fill=(15, 8, 8))


def banner(image, title, sub):
    d = ImageDraw.Draw(image, "RGBA")
    wide = max(d.textlength(title, font=font(42)), d.textlength(sub, font=font(22))) / 2 + 46
    x, y = image.width / 2, 62
    d.rounded_rectangle([x - wide, y - 48, x + wide, y + 48], 14, fill=(18, 10, 10, 225), outline=(255, 190, 80), width=4)
    text(d, (x, y - 14), title, 42, (255, 200, 95))
    text(d, (x, y + 26), sub, 22, stroke=0)
    return image


def tag(d, x, y, value, colour):
    wide = d.textlength(value, font=font(20)) / 2 + 12
    d.rounded_rectangle([x - wide, y - 17, x + wide, y + 17], 6, fill=(12, 10, 14, 215), outline=colour, width=2)
    d.text((x, y), value, font=font(20), fill=colour, anchor="mm")


def orb(image, x, y, r, colour, share):
    """Kugel für Leben oder Kraft."""
    size = 4 * r
    ball = Image.new("RGBA", (size, size))
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
    u, v = (xx - size / 2) / (size / 2), (yy - size / 2) / (size / 2)
    inside = u * u + v * v < 1
    light = np.clip(1.15 - np.hypot(u + .35, v + .4), .25, 1.1)
    full = v > 1 - 2 * share
    rgb = np.where(full[..., None], np.array(colour, np.float32), np.array((40, 32, 36), np.float32)) * light[..., None]
    a = np.dstack([np.clip(rgb, 0, 255), inside * 255.]).astype(np.uint8)
    ball = Image.fromarray(a, "RGBA").resize((2 * r, 2 * r), Image.LANCZOS)
    image.paste(ball, (x - r, y - r), ball)
    d = ImageDraw.Draw(image, "RGBA")
    d.ellipse([x - r - 4, y - r - 4, x + r + 4, y + r + 4], outline=(60, 44, 30), width=9)
    d.ellipse([x - r - 1, y - r - 1, x + r + 1, y + r + 1], outline=(214, 170, 90), width=3)


def icon(kind, size=80, colour=(230, 230, 235)):
    """Einfache Symbole, vierfach gezeichnet und verkleinert."""
    s = size * 4
    im = Image.new("RGBA", (s, s))
    d = ImageDraw.Draw(im)
    p = lambda *xy: [(x * s, y * s) for x, y in xy]
    ink, gold, brown = (20, 14, 16), (240, 190, 70), (120, 74, 40)
    w = int(.03 * s)

    def shape(points, fill):
        d.polygon(p(*points), fill=fill)
        d.line(p(*points, points[0]), fill=ink, width=w, joint="curve")
    if kind == "schwert":
        shape([(.80, .10), (.86, .22), (.42, .68), (.33, .59)], colour)
        shape([(.24, .54), (.30, .48), (.54, .72), (.48, .78)], gold)
        shape([(.33, .66), (.39, .72), (.21, .90), (.13, .82)], brown)
    elif kind == "schild":
        shape([(.18, .16), (.82, .16), (.80, .56), (.50, .90), (.20, .56)], colour)
        shape([(.45, .16), (.55, .16), (.55, .84), (.50, .90), (.45, .84)], gold)
        shape([(.18, .36), (.82, .36), (.81, .47), (.19, .47)], gold)
    elif kind == "helm":
        shape([(.22, .80), (.20, .40), (.34, .18), (.66, .18), (.80, .40), (.78, .80), (.60, .86), (.40, .86)], colour)
        shape([(.28, .44), (.72, .44), (.72, .52), (.28, .52)], ink)
        shape([(.47, .30), (.53, .30), (.53, .84), (.47, .84)], gold)
    elif kind == "rüstung":
        shape([(.12, .24), (.34, .12), (.42, .22), (.58, .22), (.66, .12), (.88, .24), (.78, .46), (.72, .42), (.72, .88), (.28, .88), (.28, .42), (.22, .46)], colour)
        shape([(.28, .62), (.72, .62), (.72, .70), (.28, .70)], brown)
    elif kind == "stiefel":
        shape([(.34, .12), (.62, .12), (.60, .56), (.86, .72), (.86, .86), (.32, .86)], colour)
        shape([(.32, .80), (.86, .80), (.86, .88), (.32, .88)], ink)
    elif kind == "ring":
        d.ellipse([.24 * s, .34 * s, .76 * s, .86 * s], outline=ink, width=4 * w)
        d.ellipse([.26 * s, .36 * s, .74 * s, .84 * s], outline=gold, width=2 * w)
        shape([(.38, .24), (.50, .10), (.62, .24), (.50, .40)], colour)
    elif kind == "tasche":
        shape([(.20, .38), (.80, .38), (.88, .84), (.12, .84)], colour)
        d.arc([.32 * s, .14 * s, .68 * s, .62 * s], 180, 360, fill=ink, width=2 * w)
        shape([(.44, .50), (.56, .50), (.56, .64), (.44, .64)], gold)
    elif kind == "hieb":
        for i, a in enumerate((0, 120, 240)):
            d.arc([.12 * s, .12 * s, .88 * s, .88 * s], a, a + 95, fill=colour, width=3 * w)
        shape([(.50, .24), (.58, .50), (.50, .76), (.42, .50)], (255, 255, 255))
    elif kind == "sprung":
        d.arc([.10 * s, .22 * s, .80 * s, 1.1 * s], 190, 330, fill=colour, width=3 * w)
        shape([(.62, .46), (.92, .44), (.80, .76)], colour)
    elif kind == "ruf":
        shape([(.14, .42), (.36, .42), (.60, .20), (.60, .80), (.36, .58), (.14, .58)], colour)
        for r in (.10, .20):
            d.arc([(.60 - r) * s, (.5 - r - .06) * s, (.70 + r) * s, (.5 + r + .06) * s], -50, 50, fill=colour, width=2 * w)
    elif kind == "trank":
        shape([(.40, .12), (.60, .12), (.60, .36), (.80, .62), (.72, .88), (.28, .88), (.20, .62), (.40, .36)], colour)
        shape([(.37, .08), (.63, .08), (.63, .17), (.37, .17)], brown)
    return im.resize((size, size), Image.LANCZOS)


def slot(image, x, y, size, kind, frame, colour, key=None):
    d = ImageDraw.Draw(image, "RGBA")
    d.rounded_rectangle([x, y, x + size, y + size], 10, fill=(26, 22, 28, 235), outline=frame, width=4)
    if kind:
        sign = icon(kind, size - 18, colour)
        image.paste(sign, (int(x) + 9, int(y) + 9), sign)
    if key:
        text(d, (x + 15, y + 16), key, 18, (255, 255, 255))


# ---- Bilder ----
def action(scenes):
    """Held mitten in der Horde, am Tag im Hof der Burgruine."""
    c = (-8.0, 22.0)
    extra, kinds = [at("hero-attack", *c, turn=200)], ["zombie", "zombie-farmer", "zombie-guard", "zombie-maid", "crawler", "zombie-monk", "runner", "plague"]
    for i in range(9):
        a = .4 + 6.283 * i / 9
        extra.append(at(kinds[i % 8] + "-attack", c[0] + 2.6 * math.cos(a), c[1] + 2.6 * math.sin(a), c))
    for i in range(17):
        a, r = 2.4 * i, 5.2 + .32 * i
        extra.append(at(kinds[(3 * i) % 8], c[0] + r * math.cos(a), c[1] + r * math.sin(a), c))
    extra += [at("knight", c[0] - 5.5, c[1] - 6.5, c), at("tank", c[0] + 6.5, c[1] - 6, c), at("chest", c[0] + 8.2, c[1] + 3.5, turn=200)]
    im = grade(scenes.shoot("rich", "elsterberg", extra, f"wait:1500,look:{c[0]}/{c[1]}:19,view:42/20/45"), (1.04, 1.0, .96))
    x, y = W // 2, H // 2 - 14
    im = glow(im, lambda d: [d.ellipse([x - r, y - r * .62, x + r, y + r * .62], outline=255, width=w) for r, w in ((190, 9), (232, 4), (150, 3))], (255, 170, 60), 12, .9)
    im = glow(im, lambda d: d.arc([x - 118, y - 92, x + 118, y + 62], 150, 385, fill=255, width=12), (190, 225, 255), 9, .9)
    for bx, by, name, rank in ((1190, 520, "Klinge des Vogts", "einzigartig"), (420, 640, "Eiserner Helm", "selten"), (1010, 730, "Lederstiefel", "magisch")):
        im = glow(im, lambda d: d.polygon([(bx - 7, by), (bx + 7, by), (bx + 3, by - 250), (bx - 3, by - 250)], fill=200), RARE[rank], 14, 1.0)
        tag(ImageDraw.Draw(im, "RGBA"), bx, by + 24, name, RARE[rank])
    d = ImageDraw.Draw(im, "RGBA")
    for hx, hy, v, big in ((700, 330, "34", 0), (930, 350, "41", 0), (985, 455, "128!", 1), (640, 470, "37", 0), (770, 585, "39", 0)):
        text(d, (hx, hy), v, 40 if big else 27, (255, 215, 70) if big else (255, 255, 255))
    d.rounded_rectangle([W / 2 - 330, H - 104, W / 2 + 330, H - 14], 16, fill=(18, 14, 18, 215), outline=(150, 112, 62), width=3)
    for i, (kind, colour, key) in enumerate((("hieb", (255, 150, 60), "1"), ("sprung", (120, 200, 255), "2"), ("schild", (150, 160, 180), "3"), ("ruf", (255, 210, 90), "4"), ("trank", (225, 50, 60), "F"))):
        slot(im, W / 2 - 222 + 90 * i, H - 98, 78, kind, (150, 112, 62), colour, key)
    orb(im, 392, H - 76, 62, (215, 30, 34), .74)
    orb(im, W - 392, H - 76, 62, (50, 120, 235), .55)
    text(d, (W / 2, H - 122), "Stufe 12", 20)
    return banner(im, "AM TAG: ABENTEUER", "Horden schlagen, Beute sammeln, stärker werden")


def cave(scenes):
    """Drachenhöhle Syrau: Held gegen Drache."""
    x0, z0 = 0.0, -180.0
    p = lambda name, x, z, **more: at(name, x0 + x, z0 + z, **more)
    extra = [p("konzept-hoehle", 0, 0), p("konzept-drache", 1.5, -4.5, turn=190), p("konzept-feuer", 1.5, -4.5, turn=190), p("konzept-hort", 9.5, -8), p("konzept-hort", -5.5, -11),
             p("hero-attack", -3.4, 5.2, turn=325), p("chest", 7.2, -4.5, turn=200)]
    extra += [p("konzept-kristall", x, z) for x, z in ((-13, -6), (-5, -15), (13.5, -1), (-16.5, 7.5), (15, 9), (8, -14))]

    def empty(level):
        level["world"]["landscape"]["scenery"] = [s for s in level["world"]["landscape"]["scenery"] if abs(s["z"] - z0) < 60 and s in extra]
    im = scenes.shoot("studio", "adorf", extra, f"key:n,wait:2200,look:{x0}/{z0 - 1.5}:23,view:37/0/56", empty)
    im = grade(im, (1.12, 1.06, 1.12), .6)
    im = flame(im, MOUTH, (680, 575))
    rng = np.random.default_rng(3)
    im = glow(im, lambda d: [d.ellipse([x - r, y - r, x + r, y + r], fill=220) for x, y, r in zip(rng.uniform(450, 1150, 70), rng.uniform(250, 760, 70), rng.uniform(1, 3.4, 70))], (255, 150, 50), 5, .9)
    d = ImageDraw.Draw(im, "RGBA")
    d.rounded_rectangle([W / 2 - 360, 128, W / 2 + 360, 152], 8, fill=(20, 10, 12, 220), outline=(214, 170, 90), width=3)
    d.rounded_rectangle([W / 2 - 355, 133, W / 2 + 180, 147], 5, fill=(205, 32, 36, 255))
    text(d, (W / 2, 174), "Drache von Syrau", 26, (255, 215, 120), face=SERIF)
    return banner(im, "DUNGEON: DRACHENHÖHLE SYRAU", "Unter der Erde wartet die beste Beute – oben läuft die Uhr weiter")


MOUTH = (868, 288)  # Maul des Drachen im Bild


def flame(image, a, b):
    """Feuerstrahl: viele weiche Ballen, außen rot, innen fast weiß."""
    rng = np.random.default_rng(8)
    puffs = []
    for i in range(150):
        t = rng.uniform(0, 1) ** .8
        off = rng.normal(0, 1, 2) * (3 + 24 * t)
        puffs.append((a[0] + (b[0] - a[0]) * t + off[0], a[1] + (b[1] - a[1]) * t + off[1] * .8, 5 + 22 * t * rng.uniform(.5, 1.1)))
    for size, colour, blur, power in ((1.5, (190, 40, 5), 18, .55), (1.0, (230, 95, 10), 8, .45), (.5, (200, 170, 80), 4, .45)):
        image = glow(image, lambda d: [d.ellipse([x - r * size, y - r * size, x + r * size, y + r * size], fill=150) for x, y, r in puffs], colour, blur, power)
    return image


def equipment(scenes):
    """Ausrüstung und Skillbaum des Helden."""
    hero = scenes.shoot("studio", "adorf", [], "wait:1500," + tele(*spot(HELD), 2.25, 15, 14))
    im = Image.new("RGB", (W, H), (30, 25, 30))
    noise = np.random.default_rng(1).normal(0, 5, (H // 4, W // 4, 1)).astype(np.float32)
    im = Image.fromarray(np.clip(np.asarray(im, np.float32) + cv2.resize(noise, (W, H))[..., None], 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im, "RGBA")

    def panel(x0, y0, x1, y1, title):
        d.rounded_rectangle([x0, y0, x1, y1], 16, fill=(20, 16, 20, 235), outline=(150, 112, 62), width=4)
        text(d, ((x0 + x1) / 2, y0 + 30), title, 26, (255, 205, 110), face=SERIF)
    panel(40, 130, 590, 860, "Held, Stufe 12")
    portrait = hero.crop((W // 2 - 289, 0, W // 2 + 289, 900)).resize((300, 467), Image.LANCZOS)
    im.paste(portrait, (165, 185))
    d.rectangle([163, 183, 467, 654], outline=(150, 112, 62), width=3)
    grey = (188, 196, 210)
    for x, y, kind, rank, colour in ((62, 190, "helm", "selten", grey), (62, 300, "rüstung", "magisch", (110, 140, 200)), (62, 410, "stiefel", "magisch", (140, 92, 54)), (62, 520, "ring", "selten", (90, 210, 160)),
                                     (482, 190, "schwert", "einzigartig", (225, 232, 245)), (482, 300, "schild", "selten", (70, 110, 190)), (482, 410, "tasche", "gewöhnlich", (150, 106, 62)), (482, 520, "ring", "magisch", (230, 80, 90))):
        slot(im, x, y, 88, kind, RARE[rank], colour)
    for i, (name, value) in enumerate((("Leben", "310"), ("Schaden", "42–58"), ("Tempo", "+18 %"), ("Beute", "+35 %"))):
        x, y = 80 + 260 * (i % 2), 700 + 62 * (i // 2)
        text(d, (x, y), name, 24, (190, 176, 160), "lm", stroke=0)
        text(d, (x + 220, y), value, 24, (255, 240, 210), "rm", stroke=0)
    text(d, (315, 832), "Türme in der Nähe: +10 % Schaden", 22, (140, 220, 150), stroke=0)
    panel(620, 130, 1010, 860, "Fund")
    big = icon("schwert", 210, (225, 232, 245))
    im.paste(glow(im, lambda g: g.ellipse([735, 200, 895, 380], fill=170), RARE["einzigartig"], 30, .5))
    d = ImageDraw.Draw(im, "RGBA")
    im.paste(big, (710, 185), big)
    text(d, (815, 425), "Klinge des Vogts", 30, RARE["einzigartig"], face=SERIF)
    text(d, (815, 460), "Einzigartiges Schwert", 20, (190, 176, 160), stroke=0)
    for i, line in enumerate(("42–58 Schaden", "+12 % Angriffstempo", "+25 % gegen Ritter", "Rundumschlag trifft weiter", "Armbrusttürme laden schneller")):
        text(d, (815, 515 + 38 * i), line, 21, (130, 170, 255) if i else (255, 240, 210), stroke=0)
    text(d, (815, 742), "„Weida vergisst nicht.“", 20, (205, 170, 110), face=SERIF, stroke=0)
    text(d, (815, 815), "Drachenhöhle Syrau", 19, (150, 140, 130), stroke=0)
    panel(1040, 130, 1560, 860, "Skillbaum des Helden")
    trees = (("Kämpfer", (225, 90, 60), ("hieb", "sprung", "schild")), ("Kundschafter", (90, 190, 120), ("stiefel", "ruf", "helm")), ("Plünderer", (235, 190, 70), ("tasche", "ring", "trank")))
    for k, (name, colour, kinds) in enumerate(trees):
        x = 1130 + 170 * k
        text(d, (x, 205), name, 20, colour)
        for i, kind in enumerate(kinds):
            y = 270 + 185 * i
            if i:
                d.line([x, y - 85, x, y], fill=colour if i <= 2 - k else (80, 72, 70), width=7)
        for i, kind in enumerate(kinds):
            y, on = 270 + 185 * i, i <= 2 - k
            slot(im, x - 48, y, 96, kind, colour if on else (85, 78, 76), colour if on else (95, 90, 90))
            text(d, (x, y + 112), "3/3" if i < 2 - k else "1/3" if on else "0/3", 17, (255, 240, 210) if on else (130, 122, 118))
    text(d, (1300, 828), "Freie Punkte: 2", 22, (255, 215, 90))
    return banner(im, "AUSRÜSTUNG UND SKILLS", "Zufällige Beute mit Seltenheiten, eigener Skillbaum für den Helden")


PLACES = [  # Länge, Breite, Name, Zustand, Zusatz
    (12.26, 50.32, "Adorf", "gehalten", "Markt"), (12.47, 50.36, "Klingenthal", "offen", "Bergpass"), (12.17, 50.41, "Oelsnitz", "offen", "Schloss Voigtsberg"),
    (12.14, 50.495, "Plauen", "ziel", "Finale"), (12.08, 50.54, "Syrau", "dungeon", "Drachenhöhle"), (12.17, 50.61, "Elsterberg", "gehalten", "Burgruine"),
    (12.30, 50.62, "Reichenbach", "offen", "Talsperre"), (12.36, 50.51, "Falkenstein", "offen", "Felsen"), (12.20, 50.655, "Greiz", "offen", "Schlossberg"),
    (12.06, 50.77, "Weida", "gehalten", "Osterburg"), (11.92, 50.53, "Mühltroff", "offen", "Wasserschloss")]


def travel(scenes):
    """Reisekarte des Vogtlands auf Pergament. Lage der Orte ungefähr nach der Karte."""
    s = 2
    rng = np.random.default_rng(5)
    base = np.full((H * s, W * s, 3), (222, 196, 146), np.float32)
    for scale, power in ((6, 20), (20, 12), (90, 9)):
        base += cv2.resize(rng.normal(0, 1, (H * s // (scale * 2) + 2, W * s // (scale * 2) + 2)).astype(np.float32), (W * s, H * s), interpolation=cv2.INTER_CUBIC)[..., None] * power * .55
    y, x = np.mgrid[0:H * s, 0:W * s].astype(np.float32)
    edge = np.minimum.reduce([x, y, W * s - x, H * s - y]) / (70 * s)
    base *= (.62 + .38 * np.clip(edge, 0, 1))[..., None]
    im = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im, "RGBA")
    ink = (70, 44, 26)

    def spot(lon, lat):  # Norden oben
        return (400 + (lon - 11.86) / .68 * 730) * s, (840 - (lat - 50.28) / .53 * 690) * s
    # Wald, Berge
    for _ in range(420):
        tx, ty = rng.uniform(60, W - 60) * s, rng.uniform(150, H - 60) * s
        lon_ok = min(math.hypot(tx - a, ty - b) for a, b in (spot(*q[:2]) for q in PLACES)) > 66 * s
        if not lon_ok or (tx < 395 * s and ty > 420 * s) or (tx > 1240 * s):
            continue
        high = ty > 560 * s and tx > 900 * s  # Erzgebirge im Südosten
        r = rng.uniform(9, 15) * s
        if high:
            r *= 2
            d.polygon([(tx - r, ty), (tx, ty - 1.3 * r), (tx + r, ty)], fill=(188, 158, 112), outline=ink, width=2 * s)
            d.polygon([(tx, ty - 1.3 * r), (tx + r, ty), (tx + .2 * r, ty)], fill=(150, 118, 80))
        else:
            d.polygon([(tx - r * .7, ty), (tx, ty - 1.9 * r), (tx + r * .7, ty)], fill=(126, 138, 82), outline=(82, 84, 46), width=s)

    def path(points, steps=26):  # weiche Linie durch die Punkte
        q = [points[0], *points, points[-1]]
        out = []
        for i in range(1, len(q) - 2):
            for k in range(steps):
                t = k / steps
                out.append(tuple(.5 * (2 * q[i][c] + (q[i + 1][c] - q[i - 1][c]) * t + (2 * q[i - 1][c] - 5 * q[i][c] + 4 * q[i + 1][c] - q[i + 2][c]) * t * t +
                                       (3 * q[i][c] - q[i - 1][c] - 3 * q[i + 1][c] + q[i + 2][c]) * t ** 3) for c in (0, 1)))
        return out + [q[-2]]
    river = path([spot(*q) for q in ((12.30, 50.285), (12.275, 50.33), (12.19, 50.40), (12.16, 50.45), (12.155, 50.50), (12.21, 50.56), (12.185, 50.60), (12.215, 50.65), (12.13, 50.71), (12.085, 50.78), (12.09, 50.805))])
    d.line(river, fill=(74, 118, 138), width=13 * s, joint="curve")
    d.line(river, fill=(120, 172, 188), width=7 * s, joint="curve")
    where = {name: spot(lon, lat) for lon, lat, name, *_ in PLACES}
    route = path([where[n] for n in ("Adorf", "Oelsnitz", "Klingenthal", "Falkenstein", "Reichenbach", "Greiz", "Weida", "Elsterberg", "Syrau", "Plauen")])
    for i in range(0, len(route) - 2, 5):
        d.line(route[i:i + 3], fill=(168, 38, 26), width=6 * s)
    colours = {"gehalten": (62, 128, 62), "offen": (196, 148, 60), "dungeon": (92, 62, 140), "ziel": (188, 34, 30)}
    for lon, lat, name, state, more in PLACES:
        px, py = spot(lon, lat)
        r = (34 if state == "ziel" else 23) * s
        d.ellipse([px - r - 3 * s, py - r - 3 * s, px + r + 3 * s, py + r + 3 * s], fill=(245, 226, 180), outline=ink, width=3 * s)
        d.ellipse([px - r + 2 * s, py - r + 2 * s, px + r - 2 * s, py + r - 2 * s], fill=colours[state])
        w = (250, 240, 215)
        if state == "gehalten":  # Turm
            d.rectangle([px - 9 * s, py - 8 * s, px + 9 * s, py + 13 * s], fill=w)
            for k in (-9, -2, 5):
                d.rectangle([px + k * s, py - 14 * s, px + (k + 4) * s, py - 8 * s], fill=w)
        elif state == "dungeon":  # Höhle
            d.pieslice([px - 15 * s, py - 13 * s, px + 15 * s, py + 19 * s], 180, 360, fill=w)
            d.pieslice([px - 8 * s, py - 6 * s, px + 8 * s, py + 12 * s], 180, 360, fill=colours[state])
        elif state == "ziel":  # Schädel mit Krone
            d.ellipse([px - 16 * s, py - 13 * s, px + 16 * s, py + 14 * s], fill=w)
            d.rectangle([px - 8 * s, py + 8 * s, px + 8 * s, py + 20 * s], fill=w)
            for k in (-7, 7):
                d.ellipse([px + (k - 4) * s, py - 4 * s, px + (k + 4) * s, py + 5 * s], fill=colours[state])
            d.polygon([(px - 17 * s, py - 10 * s), (px - 20 * s, py - 27 * s), (px - 8 * s, py - 18 * s), (px, py - 30 * s), (px + 8 * s, py - 18 * s), (px + 20 * s, py - 27 * s), (px + 17 * s, py - 10 * s)], fill=(245, 200, 70), outline=ink, width=2 * s)
        else:
            d.text((px, py), "?", font=font(26 * s, SERIF), fill=w, anchor="mm")
        left = name in ("Elsterberg", "Weida")
        tx, side = (px - r - 9 * s, "rm") if left else (px + r + 9 * s, "lm")
        d.text((tx, py - 9 * s), name, font=font((30 if state == "ziel" else 21) * s, SERIF), fill=ink, anchor=side, stroke_width=3 * s, stroke_fill=(232, 210, 164))
        d.text((tx, py + (18 if state == "ziel" else 13) * s), more, font=font(14 * s), fill=(110, 72, 44), anchor=side, stroke_width=2 * s, stroke_fill=(232, 210, 164))
    im = im.resize((W, H), Image.LANCZOS)
    # Bilder der spielbaren Orte
    d = ImageDraw.Draw(im, "RGBA")
    for k, (name, level) in enumerate((("Osterburg", "osterburg"), ("Elsterberg", "elsterberg"), ("Adorf", "adorf"))):
        photo = scenes.shoot("rich", level, [], "wait:1500").resize((288, 162), Image.LANCZOS)
        px, py = 1262, 150 + 200 * k
        d.rectangle([px - 8, py - 8, px + 296, py + 194], fill=(243, 228, 190), outline=(70, 44, 26), width=3)
        im.paste(photo, (px, py))
        d.text((px + 144, py + 177), name + " (spielbar)", font=font(17, SERIF), fill=(70, 44, 26), anchor="mm")
    d.rounded_rectangle([44, 470, 372, 850], 12, fill=(243, 228, 190, 235), outline=(70, 44, 26), width=3)
    d.text((208, 500), "Legende", font=font(24, SERIF), fill=(70, 44, 26), anchor="mm")
    for i, (state, label) in enumerate((("gehalten", "Ort gehalten"), ("offen", "Ort zu entdecken"), ("dungeon", "Dungeon"), ("ziel", "Finale"))):
        d.ellipse([66, 532 + 48 * i, 98, 564 + 48 * i], fill=colours[state], outline=(70, 44, 26), width=2)
        d.text((114, 548 + 48 * i), label, font=font(19), fill=(70, 44, 26), anchor="lm")
    d.line([66, 742, 98, 742], fill=(168, 38, 26), width=6)
    d.text((114, 742), "mögliche Reise", font=font(19), fill=(70, 44, 26), anchor="lm")
    d.line([66, 782, 98, 782], fill=(100, 152, 170), width=8)
    d.text((114, 782), "Weiße Elster", font=font(19), fill=(70, 44, 26), anchor="lm")
    d.text((208, 826), "Lage ungefähr, nicht maßstäblich", font=font(14), fill=(110, 72, 44), anchor="mm")
    d.polygon([(330, 250), (314, 300), (330, 288), (346, 300)], fill=(168, 38, 26), outline=(70, 44, 26))
    d.text((330, 234), "N", font=font(24, SERIF), fill=(70, 44, 26), anchor="mm")
    return banner(im, "DAS GANZE VOGTLAND", "Frei erkunden, Orte halten, am Ende Plauen")


def cycle(scenes):
    """Kreislauf aus Abenteuer und Verteidigung."""
    im = Image.new("RGB", (W, H))
    px = np.zeros((H, W, 3), np.float32)
    t = np.linspace(0, 1, W)[None, :, None]
    px[:] = np.array((250, 196, 104), np.float32) * (1 - t) * .55 + np.array((40, 44, 96), np.float32) * t * .9 + 14
    im = Image.fromarray(np.clip(px, 0, 255).astype(np.uint8))
    vision = lambda name: Image.open(OUT / f"konzept-{name}.jpg").convert("RGB")
    night = Image.open(OUT.parent / "kampf.jpg").convert("RGB")
    cx, cy, rx, ry = W / 2, H / 2 + 45, 520, 262
    d = ImageDraw.Draw(im, "RGBA")
    d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], outline=(255, 225, 160, 255), width=12)
    for a in (-45, 0, 45, 135, 180, 225):  # Pfeile im Uhrzeigersinn
        r = math.radians(a)
        x, y, tx, ty = cx + rx * math.cos(r), cy + ry * math.sin(r), -rx * math.sin(r), ry * math.cos(r)
        n = math.hypot(tx, ty); tx, ty = tx / n, ty / n
        d.polygon([(x + 26 * tx, y + 26 * ty), (x - 18 * tx - 22 * ty, y - 18 * ty + 22 * tx), (x - 18 * tx + 22 * ty, y - 18 * ty - 22 * tx)], fill=(255, 225, 160))
    items = ((cx, cy - ry, vision("held-abenteuer").crop((420, 160, 1180, 700)), "1  Abenteuer am Tag", "Horden, Gräber, Dungeons"),
             (cx + rx - 40, cy, vision("held-ausruestung").crop((620, 170, 1010, 480)), "2  Beute und Ausbau", "Ausrüstung, Türme, Mauern"),
             (cx, cy + ry, night, "3  Verteidigung in der Nacht", "Türme, Fallen und der Held"),
             (cx - rx + 40, cy, vision("reisekarte").crop((560, 250, 1100, 640)), "4  Ort gehalten, weiter", "Neue Wege, härtere Horden"))
    for x, y, photo, title, sub in items:
        w, h = 372, 209
        ratio = w / h
        if photo.width / photo.height > ratio:
            cut = int(photo.height * ratio); photo = photo.crop(((photo.width - cut) // 2, 0, (photo.width + cut) // 2, photo.height))
        else:
            cut = int(photo.width / ratio); photo = photo.crop((0, (photo.height - cut) // 2, photo.width, (photo.height + cut) // 2))
        x0, y0 = int(x - w / 2), int(y - h / 2 - 12)
        y0 = min(max(y0, 122), H - h - 72)
        d.rounded_rectangle([x0 - 8, y0 - 8, x0 + w + 8, y0 + h + 64], 12, fill=(22, 16, 18, 255), outline=(255, 190, 80), width=4)
        im.paste(photo.resize((w, h), Image.LANCZOS), (x0, y0))
        text(d, (x, y0 + h + 20), title, 23, (255, 205, 110), stroke=0)
        text(d, (x, y0 + h + 46), sub, 17, stroke=0)
    text(d, (cx, cy - 8), "Jeder Ort macht", 30)
    text(d, (cx, cy + 32), "den Helden stärker", 30)
    return banner(im, "TOWER DEFENSE TRIFFT ACTION-ROLLENSPIEL", "Tag und Nacht treiben sich gegenseitig an")


PICTURES = {"held-abenteuer": action, "drachenhoehle": cave, "held-ausruestung": equipment, "reisekarte": travel, "spielkreislauf": cycle}  # der Kreislauf nutzt die anderen


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("namen", nargs="*")
    parser.add_argument("--spiel", default="build/fuh_konzept")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        scenes = Scenes(args.spiel, Path(folder))
        for name, make in PICTURES.items():
            if not args.namen or name in args.namen:
                make(scenes).convert("RGB").save(OUT / f"konzept-{name}.jpg", quality=90)
                print(name, flush=True)


if __name__ == "__main__":
    main()
