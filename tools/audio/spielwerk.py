"""Spielt Noten mit echten, einzeln aufgenommenen Tönen: Anschlagstärken, wechselnde Aufnahmen, natürliches Ausklingen."""
import functools
import re

import numpy as np
from numba import njit

import quellen
from quellen import RATE

CLASSES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
_WIND = 'vcsl:Aerophones/Edge-blown Aerophones/Baroque '

# Name: (Dateimuster, erlaubte Oktaven nach MIDI, Einsatz in s, Ausklang in s)
INSTRUMENTS = {
    'laute': (r'gitarre:([A-G]#?)(\d)$', (36, 90), .001, .25),
    'altfloete': (_WIND + r'Alto Recorder/SusVib/AltRecorder_SusVib_([A-G]#?)(\d)', (60, 92), .02, .09),
    'tenorfloete': (_WIND + r'Tenor Recorder/SusVib/\w+?_([A-G]#?)(\d)', (55, 84), .02, .10),
    'bassfloete': (_WIND + r'Bass Recorder/SusVib/\w+?_([A-G]#?)(\d)', (43, 74), .03, .12),
    'floete-kurz': (_WIND + r'Alto Recorder/Staccato/\w+?_([A-G]#?)(\d)', (60, 92), .004, .05),
    'psalter': (r'vcsl:Chordophones/Zithers/Psaltery, Bowed and Plucked/LongBow/BowedPsaltery_([A-G]#?)(\d)', (55, 92), .04, .35),
    'psalter-zupf': (r'vcsl:Chordophones/Zithers/Psaltery, Bowed and Plucked/Pluck/\w+?_([A-G]#?)(\d)', (55, 92), .001, .5),
    'harfe': (r'vcsl:Chordophones/Composite Chordophones/Folk Harp/\w+?_([A-G]#?)(\d)', (30, 100), .001, .6),
    'orgel': (r"vcsl:Aerophones/Edge-blown Aerophones/Renaissance Organ/8'/\w+?_([A-G]#?)(\d)", (36, 96), .03, .15),
    'roehren': (r'vcsl:Idiophones/Struck Idiophones/Tubular Bells 1/chimes_([A-G]#?)(\d)', (48, 90), .0005, 1.2),
    'glas': (r'vcsl:Idiophones/Friction Idiophones/Wine Glasses/Sustains/\w+/glass\d_([A-G]#?)(\d)', (55, 84), .15, .8),
    'geige': (r'vsco:Strings/Solo Violin/Arco Vib/LLVln_ArcoVib_([A-G]#?)(\d)', (55, 100), .015, .10),
    'geige-kurz': (r'vsco:Strings/Solo Violin/spic/LLVln_spic_([A-G]#?)(\d)', (55, 100), .002, .08),
    'geigen': (r'vsco:Strings/Violin Section/susVib/VlnEns_susVib_([A-G]#?)(\d)', (55, 96), .06, .35),
    'geigen-tremolo': (r'vsco:Strings/Violin Section/Trem/\w+?_([A-G]#?)(\d)', (55, 96), .06, .3),
    'bratschen': (r'vsco:Strings/Viola Section/susvib/ViolaEns_susvib_([A-G]#?)(\d)', (48, 84), .06, .35),
    'celli': (r'vsco:Strings/Cello Section/susvib/susvib_([A-G]#?)(\d)', (36, 72), .06, .35),
    'celli-kurz': (r'vsco:Strings/Cello Section/spic/spic_([A-G]#?)(\d)', (36, 72), .002, .12),
    'bass': (r'vsco:Strings/Solo Contrabass/SusVib/BKCtbss_SusVib_([A-G]#?)(\d)', (24, 60), .06, .35),
    'bass-kurz': (r'vsco:Strings/Solo Contrabass/Spic/\w+?_([A-G]#?)(\d)', (24, 60), .002, .12),
    'horn': (r'vsco:Brass/F Horn/sus/MOHorn_sus_([A-G]#?)(\d)', (31, 80), .025, .16),
    'horn-kurz': (r'vsco:Brass/F Horn/stac/MOHorn_stac_([A-G]#?)(\d)', (31, 80), .002, .1),
    'posaune': (r'vsco:Brass/Tenor Trombone/sus/\w+?_([A-G]#?)(\d)', (34, 72), .025, .15),
    'tuba': (r'vsco:Brass/Tuba/sus/Tuba3_sus_([A-G]#?)(\d)', (22, 62), .02, .14),
    'tuba-kurz': (r'vsco:Brass/Tuba/stac/Tuba3_stac_([A-G]#?)(\d)', (22, 62), .002, .08),
}


@njit(cache=True)
def _slide(x, ratio, count):
    """Liest `x` mit veränderter Geschwindigkeit, kubisch dazwischen."""
    out = np.zeros(count)
    for i in range(count):
        at = i * ratio
        k = int(at)
        if k + 2 >= len(x): break
        f = at - k
        a = x[k - 1] if k else x[0]
        b, c, d = x[k], x[k + 1], x[k + 2]
        out[i] = b + .5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)))
    return out


