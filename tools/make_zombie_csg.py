#!/usr/bin/env python3
"""CSG-Zombie: Abstandsfelder vereinigen/ausschneiden, vernetzen, an das Skelett binden.
Skelett und Laufzyklus kommen aus make_zombie_model.py. Braucht numpy, Pillow und gcc."""
import ctypes, json, struct, subprocess, tempfile
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from make_zombie_model import J, IDX, POS, pose, skin, ROOT

MAT = {"haut":(.43,.55,.32), "faeule":(.26,.33,.18), "hemd":(.36,.21,.12), "hose":(.13,.16,.23),
       "leder":(.10,.07,.05), "metall":(.55,.47,.25), "haar":(.08,.06,.04), "fleisch":(.36,.04,.04),
       "knochen":(.80,.73,.55), "zahn":(.78,.70,.45), "auge":(1.0,.62,.08), "pupille":(.20,.03,.0)}
OPS = []   # (add/sub, Abstandsfunktion, lo, hi, Material, Gelenk, Weichheit)

def add(mat, joint, prim, k=.0): OPS.append(("add", *prim, mat, joint, k))
def cut(mat, prim): OPS.append(("sub", *prim, mat, None, 0))

def ball(c, r):
    c = np.array(c, float); r = np.array(r if np.ndim(r) else (r,r,r), float)
    f = lambda p: (np.linalg.norm((p-c)/r, axis=-1) - 1) * r.min()
    return f, c-r, c+r
def cone(a, b, ra, rb=None):
    a, b = np.array(a, float), np.array(b, float); rb = ra if rb is None else rb
    def f(p):
        t = np.clip((p-a) @ (b-a) / ((b-a) @ (b-a)), 0, 1)
        return np.linalg.norm(p - a - t[...,None]*(b-a), axis=-1) - (ra + (rb-ra)*t)
    return f, np.minimum(a-ra, b-rb), np.maximum(a+ra, b+rb)
def box(c, s, r=.004):
    c, h = np.array(c, float), np.array(s, float)/2
    def f(p):
        q = np.abs(p-c) - (h-r)
        return np.linalg.norm(np.maximum(q,0), axis=-1) + np.minimum(q.max(-1), 0) - r
    return f, c-h, c+h

# ---------- Rumpf: Hemd ----------
add("hose","hips", ball((0,.93,0), (.165,.11,.12)))
add("hemd","spine", cone((0,1.02,0), (0,1.20,.01), .125, .14), .05)
add("hemd","spine", ball((0,1.30,.015), (.21,.19,.135)), .06)
add("hemd","spine", cone((-.19,1.42,.0), (.19,1.42,.0), .085), .05)
for x in (-.085,.085): add("hemd","spine", ball((x,1.33,.085), (.095,.075,.06)), .03)   # Brust
for x, y in ((-.10,1.20),(.02,1.13),(-.05,1.26)): cut("hemd", cone((x,y,.16), (x+.09,y+.035,.16), .016))  # Falten
cut("hemd", cone((0,1.45,.14), (0,1.33,.15), .028, .004))                                # Ausschnitt
# Offene Flanke mit Rippen und Wirbeln
cut("fleisch", ball((.10,1.22,.13), (.095,.125,.095)))
for k in range(4):
    y = 1.14 + k*.052
    add("knochen","spine", cone((.015,y-.012,.055), (.09,y+.006,.105), .013))
    add("knochen","spine", cone((.09,y+.006,.105), (.175,y-.01,.05), .013, .009), .008)
