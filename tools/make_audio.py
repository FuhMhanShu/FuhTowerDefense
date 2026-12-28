#!/usr/bin/env python3
"""Früherer, rein berechneter Klangsatz. Heute kommen alle Klänge aus Aufnahmen: tools/make_recorded_audio.py.

    python3 tools/make_audio.py                         berechnet nur, was keine Aufnahme hat (zurzeit pferd)
    python3 tools/make_audio.py schwert --ueberschreiben  ersetzt die Aufnahme bewusst durch den berechneten Klang

Dateien aus tools/audio/herkunft.json bleiben ohne --ueberschreiben unberührt. Braucht numpy, scipy, ffmpeg.

Dieselben Zahlen ergeben dieselben Samples. Eigene Aufnahmen dürfen Dateien ersetzen: gleicher Name, fertig.
"""
import json
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent / 'audio'))
import numpy as np  # noqa: E402
from effects import EFFECTS  # noqa: E402
from music import TRACKS  # noqa: E402
from synth import RATE, as_loud, brighten, level  # noqa: E402

OUT = Path(__file__).parent.parent / 'assets' / 'audio'


ORIGIN = Path(__file__).parent / 'audio' / 'herkunft.json'
RECORDED = {n.rsplit('-', 1)[0] for n, entry in json.loads(ORIGIN.read_text()).items() if entry['quellen']} if ORIGIN.exists() else set()  # ganze Familien
FORCE = '--ueberschreiben' in sys.argv


def protected(path):
    """Aufnahmen nie aus Versehen überschreiben."""
    return not FORCE and path.relative_to(OUT).with_suffix('').as_posix().rsplit('-', 1)[0] in RECORDED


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

# Klangbild je Art: Anteil über 2 kHz, davon Rauschen. Sonst klingt es auf Laptop-Lautsprechern wie hinter einer Wand.
VOICES = ('zombie', 'dorf', 'gruss', 'wilma', 'koloss', 'ritter-knurren', 'laeufer', 'koenig', 'kriegsruf', 'kuh', 'schaf', 'hund', 'gruft')
TUNES = ('morgen', 'glocke-gross', 'chronik', 'glockenteil', 'horn', 'jagdhorn', 'fuerst-kommt', 'gelernt', 'aufstieg', 'ort-', 'tubist', 'geiger', 'kapellmeister', 'schall', 'runenkreis', 'nein', 'klick', 'wut', 'walkuerensturm', 'bonus')
BOOMS = ('fass', 'basis', 'katapult', 'seuche', 'feuer', 'riss', 'trommler', 'erdpuff', 'feuerwalze')


def clear(name, samples, seed):
    if name.startswith(VOICES): target, air = .11, .30
    elif name.startswith(TUNES): target, air = .10, .12
    elif name.startswith(BOOMS): target, air = .13, .75
    else: target, air = .20, .65  # Holz, Stein, Eisen, Schritte
    return as_loud(brighten(samples, seed, target, air), samples)


def main():
    wanted = {a for a in sys.argv[1:] if not a.startswith('-')}
    kept = 0
    if unknown := wanted - set(EFFECTS) - set(TRACKS): sys.exit('Unbekannt: ' + ', '.join(sorted(unknown)))
    (OUT / 'musik').mkdir(parents=True, exist_ok=True)
    for name, (make, count, peak) in EFFECTS.items():
        if wanted and name not in wanted: continue
        for i in range(count):
            if protected(OUT / f'{name}-{i + 1}.ogg'): kept += 1; continue
            write(OUT / f'{name}-{i + 1}.ogg', level(clear(name, make(i) if name in LOOPS else trim(make(i)), 9000 + i), peak), 6)
    for name, make in TRACKS.items():
        if wanted and name not in wanted: continue
        if protected(OUT / 'musik' / f'{name}.ogg'): kept += 1; continue
        track = make()
        write(OUT / 'musik' / f'{name}.ogg', level(as_loud(brighten(track, 77, .075, .10), track, 1.6), .85), 4)

    if kept: print(f'{kept} Dateien stammen aus Aufnahmen und bleiben unverändert (tools/make_recorded_audio.py)')


if __name__ == '__main__':
    main()
