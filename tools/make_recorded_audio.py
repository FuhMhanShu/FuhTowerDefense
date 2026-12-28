#!/usr/bin/env python3
"""Baut Klänge und Musik aus freien Aufnahmen: verlustfreie Master (WAV, 48 kHz, 24 Bit) und daraus einmal die OGG-Dateien des Spiels.

    tools/audio/hole_quellen.sh                     einmal: Aufnahmen holen (CC0)
    python3 tools/make_recorded_audio.py            alles
    python3 tools/make_recorded_audio.py schwert    nur diese Namen, Musik heißt musik/thema
    python3 tools/make_recorded_audio.py --nur-ogg  OGG-Dateien neu aus den Mastern
    python3 tools/make_recorded_audio.py --katalog  nur docs/audio-katalog.md neu schreiben

Braucht numpy, scipy, numba und ffmpeg. Master landen in FUH_KLANGMASTER (sonst ../klangmaster), nicht im Repo.
tools/make_audio.py überschreibt nichts, was hier entsteht (tools/audio/herkunft.json)."""
import json
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools' / 'audio'))
import numpy as np  # noqa: E402

import loudness  # noqa: E402
import quellen  # noqa: E402
from aufnahmen import KLAENGE, ease, hall, mix  # noqa: E402
from quellen import RATE  # noqa: E402

OUT = ROOT / 'assets' / 'audio'
MASTER = Path(os.environ.get('FUH_KLANGMASTER', ROOT.parent / 'klangmaster'))
ORIGIN = ROOT / 'tools' / 'audio' / 'herkunft.json'
LEVELS = json.loads((ROOT / 'tools' / 'audio' / 'pegel.json').read_text())
CEILING = -1.5  # dBTP im Master


def rate_for(x):
    """Kleinste Abtastrate, bei der nichts Hörbares fehlt: Was darüber liegt, ist 40 bis 50 dB leiser als der Klang.
    Die Engine hält alle Geräusche entpackt im Speicher; das spart auf dem Raspberry Pi über ein Drittel."""
    one = x if x.ndim == 1 else x.mean(axis=1)
    power = np.abs(np.fft.rfft(one)) ** 2
    at = np.fft.rfftfreq(len(one), 1 / RATE)
    for rate, share in ((24000, 1e-5), (32000, 1e-4)):
        if power[at > .45 * rate].sum() < share * power.sum(): return rate
    return 44100


def write(name, x, quality, rate=None):
    """Master schreiben und ihn genau einmal komprimieren."""
    wav = MASTER / f'{name}.wav'
    wav.parent.mkdir(parents=True, exist_ok=True)
    channels = 1 if x.ndim == 1 else x.shape[1]
    noise = np.random.default_rng(1).triangular(-1, 0, 1, x.shape) / 2 ** 23  # Dither
    data = (np.clip(x + noise, -1, 1) * (2 ** 31 - 1)).astype('<i4').tobytes()
    subprocess.run(['ffmpeg', '-y', '-v', 'error', '-f', 's32le', '-ar', str(RATE), '-ac', str(channels), '-i', '-', '-map_metadata', '-1', '-fflags', '+bitexact', '-c:a', 'pcm_s24le', str(wav)], input=data, check=True)
    pack(name, quality, rate or rate_for(x))


DUMPF = ('nacht', 'nebel', 'gruft', 'hoehle', 'stollen', 'kapelle', 'keller', 'abend')


def rate_wide(name): return 24000 if name.split('-')[1] in DUMPF else 32000


def pack(name, quality, rate):
    ogg = OUT / f'{name}.ogg'
    ogg.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['ffmpeg', '-y', '-v', 'error', '-i', str(MASTER / f'{name}.wav'), '-map_metadata', '-1', '-fflags', '+bitexact', '-flags:a', '+bitexact', '-serial_offset', '1', '-ar', str(rate), '-c:a', 'libvorbis', '-q:a', str(quality), str(ogg)], check=True)


def repack():
    """Alle OGG-Dateien neu aus den Mastern, ohne neu zu mischen."""
    for wav in sorted(MASTER.rglob('*.wav')):
        name = wav.relative_to(MASTER).with_suffix('').as_posix()
        music, wide = name.startswith('musik/'), name.startswith('umgebung')
        x = quellen._read(wav, 2 if music or wide else 1)
        pack(name, 5 if music else 3 if wide else 5, 44100 if music else rate_wide(name) if wide else rate_for(x))


