"""Die Geräusche. Jede Funktion bekommt die Nummer der Variante und liefert Mono-Samples."""
import numpy as np
from synth import (RATE, band, bell, brass, creak, curve, drive, drum, fade, flute, formants, hertz, knock, level, metal, mono, noise,
                   note, place, pluck, reverb, rng, rubble, seconds, voice, whoosh, wood)

EFFECTS = {}


def effect(name, count=1, peak=.9):
    def keep(make):
        EFFECTS[name] = (make, count, peak)
        return make
    return keep


def mix(length, *parts):
    """(Klang, Zeitpunkt, Stärke) übereinander."""
    out = np.zeros(int(length * RATE))
    for sound, at, gain in parts: place(out, sound, at, gain)
    return fade(out, 0, .03)


def boom(f, length, seed, dirt=900, life=.25):
    t = seconds(length)
    body = np.sin(2 * np.pi * np.cumsum(f * (1 + 1.8 * np.exp(-t / .04))) / RATE) * np.exp(-t / life)
    return drive(body + .8 * noise(length, seed, 40, dirt) * np.exp(-t / (life * .8)), 2.)


def coins(count, length, seed):
    r = rng(seed)
    out = np.zeros(int((length + .4) * RATE))
    for i in range(count):
        place(out, metal(r.uniform(2300, 4300), .35, int(r.integers(1 << 30)), .07), length * r.random(), r.uniform(.3, 1))
    return out


def flesh(seed, size=1.):
    t = seconds(.22)
    wet = noise(.22, seed, 250 / size, 1500 / size) * np.exp(-t / .035) * (1 + .8 * np.sin(2 * np.pi * 47 * t))
    return mix(.24, (wet, 0, .7), (drum(105 / size, .2, 1.8, .1, seed, .05), 0, .9))


# ---- Türme ----
@effect('armbrust-schuss', 3)
def _(i):
    t = seconds(.3)
    twang = np.sin(2 * np.pi * (150 + 12 * i) * t * (1 - .12 * t)) * np.exp(-t / .05) + .5 * np.sin(2 * np.pi * (410 + 20 * i) * t) * np.exp(-t / .025)
    return mix(.42, (twang, 0, .8), (wood(.8, .15, i), 0, .7), (whoosh(.32, 1200, 4200, i, .2), .015, .7))


@effect('armbrust-treffer', 3)
def _(i):
    return mix(.28, (flesh(20 + i, .8), 0, .8), (wood(.55, .12, 30 + i), 0, .5))


@effect('katapult-schuss', 3)
def _(i):
    return mix(.95, (creak(.16, 60, 110, i), 0, .35), (wood(1.9, .5, 40 + i), .15, 1.), (drum(75, .4, 1.6, .2, i, .1), .15, .8), (whoosh(.7, 250, 1500, 50 + i, .25), .17, .8))


@effect('katapult-treffer', 3)
def _(i):
    return mix(1.4, (boom(52, .8, i, 1200, .2), 0, 1.), (rubble(.9, 60, i, 1.2), .02, .7))


@effect('stein-treffer', 2)
def _(i):
    return mix(.8, (boom(80, .4, 60 + i, 1600, .1), 0, .8), (rubble(.5, 26, 70 + i, .8), .01, .7))


@effect('frost-schuss', 3)
def _(i):
    r = rng(i + 80)
    ice = [(metal(r.uniform(2200, 4200), .5, int(k + 9 * i), .1), .03 * k, .35) for k in range(6)]
    return mix(.75, (whoosh(.55, 2000, 9000, i + 3, .3), 0, .8), *ice)


@effect('frost-treffer', 3)
def _(i):
    r = rng(i + 90)
    shards = [(metal(r.uniform(2600, 6500), .3, int(k + 19 * i), .045), .25 * r.random() ** 2, r.uniform(.2, .6)) for k in range(16)]
    return mix(.6, (noise(.12, i, 2500, 9000) * np.exp(-seconds(.12) / .02), 0, .7), *shards)


@effect('magie-schuss', 3)
def _(i):
    t = seconds(.6)
    f = 320 * 2 ** (1.3 * t / .6) * (1 + .03 * np.sin(2 * np.pi * 31 * t))
    p = 2 * np.pi * np.cumsum(f * (1 + .03 * i)) / RATE
    zap = np.sin(p + 2.2 * np.exp(-t / .2) * np.sin(p * 1.503)) * np.exp(-t / .17) * np.minimum(1, t / .008)
    return mono(reverb(mix(.6, (zap, 0, .8), (whoosh(.45, 900, 5000, i + 7, .2), 0, .35)), .35, size=.7, dark=6000))


@effect('magie-treffer', 3)
def _(i):
    t = seconds(.5)
    p = 2 * np.pi * np.cumsum(900 * np.exp(-t / .16) + 110) / RATE
    burst = np.sin(p + 3 * np.sin(p * .71) * np.exp(-t / .1)) * np.exp(-t / .12)
    return mono(reverb(mix(.6, (burst, 0, .8), (noise(.3, i, 800, 7000) * np.exp(-seconds(.3) / .05), 0, .4), (metal(1500, .5, i, .14), .02, .3)), .35, size=.8, dark=6000))


@effect('turm-gebaut')
def _(i):
    hits = [(wood(1.1, .3, 100 + k), .17 * k, .6 + .1 * (k % 2)) for k in range(4)]
    return mix(1.4, *hits, (boom(70, .5, 3, 700, .12), .78, 1.), (rubble(.35, 14, 5, .9), .8, .4), (metal(1250, .5, 4, .16), .78, .25))


# ---- Mauern, Tore, Fallen ----
@effect('holz-gebaut', 2)
def _(i):
    return mix(1., *[(wood(1. + .1 * i, .3, 110 + k + 9 * i), .19 * k, .75 + .1 * (k == 3)) for k in range(4)], (creak(.25, 30, 70, i), .7, .2))


@effect('stein-gebaut', 2)
def _(i):
    t = seconds(.5)
    grind = noise(.5, i + 3, 200, 1400) * (.6 + .4 * np.abs(np.sin(2 * np.pi * 9 * t))) * np.sin(np.pi * t / .5)
    return mix(1.2, (grind, 0, .5), (boom(75, .4, 8 + i, 900, .09), .48, 1.), (rubble(.3, 12, 9 + i), .5, .4), (metal(1900, .25, i, .05), .8, .3), (metal(1850, .25, i, .05), .98, .3))


@effect('holz-schlag', 4)
def _(i):
    return mix(.4, (wood(1.15 + .12 * i, .38, 120 + i), 0, 1.), (drum(85, .25, 1.4, .2, i, .06), 0, .6))


@effect('stein-schlag', 3)
def _(i):
    return mix(.45, (drum(95, .25, 1.4, .35, i, .05), 0, .9), (rubble(.25, 14, 130 + i, .7), 0, .7))


@effect('eisen-schlag', 3)
def _(i):
    return mix(.8, (metal(300 + 25 * i, .8, i, .22), 0, .7), (drum(80, .25, 1.4, .3, i, .06), 0, .8))


