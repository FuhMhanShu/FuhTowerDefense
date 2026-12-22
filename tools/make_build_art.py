#!/usr/bin/env python3
"""Konzeptzeichnungen zur Aufbaustrategie: Plan, Baumodus, Ausbaustufen (keine Spielszenen)."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

DIR = Path(__file__).resolve().parent.parent / "docs/images/vision"
W, H, S = 1600, 1200, 2
INK, PAPER = (62, 40, 24), (232, 214, 174)
RED, GREEN, BLUE = (170, 40, 30), (60, 120, 50), (50, 90, 140)
rng = np.random.default_rng(5)
def font(s): return ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", s * S)

class Pen:
    """Zeichnet in 1600x1200-Koordinaten auf doppelt so großem Bild."""
    def __init__(self, img): self.img = img; self.d = ImageDraw.Draw(img, "RGBA")
    def s(self, pts): return [(x * S, y * S) for x, y in pts]
    def poly(self, pts, fill=None, line=INK, w=3):
        if fill: self.d.polygon(self.s(pts), fill=fill)
        if line: self.line(list(pts) + [pts[0]], line, w)
    def line(self, pts, c=INK, w=3): self.d.line(self.s(pts), fill=c, width=w * S, joint="curve")
    def dash(self, a, b, c, w=4, n=22):
        a, b = np.array(a, float), np.array(b, float); k = max(1, int(np.linalg.norm(b - a) / n))
        for i in range(k): self.line([tuple(a + (b - a) * i / k), tuple(a + (b - a) * (i + .55) / k)], c, w)
    def circle(self, x, y, r, fill=None, line=INK, w=3):
        self.d.ellipse([(x-r)*S, (y-r)*S, (x+r)*S, (y+r)*S], fill=fill, outline=line, width=w*S)
    def text(self, x, y, t, s=26, c=INK, a="mm", halo=PAPER):
        self.d.text((x*S, y*S), t, font=font(s), fill=c, anchor=a, stroke_width=4*S if halo else 0, stroke_fill=halo)
    def arrow(self, pts, c=RED, w=9):
        for a, b in zip(pts, pts[1:]): self.dash(a, b, c, w, 40)
        a, b = np.array(pts[-2], float), np.array(pts[-1], float); u = (b - a) / np.linalg.norm(b - a); n = np.array([-u[1], u[0]])
        self.poly([tuple(b + u*28), tuple(b + n*20), tuple(b - n*20)], c, None)

def paper():
    low = Image.fromarray(np.clip(rng.normal(0, 1, (60, 80)) * 10 + 128, 0, 255).astype(np.uint8)).resize((W*S, H*S), Image.BICUBIC)
    a = np.array(PAPER, np.float32) + (np.array(low, np.float32) - 128)[..., None] * .6
    y, x = np.mgrid[0:H*S, 0:W*S]; a -= (np.clip(np.hypot((x/(W*S)-.5), (y/(H*S)-.5)) - .35, 0, 1) * 110)[..., None]
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))

def save(img, n): img.resize((W, H), Image.LANCZOS).save(DIR / f"konzept-bau-{n}.png")

def house(p, x, y, w=80, h=55):
    p.poly([(x,y),(x+w,y),(x+w,y+h),(x,y+h)], (176, 90, 60, 255)); p.line([(x,y+h/2),(x+w,y+h/2)], INK, 2)
def tree(p, x, y): p.circle(x, y, int(rng.integers(16, 26)), (110, 134, 74, 255), INK, 2)
def tower(p, x, y): p.circle(x, y, 30, (150, 145, 135, 255)); p.circle(x, y, 14, (110, 80, 50, 255))
def wall(p, a, b, c=(96, 66, 40), w=14):
    p.line([a, b], INK, w + 6); p.line([a, b], c, w)

# 1) Belagerungsplan
img = paper(); p = Pen(img)
river = [(1180,160),(1100,330),(1190,520),(1110,720),(1200,900),(1150,1140)]
p.line(river, BLUE, 70); p.line(river, (130, 170, 195), 52)
for x, y in [(130,200),(200,240),(150,300),(240,190),(1400,220),(1470,300),(1390,340),(160,940),(230,1010),(130,1040),(300,1060),(1420,980),(1340,1040)]: tree(p, x, y)
for x, y in [(590,450),(720,420),(860,470),(570,580),(880,600),(620,720),(780,740)]: house(p, x, y)
p.poly([(700,540),(800,540),(800,640),(700,640)], (150,145,135,255)); p.text(750,590,"Kirche",20)
ring = [(470,360),(760,300),(1010,390),(1040,640),(960,860),(660,900),(450,760),(430,520),(470,360)]
for i, (a, b) in enumerate(zip(ring, ring[1:])):
    if i == 6: m = np.array(a)*.5 + np.array(b)*.5; wall(p, a, tuple(np.array(a)*.68+np.array(b)*.32)); wall(p, tuple(np.array(a)*.32+np.array(b)*.68), b)
    elif i in (2, 3): wall(p, a, b, (150,145,135), 22)
    elif i == 0: p.dash(a, b, GREEN, 14, 45)
    else: wall(p, a, b)
for x, y in ring[:-1]: tower(p, x, y)
p.arrow([(70,620),(250,650),(400,645)]); p.arrow([(360,80),(470,200),(580,300)]); p.arrow([(900,1150),(850,1010),(820,915)])
for x, y, t in [(260,590,"Horde West"),(330,150,"Horde Nord"),(720,1080,"Horde Süd")]: p.text(x,y,t,28,RED)
p.text(330,720,"Engstelle: Tor",28); p.line([(390,700),(440,655)], INK, 3)
p.text(590,268,"Bauabschnitt offen",26,GREEN); p.text(1045,285,"Steinmauer",26); p.line([(1035,305),(1025,500)], INK, 3)
p.text(1330,640,"Fluss als",28,BLUE); p.text(1330,680,"natürliche Sperre",28,BLUE)
p.text(800,60,"Adorf abriegeln – Belagerungsplan",46)
save(img, "plan")

# 2) Baumodus im Dorf
base = Image.open(DIR / "konzept-adorf-tag.png").convert("RGB").resize((W*S, H*S), Image.LANCZOS)
base = Image.blend(base, Image.new("RGB", base.size, (20, 40, 70)), .18); p = Pen(base)
def segment(a, b, col, h=62):
    a, b = np.array(a, float), np.array(b, float); up = np.array([0, -h])
    p.poly([tuple(a), tuple(b), tuple(b+up), tuple(a+up)], col + (110,), col, 5)
    for i in range(1, 9):
        q = a + (b-a)*i/9; p.line([tuple(q), tuple(q+up)], col + (230,), 3)
    p.poly([tuple(a+up), tuple(b+up), tuple(b+up+(0,-14)), tuple(a+up+(0,-14))], col + (60,), col, 2)
ok, bad = (90, 255, 110), (255, 80, 60)
segment((935,1020),(1090,975), ok); segment((1090,975),(1215,900), ok); segment((1225,890),(1365,850), bad)
for x, y in [(935,1020),(1090,975),(1215,900)]: p.circle(x, y, 12, ok, (0,60,0), 3)
def panel(box): p.d.rounded_rectangle([v*S for v in box], 18*S, fill=(24,20,24,230), outline=(245,225,180), width=4*S)
def label(x, y, t, s=30, c=(255,255,255), a="mm"): p.text(x, y, t, s, c, a, (0,0,0))
panel((500,25,1100,125)); label(800,75,"BAUMODUS",46,(255,214,90))
panel((1090,720,1530,820)); label(1310,752,"Hier nicht baubar",28,bad); label(1310,792,"Gelände zu steil",22)
panel((30,30,400,200))
for i, t in enumerate(["Holz  46", "Stein  18", "Eisen  4"]): label(60, 70+i*48, t, 30, a="lm")
for i, (n, c, sel) in enumerate([("Zaun","5 Holz",False),("Palisade","12 Holz",True),("Steinmauer","10 Stein · 2 Eisen",False),("Tor","8 Holz · 2 Eisen",False),("Graben","Arbeit: 1 Tag",False)]):
    x = 80 + i*292; panel((x,1030,x+270,1165))
    if sel: p.d.rounded_rectangle([v*S for v in (x,1030,x+270,1165)], 18*S, outline=ok, width=8*S)
    label(x+135,1075,n,32); label(x+135,1128,c,22,(255,214,90))
save(base, "modus")

# 3) Ausbaustufen (isometrisch)
img = paper(); p = Pen(img)
def box(x, y, L, d, h, col):
    """Quader in Schrägansicht: Front L x h, Tiefe d."""
    shade = lambda f: tuple(int(c*f) for c in col) + (255,)
    p.poly([(x,y),(x+L,y),(x+L,y-h),(x,y-h)], shade(1))
    p.poly([(x+L,y),(x+L+d,y-d*.6),(x+L+d,y-h-d*.6),(x+L,y-h)], shade(.7))
    p.poly([(x,y-h),(x+L,y-h),(x+L+d,y-h-d*.6),(x+d,y-h-d*.6)], shade(1.2))
wood, stone = (146,104,62), (150,146,138)
def ground(y): p.poly([(60,y),(560,y),(640,y-55),(140,y-55)], (130,150,86,255), None)
rows = [(330,"1 · Zaun","5 Holz","Bremst kurz"),(690,"2 · Palisade","12 Holz","Hält Grunts und Runner"),(1080,"3 · Steinmauer","10 Stein, 2 Eisen","Hält auch Tanks; Platz für Türme")]
for y, *_ in rows: ground(y+10)
for x in range(110, 541, 86): box(x, 320, 18, 16, 90, wood)
box(100, 280, 480, 8, 14, wood); box(100, 250, 480, 8, 14, wood)
for x in range(100, 560, 46):
    box(x, 680, 40, 20, 160, wood); p.poly([(x,520),(x+20,478),(x+40,520)], (190,150,100,255))
box(100, 1070, 440, 70, 170, stone)
for i in range(5):
    y = 1070 - i*34; p.line([(100,y),(540,y)], INK, 2)
    for x in range(130 + (i%2)*40, 540, 80): p.line([(x,y),(x,y-34)], INK, 2)
for x in range(110, 520, 90): box(x, 900, 46, 60, 42, stone)
for y, name, cost, info in rows:
    p.text(720, y-160, name, 44, a="lm"); p.text(720, y-95, cost, 32, RED, "lm"); p.text(720, y-45, info, 30, a="lm")
p.text(800, 60, "Ausbaustufen der Sperren", 46)
save(img, "stufen")
print("fertig")
