"""Die Musik, gespielt mit aufgenommenen Instrumenten. Eigene Kompositionen über das Motiv d f g a.

Wiederkehrende Zeichen: Wilma = Motiv auf Flöte und Laute; Vogtland = Laute und Rahmentrommel im Dreier;
Vogtshorn = steigende Quinte d-a, dunkel; Glocke = Röhrenglocke auf d, hell; Ahnen = Psalter und Orgelpositiv.
Einen Chor gibt es bewusst nicht, es fehlen freie Aufnahmen echter Sänger. Seine Linien spielen Bratschen, Orgel und Psalter."""
import numpy as np
from scipy.signal import fftconvolve

import loudness
import quellen
from aufnahmen import BECKEN, GONG, PAUKE, RAHMEN, SCHELLE, TROMMEL, band, ease, full
from quellen import RATE
from spielwerk import play, shift

NAMES = {'c': 0, 'd': 2, 'e': 4, 'f': 5, 'g': 7, 'a': 9, 'b': 11}
CHORDS = {'dm': 'd3 a3 d4 f4 a4', 'c': 'c3 g3 c4 e4 g4', 'f': 'f3 c4 f4 a4 c5', 'g': 'g2 d3 g3 b3 d4', 'gm': 'g2 d3 g3 bb3 d4', 'am': 'a2 e3 a3 c4 e4',
          'bb': 'bb2 f3 bb3 d4 f4', 'a': 'a2 e3 a3 c#4 e4', 'd': 'd3 a3 d4 f#4 a4', 'em': 'e3 b3 e4 g4 b4'}
STUECKE = {}


def stueck(make):
    STUECKE[make.__name__] = make
    return make


def note(name):
    return NAMES[name[0]] + name[1:-1].count('#') - name[1:-1].count('b') + 12 * (int(name[-1]) + 1)


def chord(name): return [note(n) for n in CHORDS[name].split()]


def raum(size, dark, seed=9):
    r = np.random.default_rng(seed)
    n = int(size * 1.25 * RATE)
    t = np.arange(n) / RATE
    ir = band(r.standard_normal((n, 2)) * np.exp(-6.9 * t / size)[:, None], 180, dark) * (.3 + .7 * np.minimum(1, t / .08))[:, None]
    ir[:int(.018 * RATE)] = 0
    return ir / np.sqrt((ir ** 2).sum(axis=0))