def trim(x):
    """Stille am Ende weg (unter -58 dB), weich ausgeblendet."""
    size = np.abs(x) if x.ndim == 1 else np.abs(x).max(axis=1)
    last = np.flatnonzero(size > 10 ** (-58 / 20) * size.max())[-1]
    return ease(x[:min(len(x), last + RATE // 40)], 0, .02)


def target(like):  # sehr laute alte Pegel etwas zurück: Aufnahmen brauchen Platz für ihren Anschlag
    return float(like) if isinstance(like, (int, float)) else min(LEVELS[like], -10.5)


def level(x, wanted):
    """Auf die gewünschte Lautheit bringen; höchstens rund 6 dB Spitzen begrenzen, sonst lieber leiser."""
    x = x * 10 ** ((wanted - loudness.loudest(x, RATE)) / 20)
    over = 20 * np.log10(np.abs(x).max()) - CEILING
    if over > 6: x = x * 10 ** ((6 - over) / 20)
    x = loudness.limit(x, RATE, CEILING)
    extra = loudness.true_peak(x) - CEILING
    return x * 10 ** (-extra / 20) if extra > 0 else x


def sound(name, i):
    """Eine Variante samt der Liste ihrer Quellen."""
    entry = KLAENGE[name]
    quellen.used.clear()
    made = entry['make'](i)
    x = made if isinstance(made, np.ndarray) else mix(made)
    x = x - x.mean(axis=0)
    if not entry['stereo']:
        from aufnahmen import band
        if not entry['loop']: x = band(np.pad(x, (0, RATE // 10)), 32)
        if entry['room']: x = hall(x, entry['room'], entry['size'])
    if entry['longest'] and len(x) > entry['longest'] * RATE: x = ease(x[:int(entry['longest'] * RATE)], 0, 1.5)
    if not entry['loop'] and not entry['stereo']: x = trim(x)
    x = level(x, target(entry['like']))
    sources = sorted({f'{pack}:{file}' for pack, file in quellen.used})
    write(f'{name}-{i + 1}', x, 3 if entry['stereo'] else 5, rate_wide(name) if entry['stereo'] else None)
    return x, sources


def main():
    names = [a for a in sys.argv[1:] if not a.startswith('-')]
    origin = json.loads(ORIGIN.read_text()) if ORIGIN.exists() else {}
    if '--nur-ogg' in sys.argv: repack()
    elif '--katalog' not in sys.argv:
        from musik import STUECKE, spiele
        tracks = {f'musik/{n}' for n in STUECKE}
        if unknown := set(names) - set(KLAENGE) - tracks: sys.exit('Unbekannt: ' + ', '.join(sorted(unknown)))
        for name, entry in KLAENGE.items():
            if names and name not in names: continue
            for old in OUT.glob(f'{name}-*.ogg'):
                if old.stem[len(name) + 1:].isdigit() and int(old.stem[len(name) + 1:]) > entry['count']: old.unlink(), origin.pop(old.stem, None)
            for i in range(entry['count']):
                x, sources = sound(name, i)
                origin[f'{name}-{i + 1}'] = {'quellen': sources, 'schleife': entry['loop']}
            print(f'{name:22} {entry["count"]:2} x  {len(x) / RATE:5.2f} s  {loudness.loudest(x, RATE):6.1f} dB  Spitze {loudness.true_peak(x):5.1f} dBTP', flush=True)
        for name in STUECKE:
            if names and f'musik/{name}' not in names: continue
            quellen.used.clear()
            x = spiele(name)
            write(f'musik/{name}', x, 5, 44100)
            origin[f'musik/{name}'] = {'quellen': sorted({f'{p}:{f}' for p, f in quellen.used}), 'schleife': True}
            print(f'musik/{name:16} {len(x) / RATE:6.1f} s  {loudness.overall(x, RATE):6.1f} LUFS  Spitze {loudness.true_peak(x):5.1f} dBTP', flush=True)
        ORIGIN.write_text(json.dumps(dict(sorted(origin.items())), ensure_ascii=False, indent=0) + '\n')
    import katalog
    katalog.write(ROOT)


if __name__ == '__main__':
    main()