def shift(x, semitones):
    if not semitones: return x
    ratio = 2 ** (semitones / 12)
    return _slide(np.ascontiguousarray(x), ratio, int(len(x) / ratio))


def pitch_of(x, low, high):
    """Grundton in Hertz: Summe der Teiltöne im Spektrum, damit die Oktave stimmt."""
    middle = x[len(x) // 5:len(x) // 5 + int(.6 * RATE)]
    if len(middle) < 4096: middle = x[:int(.6 * RATE)]
    size = 1 << 18
    power = np.abs(np.fft.rfft(middle * np.hanning(len(middle)), size))
    a = np.fft.irfft(power ** 1.0)[:int(RATE / low) + 2]
    first = int(RATE / high)
    return RATE / (first + np.argmax(a[first:]))


def onset(x):
    loud = np.abs(x) > .03 * np.abs(x).max()
    return x[max(0, int(np.argmax(loud)) - int(.004 * RATE)):]


@functools.lru_cache(None)
def tones(name):
    """Alle Aufnahmen eines Instruments: (MIDI mit Verstimmung, Lautstärke, Datei)."""
    pattern, (low, high), *_ = INSTRUMENTS[name]
    before = set(quellen.used)  # das Stimmen zählt nicht als Verwendung
    pack = pattern.split(':', 1)[0]
    match = re.compile(pattern.split(':', 1)[1])
    found = []
    for file in quellen.natural(quellen.folder(pack)):
        hit = match.match(file)
        if not hit: continue
        x = onset(quellen.load(f'{pack}:{file}'))
        if len(x) < 2000: continue
        named = 12 * (int(hit[2]) + 1) + CLASSES[hit[1][0]] + hit[1].count('#')
        heard = 69 + 12 * np.log2(pitch_of(x, 440 * 2 ** ((low - 70) / 12), 440 * 2 ** ((high - 68) / 12)) / 440)
        found.append((named, heard, float(np.sqrt((x[:RATE] ** 2).mean())), f'{pack}:{file}'))
    # Sammlungen zählen Oktaven verschieden: Die Mehrheit der gemessenen Töne entscheidet über den Versatz.
    votes = [12 * round((heard - named) / 12) for named, heard, *_ in found if abs((heard - named + 6) % 12 - 6) < .6]
    octave = max(set(votes), key=votes.count) if votes else 0
    found = [(n + octave + (float((h - n + 6) % 12 - 6) if abs((h - n + 6) % 12 - 6) < .6 else 0.), loud, file) for n, h, loud, file in found]
    if not found: raise SystemExit('Keine Aufnahmen für ' + name)
    quellen.used.clear()
    quellen.used.update(before)
    return found


def _hold(x, count):
    """Verlängert einen gehaltenen Ton: der ruhige Mittelteil läuft mit weicher Überblendung weiter."""
    if len(x) >= count: return x[:count]
    a, b = int(len(x) * .30), int(len(x) * .72)
    cross = min(int(.35 * RATE), (b - a) // 3)
    ramp = np.sin(np.linspace(0, np.pi / 2, cross))
    out = np.zeros(count + len(x))
    out[:b] = x[:b]
    at = b
    while at < count:
        piece = x[a:b]
        out[at - cross:at] = out[at - cross:at] * ramp[::-1] + piece[:cross] * ramp
        end = at - cross + len(piece)
        out[at:end] = piece[cross:]
        at = end
    return out[:count]


RINGS = ('laute', 'harfe', 'psalter-zupf', 'roehren')


def play(name, midi, length, force=.7, seed=0):
    """Ein Ton. `force` 0..1 wählt die Anschlagstärke, `seed` die Aufnahme. Spitze rund 1 bei force = 1."""
    _, _, attack, release = INSTRUMENTS[name]
    rand = np.random.default_rng([seed, int(midi * 100) % 10007])
    every = tones(name)
    near = min(abs(t[0] - midi) for t in every)
    close = sorted((t for t in every if abs(t[0] - midi) < near + 1.1), key=lambda t: t[1])
    at = force * (len(close) - 1) + rand.uniform(-.6, .6)
    root, _, file = close[int(np.clip(round(at), 0, len(close) - 1))]
    x = shift(onset(quellen.load(file)), midi - root + rand.normal(0, .025))
    x = x / np.abs(x[:RATE * 2]).max()
    tail = max(release, 1.4) if name in RINGS else release
    count = int((length + tail) * RATE)
    x = x[:count].copy() if name in RINGS or name.endswith('kurz') else _hold(x, count)
    t = np.arange(len(x)) / RATE
    fade = np.exp(-np.maximum(0, t - length) / (tail * .3)) * np.minimum(1, (t[-1] - t) / .01)
    return x * np.minimum(1, t / attack) * fade * (.35 + .65 * force)
