"""Die Geräusche aus echten Aufnahmen. Jede Klangfamilie schichtet Mechanik, Material und Ausklang.

Eine Variante ist eine Liste von Schichten aus S(...). Varianten nehmen verschiedene Darbietungen,
nicht dieselbe in anderer Tonhöhe. `st` (Halbtöne) formt nur Größe und Masse eines Körpers.
Neue Familie: Funktion mit @klang(...) schreiben, dann python3 tools/make_recorded_audio.py <name>."""
import numpy as np
from scipy.signal import butter, fftconvolve, sosfiltfilt

import quellen
import spielwerk
from quellen import RATE

KLAENGE = {}


def klang(name, count, like=None, about='', loop=False, room=0., size=1.2, stereo=False, longest=None):
    """`like`: gleich laut wie dieser frühere Klang (sonst wie der gleichnamige), eine Zahl: Lautheit in dB.
    `longest`: nach so vielen Sekunden ist der Klang weich ausgeblendet."""
    def keep(make):
        KLAENGE[name] = dict(make=make, count=count, like=like or name, about=about, loop=loop, room=room, size=size, stereo=stereo, longest=longest)
        return make
    return keep


def band(x, low=None, high=None, order=2):
    if low: x = sosfiltfilt(butter(order, low, 'high', fs=RATE, output='sos'), x, axis=0)
    if high and high < RATE * .49: x = sosfiltfilt(butter(order, high, 'low', fs=RATE, output='sos'), x, axis=0)
    return x


def ease(x, start=.002, end=.02):
    x = x.copy()
    a, b = min(len(x), int(start * RATE)), min(len(x), int(end * RATE))
    column = (lambda r: r[:, None]) if x.ndim == 2 else (lambda r: r)
    if a: x[:a] *= column(np.sin(np.linspace(0, np.pi / 2, a)) ** 2)
    if b: x[-b:] *= column(np.cos(np.linspace(0, np.pi / 2, b)) ** 2)
    return x


def full(x):
    top = np.abs(x).max()
    return x / top if top else x


def S(source, at=0., gain=1., st=0., low=None, high=None, cut=None, part=None, start=.002, end=.03, back=False, gap=.18):
    """Eine Schicht: Aufnahme, Zeitpunkt, Stärke. `cut` = Sekunden (von, bis), `part` = wievielte Darbietung."""
    x = quellen.load(source) if part is None else quellen.take(source, part, gap=gap)
    if cut: x = x[int(cut[0] * RATE):int(cut[1] * RATE)]
    if part is None and not cut: x = spielwerk.onset(x)
    x = spielwerk.shift(x, st)
    if low or high: x = band(x, low, high)
    if back: x = x[::-1]
    return ease(full(x), start, end), at, gain


def N(instrument, note, at=0., gain=1., length=1., force=.7, seed=0):
    """Eine Schicht: gespielter Ton."""
    return spielwerk.play(instrument, note, length, force, seed), at, gain


def mix(parts, length=None):
    parts = [p for p in parts if p]
    count = int(max(at * RATE + len(x) for x, at, _ in parts)) + 1 if length is None else int(length * RATE)
    out = np.zeros(count)
    for x, at, gain in parts:
        a = int(at * RATE)
        if a < 0: x, a = x[-a:], 0
        x = x[:max(0, count - a)]
        out[a:a + len(x)] += gain * x
    return out


def hall(x, wet=.2, size=1.4, dark=3600, seed=3):
    """Raum: frühe Rückwürfe und dichter, dunkler Nachhall."""
    r = np.random.default_rng(seed)
    n = int(size * 1.25 * RATE)
    t = np.arange(n) / RATE
    ir = band(r.standard_normal((n, 2)) * np.exp(-6.9 * t / size)[:, None], 160, dark)
    ir *= (.35 + .65 * np.minimum(1, t / .05))[:, None]
    ir[:int(.011 * RATE)] = 0
    ir /= np.sqrt((ir ** 2).sum(axis=0))
    for k in range(8): ir[int((.010 + .009 * k + r.uniform(0, .006)) * RATE), k % 2] += .30 * .82 ** k * r.choice([-1, 1])
    pair = x if x.ndim == 2 else np.stack([x, x], 1)
    tail = np.stack([fftconvolve(pair[:, c], ir[:, c]) for c in (0, 1)], 1) * wet
    tail[:len(pair)] += pair
    return tail if x.ndim == 2 else tail.mean(axis=1)


def rand(name, i): return np.random.default_rng([sum(map(ord, name)), i])


def one(names, i): return names[i % len(names)]


def nums(pattern, *numbers): return [pattern.format(n) for n in numbers]


def bed(x, name, cross=.6):
    """Nahtlose Schleife: Das Ende blendet in den Anfang."""
    n = int(cross * RATE)
    ramp = np.sin(np.linspace(0, np.pi / 2, n))
    if x.ndim == 2: ramp = ramp[:, None]
    out = x[n:].copy()
    out[-n:] = out[-n:] * ramp[::-1] + x[:n] * ramp
    return out


# ---- Vorräte: verschiedene Darbietungen desselben Materials ----
HOLZ = nums('wm:wood_hit_{:02}', 1, 2, 3, 4, 6, 7, 8) + nums('bruch:bfh1_wood_hit_{:02}', 3) + nums('sfx2:sfx100v2_wood_{:02}', 1, 2, 3)
HOLZ_TIEF = nums('kenney:impactWood_heavy_00{}', 0, 1, 2, 3, 4) + nums('kenney:impactPlank_medium_00{}', 0, 1, 2, 3, 4)
HOLZ_KNALL = nums('wm:wood_slam_{:02}', 1, 2, 3, 4) + ['wm:wood_close_01', 'wm:wood_close_02']
SPLITTER = nums('wm:wood_cracking_{:02}', 1, 2, 3, 4) + nums('bruch:bfh1_wood_breaking_{:02}', 1, 2, 3, 4) + nums('wm:wood_breaking_{:02}', 1, 2)
KNARREN = ['kenneyrpg:creak1', 'kenneyrpg:creak2', 'kenneyrpg:creak3', 'wm:wood_squeak_01', 'wm:wood_squeak_02']
STEIN = nums('kenney:impactMining_00{}', 0, 1, 2, 3, 4)
STEIN_FALL = nums('bruch:bfh1_rock_falling_{:02}', 1, 2, 3, 4, 5, 6, 7, 8, 9)
STEIN_BRUCH = nums('bruch:bfh1_rock_breaking_{:02}', 1, 2, 3)
KIESEL = nums('rpg:stones_{:02}', 1, 2, 3, 4) + nums('sfx2:sfx100v2_stones_{:02}', 1, 2, 3)
EISEN = nums('kenney:impactMetal_heavy_00{}', 0, 1, 2, 3, 4) + nums('kenney:impactPlate_heavy_00{}', 0, 1, 2, 3, 4)
AMBOSS = nums('vcsl:Idiophones/Struck Idiophones/Anvil/Anvil_Hit{}_v2_rr1_Mid', 1, 2, 3)
BLECH = nums('kenney:impactPlate_medium_00{}', 0, 1, 2, 3, 4) + nums('kenney:impactPlate_light_00{}', 0, 1, 2, 3, 4)
FLEISCH = nums('kenney:impactPunch_heavy_00{}', 0, 1, 2, 3, 4) + nums('kenney:impactPunch_medium_00{}', 0, 1, 2, 3, 4)
DUMPF = nums('kenney:impactSoft_heavy_00{}', 0, 1, 2, 3, 4)
MATSCH = nums('mud:mud_{:02}', 1, 2, 4, 5, 6, 8, 9, 12, 13, 14, 17, 20)
SCHLEIM = nums('nass:slime_{:02}', 1, 2, 3, 4, 5, 6, 9, 10, 13, 15)
SCHWUNG = ['schwung:Classic Swish 1', 'schwung:Classic Swish 2', 'schwung:Classic Swish 3', 'schwung:Swish 1', 'schwung:Swish 2', 'schwung:Swish 3', 'schwung:Swish 5', 'schwung:Swish 6', 'schwung:Gentle Swish']
WIRBEL = ['schwung:Twirl Smol 1', 'schwung:Twirl Smol 2', 'schwung:Twirl Smol 3', 'schwung:Twirl Smol 4', 'schwung:Twirl Smol 5']
WUCHT = nums('bang:bang_{:02}', 3, 7, 8, 10) + ['bang:cannon_02', 'bang:fw_06']
GLAS = nums('bruch:bfh1_glass_breaking_{:02}', 1, 2, 3, 4, 5, 6)
GLAS_FALL = nums('bruch:bfh1_glass_falling_{:02}', 1, 2, 3, 4)
GLAS_TON = nums('kenney:impactGlass_medium_00{}', 0, 1, 2, 3, 4) + nums('kenney:impactGlass_light_00{}', 0, 1, 2, 3, 4)
FLAMME = nums('rpg:spell_fire_{:02}', 1, 2, 3, 4, 5, 6)
FEUER = 'natur:fireplace', 'terra:fire', 'fackel:torchBurning'
KETTE = nums('rpg:chain_{:02}', 1, 2, 3)
LEDER = ['kenneyrpg:handleSmallLeather', 'kenneyrpg:handleSmallLeather2', 'kenneyrpg:dropLeather', 'kenneyrpg:clothBelt', 'kenneyrpg:clothBelt2']
STOFF = nums('kenneyrpg:cloth{}', 1, 2, 3, 4)
_ST = 'vcsl:Idiophones/Struck Idiophones/'
_SM = 'vcsl:Membranophones/Struck Membranophones/'
PAUKE = nums(_SM + 'Bass Drum 1/BDrumNew_hit_{}_Sum', 'v5_rr1', 'v5_rr2', 'v7_rr1', 'v7_rr2')
RAHMEN = nums(_SM + 'Frame Drum/HDrumL_Hit_{}_Sum', 'v2_rr1', 'v2_rr2', 'v3_rr1', 'v3_rr2')
GONG = nums(_ST + 'Gong 1/gong_{}', 'f', 'mf', 'p', '2_mp')
BECKEN = nums(_ST + 'Suspended Cymbal 1/susCymb1_{}', 'cresc_1.5s', 'cresc_2s', 'bow_7', 'bow_13', 'bow_17', 'bow_20')
SCHELLE = nums(_ST + 'Hand Bells, Nepalese/HB_{}', 1, 2, 3)


# ---- Türme ----
@klang('armbrust-schuss', 8, about='Abzug aus Holz, Sehne schnellt, Bogen federt, Bolzen zieht ab')
def _(i):
    r = rand('a', i)
    return [S(one(HOLZ, i), 0, .35, high=5000), S('bolzen:crossbow', .012, 1., st=(0, -1.2, .8, -.5, 1.4, -1.8, .4, -.9)[i], low=90),
            S(one(['saege:Wop 02', 'saege:Wobble 03', 'saege:Wop 01'], i), .014, r.uniform(.25, .45), st=r.uniform(3, 7), cut=(0, .22), low=110, high=2600, end=.12),
            S(one(SCHWUNG, i), .02, r.uniform(.22, .4), st=r.uniform(2, 5), low=700), S(one(LEDER, i), .16, .10)]


@klang('scharfschuss', 5, like='armbrust-schuss', about='Große Standarmbrust: schwerere Mechanik, tiefere Sehne, langer Bolzenzug')
def _(i):
    return [S(one(nums('rpg:lock_{:02}', 1, 2, 3), i), 0, .3), S(one(HOLZ_TIEF, i), .015, .6), S('bolzen:crossbow', .02, 1., st=-3.5 - .5 * i, low=60),
            S(one(['saege:Wop 01', 'saege:Wobble 07', 'saege:Wobble 02'], i), .02, .5, st=1 + i * .6, cut=(0, .4), low=70, high=1900, end=.25),
            S(one(SCHWUNG[::-1], i), .05, .5, st=1, low=500), S(one(KNARREN, i), .2, .12, high=3500)]


@klang('armbrust-treffer', 8, about='Bolzen schlägt in Leib und Leder')
def _(i):
    return [S('bolzen:arrow', 0, .7, st=(0, -1.5, 1, -.7, 1.8, -2.4, .5, -1)[i], cut=(.02, .40), low=200), S(one(FLEISCH, i), .004, .9), S(one(nums('thwack:thwack-{:02}', 2, 3, 5, 6, 7), i), .002, .5),
            S(one(SCHLEIM, i), .02, .18, low=400)]


