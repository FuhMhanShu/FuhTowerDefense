"""Schreibt docs/audio-katalog.md aus audio.json, den Rezepten und den echten Dateien. Aufruf: tools/make_recorded_audio.py --katalog"""
import collections
import json

import oggkopf
import quellen
from aufnahmen import KLAENGE


def title(pack): return quellen.PACKS[pack][1]


def write(root):
    audio = json.loads((root / 'audio.json').read_text())
    origin = json.loads((root / 'tools/audio/herkunft.json').read_text())
    folder = root / 'assets' / 'audio'
    events = collections.defaultdict(list)
    for name, cue in audio['sounds'].items():
        for file in cue['files']:
            family = file.split('/')[-1].rsplit('-', 1)[0]
            if name not in events[family]: events[family].append(name)
    shown = lambda names: ', '.join(f'`{n}`' for n in names[:5]) + (f' und {len(names) - 5} weitere' if len(names) > 5 else '')
    out = ['# Audiokatalog', '', 'Erzeugt von `tools/make_recorded_audio.py --katalog`, nicht von Hand ändern. Wie alles zusammenhängt: [Klänge und Musik](concepts/audio.md).', '',
           '**Für alle Klänge gilt:** Herkunft: Aufnahmen aus den [Quellen](#quellen) unten, geschichtet und bearbeitet mit den Rezepten in `tools/audio/aufnahmen.py`, Musik mit `tools/audio/musik.py`. '
           'Lizenz aller Aufnahmen: CC0 1.0. Welche Aufnahme in welcher Datei steckt: `tools/audio/herkunft.json`. Master: WAV, 48 kHz, 24 Bit; Spiel: OGG Vorbis.', '',
           '**Prüfstand:** Technik (Format, Spitzen, Stille, Schleifen, Unterschied der Varianten): automatisch, `tests/check_audio.py`. Eingebunden: alle, `tests/check_project.py` und `tests/audio_test.cpp`. '
           '**Hörprüfung:** Geräusche in der Hörprobe abgenommen (Projektinhaber, 28.12.2026, je bis zu drei Varianten), außer `muehlrad`, `auftrag-neu`, `auftrag-erledigt` und `pferd`. Musik und das Hören im laufenden Spiel stehen aus: [Abnahme](audio-abnahme.md).', '',
           '## Musik', '', '| Datei | Länge | Technik | Wann |', '| --- | --- | --- | --- |']
    when = {'thema': 'Startbildschirm', 'tag': 'Tag', 'daemmerung': 'Dämmerung', 'nacht': 'Nacht', 'totentanz': 'Nacht in Markneukirchen', 'finale': 'Nacht in Plauen', 'koenig': 'solange ein Boss lebt', 'gruft': 'unter Tage', 'sieg': 'gewonnen', 'niederlage': 'verloren'}
    for name, track in audio['music'].items():
        channels, rate, seconds, size = oggkopf.read(root / track['file'])
        out.append(f'| `{track["file"].split("/", 2)[2]}` | {int(seconds // 60)}:{int(seconds % 60):02} | Schleife, Stereo, {rate / 1000:g} kHz, {size // 1024} KB | {when.get(name, name)} |')
    out += ['', '## Geräusche', '', '| Klang (Dateien) | Varianten | Beschreibung | Länge | Technik | Ereignisse | Quellen |', '| --- | --- | --- | --- | --- | --- | --- |']
    for name, entry in KLAENGE.items():
        heads = [oggkopf.read(folder / f'{name}-{i + 1}.ogg') for i in range(entry['count'])]
        low, high = min(h[2] for h in heads), max(h[2] for h in heads)
        packs = sorted({s.split(':')[0] for i in range(entry['count']) for s in origin[f'{name}-{i + 1}']['quellen']})
        rates = '/'.join(f'{r / 1000:g}' for r in sorted({h[1] for h in heads}))
        out.append(f'| `{name}` | {entry["count"]} | {entry["about"]} | {low:.1f}' + (f' bis {high:.1f}' if high - low > .05 else '') + f' s | {"Schleife, " if entry["loop"] else ""}{"Stereo" if heads[0][0] == 2 else "Mono"}, {rates} kHz | {shown(events[name])} | {", ".join(packs)} |')
    calculated = sorted({n.rsplit('-', 1)[0] for n, v in origin.items() if not v['quellen']})
    out += ['', 'Noch berechnet, ohne Aufnahme (`tools/make_audio.py`): ' + ', '.join(f'`{n}`' for n in calculated) + '.', '', 'Absichtlich stumm: `hero.step` und `hero.strike`. Statt ihrer meldet `audio.hpp` `step.<Untergrund>` und `swing.<Waffe>`.', '',
            '## Quellen', '', 'Kürzel wie in `tools/audio/quellen.py`. Alle CC0 1.0: kommerziell nutzbar, ohne Namensnennung; genannt werden die Urheber trotzdem.', '', '| Kürzel | Titel | Urheber | Seite |', '| --- | --- | --- | --- |']
    used = sorted({s.split(':')[0] for v in origin.values() for s in v['quellen']})
    for pack in used:
        _, name, who, page = quellen.PACKS[pack]
        out.append(f'| `{pack}` | {name} | {who} | ' + (f'<{page}>' if ' ' not in page else page) + ' |')
    (root / 'docs' / 'audio-katalog.md').write_text('\n'.join(out) + '\n')
    print(f'docs/audio-katalog.md: {len(KLAENGE)} Klänge, {len(used)} Quellen')
