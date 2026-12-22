#!/usr/bin/env python3
"""Konzeptbilder zur Story: Collagen und Varianten vorhandener Konzeptbilder (keine Spielszenen)."""
from pathlib import Path
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont

DIR = Path(__file__).resolve().parent.parent / "docs/images/vision"
rng = np.random.default_rng(11)
W, H = 1600, 1200
K = W / 1400  # Koordinaten beziehen sich auf 1400x1050
def load(n): return cv2.resize(cv2.imread(str(DIR / f"konzept-{n}.png")), (W, H), interpolation=cv2.INTER_AREA)
P = lambda pts: np.array([(int(x * K), int(y * K)) for x, y in pts], np.int32)

def jagged(pts, rough=14, steps=4):
    for s in range(steps):
        out = [pts[0]]
        for a, b in zip(pts, pts[1:]):
            r = rough / (s + 1)
            out += [((a[0]+b[0])/2 + rng.uniform(-r, r), (a[1]+b[1])/2 + rng.uniform(-r, r)), b]
        pts = out
    return pts

def fissure(img, path, width, branches=6):
    lines = [(jagged(path), width)]
    base = lines[0][0]
    for _ in range(branches):
        x, y = base[rng.integers(3, len(base) - 3)]
        lines.append((jagged([(x, y), (x + rng.uniform(-110, 110), y + rng.uniform(-45, 45))], 18), width * 0.35))
    m = np.zeros(img.shape[:2], np.uint8)
    for pts, w in lines:
        cv2.polylines(m, [P(pts)], False, 255, max(2, int(w * K * 2.2)), cv2.LINE_AA)
    glow = cv2.GaussianBlur(m, (0, 0), width * 2.2).astype(np.float32)[..., None] / 255
    out = img.astype(np.float32) + glow * np.array([10, 80, 255], np.float32) * 1.7
    out = np.clip(out, 0, 255).astype(np.uint8)
    for color, f in [((8, 6, 14), 1.7), ((0, 60, 230), 1.0), ((20, 160, 255), 0.6), ((170, 245, 255), 0.22)]:
        for pts, w in lines:
            cv2.polylines(out, [P(pts)], False, color, max(1, int(w * K * f)), cv2.LINE_AA)
    return out

def embers(img, n, y0=0):
    for _ in range(n):
        x, y = int(rng.uniform(0, img.shape[1])), int(rng.uniform(y0, img.shape[0]))
        cv2.circle(img, (x, y), int(rng.integers(1, 4)), (40, int(rng.integers(90, 220)), 255), -1, cv2.LINE_AA)
    return img

FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def banner(img, title, sub, cy=80):
    pil = Image.fromarray(cv2.cvtColor(img, cv2.COLOR_BGR2RGB)); d = ImageDraw.Draw(pil, "RGBA"); w = pil.width
    d.rounded_rectangle([w//2-min(480, w//2-20), cy-58, w//2+min(480, w//2-20), cy+72], 18, fill=(18,8,10,225), outline=(255,110,50), width=5)
    for text, y, s, c in [(title, cy-12, 52, (255,150,70)), (sub, cy+40, 28, (255,235,215))]:
        while s > 20 and d.textlength(text, font=ImageFont.truetype(FONT, s)) > min(920, w - 80): s -= 2
        d.text((w//2, y), text, font=ImageFont.truetype(FONT, s), fill=c, anchor="mm", stroke_width=4, stroke_fill=(0,0,0))
    return pil
def save(pil, n): pil.save(DIR / f"konzept-{n}.png")

def main():
    epochen = load("zeitreise-epochen")
    panels = [epochen[:, int(a*K):int(b*K)].copy() for a, b in [(0, 347), (352, 920), (927, 1400)]]

    # 1) Der erste Riss (Antike), Hochformat
    src = cv2.imread(str(DIR / "konzept-zeitreise-epochen.png"))
    f = src.shape[1] / 1400
    a = src[int(230*f):, :int(347*f)]
    a = cv2.resize(a, (1000, round(a.shape[0] * 1000 / a.shape[1])), interpolation=cv2.INTER_LANCZOS4)
    h = a.shape[0]
    a = np.clip(a.astype(np.float32) * [0.62, 0.68, 0.98] + [8, 4, 22], 0, 255).astype(np.uint8)
    q = lambda x, y: (x / K, y / K)
    a = fissure(a, [q(60, h-20), q(330, h-200), q(420, h-420), q(640, h-560), q(560, h-760), q(520, h-900)], 16, 9)
    save(banner(embers(a, 220), "DER ERSTE RISS", "Antike: Die Hölle speit Untote aus", 90), "story-erster-riss")

    # 2) Der Kreislauf
    def fit(p, w): 
        s = max(w / p.shape[1], H / p.shape[0]); r = cv2.resize(p, None, fx=s, fy=s, interpolation=cv2.INTER_CUBIC)
        x = (r.shape[1] - w) // 2; return r[:H, x:x+w]
    strip = np.hstack([fit(panels[0], 530), np.zeros((H, 5, 3), np.uint8), fit(panels[1], 530), np.zeros((H, 5, 3), np.uint8), fit(panels[2], 530)])
    strip = np.clip(strip.astype(np.float32) * [0.75, 0.8, 0.98], 0, 255).astype(np.uint8)
    strip = fissure(strip, [(0, 960), (300, 915), (700, 975), (1100, 920), (1400, 955)], 11, 10)
    pil = banner(embers(strip, 150, 700), "DIE HÖLLE KEHRT WIEDER", "In großen Abständen öffnet sich der Riss erneut")
    d = ImageDraw.Draw(pil)
    for x, t in [(265, "I · ANTIKE"), (800, "II · MITTELALTER"), (1335, "III · ZUKUNFT")]:
        d.text((x, H - 50), t, font=ImageFont.truetype(FONT, 40), fill=(255,255,255), anchor="mm", stroke_width=6, stroke_fill=(0,0,0))
    save(pil, "story-kreislauf")

    # 3) Auslöser: Schwarmbeben unter dem Blutmond
    n = load("nacht-gewitter")
    hsv = cv2.cvtColor(n, cv2.COLOR_BGR2HSV)
    moon = np.zeros(n.shape[:2], np.float32); cv2.circle(moon, (int(702*K), int(160*K)), int(175*K), 1, -1)
    moon = cv2.GaussianBlur(moon, (0, 0), 18)[..., None]
    bright = np.clip((hsv[..., 2].astype(np.float32) - 110) / 80, 0, 1)[..., None]
    n = n.astype(np.float32) * [0.7, 0.66, 1.0]
    n = n * (1 - moon * bright) + n * [0.25, 0.3, 1.05] * (moon * bright)
    n = np.clip(n, 0, 255).astype(np.uint8)
    n = fissure(n, [(470, 1045), (600, 985), (650, 930), (735, 885), (690, 835), (705, 765)], 20, 12)
    save(banner(embers(n, 220, 300), "BLUTMOND UND SCHWARMBEBEN", "Vorschlag für das Ereignis, das den Riss öffnet", H - 90), "story-ausloeser")

    # 4) Dämon (aus dem Boss-Finale abgeleitet)
    b = load("plauen-bossfinale")
    body = np.zeros(b.shape[:2], np.uint8)
    cv2.fillPoly(body, [P([(520,70),(660,75),(700,200),(745,330),(740,410),(700,420),(680,560),(590,560),(575,400),(520,420),(500,560),(430,560),(430,420),(385,380),(440,220),(520,170)])], 255)
    hsv = cv2.cvtColor(b, cv2.COLOR_BGR2HSV)
    skin = ((hsv[..., 0] > 35) & (hsv[..., 0] < 110) & (hsv[..., 1] > 20) & (hsv[..., 2] > 60) & (body > 0))
    # Laserstrahl (sehr hell) bleibt unverändert
    skin &= ~((hsv[..., 2] > 215) & (hsv[..., 1] > 40))
    red = hsv.copy(); red[..., 0] = 3; red[..., 1] = np.clip(red[..., 1].astype(int) * 2 + 90, 0, 235)
    b[skin] = cv2.cvtColor(red, cv2.COLOR_HSV2BGR)[skin]
    for side in (-1, 1):
        X = lambda dx: 591 + side * dx
        horn = [(X(30),105),(X(72),92),(X(108),58),(X(112),12),(X(132),55),(X(122),98),(X(88),128),(X(38),135)]
        cv2.fillPoly(b, [P(horn)], (32, 38, 62), cv2.LINE_AA)
        cv2.polylines(b, [P(horn)], True, (0, 0, 0), 6, cv2.LINE_AA)
        cv2.polylines(b, [P([(X(45),112),(X(92),100),(X(118),62)])], False, (70, 90, 150), 4, cv2.LINE_AA)
    b = embers(b, 200)
    save(banner(b, "SPÄTER: DÄMONEN", "Stärkere Wesen folgen den Untoten durch den Riss", H - 90), "story-daemon")
    print("fertig")

if __name__ == "__main__":
    main()