@effect('holz-bruch')
def _(i):
    r = rng(140)
    cracks = [(wood(r.uniform(.6, 1.6), .3, 141 + k), .55 * r.random() ** 1.6, r.uniform(.4, 1)) for k in range(14)]
    return mix(1.5, (boom(60, .7, 4, 900, .16), .02, .8), (creak(.3, 90, 40, 6), 0, .5), *cracks)


@effect('stein-bruch')
def _(i):
    return mix(2.3, (boom(42, 1.4, 6, 700, .4), .03, 1.), (rubble(1.8, 170, 7, 1.3), 0, .8), (rubble(1., 40, 8, 2.2, 1500), .1, .7))


@effect('tor-auf')
def _(i):
    return mix(1.5, (creak(1.15, 24, 60, 11), 0, .9), (wood(1.7, .4, 12), 1.05, .8), (metal(700, .3, 13, .07), 0, .3))


@effect('tor-zu')
def _(i):
    return mix(1.4, (creak(.7, 55, 28, 14), 0, .8), (wood(2., .5, 15), .68, 1.), (boom(65, .4, 16, 600, .1), .68, .7), (metal(620, .4, 17, .1), .8, .4))


@effect('falle-gespannt')
def _(i):
    clicks = [(metal(1500 + 40 * k, .1, k, .02), .075 * k * (1 + .02 * k), .5) for k in range(8)]
    return mix(1., *clicks, (creak(.6, 40, 80, 18), 0, .35), (wood(.9, .2, 19), .72, .9))


@effect('fass-knall', 2, .97)
def _(i):
    return mono(reverb(mix(2.2, (boom(38, 1.6, 20 + i, 2600, .42), 0, 1.), (noise(.09, 21 + i, 500, 9000) * np.exp(-seconds(.09) / .02), 0, .9), (rubble(1.4, 60, 22 + i, .8), .12, .4)), .3, size=1.5, dark=2500))


def loop(x, cross=.25):
    n = int(cross * RATE)
    ramp = np.sqrt(np.linspace(0, 1, n))
    out = x[n:].copy()
    out[-n:] = out[-n:] * ramp[::-1] + x[:n] * ramp
    return out


@effect('rollstein')
def _(i):
    t = seconds(2.45)
    rumble = noise(2.45, 24, 35, 260) * (.7 + .3 * np.sin(2 * np.pi * 2.727 * t)) + .5 * mono(noise(2.45, 25, 300, 1100))
    return loop(mix(2.45, (level(rumble, .8), 0, 1.), (rubble(2.2, 90, 26, 1.1), .05, .35)))


@effect('balken-kreist')
def _(i):
    t = seconds(1.25)
    turn = .5 - .5 * np.cos(2 * np.pi * t * 1.0)
    return loop(level(noise(1.25, 27, 150, 900) * (.25 + turn ** 2) + .3 * np.pad(creak(1.2, 18, 18, 28), (0, len(t)))[:len(t)], .9), .25)


# ---- Untote ----
GROANS = ((62, 88, 58, 'uo'), (74, 104, 70, 'oau'), (55, 70, 50, 'uou'), (84, 120, 76, 'aoo'), (66, 60, 48, 'ou'), (92, 78, 60, 'eao'))


@effect('zombie-stoehnen', 6, .85)
def _(i):
    a, b, c, vowels = GROANS[i]
    length = 1.25 + .22 * (i % 4)
    return fade(voice(length, ((0, a), (length * .35, b), (length, c)), list(vowels), 30 + i, .7, .3, .93 + .03 * (i % 3)), .02, .15)


def throat(length, pitch, vowels, seed, scale=.95, rough=.7, breath=.3, bumps=0, mouth=None):
    """Eine Kehle, die nicht nur einen Bogen singt: `bumps` Silben, `mouth` begrenzt den Klang (Hertz)."""
    r = np.random.default_rng(900 + seed)
    amp = None
    if bumps:
        amp = [(0, 0)]
        for k in range(bumps):
            at, wide = (k + .15) * length / bumps, length / bumps
            amp += [(at + .1 * wide, r.uniform(.6, 1.)), (at + r.uniform(.45, .65) * wide, r.uniform(.3, .7)), (at + .8 * wide, .04)]
        amp += [(length, 0)]
    x = voice(length, pitch, vowels, seed, rough, breath, scale, amp)
    return band(x, None, mouth) if mouth else x


def gurgle(length, seed, depth=.8):
    """Blasen im Hals: unregelmäßiges Zittern der Lautstärke."""
    r = np.random.default_rng(700 + seed)
    n = len(seconds(length))
    knots = int(length * 24) + 2
    return 1 - depth * np.interp(np.arange(n), np.linspace(0, n, knots), r.uniform(0, 1, knots))


# Gemurmel einer Horde: jeder klingt anders. (Länge, Tonhöhen, Laute, Silben, Größe, Rauheit, Hauch, Mund, Blasen)
MURMURS = (
    (1.5, (68, 82, 74, 60), 'uoau', 4, .92, .6, .3, 1500, 0), (1.1, (96, 88, 70), 'aeo', 3, 1.02, .7, .35, 2600, 0),
    (2.1, (52, 58, 50, 44), 'uou', 5, .84, .8, .25, 1100, .5), (.6, (110, 72), 'ao', 0, 1., .9, .3, None, 0),
    (1.8, (80, 126, 118, 64), 'oaao', 0, .97, .5, .5, None, 0), (1.3, (60, 60, 56), 'u', 3, .88, .8, .2, 700, 0),
    (1.6, (74, 90, 66), 'aeau', 4, 1.08, .8, .45, None, .7), (2.4, (46, 64, 70, 40), 'uoou', 0, .8, .9, .4, 1700, .3),
    (.9, (140, 112, 84), 'eae', 2, 1.12, .8, .7, None, 0), (1.9, (88, 70, 92, 58), 'oueo', 6, .95, .5, .3, 1900, 0),
)


@effect('zombie-murmeln', 10, .8)
def _(i):
    length, pitch, sounds, bumps, scale, rough, breath, mouth, bubbles = MURMURS[i]
    x = throat(length, tuple((k * length / (len(pitch) - 1), f) for k, f in enumerate(pitch)), list(sounds), 130 + i, scale, rough, breath, bumps, mouth)
    if bubbles: x = x * gurgle(length, i, bubbles)[:len(x)]
    return fade(x, .02, .14)


@effect('zombie-atem', 3, .6)
def _(i):  # röchelnder Atem: ein, aus
    length = 1.7 + .25 * i
    n = noise(length, 260 + i, 350, 3200) * curve(length, (0, 0), (.3, .5), (.7, .1), (.9, .05), (1.15, .9), (length, 0))
    return fade(mix(length, (formants(n, 'ae' if i == 1 else 'o', .95, 1.), 0, .8), (voice(.75, ((0, 66 + 9 * i), (.75, 48)), ['o', 'u'], 270 + i, 1., .5, .9) * gurgle(.75, 30 + i), .95, .5)), .03, .2)


# ---- Dorfleute ----
VOWEL_SET = ('a', 'o', 'u', 'e', 'ae')