class Stueck:
    """Eine Schleife: Was über das Ende hinausklingt, klingt am Anfang weiter."""

    def __init__(self, bpm, beats, seed=1, tail=6.):
        self.beat, self.beats = 60 / bpm, beats
        self.length = beats * self.beat
        self.dry = np.zeros((int((self.length + tail) * RATE), 2))
        self.wet = np.zeros_like(self.dry)
        self.r = np.random.default_rng(seed)
        self.count = 0

    def add(self, x, beat, gain=1., pan=0., send=.3, late=0.):
        at = int((beat * self.beat + late) * RATE)
        if at < 0: at += int(self.length * RATE)
        x = x[:len(self.dry) - at]
        pair = np.stack([x * np.cos((pan + 1) * np.pi / 4), x * np.sin((pan + 1) * np.pi / 4)], 1) * 1.414 * gain
        self.dry[at:at + len(x)] += pair
        self.wet[at:at + len(x)] += pair * send

    def tone(self, who, midi, beat, beats, gain=.3, pan=0., force=.6, send=.3, loose=.010):
        self.count += 1
        self.add(play(who, midi, beats * self.beat, float(np.clip(force, .05, 1)), self.count), beat, gain, pan, send, self.r.normal(0, loose))

    def line(self, who, text, start, gain=.3, pan=0., force=.6, send=.35, up=0, legato=1., short=None, loose=.010):
        """'d4:1.5 r:1'. Phrasen atmen: zur Mitte hin stärker, betonte Zeiten etwas länger."""
        parts = [(p.split(':')[0], float(p.split(':')[1])) for p in text.split()]
        total, beat = sum(b for _, b in parts), 0.
        for name, long in parts:
            if name != 'r':
                arch = .82 + .3 * np.sin(np.pi * ((beat / max(total, 1) * 4) % 1))
                accent = 1.06 if beat % 1 == 0 else .92
                use = short if short and long * self.beat < .24 else who
                self.tone(use, note(name) + up, start + beat, long * legato, gain * accent * (.85 + .15 * arch), pan, force * arch * self.r.uniform(.92, 1.08), send, loose)
            beat += long
        return start + beat

    def pad(self, names, bars, beats, start=0, gain=.12, force=.4, low=0, who=('celli', 'bratschen', 'bratschen', 'geigen'), send=.5, notes=4):
        for i, name in enumerate(names):
            for k, n in enumerate(chord(name)[:notes]):
                self.tone(who[min(k, len(who) - 1)], n + low, start + i * bars * beats, bars * beats * 1.03, gain, (-.4, .25, .45, -.25)[k % 4], force * (1 + .15 * np.sin(i * 1.3)), send, .02)

    def pick(self, names, pattern, step, per, start=0, gain=.3, pan=-.25, who='laute', force=.55, up=0):
        for i, name in enumerate(names):
            tones = chord(name)
            for j, string in enumerate(pattern):
                if string is None: continue
                self.tone(who, tones[string] + up, start + i * per + j * step, step * 2.6, gain * (1.12 if j == 0 else .95), pan, force * (1.2 if j == 0 else 1) * self.r.uniform(.8, 1.1), .22, .008)

    def hit(self, source, beat, gain=.5, pan=0., st=0., long=1.5, send=.3, high=None):
        x = quellen.load(source)
        top = np.abs(x) > .03 * np.abs(x).max()
        x = shift(x[max(0, int(np.argmax(top)) - 100):][:int(long * 1.4 * RATE)], st)[:int(long * RATE)]
        if high: x = band(x, None, high)
        self.add(ease(full(x), .0005, long * .6) * self.r.uniform(.9, 1.05), beat, gain, pan, send, self.r.normal(0, .006))

    def drum(self, beat, gain=.5, big=True, **how):
        pool = PAUKE if big else RAHMEN
        self.count += 1
        self.hit(pool[(self.count + int(self.r.integers(2)) * 2) % 4], beat, gain, how.pop('pan', 0. if big else .2), **how)

    def horn(self, beat, gain=.3, up=0, long=(1.5, 4)):
        """Zeichen des Vogtshorns: d, dann a."""
        for n, at, b in ((50, 0, long[0]), (57, long[0], long[1])):
            self.tone('horn', n + up, beat + at, b, gain, -.15, .9, .6)
            self.tone('posaune', n + up - 12, beat + at, b, gain * .6, .1, .6, .5)

    def bell(self, beat, gain=.2, midi=74): self.tone('roehren', midi, beat, 4, gain, .3, .5, .7, .004)

    def finish(self, size=2.2, dark=4200, wanted=-16.5):
        n = int(round(self.length * RATE))
        ir = raum(size, dark)
        wet = np.stack([fftconvolve(self.wet[:, c], ir[:, c]) for c in (0, 1)], 1)
        total = np.zeros((max(len(wet), len(self.dry)), 2))
        total[:len(self.dry)] += self.dry
        total[:len(wet)] += wet
        out = np.zeros((n, 2))
        for a in range(0, len(total), n):
            piece = total[a:a + n]
            out[:len(piece)] += piece
        around = np.concatenate([out[-RATE:], out, out[:RATE]])
        out = band(around, 34)[RATE:-RATE]
        for _ in range(3): out = loudness.limit(out * 10 ** ((wanted - loudness.overall(out, RATE)) / 20), RATE, -2.)
        extra = loudness.true_peak(out) + 1.5
        return out * 10 ** (-extra / 20) if extra > 0 else out


def spiele(name): return STUECKE[name]()


THEMA = 'd4:1.5 f4:.5 g4:1 a4:1 g4:2 e4:1 c4:1 d4:1.5 e4:.5 f4:1 d4:1 e4:3 r:1 f4:1.5 g4:.5 a4:1 c5:1 g4:2 e4:1 c4:1 bb3:1 d4:1 g4:1 f4:1 d4:3 r:1'


