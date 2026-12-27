"""Klangbausteine: Saiten, Flöte, Streicher, Chor, Trommeln, Rauschen, Stimmen, Hall. Nur numpy und scipy."""
import numpy as np
from scipy.signal import butter, fftconvolve, lfilter, sosfilt

RATE = 44100


def rng(seed):
    return np.random.default_rng(seed)


def seconds(length):
    return np.arange(int(length * RATE)) / RATE


def band(x, low=None, high=None, order=2):
    if low and high:
        sos = butter(order, [low, min(high, 20000)], 'band', fs=RATE, output='sos')
    elif low:
        sos = butter(order, low, 'high', fs=RATE, output='sos')
    else:
        sos = butter(order, min(high, 20000), 'low', fs=RATE, output='sos')
    return sosfilt(sos, x, axis=0)


def fade(x, start=0.003, end=0.02):
    x = x.copy()
    a, b = min(len(x), int(start * RATE)), min(len(x), int(end * RATE))
    shape = (lambda r: r[:, None]) if x.ndim == 2 else (lambda r: r)
    if a: x[:a] *= shape(np.linspace(0, 1, a))
    if b: x[-b:] *= shape(np.linspace(1, 0, b))
    return x


def curve(length, *points):
    """Verlauf aus (Zeit, Wert)-Paaren."""
    t = seconds(length)
    return np.interp(t, [p[0] for p in points], [p[1] for p in points])


def place(target, sound, at, gain=1.0):
    start = int(round(at * RATE))
    if start < 0:
        sound, start = sound[-start:], 0
    end = min(len(target), start + len(sound))
    if end > start:
        target[start:end] += gain * sound[:end - start]


def level(x, peak=0.9):
    top = np.max(np.abs(x))
    return x * (peak / top) if top > 0 else x


def drive(x, amount):
    return np.tanh(x * amount) / np.tanh(amount)


def noise(length, seed, low=None, high=None):
    x = rng(seed).standard_normal(int(length * RATE))
    return band(x, low, high) if low or high else x


def room(size=1.2, dark=3500, seed=5, early=0.35):
    """Stereo-Raumantwort: ein paar frühe Wände, danach dichter, dunkler werdender Hall."""
    r = rng(seed)
    n = int(size * 1.3 * RATE)
    t = np.arange(n) / RATE
    tail = r.standard_normal((n, 2)) * np.exp(-6.9 * t / size)[:, None]
    bright, soft = band(tail, 180, dark), band(tail, 180, dark * .35)
    mix = np.exp(-3.0 * t / size)[:, None]
    out = bright * mix + soft * (1 - mix)
    out[:int(.012 * RATE)] = 0
    out /= np.sqrt(np.sum(out ** 2, axis=0))
    for i in range(7):
        out[int((.009 + .011 * i + r.uniform(0, .006)) * RATE), i % 2] += early * .8 ** i * r.choice([-1, 1])
    return out


def reverb(x, wet=0.25, **kind):
    stereo = np.stack([x, x], 1) if x.ndim == 1 else x
    ir = room(**kind)
    tail = np.stack([fftconvolve(stereo[:, c], ir[:, c]) for c in (0, 1)], 1)
    out = tail * wet
    out[:len(stereo)] += stereo
    return out


def mono(x):
    return x.mean(axis=1) if x.ndim == 2 else x


# ---- Töne ----
def hertz(note):
    return 440.0 * 2 ** ((note - 69) / 12)


NAMES = {'c': 0, 'd': 2, 'e': 4, 'f': 5, 'g': 7, 'a': 9, 'b': 11}


def note(name):
    """'d4', 'bb3', 'f#4' als MIDI-Zahl."""
    n = NAMES[name[0]]
    for c in name[1:-1]:
        n += 1 if c == '#' else -1
    return n + 12 * (int(name[-1]) + 1)


