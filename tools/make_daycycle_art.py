#!/usr/bin/env python3
"""Konzeptbilder zum Tageskreislauf: Varianten von konzept-adorf-tag.png (keine Spielszenen)."""
from pathlib import Path
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont

DIR = Path(__file__).resolve().parent.parent / "docs/images/vision"
K = 3072 / 2212  # Koordinaten unten beziehen sich auf 2212x1659
base = cv2.imread(str(DIR / "konzept-adorf-tag.png"))
H, W = base.shape[:2]
rng = np.random.default_rng(7)
P = lambda x, y: (int(x * K), int(y * K))

def sky_mask():
    hsv = cv2.cvtColor(base, cv2.COLOR_BGR2HSV)
    h, s, v = [hsv[..., i].astype(int) for i in range(3)]
    blue = (h > 85) & (h < 125) & (v > 140)
    white = (s < 70) & (v > 185)
    spire = np.zeros((H, W), np.uint8)  # Kirchturm nicht als Himmel behandeln
    cv2.fillPoly(spire, [np.array([P(826,115), P(850,230), P(925,460), P(925,600), P(745,600), P(745,455), P(802,235)])], 1)
    white &= spire == 0
    m = ((blue | white) * 255).astype(np.uint8)
    m[int(430 * K):] = 0
    m = cv2.morphologyEx(m, cv2.MORPH_CLOSE, np.ones((9, 9), np.uint8))
    return cv2.GaussianBlur(m, (0, 0), 2).astype(np.float32)[..., None] / 255

def gradient(stops):
    y = np.linspace(0, 1, int(430 * K))
    g = np.stack([np.interp(y, [s[0] for s in stops], [s[1][2 - c] for s in stops]) for c in range(3)], 1)
    g = np.vstack([g, np.repeat(g[-1:], H - len(g), 0)])
    return np.repeat(g[:, None, :], W, 1).astype(np.float32)