add("knochen","spine", cone((.02,1.10,.05), (.02,1.34,.06), .016), .008)
for x, y in ((.02,1.10),(.19,1.19),(.14,1.34),(.04,1.33)): cut("fleisch", ball((x,y,.125), .032))  # ausgefranst
# Flicken, Knöpfe, ausgefranster Saum, Gürtel
add("leder","spine", box((-.085,1.17,.112), (.07,.06,.016)))
for y in (1.30,1.23,1.16,1.09): add("knochen","spine", ball((-.018,y,.145 if y>1.2 else .128), .013))
add("leder","hips", cone((-.10,1.0,0), (.10,1.0,0), .065), .01)
add("leder","hips", box((0,.995,.0), (.30,.055,.23), .025))
add("metall","hips", box((0,.995,.118), (.075,.06,.022)))
cut("leder", box((0,.995,.135), (.04,.03,.03)))
for i, x in enumerate((-.14,-.085,-.02,.06,.125)):
    cut("hemd", cone((x,1.035+.012*(i%3),.15), (x+.012,1.10+.022*(i%2),.14), .022, .003))
# Hals mit Sehnen und Biss
add("haut","spine", cone((0,1.45,.02), (0,1.59,.06), .062, .055), .02)
for x in (-.035,.035): add("haut","spine", cone((x*.4,1.47,.075), (x*1.6,1.60,.075), .013), .012)
cut("fleisch", ball((-.062,1.535,.05), (.03,.035,.04)))
# ---------- Kopf ----------
add("haut","head", ball((0,1.73,.055), (.115,.135,.125)), .01)
add("haut","head", cone((0,1.66,.08), (0,1.615,.125), .085, .055), .03)                  # Kiefer
add("haut","head", cone((-.07,1.752,.155), (.07,1.752,.155), .030), .02)                 # Brauenwulst
for x in (-.072,.072): add("haut","head", ball((x,1.69,.135), (.034,.028,.032)), .018)   # Wangen
for x in (-.117,.117): add("haut","head", ball((x,1.715,.05), (.018,.038,.028)), .006)
cut("faeule", ball((.128,1.735,.05), .022))                                              # Ohr eingerissen
for x in (-.047,.047):
    cut("faeule", ball((x,1.722,.175), (.037,.029,.042)))
    add("auge","head", ball((x,1.718,.146), .022))
    add("pupille","head", ball((x*.96,1.718,.168), .008))
add("haut","head", cone((0,1.725,.172), (0,1.685,.198), .014, .022), .012)               # Nase
cut("fleisch", ball((.012,1.678,.20), (.014,.012,.02)))
cut("fleisch", box((0,1.632,.17), (.105,.05,.11), .02))                                  # Maul
for i, x in enumerate((-.039,-.020,.001,.022,.040)):
    if i != 3: add("zahn","head", cone((x,1.662,.165), (x,1.636,.170), .0095, .0045))
    if i != 1: add("zahn","head", cone((x+.006,1.600,.160), (x+.006,1.624,.166), .009, .0045))
cut("knochen", ball((-.085,1.805,.11), (.04,.032,.045)))                                 # Schädelwunde
# Haarbüschel
for x,y,z,dx,dy,dz in ((0,1.855,.06,.02,.035,.05), (.05,1.845,.04,.05,.02,.03), (.09,1.81,.02,.05,-.03,0),
                       (-.02,1.86,.0,-.03,.03,-.04), (.02,1.84,-.05,.02,0,-.07), (-.07,1.80,-.04,-.05,-.04,-.03),
                       (.07,1.77,-.05,.03,-.08,-.02), (-.01,1.78,-.075,0,-.09,-.02), (.035,1.85,.085,.01,-.005,.05)):
    add("haar","head", cone((x,y,z), (x+dx,y+dy,z+dz), .028, .006), .012)