@stueck
def thema():
    s = Stueck(76, 96, 1)
    names = ['dm', 'c', 'dm', 'am', 'f', 'c', 'gm', 'dm']
    s.pick(names * 3, [0, 2, 3, 4, 3, 2, 3, 1], .5, 4, 0, .34)
    s.line('altfloete', THEMA, 0, .20, .2, .5, .55, 12)
    s.pad(names, 1, 4, 16, .08, .3)
    s.pad(names, 1, 4, 32, .13, .45)
    s.line('horn', THEMA, 32, .26, -.15, .65, .6)
    s.line('psalter', 'a4:4 g4:4 a4:4 e5:4 c5:4 e5:4 d5:4 a4:4', 32, .07, .45, .5, .7)
    s.pad(names, 1, 4, 64, .16, .65)
    s.pad(names, 1, 4, 64, .07, .5, who=('orgel',), notes=5)
    s.line('horn', THEMA, 64, .26, -.15, .8, .6)
    s.line('geigen', THEMA, 64, .17, -.3, .7, .5, 12)
    s.line('altfloete', THEMA, 64, .13, .3, .6, .5, 12)
    for bar in range(8, 24):
        for at, g in ((0, .42), (2.5, .2), (3, .28)): s.drum(bar * 4 + at, g * (.7 if bar < 16 else 1), bar >= 16 and at == 0)
    s.horn(28, .13)
    s.bell(64, .16), s.bell(80, .14), s.bell(94, .10, 69)
    s.hit(BECKEN[1], 61.2, .10, 0, 0, 2.2, .5)
    return s.finish(2.8, 4400)


ERST = 'd4:2 f4:1 e4:1 g4:1 e4:1 f4:2 a4:1 g4:3 f4:1 e4:1 d4:1 e4:2 c4:1 d4:1 b3:1 d4:1 d4:3'
ZWEIT = 'a4:2 c5:1 g4:1 e4:1 g4:1 bb4:2 a4:1 f4:3 d4:1 f4:1 bb4:1 a4:2 f4:1 g4:1 e4:1 c4:1 d4:3'


@stueck
def tag():
    s = Stueck(112, 192, 2)  # Dreivierteltakt, 64 Takte
    a, b = ['dm', 'c', 'f', 'c', 'dm', 'am', 'g', 'dm'], ['f', 'c', 'gm', 'dm', 'bb', 'f', 'c', 'dm']
    plan = a + a + b + a + a + b + b + a
    s.pick(plan, [0, 3, 4], 1, 3, 0, .34, -.3)
    s.pick(plan[16:32], [None, None, 2, None, 3, None], .5, 3, 48, .16, .35)
    s.line('altfloete', ERST, 24, .20, .25, .45, .4, 12)
    s.line('altfloete', ZWEIT, 48, .20, .25, .5, .4, 12)
    s.line('laute', ERST, 72, .36, .25, .6, .3, 12)
    s.line('geige', ERST, 96, .15, .2, .4, .4, 12)
    s.line('tenorfloete', 'a3:3 g3:3 c4:3 g3:3 a3:3 e4:3 b3:3 a3:3', 96, .13, -.35, .4, .4, 12)
    s.line('altfloete', ZWEIT, 120, .17, .3, .55, .4, 12)
    s.line('geige', ZWEIT, 120, .10, -.1, .4, .4)
    s.line('harfe', ZWEIT, 144, .24, .3, .5, .35, 12)
    s.line('altfloete', ERST, 168, .20, .25, .5, .4, 12)
    s.pad(plan[24:56], 1, 3, 72, .055, .3)
    for bar in range(16, 64):
        if 40 <= bar < 48: continue
        s.drum(bar * 3, .22, False, st=1)
        if bar % 2: s.drum(bar * 3 + 2, .11, False, st=3), s.drum(bar * 3 + 2.5, .08, False, st=4)
        s.hit('vcsl:Idiophones/Struck Idiophones/Tambourine 1/Tamb1_Hit_v1_rr1_Mid', bar * 3 + 1, .045, .4, 0, .4)
        s.hit('vcsl:Idiophones/Struck Idiophones/Tambourine 1/Tamb1_Hit_v2_rr1_Mid', bar * 3 + 2, .06, .4, 0, .4)
    return s.finish(1.5, 5200, -18.)


