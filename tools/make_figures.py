#!/usr/bin/env python3
"""Platzhalter-Figuren Runner, Tank und Verteidiger auf Basis des CSG-Zombies."""
import numpy as np
from PIL import Image, ImageDraw, ImageFont
import make_zombie_model as zm
import make_zombie_csg as csg
from make_zombie_csg import add, cut, ball, cone, box, ROOT

BASE_OPS, BASE_POS, BASE_POSE = list(csg.OPS), zm.POS.copy(), zm.pose
rot, IDX = zm.rot, zm.IDX
csg.MAT.update({"gesicht":(.80,.55,.40), "tunika":(.12,.26,.50), "stahl":(.58,.62,.68), "holz":(.42,.27,.13)})

def use(pose, anim, dur, scale=(1,1,1), ops=None, remap={}):
    """Figur einstellen: Skelett und Körper skalieren, Bewegung wählen."""
    s = np.array(scale, float)
    zm.POS[:] = BASE_POS * s                         # gleiches Array wie csg.POS
    zm.pose = csg.pose = pose
    csg.ANIM, csg.DUR = anim, dur
    csg.OPS.clear()
    for op, f, a, b, mat, joint, k in (BASE_OPS if ops is None else ops):
        csg.OPS.append((op, lambda p, f=f: f(p/s)*s.min(), a*s, b*s, remap.get(mat, mat), joint, k))

def base_pose(**angles):
    r = {n: rot() for n in IDX}
    for n, a in angles.items(): r[n] = rot(*a)
    return r

# ---------- Bewegungen ----------
def run(ph):
    w = 2*np.pi*ph; s, c = np.sin(w), np.cos(w)
    r = base_pose(spine=(.55,-.18*s,0), head=(-.45,0,.10), arm_l=(.55+.55*s,0,-.12), arm_r=(.55-.55*s,0,.12),
                  fore_l=(-.9,0,0), fore_r=(-.9,0,0), leg_l=(-.25-.85*s,0,0), leg_r=(-.25+.85*s,0,0),
                  shin_l=(.2+1.2*max(0,c),0,0), shin_r=(.2+1.2*max(0,-c),0,0))
    return r, np.array([0, .06*abs(c)-.07, 0])

def stomp(ph):
    w = 2*np.pi*ph; s, c = np.sin(w), np.cos(w)
    r = base_pose(hips=(0,.10*s,.08*s), spine=(.20,-.12*s,-.08*s), head=(-.08,0,.05*s),
                  arm_l=(-.25+.35*s,0,.22), arm_r=(-.25-.35*s,0,-.22), fore_l=(-.45,0,0), fore_r=(-.45,0,0),
                  leg_l=(-.34*s,0,.05), leg_r=(.34*s,0,-.05), shin_l=(.1+.6*max(0,c),0,0), shin_r=(.1+.6*max(0,-c),0,0))
    return r, np.array([.04*s, .03*np.cos(2*w)-.02, 0])

def thrust(ph):
    k = max(0, np.sin(2*np.pi*ph))**2                # 0 = Deckung, 1 = Speerstoß
    arm, lean = .45-.65*k, .06+.20*k
    r = base_pose(spine=(lean,-.35+.6*k,0), head=(-lean*.6,.30-.5*k,0), arm_r=(arm,0,.06), fore_r=(-(arm+lean)+.02,0,0),
                  arm_l=(-.40,0,-.10), fore_l=(-.45,0,0), leg_l=(-.34-.18*k,0,.04), leg_r=(.24,0,-.04),
                  shin_l=(.28+.2*k,0,0), shin_r=(.12,0,0))
    return r, np.array([0, -.06-.02*k, .12*k])

