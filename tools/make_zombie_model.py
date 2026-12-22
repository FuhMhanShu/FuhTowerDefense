#!/usr/bin/env python3
"""Low-Poly-Testzombie: GLB mit Skelett und Laufzyklus, dazu Vorschaubild und GIF.
Braucht nur numpy und Pillow."""
import json, struct
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
rng = np.random.default_rng(3)

# --- Skelett: Name, Eltern, Weltposition in Ruhe (Meter, Blick nach +Z) ---
J = [("hips",None,(0,.92,0)), ("spine","hips",(0,1.08,0)), ("head","spine",(0,1.52,.06)),
     ("arm_l","spine",(.27,1.42,0)), ("fore_l","arm_l",(.33,1.13,0)),
     ("arm_r","spine",(-.27,1.42,0)), ("fore_r","arm_r",(-.33,1.13,0)),
     ("leg_l","hips",(.12,.90,0)), ("shin_l","leg_l",(.13,.49,0)),
     ("leg_r","hips",(-.12,.90,0)), ("shin_r","leg_r",(-.13,.49,0))]
IDX = {j[0]: i for i, j in enumerate(J)}
POS = np.array([j[2] for j in J], float)

MAT = {"haut":(.40,.52,.30), "hemd":(.33,.19,.11), "hose":(.12,.14,.19), "schuh":(.07,.05,.04),
       "haar":(.09,.07,.05), "wunde":(.38,.03,.03), "auge":(1.0,.55,.05), "zahn":(.75,.70,.50)}
tris = {m: [] for m in MAT}   # (3 Punkte, Gelenk)

def quad(m, j, a, b, c, d):
    tris[m] += [((a,b,c), IDX[j]), ((a,c,d), IDX[j])]

def tube(m, j, a, b, ra, rb, n=7, squash=1.0, jitter=.006):
    """Vieleck-Prisma von a nach b mit Deckeln, Flächen nach außen."""
    a, b = np.array(a, float), np.array(b, float)
    u = (b - a) / np.linalg.norm(b - a)
    s = np.cross(u, (0,0,1) if abs(u[2]) < .9 else (1,0,0)); s /= np.linalg.norm(s)
    t = np.cross(u, s)
    def ring(p, r):
        out = []
        for i in range(n):
            w = 2*np.pi*(i+.5)/n
            v = s*np.cos(w) + t*np.sin(w); v = v*np.array([1,1,squash])
            out.append(p + v*r + rng.normal(0, jitter, 3))
        return out
    A, B = ring(a, ra), ring(b, rb)
    for i in range(n):
        k = (i+1) % n
        quad(m, j, A[i], A[k], B[k], B[i])
        tris[m].append(((a, A[k], A[i]), IDX[j])); tris[m].append(((b, B[i], B[k]), IDX[j]))

def box(m, j, c, size):
    x, y, z = np.array(size)/2
    p = [np.array(c) + (i*x, k*y, l*z) for i in (-1,1) for k in (-1,1) for l in (-1,1)]
    for f in ((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)):
        quad(m, j, *[p[i] for i in f])

# Rumpf
tube("hose","hips", (0,.84,0), (0,1.04,0), .17, .16, 8, .7)
tube("hemd","spine", (0,1.00,0), (0,1.22,.02), .16, .19, 8, .65)
tube("hemd","spine", (0,1.22,.02), (0,1.48,.03), .19, .24, 8, .65)
tube("haut","spine", (0,1.47,.03), (0,1.56,.06), .07, .065, 7)
box("wunde","spine", (.07,1.20,.125), (.09,.13,.02))
for k in range(3): box("zahn","spine", (.07,1.16+k*.04,.137), (.08,.012,.008))
for x in (-.11,-.03,.05,.12): box("hemd","spine", (x,.99-rng.uniform(0,.04),.11), (.05,.10,.015))
# Kopf
tube("haut","head", (0,1.54,.07), (0,1.66,.09), .09, .135, 8)
tube("haut","head", (0,1.66,.09), (0,1.82,.07), .135, .10, 8)
tube("haar","head", (0,1.77,.05), (0,1.855,.04), .125, .06, 8, 1.0, .014)
for x in (-.05,.05):
    box("haar","head", (x,1.71,.198), (.062,.05,.02))
    box("auge","head", (x,1.705,.212), (.034,.024,.012))