# ---------- Arme und Hände ----------
for side, s in (("l",1), ("r",-1)):
    a, f = f"arm_{side}", f"fore_{side}"
    add("hemd",a, cone((s*.21,1.43,0), (s*.315,1.23,0), .082, .062), .035)
    for dx, dz in ((.0,.055),(.05,0),(0,-.055)):                                          # Ärmel zerrissen
        cut("hemd", cone((s*(.315+dx),1.205,dz), (s*(.30+dx*.6),1.285,dz*.8), .022, .002))
    add("haut",a, cone((s*.30,1.27,0), (s*.33,1.13,0), .048, .042), .008)
    add("haut",f, cone((s*.33,1.13,0), (s*.342,1.02,0), .052, .046), .02)
    add("haut",f, cone((s*.342,1.02,0), (s*.357,.83,0), .046, .027), .015)
    add("haut",f, ball((s*.36,.79,.006), (.030,.048,.046)), .012)
    for i, dz in enumerate((-.033,-.011,.011,.033)):
        m = (s*.366, .718 - (i in (1,2))*.012, dz*1.15+.012)
        add("haut",f, cone((s*.362,.775,dz+.006), m, .0115, .010), .006)
        add("haut",f, cone(m, (s*.350,.675 - (i in (1,2))*.012, dz*1.2+.038), .010, .007))
        add("leder",f, ball((s*.349,.668 - (i in (1,2))*.012, dz*1.2+.042), .0075))       # Krallen
    add("haut",f, cone((s*.345,.80,.035), (s*.33,.735,.07), .016, .010), .008)            # Daumen
# Rechter Unterarm: Fleischwunde mit zwei Knochen
cut("fleisch", box((-.35,.955,.04), (.10,.135,.065), .03))
for dx in (-.012,.014): add("knochen","fore_r", cone((-.342+dx,1.035,.012), (-.352+dx,.875,.012), .0095))
for y in (1.02,.89): cut("fleisch", ball((-.375,y,.04), .018))
# ---------- Beine ----------
for side, s in (("l",1), ("r",-1)):
    t, u = f"leg_{side}", f"shin_{side}"
    add("hose",t, cone((s*.095,.92,0), (s*.128,.50,0), .098, .068), .025)
    add("hose",u, cone((s*.128,.50,0), (s*.14,.14 if s>0 else .27,0), .070, .056), .012)
    for y in (.56,.47): cut("hose", cone((s*.07,y,.085), (s*.19,y+.018,.082), .012))
add("haut","shin_r", cone((-.136,.30,0), (-.14,.08,0), .046, .036), .006)
for i, (dx, dz) in enumerate(((-.04,.045),(0,.058),(.042,.045),(.05,-.02))):
    cut("hose", cone((-.138+dx,.255,dz), (-.138+dx*.8,.325+.02*(i%2),dz*.8), .022, .002))
# zerrissenes Knie links
cut("fleisch", ball((.135,.52,.082), (.046,.058,.04)))
add("knochen","shin_l", ball((.133,.515,.047), (.026,.030,.022)), .006)
# Stiefel links, nackter Fuß rechts
add("leder","shin_l", cone((.14,.21,0), (.14,.07,.005), .068, .066), .01)
add("leder","shin_l", cone((.14,.065,.02), (.14,.055,.15), .062, .055), .025)
add("faeule","shin_l", box((.14,.018,.065), (.14,.036,.27), .012))
add("metall","shin_l", box((.14,.15,.068), (.06,.025,.018)))
add("haut","shin_r", cone((-.14,.06,0), (-.14,.035,.12), .046, .035), .025)
for i, x in enumerate((-.175,-.152,-.130,-.108)):
    add("haut","shin_r", cone((x,.026,.12), (x-.004,.022,.175+i*.006), .0135, .011), .004)

# ---------- CSG auswerten ----------
def smin(a, b, k):
    if not k: return np.minimum(a, b)
    h = np.clip(.5 + .5*(b-a)/k, 0, 1)
    return b + (a-b)*h - k*h*(1-h)

def noise(p):
    x, y, z = p[...,0], p[...,1], p[...,2]
    return (np.sin(43*x+17*y) * np.sin(39*y-23*z) * np.sin(47*z+29*x))

LO, HI = [-.52,-.04,-.24], [.52,1.94,.34]      # Rechenraum
ANIM, DUR = "walk", 1.2
CLIPS = None                                   # [(Name, Dauer, Pose)]; None = nur ANIM