@stueck
def daemmerung():
    s = Stueck(66, 64, 3)
    for n, who, g, p in ((26, 'bass', .15, 0), (38, 'celli', .06, -.2), (50, 'celli', .14, -.2), (45, 'bratschen', .10, .2), (50, 'psalter-zupf', 0, 0)):
        if g:
            for k in range(8): s.tone(who, n + (12 if who == 'bass' else 0), k * 8, 8.4, g, p, .3 + .05 * k, .35, .02)
    low = 'd4:4 eb4:4 d4:4 c#4:4 d4:4 f4:4 eb4:4 c#4:4'
    s.line('bratschen', low, 0, .16, .3, .35, .6)
    s.line('bratschen', low, 32, .18, .3, .55, .6)
    s.line('geigen-tremolo', low, 32, .07, -.4, .4, .7, 12)
    s.line('tenorfloete', 'r:2 a4:2 r:2 bb4:2 r:2 a4:2 r:2 g#4:2 r:2 a4:2 r:2 c5:2 r:2 bb4:2 r:2 a4:2', 0, .10, -.3, .35, .9)
    s.line('psalter', 'r:2 a4:2 r:2 bb4:2 r:2 a4:2 r:2 g#4:2 r:2 a4:2 r:2 c5:2 r:2 bb4:2 r:2 a4:2', 32, .08, -.4, .5, .9, 12)
    for beat in range(0, 64, 2):
        g = .30 + .30 * beat / 64
        s.drum(beat, g, st=-3, high=900), s.drum(beat + .42, g * .6, st=-4, high=700)
    for at in (6, 14, 22, 30, 38, 46, 54, 62): s.tone('laute', 50, at, 3, .16, .4, .5, .7)
    s.horn(24, .10), s.horn(56, .15, long=(1.5, 5))
    return s.finish(3., 3000, -17.5)


RUF = 'd3:1.5 f3:.5 g3:1 a3:1 bb3:3 a3:1 g3:1.5 f3:.5 d3:2 c#3:4 d3:1.5 f3:.5 a3:2 bb3:2 g3:2 f3:2 d3:2 e3:4'


def treiben(s, plan, start=0, gain=.30, from_bar=0):
    """Treibende Achtel in Celli und Bässen, dazu Kriegstrommeln."""
    for bar, name in enumerate(plan):
        root = chord(name)[0] - (12 if chord(name)[0] >= 48 else 0)
        for j, step in enumerate({'a': [0, 0, 7, 0, 10, 0, 7, 4]}.get(name, [0, 0, 7, 0, 8, 0, 7, 5])):
            s.tone('celli-kurz', root + step + 12, start + bar * 4 + j * .5, .4, gain * (1. if j % 4 == 0 else .72), -.25, .85 if j % 4 == 0 else .55, .2, .007)
        for j in (0, 2, 3): s.tone('bass-kurz', root + (0 if root >= 33 else 12), start + bar * 4 + j, .7, gain * .8, .15, .8, .2, .007)
        if bar < from_bar: continue
        hits = ((0, 1.), (1.5, .55), (2.5, .7)) if bar % 4 != 3 else ((0, 1.), (1, .5), (1.5, .6), (2.5, .7), (3, .75), (3.5, .85))
        for at, g in hits:
            s.drum(start + bar * 4 + at, .50 * g, True, pan=-.1)
            if g < .8: s.drum(start + bar * 4 + at, .34 * g, False, pan=.3, st=-2)


@stueck
def nacht():
    s = Stueck(100, 160, 4)
    plan = ['dm', 'dm', 'bb', 'a', 'dm', 'gm', 'bb', 'a'] * 5
    treiben(s, plan, from_bar=4)
    s.horn(12, .22)
    s.line('horn', RUF, 32, .30, .2, .8, .5)
    s.pad(plan[8:16], 1, 4, 32, .09, .5)
    s.line('geigen', 'a4:4 bb4:4 a4:2 f4:2 e4:4 d5:4 bb4:4 a4:4 c#5:4', 64, .16, .35, .7, .6)
    s.line('geige', 'r:16 a5:1 g5:.5 f5:.5 e5:1 f5:1 g5:1 f5:.5 e5:.5 d5:2 f5:1 e5:.5 d5:.5 c#5:1 d5:1 e5:4', 64, .13, .3, .75, .5)
    for bar in range(24, 28): s.hit(TROMMEL[4 + bar % 2], bar * 4 + 3, .12, .3)
    s.pad(plan[24:32], 1, 4, 96, .12, .75)
    s.line('horn', RUF, 96, .30, .2, .95, .5)
    s.line('posaune', RUF, 96, .20, -.2, .8, .4)
    s.line('geigen', RUF, 96, .16, -.35, .85, .5, 24)
    s.line('celli', 'd3:4 d3:4 bb2:4 a2:4 d3:4 g2:4 bb2:4 a2:4', 128, .20, -.1, .6, .4)
    s.line('psalter', 'a5:2 f5:2 d5:4 bb4:2 d5:2 c#5:4 a5:2 f5:2 g5:4 f5:2 d5:2 e5:4', 128, .08, .4, .6, .8)
    s.horn(140, .20)
    s.hit(BECKEN[0], 94.4, .13, 0, 0, 1.9, .5), s.hit(GONG[1], 96, .10, 0, -3, 4)
    return s.finish(2., 3800, -15.5)


