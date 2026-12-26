"""Die Musik: ein Motiv (d f g a), je nach Lage idyllisch, bedrohlich oder feierlich. Eigene Komposition."""
import numpy as np
from synth import (RATE, Song, band, bell, brass, choir, curve, drum, flute, hertz, knock, metal, noise, note, pluck,
                   reverb, rng, seconds, shaker, strings, tone, whoosh)

CHORDS = {'dm': 'd3 a3 d4 f4 a4', 'c': 'c3 g3 c4 e4 g4', 'f': 'f3 c4 f4 a4 c5', 'g': 'g2 d3 g3 b3 d4', 'gm': 'g2 d3 g3 bb3 d4', 'am': 'a2 e3 a3 c4 e4',
          'bb': 'bb2 f3 bb3 d4 f4', 'a': 'a2 e3 a3 c#4 e4', 'd': 'd3 a3 d4 f#4 a4', 'em': 'e3 b3 e4 g4 b4'}


def chord(name):
    return [note(n) for n in CHORDS[name].split()]


def line(song, text, start, play, gain=1., side=0., send=.3, shift=0, seed=0):
    """'d4:1.5 r:1': Noten mit Länge in Schlägen."""
    r = rng(seed)
    beat = start
    for i, part in enumerate(text.split()):
        name, length = part.split(':')
        length = float(length)
        if name != 'r':
            song.add(play(hertz(note(name) + shift), length * song.beat, seed + i), beat, gain * r.uniform(.88, 1), side, send, r.uniform(-.008, .012))
        beat += length
    return beat


def lute(f, length, seed=0):
    return pluck(f, max(1.6, length * 1.6), .45, .9965, seed)


def recorder(f, length, seed=0):
    return flute(f, length * .96, seed)


def horn(f, length, seed=0):
    return brass(f, length, seed)


def bow(f, length, seed=0):
    return strings(f, length * .8, seed, 1500, .025, .07, 3)


def pad(song, names, bars, beats, start=0, gain=.3, bright=1500, low=0, voices=None, send=.5, vowel='o'):
    for i, name in enumerate(names):
        for n in chord(name)[:4]:
            f = hertz(n + low)
            length = bars * beats * song.beat
            x = choir(f, length + .8, vowel, n, .7, 1.) if voices else strings(f, length + .7, n, bright, .5, .9)
            song.add(x, start + i * bars * beats, gain / (1 + .15 * (n > 62)), send=send)


def picking(song, names, pattern, step, per, start=0, gain=.32, side=-.25, seed=1):
    """Akkordzerlegung: `pattern` sind Saiten (0 = Bass)."""
    r = rng(seed)
    for i, name in enumerate(names):
        tones = chord(name)
        for j, string in enumerate(pattern):
            if string is None: continue
            song.add(lute(hertz(tones[string]), step * song.beat * 3, i * 31 + j), start + i * per + j * step,
                     gain * (1.15 if j == 0 else 1) * r.uniform(.8, 1), side, .22, r.uniform(-.006, .01))


def thema():
    s = Song(76, 64)
    names = ['dm', 'c', 'dm', 'am', 'f', 'c', 'gm', 'dm'] * 2
    pad(s, names, 1, 4, gain=.2, bright=1300)
    picking(s, names, [0, 2, 3, 4, 3, 2, 3, 1], .5, 4, gain=.45)
    tune = 'd4:1.5 f4:.5 g4:1 a4:1 g4:2 e4:1 c4:1 d4:1.5 e4:.5 f4:1 d4:1 e4:3 r:1 f4:1.5 g4:.5 a4:1 c5:1 g4:2 e4:1 c4:1 bb3:1 d4:1 g4:1 f4:1 d4:3 r:1'
    line(s, tune, 0, recorder, .14, .2, .55, 12, 3)
    line(s, tune, 32, horn, .2, -.15, .6, 0, 9)
    line(s, tune, 32, recorder, .1, .25, .6, 12, 5)
    pad(s, names[8:], 1, 4, 32, .16, voices=True)
    for bar in range(8, 16):
        for at, f, g in ((0, 58, .5), (2.5, 74, .25), (3, 66, .34)):
            s.add(drum(f, .9, 1.5, .12, bar), bar * 4 + at, g, 0, .5)
    s.add(whoosh(2.2, 400, 5000, 4, .9), 29.2, .12, 0, .6)
    return s.finish(3., 4200)