def mesh(h):
    """Surface Nets: eine Ecke je geschnittener Zelle, ein Viereck je geschnittener Kante."""
    lo = np.array(LO, float); hi = np.array(HI, float)
    ax = [np.arange(lo[i], hi[i], h, dtype=np.float32) for i in range(3)]
    D = np.full([len(a) for a in ax], 1.0, np.float32)
    for op, f, a, b, _, _, k in OPS:
        sl = tuple(slice(max(0, int((a[i]-k-3*h-lo[i])/h)), int((b[i]+k+3*h-lo[i])/h)+2) for i in range(3))
        P = np.stack(np.meshgrid(*[ax[i][sl[i]] for i in range(3)], indexing="ij"), -1)
        v = f(P)
        D[sl] = smin(D[sl], v, k) if op == "add" else np.maximum(D[sl], -v)
    n = np.array(D.shape); ins = D < 0
    acc = np.zeros(tuple(n-1)+(3,)); cnt = np.zeros(tuple(n-1))
    edges = []
    for d in range(3):
        e0 = [slice(None)]*3; e1 = [slice(None)]*3; e0[d] = slice(0,-1); e1[d] = slice(1,None)
        idx = np.argwhere(ins[tuple(e0)] != ins[tuple(e1)])
        step = np.eye(3, dtype=int)[d]
        va, vb = D[tuple(idx.T)], D[tuple((idx+step).T)]
        pt = lo + (idx + step*(va/(va-vb))[:,None])*h
        u, v = [i for i in range(3) if i != d]
        cells = []
        for du, dv in ((0,0),(1,0),(1,1),(0,1)):
            c = idx.copy(); c[:,u] -= du; c[:,v] -= dv
            np.add.at(acc, tuple(c.T), pt); np.add.at(cnt, tuple(c.T), 1); cells.append(c)
        edges.append(cells)
    vid = np.full(cnt.shape, -1); use = cnt > 0; vid[use] = np.arange(use.sum())
    V = acc[use] / cnt[use][:,None]
    F = []
    for c in edges:
        q = np.stack([vid[tuple(x.T)] for x in c], 1)
        F += [q[:,[0,1,2]], q[:,[0,2,3]]]
    return V, np.concatenate(F)

def field(p):
    """Abstand, Material und Gelenkabstände an beliebigen Punkten."""
    d = np.full(len(p), 1.0); m = np.zeros(len(p), int); jd = np.full((len(p), len(J)), 1.0)
    names = list(MAT)
    for op, f, _, _, mat, joint, k in OPS:
        v = f(p)
        if op == "add":
            m[v < d] = names.index(mat); d = smin(d, v, k)
            j = IDX[joint]; jd[:,j] = np.minimum(jd[:,j], v)
        else:
            c = -v > d - .002; m[c] = names.index(mat); d = np.maximum(d, -v)
    return d, m, jd

def build(h):
    V, F = mesh(h)
    _, _, jd = field(V)
    e = 1e-3
    N = np.stack([field(V + np.eye(3)[i]*e)[0] - field(V - np.eye(3)[i]*e)[0] for i in range(3)], 1)
    N /= np.maximum(np.linalg.norm(N, axis=1), 1e-12)[:,None]
    fn = np.cross(V[F[:,1]]-V[F[:,0]], V[F[:,2]]-V[F[:,0]])
    flip = (fn * N[F].sum(1)).sum(1) < 0
    F[flip] = F[flip][:,[0,2,1]]
    cen = V[F].mean(1)
    _, fm, _ = field(cen)
    rot = (fm == list(MAT).index("haut")) & (noise(cen*.8) > .22)           # Fäulnisflecken
    fm[rot] = list(MAT).index("faeule")
    w = np.exp(-(jd - jd.min(1)[:,None]) / .018)
    top = np.argsort(-w, axis=1)[:,:4]
    wt = np.take_along_axis(w, top, 1); wt[wt < .02] = 0; wt /= wt.sum(1)[:,None]
    top[wt == 0] = 0
    return V.astype(np.float32), N.astype(np.float32), F, fm, top.astype(np.uint8), wt.astype(np.float32)