@stueck
def koenig():
    s = Stueck(132, 160, 5)
    plan = ['dm', 'dm', 'gm', 'a', 'bb', 'gm', 'a', 'a'] * 5
    for bar, name in enumerate(plan):
        root = chord(name)[0] - (12 if chord(name)[0] >= 48 else 0)
        for j in range(8):
            step = (0, 0, 12, 0, 1 if name == 'dm' else 0, 0, 12, 7)[j]
            s.tone('celli-kurz', root + step + 12, bar * 4 + j * .5, .38, .28 if j % 2 == 0 else .20, -.25, .9 if j % 4 == 0 else .6, .18, .006)
        for at, g, big in ((0, 1, 1), (.75, .5, 0), (1.5, .8, 1), (2, .6, 0), (2.75, .5, 0), (3, .85, 1), (3.5, .7, 0)):
            s.drum(bar * 4 + at, (.46 if big else .32) * g, bool(big), st=0 if big else -1)
        s.tone('tuba', root if root >= 30 else root + 12, bar * 4, 1.4, .24, 0, .8, .35)
        if bar % 8 == 0: s.hit(GONG[0], bar * 4, .16, -.3, -5, 4.5, .5)
    call = 'd3:1 f3:1 g3:1 a3:1 bb3:2 a3:2 g3:1 bb3:1 d4:2 c#4:4 d4:2 bb3:2 g3:2 bb3:2 a3:3 e3:1 a3:4'
    s.horn(16, .28, long=(2, 6))
    for at in (32, 64, 128): s.line('horn', call, at, .30, .2, .95, .45)
    s.line('posaune', call, 64, .22, -.2, .9, .4)
    s.line('posaune', call, 128, .22, -.2, .95, .4, -12)
    s.line('geigen', call, 64, .16, -.35, .85, .45, 24)
    s.line('geigen', call, 128, .18, -.35, .95, .45, 24)
    s.pad(plan[8:16], 1, 4, 32, .10, .6), s.pad(plan[16:24], 1, 4, 64, .07, .7, who=('orgel',), notes=5), s.pad(plan[32:], 1, 4, 128, .12, .85)
    s.line('geigen-tremolo', 'a4:4 bb4:4 a4:4 g#4:4 a4:4 d5:4 c#5:4 e5:4', 96, .14, .3, .8, .5)
    s.line('orgel', 'd4:8 eb4:8 d4:8 c#4:8', 96, .13, -.2, .6, .6)
    s.horn(112, .26, long=(2, 6))
    return s.finish(1.8, 3900, -15.)


@stueck
def gruft():
    s = Stueck(48, 64, 6, 9.)
    for k in range(8): s.tone('bass', 38, k * 8, 8.6, .16, -.2, .15, .4, .03), s.tone('bassfloete', (62, 57, 62, 58)[k % 4], k * 8 + 3, 4, .05, .5, .3, .9)
    s.line('psalter', 'r:4 d5:6 eb5:4 r:4 c#5:6 d5:4 r:4 f5:4 e5:4 r:6 a4:6 bb4:4 r:4 g#4:4', 0, .07, -.3, .3, 1.)
    s.line('glas', 'r:8 d5:7 r:9 eb5:7 r:9 d5:7 r:9 c#5:7', 0, .08, .35, .4, 1.)
    for at, n in ((2, 62), (9, 57), (15.5, 63), (23, 62), (30, 68), (36, 69), (44, 62), (51, 63), (58, 57)): s.bell(at, .10, n if n >= 60 else n + 12)
    for at in (12, 28, 47, 61): s.hit(GONG[2], at, .10, s.r.uniform(-.5, .5), -4, 5, .9)
    for at, n in ((20, 50), (20.5, 53), (21, 55), (22, 57), (52, 50), (52.5, 53), (53, 55), (54, 56)): s.tone('harfe', n, at, 4, .13, .2, .35, .9)
    return s.finish(4.6, 2800, -20.)