def wurf(i, st=0.):
    r = rand('k', i)
    return [S(one(KNARREN, i), 0, .35, st=-5 + st, cut=(0, .3), high=2600), S('bolzen:wagon', .0, .25, st=-2, cut=(.05 + .18 * (i % 5), .55 + .18 * (i % 5)), high=2500, start=.05, end=.15),
            S(one(LEDER, i), .04, .25, st=-4), S(one(HOLZ_KNALL, i), .11, .9, st=-4 + st), S(one(HOLZ_TIEF, i + 5), .115, 1., st=-3 + st), S(one(WIRBEL, i), .09, .55, st=-5, low=110, end=.3),
            S(one(KETTE, i), .17 + .05 * r.random(), .10, st=-5), S(one(HOLZ_KNALL, i + 2), .49 + .06 * r.random(), .22, st=-6), S(one(KNARREN, i + 1), .53, .14, st=-7, high=2000)]


@klang('katapult-schuss', 6, about='Seil spannt, Wurfarm schlägt an den Querbalken, Rahmen schwankt nach')
def _(i): return wurf(i)


@klang('katapult-feuer', 4, like='katapult-schuss', about='Wie das Katapult, dazu faucht die brennende Kugel davon')
def _(i): return wurf(i + 2, .5) + [S(one(FLAMME, i), .08, .75, st=-3, end=.3)]


@klang('katapult-treffer', 6, room=.10, size=.9, about='Fels schlägt ein: Druck im Boden, Bruch, Splitter prasseln nach')
def _(i):
    r = rand('t', i)
    return [S(one(STEIN, i), 0, 1., st=-3), S(one(WUCHT, i), 0, .55, st=-4, high=900), S(one(STEIN_BRUCH, i), .01, .8, st=-3), S(one(STEIN_FALL, i), .08, .55, st=-3),
            S(one(STEIN_FALL, i + 4), .28 + .1 * r.random(), .3, st=-1), S(one(KIESEL, i), .45 + .12 * r.random(), .22), S(one(MATSCH, i), .03, .2, st=-5, high=1500)]


@klang('stein-treffer', 5, about='Geworfener Stein trifft')
def _(i): return [S(one(STEIN, i), 0, .9), S(one(STEIN_BRUCH, i), .004, .5), S(one(STEIN_FALL, i + 2), .06, .45), S(one(KIESEL, i + 3), .18, .25)]


@klang('frost-schuss', 6, about='Eis bricht vom Turm, kalte Luft zieht mit')
def _(i):
    return [S(one(nums('sfx2:sfx100v2_air_{:02}', 1, 2), i), 0, .35, cut=(0, .7), end=.35, low=900), S(one(GLAS_FALL, i), .0, .5, st=2, low=1200), S(one(GLAS_TON, i), 0, .5, st=5), S(one(GLAS_TON, i + 4), .05, .3, st=8),
            S(one(SCHWUNG, i), 0, .55, st=3, low=500), S(one(GLAS, i), .02, .3, st=-3, cut=(0, .25), end=.12)]


@klang('frost-treffer', 6, about='Eis splittert auf Körper und Boden')
def _(i):
    return [S(one(GLAS, i), 0, .8, st=-4, end=.1), S(one(FLEISCH, i), 0, .35), S(one(GLAS_FALL, i), .06, .4, st=1), S(one(KIESEL, i), .02, .35, st=5, low=900), S(one(nums('mud:mud_{:02}', 7, 21, 22), i), .0, .25)]


@klang('magie-schuss', 6, room=.22, size=1.1, about='Angestrichenes Glas und Klangschale spannen sich, dann reißt Luft')
def _(i):
    return [N('glas', (74, 77, 81, 74, 79, 81)[i], 0, .5, .16, .9, i), S(one(BECKEN[2:], i), 0, .28, cut=(.4, .95), start=.03, end=.4, low=700), S(one(SCHELLE, i), .03, .35, st=(0, 3, 5, 2, 7, 4)[i], cut=(0, .6), end=.45),
            S(one(SCHWUNG, i + 3), 0, .7, st=-1), S(one(GLAS_TON, i), .02, .25, st=-4)]


@klang('magie-treffer', 6, room=.25, size=1.3, about='Gebundene Kraft entlädt sich: dumpfer Schlag, Glas und Metall schwingen aus')
def _(i):
    return [S(one(GONG[2:], i), 0, .45, st=(3, 5, 0, 7, 2, 4)[i], cut=(0, .7), end=.5), S(one(DUMPF, i), 0, .8), S(one(GLAS, i), .01, .35, st=-6), S(one(BECKEN[2:], i), .0, .25, cut=(.3, .7), back=True, end=.2, low=600), S(one(SCHELLE, i), .02, .35, st=-3, cut=(0, .8), end=.5)]


# ---- Bauen, Mauern, Tore ----
def haemmern(i, count, step=.19):
    r = rand('h', i)
    out, at = [], 0.
    for k in range(count):
        out += [S(one(HOLZ, i * 3 + k), at, r.uniform(.6, .9), st=-1), S(one(HOLZ_TIEF, i + k), at, r.uniform(.4, .6)), S(one(nums('wm:hammer_{:02}', 1, 2, 3, 4), i + k), at, .16)]
        at += step * r.uniform(.86, 1.16)
    return out, at


@klang('turm-gebaut', 3, about='Zimmerleute: Hammerschläge, Balken rastet ein, Stein setzt sich')
def _(i):
    hits, at = haemmern(i, 4 + i % 2)
    return hits + [S(one(KNARREN, i), at, .3, st=-4), S(one(HOLZ_KNALL, i), at + .12, .8, st=-4), S(one(STEIN, i), at + .13, .7, st=-2), S(one(KIESEL, i), at + .22, .25), S(one(KETTE, i), at + .1, .12)]


@klang('holz-gebaut', 5, about='Pfähle und Latten werden festgeschlagen')
def _(i):
    hits, at = haemmern(i + 5, 3 + i % 3, .17)
    return hits + [S(one(nums('wm:wood_falling_{:02}', 1, 2, 3, 4, 5), i), at, .5, st=-2), S(one(KNARREN, i + 1), at + .1, .2, st=-3)]


@klang('stein-gebaut', 5, about='Quader wird geschoben, setzt auf, Mörtelkelle')
def _(i):
    return [S(one(nums('schleif:scrape-{}', 1, 2), i), 0, .6, st=-3, high=2600, end=.2), S(one(['owl:Impacts/scrape1', 'owl:Impacts/scrape2'], i), .1, .3, st=-4), S(one(STEIN, i), .62, 1., st=-2), S(one(DUMPF, i), .62, .6),
            S(one(KIESEL, i), .7, .3), S(one(nums('wm:tools_{:02}', 4, 8, 9), i), .95, .14)]


@klang('graben-gebaut', 4, like='stein-gebaut', about='Spaten in Erde, Erdreich fällt')
def _(i):
    out = []
    for k in range(3): out += [S(one(nums('messer:Small Knife - Scrape {}', 1, 2, 3), i + k), .42 * k, .12, high=6000), S(one(MATSCH, i * 2 + k), .42 * k + .03, .7, st=-4), S(one(KIESEL, i + k), .42 * k + .2, .3, st=-3, high=4000), S(one(DUMPF, k), .42 * k + .24, .35)]
    return out


@klang('eisen-gebaut', 3, like='stein-gebaut', about='Eisentor wird eingehängt, Kette und Riegel')
def _(i): return [S(one(KETTE, i), 0, .35, st=-3), S(one(AMBOSS, i), .28, .5, st=-5, cut=(0, .5), end=.35), S(one(EISEN, i), .3, .9, st=-2), S(one(AMBOSS, i + 1), .58, .4, st=-4, cut=(0, .5), end=.35), S('wm:metal_slam_01', .9, .8, st=-4), S(one(STEIN, i), .91, .6)]


@klang('holz-schlag', 8, about='Hiebe gegen Holz, das federt und splittert')
def _(i): return [S(one(HOLZ_TIEF, i), 0, 1.), S(one(HOLZ, i), .002, .6, st=-2), S(one(SPLITTER, i), .015, .16 + .05 * (i % 3), st=-3), S(one(KNARREN, i), .07, .10, st=-4, high=2800)]