def tag():
    s = Song(112, 144)  # Dreivierteltakt, 48 Takte
    a, b = ['dm', 'c', 'f', 'c', 'dm', 'am', 'g', 'dm'], ['f', 'c', 'gm', 'dm', 'bb', 'f', 'c', 'dm']
    plan = a + a + b + a + b + a
    picking(s, plan, [0, 3, 4], 1, 3, gain=.6, side=-.3)
    picking(s, plan[16:], [None, None, 2, None, 3, None], .5, 3, 48, .3, .35, 5)
    first = 'd4:2 f4:1 e4:1 g4:1 e4:1 f4:2 a4:1 g4:3 f4:1 e4:1 d4:1 e4:2 c4:1 d4:1 b3:1 d4:1 d4:3'
    second = 'a4:2 c5:1 g4:1 e4:1 g4:1 bb4:2 a4:1 f4:3 d4:1 f4:1 bb4:1 a4:2 f4:1 g4:1 e4:1 c4:1 d4:3'
    for at, text, g, side in ((24, first, .11, .25), (48, second, .11, .25), (96, second, .1, .25), (120, first, .11, .25)):
        line(s, text, at, recorder, g, side, .45, 12, at)
    line(s, first, 72, lute, .7, .3, .3, 0, 7)
    line(s, second, 96, lute, .5, -.1, .3, 0, 8)
    pad(s, plan[16:24], 1, 3, 48, .17, 1200)
    pad(s, plan[32:], 1, 3, 96, .18, 1300)
    for bar in range(16, 48):
        s.add(drum(92, .5, 1.3, .22, bar, .12), bar * 3, .26, .1, .3)
        for at in (1, 2): s.add(shaker(.09, bar * 5 + at), bar * 3 + at, .3 if at == 2 else .22, .4, .2)
        if bar % 2: s.add(drum(130, .3, 1.2, .3, bar + 99, .07), bar * 3 + 2.5, .13, .1, .3)
    return s.finish(1.6, 5000, .75)


def daemmerung():
    s = Song(66, 32)
    for i, n in enumerate(('d2', 'a2', 'd3')):
        s.add(strings(hertz(note(n)), s.length + 2, i, 700, 2, 2), 0, .4, 0, .3)
    line(s, 'd4:4 eb4:4 d4:4 c#4:4 d4:4 f4:4 eb4:4 c#4:4', 0, lambda f, l, k: strings(f, l + .6, k, 1700, .8, .9), .3, .3, .7)
    line(s, 'r:2 a4:2 r:2 bb4:2 r:2 a4:2 r:2 g#4:2 r:2 a4:2 r:2 c5:2 r:2 bb4:2 r:2 a4:2', 0, lambda f, l, k: choir(f, l + 1, 'u', k), .16, -.3, .9)
    for beat in range(0, 32, 2):
        s.add(drum(48, 1.1, 1.4, .06, beat), beat, .7, 0, .4)
        s.add(drum(46, 1., 1.4, .04, beat + 1), beat + .4, .42, 0, .4)
    for at in (6, 14, 22, 30): s.add(lute(hertz(note('d3')), 3, at), at, .2, .4, .8)
    return s.finish(3.4, 2600, .78)