@stueck
def sieg():
    s = Stueck(104, 48, 7)
    names = ['d', 'g', 'd', 'a', 'bb', 'c', 'd', 'd', 'g', 'c', 'd', 'd']
    tune = 'd4:1.5 f#4:.5 g4:1 a4:1 b4:2 a4:1 g4:1 f#4:1.5 g4:.5 a4:2 e4:4 f4:1.5 g4:.5 bb4:2 g4:1 a4:1 c5:2 d5:4 a4:4 b4:2 g4:2 c5:2 g4:2 a4:6 r:2'
    s.pad(names, 1, 4, 0, .13, .65), s.pad(names, 1, 4, 0, .05, .5, who=('orgel',), notes=5)
    s.pick(names, [0, 2, 3, 4, 3, 2, 4, 3], .5, 4, 0, .22, -.3), s.pick(names, [0, None, 2, None, 3, None, 4, None], .5, 4, 0, .14, .35, 'harfe', up=12)
    s.line('horn', tune, 0, .28, -.1, .85, .5), s.line('altfloete', tune, 0, .13, .3, .6, .5, 12), s.line('geigen', tune, 16, .14, -.3, .7, .45, 12)
    for bar in range(12):
        for at, g in ((0, .7), (1, .3), (2, .55), (3, .3), (3.5, .3)): s.drum(bar * 4 + at, .5 * g, at in (0, 2) and bar % 2 == 0)
    for at in (0, 8, 16, 24, 32, 40): s.bell(at, .13)
    return s.finish(2.2, 5200, -15.5)


@stueck
def niederlage():
    s = Stueck(58, 64, 8)
    names = ['dm', 'bb', 'gm', 'a']
    s.pick(names * 4, [0, None, 2, 3, None, 4, 3, None], .5, 4, 0, .22, -.2, 'harfe', .4)
    tune = 'a4:2 f4:1 e4:1 f4:2 d4:2 d4:1.5 e4:.5 g4:1 f4:1 e4:4 d4:2 f4:1 a4:1 g4:1 f4:1 d4:2 bb3:2 d4:2 c#4:3 r:1'
    s.line('geige', tune, 0, .20, .15, .4, .6)
    s.pad(names * 2, 1, 4, 32, .10, .35)
    s.line('celli', tune, 32, .20, -.15, .45, .55, -12), s.line('tenorfloete', THEMA, 32, .09, .35, .35, .7)
    for bar in range(8, 16): s.drum(bar * 4, .26, st=-3, high=900)
    s.bell(60, .07)
    return s.finish(3.2, 3400, -18.5)


EINS = ('d5:.5 e5:.5 f5:.5 e5:.5 d5:.5 a4:.5 d5:1 f5:1 a5:1 bb5:.5 a5:.5 g5:.5 f5:.5 e5:.5 g5:.5 f5:1 d5:2 '
        'd5:.5 f5:.5 bb5:1 a5:1 g5:.5 bb5:.5 a5:.5 g5:.5 f5:.5 e5:.5 c#5:.5 e5:.5 a5:.5 g5:.5 e5:.5 c#5:.5 d5:2 r:1')
ZWEI = ('a5:1 c6:.5 a5:.5 f5:1 g5:1 e5:.5 g5:.5 c5:1 bb4:.5 d5:.5 g5:1 bb5:1 a5:1.5 f5:.5 d5:1 '
        'bb5:.5 a5:.5 bb5:.5 d6:.5 bb5:1 g5:.5 f5:.5 g5:.5 bb5:.5 g5:1 e5:.5 c#5:.5 a4:.5 c#5:.5 e5:.5 g5:.5 a5:3')