box("wunde","head", (0,1.615,.19), (.095,.045,.02))
for x in (-.03,0,.03): box("zahn","head", (x,1.627,.203), (.018,.022,.008))
# Arme und Beine
for side, s in (("l",1), ("r",-1)):
    tube("hemd", f"arm_{side}", (s*.23,1.44,0), (s*.31,1.26,0), .085, .068)
    tube("haut", f"arm_{side}", (s*.31,1.26,0), (s*.33,1.12,0), .058, .050)
    tube("haut", f"fore_{side}", (s*.33,1.14,0), (s*.355,.86,0), .055, .038)
    tube("haut", f"fore_{side}", (s*.355,.87,0), (s*.36,.78,.01), .050, .040, 6, .6)
    for k in (-1,0,1):
        tube("haut", f"fore_{side}", (s*.36+k*.028,.79,.01), (s*.365+k*.035,.70,.04), .014, .006, 4)
    tube("hose", f"leg_{side}", (s*.11,.92,0), (s*.13,.47,0), .10, .072)
    tube("hose", f"shin_{side}", (s*.13,.51,0), (s*.14,.12 if s>0 else .20,0), .075, .058)
    if s < 0: tube("haut", "shin_r", (-.138,.21,0), (-.14,.11,0), .05, .046)
    box("schuh", f"shin_{side}", (s*.14,.06,.055), (.13,.12,.26))

# --- Animation: Schlurfgang, 1,2 s ---
def rot(x=0, y=0, z=0):
    def q(ax, a):
        v = np.zeros(4); v[ax] = np.sin(a/2); v[3] = np.cos(a/2); return v
    def mul(a, b):
        ax, ay, az, aw = a; bx, by, bz, bw = b
        return np.array([aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx,
                         aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz])
    return mul(mul(q(2,z), q(1,y)), q(0,x))

def pose(ph):
    """ph in 0..1. Winkel um X: positiv neigt nach hinten bei hängenden Gliedern."""
    w = 2*np.pi*ph
    s, c = np.sin(w), np.cos(w)
    r = {n: rot() for n in IDX}
    r["hips"] = rot(y=.07*s, z=.05*s)
    r["spine"] = rot(x=.26+.04*np.sin(2*w), y=-.10*s, z=-.04*s)
    r["head"] = rot(x=-.16+.05*np.sin(2*w+1), z=.16+.06*s)
    r["arm_l"] = rot(x=-1.45+.13*s, z=-.05)
    r["arm_r"] = rot(x=-1.05-.16*s, z=.08)
    r["fore_l"] = rot(x=-.18+.08*c)
    r["fore_r"] = rot(x=-.55-.10*c)
    r["leg_l"] = rot(x=-.48*s)
    r["leg_r"] = rot(x=.34*s)                       # rechtes Bein zieht nach
    r["shin_l"] = rot(x=.08+.75*max(0, c))
    r["shin_r"] = rot(x=.06+.38*max(0, -c))
    bob = .025*np.cos(2*w) - .02
    return r, np.array([.02*s, bob, 0])

def qmat(q):
    x, y, z, w = q
    return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)],
                     [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)],
                     [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])

def skin(ph):
    """Gelenkmatrizen (3x3, Verschiebung) für die Pose."""
    r, off = pose(ph); out = []
    for name, parent, _ in J:
        i = IDX[name]; R = qmat(r[name])
        if parent is None: out.append((R, POS[i] + off)); continue
        P, t = out[IDX[parent]]
        out.append((P @ R, t + P @ (POS[i] - POS[IDX[parent]])))
    return out