@klang('stein-schlag', 8, about='Hiebe gegen Mauerwerk, Sand rieselt')
def _(i): return [S(one(STEIN, i), 0, 1., st=-1 + .5 * (i // 5)), S(one(STEIN_FALL[3:], i), .01, .35, st=-2), S(one(KIESEL, i), .09, .22)]


@klang('eisen-schlag', 7, about='Hiebe gegen Eisen, das nachklingt und klappert')
def _(i): return [S(one(EISEN, i), 0, 1., st=-2), S(one(AMBOSS, i), 0, .28, st=-9, cut=(0, .8), end=.6), S(one(nums('wm:metal_sheet_{:02}', 1, 2, 3, 4, 5, 6), i), .008, .3, st=-4), S(one(KETTE, i), .05, .10, st=-3)]


@klang('holz-bruch', 4, about='Balken brechen, Bretter fallen')
def _(i):
    r = rand('hb', i)
    return [S(one(KNARREN, i), .02, .4, st=-6), S(one(HOLZ_KNALL, i), .03, 1., st=-5), S(one(HOLZ_TIEF, i), .035, .8, st=-4)] + [S(SPLITTER[(i * 3 + k) % 10], .08 + .5 * r.random() ** 1.4, r.uniform(.35, .7), st=-5) for k in range(6)] + \
           [S(one(nums('wm:wood_falling_{:02}', 1, 2, 3, 5, 6), i + k), .42 + .26 * k, .55 - .12 * k, st=-3) for k in range(3)]


@klang('stein-bruch', 4, room=.12, size=1.4, about='Mauer stürzt ein: Riss, Masse, langes Geröll')
def _(i):
    r = rand('sb', i)
    return [S(one(STEIN_BRUCH, i), 0, .7, st=-5), S(one(WUCHT, i), .1, .6, st=-6, high=700)] + [S(STEIN[(i + k) % 5], .1 + .23 * k * r.uniform(.7, 1.2), .9 - .12 * k, st=-5) for k in range(5)] + \
           [S(STEIN_FALL[(i + 2 * k) % 9], .2 + .19 * k * r.uniform(.8, 1.2), .6 - .05 * k, st=-4) for k in range(8)] + [S(one(KIESEL, i + k), 1.3 + .3 * k, .22) for k in range(3)]


@klang('eisen-bruch', 3, like='holz-bruch', about='Eisentor reißt aus den Angeln')
def _(i): return [S(one(nums('schleif:scrape-{}', 4, 5, 7), i), 0, .4, st=-7), S('wm:metal_slam_01', .3, 1., st=-5 - i), S(one(EISEN, i), .3, .9, st=-5), S(one(GONG, i), .3, .3, st=-4, cut=(0, 1.1), end=.8), S(one(nums('bruch:bfh1_metal_falling_{:02}', 1, 2), i), .62, .5, st=-5), S(one(KETTE, i), .75, .25, st=-4), S(one(STEIN_FALL, i), .5, .35, st=-3)]


@klang('tor-auf', 3, about='Riegel, schwere Angeln, Torflügel schlägt an')
def _(i): return [S(one(nums('rpg:lock_{:02}', 1, 2, 3), i), 0, .35, st=-4), S(one(['sfx:door_01', 'kenneyrpg:doorOpen_2', 'sfx:door_02'], i), .12, .9, st=-5, high=5000), S(one(KNARREN, i), .3, .4, st=-7), S(one(HOLZ_KNALL, i), 1.35, .6, st=-6), S(one(HOLZ_TIEF, i), 1.35, .5, st=-4)]


@klang('tor-zu', 3, about='Torflügel schwingt zu, schlägt, Balken fällt in die Lager')
def _(i): return [S(one(KNARREN, i + 1), 0, .5, st=-7), S(one(['kenneyrpg:doorOpen_1', 'sfx:door_02', 'sfx:door_01'], i), 0, .5, st=-6, cut=(0, .8), end=.1), S(one(HOLZ_KNALL, i), .7, 1., st=-6), S(one(HOLZ_TIEF, i), .7, .9, st=-5), S(one(KETTE, i), .74, .15, st=-4), S(one(HOLZ_TIEF, i + 3), 1.02, .6, st=-2), S('wm:metal_close_01', 1.05, .2, st=-5)]


# ---- Fallen und Feuer ----
@klang('falle-gespannt', 4, about='Sperrklinke rastet Zahn um Zahn, Seil spannt, Bolzen fällt')
def _(i):
    ratchet = _ST + 'Ratchet/' + one(['Ratchet1_Slow_rr1_Mid', 'Ratchet2_Slow_rr1_Mid', 'Ratchet1_Crank_rr1_Mid', 'Ratchet2_Crank_v1_rr1_Mid'], i)
    return [S(ratchet, 0, .7, st=-6, cut=(0, .75), high=6000, end=.05), S(one(KNARREN, i), .15, .35, st=-5), S(one(HOLZ, i), .8, .9, st=-3), S(one(nums('rpg:lock_{:02}', 1, 2, 3), i), .81, .35, st=-4)]


@klang('fass-knall', 4, room=.18, size=1.8, about='Ölfass platzt: Druck, Dauben fliegen, Flamme rollt aus')
def _(i):
    r = rand('f', i)
    return [S(one(WUCHT, i), 0, 1., st=-5), S(one(['bang:cannon_01', 'bang:cannon_04', 'bang:bang_05', 'bang:bang_06'], i), 0, .7, st=-3), S('sfx2:sfx100v2_thunder_01', .02, .5, st=-1, cut=(.2, 2.2), high=600, end=1.2), S(one(FLAMME, i), .06, .55, st=-6, end=.5), S(one(FLAMME, i + 2), .4, .3, st=-7, end=.5)] + \
           [S(SPLITTER[(i + k) % 10], .05 + .35 * r.random(), r.uniform(.2, .5), st=-4) for k in range(5)] + [S(one(nums('wm:wood_falling_{:02}', 1, 2, 3, 4, 5, 6), i + k), .6 + .32 * k, .22 - .04 * k) for k in range(3)]


@klang('rollstein', 1, loop=True, about='Schwerer Fels rollt unregelmäßig, Steinchen springen weg')
def _(i):
    r = rand('r', 1)
    parts = [S('loops:rolling', 1.02 * k, r.uniform(.6, .9), st=-9 + r.uniform(-.6, .6), start=.35, end=.5) for k in range(6)]
    at = 0.
    while at < 5.2:
        parts += [S(one(STEIN, int(r.integers(9))), at, r.uniform(.25, .8), st=-6 + r.uniform(-1, 1), high=1800), S(one(DUMPF, int(r.integers(9))), at, r.uniform(.2, .5))]
        if r.random() < .6: parts.append(S(KIESEL[int(r.integers(7))], at + .05, r.uniform(.06, .22), st=-2))
        at += r.uniform(.17, .42)
    return bed(mix(parts, 5.4), 'rollstein')


@klang('balken-kreist', 1, loop=True, about='Balken kreist am Seil: Luft wird verdrängt, das Lager knarrt')
def _(i):
    r = rand('b', 1)
    parts = []
    for k in range(5):
        at = .82 * k
        parts += [S(WIRBEL[k % 5], at, .8, st=-7, cut=(0, .9), low=70, high=2600, start=.2, end=.3), S(KNARREN[k % 5], at + .3 + .1 * r.random(), .3, st=-7, high=2200)]
    return bed(mix(parts, 4.1), 'balken')


@klang('feuer-zuendet', 4, about='Öl fängt Feuer: Luft wird angesaugt, Flamme schießt hoch, knistert')
def _(i): return [S(one(FLAMME, i), 0, .9, st=-5, end=.4), S(one(FLAMME, i + 3), .1, .6, st=-8, end=.5), S(one(WUCHT, i), .04, .35, st=-6, high=500), S(FEUER[i % 2], .3, .5, cut=(3 + 4.3 * i, 5.2 + 4.3 * i), start=.3, end=.9)]


@klang('feuer-brennt', 6, about='Offenes Feuer: Flackern und Harzknacken')
def _(i): return [S(FEUER[(i + 1) % 2], 0, 1., cut=(2. + 3.7 * i, 4.3 + 3.7 * i), start=.4, end=.7), S('fackel:torchBurning', 0, .16, cut=(8 + 9 * i, 10.2 + 9 * i), start=.4, end=.7), S(one(FLAMME, i), .3, .16, st=-9, start=.2, end=.5)]


# ---- Untote ----
def fall(i, at, gain=.6): return [S(one(DUMPF, i), at, gain), S(one(FLEISCH, i + 5), at + .01, gain * .6, st=-3), S(one(STOFF, i), at - .02, gain * .3)]


GROWL = nums('bestie:Voice {}', 1, 2)
STOEHNEN = [('stoehnen:undead-1', 0, 0), ('stoehnen:undead-2', 0, -1), ('stoehnen:undead-3', 0, 0), ('stoehnen:undead-4', 0, -.5), ('moans:darsycho__zombie-moans_0', 1, 0), ('moans:darsycho__zombie-moans_0', 4, -.5)]


@klang('zombie-stoehnen', 6, about='Zwei Sprecher stöhnen, tief und gebrochen')
def _(i):
    source, part, st = STOEHNEN[i]
    return [S(source, 0, 1., st=st, part=part, start=.03, end=.25, low=70), S(one(STOFF, i), .3, .05)]


@klang('zombie-murmeln', 10, about='Gemurmel, Röcheln und Brummen, von vier Kehlen')
def _(i):
    source, part, cut, st = [('moans:darsycho__zombie-moans_0', 0, None, 0), ('moans:darsycho__zombie-moans_0', 3, None, 0), ('bestie:Voice 3', None, (0, 1.7), 1.5), ('moans:darsycho__zombie-moans_0', 5, None, -1), ('bestie:Voice 3', None, (1.75, 3.9), 1.5),
                             ('bestie:Voice', None, (0, 1.4), 1), ('ghoul:hungry-ghoul_0', 10, None, -3), ('ghoul:hungry-ghoul_0', 12, None, -3), ('bestie:Voice 2', None, (0, .69), 1), ('ghoul:hungry-ghoul_0', 8, None, -4)][i]
    return [S(source, 0, 1., st=st, part=part, cut=cut, start=.03, end=.2, low=70)]


@klang('zombie-atem', 6, about='Kriecher: gieriges, feuchtes Atmen dicht am Boden')
def _(i): return [S('ghoul:hungry-ghoul_0', 0, 1., st=-2, part=(0, 1, 3, 5, 6, 11)[i], start=.05, end=.25, low=90, high=7000), S(one(MATSCH, i), .5, .10, st=-3), S(one(STOFF, i), .9, .10)]


@klang('seuche-stimme', 5, like='zombie-atem', about='Seuchenträger: würgt, blubbert')
def _(i): return [S('ghoul:hungry-ghoul_0', 0, 1., st=-6, part=(2, 4, 7, 9, 11)[i], start=.04, end=.25, low=60, high=5000), S(one(nums('nass:bubble_{:02}', 1, 2), i), .2, .35, st=-4), S(one(SCHLEIM, i), .55, .3, st=-5), S('nass:loop_bubbles_1', .1, .2, st=-5, cut=(.3 * i, .3 * i + 1.2), start=.2, end=.4)]


@klang('laeufer-fauchen', 6, about='Läufer: kurz, gehetzt, heiser')
def _(i): return [S('fauchen:monster-snarl-attack', 0, 1., part=(0, 1, 3, 4, 6, 7)[i], cut=(0, 1.1), end=.15, low=90)]


@klang('fackeltraeger', 4, like='laeufer-fauchen', about='Fackelträger: fauchender Ruf, die Fackel flattert')
def _(i): return [S('fauchen:monster-snarl-5', 0, 1., st=1, part=(0, 1, 4, 8)[i], end=.2, low=100), S('fackel:torchBurning', 0, .22, cut=(50 + 3 * i, 51.6 + 3 * i), start=.15, end=.5), S(one(FLAMME, i), .15, .25, st=-2, end=.3)]


@klang('totengraeber', 4, like='zombie-murmeln', about='Totengräber: brummt vor sich hin, Spaten klirrt')
def _(i): return [S(one(['bestie:Voice 3', 'bestie:Voice', 'bestie:Voice 1', 'bestie:Voice 2'], i), 0, 1., st=-1.5, cut=(0, 1.8), end=.3), S(one(BLECH, i + 5), .5, .16, st=-2), S(one(MATSCH, i), .8, .16, st=-4)]


@klang('koloss-knurren', 5, about='Koloss: große Brust, langes Grollen')
def _(i): return [S('troll:troll-idle-noises_0', 0, 1., st=-1, part=(1, 2, 5, 10, 3)[i], cut=(0, 2.6), start=.04, end=.4, low=45), S(one(DUMPF, i), .4, .18)]


@klang('ramme-ruf', 4, like='koloss-knurren', about='Rammbock-Träger ziehen an, der Balken ächzt')
def _(i): return [S('troll:scrapped-troll-sounds', 0, 1., part=(0, 1, 2, 3)[i], cut=(0, 1.7), end=.3), S(one(KNARREN, i), .4, .3, st=-7), S(one(KETTE, i), .7, .12, st=-4)]


@klang('ritter-knurren', 5, room=.10, size=.35, about='Untoter Ritter: hohles Stöhnen im Helm, Platten reiben')
def _(i):
    source, part = [('stoehnen:undead-3', 0), ('moans:darsycho__zombie-moans_0', 2), ('stoehnen:undead-4', 0), ('moans:darsycho__zombie-moans_0', 4), ('stoehnen:undead-1', 0)][i]
    return [S(source, 0, 1., st=-4, part=part, cut=(0, 1.9), low=170, high=2300, start=.05, end=.3), S(one(BLECH, i), .35, .16, st=-3), S(one(BLECH, i + 3), 1.0, .12, st=-2), S(one(KETTE, i), .6, .07)]


@klang('hund-knurren', 6, about='Untoter Hund: echtes Knurren und Schnappen, tiefer gelegt')
def _(i):
    source, a, long = [('wut:angerdog1', .6, 1.5), ('wut:angerdog2', 1.3, 1.4), ('wut:angerdog3', 1., 1.6), ('wut:angerdog5', 2., 1.5), ('wut:angerdog6', 2.4, 1.6), ('wut:angerdog6', 7.5, 1.5)][i]
    return [S(source, 0, 1., st=-3, cut=(a, a + long), start=.05, end=.2, low=70)]


@klang('hund-tod', 3, like='zombie-tod', about='Hund: kurzes Aufbellen, Fall')
def _(i): return [S(one(['wut:angerdog5', 'wut:angerdog3', 'wut:angerdog1'], i), 0, 1., st=-1.5, cut=(4. + i, 4.55 + i), end=.2)] + fall(i, .42, .7)


BRUELLEN = ('troll:troll-roars_0',)


def gebruell(i, st, beast=.4):
    return [S('troll:troll-roars_0', 0, 1., st=st, part=i % 6, start=.03, end=.35, low=40), S('troll:troll-roars_0', .04, .5, st=st - 5, part=(i + 2) % 6, start=.05, end=.5, low=35), S(one(['bestie:Growl', 'bestie:Growl 1', 'bestie:Growl 2'], i), .05, beast, st=st, cut=(.1, 2.2), start=.1, end=.6)]


@klang('koenig-bruellen', 4, room=.22, size=2., about='Untotenkönig: befehlende Stimme, darunter das Vogtshorn')
def _(i): return gebruell(i, -2) + [N('horn', 38, .1, .22, 1.3, .5, i), S(one(KETTE, i), .7, .08, st=-3)]


@klang('fuerst-bruellen', 3, like='koenig-bruellen', room=.32, size=2.6, about='Verfluchter Fürst: hohle, vornehme Klage')
def _(i): return [S('fauchen:monster-snarls_0', 0, 1., st=1, part=i, cut=(0, 2.6), start=.08, end=.5, low=110), S(one(['chant:chant15', 'chant:chant16', 'chant:chant18'], i), .1, .4, cut=(.4, 2.9), start=.3, end=.8), S(one(BLECH, i), .5, .12)]


@klang('gruftherr', 3, longest=3.6, like='koenig-bruellen', room=.35, size=2.8, about='Gruftherr: Stöhnen aus Stein')
def _(i): return [S('fauchen:monster-snarls-2_0' if i < 2 else 'fauchen:monsters-snarls-3_0', 0, 1., st=-4, part=(0, 1, 4)[i], cut=(0, 2.4), start=.05, end=.5, high=5200), S(one(nums('schleif:scrape-{}', 1, 2), i), .2, .35, st=-9), S(one(KIESEL, i), 1., .10)]


@klang('jaeger-ruf', 3, like='koenig-bruellen', room=.2, size=2.4, about='Wilder Jäger: Hetzruf, die Meute antwortet')
def _(i): return [S('fauchen:monsters-snarls-3_0', 0, .8, st=-1, part=(1, 2, 3)[i], cut=(0, 2.), start=.03, end=.4), S(one(['wut:angerdog1', 'wut:angerdog6', 'wut:angerdog3'], i), .5, .5, st=-4, cut=(3 + i, 5 + i), start=.2, end=.6), N('horn', 50, .15, .3, .8, .8, i)]


@klang('drache', 4, longest=3.8, like='koenig-bruellen', room=.28, size=2.6, about='Drache: Grollen aus der Tiefe, Atem, Glut')
def _(i): return gebruell(i + 1, -8, .8) + [S(one(['fauchen:monster-snarls_0', 'fauchen:monster-snarls-2_0'], i), .1, .5, st=-9, part=i % 2, cut=(0, 2.), start=.1, end=.6), S(one(FLAMME, i), .5, .35, st=-8, end=.6)]


@klang('zombie-verletzt', 8, about='Treffer und unterdrückter Laut')
def _(i): return [S(one(FLEISCH, i), 0, 1.), S(one(SCHLEIM, i), .01, .16), S(nums('zyell:zombieYell{}', 1, 2, 3, 4, 5, 8, 9, 10)[i], .02, .55, end=.08)]


@klang('ritter-verletzt', 6, about='Treffer auf Harnisch')
def _(i): return [S(one(BLECH, i), 0, .9, st=-2), S('bolzen:metalhit', 0, .4, st=-1 + .7 * i), S(one(FLEISCH, i), 0, .5), S(one(KETTE, i), .05, .12)]


TODE = [('zyell:zombieDeath1', None), ('zyell:zombieDeath2', None), ('zyell:zombieDeath3', None), ('zyell:zombieDeath4', None), ('tod:2', None), ('tod:4', None), ('tod:5', None), ('tod:6', None), ('moans:darsycho__zombie-moans_0', 3), ('fauchen:monster-snarl-attack', 2)]


@klang('zombie-tod', 10, about='Letzter Laut, der Körper sackt zusammen')
def _(i):
    voice = S(TODE[i][0], .02, 1., st=-1, part=TODE[i][1], end=.2, low=70)
    return [S(one(FLEISCH, i), 0, .55), voice] + fall(i, max(.3, len(voice[0]) / RATE * .75), .75)


@klang('ritter-tod', 4, like='koloss-tod', about='Ritter fällt, Rüstung schlägt auf')
def _(i): return [S(one(['tod:4', 'tod:6', 'tod:5', 'stoehnen:undead-4'], i), 0, .7, st=-4, low=150, high=2600, end=.2), S(one(EISEN, i), .75, .9, st=-3), S(one(nums('bruch:bfh1_metal_falling_{:02}', 1, 2, 3, 4), i), .78, .6, st=-3), S(one(BLECH, i), 1.02, .4, st=-2), S(one(KETTE, i), 1.1, .2)] + fall(i, .74, .8)


@klang('koloss-tod', 4, about='Koloss: letztes Brüllen, schwerer Sturz')
def _(i): return [S('troll:troll-roars_0', 0, 1., st=-3, part=(4, 1, 2, 5)[i], end=.3), S('troll:troll-idle-noises_0', .8, .5, st=-3, part=(5, 1, 10, 2)[i], cut=(0, 1.1), start=.1, end=.4), S(one(WUCHT, i), 1.6, .5, st=-7, high=400), S(one(KIESEL, i), 1.68, .2)] + fall(i, 1.58, 1.1)


@klang('boss-tod', 4, longest=4.6, like='koloss-tod', room=.25, size=2.6, about='Boss fällt: Brüllen bricht ab, Boden bebt, Metall schlägt auf')
def _(i): return gebruell(i, -4) + [S('troll:troll-idle-noises_0', 1.1, .6, st=-5, part=(5, 1, 2, 10)[i], cut=(0, 1.3), start=.1, end=.5), S(one(WUCHT, i), 2.0, .7, st=-6, high=500), S(one(EISEN, i), 2.0, .5, st=-5), S(one(GONG, i), 2.0, .4, st=-5, cut=(0, 2.), end=1.5), S(one(STEIN_FALL, i), 2.15, .3, st=-4)] + fall(i, 1.98, 1.)


@klang('drache-tod', 2, longest=4.6, like='koloss-tod', room=.3, size=3., about='Drache stürzt in seinen Hort')
def _(i): return gebruell(i + 3, -9, .9) + [S(one(WUCHT, i), 1.7, 1., st=-8, high=500), S(one(STEIN_BRUCH, i), 1.75, .6, st=-6), S('muenze:Money_36', 2.0, .35, st=-1), S(one(STEIN_FALL, i), 2.1, .4, st=-4), S(one(FLAMME, i), 1.2, .4, st=-9, end=.6)]


@klang('seuche-platzt', 4, about='Seuchenträger platzt: nass, weich, tropft nach')
def _(i): return [S(one(['nass:splash_04', 'nass:splash_10', 'nass:splash_09', 'mud:mud_19'], i), 0, .8, st=-4), S(one(DUMPF, i), 0, .9), S(one(SCHLEIM, i), .01, .7, st=-5), S(one(SCHLEIM, i + 3), .14, .45, st=-3), S(one(MATSCH, i), .26, .35, st=-4), S(one(['tier:burble_01', 'tier:burble_02'], i), .3, .3, st=-3), S(one(nums('nass:splash_{:02}', 2, 6, 14, 15), i), .1, .25)]


@klang('hieb', 6, about='Untote schlagen zu')
def _(i): return [S(one(SCHWUNG, i), 0, .5, st=-3), S(one(FLEISCH, i), .11, 1.), S(one(STOFF, i), .0, .12)]


@klang('klaue', 6, about='Klauen reißen an Leder und Stoff')
def _(i): return [S(one(SCHWUNG, i + 2), 0, .45), S(one(nums('kenneyrpg:knifeSlice{}', '', 2), i), .07, .35, st=-5, cut=(0, .35), end=.15), S(one(LEDER, i), .08, .6, st=-1), S(one(FLEISCH, i + 5), .08, .8)]


@klang('ramme', 5, room=.10, size=1., about='Rammkopf aus Eisen auf Holz, Kette schlägt nach')
def _(i): return [S(one(HOLZ_TIEF, i), 0, 1., st=-6), S(one(HOLZ_KNALL, i), 0, .8, st=-7), S('wm:metal_slam_01', .0, .45, st=-7 + .4 * i), S(one(WUCHT, i), 0, .35, st=-7, high=400), S(one(SPLITTER, i), .03, .35, st=-6), S(one(KNARREN, i), .25, .3, st=-8), S(one(KETTE, i), .3, .2, st=-5)]


@klang('schaufel', 4, about='Spaten sticht zu, Grab bricht auf')
def _(i): return [S(one(nums('messer:Big Knife - Scrape {}', 1, 2), i), 0, .22, st=-4, cut=(0, .4), end=.2), S(one(MATSCH, i), .03, .9, st=-5), S(one(DUMPF, i), .04, .7), S(one(STEIN_FALL, i), .35, .4, st=-5), S(one(MATSCH, i + 4), .5, .45, st=-6), S(one(KIESEL, i), .7, .3, st=-3)]


# ---- Totenkapelle: alles in d-Moll wie der Totentanz ----
VIERTEL = 60 / 152 # Zählzeit des Totentanzes


def weise(instrument, text, seed, force=.75, short=None, gain=.8, sour=.12, beat=VIERTEL):
    """'74:1 77:.5 -:1' = MIDI-Ton und Länge in Zählzeiten. `sour`: die Toten greifen ein wenig daneben."""
    r = np.random.default_rng(seed)
    parts, at = [], .01
    for k, piece in enumerate(text.split()):
        tone, long = piece.split(':')
        long = float(long) * beat
        if tone != '-':
            use = short if short and long < .3 else instrument
            parts.append(N(use, float(tone) + r.normal(0, sour), at + r.normal(0, .006) + .006, gain * r.uniform(.85, 1.), long * r.uniform(.86, .97), min(1, force * r.uniform(.85, 1.15)), seed * 17 + k))
        at += long
    return parts


@klang('geiger', 6, room=.14, size=1.1, about='Untoter Geiger: gespielte Violine, Bogen kratzt, Töne liegen knapp daneben')
def _(i):
    return weise('geige', ('74:.5 76:.5 77:.5 76:.5 74:.5 69:.5 74:2', '81:.5 79:.5 77:.5 76:.5 73:.5 76:.5 74:2', '82:1 81:.5 79:.5 81:2', '74:.5 77:.5 81:.5 77:.5 81:.5 86:.5 81:1.5', '77:.5 74:.5 68:1 69:2.5', '69:.5 70:.5 69:.5 68:.5 69:1 62:2')[i], 40 + i, .8, 'geige-kurz', sour=.16)


ROPE = _SM + 'Snare Drum, Rope Tension/'
TROMMEL = [ROPE + 'Low/RopeSnare_low_ns_Main_vl2_rr1', ROPE + 'Low/RopeSnare_low_ns_Main_vl2_rr2', ROPE + 'Hi/RopeSnare_hi_sn_Main_vl2_rr1', ROPE + 'Hi/RopeSnare_hi_sn_Main_vl3_rr1', ROPE + 'Hi/RopeSnare_hi_sn_Main_vl4_rr1', ROPE + 'Hi/RopeSnare_hi_sn_Main_vl4_rr2', ROPE + 'Hi/RopeSnare_hi_sn_Main_vl2_rr2', ROPE + 'Hi/RopeSnare_hi_sn_Main_vl3_rr3']


@klang('trommler', 5, room=.12, size=1.1, about='Untoter Trommler: Rührtrommel mit Seilspannung, im Dreiertakt')
def _(i):
    r = rand('tr', i)
    beats = [((0, 1.), (1, .55), (2, .6), (3, 1.), (4, .5), (4.5, .4), (5, .7), (6, 1.)), tuple((.22 * k, .25 + .035 * k) for k in range(18)) + ((4.2, 1.),), ((0, 1.), (.5, .4), (1, .7), (1.5, .4), (2, .7), (3, 1.), (4, .6), (4.33, .4), (4.67, .5), (5, .8), (6, 1.)),
             ((0, .9), (1, .5), (1.5, .4), (2, .6), (3, .9), (3.25, .3), (3.5, .4), (4, .6), (5, .6), (5.5, .5), (6, 1.)), ((0, 1.), (.17, .5), (1, .6), (2, .6), (3, 1.), (3.17, .5), (4, .7), (5, .4), (5.25, .4), (5.5, .5), (5.75, .6), (6, 1.))][i]
    parts = [S(TROMMEL[(k * 3 + i + int(r.integers(2))) % 8], at * VIERTEL + r.normal(0, .005) + .01, g * r.uniform(.85, 1.), high=2500 + 9000 * g) for k, (at, g) in enumerate(beats)]
    return parts + [S(one(PAUKE, i + k), at * VIERTEL + .01, .6 * g, cut=(0, .6), end=.4) for k, (at, g) in enumerate(beats) if at in (0, 3, 6) and i != 1]


@klang('tubist', 5, room=.14, size=1.3, about='Untoter Tubist: gespielte Tuba mit Anstoß und Atem')
def _(i): return weise('tuba', ('38:1 45:1 45:1 38:2', '38:1 -:.5 38:.5 33:1 38:2', '34:1 33:1 32:1 33:2', '38:.5 41:.5 45:1 43:1 38:2', '43:1 41:1 40:1 38:2')[i], 60 + i, .8, 'tuba-kurz', sour=.10)


@klang('kapellmeister', 3, room=.25, size=1.9, about='Kapellmeister: Tusch der ganzen Kapelle, der Schluss kippt')
def _(i):
    last = ((45, 57, 61, 67, 76), (46, 58, 62, 68, 74), (44, 56, 62, 65, 77))[i]
    parts = []
    for at, notes, long in ((0, (38, 57, 62, 65, 74), .28), (.4, (38, 57, 62, 65, 74), .16), (.62, last, 1.3)):
        for k, n in enumerate(notes): parts.append(N(('tuba', 'posaune', 'horn', 'horn', 'geige')[k], n, at + .008 * k, (.5, .4, .4, .35, .4)[k], long, .95, i * 5 + k))
        parts += [S(one(PAUKE, i), at, .7, cut=(0, 1.), end=.6), S(TROMMEL[4], at, .35)]
    return parts


@klang('schall-stoss', 4, about='Tuba bläst einen Druckstoß')
def _(i): return [N('tuba', (38, 37, 33, 39)[i], 0, 1., .5, 1., i), N('posaune', (45, 43, 39, 45)[i], .01, .4, .4, 1., i), S(one(SCHWUNG, i), .05, .5, st=-7), S(one(DUMPF, i), 0, .5), S(one(PAUKE, i), 0, .4, cut=(0, .5), end=.3)]


@klang('schall-treffer', 4, about='Schalldruck lässt Blech und Boden beben')
def _(i): return [S(one(PAUKE, i), 0, .8, cut=(0, .8), end=.5), S(one(nums('wm:metal_sheet_{:02}', 1, 2, 3, 6), i), .0, .4, st=-6), S(one(GONG, i), 0, .3, cut=(0, .8), end=.6), S(one(KIESEL, i), .05, .25), S(one(DUMPF, i), 0, .8)]


# ---- Wilma ----
ERDE = nums('kenney:footstep_grass_00{}', 0, 1, 2, 3, 4)
LAUB = nums('owl:Footsteps/{}', 'grassy-footstep2', 'grassy-footstep3', 'grassy-footstep4', 'gassy-footstep1')
SCHUH = nums('kenneyrpg:footstep0{}', *range(10))


@klang('schritt', 12, about='Lederstiefel auf Erde und Gras, Umhang streift')
def _(i): return [S(one(ERDE, i), 0, .9, cut=(0, .32), end=.1), S(one(SCHUH, i), .0, .55), S(one(LAUB, i), .0, .35, cut=(0, .35), end=.1), S(one(STOFF, i), .02, .05), S(one(LEDER, i), .03, .05)]


@klang('schritt-stein', 12, like='schritt', room=.10, size=.8, about='Lederstiefel auf Steinboden, Steinchen knirschen')
def _(i): return [S(one(nums('kenney:footstep_concrete_00{}', 0, 1, 2, 3, 4), i), 0, .9), S(one(SCHUH, i + 3), .002, .7), S(one(KIESEL, i), .004, .13, cut=(0, .14), end=.06, low=1200), S(one(LEDER, i), .03, .05)]


@klang('schritt-nass', 10, like='schritt', about='Lederstiefel auf nassem Boden')
def _(i): return [S(one(ERDE, i), 0, .7, cut=(0, .3), end=.1), S(one(nums('sfx2:sfx100v2_footstep_wet_{:02}', 1, 2, 3), i), .0, .5), S(one(MATSCH, i), .01, .4, end=.08), S(one(SCHUH, i), 0, .4)]


MUT = nums('wilma:attack{}', 1, 2, 3) + nums('wilma:jump{}', 1, 2, 3)


@klang('schwert', 10, about='Klinge zieht durch und trifft; manchmal hört man Wilma die Kraft an')
def _(i):
    blade = [S(one(SCHWUNG, i), 0, .9, st=1), S(one(nums('rpg:blade_{:02}', 1, 2, 3), i), .10, .3, st=-3), S(one(nums('kenneyrpg:knifeSlice{}', '', 2), i), .08, .25, st=-2, cut=(0, .4), end=.2), S(one(FLEISCH, i), .13, .7), S(one(LEDER, i), .0, .10)]
    return blade + ([S(MUT[i // 2 % 6], .02, .35, end=.06)] if i % 2 else [])


def mut(i, gain=.35): return [S(MUT[i // 2 % 6], .02, gain, end=.06)] if i % 2 else []


@klang('axt', 8, like='schwert', about='Streitaxt: breites Blatt zieht Luft, schlägt schwer ein')
def _(i): return [S(one(WIRBEL, i), 0, .8, st=-4, cut=(0, .3), end=.12), S('kenneyrpg:chop', .15, .7, st=-3 + .4 * i), S(one(FLEISCH, i), .15, 1., st=-2), S(one(HOLZ_TIEF, i), .15, .3), S(one(EISEN, i), .15, .2, st=-2)] + mut(i)


@klang('dolch', 8, like='schwert', about='Dolch: kurzer, heller Stich')
def _(i): return [S(one(SCHWUNG[::-1], i), 0, .7, st=5, low=500), S(one(nums('rpg:blade_{:02}', 1, 2, 3), i), .04, .35, st=1), S(one(nums('messer:Small Knife - Unsheath {}', 1, 2), i), .02, .18, cut=(.1, .4), end=.15), S(one(FLEISCH, i + 5), .08, .55, st=2)] + mut(i, .28)


@klang('hammer', 8, like='schwert', about='Kriegshammer: Masse kommt in Schwung, dumpfer Aufschlag, Eisen klingt nach')
def _(i): return [S(one(WIRBEL, i + 2), 0, .7, st=-7, cut=(0, .4), end=.15), S(one(DUMPF, i), .18, 1.), S(one(EISEN, i), .18, .7, st=-4), S(one(FLEISCH, i), .185, .7, st=-4), S(one(AMBOSS, i), .18, .18, st=-8, cut=(0, .5), end=.35), S(one(STEIN, i), .19, .25)] + mut(i)


@klang('stab', 6, like='schwert', about='Runenstab: Holz trifft, die Rune summt kurz')
def _(i): return [S(one(SCHWUNG, i + 4), 0, .7, st=-1), S(one(HOLZ, i), .11, .8, st=-2), S(one(FLEISCH, i), .11, .6), S(one(SCHELLE, i), .11, .25, st=(2, 5, 7)[i % 3], cut=(0, .6), end=.5), N('glas', (74, 81, 77)[i % 3], .08, .18, .2, .5, i)] + mut(i, .28)


@klang('klingensturm', 2, like='rundumschlag', longest=4.6, about='Klingensturm: vier Sekunden kreisende Klinge, Umhang schlägt, am Ende federt sie aus')
def _(i):
    turns = []
    for k in range(7): turns += [S(WIRBEL[(k + i) % 5], .56 * k, .8, st=-2 - (k % 2), cut=(0, .8), start=.05, end=.25), S(one(nums('rpg:blade_{:02}', 1, 2, 3), k + i), .56 * k + .18, .16, st=-4), S(STOFF[(k + i) % 4], .56 * k + .25, .35)]
    return turns + [S(MUT[i], .02, .4), S(one(nums('messer:Big Knife - Unsheath {}', 1, 2), i), 3.7, .3, cut=(.1, .9), end=.5)]


@klang('gewitter-zieht-auf', 2, like='kriegsruf', longest=5., room=.2, size=2.4, about='Donnerwetter: Böen, Donner grollt heran, die Luft lädt sich auf')
def _(i): return [S('sfx2:sfx100v2_thunder_01', .1, 1., st=-3 - i, end=1.5), S('terra:thunder', 1.6, .7, st=-6, cut=(.5, 4), start=.3, end=1.6), S('natur:wind', 0, .4, cut=(8 + 6 * i, 13 + 6 * i), start=.6, end=2.), S(BECKEN[0], 0, .3, st=-4, high=5000)]


@klang('kraft-endet', 2, like=-18, room=.25, size=1.4, about='Eine Fähigkeit klingt ab: zwei leise fallende Harfentöne')
def _(i): return [N('harfe', (69, 74)[i], 0, .5, .7, .35, i), N('harfe', (62, 69)[i], .14, .45, 1., .3, i + 2), S(one(SCHWUNG, i + 8), 0, .2, st=-3)]


@klang('wilma-verletzt', 6, about='Wilma wird getroffen: kurzer, echter Schmerzlaut')
def _(i): return [S((nums('wilma:damaged{}', 1, 2, 3) + nums('wilma3:damaged{}', 1, 2, 3))[i], .02, 1., end=.05), S(one(FLEISCH, i), 0, .5), S(one(LEDER, i), .02, .2)]


@klang('wilma-faellt', 2, about='Wilma bricht zusammen, die Klinge fällt aus der Hand')
def _(i): return [S(('wilma:damaged1', 'wilma3:damaged1')[i], 0, 1., end=.1), S('owl:Human/breath-female2', .5, .35, part=i, end=.2), S(one(STOFF, i), .6, .25)] + fall(i, .95, .8) + [S(one(nums('bruch:bfh1_metal_falling_{:02}', 2, 1), i), 1.12, .4, st=1), S(one(nums('wm:metal_falling_{:02}', 2, 1), i), 1.2, .25)]


@klang('rundumschlag', 3, about='Klinge kreist einmal um Wilma')
def _(i): return [S('schwung:Combo ' + str((2, 1, 4)[i]), 0, .9, st=-2), S(one(WIRBEL, i), .02, .8, st=-3, cut=(0, .9), end=.3), S(one(nums('messer:Big Knife - Unsheath {}', 1, 2), i), .1, .28, cut=(.1, .9), end=.4), S(MUT[i], .02, .4), S(one(FLEISCH, i), .3, .4), S(one(FLEISCH, i + 3), .46, .35)]


@klang('kriegsruf', 2, room=.28, size=1.9, about='Wilma ruft zum Kampf, Trommel und Horn stehen ihr bei')
def _(i): return [S('ruf:weirdwarriornosieslol', .05, 1., part=(3, 0)[i], end=.25), S(one(PAUKE, i), 0, .7, cut=(0, 1.2), end=.8), N('horn', 50, .1, .3, 1.2, .9, i), N('horn', 57, .14, .25, 1.2, .9, i + 3)]


@klang('blitz', 5, room=.16, size=1.8, about='Blitz schlägt ein: Riss, Druck, Donner rollt ab')
def _(i): return [S(one(['bruch:bfh1_wood_breaking_02', 'wm:wood_cracking_01', 'bruch:bfh1_wood_breaking_01', 'wm:wood_cracking_03', 'wm:wood_breaking_02'], i), 0, .8, st=2), S(one(['bang:shot_02', 'sfx:shot_01', 'bang:fw_02', 'bang:shot_01', 'bang:cannon_03'], i), 0, .8, st=-2), S(one(WUCHT, i), .02, .8, st=-4), S('sfx2:sfx100v2_thunder_01', .05, .8, st=-1 + .8 * i, cut=(.1 + .25 * i, 2.2 + .25 * i), end=1.3), S(one(STEIN_FALL, i), .1, .2)]


@klang('funken', 5, about='Funken springen über und zischen')
def _(i): return [S(one(['fackel:torchBurning', 'natur:fireplace'], i), 0, .5, cut=(20 + 2 * i, 20.25 + 2 * i), low=1500, end=.1), S(one(nums('wm:wood_cracking_{:02}', 1, 2, 3, 4), i), 0, .8, st=6), S(one(nums('rpg:spell_fire_{:02}', 1, 2, 3), i), .0, .4, st=5, cut=(0, .2), end=.12)]


@klang('runenkreis', 2, room=.35, size=2.2, about='Runen leuchten auf: Schalen, Psalter und Flöte in D')
def _(i): return [N('roehren', (62, 62)[i], 0, .4, 1.5, .5, i), N('psalter', 69, .06, .3, 1.5, .6, i), N('psalter', 74, .15, .3, 1.5, .6, i), N('psalter', 78, .24, .28, 1.5, .6, i), N('tenorfloete', 62, .05, .35, 1.6, .6, i), S(SCHELLE[i], .0, .4, cut=(0, 2.), end=1.4), S(one(nums('schleif:scrape-{}', 1, 2), i), 0, .2, st=-8, end=.4)]


@klang('windschritt', 3, about='Wilma verschwindet in einer Bö')
def _(i): return [S(one(['schwung:Twirl 2', 'schwung:Twirl 3', 'schwung:Combo 2'], i), 0, .9, cut=(0, 1.), start=.02, end=.4), S(one(SCHWUNG, i), 0, .8), S(one(STOFF, i), .02, .5), S('wind1:wind woosh loop', 0, .35, cut=(.8 * i, .8 * i + 1.), start=.1, end=.5)]


def muenzen(i, count, spread=.25):
    names = nums('muenze:Money_{:02}', 1, 2, 3, 4, 10, 16, 18, 20, 21, 22, 26, 30, 32, 33) + nums('rpg:item_coins_{:02}', 1, 2, 3, 4) + ['kenneyrpg:handleCoins', 'kenneyrpg:handleCoins2']
    r = rand('mu', i)
    return [S(names[(i * 5 + 3 * k) % len(names)], spread * k * r.uniform(.6, 1.2), r.uniform(.5, 1.)) for k in range(count)]


@klang('goldrausch', 2, room=.18, size=1.2, about='Münzen regnen, Zimbeln glitzern')
def _(i): return muenzen(i + 3, 7, .14) + [N('psalter-zupf', 81, .02, .35, .8, .7, i), N('psalter-zupf', 86, .14, .35, .8, .7, i), S(SCHELLE[1 + i], .05, .25, st=5, cut=(0, 1.2), end=.9)]


@klang('aufstieg', 1, room=.28, size=1.8, about='Stufenaufstieg: Horn und Harfe steigen zum hellen D-Dur-Klang')
def _(i): return [N('horn', n, .15 * k, .5, .16 if k < 3 else 1.3, .9, k) for k, n in enumerate((50, 54, 57, 62))] + [N('harfe', n + 12, .15 * k, .5, 1.5, .8, k) for k, n in enumerate((62, 66, 69, 74))] + [N('horn', 57, .45, .35, 1.3, .8, 7), N('roehren', 74, .46, .25, 1.5, .6, 1)]


# ---- Beute und Gegenstände ----
@klang('kiste', 3, about='Truhe: Schloss, Deckel knarrt, Beute klimpert')
def _(i): return [S(one(nums('rpg:lock_{:02}', 1, 2, 3), i), 0, .5, st=-2), S(one(KNARREN, i), .1, .6, st=-3), S(one(HOLZ_KNALL, i), .72, .6), S(one(LEDER, i), .5, .2)] + [(x, at + .75, g * .5) for x, at, g in muenzen(i, 3)]


@klang('karte', 3, about='Pergament wird ausgebreitet')
def _(i): return [S(one(['papier:Page Turn 1', 'papier:Page Turn 2', 'papier:Page Turn 3'], i), 0, 1., part=0, end=.1), S(one(['kenneyrpg:bookPlace1', 'kenneyrpg:bookPlace2', 'kenneyrpg:bookPlace3'], i), .45, .25)]


@klang('muenzen', 6, about='Ein paar Münzen')
def _(i): return muenzen(i, 2 + i % 2, .1)


@klang('fund', 2, room=.25, size=1.3, about='Besonderer Fund: Harfenlauf und Schelle')
def _(i): return [N('harfe', n, .075 * k, .7, 1.1, .75, k + 9 * i) for k, n in enumerate(((69, 74, 76, 81, 86), (74, 76, 81, 83, 86))[i])] + [S(SCHELLE[i], .05, .3, st=3, cut=(0, 1.3), end=1.)]


@klang('gruft-auf', 2, room=.28, size=2.4, about='Steinplatte wird aufgeschoben, kalte Luft')
def _(i): return [S(one(nums('schleif:scrape-{}', 1, 2), i), 0, .9, st=-8, end=.3), S('owl:Impacts/scrape3', .1, .5, st=-7, cut=(.5 * i, 1.4 + .5 * i), start=.1, end=.3), S(one(STEIN, i), 1.7, 1., st=-6), S(one(KIESEL, i), 1.8, .3), S('sfx2:sfx100v2_air_01', 1.2, .2, st=-6, cut=(0, 1.2), start=.3, end=.7)]


@klang('ausruesten', 4, about='Riemen, Schnalle, Leder')
def _(i): return [S(one(STOFF, i), 0, .35), S(one(LEDER, i), .04, .7), S(one(['kenneyrpg:beltHandle1', 'kenneyrpg:beltHandle2', 'kenneyrpg:metalLatch', 'kenneyrpg:metalClick'], i), .16, .35, st=-3), S(one(BLECH, i + 5), .18, .18)]


@klang('gelernt', 1, room=.22, size=1.3, about='Neue Fähigkeit: Psalter im Dreiklang')
def _(i): return [N('psalter-zupf', n, .1 * k, .7, 1.1, .7, k) for k, n in enumerate((74, 78, 81))] + [N('harfe', 62, 0, .4, 1.1, .6, 3)]


# ---- Wut, Superkräfte, Boni ----
@klang('wut-voll', 1, room=.22, size=1.9, about='Wut ist voll: drei Trommelschläge, Hörner')
def _(i): return [S(PAUKE[k % 4], .17 * k, .8 + .1 * k, cut=(0, 1.2), end=.8) for k in range(3)] + [S(RAHMEN[k], .17 * k, .5) for k in range(3)] + [N('horn', n, .5 + .01 * k, .45, 1.1, 1., k) for k, n in enumerate((50, 57, 62, 66))] + [N('posaune', 38, .5, .4, 1.1, 1.)]


@klang('pfeilhagel', 1, room=.12, size=1.8, about='Salve: viele Sehnen, Pfeile rauschen, prasseln nieder')
def _(i):
    r = rand('ph', 1)
    parts = [S('bolzen:crossbow', .035 * k * r.uniform(.6, 1.4), r.uniform(.3, .6), st=r.uniform(-4, 2)) for k in range(12)]
    parts += [S(SCHWUNG[k % 9], r.uniform(.1, 3.5), r.uniform(.15, .4), st=r.uniform(1, 6), low=600) for k in range(44)]
    parts += [S('bolzen:arrow', at, r.uniform(.15, .45), st=r.uniform(-3, 2), cut=(.02, .4)) for at in r.uniform(.7, 4., 30)]
    return parts + [S(HOLZ[k % 11], r.uniform(.8, 4.1), r.uniform(.08, .2)) for k in range(16)]


@klang('feuerwalze', 1, about='Brennender Stamm rollt durch die Horde')
def _(i):
    r = rand('fw', 1)
    parts = [S(FLAMME[k % 6], .75 * k * r.uniform(.85, 1.1), .8 - .06 * k, st=-7, start=.15, end=.5) for k in range(6)] + [S('natur:fireplace', 0, .6, cut=(20, 25), start=.4, end=1.3), S(WUCHT[1], .02, .7, st=-5, high=700)]
    parts += [S('loops:rolling', .9 * k, .5, st=-10, start=.3, end=.4) for k in range(5)]
    return parts + [S(HOLZ_TIEF[int(r.integers(10))], at, r.uniform(.2, .45), st=-5) for at in np.sort(r.uniform(.2, 4.2, 13))]


@klang('walkuerensturm', 1, longest=6.5, room=.30, size=2.8, about='Hornruf im Dreiertakt, Schwingen, Reiterinnen')
def _(i):
    parts = []
    for n, at, long in ((50, 0, .42), (57, .42, .2), (62, .62, 1.0), (54, 1.7, .42), (62, 2.12, .2), (66, 2.32, 1.5)):
        parts += [N('horn', n, at + .012 * k, .5, long, 1., k + int(at * 9)) for k in range(2)] + [N('posaune', n - 12, at, .3, long, .9, 4)]
    parts += [N('geigen-tremolo', n, .5, .22, 3., .8, k) for k, n in enumerate((69, 74, 78))]
    parts += [S(WIRBEL[k % 5], .3 + .55 * k, .45, st=-6, cut=(0, .8), end=.3) for k in range(7)] + [S(BECKEN[1], .4, .4, end=1.), S(PAUKE[2], .62, .6, cut=(0, 1.5), end=1.), S(PAUKE[3], 2.32, .7, cut=(0, 1.5), end=1.)]
    return parts + [S('ruf:weirdwarriornosieslol', 2.4, .3, part=3, end=.4)]


@klang('walkuere-treffer', 5, about='Speer aus der Luft: Schwinge, Stahl, Aufschlag')
def _(i): return [S(one(WIRBEL, i), 0, .5, st=-2, cut=(0, .4), end=.15), S(one(nums('rpg:blade_{:02}', 1, 2, 3), i), .05, .4), S(one(EISEN, i), .08, .7), S(one(SCHELLE, i), .08, .2, st=-2, cut=(0, .8), end=.6), S(one(FLEISCH, i), .08, .8), S(one(STEIN, i), .09, .5)]


@klang('pfeil-boden', 8, about='Pfeil bohrt sich in Boden oder Holz')
def _(i): return [S('bolzen:arrow', 0, .6, st=(-2, 0, 2, -3, 1, -1, 3, -4)[i], cut=(.02, .3), low=300), S(one(HOLZ, i), .004, .6), S(one(ERDE, i), .003, .4, cut=(0, .15), end=.05)]


@klang('bonus-faellt', 2, room=.2, size=1.1, about='Ein Bonus liegt bereit: gezupfter Psalter')
def _(i): return [N('psalter-zupf', n, .085 * k, .7, .8, .75, k + i) for k, n in enumerate(((81, 85, 88), (78, 81, 86))[i])] + [S(SCHELLE[i], 0, .2, st=7, cut=(0, .8), end=.6)]


@klang('bonus-geholt', 2, room=.2, size=1.2, about='Bonus eingesammelt: Harfe läuft hoch, Luftzug')
def _(i): return [N('harfe', n, .06 * k, .7, .9, .85, k + i) for k, n in enumerate(((74, 78, 81, 86), (69, 74, 78, 81))[i])] + [S(one(SCHWUNG, i), 0, .4)] + [(x, at + .05, g * .25) for x, at, g in muenzen(i, 1)]


@klang('frostwelle', 2, room=.12, size=1.2, about='Frost läuft über den Boden: Luft, Risse, Kristalle')
def _(i): return [S('schwung:Twirl ' + str(2 + i), 0, .7, st=-2, cut=(0, 1.4), end=.6), S('sfx2:sfx100v2_air_01', 0, .4, cut=(0, 1.8), end=1., low=500)] + [S(GLAS[(k + i) % 6], .1 + .16 * k, .5 - .05 * k, st=-5 + k) for k in range(6)] + [S(GLAS_FALL[(k + i) % 4], .3 + .28 * k, .3) for k in range(5)] + [S(DUMPF[i], .02, .5)]


@klang('feuerwalze-treffer', 3, like='katapult-treffer', about='Die Walze überrollt Untote')
def _(i): return [S(one(HOLZ_TIEF, i), 0, .9, st=-5), S(one(FLEISCH, i), .01, .9), S(one(FLAMME, i), .02, .6, st=-5, end=.4), S(one(SPLITTER, i), .03, .3, st=-3)]


# ---- Abgang der Besiegten: ein kleiner Augenzwinker ----
@klang('plopp', 6, about='Korken aus der Flasche')
def _(i): return [S(one(['plopp:Plop - Airy 1', 'plopp:Plop - Airy 2', 'plopp:Plop - Airy 3', 'plopp:Plop - Airy 4', 'sfx:plop_01', 'sfx:plop_02'], i), 0, 1., part=0 if i < 4 else None, cut=(0, .5), end=.15), S(one(STOFF, i), .06, .2)]


@klang('sternchen', 4, room=.15, size=.9, about='Glöckchen und Triangelglitzern')
def _(i): return [S(SCHELLE[i % 3], .02, .5, st=(7, 9, 5, 11)[i], cut=(0, .9), end=.7), N('psalter-zupf', (86, 88, 83, 90)[i], .1, .5, .5, .5, i), S(one(GLAS_TON, i + 5), 0, .25, st=4)]


@klang('erdpuff', 4, about='Staub und Erde stieben auf')
def _(i): return [S(one(DUMPF, i), 0, .8), S(one(ERDE, i), 0, .6), S(one(MATSCH, i), .01, .25, st=-3), S(one(KIESEL, i), .08, .15)]


# ---- Geschichte ----
@klang('glocke-gross', 1, room=.16, size=2.8, about='Die geweihte Glocke: Aufnahme einer alten Kirchenglocke, lang ausklingend, darüber der helle Gegenton')
def _(i):
    body = spielwerk._hold(quellen.load('phonix:bell'), int(4. * RATE))
    t = np.arange(len(body)) / RATE
    return [(ease(full(body), .001, 1.4), 0, 1.), S('phonix:bell', .0, .5, st=-12, cut=(0, 3.9), start=.02, end=2.8, high=900), N('roehren', 62, .01, .35, 5., .9, 1), N('roehren', 69, .5, .14, 4., .4, 2), S(GONG[2], .0, .22, st=-5, cut=(0, 4.5), end=3.5)]


@klang('chronik', 2, room=.2, size=1.6, about='Pergamentseite, dann ein leiser Akkord')
def _(i): return [S(one(['papier:Page Turn 1', 'papier:Page Turn 2'], i), 0, .7, part=0, end=.1)] + [N('harfe', n, .45 + .11 * k, .38, 1.9, .4, k + 4 * i) for k, n in enumerate((62, 65, 69, 74))]


@klang('glockenteil', 1, room=.3, size=2.2, about='Ein Teil der Glocke ist gefunden: ihr Ton, Harfe, Horn')
def _(i): return [S('phonix:bell', .0, .45, cut=(0, 3.2), end=2.), S(AMBOSS[1], 0, .12, cut=(0, .4), end=.3)] + [N('harfe', n, .16 * k, .45, 2., .7, k) for k, n in enumerate((62, 69, 74, 78))] + [N('horn', n, .62, .22, 1.2, .5, k) for k, n in enumerate((50, 54, 57))]


@klang('drei-kreuze', 1, about='Drei Axthiebe in den Stumpf, das Holz ächzt')
def _(i): return [p for k in range(3) for p in (S(HOLZ[k + 2], .05 + .45 * k, .8, st=-2), S('kenneyrpg:chop', .05 + .45 * k, 1., st=-2 + .5 * k), S(HOLZ_TIEF[k], .05 + .45 * k, .8), S(SPLITTER[k], .07 + .45 * k, .3), S(SCHWUNG[k], -.14 + .45 * k + .05, .2))] + [S(KNARREN[1], 1.35, .4, st=-6)]


@klang('ranken', 1, room=.12, size=1.3, about='Ranken brechen aus dem Boden: Wurzeln knarren, Laub rauscht')
def _(i): return [S(KNARREN[k % 5], .22 * k, .6, st=-4 - k * .5) for k in range(6)] + [S(MATSCH[k], .1 + .25 * k, .4, st=-5) for k in range(4)] + [S(LAUB[k % 4], .15 * k, .5) for k in range(9)] + [S(DUMPF[0], 0, .6), S(SPLITTER[3], .5, .25, st=-4)]


@klang('riss-auf', 1, room=.32, size=3., longest=7.5, about='Der Zeitriss: Stein spannt sich und bricht, Luft stürzt hinein, Stimmen von weit her')
def _(i): return [S('owl:Ambience/earthquake', 0, .5, cut=(8, 12.6), start=.8, end=2., low=25), S('schleif:scrape-1', .0, .5, st=-12, end=.5), S('schleif:scrape-2', .5, .5, st=-10, end=.5), S(BECKEN[0], 0, .35, st=-3, cut=(.6, 1.5), high=3500, start=.2, end=.2), S(STEIN_BRUCH[0], 0.75, .9, st=-6), S(WUCHT[4], 0.75, .8, st=-7), S(STEIN[2], 0.76, .9, st=-7), S('chant:chant12', .6, .35, cut=(3, 6.4), start=.8, end=1.6), S('chant:chant20', 1.0, .3, st=-5, cut=(.5, 3.9), start=.8, end=1.6), S(GONG[0], 0.76, .5, st=-7, cut=(0, 4.), end=3.), S('schwung:Twirl 1', .4, .4, st=-9, start=.4, end=1.), S(STEIN_FALL[2], 1.1, .3, st=-4), S(STEIN_FALL[0], 1.6, .2, st=-3)]


DIDGE = 'vcsl:Aerophones/Lip Aerophones/Didgeridoo/Didgeridoo1_Sus2_Main'


def vogtshorn(at, note, long, gain, seed):
    """Das Vogtshorn: Naturhorn, dessen Atem im Holz grollt. Kommt überall mit derselben Quinte d-a wieder."""
    x = quellen.load(DIDGE)
    root = 69 + 12 * np.log2(spielwerk.pitch_of(spielwerk.onset(x), 45, 130) / 440)
    low = spielwerk.shift(spielwerk._hold(spielwerk.onset(x), int((long + 1) * RATE * 1.5)), ((note - 12 - root + 6) % 12) - 6)[:int((long + .3) * RATE)]
    return [(ease(full(low), .12, .3), at, gain * .5), N('horn', note, at, gain * .9, long, .95, seed), N('horn', note + .07, at + .02, gain * .5, long, .7, seed + 1), N('posaune', note - 12, at + .03, gain * .5, long, .7, seed + 2)]


@klang('horn', 1, room=.38, size=3.2, about='Das Vogtshorn ruft zur Nacht: d, dann a, rau und fern')
def _(i): return vogtshorn(0, 50, 1.1, 1., 1) + vogtshorn(1.2, 57, 2.6, 1., 4)


@klang('jagdhorn', 1, room=.36, size=3.2, about='Der Wilde Jäger: Jagdruf auf dem Vogtshorn, Hufe, Meute')
def _(i): return [p for n, at, long in ((50, 0, .2), (50, .32, .2), (57, .64, 1.), (53, 1.85, .25), (50, 2.2, 1.9)) for p in vogtshorn(at, n, long, .8, int(at * 10))] + [S('hof:horse-trot', 1.9, .35, st=-3, end=.2), S('hof:horse-trot', 3.0, .45, st=-3, end=.3), S('wut:angerdog6', 2.6, .22, st=-3, cut=(3, 5), start=.5, end=.8)]


@klang('koenig-kommt', 1, room=.36, size=3.2, about='Der Untotenkönig: Gong, Pauken, das Vogtshorn klingt falsch')
def _(i): return [S(GONG[0], 0, .8, st=-5, cut=(0, 4.5), end=3.), S(PAUKE[2], 0, .9, cut=(0, 2.), end=1.5), S(PAUKE[3], 1.1, .6, cut=(0, 2.), end=1.5)] + vogtshorn(.25, 50, 2.2, .7, 2) + [N('horn', 51, .4, .5, 2., .9, 8), N('celli', 38, .3, .4, 2.4, .8, 1), N('bass', 38, .3, .4, 2.4, .8, 1)]


@klang('fuerst-kommt', 1, room=.4, size=3.4, about='Der verfluchte Fürst: Harfe mit falschem Schlusston, Wind, ferner Gong')
def _(i): return [S('natur:wind', 0, .22, cut=(14, 19), start=1., end=2.)] + [N('harfe', n, .3 + .38 * k, .7, 2.2, .65, k) for k, n in enumerate((62, 65, 69, 68))] + [S(GONG[1], 1.95, .5, st=-2, cut=(0, 3.), end=2.4), N('celli', 38, 2., .35, 1.9, .6, 1), N('geigen-tremolo', 68, 1.9, .15, 2., .4, 2)]


@klang('riese-stampft', 4, room=.15, size=2., about='Der Riese vom Schneckenstein: jeder Schritt bricht Stein')
def _(i): return [p for k in range(3) for p in (S(WUCHT[(i + k) % 6], .9 * k, .7 + .1 * k, st=-8, high=350), S(DUMPF[(i + k) % 5], .9 * k, .9, st=-5), S(STEIN[(i + k) % 5], .9 * k, .8, st=-8), S(STEIN_FALL[(i + 2 * k) % 9], .9 * k + .06, .35, st=-4))]


@klang('riese-bruellen', 3, like='koenig-bruellen', room=.2, size=2.4, about='Der Riese brüllt, Geröll löst sich')
def _(i): return gebruell(i + 2, -7, .7) + [S(one(STEIN_FALL, i), .5, .25, st=-3), S(one(STEIN_FALL, i + 3), 1.1, .2, st=-3)]


@klang('ort-gehalten', 1, room=.28, size=2.2, about='Der Ort ist gerettet: Bläser in D-Dur, die Glocke läutet')
def _(i):
    parts = [N(('horn', 'horn', 'horn', 'geigen')[k], n, at + .01 * k, .42, long, .9, k + int(at * 9)) for at, notes, long in ((0, (50, 54, 57), .22), (.3, (50, 54, 57), .12), (.46, (52, 57, 61), .26), (.8, (50, 57, 62, 78), 2.)) for k, n in enumerate(notes)]
    return parts + [S('phonix:bell', .85 + 1.05 * k, .5 - .1 * k, cut=(0, 2.6), end=1.8) for k in range(3)] + [S(PAUKE[2], .8, .7, cut=(0, 1.5), end=1.), N('posaune', 38, .8, .4, 2., .8)]


@klang('ort-gefallen', 1, room=.34, size=2.6, about='Der Ort ist verloren: absteigende Bläser, schwere Trommel')
def _(i):
    parts = [N(('posaune', 'horn', 'horn')[k], n, at + .015 * k, .45, long, .65, k + int(at * 9)) for at, notes, long in ((0, (50, 53, 57), .65), (.75, (48, 51, 55), .65), (1.5, (46, 50, 53), 1.8)) for k, n in enumerate(notes)]
    return parts + [S(PAUKE[k % 4], at, .7, cut=(0, 1.4), end=1.) for k, at in enumerate((0, .75, 1.5, 2.2))] + [N('celli', 34, 1.5, .4, 1.9, .5, 1)]


@klang('basis-getroffen', 4, about='Die Basis nimmt Schaden: Balken bersten, Alarmglocke')
def _(i): return [S(one(WUCHT, i), 0, .7, st=-5, high=700), S(one(HOLZ_KNALL, i), 0, 1., st=-6), S(one(HOLZ_TIEF, i), 0, .8, st=-4), S(one(SPLITTER, i), .03, .5, st=-3), S(one(STEIN_FALL, i), .1, .35, st=-2), S('phonix:bell', .02, .35, st=5, cut=(0, 1.4), end=1.)]


@klang('nebelnacht', 1, room=.35, size=2.6, about='Nebel zieht auf: Wind um die Ecken, zwei Töne, die sich reiben')
def _(i): return [S('natur:wind', 0, .5, cut=(30, 36), start=1.5, end=2.2), S('terra:wind', .4, .4, st=-3, cut=(6, 11), start=1.5, end=2.), N('tenorfloete', 74, 1.1, .3, 1.8, .4, 1), N('tenorfloete', 74.6, 2.3, .25, 2., .3, 2), S(BECKEN[3], .8, .25, st=-5, cut=(0, 3.), start=.8, end=1.5, high=3000)]


@klang('morgen', 1, room=.22, size=2.2, about='Der Morgen: Kirchenglocke, Vögel, eine Henne')
def _(i): return [S('vogel:birds-isaiah658_0', 0, .35, cut=(3, 8), start=.8, end=1.8), S('stall:kip', .5, .28, high=6000)] + [S('phonix:bell', .7 + 1.3 * k, .55 - .1 * k, st=2, cut=(0, 3.), end=2.) for k in range(3)] + [N('altfloete', n, 1.4 + .3 * k, .15, .4 if k < 3 else 1.2, .5, k) for k, n in enumerate((74, 77, 79, 81))]


# ---- Anzeige: Holz, Papier, Leder ----
@klang('klick', 4, about='Knöchel auf dünnem Holz')
def _(i): return [S(one(nums('kenney:impactWood_light_00{}', 0, 1, 2, 3), i), 0, 1., st=3, cut=(0, .09), end=.04), S(one(nums('rpg:item_wood_{:02}', 2, 3), i), 0, .25, cut=(0, .1), end=.05)]


@klang('nein', 2, about='Zweimal dumpf auf Holz: geht nicht')
def _(i): return [S(HOLZ_TIEF[i], 0, .8, cut=(0, .14), end=.08), S(HOLZ_TIEF[i + 2], .13, 1., st=-2, cut=(0, .2), end=.12), S(LEDER[i], .02, .2, st=-3)]


@klang('modus', 2, about='Pergament und eine gezupfte Saite')
def _(i): return [S(one(['kenneyrpg:bookFlip2', 'kenneyrpg:bookFlip3'], i), 0, .5), N('laute', (62, 57)[i], .05, .7, .35, .5, i)]


# ---- Dorfleute und Tiere ----
def silben(sources, seed, count, step=.17, st=0.):
    """Erfundene Sprache aus echter Stimme: Silben an leisen Stellen getrennt und neu gemischt."""
    r = np.random.default_rng(seed)
    pieces = []
    for source in sources:
        x = quellen.load(source)
        loud = np.sqrt(np.convolve(x ** 2, np.ones(1200) / 1200, 'same'))
        at = int(np.argmax(loud > .12 * loud.max()))
        last = len(x) - int(np.argmax(loud[::-1] > .12 * loud.max()))
        while at < last - int(.09 * RATE):
            a, b = at + int((step - .06) * RATE), min(last, at + int((step + .09) * RATE))
            end = a + int(np.argmin(loud[a:b])) if b > a else last
            if loud[at:end].max() > .3 * loud.max(): pieces.append((source, at, full(x[at:end]) * min(1., .4 + loud[at:end].max() / loud.max())))
            at = end
    order, before = [], None
    pool = list(range(len(pieces)))
    r.shuffle(pool)
    for k in pool:  # nie zwei Silben in ihrer alten Folge
        if before is not None and pieces[k][0] == pieces[before][0] and 0 < pieces[k][1] - pieces[before][1] < .5 * RATE: continue
        order.append(k)
        before = k
        if len(order) == count: break
    parts, at = [], .02
    for n, k in enumerate(order):
        x = spielwerk.shift(pieces[k][2], st + r.uniform(-.4, .4) - .9 * n / count)
        parts.append((ease(x, .010, .022), at, 1.))
        at += len(x) / RATE - .016 + (r.uniform(.10, .18) if n and n % 4 == 3 else 0)
    return parts


_F = 'frau:small_talk/'
FRAU_SATZ = [_F + n for n in ('do_you_have_my_number', 'how_are_things_going', 'how_are_you_feeling_today', 'i_really_dont_wanna_talk_right_now1', 'i_really_dont_wanna_talk_right_now2', 'im_fine_thank_you', 'is_it_okay_to_send_a_text', 'ill_call_you')]
MANN_SATZ = ['mann:Overlord_Level_001', 'mann:Overlord_Level_002', 'mann:Overlord_Level_003']


@klang('dorf-frau', 12, about='Frauen im Dorf: erfundene Sprache aus einer echten Stimme, dazu Lachen, Seufzen, Brummeln')
def _(i):
    extra = ['frau:noises/laugh', 'frau:noises/annoyed_grumble', 'frau:noises/sigh1', 'frau:noises/small_single_laugh']
    if i >= 8: return [S(extra[i - 8], 0, 1., end=.1)]
    return silben([FRAU_SATZ[(i + k) % 8] for k in range(3)], 300 + i, 5 + (i * 3) % 6, st=(0, -1.5, 1.2)[i % 3])


@klang('dorf-mann', 12, about='Männer im Dorf: erfundene Sprache aus einer echten Stimme')
def _(i): return silben([MANN_SATZ[i % 3]], 500 + i, 5 + (i * 3) % 7, .18, st=(0, 2.2, 1.1)[i % 3])


@klang('gruss-frau', 4, about='Wilma wird gegrüßt')
def _(i): return [S(('frau:noises/anime_ah', 'frau:noises/anime_haa', 'frau:noises/anime_eh', 'frau:noises/anime_wah')[i], 0, 1., end=.1)]


@klang('gruss-mann', 4, about='Wilma wird gegrüßt')
def _(i): return silben([MANN_SATZ[i % 3]], 620 + i, 2 + i % 2, .2, st=(1, 2.4, .5, 1.6)[i])


@klang('hund-bellen', 4, about='Dorfhund')
def _(i): return [S('stall:hond', 0, 1., part=i, end=.1)] if i < 2 else [S('stall:hond', 0, 1., st=(0, 0, -2, 2)[i], end=.1)]


@klang('kuh-muh', 3, about='Kuh auf der Weide')
def _(i): return [S(('stall:koe', 'hof:cow-moo', 'phonix:cow')[i], 0, 1., end=.25)]


@klang('schaf-maeh', 4, about='Schaf auf der Weide')
def _(i): return [[S('stall:schaap', 0, 1., end=.1)], [S('hof:sheep-baa', 0, 1., end=.08)], [S('phonix:sheep', 0, 1., part=0, end=.15)], [S('phonix:sheep', 0, 1., part=1, end=.15)]][i]


# ---- Offene Welt ----
@klang('muehlrad', 3, about='Mühlrad: Wasser rauscht, Schaufeln platschen, die Welle knarrt')
def _(i):
    paddles = [p for k in range(4) for p in (S(one(nums('nass:splash_{:02}', 2, 4, 9, 12, 13), i * 2 + k), .2 + .72 * k, .5, st=-4), S(one(HOLZ_TIEF, i + k), .22 + .72 * k, .3))]
    return [S('natur:stream', 0, .5, cut=(8 + 9 * i, 11.3 + 9 * i), start=.5, end=.6, high=5000)] + paddles + [S(one(KNARREN, i), .9 + .4 * i, .25, st=-7, high=2500)]


@klang('auftrag-neu', 1, room=.18, size=1., about='Neuer Auftrag: Pergament, zwei gezupfte Töne der Laute')
def _(i): return [S('kenneyrpg:bookFlip2', 0, .35), N('laute', 62, .16, .6, .8, .6, 1), N('laute', 69, .30, .6, .9, .6, 2)]


@klang('auftrag-erledigt', 1, room=.22, size=1.3, about='Auftrag erledigt: Laute im Dreiklang, Münzen')
def _(i): return [N('laute', n, .1 * k, .6, 1.1, .7, k) for k, n in enumerate((62, 66, 69, 74))] + [(x, at + .5, g * .35) for x, at, g in muenzen(2, 3, .12)]


# ---- Umgebung: Stücke von rund 14 s, die audio.hpp überlappend abspielt. So wiederholt sich nichts im Takt. ----
LANG, BLENDE = 14., 3.


def feld(*layers):
    """Stereo-Atmosphäre aus (Aufnahme, ab Sekunde, Stärke, Halbtöne, tief, hoch)."""
    out = np.zeros((int(LANG * RATE), 2))
    for source, a, gain, st, low, high in layers:
        need = int(LANG * RATE * 2 ** (st / 12)) + 8
        x = quellen.load(source, stereo=True)
        while len(x) < int(a * RATE) + need: x = np.concatenate([x[:-RATE], bed(x, '', 1.)[-RATE:], x])
        x = x[int(a * RATE):int(a * RATE) + need]
        x = np.stack([spielwerk.shift(x[:, c].copy(), st)[:len(out)] for c in (0, 1)], 1)
        if np.abs(x[:, 0] - x[:, 1]).max() < 1e-4 * np.abs(x).max(): x[:, 1] = np.roll(x[:, 1], int(.0137 * RATE))  # Mono wird etwas breiter
        x = band(x, low, high)
        x = x / (np.sqrt((x ** 2).mean()) + 1e-9)
        out[:len(x)] += gain * x
    return ease(out, BLENDE, BLENDE)


def ort(name, count, level, about, layers):
    KLAENGE[name] = dict(make=lambda i: feld(*layers(i)), count=count, like=level, about=about, loop=False, room=0., size=1., stereo=True, longest=None)


ort('umgebung-tag', 4, -20, 'Tag auf dem Land: Vögel, Wind im Laub', lambda i: [(('natur:birds', 'natur:forest', 'vogel:birds-isaiah658_0', 'terra:forest')[i], 3 + 5 * i, 1., 0, 250, None), ('natur:wind', 4 + 13 * i, .45, 0, 90, 5000)])
ort('umgebung-abend', 3, -22, 'Dämmerung: die Vögel verstummen, Wind und erste Grillen', lambda i: [('natur:wind', 9 + 17 * i, .9, -2, 70, 3500), ('natur:crickets', 6 + 19 * i, .4, 0, 700, 7000), ('natur:forest', 40 + 5 * i, .22, -1, 500, 6000)])
ort('umgebung-nacht', 4, -22, 'Nacht: Grillen, kühler Wind', lambda i: [('natur:crickets', 3 + 15 * i, .8, 0, 500, 9000), ('terra:wind', 2 + 5 * i, .7, -3, 60, 1800)] + ([('owl:Ambience/night-crickets-ambience-on-rural-property', 10 + 14 * i, .5, 0, 300, None)] if i % 2 else []))
ort('umgebung-regen', 3, -17, 'Regen auf Feld und Dächer', lambda i: [('natur:rain_light', 4 + 17 * i, 1., 0, 200, None), (('natur:rain_heavy', 'natur:rain_roof', 'natur:rain_heavy')[i], 20 + 9 * i, .6, 0, 80, None)])
ort('umgebung-nebel', 2, -21, 'Nebelnacht: gedämpfter Wind, etwas singt darin', lambda i: [('terra:wind', 8 + 10 * i, 1., -5, 50, 900), ('natur:singing_bowl', 8 + 20 * i, .35, -5, 80, 1500), ('natur:wind', 25 + 11 * i, .3, -5, 60, 1200)])
ort('umgebung-bach', 3, -21, 'Bach oder Fluss in der Nähe, Vögel', lambda i: [('natur:stream', 5 + 18 * i, 1., -1, 150, None), ('natur:birds', 20 + 13 * i, .4, 0, 700, None)])
ort('umgebung-bach-nacht', 2, -22, 'Fluss bei Nacht, Grillen', lambda i: [('natur:stream', 11 + 24 * i, .9, -3, 100, 5000), ('natur:crickets', 9 + 23 * i, .6, 0, 700, 8000)])
ort('umgebung-berg', 2, -20, 'Höhe: Wind über Fels und Fichten', lambda i: [('natur:wind', 2 + 31 * i, 1., -1, 60, None), ('terra:wind', 5 + 11 * i, .5, 0, 100, None), ('natur:forest', 11 + 21 * i, .25, 0, 1200, None)])
ort('umgebung-heute', 2, -20, 'Prolog in der Gegenwart: Siedlung, ferne Straße, Vögel', lambda i: [('natur:night_city', 5 + 27 * i, 1., 0, 60, 2500), ('natur:birds', 4 + 31 * i, .6, 0, 900, None), ('sfx2:sfx100v2_loop_highway', 1 + i, .25, -2, 60, 1200)])
ort('umgebung-gruft', 2, -21, 'Gruft: Steinraum, Tropfen, ein ferner Luftzug', lambda i: [('terra:cave', 3 + 9 * i, 1., -2, 35, 900), ('tropfen:water drops', 40 + 90 * i, .35, -4, 300, 5000)])
ort('umgebung-hoehle', 2, -20, 'Drachenhöhle: große Halle, unterirdisches Wasser, tiefes Atmen', lambda i: [('terra:cave', 11 + 8 * i, 1., -5, 28, 700), ('weichsel:VistulaShort_0', 60 + 70 * i, .4, -4, 80, 2200), ('tropfen:water drops', 150 + 60 * i, .3, -5, 250, 4500)])
ort('umgebung-stollen', 2, -21, 'Alter Stollen: enger Fels, Wasser rinnt, Balken arbeiten', lambda i: [(('terra:indoor', 'terra:cave')[i], 3 + 8 * i, .8, -4, 40, 800), ('tropfen:water drops', 230 + 90 * i, .6, -2 - 2 * i, 400, 6500), (('nass:loop_water_01', 'nass:loop_water_02')[i], .5, .12 + .12 * i, -3, 500, 3500)])
ort('umgebung-kapelle', 2, -21, 'Versunkene Kapelle: stehendes Wasser, Schalen schwingen nach', lambda i: [('natur:singing_bowl', 4 + 25 * i, .5, -2, 90, 2000), ('terra:waves', 4 + 9 * i, .35, -6, 60, 900), ('tropfen:water drops', 310 + 40 * i, .5, -3, 300, 5500)])
ort('umgebung-keller', 2, -21, 'Raubritterkeller: Zugluft, Fackeln', lambda i: [('terra:indoor', 6 + 10 * i, .8, -2, 50, 1200), ('natur:wind', 41 + 9 * i, .35, -7, 60, 700), ('fackel:torchBurning', 20 + 30 * i, .22, -2, 500, 6000)])


@klang('fern-kraehe', 3, like=-20, room=.35, size=2.5, about='Krähen in der Ferne')
def _(i): return [S('kraehe:crow_caw', .42 * k * (1 + .1 * i), 1. - .2 * k, st=(-1, 1, -3)[i] + (.3, -.4, .1)[k % 3], high=5000) for k in range(2 + i % 2)]


@klang('fern-werkstatt', 4, like=-21, room=.35, size=2., about='Handwerker irgendwo im Ort: Schmied, Zimmermann, Säge, Karren')
def _(i):
    r = rand('fe', i)
    if i == 0: return [S(AMBOSS[k % 3], .52 * k * r.uniform(.94, 1.06), r.uniform(.6, 1.), cut=(0, .9), end=.6, high=5000) for k in range(5)]
    if i == 1: return [S(HOLZ[k % 11], .38 * k * r.uniform(.9, 1.1), r.uniform(.6, 1.), st=-1, high=4000) for k in range(6)]
    if i == 2: return [S(('saege:Scrape 01', 'saege:Scrape 02')[k % 2], .7 * k, .8, st=-2, cut=(.2, .85), start=.12, end=.2, high=5000) for k in range(5)]
    return [S('bolzen:wagon', 0, 1., high=4000, start=.3, end=.6), S('hof:horse-trot', .2, .6, high=4000)]


@klang('fern-hof', 4, like=-21, room=.25, size=1.6, about='Hof in der Nähe: Hennen, Pferd, Schafe')
def _(i): return [S(('stall:kip', 'stall:paard', 'hof:chicken-cluck', 'hof:sheep-baa')[i], 0, 1., high=5500, end=.15)]


@klang('fern-stimmen', 3, like=-21, room=.2, size=1.8, about='Marktleute in der Ferne, unverständlich')
def _(i): return [S('terra:town', 0, 1., cut=(1 + 6 * i, 6.5 + 6 * i), start=1.5, end=2., high=3000)]


@klang('fern-knarren', 4, like=-22, room=.35, size=2., about='Holz und Stein arbeiten in der Nacht')
def _(i): return [S(one(KNARREN, i), 0, 1., st=-6, high=3000), S(one(['kenneyrpg:doorClose_4', 'wm:wood_misc_07', 'wm:wood_misc_06', 'sfx:wooden_01'], i), .7, .3, st=-5, high=1500)]


@klang('fern-geroell', 3, like=-21, room=.45, size=3., about='Unter Tage löst sich irgendwo ein Stein')
def _(i): return [S(one(KIESEL, i), 0, .8, st=-3, high=4000), S(one(STEIN_FALL, i), .35, 1., st=-4, high=3500), S(one(DUMPF, i), .4, .3)]


@klang('fern-ahnen', 3, like=-22, room=.5, size=3.5, about='Stimmen der Ahnen, kaum zu fassen')
def _(i): return [S(('chant:chant13', 'chant:chant18', 'chant:chant21')[i], 0, .9, cut=(.6, 5.4), st=-2, start=1.2, end=2., low=150, high=2600), S(('chant:chant4', 'chant:chant5', 'chant:chant3')[i], .6, .6, cut=(0, 3.8), start=.8, end=1.5, high=2000)]