@stueck
def totentanz():
    s = Stueck(152, 216, 9)  # Dreivierteltakt, 72 Takte
    a, b = ['dm', 'dm', 'gm', 'dm', 'bb', 'gm', 'a', 'dm'], ['f', 'c', 'gm', 'dm', 'bb', 'gm', 'a', 'a']
    plan = a + a + b + a + b + a + a + b + a
    for bar, name in enumerate(plan):
        root = chord(name)[0] - (12 if chord(name)[0] >= 50 else 0)
        quiet = 40 <= bar < 48
        s.tone('tuba-kurz', root if bar % 2 == 0 else root + 7 - (12 if root > 43 else 0), bar * 3, .8, .34, -.15, .75, .25)
        for at in (1, 2):
            for n in chord(name)[1:4]: s.tone('laute', n + 12, bar * 3 + at, .3, .10, .3, .6, .2, .007)
        if not quiet: s.drum(bar * 3, .36)
        for at in (1, 2): s.hit(TROMMEL[(bar + at) % 2], bar * 3 + at, .10 if at == 1 else .13, .2, 0, .4, .2)
        if bar % 8 == 7:
            for j in range(6): s.hit(TROMMEL[(2, 6, 3, 7, 4, 5)[j]], bar * 3 + j * .5, .07 + .018 * j, .2, 0, .4, .2)
    solo = dict(short='geige-kurz', legato=.92)
    s.line('geige', EINS, 24, .22, .15, .75, .3, **solo), s.line('geige', ZWEI, 48, .22, .15, .8, .3, **solo), s.line('geige', EINS, 72, .22, .15, .85, .3, **solo)
    s.line('geige', EINS, 72, .11, -.45, .6, .35, -5 + .10, **solo)  # zweite Geige, knapp daneben
    s.line('geige', ZWEI, 96, .22, .2, .85, .3, **solo)
    s.line('altfloete', EINS, 120, .19, .35, .6, .4, 0, short='floete-kurz'), s.line('posaune', 'd3:3 f3:3 g3:3 a3:3 bb3:3 g3:3 c#3:3 d3:3', 120, .14, -.3, .5, .4)
    s.line('geige', EINS, 144, .20, .1, .9, .3, **solo), s.line('geige', EINS, 144, .12, -.45, .7, .35, -5 + .08, **solo)
    s.line('horn', 'c4:3 g3:3 bb3:3 a3:3 bb3:3 d4:3 c#4:3 e4:3', 168, .15, -.2, .6, .4), s.line('geige', ZWEI, 168, .22, .2, .95, .3, **solo)
    s.line('geige', EINS, 192, .20, -.1, .95, .3, **solo), s.line('altfloete', EINS, 192, .13, .4, .7, .35, 0, short='floete-kurz')
    for at in (0, 72, 144): s.bell(at, .11, 74)
    return s.finish(1.7, 4800, -15.5)


@stueck
def finale():
    """Die Nacht in Plauen: Das Horn ruft, die Glocke antwortet, Wilmas Thema setzt sich durch."""
    s = Stueck(108, 160, 10)
    plan = ['dm', 'bb', 'c', 'dm', 'gm', 'bb', 'a', 'a']
    treiben(s, plan * 5, gain=.27, from_bar=2)
    s.horn(8, .28), s.bell(14, .22), s.horn(24, .28), s.bell(30, .22)
    lead = 'd4:1.5 f4:.5 g4:1 a4:1 bb4:2 a4:1 f4:1 g4:1.5 a4:.5 g4:1 e4:1 f4:2 d4:2 d4:1.5 g4:.5 bb4:1 a4:1 f4:2 d4:2 e4:1.5 f4:.5 e4:1 c#4:1 a3:4'
    s.line('horn', lead, 32, .29, .15, .8, .5), s.pad(plan, 1, 4, 32, .10, .6)
    s.line('geigen', lead, 64, .18, -.3, .85, .5, 12), s.line('horn', RUF, 64, .20, .25, .85, .5), s.pad(plan, 1, 4, 64, .11, .7)
    s.line('altfloete', lead, 96, .19, .25, .6, .6, 12), s.line('psalter', 'f5:4 d5:4 e5:4 a5:4 bb5:4 f5:4 e5:4 c#5:4', 96, .08, -.4, .5, .8), s.horn(116, .24)
    names = ['d', 'g', 'c', 'd', 'g', 'bb', 'c', 'a']
    bright = 'd4:1.5 f#4:.5 g4:1 a4:1 b4:2 a4:1 g4:1 g4:1.5 a4:.5 g4:1 e4:1 f#4:2 d4:2 d4:1.5 g4:.5 b4:1 a4:1 bb4:2 f4:2 g4:1.5 a4:.5 g4:1 e4:1 a4:4'
    s.pad(names, 1, 4, 128, .13, .9)
    for who, up, g, p in (('horn', 0, .30, .15), ('posaune', -12, .20, -.15), ('geigen', 12, .19, -.35), ('altfloete', 12, .10, .35)): s.line(who, bright, 128, g, p, .95, .5, up)
    for at in (128, 136, 144, 152): s.bell(at, .22)
    s.hit(BECKEN[1], 124.2, .14, 0, 0, 2.3, .5), s.hit(GONG[0], 128, .12, 0, -2, 4)
    return s.finish(2.2, 4200, -15.)