# ---------- GLB ----------
def write_glb(path, V, N, F, fm, jt, wt):
    blob = bytearray(); views = []; acc = []
    def put(arr, ctype, typ, target=None, mm=False):
        while len(blob) % 4: blob.append(0)
        views.append({"buffer":0, "byteOffset":len(blob), "byteLength":arr.nbytes, **({"target":target} if target else {})})
        blob.extend(arr.tobytes())
        a = {"bufferView":len(views)-1, "componentType":ctype, "count":len(arr), "type":typ}
        if mm: r = arr.reshape(len(arr),-1); a["min"] = r.min(0).tolist(); a["max"] = r.max(0).tolist()
        acc.append(a); return len(acc)-1
    attr = {"POSITION":put(V,5126,"VEC3",34962,True), "NORMAL":put(N,5126,"VEC3",34962),
            "JOINTS_0":put(jt,5121,"VEC4",34962), "WEIGHTS_0":put(wt,5126,"VEC4",34962)}
    prims, mats = [], []
    for i, (name, col) in enumerate(MAT.items()):
        sel = F[fm == i]
        if not len(sel): continue
        prims.append({"attributes":attr, "indices":put(sel.astype(np.uint32).ravel(),5125,"SCALAR",34963), "material":len(mats)})
        m = {"name":name, "pbrMetallicRoughness":{"baseColorFactor":[*(round(c**2.2,5) for c in col),1], "metallicFactor":0, "roughnessFactor":.9}}
        if name == "auge": m["emissiveFactor"] = list(col)
        mats.append(m)
    nodes = []
    for name, parent, _ in J:
        kids = [i for i, j in enumerate(J) if j[1] == name]
        nodes.append({"name":name, "translation":(POS[IDX[name]] - (POS[IDX[parent]] if parent else 0)).tolist(),
                      **({"children":kids} if kids else {})})
    ibm = np.array([[1,0,0,0, 0,1,0,0, 0,0,1,0, -p[0],-p[1],-p[2],1] for p in POS], np.float32)
    animations = []
    for clip, dur, at in CLIPS or [(ANIM, DUR, pose)]:
        times = np.linspace(0, dur, 25, dtype=np.float32); poses = [at(k/24) for k in range(25)]
        tin = put(times,5126,"SCALAR",mm=True); samplers, channels = [], []
        def channel(node, what, data, typ):
            samplers.append({"input":tin, "output":put(data,5126,typ), "interpolation":"LINEAR"})
            channels.append({"sampler":len(samplers)-1, "target":{"node":node, "path":what}})
        for name, i in IDX.items(): channel(i, "rotation", np.array([p[0][name] for p in poses], np.float32), "VEC4")
        channel(0, "translation", np.array([POS[0]+p[1] for p in poses], np.float32), "VEC3")
        animations.append({"name":clip, "samplers":samplers, "channels":channels})
    nodes.append({"name":"zombie", "mesh":0, "skin":0})
    doc = {"asset":{"version":"2.0", "generator":"tools/make_zombie_csg.py"}, "scene":0,
           "scenes":[{"nodes":[0, len(nodes)-1]}], "nodes":nodes, "meshes":[{"name":"zombie", "primitives":prims}],
           "materials":mats, "skins":[{"joints":list(range(len(J))), "skeleton":0, "inverseBindMatrices":put(ibm,5126,"MAT4")}],
           "animations":animations,
           "accessors":acc, "bufferViews":views, "buffers":[{"byteLength":len(blob)}]}
    js = json.dumps(doc, separators=(",",":")).encode(); js += b" "*(-len(js) % 4); blob.extend(b"\0"*(-len(blob) % 4))
    path.write_bytes(struct.pack("<4sII", b"glTF", 2, 28+len(js)+len(blob)) + struct.pack("<I4s", len(js), b"JSON")
                     + js + struct.pack("<I4s", len(blob), b"BIN\0") + blob)

