#!/usr/bin/env python3
"""Konzeptbilder Finale und Superwaffen: vorhandene Bilder plus gezeichnete Elemente (keine Spielszenen)."""
from make_story_art import *

def add_glow(img, mask, color, sigma, power):
    g = cv2.GaussianBlur(mask, (0, 0), sigma).astype(np.float32)[..., None] / 255
    return np.clip(img.astype(np.float32) + g * np.array(color, np.float32) * power, 0, 255).astype(np.uint8)

def bolt(img, a, b, w=7):
    pts = P(jagged([a, b], 90, 6)); m = np.zeros(img.shape[:2], np.uint8)
    cv2.polylines(m, [pts], False, 255, w * 4, cv2.LINE_AA)
    img = add_glow(img, m, (255, 200, 120), 16, 1.3)
    cv2.polylines(img, [pts], False, (255, 225, 170), w, cv2.LINE_AA)
    cv2.polylines(img, [pts], False, (255, 255, 255), max(2, w // 3), cv2.LINE_AA)
    return img

def grade(img, mul, add=(0, 0, 0)):
    return np.clip(img.astype(np.float32) * mul + add, 0, 255).astype(np.uint8)

# Finale: Riss über Plauen in der Jetztzeit
b = grade(load("plauen-bossfinale"), [0.6, 0.55, 0.95], [0, 0, 14])
m = np.zeros(b.shape[:2], np.uint8)
c = (int(1050 * K), int(190 * K))
cv2.ellipse(m, c, (int(230 * K), int(125 * K)), -12, 0, 360, 255, -1, cv2.LINE_AA)
b = add_glow(b, m, (20, 50, 255), 60, 1.1)
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
dx, dy = (xx - c[0]) / (230 * K), (yy - c[1]) / (125 * K)
r = np.hypot(dx, dy); arms = 0.5 + 0.5 * np.sin(np.arctan2(dy, dx) * 5 + r * 13)
portal = np.stack([30 * r, 40 + 170 * arms * (1 - r), 120 + 135 * arms], -1) * np.clip(r * 2.2, 0.08, 1)[..., None]
alpha = np.clip((1.05 - r) / 0.25, 0, 1)[..., None]
b = np.clip(b * (1 - alpha) + portal * alpha, 0, 255).astype(np.uint8)
for end in [(720, 560), (950, 720), (1290, 600), (400, 300)]:
    b = bolt(b, (1050, 260), end, 3)
b = fissure(b, [(520, 1045), (640, 930), (790, 850), (880, 730), (950, 690)], 14, 8)
save(banner(embers(b, 300), "FINALE: JETZTZEIT", "Der Riss öffnet sich erneut – über Plauen", H - 90), "finale-jetztzeit")

# Antike: Donnerstein
a = grade(load("kampf-physikfallen"), [0.62, 0.5, 0.45], [20, 8, 4])
stone = [(640,700),(650,330),(690,215),(735,175),(775,235),(800,340),(815,700)]
a = bolt(a, (760, 0), (730, 185), 12)
cv2.fillPoly(a, [P(stone)], (92, 96, 104), cv2.LINE_AA)
cv2.fillPoly(a, [P([(735,175),(775,235),(800,340),(815,700),(750,700),(745,300)])], (62, 66, 76), cv2.LINE_AA)
cv2.polylines(a, [P(stone)], True, (10, 10, 12), 9, cv2.LINE_AA)
m = np.zeros(a.shape[:2], np.uint8)
for y in (310, 420, 530):
    cv2.ellipse(m, (int(712*K), int(y*K)), (int(34*K), int(34*K)), 0, 0, 360, 255, 9, cv2.LINE_AA)
    cv2.line(m, (int(712*K), int((y-48)*K)), (int(712*K), int((y+48)*K)), 255, 9, cv2.LINE_AA)
a = add_glow(a, m, (255, 190, 90), 12, 1.6)
a[m > 128] = (255, 240, 200)
for end in [(250, 800), (520, 930), (960, 900), (1150, 620), (330, 560)]:
    a = bolt(a, (730, 200), end, 6)
save(banner(a, "SUPERWAFFE ANTIKE: DONNERSTEIN", "Kettenblitze über das ganze Schlachtfeld", H - 90), "waffe-antike")

# Mittelalter: geweihte Glocke im Kirchturm
src = cv2.imread(str(DIR / "konzept-adorf-tag.png"))
v = grade(cv2.resize(src, (W, H), interpolation=cv2.INTER_AREA), [0.45, 0.45, 0.62], [20, 6, 14])
bx, by = int(540 * K), int(340 * K)
m = np.zeros(v.shape[:2], np.uint8)
for i, rad in enumerate((110, 260, 450, 680, 940)):
    cv2.ellipse(m, (bx, by), (int(rad*K), int(rad*0.55*K)), 0, 0, 360, 255 - i*30, int(20 - i*2), cv2.LINE_AA)
v = add_glow(v, m, (60, 200, 255), 14, 2.2)
core = np.zeros_like(m); cv2.circle(core, (bx, by), 70, 255, -1)
v = add_glow(v, core, (120, 225, 255), 45, 2.5)
bell = [(522,362),(528,335),(533,318),(540,312),(547,318),(552,335),(558,362)]
cv2.fillPoly(v, [P(bell)], (60, 190, 255), cv2.LINE_AA)
cv2.polylines(v, [P(bell)], True, (0, 30, 60), 5, cv2.LINE_AA)
cv2.circle(v, (bx, int(368*K)), 9, (30, 110, 190), -1, cv2.LINE_AA)
save(banner(v, "SUPERWAFFE MITTELALTER: GEWEIHTE GLOCKE", "Ihr Klang vernichtet Untote in Wellen", H - 90), "waffe-mittelalter")

# Zukunft: Riss-Kollapsor (Orbitalstrahl auf die Horde)
f = grade(load("plauen-bossfinale"), [0.75, 0.55, 0.45], [18, 6, 0])
x = 600
m = np.zeros(f.shape[:2], np.uint8)
cv2.fillPoly(m, [P([(x-55,0),(x+55,0),(x+95,560),(x-95,560)])], 255, cv2.LINE_AA)
f = add_glow(f, m, (255, 220, 60), 45, 1.3)
for wdt, col in [(70, (255, 230, 120)), (30, (255, 255, 235))]:
    cv2.fillPoly(f, [P([(x-wdt*0.5,0),(x+wdt*0.5,0),(x+wdt,560),(x-wdt,560)])], col, cv2.LINE_AA)
m = np.zeros_like(m)
for rad in (140, 250, 380):
    cv2.ellipse(m, (int(x*K), int(560*K)), (int(rad*K), int(rad*0.3*K)), 0, 0, 360, 255, 10, cv2.LINE_AA)
f = add_glow(f, m, (255, 225, 80), 8, 2.0)
for end in [(330, 640), (880, 660), (450, 760), (760, 780)]:
    f = bolt(f, (x, 550), end, 4)
save(banner(f, "SUPERWAFFE ZUKUNFT: RISS-KOLLAPSOR", "Ein Strahl aus dem Orbit schließt den Riss", H - 90), "waffe-zukunft")
print("fertig")