def pluck(f, length, bright=0.5, decay=0.996, seed=1, body=True):
    """Gezupfte Saite (Karplus-Strong) mit Holzkorpus."""
    n = int(length * RATE)
    period = RATE / f - 0.5
    whole = int(period)
    part = period - whole
    burst = rng(seed).uniform(-1, 1, whole + 1)
    burst = lfilter([bright], [1, bright - 1], burst)
    burst -= burst.mean()
    # Zupfstelle: ein Fünftel der Saite
    pick = max(1, whole // 5)
    burst[pick:] -= .7 * burst[:-pick]
    x = np.zeros(n)
    x[:min(n, whole + 1)] = burst[:n]
    a = np.zeros(whole + 3)
    a[0] = 1
    loss = np.convolve([.5, .5], [1 - part, part]) * decay
    a[whole:whole + 3] -= loss
    y = lfilter([1], a, x)
    if body:
        y = y + .5 * band(y, 90, 140) + .6 * band(y, 190, 260) + .35 * band(y, 380, 520)
    return fade(level(y, .8), .0005, min(.15, length / 3))


def tone(f, length, partials, attack=.05, release=.1, vibrato=0., rate=5.2, late=.25, seed=0, wander=0.):
    """Additiver Ton; `partials`: Stärke je Teilton."""
    t = seconds(length)
    depth = vibrato * np.clip((t - late) / .35, 0, 1)
    pitch = f * (1 + depth * np.sin(2 * np.pi * rate * t + seed))
    if wander:
        pitch = pitch * (1 + wander * band(rng(seed + 7).standard_normal(len(t)), None, 3) * 30)
    phase = 2 * np.pi * np.cumsum(pitch) / RATE
    x = sum(a * np.sin(k * phase + k * k * seed) for k, a in enumerate(partials, 1) if k * f < 16000 and a)
    envelope = np.minimum(1, t / attack) * np.minimum(1, (length - t) / release)
    return x * np.clip(envelope, 0, 1)


def flute(f, length, seed=0, gain=1.):
    """Blockflöte: fast reiner Ton, Anblasgeräusch, etwas Luft."""
    x = tone(f, length, [1, .18, .10, .03, .015], .035, .09, .005, 5.0, .3, seed)
    t = seconds(length)
    air = noise(length, seed + 11, f * .9, f * 2.4) * (.02 + .16 * np.exp(-t / .03))
    return gain * (x + air * np.minimum(1, (length - t) / .09))


def strings(f, length, seed=0, bright=2200, attack=.35, release=.5, players=5):
    """Streichergruppe: mehrere leicht verstimmte Stimmen, stereo."""
    r = rng(seed)
    out = np.zeros((int(length * RATE), 2))
    count = int(min(28, 9000 // f))
    partials = [1 / k * (1.2 if k in (2, 3, 5) else 1) for k in range(1, count + 1)]
    for p in range(players):
        v = tone(f * (1 + r.uniform(-.0035, .0035)), length, partials, attack * r.uniform(.8, 1.2), release, .0035, r.uniform(4.6, 5.8), .2, int(r.integers(1000)), .0006)
        side = p / max(1, players - 1)
        out[:, 0] += v * (1 - .7 * side)
        out[:, 1] += v * (.3 + .7 * side)
    return band(out, 90, bright) / players


VOWELS = {'a': (730, 1150, 2500), 'o': (500, 850, 2400), 'u': (330, 700, 2300), 'e': (430, 1900, 2550), 'ae': (650, 1700, 2450)}


def formants(x, vowel, scale=1., tight=1.):
    out = np.zeros_like(x)
    for center, width, gain in zip(VOWELS[vowel], (90, 120, 180), (1., .55, .22)):
        c, w = center * scale, width * tight
        out += gain * band(x, max(40, c - w), c + w, 1)
    return out


def choir(f, length, vowel='o', seed=0, attack=.6, release=.8, voices=6):
    r = rng(seed)
    out = np.zeros((int(length * RATE), 2))
    partials = [1 / k ** .8 for k in range(1, int(min(30, 5200 // f)) + 1)]
    for v in range(voices):
        x = tone(f * (1 + r.uniform(-.005, .005)), length, partials, attack * r.uniform(.7, 1.3), release, .006, r.uniform(4.5, 5.8), .4, int(r.integers(1000)), .001)
        x = formants(x, vowel, r.uniform(.94, 1.08), 1.3) + .06 * x
        side = v / (voices - 1)
        out[:, 0] += x * (1 - .8 * side)
        out[:, 1] += x * (.2 + .8 * side)
    return out / voices * 2.5


def brass(f, length, seed=0, force=1.):
    """Horn: heller, je lauter."""
    t = seconds(length)
    out = np.zeros(len(t))
    swell = np.minimum(1, t / .09) * np.minimum(1, (length - t) / .15) * (1 - .25 * np.exp(-t / .3))
    for k in range(1, 16):
        if k * f > 9000: break
        out += np.clip(swell, 0, 1) ** (1 + .28 * k / force) / k ** .75 * np.sin(2 * np.pi * k * f * (t + .00002 * np.sin(2 * np.pi * 5 * t)) + .3 * k)
    return drive(out * .35, 1.3)


def bell(f, length, seed=0, hard=1.):
    t = seconds(length)
    x = np.zeros(len(t))
    for ratio, gain, life in ((.5, .5, 1.), (1, 1, .8), (1.19, .65, .6), (1.5, .35, .5), (2, .8, .42), (2.52, .3, .28), (3.01, .28, .2), (4.1, .2, .13), (5.4, .13, .08), (6.8, .08, .05)):
        x += gain * (hard if ratio > 2.2 else 1) * np.exp(-t / (life * length * .42)) * np.sin(2 * np.pi * f * ratio * (1 + .0007 * np.sin(ratio)) * t)
    return fade(x * np.minimum(1, t / .002), 0, .05)


# ---- Schlagwerk ----
def drum(f=70, length=.7, drop=1.6, skin=.25, seed=0, life=.22):
    t = seconds(length)
    pitch = f * (1 + (drop - 1) * np.exp(-t / .03))
    x = np.sin(2 * np.pi * np.cumsum(pitch) / RATE) * np.exp(-t / life)
    x += .35 * np.sin(2 * np.pi * np.cumsum(pitch * 1.59) / RATE) * np.exp(-t / (life * .5))
    x += skin * noise(length, seed, 300, 3500) * np.exp(-t / .018)
    return fade(drive(x, 1.4), .001, .05)


def shaker(length=.09, seed=0, high=9000):
    t = seconds(length)
    return fade(noise(length, seed, 3500, high) * np.minimum(1, t / .012) * np.exp(-t / .03), .001, .01) * .3


def knock(modes, length, seed=0, click=.4, tone_life=1.):
    """Angeschlagener Körper: `modes` = (Hertz, Stärke, Ausklang in s)."""
    t = seconds(length)
    r = rng(seed)
    x = np.zeros(len(t))
    for f, gain, life in modes:
        f *= r.uniform(.97, 1.03)
        x += gain * np.exp(-t / (life * tone_life)) * np.sin(2 * np.pi * f * t + r.uniform(0, 6))
    x += click * noise(length, seed + 1, 400, 6000) * np.exp(-t / .006)
    return fade(x, .0005, min(.03, length / 4))


def wood(size=1., length=.4, seed=0):
    return knock([(f / size, g, l) for f, g, l in ((190, 1, .07), (420, .7, .045), (760, .5, .03), (1310, .3, .018), (2150, .15, .01))], length, seed, .5)


def metal(f=900, length=.8, seed=0, life=.35):
    r = rng(seed + 90)
    return knock([(f * q * r.uniform(.98, 1.02), 1 / (1 + .5 * i), life / (1 + .45 * i)) for i, q in enumerate((1, 1.47, 2.09, 2.76, 3.9, 5.3, 6.9, 8.7))], length, seed, .5)


def rubble(length, count, seed=0, size=1., high=3500):
    """Viele kleine Steine, erst dicht, dann einzelne."""
    r = rng(seed)
    out = np.zeros(int((length + .2) * RATE))
    for i in range(count):
        at = length * r.random() ** 2.2
        f = r.uniform(180, 900) / size
        grain = knock([(f, 1, .02 * size), (f * 1.7, .6, .013 * size), (f * 2.9, .3, .008)], .1 * size, int(r.integers(1 << 30)), .8)
        place(out, band(grain, None, high), at, r.uniform(.15, 1.) * (1 - .6 * at / length))
    return out


def whoosh(length, low, high, seed=0, peak=.4):
    """Luftzug: Rauschen, dessen Tonhöhe vorbeizieht."""
    t = seconds(length)
    shape = np.where(t < peak * length, (t / (peak * length)) ** 2, np.clip((length - t) / ((1 - peak) * length), 0, 1) ** 1.5)
    x, out = noise(length, seed), np.zeros(len(t))
    for i, c in enumerate(np.geomspace(low, high, 6)):
        out += band(x, c * .75, c * 1.3) * np.exp(-((shape * 5 - i) / 1.3) ** 2)
    return out * shape


def creak(length, start, end, seed=0):
    """Knarren: Holz ruckt, die Rucke werden dichter oder seltener."""
    r = rng(seed)
    out = np.zeros(int(length * RATE))
    at = 0.
    while at < length - .03:
        rate = start + (end - start) * at / length
        place(out, knock([(310, .6, .012), (640, 1, .01), (1180, .8, .008), (1900, .4, .005)], .05, int(r.integers(1 << 30)), .3), at, r.uniform(.5, 1.))
        at += r.uniform(.8, 1.25) / rate
    return fade(out, .01, .05)


# ---- Stimmen ----
def voice(length, pitch, vowels, seed=0, rough=.5, breath=.25, scale=1., amp=None):
    """Kehle: Impulse mit Zittern, durch wandernde Formanten. `pitch`: Verlauf in Hertz, `vowels`: nacheinander."""
    r = rng(seed)
    t = seconds(length)
    n = len(t)
    f = pitch if isinstance(pitch, np.ndarray) else curve(length, *pitch)
    f = f[:n] * (1 + rough * .05 * np.interp(t, np.linspace(0, length, int(length * 38) + 2), r.standard_normal(int(length * 38) + 2)))
    phase = np.cumsum(f) / RATE
    saw = 1 - 2 * (phase % 1)
    growl = 1 - rough * .75 * (.5 + .5 * np.sign(np.sin(np.pi * phase)))  # jede zweite Schwingung schwächer
    source = band(saw * growl, None, 2600) + breath * band(r.standard_normal(n), 300, 5500) * (.5 + .5 * np.abs(saw))
    out = np.zeros(n)
    k = len(vowels)
    for i, v in enumerate(vowels):
        middle = (i + .5) / k * length if k > 1 else 0
        weight = np.clip(1 - np.abs(t - middle) * k / length, 0, 1) if k > 1 else np.ones(n)
        if k > 1 and i == 0: weight[t < middle] = 1
        if k > 1 and i == k - 1: weight[t > middle] = 1
        out += weight * formants(source, v, scale, 1.2)
    envelope = curve(length, *(amp or ((0, 0), (.12 * length, 1), (.6 * length, .8), (length, 0))))
    return drive(level(out * envelope, 1), 1.4 + rough)


# ---- Musik ----
class Song:
    """Eine Schleife: Alles, was über das Ende hinausklingt, klingt am Anfang weiter."""

    def __init__(self, bpm, beats, tail=5.):
        self.beat = 60. / bpm
        self.length = beats * self.beat
        self.tail = tail
        self.beats = beats
        n = int((self.length + tail) * RATE)
        self.dry, self.wet = np.zeros((n, 2)), np.zeros((n, 2))

    def add(self, sound, beat, gain=1., side=0., send=.3, late=0.):
        stereo = np.stack([sound * min(1, 1 - side), sound * min(1, 1 + side)], 1) if sound.ndim == 1 else sound
        at = beat * self.beat + late
        place(self.dry, stereo, at, gain)
        place(self.wet, stereo, at, gain * send)

    def finish(self, size=2.4, dark=4200, peak=.8):
        n = int(round(self.length * RATE))
        ir = room(size, dark, 9, .2)
        wet = np.stack([fftconvolve(self.wet[:, c], ir[:, c]) for c in (0, 1)], 1)
        total = np.zeros((max(len(wet), len(self.dry)), 2))
        total[:len(self.dry)] += self.dry
        total[:len(wet)] += wet
        loop = np.zeros((n, 2))
        for start in range(0, len(total), n):
            piece = total[start:start + n]
            loop[:len(piece)] += piece
        loop -= loop.mean(axis=0)
        loop = band(np.concatenate([loop[-RATE:], loop]), 28)[RATE:]  # eingeschwungen, damit die Naht passt
        loop /= np.max(np.abs(loop))
        return drive(loop * 1.15, 1.25) * peak


# ---- Klangbild ----
def treble(x, above=2000):
    """Anteil der Energie über `above` Hertz."""
    power = np.abs(np.fft.rfft(mono(x))) ** 2
    return power[np.fft.rfftfreq(len(x), 1 / RATE) > above].sum() / max(power.sum(), 1e-12)


def brighten(x, seed, target, air=.5, most=8.):
    """Macht einen dumpfen Klang klar: weniger Mulm im Bass, dazu Obertöne aus dem Klang selbst und Rauschen, das seinem Verlauf folgt.
    `target` ist der Anteil über 2 kHz, der erreicht werden soll, `air` der Teil Rauschen daran (Anschlag, Splitter, Atem)."""
    y = band(x, 50)
    y = y - .4 * band(y, None, 170)
    y = y + .8 * band(y, 1500)  # was da ist, zuerst
    if treble(y) >= target: return y
    one = mono(y)
    core = band(one, 350, 6000)
    power = np.sqrt(np.maximum(band(core ** 2, None, 60), 0))
    even = core / (power + .02 * power.max() + 1e-9)
    tones = band(np.tanh(2.2 * even) + .35 * np.abs(even) * even, 1900, 11000, 3) * power
    quick = np.sqrt(np.maximum(band(core ** 2, None, 220), 0))
    attack = np.maximum(quick - 1.1 * band(quick, None, 9), 0)
    breath = rng(seed).standard_normal(len(one))
    breath = band(breath, 2600, 12000) * (.35 * quick + 1.6 * attack)
    strong = lambda z: np.sqrt((z ** 2).mean()) + 1e-12
    extra = (1 - air) * tones / strong(tones) + air * breath / strong(breath)
    extra *= strong(one) / strong(extra)
    if y.ndim == 2: extra = extra[:, None]
    low, high = 0., most
    for _ in range(18):
        middle = (low + high) / 2
        if treble(y + middle * extra) < target: low = middle
        else: high = middle
    return y + high * extra


def as_loud(x, before, most=4.):
    """Spitzen weich begrenzen, bis der Klang so laut ist wie `before` (beide auf gleicher Spitze)."""
    x, wanted = level(x, 1.), np.sqrt((level(before, 1.) ** 2).mean())
    low, high = .05, most
    for _ in range(14):
        middle = (low + high) / 2
        if np.sqrt((drive(x, middle) ** 2).mean()) < wanted: low = middle
        else: high = middle
    return drive(x, high)
