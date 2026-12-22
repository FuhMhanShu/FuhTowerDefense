#!/usr/bin/env python3
"""Generiert Vision-Concept-Art für FuhTowerDefense als SVG -> PNG (Comic-Look)."""
import cairosvg
from pathlib import Path

OUT = Path(__file__).parent.parent / "docs" / "images" / "vision"
OUT.mkdir(parents=True, exist_ok=True)

W, H = 1280, 720

def svg_wrap(content, bg_gradient=None):
    bg = f'<defs>{bg_gradient}</defs><rect width="{W}" height="{H}" fill="url(#sky)"/>' if bg_gradient else f'<rect width="{W}" height="{H}" fill="#87CEEB"/>'
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">
{bg}
{content}
</svg>'''

SKY_DAY = '''<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#4A90D9"/><stop offset="0.6" stop-color="#87CEEB"/><stop offset="1" stop-color="#C8E6C9"/>
</linearGradient>'''
SKY_NIGHT = '''<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#0B1026"/><stop offset="0.5" stop-color="#1B2A4A"/><stop offset="1" stop-color="#3D2C5A"/>
</linearGradient>'''
SKY_SUNSET = '''<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#FF6B35"/><stop offset="0.5" stop-color="#F7C59F"/><stop offset="1" stop-color="#E8D5B7"/>
</linearGradient>'''

def outline_attrs(w=3):
    return f'stroke="#1A1A1A" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"'

def save(name, svg):
    svg_path = OUT / f"{name}.svg"
    png_path = OUT / f"{name}.png"
    svg_path.write_text(svg)
    cairosvg.svg2png(bytestring=svg.encode(), write_to=str(png_path), output_width=W, output_height=H)
    print(f"  -> {png_path.name}")

# ---------- 1. Adorf bei Tag: Mittelalterliches Dorf, Zombie-Horde am Horizont ----------
def scene_adorf_tag():
    c = []
    # Sonne
    c.append(f'<circle cx="1100" cy="100" r="50" fill="#FFD93D" {outline_attrs(4)}/>')
    for i in range(8):
        import math
        a = i * math.pi / 4
        x1, y1 = 1100 + 60*math.cos(a), 100 + 60*math.sin(a)
        x2, y2 = 1100 + 85*math.cos(a), 100 + 85*math.sin(a)
        c.append(f'<line x1="{x1:.0f}" y1="{y1:.0f}" x2="{x2:.0f}" y2="{y2:.0f}" stroke="#FFD93D" stroke-width="5" stroke-linecap="round"/>')
    # Wolken
    for cx, cy, s in [(200, 100, 1), (500, 70, 0.7), (800, 130, 0.85)]:
        c.append(f'<g transform="translate({cx},{cy}) scale({s})"><ellipse cx="0" cy="0" rx="60" ry="25" fill="white" {outline_attrs(2.5)}/><ellipse cx="40" cy="-10" rx="50" ry="22" fill="white" {outline_attrs(2.5)}/><ellipse cx="-40" cy="-8" rx="45" ry="20" fill="white" {outline_attrs(2.5)}/></g>')
    # Vogtland-Berge im Hintergrund
    c.append(f'<path d="M0,400 L150,250 L300,380 L450,220 L600,370 L750,260 L900,390 L1050,240 L1280,380 L1280,500 L0,500 Z" fill="#7CB87C" {outline_attrs(3)}/>')
    c.append(f'<path d="M150,250 L180,290 L120,290 Z M450,220 L480,265 L420,265 Z M1050,240 L1080,280 L1020,280 Z" fill="#E8F5E9" {outline_attrs(2)}/>')
    # Bäume
    for tx, ty, ts in [(80, 420, 1), (180, 430, 0.8), (1100, 420, 1.1), (1200, 430, 0.9), (350, 440, 0.7)]:
        c.append(f'<g transform="translate({tx},{ty}) scale({ts})"><rect x="-6" y="-40" width="12" height="40" fill="#8B5A2B" {outline_attrs(2)}/><circle cx="0" cy="-55" r="30" fill="#4CAF50" {outline_attrs(2.5)}/><circle cx="-18" cy="-45" r="20" fill="#66BB6A" {outline_attrs(2)}/><circle cx="18" cy="-45" r="20" fill="#388E3C" {outline_attrs(2)}/></g>')
    # Dorf: Fachwerkhäuser
    houses = [(250, 480, "#D4A574", "#8B5A2B"), (380, 490, "#C9A0DC", "#6A4C93"), (520, 475, "#FFB74D", "#E65100"), (660, 485, "#AED581", "#558B2F")]
    for hx, hy, wall, beam in houses:
        c.append(f'<g transform="translate({hx},{hy})">'
                 f'<rect x="-50" y="-80" width="100" height="80" fill="{wall}" {outline_attrs(3)}/>'
                 f'<path d="M-55,-80 L0,-120 L55,-80 Z" fill="#B71C1C" {outline_attrs(3)}/>'
                 f'<line x1="-50" y1="-50" x2="50" y2="-50" stroke="{beam}" stroke-width="4"/>'
                 f'<line x1="-25" y1="-80" x2="-25" y2="0" stroke="{beam}" stroke-width="4"/>'
                 f'<line x1="25" y1="-80" x2="25" y2="0" stroke="{beam}" stroke-width="4"/>'
                 f'<rect x="-15" y="-35" width="30" height="35" fill="#5D4037" {outline_attrs(2)}/>'
                 f'<rect x="-40" y="-65" width="18" height="18" fill="#B3E5FC" {outline_attrs(2)}/>'
                 f'<rect x="22" y="-65" width="18" height="18" fill="#B3E5FC" {outline_attrs(2)}/>'
                 f'</g>')
    # Kirche mit Turm
    c.append(f'<g transform="translate(850,490)">'
             f'<rect x="-30" y="-100" width="60" height="100" fill="#ECEFF1" {outline_attrs(3)}/>'
             f'<rect x="-15" y="-160" width="30" height="60" fill="#B0BEC5" {outline_attrs(3)}/>'
             f'<path d="M-20,-160 L0,-200 L20,-160 Z" fill="#37474F" {outline_attrs(3)}/>'
             f'<rect x="-8" y="-40" width="16" height="40" fill="#4E342E" {outline_attrs(2)}/>'
             f'<circle cx="0" cy="-130" r="8" fill="#FFD93D" {outline_attrs(2)}/>'
             f'</g>')
    # Turm (Verteidigung) auf Hügel
    c.append(f'<g transform="translate(1050,460)">'
             f'<rect x="-25" y="-120" width="50" height="120" fill="#90A4AE" {outline_attrs(3)}/>'
             f'<rect x="-30" y="-140" width="60" height="25" fill="#607D8B" {outline_attrs(3)}/>'
             f'<path d="M-30,-140 L-15,-155 L0,-140 L15,-155 L30,-140 Z" fill="#455A64" {outline_attrs(2.5)}/>'
             f'<rect x="-8" y="-90" width="16" height="20" fill="#263238" {outline_attrs(2)}/>'
             f'<line x1="0" y1="-140" x2="0" y2="-175" stroke="#1A1A1A" stroke-width="3"/>'
             f'<path d="M0,-175 L40,-165 L0,-158 Z" fill="#E53935" {outline_attrs(2)}/>'
             f'</g>')
    # Weg
    c.append(f'<path d="M0,720 L400,560 L600,600 L800,560 L1280,640 L1280,720 Z" fill="#D7CCC8" {outline_attrs(3)}/>')
    c.append(f'<path d="M400,560 L600,600 L800,560" fill="none" stroke="#BCAAA4" stroke-width="3" stroke-dasharray="15,10"/>')
    # Zombie-Horde am Horizont (klein, grünlich, mit Comic-Outlines)
    import math
    for i in range(12):
        zx = 80 + i * 35 + (i % 3) * 8
        zy = 540 + (i % 2) * 15
        s = 0.5 + (i % 3) * 0.1
        c.append(f'<g transform="translate({zx},{zy}) scale({s})">'
                 f'<ellipse cx="0" cy="-18" rx="10" ry="12" fill="#7CB342" {outline_attrs(2.5)}/>'  # Kopf
                 f'<circle cx="-4" cy="-20" r="2.5" fill="#FF1744" stroke="none"/>'  # Auge rot
                 f'<circle cx="4" cy="-20" r="2.5" fill="#FF1744" stroke="none"/>'
                 f'<rect x="-8" y="-8" width="16" height="14" rx="3" fill="#558B2F" {outline_attrs(2.5)}/>'  # Körper
                 f'<line x1="-8" y1="-4" x2="-16" y2="2" stroke="#558B2F" stroke-width="4" stroke-linecap="round"/>'  # Arm
                 f'<line x1="8" y1="-4" x2="16" y2="2" stroke="#558B2F" stroke-width="4" stroke-linecap="round"/>'
                 f'<line x1="-4" y1="6" x2="-6" y2="16" stroke="#4E342E" stroke-width="4" stroke-linecap="round"/>'  # Bein
                 f'<line x1="4" y1="6" x2="6" y2="16" stroke="#4E342E" stroke-width="4" stroke-linecap="round"/>'
                 f'</g>')
    # Titel
    c.append(f'<text x="640" y="60" text-anchor="middle" font-family="Arial Black, sans-serif" font-size="42" font-weight="900" fill="#FFD93D" stroke="#1A1A1A" stroke-width="2" paint-order="stroke">ZOMBIES IM VOGTLAND</text>')
    c.append(f'<text x="640" y="100" text-anchor="middle" font-family="Arial, sans-serif" font-size="22" fill="white" stroke="#1A1A1A" stroke-width="1" paint-order="stroke">Adorf – Mittelalter – Welle 1</text>')
    return svg_wrap("\n".join(c), SKY_DAY)

# ---------- 2. Nacht: Mond, Fackeln, leuchtende Zombie-Augen ----------
def scene_nacht():
    c = []
    # Mond
    c.append(f'<circle cx="200" cy="120" r="45" fill="#F5F5F5" {outline_attrs(3)}/>')
    c.append(f'<circle cx="185" cy="110" r="8" fill="#DDD" stroke="none"/><circle cx="215" cy="130" r="6" fill="#DDD" stroke="none"/><circle cx="205" cy="100" r="5" fill="#DDD" stroke="none"/>')
    # Sterne
    import random
    random.seed(42)
    for _ in range(40):
        sx, sy = random.randint(0, W), random.randint(0, 350)
        c.append(f'<circle cx="{sx}" cy="{sy}" r="1.5" fill="white"/>')
    # Berge dunkel
    c.append(f'<path d="M0,400 L200,280 L400,390 L600,260 L800,380 L1000,270 L1280,390 L1280,500 L0,500 Z" fill="#2E4A2E" {outline_attrs(3)}/>')
    # Dorf-Silhouetten mit Fenstern
    for hx, hy in [(250, 480), (380, 490), (520, 475), (660, 485), (850, 490)]:
        c.append(f'<g transform="translate({hx},{hy})">'
                 f'<rect x="-50" y="-80" width="100" height="80" fill="#3E2723" {outline_attrs(3)}/>'
                 f'<path d="M-55,-80 L0,-120 L55,-80 Z" fill="#1A1A1A" {outline_attrs(3)}/>'
                 f'<rect x="-15" y="-35" width="30" height="35" fill="#1A1A1A" {outline_attrs(2)}/>'
                 f'<rect x="-40" y="-65" width="18" height="18" fill="#FFD93D" {outline_attrs(2)}/>'
                 f'<rect x="22" y="-65" width="18" height="18" fill="#FFB300" {outline_attrs(2)}/>'
                 f'</g>')
    # Fackeln (leuchtend)
    for fx in [150, 450, 750, 1050]:
        c.append(f'<g transform="translate({fx},520)">'
                 f'<line x1="0" y1="0" x2="0" y2="-40" stroke="#5D4037" stroke-width="6" stroke-linecap="round"/>'
                 f'<ellipse cx="0" cy="-50" rx="12" ry="20" fill="#FF6F00" {outline_attrs(2)}/>'
                 f'<ellipse cx="0" cy="-52" rx="7" ry="14" fill="#FFD93D" stroke="none"/>'
                 f'<circle cx="0" cy="-50" r="30" fill="#FF9800" opacity="0.2"/>'
                 f'</g>')
    # Zombies mit leuchtenden Augen
    for i in range(15):
        zx = 60 + i * 80 + (i % 3) * 15
        zy = 580 + (i % 2) * 25
        s = 0.7 + (i % 4) * 0.12
        c.append(f'<g transform="translate({zx},{zy}) scale({s})">'
                 f'<ellipse cx="0" cy="-25" rx="14" ry="17" fill="#558B2F" {outline_attrs(3)}/>'
                 f'<circle cx="-5" cy="-28" r="3.5" fill="#76FF03" stroke="#1A1A1A" stroke-width="1"/>'
                 f'<circle cx="5" cy="-28" r="3.5" fill="#76FF03" stroke="#1A1A1A" stroke-width="1"/>'
                 f'<rect x="-11" y="-10" width="22" height="20" rx="4" fill="#33691E" {outline_attrs(3)}/>'
                 f'<line x1="-11" y1="-5" x2="-22" y2="5" stroke="#33691E" stroke-width="5" stroke-linecap="round"/>'
                 f'<line x1="11" y1="-5" x2="22" y2="5" stroke="#33691E" stroke-width="5" stroke-linecap="round"/>'
                 f'<line x1="-5" y1="10" x2="-8" y2="24" stroke="#3E2723" stroke-width="5" stroke-linecap="round"/>'
                 f'<line x1="5" y1="10" x2="8" y2="24" stroke="#3E2723" stroke-width="5" stroke-linecap="round"/>'
                 f'</g>')
    c.append(f'<text x="640" y="60" text-anchor="middle" font-family="Arial Black, sans-serif" font-size="42" font-weight="900" fill="#76FF03" stroke="#1A1A1A" stroke-width="2" paint-order="stroke">DIE NACHT GEHÖRT DEN UNTOTEN</text>')
    return svg_wrap("\n".join(c), SKY_NIGHT)

# ---------- 3. Zeitreise: 3 Epochen nebeneinander ----------
def scene_zeitreise():
    c = []
    # Drei Panels
    panels = [
        (0, "ANTIKE", "#E8D5B7", "#8D6E63", "Säulen + Tempel"),
        (427, "MITTELALTER", "#AED581", "#5D4037", "Burg + Fachwerk"),
        (854, "ZUKUNFT", "#4DD0E1", "#37474F", "Sci-Fi + Laser"),
    ]
    for px, label, ground, accent, desc in panels:
        c.append(f'<rect x="{px+10}" y="80" width="416" height="560" rx="15" fill="{ground}" stroke="#1A1A1A" stroke-width="4"/>')
        c.append(f'<text x="{px+218}" y="130" text-anchor="middle" font-family="Arial Black, sans-serif" font-size="28" font-weight="900" fill="#1A1A1A">{label}</text>')
    # Antike: Säulen + Tempel
    c.append(f'<g transform="translate(60,300)">'
             f'<rect x="0" y="200" width="320" height="20" fill="#8D6E63" stroke="#1A1A1A" stroke-width="3"/>'
             f'<rect x="20" y="60" width="280" height="140" fill="#D7CCC8" stroke="#1A1A1A" stroke-width="3"/>'
             f'<path d="M10,60 L160,-20 L310,60 Z" fill="#BCAAA4" stroke="#1A1A1A" stroke-width="3"/>'
             + "".join(f'<rect x="{40+i*50}" y="80" width="25" height="120" fill="#F5F5F5" stroke="#1A1A1A" stroke-width="2.5"/>' for i in range(6))
             + f'</g>')
    # Mittelalter: Burg
    c.append(f'<g transform="translate(487,280)">'
             f'<rect x="40" y="80" width="280" height="140" fill="#8D6E63" stroke="#1A1A1A" stroke-width="3"/>'
             f'<rect x="20" y="20" width="80" height="200" fill="#6D4C41" stroke="#1A1A1A" stroke-width="3"/>'
             f'<rect x="260" y="20" width="80" height="200" fill="#6D4C41" stroke="#1A1A1A" stroke-width="3"/>'
             f'<path d="M20,20 L60,-20 L100,20 Z M260,20 L300,-20 L340,20 Z" fill="#3E2723" stroke="#1A1A1A" stroke-width="3"/>'
             f'<rect x="140" y="160" width="40" height="60" fill="#3E2723" stroke="#1A1A1A" stroke-width="2.5"/>'
             f'<rect x="150" y="60" width="20" height="25" fill="#FFD93D" stroke="#1A1A1A" stroke-width="2"/>'
             f'<rect x="150" y="100" width="20" height="25" fill="#FFD93D" stroke="#1A1A1A" stroke-width="2"/>'
             f'</g>')
    # Zukunft: Sci-Fi Turm
    c.append(f'<g transform="translate(914,260)">'
             f'<rect x="80" y="100" width="200" height="160" rx="10" fill="#546E7A" stroke="#1A1A1A" stroke-width="3"/>'
             f'<rect x="100" y="20" width="160" height="80" rx="10" fill="#37474F" stroke="#1A1A1A" stroke-width="3"/>'
             f'<circle cx="180" cy="60" r="20" fill="#4DD0E1" stroke="#1A1A1A" stroke-width="2.5"/>'
             f'<line x1="180" y1="100" x2="180" y2="-40" stroke="#1A1A1A" stroke-width="4"/>'
             f'<circle cx="180" cy="-45" r="8" fill="#FF1744" stroke="#1A1A1A" stroke-width="2"/>'
             f'<rect x="120" y="130" width="30" height="20" fill="#4DD0E1" stroke="#1A1A1A" stroke-width="2"/>'
             f'<rect x="210" y="130" width="30" height="20" fill="#4DD0E1" stroke="#1A1A1A" stroke-width="2"/>'
             f'<line x1="180" y1="-40" x2="350" y2="180" stroke="#4DD0E1" stroke-width="3" opacity="0.8"/>'
             f'<circle cx="350" cy="180" r="6" fill="#FF1744" stroke="#1A1A1A" stroke-width="2"/>'
             f'</g>')
    # Pfeile zwischen den Epochen
    for ax in [420, 847]:
        c.append(f'<path d="M{ax},360 L{ax+25},360 M{ax+18},353 L{ax+25},360 L{ax+18},367" stroke="#1A1A1A" stroke-width="4" fill="none" stroke-linecap="round"/>')
    c.append(f'<text x="640" y="680" text-anchor="middle" font-family="Arial Black, sans-serif" font-size="36" font-weight="900" fill="#1A1A1A">⏳ DIE ZEITREISE ⏳</text>')
    return svg_wrap("\n".join(c), SKY_SUNSET)

# ---------- 4. Kampf: Turm schießt, Stein rollt Hang, Explosion ----------
def scene_kampf():
    c = []
    # Hügeliger Hintergrund
    c.append(f'<path d="M0,500 Q300,350 640,450 Q1000,550 1280,420 L1280,720 L0,720 Z" fill="#7CB87C" {outline_attrs(3)}/>')
    c.append(f'<path d="M0,500 Q300,350 640,450 L640,720 L0,720 Z" fill="#8BC34A" {outline_attrs(2)}/>')
    # Hang links oben
    c.append(f'<path d="M0,200 Q150,250 250,400 L0,500 Z" fill="#795548" {outline_attrs(3)}/>')
    # Großer Stein rollt den Hang hinunter
    c.append(f'<g transform="translate(180,380) rotate(-15)">'
             f'<circle cx="0" cy="0" r="35" fill="#9E9E9E" {outline_attrs(4)}/>'
             f'<circle cx="-10" cy="-8" r="8" fill="#757575" stroke="none"/>'
             f'<circle cx="12" cy="10" r="6" fill="#616161" stroke="none"/>'
             f'</g>')
    # Bewegungslinien Stein
    c.append(f'<path d="M120,350 Q150,370 145,405" stroke="#1A1A1A" stroke-width="2" fill="none" stroke-dasharray="5,5" opacity="0.5"/>')
    # Turm rechts
    c.append(f'<g transform="translate(950,300)">'
             f'<rect x="-40" y="-160" width="80" height="160" fill="#78909C" {outline_attrs(4)}/>'
             f'<rect x="-50" y="-185" width="100" height="30" fill="#546E7A" {outline_attrs(4)}/>'
             f'<path d="M-50,-185 L-25,-205 L0,-185 L25,-205 L50,-185 Z" fill="#37474F" {outline_attrs(3)}/>'
             f'<rect x="-10" y="-130" width="20" height="25" fill="#263238" {outline_attrs(2)}/>'
             f'</g>')
    # Pfeil fliegt vom Turm
    c.append(f'<g transform="translate(700,250) rotate(20)">'
             f'<line x1="0" y1="0" x2="80" y2="0" stroke="#5D4037" stroke-width="5" stroke-linecap="round"/>'
             f'<path d="M80,0 L65,-8 L65,8 Z" fill="#1A1A1A"/>'
             f'<path d="M0,0 L-15,-6 L-15,6 Z" fill="#E53935"/>'
             f'</g>')
    # Explosion unten
    c.append(f'<g transform="translate(400,600)">'
             f'<path d="M0,0 L-30,-20 L-15,-35 L-25,-50 L0,-40 L15,-55 L25,-35 L40,-40 L30,-20 L45,-10 L20,-5 L25,10 L0,5 L-15,15 L-25,5 Z" fill="#FF6F00" {outline_attrs(3)}/>'
             f'<path d="M0,0 L-15,-10 L-8,-18 L-12,-25 L0,-20 L8,-28 L12,-18 L20,-20 L15,-10 L25,-5 L10,-2 L12,5 L0,2 L-8,8 L-12,2 Z" fill="#FFD93D" stroke="#1A1A1A" stroke-width="1.5"/>'
             f'</g>')
    # Zombies im Zielbereich
    for i, (zx, zy) in enumerate([(350, 620), (420, 630), (460, 610)]):
        c.append(f'<g transform="translate({zx},{zy}) scale(0.9)">'
                 f'<ellipse cx="0" cy="-20" rx="12" ry="14" fill="#7CB342" {outline_attrs(2.5)}/>'
                 f'<circle cx="-4" cy="-22" r="2.5" fill="#FF1744"/><circle cx="4" cy="-22" r="2.5" fill="#FF1744"/>'
                 f'<rect x="-9" y="-8" width="18" height="16" rx="3" fill="#558B2F" {outline_attrs(2.5)}/>'
                 f'</g>')
    # Kampfwolke
    c.append(f'<text x="640" y="60" text-anchor="middle" font-family="Arial Black, sans-serif" font-size="40" font-weight="900" fill="#E53935" stroke="#1A1A1A" stroke-width="2" paint-order="stroke">KAMPF! TURM + PHYSIK-FALLE</text>')
    return svg_wrap("\n".join(c), SKY_DAY)

# ---------- 5. Vogtland Panorama ----------
def scene_panorama():
    c = []
    # Morgenhimmel
    c.append(f'<circle cx="640" cy="200" r="60" fill="#FFF176" {outline_attrs(4)} opacity="0.9"/>')
    # Bergketten (Vogtland-typisch)
    far = ["#5C8A5C", "#6B9E6B", "#7CB87C"]
    for layer, (y, color) in enumerate(zip([300, 380, 460], far)):
        pts = f"M0,{y} " + " ".join(f"L{x},{y - 60 - (i%3)*40} " for i, x in enumerate(range(100, 1300, 150))) + f"L1280,{y} L1280,720 L0,720 Z"
        c.append(f'<path d="{pts}" fill="{color}" {outline_attrs(3)} opacity="{0.7 + layer*0.15}"/>')
    # Tal mit Dorf
    c.append(f'<path d="M0,550 Q400,500 640,540 Q900,580 1280,520 L1280,720 L0,720 Z" fill="#AED581" {outline_attrs(3)}/>')
    # Fluss
    c.append(f'<path d="M0,650 Q300,620 640,650 Q1000,680 1280,640 L1280,690 Q1000,720 640,695 Q300,670 0,700 Z" fill="#4FC3F7" {outline_attrs(3)}/>')
    # Häuser im Tal
    for i, (hx, hy) in enumerate([(200, 570), (280, 580), (360, 565), (550, 585), (700, 575), (820, 590), (950, 570), (1100, 585)]):
        wall = ["#D4A574", "#C9A0DC", "#FFB74D", "#AED581"][i % 4]
        c.append(f'<g transform="translate({hx},{hy}) scale(0.7)">'
                 f'<rect x="-35" y="-55" width="70" height="55" fill="{wall}" {outline_attrs(2.5)}/>'
                 f'<path d="M-40,-55 L0,-85 L40,-55 Z" fill="#B71C1C" {outline_attrs(2.5)}/>'
                 f'<rect x="-10" y="-25" width="20" height="25" fill="#5D4037" {outline_attrs(2)}/>'
                 f'</g>')
    # Kirche
    c.append(f'<g transform="translate(640,600) scale(0.8)">'
             f'<rect x="-20" y="-70" width="40" height="70" fill="#ECEFF1" {outline_attrs(2.5)}/>'
             f'<rect x="-10" y="-110" width="20" height="40" fill="#B0BEC5" {outline_attrs(2.5)}/>'
             f'<path d="M-14,-110 L0,-135 L14,-110 Z" fill="#37474F" {outline_attrs(2)}/>'
             f'</g>')
    # Titel
    c.append(f'<text x="640" y="80" text-anchor="middle" font-family="Arial Black, sans-serif" font-size="48" font-weight="900" fill="white" stroke="#1A1A1A" stroke-width="2.5" paint-order="stroke">DAS VOGTLAND</text>')
    c.append(f'<text x="640" y="120" text-anchor="middle" font-family="Arial, sans-serif" font-size="20" fill="white" stroke="#1A1A1A" stroke-width="1" paint-order="stroke">Echte Orte. Echte Schlachten. 🏰</text>')
    return svg_wrap("\n".join(c), SKY_DAY)

# ---------- 6. HUD / UI Konzept ----------
def scene_hud():
    c = []
    # Hintergrund: Spielszene leicht angedeutet
    c.append(f'<rect width="{W}" height="{H}" fill="#87CEEB"/>')
    c.append(f'<path d="M0,400 L1280,350 L1280,720 L0,720 Z" fill="#7CB87C" {outline_attrs(3)}/>')
    # HUD Panel oben links
    c.append(f'<g transform="translate(20,20)">'
             f'<rect x="0" y="0" width="280" height="180" rx="12" fill="#1A1A1A" opacity="0.75" stroke="#FFD93D" stroke-width="3"/>'
             f'<text x="15" y="35" font-family="Arial Black, sans-serif" font-size="18" fill="#FFD93D">💰 Gold: 347</text>'
             f'<text x="15" y="65" font-family="Arial Black, sans-serif" font-size="18" fill="#FF5252">❤️ Leben: 18</text>'
             f'<text x="15" y="95" font-family="Arial Black, sans-serif" font-size="18" fill="#448AFF">🌊 Welle: 5/20</text>'
             f'<text x="15" y="125" font-family="Arial Black, sans-serif" font-size="18" fill="#76FF03">⭐ Skillpunkte: 12</text>'
             f'<text x="15" y="155" font-family="Arial Black, sans-serif" font-size="18" fill="#B0BEC5">🪵 Holz: 8  🪨 Stein: 5  ⚙️ Eisen: 2</text>'
             f'</g>')
    # Turm-Auswahl unten
    icons = ["🏹", "💣", "❄️", "🔮", "⚔️", "🔫", "🛡️", "🏗️"]
    icon_svg = "".join(
        f'<g transform="translate({20+i*75},12)"><rect x="0" y="0" width="60" height="56" rx="8" fill="#37474F" stroke="#448AFF" stroke-width="2"/><text x="30" y="35" text-anchor="middle" font-size="28">{icon}</text></g>'
        for i, icon in enumerate(icons)
    )
    c.append(
        f'<g transform="translate(340,620)">'
        f'<rect x="0" y="0" width="600" height="80" rx="12" fill="#1A1A1A" opacity="0.75" stroke="#448AFF" stroke-width="3"/>'
        f'{icon_svg}'
        f'</g>'
    )
    # Turm-Info rechts
    c.append(f'<g transform="translate(980,20)">'
             f'<rect x="0" y="0" width="280" height="220" rx="12" fill="#1A1A1A" opacity="0.75" stroke="#76FF03" stroke-width="3"/>'
             f'<text x="15" y="35" font-family="Arial Black, sans-serif" font-size="20" fill="#76FF03">Armbrust-Turm Lv.2</text>'
             f'<text x="15" y="65" font-family="Arial, sans-serif" font-size="15" fill="white">Schaden: 25 → 35</text>'
             f'<text x="15" y="90" font-family="Arial, sans-serif" font-size="15" fill="white">Reichweite: 8m → 10m</text>'
             f'<text x="15" y="115" font-family="Arial, sans-serif" font-size="15" fill="white">Feuerrate: 1.5/s</text>'
             f'<rect x="15" y="140" width="120" height="30" rx="6" fill="#2E7D32" stroke="#76FF03" stroke-width="2"/>'
             f'<text x="75" y="161" text-anchor="middle" font-family="Arial, sans-serif" font-size="14" fill="white">⬆ Upgraden (3⭐)</text>'
             f'<rect x="145" y="140" width="120" height="30" rx="6" fill="#B71C1C" stroke="#FF5252" stroke-width="2"/>'
             f'<text x="205" y="161" text-anchor="middle" font-family="Arial, sans-serif" font-size="14" fill="white">Verkaufen</text>'
             f'<text x="15" y="200" font-family="Arial, sans-serif" font-size="13" fill="#B0BEC5">Nächster Skill: +10 Schaden</text>'
             f'</g>')
    # Wellen-Vorschau oben Mitte
    c.append(f'<g transform="translate(480,20)">'
             f'<rect x="0" y="0" width="320" height="50" rx="10" fill="#1A1A1A" opacity="0.75" stroke="#FF9800" stroke-width="2"/>'
             f'<text x="160" y="32" text-anchor="middle" font-family="Arial Black, sans-serif" font-size="18" fill="#FF9800">⏱️ Nächste Welle in 23s</text>'
             f'</g>')
    # Tag-Nacht Anzeige
    c.append(f'<g transform="translate(1100,280)">'
             f'<circle cx="0" cy="0" r="25" fill="#FFD93D" stroke="#1A1A1A" stroke-width="2.5"/>'
             f'<text x="0" y="50" text-anchor="middle" font-family="Arial, sans-serif" font-size="14" fill="white" stroke="#1A1A1A" paint-order="stroke">☀️ Tag 14:32</text>'
             f'</g>')
    c.append(f'<text x="640" y="700" text-anchor="middle" font-family="Arial Black, sans-serif" font-size="28" font-weight="900" fill="white" stroke="#1A1A1A" stroke-width="2" paint-order="stroke">HUD KONZEPT – Comic-Style</text>')
    return svg_wrap("\n".join(c))

if __name__ == "__main__":
    print("Generiere Vision-Concept-Art...")
    save("vision-adorf-tag", scene_adorf_tag())
    save("vision-nacht", scene_nacht())
    save("vision-zeitreise", scene_zeitreise())
    save("vision-kampf", scene_kampf())
    save("vision-panorama", scene_panorama())
    save("vision-hud", scene_hud())
    print(f"Fertig! Bilder in {OUT}")