# ---------- Verteidiger ----------
def disc(c, n, radius, thick):
    c, n = np.array(c, float), np.array(n, float); n /= np.linalg.norm(n)
    def f(p):
        a = (p-c) @ n
        q = np.stack([np.linalg.norm(p-c - a[...,None]*n, axis=-1) - radius, np.abs(a) - thick], -1)
        return np.linalg.norm(np.maximum(q,0), axis=-1) + np.minimum(q.max(-1), 0) - .006
    return f, c-radius-thick, c+radius+thick

def defender():
    csg.OPS.clear()
    add("hose","hips", ball((0,.93,0), (.16,.11,.12)))
    add("tunika","spine", cone((0,1.00,0), (0,1.24,.01), .135, .15), .05)
    add("tunika","spine", ball((0,1.31,.01), (.21,.19,.135)), .06)
    add("tunika","spine", cone((-.19,1.42,0), (.19,1.42,0), .085), .05)
    add("tunika","hips", cone((0,.99,0), (0,.78,0), .15, .175), .02)        # Waffenrock
    cut("tunika", box((0,.80,.18), (.035,.20,.10)))
    add("leder","hips", box((0,1.0,0), (.32,.06,.27), .03))
    add("metall","hips", box((0,1.0,.142), (.07,.065,.022)))
    for y in (1.36,1.28): add("metall","spine", ball((0,y,.142), .022))
    add("gesicht","spine", cone((0,1.45,.02), (0,1.60,.045), .062, .056), .02)
    add("gesicht","head", ball((0,1.71,.055), (.108,.128,.115)), .01)
    add("gesicht","head", cone((0,1.66,.08), (0,1.625,.11), .08, .055), .03)
    add("gesicht","head", cone((0,1.718,.165), (0,1.678,.188), .014, .021), .012)
    for x in (-.043,.043):
        cut("gesicht", ball((x,1.718,.172), (.026,.018,.024)))
        add("zahn","head", ball((x,1.716,.148), .018)); add("pupille","head", ball((x,1.716,.166), .008))
        add("haar","head", cone((x-.025,1.748,.162), (x+.025,1.748,.162), .010))
    add("haar","head", ball((0,1.645,.135), (.072,.038,.04)), .01)          # Bart
    cut("haar", box((0,1.662,.175), (.055,.012,.04)))
    add("stahl","head", ball((0,1.80,.045), (.138,.105,.145)))              # Helm
    add("stahl","head", disc((0,1.772,.05), (0,1,-.08), .165, .010))
    add("stahl","head", cone((0,1.89,.045), (0,1.945,.045), .022, .004), .012)
    for side, s in (("l",1), ("r",-1)):
        a, f, t, u = f"arm_{side}", f"fore_{side}", f"leg_{side}", f"shin_{side}"
        add("stahl",a, ball((s*.265,1.43,0), (.105,.085,.10)), .008)
        add("tunika",a, cone((s*.23,1.42,0), (s*.325,1.17,0), .072, .058), .02)
        add("gesicht",a, cone((s*.32,1.21,0), (s*.33,1.13,0), .046), .008)
        add("leder",f, cone((s*.33,1.13,0), (s*.355,.85,0), .056, .042), .012)
        add("gesicht",f, ball((s*.36,.775,.008), (.040,.055,.048)), .012)
        add("hose",t, cone((s*.095,.90,0), (s*.128,.50,0), .095, .070), .025)
        add("leder",u, cone((s*.128,.52,0), (s*.14,.08,0), .074, .062), .012)
        add("leder",u, cone((s*.14,.06,.02), (s*.14,.052,.16), .064, .056), .025)
        add("stahl",u, ball((s*.128,.52,.055), (.052,.06,.038)), .004)
    add("holz","fore_r", cone((-.385,.775,-.55), (-.385,.775,.95), .021))   # Speer
    add("stahl","fore_r", cone((-.385,.775,.94), (-.385,.775,1.02), .030, .048), .004)
    add("stahl","fore_r", cone((-.385,.775,1.02), (-.385,.775,1.19), .048, .003), .004)
    n = np.array((0,-np.sin(.85),np.cos(.85))); c = np.array((.40,.86,.085))  # Rundschild
    add("holz","fore_l", disc(c, n, .25, .016))
    for i in range(20):
        w = 2*np.pi*i/20
        q = lambda a: c + .25*(np.cos(a)*np.array((1,0,0)) + np.sin(a)*np.cross(n,(1,0,0)))
        add("stahl","fore_l", cone(q(w), q(w+2*np.pi/20), .020))
    add("stahl","fore_l", ball(c+n*.025, .068))
    return list(csg.OPS)