# ---------- Vorschau (Rasterizer in C) ----------
C = r"""
#include <math.h>
void raster(int W,int H,int nf,const float*p,const float*n,const float*col,const int*glow,const float*l,float*img,float*z){
 for(int f=0;f<nf;f++){const float*a=p+9*f,*b=a+3,*c=a+6;
  float den=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1]); if(fabsf(den)<1e-9f)continue;
  int x0=floorf(fminf(a[0],fminf(b[0],c[0]))),x1=ceilf(fmaxf(a[0],fmaxf(b[0],c[0])));
  int y0=floorf(fminf(a[1],fminf(b[1],c[1]))),y1=ceilf(fmaxf(a[1],fmaxf(b[1],c[1])));
  if(x0<0)x0=0; if(y0<0)y0=0; if(x1>W-1)x1=W-1; if(y1>H-1)y1=H-1;
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float gx=x+.5f,gy=y+.5f;
   float u=((b[1]-c[1])*(gx-c[0])+(c[0]-b[0])*(gy-c[1]))/den, v=((c[1]-a[1])*(gx-c[0])+(a[0]-c[0])*(gy-c[1]))/den, w=1-u-v;
   if(u<-1e-5f||v<-1e-5f||w<-1e-5f)continue; float d=u*a[2]+v*b[2]+w*c[2]; if(d<=z[y*W+x])continue; z[y*W+x]=d;
   float N[3],len=0; for(int k=0;k<3;k++){N[k]=u*n[9*f+k]+v*n[9*f+3+k]+w*n[9*f+6+k];len+=N[k]*N[k];} len=sqrtf(len)+1e-9f;
   float dif=(N[0]*l[0]+N[1]*l[1]+N[2]*l[2])/len, rim=(N[0]*.75f+N[1]*.2f-N[2]*.63f)/len; if(rim<0)rim=0;
   float lv=dif<0?.40f:dif<.35f?.58f:dif<.75f?.84f:1.08f; if(dif>-.05f&&dif<.05f)lv=.49f;
   const float rc[3]={120,62,28};
   for(int k=0;k<3;k++){float s=glow[f]?col[3*f+k]:col[3*f+k]*lv+rim*rim*rc[k]; img[3*(y*W+x)+k]=s>255?255:s;}}}}
"""
tmp = Path(tempfile.mkdtemp())
(tmp/"r.c").write_text(C)
subprocess.run(["gcc","-O3","-ffast-math","-shared","-fPIC",str(tmp/"r.c"),"-o",str(tmp/"r.so"),"-lm"], check=True)
lib = ctypes.CDLL(str(tmp/"r.so"))
ptr = lambda a: a.ctypes.data_as(ctypes.c_void_p)