def nacht():
    s = Song(100, 128)
    plan = ['dm', 'dm', 'bb', 'a', 'dm', 'gm', 'bb', 'a'] * 4
    cells = [0, 0, 7, 0, 8, 0, 7, 5]
    for bar, name in enumerate(plan):
        root = chord(name)[0] - (12 if chord(name)[0] >= 48 else 0)
        for j, step in enumerate(cells):
            step = {'a': [0, 0, 7, 0, 10, 0, 7, 4]}.get(name, cells)[j]
            s.add(bow(hertz(root + step + 12), .5 * s.beat, bar * 8 + j), bar * 4 + j * .5, .5 if j % 4 == 0 else .36, -.2, .2)
        s.add(strings(hertz(root), 4 * s.beat + .3, bar, 600, .1, .3, 3), bar * 4, .36, 0, .2)
        hits = ((0, 1.), (1.5, .55), (2.5, .7)) if bar % 4 != 3 else ((0, 1.), (1, .5), (1.5, .6), (2.5, .7), (3, .75), (3.5, .85))
        if bar >= 4:
            for at, g in hits: s.add(drum(54, .9, 1.7, .22, bar * 7 + int(at * 2)), bar * 4 + at, .75 * g, 0, .35)
        if bar >= 8 and bar % 2: s.add(metal(420, .5, bar, .12), bar * 4 + 3, .06, .5, .5)
    pad(s, plan[8:16], 1, 4, 32, .16, voices=True, vowel='o')
    pad(s, plan[24:], 1, 4, 96, .2, voices=True, vowel='a')
    call = 'd3:1.5 f3:.5 g3:1 a3:1 bb3:3 a3:1 g3:1.5 f3:.5 d3:2 c#3:4 d3:1.5 f3:.5 a3:2 bb3:2 g3:2 f3:2 d3:2 e3:4'
    line(s, call, 32, horn, .34, .2, .5, 0, 2)
    line(s, call, 96, horn, .36, .2, .5, 0, 4)
    line(s, call, 96, lambda f, l, k: strings(f, l + .2, k, 2600, .12, .3), .3, -.3, .5, 12, 6)
    high = 'a4:4 bb4:4 a4:2 f4:2 e4:4 d5:4 bb4:4 a4:4 c#5:4'
    line(s, high, 64, lambda f, l, k: strings(f, l + .4, k, 3000, .5, .6), .22, .35, .7, 0, 8)
    return s.finish(2.2, 3400, .85)


def koenig():
    s = Song(132, 128)
    plan = ['dm', 'dm', 'gm', 'a', 'bb', 'gm', 'a', 'a'] * 4
    for bar, name in enumerate(plan):
        root = chord(name)[0] - (12 if chord(name)[0] >= 48 else 0)
        for j in range(8):
            step = (0, 0, 12, 0, 1 if name == 'dm' else 0, 0, 12, 7)[j]
            s.add(bow(hertz(root + step + 12), .5 * s.beat, bar * 8 + j), bar * 4 + j * .5, .5 if j % 2 == 0 else .38, -.2, .15)
        for at, g, f in ((0, 1, 50), (.75, .5, 58), (1.5, .8, 50), (2, .6, 62), (2.75, .5, 58), (3, .85, 50), (3.5, .7, 66)):
            s.add(drum(f, .8, 1.8, .3, bar * 9 + int(at * 4)), bar * 4 + at, .7 * g, .1 if f > 55 else -.1, .3)
        for j in range(4): s.add(shaker(.07, bar * 4 + j, 7000), bar * 4 + j + .5, .3, .4, .15)
        if bar % 8 == 0: s.add(metal(230, 3.5, bar, 1.3), bar * 4, .22, -.3, .5)
        s.add(brass(hertz(root + 12), .7, bar), bar * 4, .3, 0, .4)
    pad(s, plan[8:], 1, 4, 32, .2, voices=True, vowel='a')
    call = 'd3:1 f3:1 g3:1 a3:1 bb3:2 a3:2 g3:1 bb3:1 d4:2 c#4:4 d4:2 bb3:2 g3:2 bb3:2 a3:3 e3:1 a3:4'
    for at in (32, 64, 96): line(s, call, at, horn, .4, .2, .45, 0, at)
    line(s, call, 96, lambda f, l, k: strings(f, l + .1, k, 3200, .08, .2), .3, -.3, .4, 12, 6)
    return s.finish(1.9, 3600, .88)