def tank_extras():
    add("haut","spine", ball((0,1.20,.11), (.29,.27,.24)), .08)             # Wanst
    cut("fleisch", ball((-.09,1.18,.35), (.075,.10,.06)))
    for x in (-.34,.34): add("faeule","spine", ball((x,1.63,-.02), (.20,.15,.17)), .06)
    for x, side in ((.51,"l"), (-.51,"r")):
        add("haut",f"fore_{side}", ball((x,.86,.02), (.13,.14,.13)), .035)   # Riesenfäuste
        add("metall",f"fore_{side}", cone((x*.985,.99,0), (x*.99,.95,0), .105), .006)
    for x, y, z in ((-.40,1.76,-.02), (.38,1.77,0), (.30,1.71,-.14)):
        add("knochen","spine", cone((x,y-.06,z), (x*1.15,y+.11,z-.04), .035, .004), .01)

def turn(m, ph, yaw, size):
    return csg.render(m, ph, yaw, size, (.90, 2.65, .0))

if __name__ == "__main__":
    csg.LO, csg.HI = [-.85,-.06,-.75], [.85,2.35,1.30]
    figures = []
    for key, label in (("runner","Runner"), ("tank","Tank"), ("verteidiger","Verteidiger")):
        if key == "runner":
            use(run, "run", .7, (.82,.97,.85), remap={"hemd":"haut", "leder":"hose", "metall":"hose"})
        elif key == "tank":
            use(stomp, "walk", 1.8, (1.40,1.10,1.40)); tank_extras()
        else:
            use(thrust, "attack", 1.1, ops=defender())
        meshes = []
        for suffix, h in (("", .012), ("_lod1", .024)):
            m = csg.build(h); meshes.append(m)
            path = ROOT/f"assets/models/{key}{suffix}.glb"
            csg.write_glb(path, *m); print(path.name, len(m[2]))
        figures.append((label, meshes[0], zm.pose, zm.POS.copy()))

    def frame(fig, ph, yaw, size):
        _, m, pose, pos = fig
        zm.POS[:] = pos; zm.pose = csg.pose = pose
        return turn(m, ph, yaw, size)
    font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", 28)
    sheet = Image.new("RGB", (1800,1500), (24,20,28)); d = ImageDraw.Draw(sheet)
    for i, fig in enumerate(figures):
        for row, (yaw, ph) in enumerate(((-.35,.0), (-1.25,.22))):
            sheet.paste(frame(fig, ph, yaw, (600,700)), (i*600, row*750))
        d.text((i*600+300, 1475), fig[0], font=font, fill=(235,215,170), anchor="mm")
        d.text((i*600+300, 725), fig[0], font=font, fill=(235,215,170), anchor="mm")
    sheet.save(ROOT/"docs/images/vision/modell-figuren.png")
    frames = []
    for k in range(32):                               # je Figur ganze Zyklen
        img = Image.new("RGB", (1020,480), (24,20,28))
        for i, (fig, cycles) in enumerate(zip(figures, (3,1,2))):
            img.paste(frame(fig, (k*cycles/32) % 1, -.95, (340,480)), (i*340, 0))
        frames.append(img)
    frames[0].save(ROOT/"docs/images/vision/modell-figuren.gif", save_all=True, append_images=frames[1:], duration=70, loop=0)