def glow(img, pts, color, radius, power=1.0):
    """Additives Leuchten; pts in Bildkoordinaten (2212er-Raster)."""
    q = 4
    layer = np.zeros((H // q, W // q, 3), np.float32)
    for x, y in pts:
        cv2.circle(layer, (int(x * K / q), int(y * K / q)), max(1, int(radius * K / q / 3)), color[::-1], -1, cv2.LINE_AA)
    layer = cv2.GaussianBlur(layer, (0, 0), radius * K / q / 2)
    peak = layer.max() or 1
    layer = cv2.resize(layer / peak * max(color), (W, H))
    tint = np.array(color[::-1], np.float32) / max(color)
    return img + layer.max(2, keepdims=True) * tint * power

def dots(img, pts, color, r):
    for x, y in pts:
        cv2.circle(img, P(x, y), max(1, int(r * K)), color[::-1], -1, cv2.LINE_AA)

WINDOWS = [(85,730),(95,795),(130,797),(415,890),(445,885),(385,1005),(480,975),(390,1095),(493,1075),
           (607,785),(662,815),(850,520),(875,518),(1085,685),(1040,750),(1070,745),(1160,850),(1158,935),(1360,1150),(185,1500)]
TORCHES = [(668,1085),(930,1035),(310,1330),(1000,1145),(1190,1085),(1500,985),(1590,850),(230,640),(1300,660),(120,1045),(1345,850),(1495,560)]
# Augen der Horde: verteilt im Feld am Horizont
EYES = []
for _ in range(65):
    x = rng.uniform(1265, 2185); t = (x - 1265) / 920
    y = rng.uniform(515 - 40 * t, 615 - 70 * t) + max(0, 0.25 - t) * 40
    EYES += [(x, y), (x + 7, y)]

def lights(img, strength):
    for x, y in WINDOWS:
        a, b = P(x - 6, y - 9), P(x + 6, y + 9)
        cv2.rectangle(img, a, b, (90, 200, 255), -1)
    img = glow(img, WINDOWS, (255, 160, 60), 30, 0.55 * strength)
    img = glow(img, TORCHES, (255, 120, 30), 120, 0.75 * strength)
    for x, y in TORCHES:
        flame = np.array([P(x - 8, y), P(x - 3, y - 13), P(x, y - 28), P(x + 8, y - 8), P(x + 6, y + 3)])
        cv2.fillPoly(img, [flame], (20, 140, 255), cv2.LINE_AA)
        cv2.circle(img, P(x, y - 4), int(5 * K), (150, 240, 255), -1, cv2.LINE_AA)
    return img

m = sky_mask()

# Dämmerung
dusk = base.astype(np.float32) * np.array([0.52, 0.62, 0.98], np.float32) + np.array([28, 8, 12], np.float32)
sky = gradient([(0,(38,30,86)),(0.45,(128,52,108)),(0.75,(238,104,62)),(1,(255,190,90))])
detail = cv2.cvtColor(base, cv2.COLOR_BGR2GRAY).astype(np.float32)[..., None] - 175
dusk = dusk * (1 - m) + np.clip(sky + detail * 0.45, 0, 255) * m
dusk = glow(dusk, [(1750, 385)], (255, 150, 60), 330, 0.7)
dusk = lights(dusk, 0.75)
dusk = np.clip(dusk, 0, 255).astype(np.uint8)
dots(dusk, EYES[:120], (255, 50, 30), 1.8)

# Nacht
night = base.astype(np.float32) * np.array([0.46, 0.30, 0.21], np.float32) + np.array([22, 9, 5], np.float32)
sky = gradient([(0,(8,12,34)),(0.6,(22,34,74)),(1,(52,72,112))])
night = night * (1 - m) + np.clip(sky + detail * 0.22, 0, 255) * m
for _ in range(420):
    x, y = rng.integers(0, W), rng.integers(0, int(300 * K))
    if m[y, x, 0] > 0.9:
        cv2.circle(night, (int(x), int(y)), int(rng.integers(1, 4)), (235, 225, 215), -1, cv2.LINE_AA)
night = glow(night, [(330, 165)], (150, 180, 255), 190, 0.55)
cv2.circle(night, P(330, 165), int(62 * K), (225, 238, 245), -1, cv2.LINE_AA)
for x, y, r in [(310,150,13),(350,185,9),(345,140,6)]:
    cv2.circle(night, P(x, y), int(r * K), (190, 208, 218), -1, cv2.LINE_AA)
night = lights(night, 1.0)
night = glow(night, EYES, (255, 40, 20), 10, 0.35)
night = np.clip(night, 0, 255).astype(np.uint8)
dots(night, EYES, (255, 90, 50), 2.0)

# HUD
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(s): return ImageFont.truetype(FONT, s)
def panel(d, box, fill=(20,18,24,225), edge=(245,225,180)):
    d.rounded_rectangle(box, 18, fill=fill, outline=(0,0,0), width=8)
    d.rounded_rectangle([box[0]+7, box[1]+7, box[2]-7, box[3]-7], 12, outline=edge, width=3)
def text(d, xy, t, s, fill=(255,255,255), anchor="mm"):
    d.text(xy, t, font=font(s), fill=fill, anchor=anchor, stroke_width=max(3, s // 12), stroke_fill=(0,0,0))
def to_pil(a): return Image.fromarray(cv2.cvtColor(a, cv2.COLOR_BGR2RGB))
def hud(img, title, sub, accent):
    d = ImageDraw.Draw(img, "RGBA"); w = img.width
    panel(d, [w//2-430, 28, w//2+430, 178], edge=accent)
    text(d, (w//2, 82), title, 58, accent); text(d, (w//2, 142), sub, 30)
    return d
def save(img, name):
    img.resize((1600, round(img.height * 1600 / img.width)), Image.LANCZOS).save(DIR / f"konzept-{name}.png")

# Tag: Ausschnitt ohne Horde, mit Loot-Markierungen
x0, y0, cw, ch = 0, int(660 * K), int(1500 * K), int(999 * K)
day = base[y0:y0+ch, x0:x0+cw].copy()
day = to_pil(day)
d = hud(day, "TAG 3 · LOOTEN", "Noch 2:40 bis zur Dämmerung", (255, 214, 90))
for (x, y, label) in [(522,1155,"Holz +5"), (450,1545,"Stein +3"), (1075,1300,"Stein +2"), (1175,1000,"Vorräte")]:
    cx, cy = int(x*K) - x0, int(y*K) - y0
    d.ellipse([cx-62, cy-30, cx+62, cy+30], outline=(255,220,70), width=9)
    d.polygon([(cx-24, cy-78), (cx+24, cy-78), (cx, cy-44)], fill=(255,220,70), outline=(0,0,0), width=4)
    panel(d, [cx-105, cy-160, cx+105, cy-92]); text(d, (cx, cy-126), label, 34, (255,230,120))
panel(d, [30, ch-130, 640, ch-30]); text(d, (335, ch-80), "[E] Durchsuchen", 44)
save(day, "loot-tag")

img = to_pil(dusk)
d = hud(img, "DIE DÄMMERUNG KOMMT", "Zurück ins Dorf! Horde in 0:30", (255, 130, 70))
save(img, "daemmerung")

img = to_pil(night)
d = hud(img, "NACHT 3 · VERTEIDIGEN", "Welle 2 von 3", (255, 80, 70))
panel(d, [30, 30, 470, 190]); text(d, (60, 80), "Leben  17", 42, (255,120,110), "lm"); text(d, (60, 142), "Gold  340", 42, (255,214,90), "lm")
y = img.height - 190
for i, (n, c) in enumerate([("Armbrust","100"), ("Katapult","250"), ("Barrikade","40")]):
    x = img.width//2 - 510 + i * 350
    panel(d, [x, y, x+320, y+150]); text(d, (x+160, y+52), n, 44); text(d, (x+160, y+112), c + " Gold", 34, (255,214,90))
save(img, "nachtangriff")
print("fertig")