def render(m, ph, yaw, size=(600,800), view=(.90, 2.25, .0), ss=2):
    V, N, F, fm, jt, wt = m
    W, H = size[0]*ss, size[1]*ss
    M = skin(ph)
    P = np.zeros((len(V),3)); Q = np.zeros_like(P)
    R = np.array([r for r, _ in M]); T = np.array([t - r @ POS[i] for i, (r, t) in enumerate(M)])
    for k in range(4):
        r = R[jt[:,k]]; w = wt[:,k:k+1]
        P += w*(np.einsum("nij,nj->ni", r, V) + T[jt[:,k]]); Q += w*np.einsum("nij,nj->ni", r, N)
    cy, sy = np.cos(yaw), np.sin(yaw); a = .10
    cam = np.array([[1,0,0],[0,np.cos(a),-np.sin(a)],[0,np.sin(a),np.cos(a)]]) @ np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])
    P = P @ cam.T; Q = Q @ cam.T
    base, height, center = view; sc = H/height
    scr = np.stack([W/2 + (P[:,0]-center)*sc, H*base - P[:,1]*sc, P[:,2]], 1)
    cols = np.array([np.array(c)**(1/1.7)*255 for c in MAT.values()])
    grad = np.linspace(0,1,H)[:,None,None]
    img = ((np.array([40,36,58])*(1-grad) + np.array([124,84,70])*grad) * np.ones((1,W,1))).astype(np.float32).copy()
    yy, xx = np.mgrid[0:H,0:W]
    img *= (1 - .5*np.clip(1.4-np.hypot((xx-W/2)/(W*.28), (yy-H*base)/(H*.035)), 0, 1))[...,None].astype(np.float32)
    z = np.full((H,W), -1e9, np.float32)
    light = np.array([-.45,.62,.64], np.float32); light /= np.linalg.norm(light)
    a3 = scr[F].astype(np.float32).reshape(len(F),9); n3 = Q[F].astype(np.float32).reshape(len(F),9)
    fc = cols[fm].astype(np.float32); glow = (fm == list(MAT).index("auge")).astype(np.int32)
    lib.raster(W, H, len(F), ptr(a3), ptr(n3), ptr(fc), ptr(glow), ptr(light), ptr(img), ptr(z))
    zz = np.where(z < -1e8, -5, z); edge = np.zeros((H,W), bool)
    for ax in (0,1):
        for s in (ss,-ss): edge |= (np.roll(zz, s, ax) - zz) > .03
    img[edge] = (16,10,12)
    return Image.fromarray(img.astype(np.uint8)).resize(size, Image.LANCZOS)

if __name__ == "__main__":
    out = ROOT/"docs/images/vision"
    hi = build(.0085); lo = build(.022)
    for name, m in (("zombie_csg", hi), ("zombie_csg_lod1", lo)):
        write_glb(ROOT/f"assets/models/{name}.glb", *m)
        print(name, "Dreiecke:", len(m[2]), "Bytes:", (ROOT/f"assets/models/{name}.glb").stat().st_size)
    font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", 28)
    sheet = Image.new("RGB", (1800,1500), (24,20,28)); d = ImageDraw.Draw(sheet)
    for i, (yaw, label) in enumerate([(0,"Vorne"), (-.7,"Schräg"), (-1.5708,"Seite")]):
        sheet.paste(render(hi, .12, yaw), (i*600, 0)); d.text((i*600+300,825), label, font=font, fill=(235,215,170), anchor="mm")
    # Nahaufnahmen: Ausschnitt folgt einem Punkt am Skelett
    def focus(joint, point, yaw, height):
        r, t = skin(0)[IDX[joint]]; q = r @ (np.array(point) - POS[IDX[joint]]) + t
        cy, sy, a = np.cos(yaw), np.sin(yaw), .10
        x, z = cy*q[0] + sy*q[2], -sy*q[0] + cy*q[2]
        return (.5 + (np.cos(a)*q[1] - np.sin(a)*z)/height, height, x)
    for i, (joint, pt, yaw, hgt, label) in enumerate([("head",(0,1.72,.12),-.3,.44,"Kopf"),
            ("spine",(.07,1.22,.12),-.25,.55,"Rippen"), ("fore_r",(-.352,.90,.03),.75,.50,"Unterarm und Hand")]):
        sheet.paste(render(hi, .0, yaw, (600,600), focus(joint, pt, yaw, hgt)), (i*600, 850))
        d.text((i*600+300,1475), label, font=font, fill=(235,215,170), anchor="mm")
    sheet.save(out/"modell-zombie-csg.png")
    fr = [render(hi, k/16, -.7, (420,560)) for k in range(16)]
    fr[0].save(out/"modell-zombie-csg-lauf.gif", save_all=True, append_images=fr[1:], duration=75, loop=0)
