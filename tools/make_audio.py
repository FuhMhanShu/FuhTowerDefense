#!/usr/bin/env python3
"""Erzeugt alle Klänge und die Musik des Spiels nach assets/audio (OGG). Braucht numpy, scipy, ffmpeg.

    python3 tools/make_audio.py            alles
    python3 tools/make_audio.py schwert    nur diese Namen

Dieselben Zahlen ergeben dieselben Samples. Eigene Aufnahmen dürfen Dateien ersetzen: gleicher Name, fertig.
"""
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent / 'audio'))
import numpy as np  # noqa: E402
from effects import EFFECTS  # noqa: E402
from music import TRACKS  # noqa: E402
from synth import RATE, level  # noqa: E402

OUT = Path(__file__).parent.parent / 'assets' / 'audio'


def write(path, samples, quality):
    channels = 1 if samples.ndim == 1 else samples.shape[1]
    data = (np.clip(samples, -1, 1) * 32767).astype('<i2').tobytes()
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 's16le', '-ar', str(RATE), '-ac', str(channels), '-i', '-', '-map_metadata', '-1',
                    '-fflags', '+bitexact', '-flags:a', '+bitexact', '-serial_offset', '1', '-c:a', 'libvorbis', '-q:a', str(quality), str(path)], input=data, check=True)
    print(f'{path.name:28} {len(samples) / RATE:6.2f} s  Spitze {np.abs(samples).max():.2f}  RMS {np.sqrt((samples ** 2).mean()):.3f}  {path.stat().st_size // 1024} KB')


def trim(x):
    """Ausklang unter -55 dB weglassen, weich beendet."""
    loud = np.nonzero(np.abs(x) > .0018 * np.abs(x).max())[0]
    x = x[:min(len(x), loud[-1] + RATE // 50)].copy()
    n = min(len(x), RATE // 50)
    x[-n:] *= np.linspace(1, 0, n)
    return x


LOOPS = {'rollstein', 'balken-kreist'}


def main():
    wanted = set(sys.argv[1:])
    if unknown := wanted - set(EFFECTS) - set(TRACKS): sys.exit('Unbekannt: ' + ', '.join(sorted(unknown)))
    (OUT / 'musik').mkdir(parents=True, exist_ok=True)
    for name, (make, count, peak) in EFFECTS.items():
        if wanted and name not in wanted: continue
        for i in range(count): write(OUT / f'{name}-{i + 1}.ogg', level(make(i) if name in LOOPS else trim(make(i)), peak), 4)
    for name, make in TRACKS.items():
        if not wanted or name in wanted: write(OUT / 'musik' / f'{name}.ogg', make(), 3)


if __name__ == '__main__':
    main()