def speech(seed, pitch, scale, syllables, mood='erzählen', speed=1.):
    """Ein Satz in einer Sprache, die es nicht gibt: Silben mit Mitlauten, Satzmelodie, kurze Pausen."""
    r = np.random.default_rng(3000 + seed)
    starts, lengths, at = [], [], .02
    for k in range(syllables):
        long = r.uniform(.11, .17) * (1.55 if k == syllables - 1 else 1.) / speed
        starts.append(at); lengths.append(long)
        at += long + (r.uniform(.09, .16) if r.random() < .16 and k < syllables - 2 else r.uniform(.012, .03)) / speed
    total = at + .1
    end = {'fragen': 1.42, 'erzählen': .8, 'rufen': .92}[mood]
    melody, loud, vowels = [(0, pitch)], [(0, 0)], []
    for k, (a, long) in enumerate(zip(starts, lengths)):
        accent = r.random() < .36 or k == 0
        f = pitch * (1.08 - .16 * k / syllables) * (r.uniform(1.12, 1.26) if accent else r.uniform(.94, 1.05))
        if k == syllables - 1: f = pitch * end
        melody += [(a + .02, f), (a + long * .8, f * (.95 if k < syllables - 1 else (1.08 if mood == 'fragen' else .86)))]
        peak = 1. if accent else r.uniform(.55, .8)
        loud += [(a, .02), (a + .025, peak), (a + long * .65, peak * .8), (a + long, .03)]
    x = np.zeros(len(seconds(total)))
    pitchline = curve(total, *melody, (total, melody[-1][1]))
    loudness = curve(total, *loud, (total, 0))
    for k, (a, long) in enumerate(zip(starts, lengths)):  # jede Silbe mit eigenem Laut, manche gleiten
        i, j = int((a - .015) * RATE) if a > .015 else 0, int((a + long + .02) * RATE)
        v = VOWEL_SET[r.integers(5)]
        glide = [v] if r.random() < .6 else [v, VOWEL_SET[r.integers(5)]]
        part = voice((j - i) / RATE, pitchline[i:j], glide, seed * 31 + k, .12, .1, scale, ((0, 1), ((j - i) / RATE, 1)))
        m = min(len(part), len(x) - i)
        x[i:i + m] += fade(part[:m], .012, .02)
    x = x[:len(loudness)] * loudness[:len(x)]
    parts = [(x, 0, .9)]
    for k, (a, long) in enumerate(zip(starts, lengths)):
        kind = r.random()
        if kind < .22: parts.append((fade(noise(.075, seed * 17 + k, 3800, 8500), .02, .03), max(0, a - .055), r.uniform(.05, .1)))   # s, sch
        elif kind < .5: parts.append((fade(noise(.022, seed * 19 + k, 700, 4200), .001, .015), max(0, a - .02), r.uniform(.12, .22)))  # t, k, p
        elif kind < .62: parts.append((fade(band(voice(.06, ((0, pitch), (.06, pitch)), ['u'], seed * 23 + k, .1, .05, scale), None, 480), .015, .02), max(0, a - .05), .35))  # m, n
    return fade(band(mix(total + .05, *parts), 110 if pitch < 150 else 170, 6500), .005, .05)


def laugh(seed, pitch, scale, count=5):
    parts = []
    for k in range(count):
        f = pitch * (1.35 - .09 * k)
        parts.append((fade(voice(.13, ((0, f * 1.1), (.13, f * .85)), ['a'], 400 + seed + k, .15, .45, scale), .01, .05), .04 + .155 * k, .9 - .11 * k))
        parts.append((fade(noise(.05, 420 + seed + k, 900, 3500), .01, .03), .155 * k, .12))
    return mix(.2 + .155 * count, *parts)


def hum(seed, pitch, notes, scale):
    """Vor sich hin summen."""
    beat, parts = .34, []
    for k, step in enumerate(notes):
        f = pitch * 2 ** (step / 12)
        parts.append((fade(band(voice(beat * 1.1, ((0, f * .98), (.05, f), (beat * 1.1, f)), ['u'], 500 + seed + k, .05, .05, scale), None, 700), .04, .08), beat * k, .8))
    return mix(beat * len(notes) + .3, *parts)


MOODS = ('erzählen', 'fragen', 'erzählen', 'rufen', 'erzählen', 'fragen')


