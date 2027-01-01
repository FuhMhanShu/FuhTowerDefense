#!/usr/bin/env python3
"""Prüft die Klangdateien technisch. Ob etwas gut klingt, entscheidet weiter ein Mensch (docs/audio-abnahme.md).

    python3 tests/check_audio.py

Ohne ffmpeg nur Kopfdaten und Katalog, mit ffmpeg und numpy auch Spitzen, Stille, Schleifen und ob sich Varianten unterscheiden."""
import itertools
import json
import shutil
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(root / 'tools' / 'audio'))
import oggkopf  # noqa: E402

audio = json.loads((root / 'audio.json').read_text())
origin = json.loads((root / 'tools/audio/herkunft.json').read_text())
catalogue = (root / 'docs/audio-katalog.md').read_text()
folder = root / 'assets/audio'
failures = []


def check(ok, what):
    if not ok: failures.append(what)


files = {p.relative_to(folder).with_suffix('').as_posix(): p for p in folder.rglob('*.ogg')}
music = {n for n in files if n.startswith('musik/')}
wide = {n for n in files if n.startswith('umgebung')}
placed = {f[len('assets/audio/'):-4] for cue in audio['sounds'].values() if cue.get('bus') != 'ambient' for f in cue['files']}
check(set(files) == set(origin), f'Herkunft fehlt oder ist überzählig: {sorted(set(files) ^ set(origin))[:5]}')
seconds, memory = {}, 0
for name, path in files.items():
    channels, rate, seconds[name], size = oggkopf.read(path)
    check(rate in (24000, 32000, 44100), f'{name}: Abtastrate {rate}')
    check(channels == (2 if name in music | wide else 1), f'{name}: {channels} Kanäle')
    check(name in music or .05 < seconds[name] < 15, f'{name}: {seconds[name]:.2f} s')
    check(name not in placed or channels == 1, f'{name}: im Raum platziert, muss Mono sein')
    if name not in music: memory += channels * rate * seconds[name] * 2 / 1e6  # die Engine hält 16 Bit je Wert
    family = name if name in music else name.rsplit('-', 1)[0]
    check(f'`{family}`' in catalogue or f'`{family}.ogg`' in catalogue, f'{family}: fehlt im Audiokatalog')
check(memory < 130, f'Geräusche brauchen {memory:.0f} MB Arbeitsspeicher, höchstens 130')
for name, cue in audio['sounds'].items():
    check(len(cue['files']) <= 16, f'{name}: mehr als 16 Dateien')  # Grenze der Engine
    check(cue['files'] or name in ('hero.step', 'hero.strike'), f'{name}: ohne Datei')
check(len(audio['sounds']) <= 256, 'mehr als 256 Ereignisse')  # Grenze der Engine

# Belagerungsmodelle: eigene Ereignisnamen, bereits katalogisierte Mono-Varianten.
siege_cues = {
    'blide': ('wurf', 'treffer'), 'rammbock': ('stoss', 'knarren'),
    'sturmleiter': ('aufstellen', 'aufschlag'), 'schutzwand': ('schieben', 'treffer'),
}
for device, actions in siege_cues.items():
    for action in actions:
        name = f'belagerung.{device}.{action}'
        cue = audio['sounds'].get(name, {})
        variants = cue.get('files', [])
        check(len(set(variants)) >= 2, f'{name}: mindestens zwei verschiedene Varianten')
        check(all(f[len('assets/audio/'):-4] in origin for f in variants), f'{name}: Herkunft')
        check(cue.get('bus', 'effects') == 'effects' and 0 < cue.get('near', 0) < cue.get('far', 0),
              f'{name}: räumlicher Effekt')


if shutil.which('ffmpeg'):
    import numpy as np

    def decode(name):
        channels = 2 if name in music | wide else 1
        raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', str(files[name]), '-f', 'f32le', '-ar', '24000', '-ac', str(channels), '-'], capture_output=True, check=True).stdout
        return np.frombuffer(raw, np.float32).reshape(-1, channels).mean(axis=1)

    shapes = {}
    for name in files:
        x = decode(name)
        size = np.abs(x)
        check(.05 < size.max() <= 1.12, f'{name}: Spitze {size.max():.2f}')  # etwas über 1 ist nur Überschwingen der Kompression
        check(np.isfinite(x).all() and abs(x.mean()) < .01, f'{name}: Gleichanteil')
        if origin[name]['schleife']:
            jump, usual = abs(x[-1] - x[0]), np.percentile(np.abs(np.diff(x)), 99.9)
            check(jump <= 3 * usual + .01, f'{name}: Naht der Schleife springt um {jump:.3f}')
        elif name not in wide:
            loud = np.flatnonzero(size > .02 * size.max())
            check(loud[0] < .5 * 24000, f'{name}: beginnt erst nach {loud[0] / 24000:.2f} s')
            check(len(x) - loud[-1] < 2.6 * 24000, f'{name}: lange Stille am Ende')
            check(size[-24:].max() < .03, f'{name}: endet mit einem Klick')
        if name not in music:  # Fingerabdruck: Verlauf in 8 Bändern über 24 Zeitabschnitte
            parts = [np.abs(np.fft.rfft(p, 2048 if len(p) < 2048 else None)) for p in np.array_split(x, 24)]
            grid = np.array([[np.sqrt((b ** 2).mean() + 1e-12) for b in np.array_split(p, [len(p) * k // 256 for k in (2, 5, 11, 22, 45, 90, 150)])] for p in parts])
            grid = np.log(grid / grid.max() + 1e-4)
            shapes.setdefault(name.rsplit('-', 1)[0], []).append((name, (grid - grid.mean()) / (grid.std() + 1e-9), len(x)))
    for family in shapes.values():
        for (a, x, m), (b, y, n) in itertools.combinations(family, 2):
            check(not (abs(m - n) < 240 and (x * y).mean() > .995), f'{a} und {b} sind fast dasselbe')

if failures: sys.exit('FEHLER\n' + '\n'.join(failures))
print(f'OK: {len(files)} Klangdateien, {len(audio["sounds"])} Ereignisse, {memory:.0f} MB Arbeitsspeicher' + ('' if shutil.which('ffmpeg') else ' (ohne ffmpeg, nur Kopfdaten)'))