# --- GLB schreiben ---
def write_glb(path):
    blob = bytearray(); views = []; acc = []
    def add(arr, ctype, typ, target=None, minmax=False):
        while len(blob) % 4: blob.append(0)
        views.append({"buffer":0, "byteOffset":len(blob), "byteLength":arr.nbytes, **({"target":target} if target else {})})
        blob.extend(arr.tobytes())
        a = {"bufferView":len(views)-1, "componentType":ctype, "count":len(arr), "type":typ}
        if minmax:
            m = arr.reshape(len(arr), -1); a["min"] = m.min(0).tolist(); a["max"] = m.max(0).tolist()
        acc.append(a); return len(acc)-1
    prims, mats = [], []
    for name, col in MAT.items():
        P = np.array([p for t, _ in tris[name] for p in t], np.float32)
        N = []
        for t, _ in tris[name]:
            n = np.cross(t[1]-t[0], t[2]-t[0]); n = n/(np.linalg.norm(n) or 1); N += [n]*3
        jt = np.zeros((len(P),4), np.uint8); jt[:,0] = np.repeat([j for _, j in tris[name]], 3)
        wt = np.zeros((len(P),4), np.float32); wt[:,0] = 1
        prims.append({"attributes":{"POSITION":add(P,5126,"VEC3",34962,True),
                                    "NORMAL":add(np.array(N,np.float32),5126,"VEC3",34962),
                                    "JOINTS_0":add(jt,5121,"VEC4",34962), "WEIGHTS_0":add(wt,5126,"VEC4",34962)},
                      "indices":add(np.arange(len(P),dtype=np.uint16),5123,"SCALAR",34963), "material":len(mats)})
        m = {"name":name, "pbrMetallicRoughness":{"baseColorFactor":[*col,1], "metallicFactor":0, "roughnessFactor":.9}}
        if name == "auge": m["emissiveFactor"] = list(col)
        mats.append(m)
    nodes = []
    for name, parent, _ in J:
        local = POS[IDX[name]] - (POS[IDX[parent]] if parent else 0)
        kids = [i for i, j in enumerate(J) if j[1] == name]
        nodes.append({"name":name, "translation":local.tolist(), **({"children":kids} if kids else {})})
    ibm = np.array([np.array([1,0,0,0, 0,1,0,0, 0,0,1,0, -p[0],-p[1],-p[2],1], np.float32) for p in POS])
    frames = 25
    times = np.linspace(0, 1.2, frames, dtype=np.float32)
    poses = [pose(k/(frames-1)) for k in range(frames)]
    tin = add(times,5126,"SCALAR",minmax=True)
    samplers, channels = [], []
    def channel(node, path_, data, typ):
        samplers.append({"input":tin, "output":add(data,5126,typ), "interpolation":"LINEAR"})
        channels.append({"sampler":len(samplers)-1, "target":{"node":node, "path":path_}})
    for name, i in IDX.items():
        channel(i, "rotation", np.array([p[0][name] for p in poses], np.float32), "VEC4")
    channel(0, "translation", np.array([POS[0]+p[1] for p in poses], np.float32), "VEC3")
    nodes.append({"name":"zombie", "mesh":0, "skin":0})
    doc = {"asset":{"version":"2.0", "generator":"tools/make_zombie_model.py"},
           "scene":0, "scenes":[{"nodes":[0, len(nodes)-1]}], "nodes":nodes,
           "meshes":[{"name":"zombie", "primitives":prims}], "materials":mats,
           "skins":[{"joints":list(range(len(J))), "skeleton":0, "inverseBindMatrices":add(ibm,5126,"MAT4")}],
           "animations":[{"name":"walk", "samplers":samplers, "channels":channels}],
           "accessors":acc, "bufferViews":views, "buffers":[{"byteLength":len(blob)}]}
    js = json.dumps(doc, separators=(",",":")).encode(); js += b" "*(-len(js) % 4)
    blob.extend(b"\0"*(-len(blob) % 4))
    path.write_bytes(struct.pack("<4sII", b"glTF", 2, 28+len(js)+len(blob))
                     + struct.pack("<I4s", len(js), b"JSON") + js
                     + struct.pack("<I4s", len(blob), b"BIN\0") + blob)