def villager_talk(i, seeds, pitch, scale):
    if i == 12: return laugh(seeds, pitch, scale)
    if i == 13: return hum(seeds, pitch * 1.1, (0, 2, 3, 7, 5, 3, 2, 0), scale)
    voices = (1., .88, 1.12)  # drei verschiedene Leute
    return speech(seeds + i, pitch * voices[i % 3], scale * (1., .97, 1.04)[i % 3], 4 + (i * 5) % 8, MOODS[i % 6], (1., 1.12, .92)[(i // 2) % 3])


@effect('dorf-mann', 14, .75)
def _(i): return villager_talk(i, 100, 118, 1.)


@effect('dorf-frau', 14, .75)
def _(i): return villager_talk(i, 200, 208, 1.17)


@effect('gruss-mann', 3, .8)
def _(i): return speech(320 + i, 128 + 8 * i, 1. + .02 * i, 2 + i % 2, 'rufen' if i else 'fragen')


@effect('gruss-frau', 3, .8)
def _(i): return speech(340 + i, 224 + 10 * i, 1.17, 2 + i % 2, 'rufen' if i else 'fragen')


@effect('hund-bellen', 4, .8)
def _(i):
    bark = lambda s, f: mix(.24, (fade(voice(.16, ((0, f * .8), (.04, f * 1.5), (.16, f * .7)), ['a', 'o'], 600 + s, .7, .6, 1.25), .004, .06), 0, 1.), (fade(noise(.05, 640 + s, 800, 5000), .002, .03), 0, .3))
    f = (270, 310, 240, 290)[i]
    return mix(1., *[(bark(10 * i + k, f * (1 - .05 * k)), .24 * k, 1. - .12 * k) for k in range((2, 1, 3, 2)[i])])


@effect('hund-knurren', 4, .85)
def _(i):  # tiefes Knurren, das in ein Schnappen übergeht
    length = 1.0 + .12 * i
    growl = voice(length, ((0, 70 + 6 * i), (length * .6, 96 + 8 * i), (length, 150)), ['o', 'ae'], 670 + i, 1., .55, 1.15)
    snap = voice(.16, ((0, 230), (.05, 360), (.16, 150)), ['a', 'o'], 680 + i, .9, .6, 1.2)
    return mix(length + .3, (fade(growl, .05, .12), 0, .8), (fade(snap, .004, .05), length * .92, .9 if i % 2 else 0.))


@effect('schaufel', 2, .85)
def _(i):  # Spaten sticht zu, Erde poltert, darunter ein dumpfes Rumoren
    return mix(1.8, (metal(1500 + 90 * i, .25, 690 + i, .05), 0, .3), (noise(.18, 692 + i, 500, 5000) * np.exp(-seconds(.18) / .05), .01, .7),
               (rubble(.8, 34, 694 + i, .6), .22, .7), (boom(48, 1.4, 696 + i, 300, .5), .25, .7))


@effect('ramme', 2, .95)
def _(i):  # Eisen auf Holz, der Stamm dröhnt nach
    return mix(1.4, (drum(62 + 4 * i, .9, 1.6, .3, 700 + i, .3), 0, 1.), (metal(260 + 20 * i, .9, 702 + i, .25), 0, .5), (wood(1.7, .5, 704 + i), .01, .8), (creak(.5, 26, 60, 706 + i), .22, .4))


@effect('klaue', 3, .8)
def _(i):  # Klauen reißen an Stoff
    return mix(.5, (whoosh(.16, 700, 5200, 710 + i, .5), 0, .5), (noise(.12, 713 + i, 900, 7500) * np.exp(-seconds(.12) / .035), .08, .8), (drum(110, .16, 1.4, .3, 716 + i, .05), .08, .7))


@effect('kuh-muh', 3, .75)
def _(i):
    length = 1.5 + .25 * i
    return fade(voice(length, ((0, 105 + 8 * i), (.35, 150 + 6 * i), (length * .75, 138), (length, 96)), ['u', 'o', 'o', 'u'], 680 + i, .3, .2, .7), .06, .3)


@effect('schaf-maeh', 3, .7)
def _(i):
    length = .75 + .15 * i
    x = voice(length, ((0, 330 + 25 * i), (.1, 390 + 20 * i), (length, 300)), ['e', 'ae'], 700 + i, .35, .3, 1.15)
    return fade(x * (.62 + .38 * np.sin(2 * np.pi * (8.5 + i) * seconds(length)[:len(x)])), .03, .12)


@effect('laeufer-fauchen', 4, .85)
def _(i):
    length = .7 + .1 * i
    return fade(voice(length, ((0, 130), (length * .3, 210 + 15 * i), (length, 120)), ['ae', 'a', 'e'], 40 + i, 1., .75, 1.12), .01, .1)


@effect('koloss-knurren', 3)
def _(i):
    return fade(voice(1.9, ((0, 40), (.6, 52 + 4 * i), (1.9, 34)), ['u', 'o', 'u'], 50 + i, .9, .35, .74), .03, .25)


@effect('ritter-knurren', 2, .85)
def _(i):
    groan = voice(1.4, ((0, 58), (.5, 74), (1.4, 50)), ['o', 'u'], 56 + i, .8, .3, .85)
    return mix(1.6, (band(groan, 180, 1700), 0, 1.), (metal(850, .3, i, .07), .3, .2), (metal(980, .3, i + 5, .07), .75, .16))


@effect('koenig-bruellen', 2, .95)
def _(i):
    parts = [(voice(2.4, ((0, 45 * d), (.5, 82 * d + 6 * i), (1.5, 74 * d), (2.4, 38 * d)), ['o', 'a', 'a', 'o'], 60 + i + k, 1., .5, .78 * s), .01 * k, .6) for k, (d, s) in enumerate(((1, 1), (.5, .9), (1.02, 1.08)))]
    return mono(reverb(mix(2.5, *parts), .35, size=2.2, dark=2600))


@effect('zombie-verletzt', 3, .8)
def _(i):
    return mix(.5, (flesh(70 + i), 0, .8), (voice(.4, ((0, 120 + 10 * i), (.4, 80)), ['a', 'o'], 72 + i, .8, .4), .02, .45))


@effect('ritter-verletzt', 3, .8)
def _(i):
    return mix(.5, (metal(1050 + 130 * i, .45, 75 + i, .1), 0, .8), (flesh(78 + i, 1.1), 0, .5))


@effect('zombie-tod', 5, .85)
def _(i):
    length = .95 + .1 * (i % 3)
    cry = voice(length, ((0, 118 + 9 * i), (.2, 135), (length, 48)), ['a', 'o', 'u'], 80 + i, .8, .4, .95)
    return mix(length + .45, (flesh(86 + i), 0, .7), (cry, .03, .8), (drum(62, .35, 1.5, .25, i, .08), length * .85, .7), (flesh(88 + i, 1.4), length * .85, .4))


@effect('koloss-tod', 2)
def _(i):
    return mix(2.6, (voice(1.9, ((0, 66), (.3, 74), (1.9, 28)), ['a', 'o', 'u'], 92 + i, 1., .4, .74), 0, .9), (boom(40, .9, i, 500, .22), 1.6, 1.), (rubble(.4, 10, i), 1.62, .2))


@effect('seuche-platzt', 2)
def _(i):
    t = seconds(.7)
    splash = noise(.7, 96 + i, 250, 2400) * np.exp(-t / .12) * (1 + .7 * np.sin(2 * np.pi * 33 * t))
    r = rng(97 + i)
    drops = [(flesh(int(98 + k + 20 * i), .6), .15 + .6 * r.random(), .2) for k in range(7)]
    return mix(1.1, (splash, 0, .8), (boom(70, .4, 97 + i, 900, .1), 0, .9), *drops)


@effect('hieb', 3, .8)
def _(i):
    return mix(.4, (whoosh(.22, 500, 2400, 100 + i, .5), 0, .6), (flesh(104 + i, 1.1), .1, .7))


# ---- Held ----
@effect('schwert', 4, .85)
def _(i):
    return mix(.6, (whoosh(.24, 900, 5200, 110 + i, .55), 0, .8), (metal(1700 + 160 * i, .5, 114 + i, .13), .13, .4), (flesh(118 + i), .13, .5))


@effect('schritt', 5, .6)
def _(i):
    grit = rubble(.09, 16, 120 + i, .35, 6000)
    return mix(.2, (grit, 0, .5), (drum(85, .1, 1.3, .15, i, .025), 0, .7))


# Wilma: helle Stimme, höhere Formanten (scale) und wenig Rauheit
@effect('wilma-verletzt', 3, .85)
def _(i):
    return mix(.45, (voice(.30, ((0, 300 + 22 * i), (.07, 385 + 15 * i), (.30, 235)), ['a', 'e' if i == 1 else 'a'], 130 + i, .10, .34, 1.22), .02, .8), (flesh(133 + i), 0, .45))


@effect('wilma-faellt')
def _(i):
    return mix(1.8, (voice(.95, ((0, 330), (.16, 400), (.95, 190)), ['a', 'a', 'o'], 136, .12, .38, 1.22), 0, .8), (drum(60, .4, 1.4, .2, 1, .1), 1., .7), (metal(700, .7, 137, .15), 1.03, .4), (metal(930, .5, 138, .1), 1.2, .25))


@effect('rundumschlag')
def _(i):
    return mix(1., (whoosh(.45, 300, 4200, 140, .45), 0, 1.), (whoosh(.4, 500, 5200, 141, .5), .28, .9), (metal(1500, .7, 142, .22), .3, .35))


@effect('kriegsruf')
def _(i):
    shout = [(voice(1.25, ((0, 300 * d), (.16, 420 * d), (.85, 450 * d), (1.25, 310 * d)), ['a', 'a', 'o'], 150 + k, .12, .28, s, ((0, 0), (.05, 1), (.9, .95), (1.25, 0))), .012 * k, g)
             for k, (d, s, g) in enumerate(((1, 1.22, .62), (1.006, 1.19, .42), (.5, 1.05, .22)))]  # Wilma, darunter ein leiser Widerhall wie von alten Hallen
    return mono(reverb(mix(1.5, *shout, (drum(55, .9, 1.6, .2, 3), 0, .7)), .4, size=1.6, dark=3500))


@effect('blitz', 3, .9)
def _(i):
    t = seconds(.5)
    crack = noise(.5, 600 + i, 1500, 9000) * np.exp(-t / .03) * (1 + .9 * np.sign(np.sin(2 * np.pi * (63 + 9 * i) * t)))
    return mix(1.5, (crack, 0, 1.), (boom(72 - 6 * i, 1.2, 603 + i, 700, .32), .03, .8), (rubble(.7, 40, 606 + i, .2, 2600), .10, .3))


@effect('funken', 3, .6)
def _(i):
    t = seconds(.16)
    return mix(.2, (noise(.16, 610 + i, 2600, 11000) * np.exp(-t / .03) * (np.sin(2 * np.pi * (110 + 30 * i) * t) > 0), 0, .8))


@effect('runenkreis')
def _(i):
    out = np.zeros(int(2.4 * RATE))
    for k, n in enumerate(('d4', 'a4', 'd5', 'f#5', 'a5')): place(out, bell(hertz(note(n)), 1.8, 620 + k), .09 * k, .34)
    place(out, flute(hertz(note('d4')), 1.4, 626), .05, .4)
    return mono(reverb(out, .45, size=2., dark=5000))


@effect('windschritt', 1, .75)
def _(i):
    return mix(1.1, (whoosh(.9, 350, 5200, 630, .35), 0, 1.), (whoosh(.6, 900, 7500, 631, .5), .12, .5))


@effect('nebelnacht', 1, .7)
def _(i):  # Wind heult um die Ecken, darin zwei klagende Töne, die nicht recht zusammenpassen
    length = 5.5
    t = seconds(length)
    swell = np.sin(np.pi * np.clip(t / length, 0, 1)) ** 1.4
    howl = sum(noise(length, 660 + k, low, low * 1.35) * (.5 + .5 * np.sin(2 * np.pi * t / (1.9 + .7 * k) + k)) for k, low in enumerate((280, 430, 640)))
    out = howl * swell * .5
    place(out, flute(hertz(note('d5')), 2.0, 664), 1.1, .16)
    place(out, flute(hertz(note('d5') + .6), 2.2, 665), 2.3, .13)
    return mono(reverb(out, .5, size=2.4, dark=3200))


@effect('goldrausch')
def _(i):
    return mono(reverb(mix(1.6, (coins(34, 1., 640), 0, .9), (bell(hertz(note('a5')), 1.2, 641), .02, .3), (bell(hertz(note('d6')), 1.2, 642), .14, .3)), .2, size=1.2, dark=7000))


@effect('aufstieg')
def _(i):
    out = np.zeros(int(2.6 * RATE))
    for k, n in enumerate(('d4', 'f#4', 'a4', 'd5')):
        place(out, brass(hertz(note(n)), .16 if k < 3 else 1.3, k), .13 * k, .42)
        place(out, bell(hertz(note(n) + 12), 1.6, k), .13 * k, .2)
    place(out, brass(hertz(note('a4')), 1.3, 7), .39, .25)
    return mono(reverb(out, .3, size=1.6, dark=5000))


# ---- Beute ----
@effect('kiste')
def _(i):
    return mix(1.7, (metal(1300, .2, 160, .03), 0, .4), (creak(.5, 30, 75, 161), .08, .7), (wood(1.4, .3, 162), .6, .7), (coins(16, .55, 163), .68, .6))


@effect('karte', 1, .7)
def _(i):  # Pergament wird entrollt
    r, t = rng(650), seconds(.5)
    rustle = noise(.5, 651, 900, 6500) * np.interp(t, np.linspace(0, .5, 26), r.uniform(.1, 1, 26)) * np.exp(-t / .3)
    return mix(.6, (rustle, 0, .9), (drum(130, .12, 1.2, .1, 652, .03), .36, .3))


@effect('ort-gehalten')
def _(i):
    out = np.zeros(int(4.2 * RATE))
    for at, names, length in ((0, ('d4', 'f#4', 'a4'), .28), (.3, ('d4', 'f#4', 'a4'), .14), (.46, ('e4', 'a4', 'c#5'), .28), (.78, ('d4', 'a4', 'd5', 'f#5'), 2.)):
        for k, n in enumerate(names): place(out, brass(hertz(note(n)), length, 660 + k), at, .32)
    for k in range(5): place(out, bell(hertz(note('d5')), 1.8, 670 + k), .8 + .45 * k, .16)
    place(out, drum(65, .8, 1.5, .2, 676), .78, .6)
    return mono(reverb(out, .35, size=2., dark=5000))


@effect('ort-gefallen')
def _(i):
    out = np.zeros(int(4. * RATE))
    for at, names, length in ((0, ('d3', 'f3', 'a3'), .7), (.75, ('c3', 'eb3', 'g3'), .7), (1.5, ('bb2', 'd3', 'f3'), 1.8)):
        for k, n in enumerate(names): place(out, brass(hertz(note(n)), length, 680 + k), at, .34)
    for at in (0, .75, 1.5, 2.1): place(out, drum(48, .9, 1.4, .2, 690), at, .6)
    return mono(reverb(out, .4, size=2.2, dark=2600))


@effect('glocke-gross', 1, .95)
def _(i):  # die geweihte Glocke: tiefer Schlag, langer Nachhall, darüber Veits vierter Ton
    return mono(reverb(mix(7.5, (bell(hertz(note('d3')), 7., 940, 1.2), 0, .95), (bell(hertz(note('d4')), 5., 941), .01, .35), (bell(hertz(note('a4')), 4., 942), .5, .16), (drum(58, 1.1, 1.8, .15, 943), 0, .55)), .4, size=2.6, dark=5200))


@effect('chronik', 1, .7)
def _(i):  # Seite umblättern, dann ein leiser Akkord
    page = band(noise(.5, 950), 900, 6500) * curve(.5, (0, 0), (.09, 1), (.2, .3), (.3, .8), (.5, 0))
    return mono(reverb(mix(2.6, (page, 0, .5), *[(bell(hertz(note(n)), 2., 951 + k), .35 + .09 * k, .16) for k, n in enumerate(('d4', 'f4', 'a4'))]), .3, size=1.8, dark=5000))


@effect('glockenteil', 1, .85)
def _(i):  # ein Teil der Glocke gefunden
    return mono(reverb(mix(3.2, *[(bell(hertz(note(n)), 2.4, 960 + k), .16 * k, .34) for k, n in enumerate(('d4', 'a4', 'd5', 'f#5'))], *[(brass(hertz(note(n)), 1.1, 966 + k), .5, .2) for k, n in enumerate(('d4', 'f#4', 'a4'))]), .3, size=1.8, dark=6000))


@effect('drei-kreuze', 1, .85)
def _(i):  # drei Axthiebe in Holz
    out = np.zeros(int(1.9 * RATE))
    for k in range(3): place(out, knock([(170, 1, .06), (410, .7, .035), (980, .5, .015), (2300, .3, .006)], .35, 970 + k, .5), .05 + .42 * k, .9)
    place(out, creak(.5, 12, 26, 975), 1.3, .3)
    return out


@effect('ranken', 1, .85)
def _(i):  # Ranken schießen aus dem Boden
    leaves = band(noise(2., 980), 500, 5200) * curve(2., (0, 0), (.15, 1), (.7, .5), (2., 0))
    return mono(reverb(mix(2.3, (creak(1.7, 30, 9, 981), 0, .7), (leaves, 0, .32), (drum(52, .9, 1.4, .2, 982), .02, .5)), .2, size=1.4, dark=4200))


@effect('muenzen', 3, .7)
def _(i):
    return mix(.7, (coins(6, .22, 165 + i), 0, .9))


@effect('fund')
def _(i):
    out = np.zeros(int(2. * RATE))
    for k, n in enumerate(('a4', 'd5', 'e5', 'a5', 'd6')): place(out, pluck(hertz(note(n)), 1.2, .6, .995, k, False), .07 * k, .5)
    place(out, metal(2100, .9, 170, .3), .02, .18)
    return mono(reverb(out, .35, size=1.4, dark=6500))


@effect('gruft-auf')
def _(i):
    t = seconds(1.5)
    grind = band(noise(1.5, 172), 90, 700) * (.55 + .45 * np.abs(np.sin(2 * np.pi * 7 * t))) * np.sin(np.pi * np.clip(t / 1.5, 0, 1)) ** .5
    return mono(reverb(mix(2.2, (level(grind, .8), 0, .8), (boom(50, .6, 173, 500, .15), 1.45, 1.), (rubble(.5, 14, 174), 1.5, .3)), .35, size=2., dark=2200))


@effect('ausruesten')
def _(i):
    return mix(.5, (noise(.16, 176, 900, 5000) * np.sin(np.pi * seconds(.16) / .16), 0, .25), (metal(1250, .4, 177, .09), .12, .6), (wood(.7, .15, 178), .12, .3))


@effect('gelernt')
def _(i):
    out = np.zeros(int(1.4 * RATE))
    for k, n in enumerate(('d5', 'a5', 'f#5')): place(out, bell(hertz(note(n)), 1.1, k), .09 * k, .4)
    return mono(reverb(out, .3, size=1.2, dark=6000))


# ---- Lage ----
@effect('horn')
def _(i):
    out = np.zeros(int(4.4 * RATE))
    for n, at, length in (('d3', 0, 1.3), ('a3', 1.25, 2.6)):
        for k, d in enumerate((0, .06, -.05)): place(out, brass(hertz(note(n) + d), length, k, .9), at + .02 * k, .4)
    return mono(reverb(out, .45, size=3., dark=2400))


@effect('morgen')
def _(i):
    crow = voice(1.5, ((0, 520), (.16, 640), (.22, 560), (.42, 700), (.5, 620), (.75, 860), (1.05, 800), (1.5, 430)), ['ae', 'e', 'o'], 180, .35, .35, 1.55,
                 ((0, 0), (.04, 1), (.17, .8), (.2, .1), (.25, 1), (.43, .8), (.47, .1), (.55, 1), (1.1, .9), (1.5, 0)))
    out = np.zeros(int(4.5 * RATE))
    place(out, crow, 0, .35)
    for k in range(3): place(out, bell(hertz(note('g3')), 3., k), .9 + 1.05 * k, .4)
    return mono(reverb(out, .4, size=2.4, dark=3800))


@effect('basis-getroffen', 2, .95)
def _(i):
    return mix(1.6, (boom(45, .9, 184 + i, 1000, .25), 0, 1.), (wood(2.2, .5, 186 + i), .01, .7), (bell(233, 1.5, i, 1.6), .02, .35), (rubble(.5, 18, 188 + i), .03, .4))


@effect('koenig-kommt')
def _(i):
    out = np.zeros(int(4.5 * RATE))
    place(out, metal(110, 4.2, 190, 1.9), 0, .6)
    place(out, boom(36, 1.6, 191, 400, .5), 0, .8)
    for k, n in enumerate(('d2', 'd3', 'eb3')): place(out, brass(hertz(note(n)), 2.2, k), .25, .3)
    return mono(reverb(out, .4, size=3., dark=2200))


# ---- Gestalten der Sagen (sagen.hpp) ----
@effect('jagdhorn', 1, .95)
def _(i):
    out = np.zeros(int(5.2 * RATE))
    for n, at, length in (('d3', 0, .28), ('d3', .32, .28), ('a3', .64, 1.1), ('f3', 1.85, .3), ('d3', 2.2, 1.9)):
        for k, d in enumerate((0, .08, -.07)): place(out, brass(hertz(note(n) + d), length, k + 3, .95), at + .015 * k, .4)
    for k in range(9): place(out, wood(.8 + .1 * (k % 3), .12, 700 + k), 2.3 + .17 * k + .05 * (k % 3), .35)  # Hufe
    return mono(reverb(out, .5, size=3.4, dark=2600))


@effect('riese-stampft', 2, .95)
def _(i):
    out = np.zeros(int(4. * RATE))
    for k in range(3): place(out, boom(30 + 2 * i, 1.2, 720 + k + 5 * i, 500, .5), .85 * k, .7 + .15 * k), place(out, rubble(.7, 26, 730 + k + 5 * i), .85 * k + .04, .5)
    return mono(reverb(out, .3, size=2.4, dark=2000))


@effect('fuerst-kommt', 1, .9)
def _(i):
    t = seconds(4.4)
    out = np.zeros(int(5.2 * RATE))
    place(out, noise(4.4, 740, 1500, 6000) * np.sin(np.pi * t / 4.4) ** 2 * (.6 + .4 * np.sin(2 * np.pi * .7 * t)), 0, .16)  # Wind
    for k, n in enumerate(('d4', 'f4', 'a4', 'g#4')): place(out, pluck(hertz(note(n)), 2.2, .5, .997, 740 + k), .38 * k, .5)  # eine Harfe, der letzte Ton ist falsch
    place(out, metal(196, 2.6, 745, 1.4), 1.9, .5)
    for k, n in enumerate(('d2', 'a2')): place(out, brass(hertz(note(n)), 2., k), 2., .3)
    return mono(reverb(out, .5, size=3.4, dark=3000))


# ---- Anzeige ----
@effect('klick', 2, .5)
def _(i):
    return mix(.09, (wood(.42 + .03 * i, .08, 200 + i), 0, 1.))


@effect('nein', 1, .55)
def _(i):
    return mix(.32, (wood(1.6, .14, 203), 0, .8), (wood(1.8, .16, 204), .11, .9))


@effect('modus', 1, .5)
def _(i):
    return mix(.5, (noise(.2, 205, 1200, 5000) * np.sin(np.pi * seconds(.2) / .2) ** 2, 0, .3), (pluck(hertz(62), .4, .5, .99, 6), .05, .7))


# ---- Totenkapelle aus Markneukirchen (band.hpp): alles in d-Moll, damit es zur Musik der Nacht passt ----
def tune(text, beat, play, tail=.6):
    """Kurze Melodie als einzelner Klang."""
    parts, at = [], 0.
    for k, part in enumerate(text.split()):
        name, length = part.split(':')
        if name != 'r': parts.append((play(hertz(note(name)), float(length) * beat, k), at, 1.))
        at += float(length) * beat
    return mix(at + tail, *parts)


@effect('geiger', 5, .85)
def _(i):
    from music import fiddle
    text = ('d5:.5 e5:.5 f5:.5 e5:.5 d5:.5 a4:.5 d5:1.5', 'a5:.5 g5:.5 f5:.5 e5:.5 c#5:.5 e5:.5 d5:1.5', 'bb5:1 a5:.5 g5:.5 a5:2',
            'd5:.25 e5:.25 f5:.25 g5:.25 a5:.5 f5:.5 a5:.5 d6:1.5', 'f5:.5 d5:.5 g#4:1 a4:2')[i]
    return mono(reverb(tune(text, .36, lambda f, l, k: fiddle(f, l * .95, k + 9 * i, .22)), .22, size=1.4))


@effect('trommler', 3, .9)
def _(i):
    skin = lambda k, g: (drum(150, .22, 1.2, .8, 300 + i * 40 + k, .07), g)
    beats = ((0, 1.), (.36, .6), (.54, .6), (.72, 1.), (1.08, .7), (1.26, .5), (1.44, 1.))
    if i == 1: beats = tuple((.055 * k, .35 + .035 * k) for k in range(18)) + ((1.02, 1.1),)
    if i == 2: beats = ((0, 1.), (.18, .5), (.36, .8), (.45, .5), (.54, .8), (.72, 1.), (.90, .5), (1.08, 1.), (1.17, .6), (1.26, .6), (1.44, 1.1))
    return mono(reverb(mix(2.1, *[(sound, at, g) for k, (at, g) in enumerate(beats) for sound, g in (skin(k, g),)]), .2, size=1.4))


@effect('tubist', 3, .9)
def _(i):
    text = ('d2:1 a2:1 d2:1 f2:1.5', 'd2:.5 r:.5 d2:.5 r:.5 a1:.5 r:.5 d2:1.5', 'bb1:1 a1:1 g#1:1 a1:2')[i]
    return mono(reverb(tune(text, .36, lambda f, l, k: brass(f, l * .9, k + i, 1.1)), .22, size=1.6, dark=2600))


@effect('kapellmeister', 2, .95)
def _(i):
    from music import fiddle
    chords = ((('d3', 'a3', 'd4', 'f4', 'd5'), 0, .30), (('d3', 'a3', 'd4', 'f4', 'd5'), .36, .16), (('a2', 'a3', 'c#4', 'e4', 'g4') if i == 0 else ('bb2', 'bb3', 'd4', 'g#4', 'd5'), .54, 1.2))
    parts = [(brass(hertz(note(n)), length, k), at, .3) for names, at, length in chords for k, n in enumerate(names[:4])]
    parts += [(fiddle(hertz(note(names[4])), length, k, .2), at, .3) for k, (names, at, length) in enumerate(chords)]
    parts += [(drum(60, .9, 1.6, .3, 700 + k), at, .9) for k, (_, at, _l) in enumerate(chords)]
    return mono(reverb(mix(2.4, *parts), .35, size=2.2))


@effect('schall-stoss', 2, .9)
def _(i):
    return mix(1.1, (brass(hertz(note('d2')) * (1, .944)[i], .7, i, 1.8), 0, 1.), (whoosh(.8, 160, 900, 710 + i), .05, .5))


@effect('schall-treffer', 2, .9)
def _(i):
    return mix(1.1, (boom(70, .7, 720 + i, 500, .16), 0, .8), (metal(330 + 40 * i, .8, 724 + i, .2), 0, .35), (rubble(.4, 10, 726 + i, .6), .04, .25))


# ---- Öl und Feuer (fire.hpp) ----
def crackle(length, seed, count):
    r = rng(seed)
    out = np.zeros(int(length * RATE))
    for k in range(count):
        t = seconds(r.uniform(.008, .035))
        place(out, band(r.normal(0, 1, len(t)), 900, 6500) * np.exp(-t / r.uniform(.002, .008)), r.uniform(0, length - .05), r.uniform(.15, 1.) ** 2)
    return out


@effect('feuer-zuendet', 2, .95)
def _(i):
    flare = band(noise(2.2, 740 + i), 60, 1500) * curve(2.2, (0, 0), (.10, .35), (.22, 1), (.7, .55), (2.2, 0))
    return mix(2.4, (whoosh(.5, 300, 2600, 742 + i, .7), 0, .5), (flare, .12, 1.), (boom(52, .8, 744 + i, 600, .22), .16, .7), (crackle(2., 746 + i, 60), .25, .5))


@effect('feuer-brennt', 4, .8)
def _(i):
    roar = band(noise(1.9, 750 + i), 70, 700) * curve(1.9, (0, 0), (.35, 1), (1.3, .9), (1.9, 0)) * (1 + .25 * np.sin(2 * np.pi * (2.3 + .4 * i) * seconds(1.9)))
    return mix(1.9, (roar, 0, .7), (crackle(1.85, 760 + i, 46), 0, .9))


# ---- Abgang der Besiegten ----
@effect('plopp', 3, .8)
def _(i):
    t = seconds(.16)
    pop = np.sin(2 * np.pi * np.cumsum(260 + 60 * i + 900 * (t / .16) ** 2) / RATE) * np.exp(-t / .05)
    return mix(.4, (pop, 0, 1.), (whoosh(.22, 900, 3800, 800 + i, .2), .03, .35))


@effect('sternchen', 3, .6)
def _(i):
    t = seconds(.55)
    whistle = np.sin(2 * np.pi * np.cumsum(1900 - 700 * t / .55) / RATE) * curve(.55, (0, 0), (.08, .5), (.55, 0))
    return mix(1.3, (whistle, 0, .5), (metal(3100 + 260 * i, .7, 810 + i, .16), .42, .8), (metal(4650 + 300 * i, .5, 820 + i, .1), .47, .5))


@effect('erdpuff', 3, .7)
def _(i):
    return mix(.6, (drum(80 + 8 * i, .3, 1.7, .1, 830 + i, .3), 0, .8), (rubble(.35, 16, 840 + i, .5), .05, .6))


# ---- Riss am Milmesgrund ----
@effect('riss-auf', 1, .95)
def _(i):
    tear = band(noise(1.7, 850), 300, 6500) * curve(1.7, (0, 0), (.25, .35), (.42, 1), (.6, .4), (1.7, 0)) * (1 + .6 * np.sign(np.sin(2 * np.pi * 31 * seconds(1.7))))
    return mix(2.6, (whoosh(.6, 200, 3000, 851, .9), 0, .5), (tear, 0, .7), (boom(41, 1.6, 852, 500, .5), .42, 1.), (metal(520, 1.6, 853, .6), .45, .3))


# ---- Wut, Superkräfte, Boni (rage.hpp) ----
@effect('wut-voll', 1, .95)
def _(i):
    out = np.zeros(int(2.4 * RATE))
    for k, at in enumerate((0, .16, .32)): place(out, drum(62, .7, 1.7, .25, 860 + k), at, .8)
    for k, n in enumerate(('d3', 'a3', 'd4', 'f#4')): place(out, brass(hertz(note(n)), 1.2, k, 1.2), .46, .32)
    return mono(reverb(out, .3, size=2.2, dark=5000))


@effect('pfeilhagel', 1, .95)
def _(i):
    r, out = rng(870), np.zeros(int(4.6 * RATE))
    for k in range(70):  # erst die Sehnen, dann pfeift und prasselt es
        at = r.uniform(0, 3.7)
        place(out, whoosh(r.uniform(.25, .45), 1500, r.uniform(3500, 6500), 871 + k, .6), at, r.uniform(.12, .35))
        place(out, wood(r.uniform(1., 1.8), .1, 960 + k), at + .42, r.uniform(.1, .3))
    for k in range(9): place(out, pluck(hertz(43 + k % 4), .3, .7, .985, 880 + k), .03 * k, .5)
    return mono(reverb(out, .2, size=2., dark=6000))


@effect('feuerwalze', 1, .95)
def _(i):
    roar = band(noise(5., 890), 60, 1100) * curve(5., (0, 0), (.3, 1), (3., .8), (5., 0)) * (1 + .35 * np.sin(2 * np.pi * 3.1 * seconds(5.)))
    return mix(5.2, (whoosh(.7, 200, 2800, 891, .8), 0, .6), (roar, .1, 1.), (boom(44, 1.2, 892, 600, .35), .2, .9), (crackle(4.6, 893, 190), .3, .9))


@effect('walkuerensturm', 1, .95)
def _(i):
    out = np.zeros(int(5. * RATE))  # Hornruf im Dreiertakt, Frauenstimmen darüber, Schwingen
    for n, at, length in (('d4', 0, .5), ('a4', .42, .22), ('d5', .62, 1.1), ('f#4', 1.7, .5), ('d5', 2.12, .22), ('f#5', 2.32, 1.5)):
        for k, d in enumerate((0, .07)): place(out, brass(hertz(note(n) - 12 + d), length, k, 1.3), at + .015 * k, .4)
    for k, n in enumerate(('d5', 'f#5', 'a5')):
        f = hertz(note(n))
        place(out, voice(3.6, ((0, f * .97), (.4, f), (3.6, f * 1.01)), ['a', 'o', 'a'], 895 + k, .05, .2, 1.18, ((0, 0), (.7, .8), (2.6, .8), (3.6, 0))), .6 + .05 * k, .22)
    for k in range(7): place(out, whoosh(.5, 250, 1900, 900 + k, .7), .35 + .55 * k, .35)
    return mono(reverb(out, .4, size=2.8, dark=5500))


@effect('walkuere-treffer', 3, .85)
def _(i):
    return mix(1.2, (metal(720 + 90 * i, .9, 905 + i, .25), 0, .5), (boom(66, .6, 908 + i, 700, .14), 0, .8), (whoosh(.35, 600, 4200, 911 + i, .2), 0, .4))


@effect('pfeil-boden', 3, .6)
def _(i):
    return mix(.3, (wood(1.3 + .25 * i, .12, 915 + i), 0, .9), (whoosh(.12, 1800, 5200, 918 + i, .8), 0, .3))


@effect('bonus-faellt', 1, .8)
def _(i):
    out = np.zeros(int(1.5 * RATE))
    for k, n in enumerate(('a5', 'c#6', 'e6')): place(out, bell(hertz(note(n)), .9, k), .08 * k, .4)
    return mono(reverb(out, .3, size=1.2, dark=7000))


@effect('bonus-geholt', 1, .85)
def _(i):
    out = np.zeros(int(1.6 * RATE))
    for k, n in enumerate(('d5', 'f#5', 'a5', 'd6')): place(out, bell(hertz(note(n)), 1., 5 + k), .055 * k, .4)
    place(out, whoosh(.4, 700, 5000, 922, .8), 0, .35)
    return mono(reverb(out, .28, size=1.3, dark=7000))


@effect('frostwelle', 1, .9)
def _(i):
    ice = band(noise(1.8, 925), 1800, 8000) * curve(1.8, (0, 0), (.12, 1), (.6, .45), (1.8, 0))
    parts = [(metal(2100 + 330 * k, .8, 926 + k, .2), .08 + .11 * k, .3) for k in range(7)]
    return mix(2.2, (whoosh(1.2, 300, 5200, 924, .3), 0, .6), (ice, 0, .45), *parts)


# ---- Offene Welt ----
@effect('muehlrad', 3, .8)
def _(i):
    out = np.zeros(int(3.3 * RATE))  # Wasser rauscht durchs Rad, jede Schaufel platscht, die Welle knarrt
    rush = band(noise(3.3, 940 + i), 260, 2600) * curve(3.3, (0, 0), (.5, .8), (2.7, .8), (3.3, 0)) * (1 + .3 * np.sin(2 * np.pi * 1.05 * seconds(3.3) + i))
    place(out, rush, 0, .5)
    r = rng(943 + i)
    for k in range(4):
        at = .2 + .72 * k + r.uniform(-.04, .04)
        place(out, band(noise(.35, 950 + 10 * i + k), 350, 3600) * np.exp(-seconds(.35) / .09), at, .55)
        place(out, wood(.55, .2, 980 + 10 * i + k), at + .02, .35)
    place(out, creak(.5, 16, 34, 990 + i), .9 + .4 * i, .35)
    return out


@effect('auftrag-neu', 1, .8)
def _(i):
    out = np.zeros(int(1.3 * RATE))  # Pergament, dann zwei gezupfte Töne
    place(out, band(noise(.3, 995), 1500, 7000) * curve(.3, (0, 0), (.05, 1), (.14, .3), (.2, .8), (.3, 0)), 0, .25)
    for k, n in enumerate(('d4', 'a4')): place(out, pluck(hertz(note(n)), 1., .5, .996, 996 + k), .16 + .13 * k, .6)
    return mono(reverb(out, .2, size=1., dark=5000))


@effect('auftrag-erledigt', 1, .85)
def _(i):
    out = np.zeros(int(2. * RATE))
    for k, n in enumerate(('d4', 'f#4', 'a4', 'd5')): place(out, pluck(hertz(note(n)), 1.3, .6, .996, 1001 + k), .1 * k, .55)
    place(out, coins(5, .4, 1006), .5, .35)
    return mono(reverb(out, .25, size=1.3, dark=6000))


@effect('pferd', 3, .8)
def _(i):
    length = (.9, .7, 1.1)[i]
    out = np.zeros(int((length + .5) * RATE))  # Schnauben: Luft durch flatternde Nüstern, dann ein Huf
    t = seconds(length)
    flutter = .5 + .5 * np.sin(2 * np.pi * np.cumsum(30 - 13 * t / length) / RATE + i)
    air = band(noise(length, 1010 + i), 180, 2400) * (.25 + .75 * flutter ** 2) * curve(length, (0, 0), (.05, 1), (length * .5, .7), (length, 0))
    place(out, air, 0, .7)
    place(out, wood(.25, .1, 1020 + i), length + .1, .4)
    return out