def gruft():
    s = Song(48, 40, 8.)
    r = rng(17)
    t = seconds(s.length + 3)
    wind = band(noise(s.length + 3, 5), 120, 420) * (.5 + .5 * np.sin(2 * np.pi * t / 11.7)) ** 2
    s.add(wind * np.clip(np.minimum(t, s.length + 3 - t) / 2, 0, 1), 0, .22, 0, .3)
    for n, g in (('d1', .5), ('d2', .45), ('a2', .2)):
        s.add(strings(hertz(note(n)), s.length + 3, 3, 420, 3, 3), 0, g, 0, .3)
    line(s, 'r:4 d3:6 eb3:4 r:4 c#3:6 d3:4 r:4 f3:4 e3:4', 0, lambda f, l, k: choir(f, l * 1.25, 'u', k, 2., 2.5), .3, -.2, 1.)
    for at, n in ((2, 'd4'), (9, 'a3'), (15.5, 'eb4'), (23, 'd4'), (30, 'g#3'), (36, 'a3')): s.add(bell(hertz(note(n)), 5, int(at)), at, .1, r.uniform(-.6, .6), 1.4)
    for _ in range(16):  # Tropfen
        f = r.uniform(900, 2100)
        d = seconds(.12)
        s.add(np.sin(2 * np.pi * (f * d + f * 2.2 * d * d)) * np.exp(-d / .018), r.uniform(0, 40), r.uniform(.05, .13), r.uniform(-.8, .8), 1.8)
    return s.finish(5., 2400, .7)


def sieg():
    s = Song(104, 48)
    names = ['d', 'g', 'd', 'a', 'bb', 'c', 'd', 'd', 'g', 'c', 'd', 'd']
    pad(s, names, 1, 4, gain=.22, bright=2200)
    pad(s, names, 1, 4, gain=.12, voices=True, vowel='a')
    picking(s, names, [0, 2, 3, 4, 3, 2, 4, 3], .5, 4, gain=.26)
    tune = 'd4:1.5 f#4:.5 g4:1 a4:1 b4:2 a4:1 g4:1 f#4:1.5 g4:.5 a4:2 e4:4 f4:1.5 g4:.5 bb4:2 g4:1 a4:1 c5:2 d5:4 a4:4 b4:2 g4:2 c5:2 g4:2 a4:6 r:2'
    line(s, tune, 0, horn, .32, -.1, .5, 0, 1)
    line(s, tune, 0, recorder, .1, .3, .5, 12, 2)
    for bar in range(12):
        for at, g in ((0, .7), (1, .3), (2, .55), (3, .3), (3.5, .3)): s.add(drum(62 if at in (0, 2) else 96, .7, 1.5, .2, bar * 5 + int(at)), bar * 4 + at, g * .7, 0, .35)
    for at in (0, 24): s.add(bell(hertz(note('d5')), 4, at), at, .12, .3, .8)
    return s.finish(2.4, 5000, .8)


def niederlage():
    s = Song(58, 32)
    names = ['dm', 'bb', 'gm', 'a'] * 2
    pad(s, names, 1, 4, gain=.24, bright=1000)
    pad(s, names, 1, 4, gain=.13, voices=True, vowel='u')
    picking(s, names, [0, None, 2, 3, None, 4, 3, None], .5, 4, gain=.28)
    line(s, 'a4:2 f4:1 e4:1 f4:2 d4:2 d4:1.5 e4:.5 g4:1 f4:1 e4:4 d4:2 f4:1 a4:1 g4:1 f4:1 d4:2 bb3:2 d4:2 c#4:3 r:1', 0,
         lambda f, l, k: strings(f, l + .3, k, 2300, .2, .4), .3, .15, .7, 0, 4)
    for bar in range(8): s.add(drum(44, 1.4, 1.3, .05, bar), bar * 4, .5, 0, .6)
    return s.finish(3.6, 3000, .75)


def fiddle(f, length, seed=0, sour=0.):
    """Eine einzelne Geige: schneller Strich, Vibrato, auf Wunsch leicht verstimmt."""
    t = seconds(length)
    f = f * 2 ** (sour * np.sin(seed * 1.7) / 12)
    swing = 1 + .006 * np.sin(2 * np.pi * 5.8 * t + seed) * np.clip((t - .12) / .15, 0, 1) - .035 * np.exp(-t / .025)
    phase = 2 * np.pi * np.cumsum(f * swing) / RATE
    x = sum(g * np.sin(k * phase + .4 * k) for k, g in enumerate((1, .75, .55, .5, .28, .3, .18, .12, .1, .06), 1) if k * f < 11000)
    x += .10 * noise(length, seed, 1800, 7000) * (.35 + np.exp(-t / .03))  # Bogen auf der Saite
    env = np.minimum(1, t / .022) * np.minimum(1, (length - t) / .05) * (.8 + .2 * np.sin(np.pi * t / length))
    return x * np.clip(env, 0, 1) * .34