# --- Vorschau: einfacher Rasterizer mit Tiefenpuffer ---
def render(ph, yaw, size=(600,800), ss=2):
    W, H = size[0]*ss, size[1]*ss
    M = skin(ph)
    cy, sy = np.cos(yaw), np.sin(yaw); p = .16
    cam = np.array([[1,0,0],[0,np.cos(p),-np.sin(p)],[0,np.sin(p),np.cos(p)]]) @ np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])
    light = np.array([-.45,.65,.6]); light /= np.linalg.norm(light)
    back = np.array([.75,.25,-.6]); back /= np.linalg.norm(back)
    grad = np.linspace(0,1,H)[:,None,None]
    img = (np.array([44,40,62])*(1-grad) + np.array([120,82,70])*grad) * np.ones((1,W,1))
    z = np.full((H,W), -1e9)
    scale = H/2.25
    def proj(v): return np.stack([W/2 + v[:,0]*scale, H*.90 - v[:,1]*scale], 1)
    yy, xx = np.mgrid[0:H,0:W]
    d = np.hypot((xx-W/2)/(W*.28), (yy-H*.90)/(H*.035))
    img *= (1 - .5*np.clip(1.4-d, 0, 1))[...,None]
    for name, col in MAT.items():
        for t, j in tris[name]:
            R, o = M[j]
            V = np.array([R @ (q - POS[j]) + o for q in t]) @ cam.T
            n = np.cross(V[1]-V[0], V[2]-V[0]); n /= (np.linalg.norm(n) or 1)
            if n[2] <= 0: continue
            P = proj(V)
            x0, y0 = np.maximum(np.floor(P.min(0)).astype(int), 0); x1, y1 = np.minimum(np.ceil(P.max(0)).astype(int), (W-1,H-1))
            if x1 < x0 or y1 < y0: continue
            gx, gy = np.meshgrid(np.arange(x0,x1+1)+.5, np.arange(y0,y1+1)+.5)
            (ax,ay),(bx,by),(cx,cy_) = P
            den = (by-cy_)*(ax-cx) + (cx-bx)*(ay-cy_)
            if abs(den) < 1e-9: continue
            u = ((by-cy_)*(gx-cx) + (cx-bx)*(gy-cy_))/den; v = ((cy_-ay)*(gx-cx) + (ax-cx)*(gy-cy_))/den
            depth = u*V[0,2] + v*V[1,2] + (1-u-v)*V[2,2]
            sub = z[y0:y1+1, x0:x1+1]
            hit = (u >= -1e-6) & (v >= -1e-6) & (u+v <= 1+1e-6) & (depth > sub)
            dif = max(0, n @ light)
            lv = .42 + (.0 if dif < .25 else .38 if dif < .7 else .68)     # Cel-Shading in Stufen
            c = np.array(col)**(1/1.6)*255*lv + max(0, n @ back)*np.array([95,50,25])
            if name == "auge": c = np.array([255,190,40])
            sub[hit] = depth[hit]; img[y0:y1+1, x0:x1+1][hit] = np.clip(c, 0, 255)
    # Konturen aus Tiefensprüngen
    zz = np.where(z < -1e8, -5, z)
    edge = np.zeros((H,W), bool)
    for ax in (0,1):
        for s in (ss,-ss): edge |= (np.roll(zz, s, ax) - zz) > .045
    img[edge] = (18,12,14)
    return Image.fromarray(img.astype(np.uint8)).resize(size, Image.LANCZOS)

if __name__ == "__main__":
    glb = ROOT/"assets/models/zombie_test.glb"
    write_glb(glb)
    sheet = Image.new("RGB", (1800,860), (24,20,28))
    d = ImageDraw.Draw(sheet)
    f = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", 28)
    for i, (yaw, label) in enumerate([(0,"Vorne"), (-.75,"Schräg"), (-1.5708,"Seite")]):
        sheet.paste(render(.12, yaw), (i*600, 0)); d.text((i*600+300, 830), label, font=f, fill=(235,215,170), anchor="mm")
    sheet.save(ROOT/"docs/images/vision/modell-zombie-test.png")
    fr = [render(k/16, -.75, (360,480)) for k in range(16)]
    fr[0].save(ROOT/"docs/images/vision/modell-zombie-lauf.gif", save_all=True, append_images=fr[1:], duration=75, loop=0)
    print("Dreiecke:", sum(map(len, tris.values())), "Gelenke:", len(J), "GLB-Bytes:", glb.stat().st_size)