def totentanz():
    """Die Kapelle spielt auf: schräger Dreher in d-Moll, Tuba und Pauke halten den Takt, die Geige rennt davon."""
    s = Song(152, 192)  # Dreivierteltakt, 64 Takte
    a, b = ['dm', 'dm', 'gm', 'dm', 'bb', 'gm', 'a', 'dm'], ['f', 'c', 'gm', 'dm', 'bb', 'gm', 'a', 'a']
    plan = a + a + b + a + b + a + a + a
    tuba = lambda f, l, k: brass(f, min(l, .34), k, .7)
    for bar, name in enumerate(plan):
        root = chord(name)[0] - (12 if chord(name)[0] >= 50 else 0)
        s.add(tuba(hertz(root if bar % 2 == 0 else root + 7 - (12 if root > 43 else 0)), 1, bar), bar * 3, .55, -.15, .25)
        for at in (1, 2):
            for n in chord(name)[1:4]: s.add(pluck(hertz(n + 12), .35, .5, .985, bar * 7 + at + n), bar * 3 + at, .13, .3, .3)
        s.add(drum(58, .8, 1.6, .2, bar), bar * 3, .62, 0, .35)
        for at in (1, 2): s.add(drum(180, .16, 1.15, .9, bar * 5 + at, .05), bar * 3 + at, .16 if at == 1 else .2, .2, .25)
        if bar % 8 == 7:
            for j in range(6): s.add(drum(180, .14, 1.15, .9, bar * 9 + j, .05), bar * 3 + j * .5, .12 + .025 * j, .2, .25)
    one = ('d5:.5 e5:.5 f5:.5 e5:.5 d5:.5 a4:.5 d5:1 f5:1 a5:1 bb5:.5 a5:.5 g5:.5 f5:.5 e5:.5 g5:.5 f5:1 d5:2 '
           'd5:.5 f5:.5 bb5:1 a5:1 g5:.5 bb5:.5 a5:.5 g5:.5 f5:.5 e5:.5 c#5:.5 e5:.5 a5:.5 g5:.5 e5:.5 c#5:.5 d5:2 r:1 ')
    two = ('a5:1 c6:.5 a5:.5 f5:1 g5:1 e5:.5 g5:.5 c5:1 bb4:.5 d5:.5 g5:1 bb5:1 a5:1.5 f5:.5 d5:1 '
           'bb5:.5 a5:.5 bb5:.5 d6:.5 bb5:1 g5:.5 f5:.5 g5:.5 bb5:.5 g5:1 e5:.5 c#5:.5 a4:.5 c#5:.5 e5:.5 g5:.5 a5:3 ')
    play = lambda f, l, k: fiddle(f, l * .96, k, .12)
    line(s, one, 24, play, .30, .15, .35, 0, 1)
    line(s, two, 48, play, .30, .15, .35, 0, 2)
    line(s, one, 72, play, .32, .15, .35, 0, 3)
    line(s, two, 96, play, .30, .2, .35, 0, 4)
    line(s, one, 120, play, .30, .2, .35, 0, 5)
    line(s, one, 144, play, .32, .1, .35, 0, 6)
    line(s, one, 96 + 24, lambda f, l, k: fiddle(f, l * .9, k + 50, .16), .16, -.45, .4, -5, 7)  # zweite Geige, schön daneben
    line(s, one, 144, lambda f, l, k: fiddle(f, l * .9, k + 70, .16), .18, -.45, .4, -5, 8)
    line(s, one, 168, lambda f, l, k: flute(f, l * .95, k), .20, .4, .4, 0, 9)
    line(s, one, 168, play, .26, -.1, .35, -12, 10)
    pad(s, plan[16:24], 1, 3, 48, .10, voices=True, vowel='o')
    pad(s, plan[32:40], 1, 3, 96, .12, voices=True, vowel='a')
    for at in (0, 48, 96, 144): s.add(bell(hertz(note('d4')), 5, at), at, .12, .5, .9)
    return s.finish(2., 4600, .82)


TRACKS = {'totentanz': totentanz, 'thema': thema, 'tag': tag, 'daemmerung': daemmerung, 'nacht': nacht, 'koenig': koenig, 'gruft': gruft, 'sieg': sieg, 'niederlage': niederlage}
