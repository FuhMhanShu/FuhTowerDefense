"""Aufnahmen aus freien Sammlungen (CC0): finden, laden, in einzelne Darbietungen teilen.

Die Sammlungen liegen nicht im Repo. tools/audio/hole_quellen.sh holt sie im festgehaltenen Stand
in den Ordner FUH_KLANGQUELLEN (sonst ../klangquellen). Jeder Zugriff wird für den Audiokatalog notiert."""
import functools
import os
import re
import subprocess
from pathlib import Path

import numpy as np

RATE = 48000
ROOT = Path(os.environ.get('FUH_KLANGQUELLEN', Path(__file__).resolve().parents[3] / 'klangquellen'))

_L, _O = 'CC0-Public-Domain-Sounds/', 'opengameart-sound-effect-10/'
_OWL = _O + 'sound-effects-pack/Owlish Media Sound Effects/'
_RPG = _O + 'female-rpg-voice-starter-pack/RPG Voice Starter Pack/RPG Voice Starter Pack/'
_FRAU = _O + 'voice-clip-packs-for-visual-novels-and-rpgs/Free Voice Clips Pack - Mature Female/Free Voice Clips Pack - Mature Female/'

# Kürzel -> (Ordner, Titel, Urheber, Seite). Alles CC0 1.0.
PACKS = {
    'sfx': (_L + '100-CC0-SFX', '100 CC0 SFX', 'rubberduck', 'https://opengameart.org/content/100-cc0-sfx'),
    'wm': (_L + '100-CC0-wood-metal-SFX', '100 CC0 metal and wood SFX', 'rubberduck', 'https://opengameart.org/content/100-cc0-metal-and-wood-sfx'),
    'sfx2': (_L + '100-cc0-sfx-2', '100 CC0 SFX #2', 'rubberduck', 'https://opengameart.org/content/100-cc0-sfx-2'),
    'bang': (_L + '25-CC0-bang-sfx', '25 CC0 bang / firework SFX', 'rubberduck', 'https://opengameart.org/content/25-cc0-bang-firework-sfx'),
    'mud': (_L + '25-CC0-mud-sfx', '25 CC0 mud SFX', 'rubberduck', 'https://opengameart.org/content/25-cc0-mud-sfx'),
    'loops': (_L + '30-cc0-sfx-loops', '30 CC0 SFX loops', 'rubberduck', 'https://opengameart.org/content/30-cc0-sfx-loops'),
    'nass': (_L + '40-cc0-water-splash-slime-sfx', '40 CC0 water / splash / slime SFX', 'rubberduck', 'https://opengameart.org/content/40-cc0-water-splash-slime-sfx'),
    'bruch': (_L + '75-cc0-breaking-falling-hit-sfx', '75 CC0 breaking / falling / hit SFX', 'rubberduck', 'https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx'),
    'rpg': (_L + '80-CC0-RPG-SFX', '80 CC0 RPG SFX', 'rubberduck', 'https://opengameart.org/content/80-cc0-rpg-sfx'),
    'tier': (_L + '80-CC0-creature-SFX', '80 CC0 creature SFX', 'rubberduck', 'https://opengameart.org/content/80-cc0-creature-sfx'),
    'tier2': (_L + '80-CC0-creature-sfx-2', '80 CC0 creature SFX #2', 'rubberduck', 'https://opengameart.org/content/80-cc0-creture-sfx-2'),
    'kenney': (_L + 'kenney_impactsounds/Audio', 'Impact Sounds', 'Kenney', 'https://kenney.nl/assets/impact-sounds'),
    'kenneyrpg': (_L + 'kenney_rpgaudio/Audio', 'RPG Audio', 'Kenney', 'https://kenney.nl/assets/rpg-audio'),
    'schwung': (_L + 'Micro Pack - Organic Wooshes', 'Micro Pack: Organic Wooshes', 'Sammlung lavenderdotpet', 'https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds'),
    'messer': (_L + 'Micro Pack - Kitchen Knives', 'Micro Pack: Kitchen Knives', 'Sammlung lavenderdotpet', 'https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds'),
    'saege': (_L + 'bb - Japanese Pull Saw (Oct 2021)', 'Japanese Pull Saw', 'Sammlung lavenderdotpet', 'https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds'),
    'papier': (_L + 'bb - Books, Paper, Writing (Jan 2021)', 'Books, Paper, Writing', 'Sammlung lavenderdotpet', 'https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds'),
    'kasten': (_L + 'bb - Toolbox Rummaging (Sept 2021)', 'Toolbox Rummaging', 'Sammlung lavenderdotpet', 'https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds'),
    'plopp': (_L + 'bb - Bottle Plops (Apr 2021)', 'Bottle Plops', 'Sammlung lavenderdotpet', 'https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds'),
    'wut': (_L + 'angerdog', 'angerdog', 'MissLav (Sammlung lavenderdotpet)', 'https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds'),
    'bestie': (_L + 'beast_or_animal', 'beast or animal', 'Sammlung lavenderdotpet', 'https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds'),
    'stoehnen': (_O + 'undead-moans/undead-moans', 'Undead moans', 'AntumDeluge', 'https://opengameart.org/content/undead-moans'),
    'moans': (_O + 'zombie-moans', 'Zombie moans', 'Darsycho', 'https://opengameart.org/content/zombie-moans'),
    'ghoul': (_O + 'hungry-ghoul', 'Hungry ghoul', 'Darsycho', 'https://opengameart.org/content/hungry-ghoul'),
    'troll': (_O + 'big-scary-troll-sounds', 'Big scary troll sounds', 'Darsycho', 'https://opengameart.org/content/big-scary-troll-sounds'),
    'fauchen': (_O + 'monster-snarls', 'Monster snarls', 'Darsycho', 'https://opengameart.org/content/monster-snarls'),
    'gift': (_O + 'tiny-vicious-creature', 'Tiny vicious creature', 'Darsycho', 'https://opengameart.org/content/tiny-vicious-creature'),
    'zyell': (_O + 'zombie-skeleton-monster-voice-effects/Voice Effects Zombie-Skeleton-Monster Human Male/Voice Effects Zombie-Skeleton-Monster Human Male', 'Zombie Skeleton Monster Voice Effects', 'ArcadeParty', 'https://opengameart.org/content/zombie-skeleton-monster-voice-effects'),
    'tod': (_O + 'death-sounds-0/exewinDeathSoundsPack/exewinDeathSoundsPack', 'Death sounds', 'Exewin', 'https://opengameart.org/content/death-sounds-0'),
    'ruf': (_O + 'female-warrior-cheer', 'Female warrior cheer', 'SkyRae', 'https://opengameart.org/content/female-warrior-cheer'),
    'wilma': (_RPG + 'Type 2', 'Female RPG Voice Starter Pack', 'cicifyre', 'https://opengameart.org/content/female-rpg-voice-starter-pack'),
    'wilma3': (_RPG + 'Type 3', 'Female RPG Voice Starter Pack', 'cicifyre', 'https://opengameart.org/content/female-rpg-voice-starter-pack'),
    'frau': (_FRAU, 'Voice Clip Packs for Visual Novels and RPGs', 'cicifyre', 'https://opengameart.org/content/voice-clip-packs-for-visual-novels-and-rpgs'),
    'mann': (_O + 'steampunk-fantasy-voices/Steampunk Fantasy Voices/Meatshield', 'Steampunk Fantasy Voices', 'xathien', 'https://opengameart.org/content/steampunk-fantasy-voices'),
    'chant': (_O + 'creepy-incoherent-chanting/Creepychanting', 'Creepy incoherent chanting', 'OwlishMedia', 'https://opengameart.org/content/creepy-incoherent-chanting'),
    'owl': (_OWL, 'Sound Effects Pack', 'OwlishMedia', 'https://opengameart.org/content/sound-effects-pack'),
    'muenze': (_O + '202-more-sound-effects/MoreSounds/Money', '202 More Sound Effects', 'OwlishMedia', 'https://opengameart.org/content/202-more-sound-effects'),
    'schloss': (_O + '202-more-sound-effects/MoreSounds/Keys, Locks, Door', '202 More Sound Effects', 'OwlishMedia', 'https://opengameart.org/content/202-more-sound-effects'),
    'thwack': (_O + 'thwack-sounds/thwack-1.0/PCM', 'Thwack Sounds', 'AntumDeluge', 'https://opengameart.org/content/thwack-sounds'),
    'schleif': (_O + 'scrapes/scrapes', 'Scrapes', 'AntumDeluge', 'https://opengameart.org/content/scrapes'),
    'kraehe': (_O + 'crow-caw', 'Crow caw', 'zeroisnotnull', 'https://opengameart.org/content/crow-caw'),
    'wind1': (_O + 'wind-whoosh-loop', 'wind whoosh loop', 'SketchMan3', 'https://opengameart.org/content/wind-whoosh-loop'),
    'fackel': (_O + 'ogazuhl-sound-effects/ogazuhl_sndfx_0/ogazuhl_sndfx', 'ogazuhl sound effects', 'yd', 'https://opengameart.org/content/ogazuhl-sound-effects'),
    'markt': (_O + 'jahrmarkt-athmo', 'Jahrmarkt Athmo', 'john_update', 'https://opengameart.org/content/jahrmarkt-athmo'),
    'tropfen': (_O + 'water-drops', 'Water drops', 'CeoxBlackj', 'https://opengameart.org/content/water-drops'),
    'weichsel': (_O + 'sea-and-river-wave-sounds', 'Sea and river wave sounds', 'RandomMind', 'https://opengameart.org/content/sea-and-river-wave-sounds'),
    'vogel': (_O + 'ambient-bird-sounds', 'Ambient Bird Sounds', 'isaiah658', 'https://opengameart.org/content/ambient-bird-sounds'),
    'natur': ('lullo/Lullo/Resources/Sounds', 'birds (790352), crickets (522299), fireplace (219272), forest (564436), night city (427841), rain (171980, 666624, 833924), singing bowl (573805), stream (454306), wind (331442)', 'seventhsamurai, Defelozedd94, alienistcog, Fester993, leonelmail, conleec, EricsSoundschmiede, bassimat, hollandm, kyles, The_Sound_Side', 'https://freesound.org (Nummern im Titel), über https://github.com/Tahaknd/lullo'),
    'terra': ('Terrarium/assets/audio', 'wind1, Forest Ambience, Loopable Dungeon Ambience, Sea and river wave sounds, Fireplace Sound loop, 100 CC0 SFX #2 (Donner), Light cafe background walla (675073), Room Ambience (147300)', 'Luke.RUSTLTD, TinyWorlds, JaggedStone, RandomMind, PagDev, rubberduck, craigsmith, Littleboot', 'https://opengameart.org und https://freesound.org, über https://github.com/BrenoBertucci/Terrarium'),
    'bolzen': ('Unciv/android/assets/sounds', 'Crossbow Firing (561475), Arrow Impact (205938), Hit Impact (369711), wpn 1 generic (446016), Large wooden wagon (675230), Short Choir (444491)', 'GameWithBepis, Twisted_Euphoria, Mrguff, SlavicMagic, craigsmith, Breviceps', 'https://freesound.org (Nummern im Titel)'),
    'stall': ('bazibo/web/games/geluiden/sounds', 'Cow mooing (163727), sheep bleat (210511), Dog bark (449490), Chicken (607245), horse (59569)', 'felix.blume, Yuval, rodrigocswm, D4XX, 3bagbrew', 'https://freesound.org (Nummern im Titel)'),
    'hof': ('Animal-Sounds/src/sounds', 'Cow moos (177253), Flock of sheep (245183), trotting horse (139325), Chicken (316920)', 'josephsardin, sandeepkurissery, Oscar de Ávila, Rudmer_Rotteveel', 'https://freesound.org (Nummern im Titel)'),
    'phonix': ('phonix/assets/sounds/aspect1', 'Old Church Bell (633208), Moo Moo the Cow (700378), Ewe Shetland Sheep Baa (692900)', 'igroglaz, manofham, satoristudios3', 'https://freesound.org (Nummern im Titel)'),
    'vcsl': ('VCSL', 'Versilian Community Sample Library', 'Versilian Studios und Mitwirkende', 'https://github.com/sgossner/VCSL'),
    'vsco': ('VSCO-2-CE', 'VSCO 2 Community Edition', 'Versilian Studios', 'https://github.com/sgossner/VSCO-2-CE'),
    'gitarre': ('freepats-guitar/samples', 'Spanish classical guitar', 'FreePats, roberto@zenvoid.org', 'https://github.com/freepats/spanish-classical-guitar'),
}
# Aus diesen gemischten Ordnern sind nur geprüfte Dateien erlaubt; der Rest hat teils andere Lizenzen.
NUR = {'bolzen': {'crossbow', 'arrow', 'throw', 'metalhit', 'wagon', 'choir'}, 'phonix': {'bell', 'cow', 'sheep'}}

used = set()  # (Kürzel, Datei) seit dem letzten Leeren


@functools.lru_cache(None)
def folder(pack):
    here = ROOT / PACKS[pack][0]
    if not here.is_dir(): raise SystemExit(f'Aufnahmen fehlen: {here}\nErst tools/audio/hole_quellen.sh ausführen.')
    files = {}
    for path in sorted(here.rglob('*')):
        if path.suffix.lower() in ('.wav', '.ogg', '.flac', '.mp3', '.m4a'):
            files.setdefault(path.relative_to(here).with_suffix('').as_posix(), path)
    return files


def find(pack, name):
    if pack in NUR and name not in NUR[pack]: raise SystemExit(f'{pack}:{name} ist nicht freigegeben (Lizenz)')
    files = folder(pack)
    if name not in files: raise SystemExit(f'Unbekannte Aufnahme {pack}:{name}')
    return files[name]


@functools.lru_cache(400)
def _read(path, channels):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', str(path), '-f', 'f32le', '-ar', str(RATE), '-ac', str(channels), '-'], capture_output=True, check=True).stdout
    x = np.frombuffer(raw, np.float32).astype(np.float64)
    if channels == 2: x = x.reshape(-1, 2)
    return x - x.mean(axis=0)


def load(source, stereo=False):
    """'wm:wood_hit_01' als Samples mit 48 kHz."""
    pack, name = source.split(':', 1)
    path = find(pack, name)
    used.add((pack, path.name))
    return _read(path, 2 if stereo else 1).copy()


@functools.lru_cache(None)
def spans(source, gate=.035, gap=.18, least=.2):
    """Einzelne Darbietungen einer langen Aufnahme als (Anfang, Ende) in Samples."""
    x = load(source)
    loud = np.sqrt(np.convolve(x ** 2, np.ones(960) / 960, 'same'))
    on = np.flatnonzero(loud > gate * loud.max())
    cuts = np.flatnonzero(np.diff(on) > gap * RATE)
    begins, ends = np.r_[on[0], on[cuts + 1]], np.r_[on[cuts], on[-1]]
    return [(int(a), int(b)) for a, b in zip(begins, ends) if b - a > least * RATE]


def take(source, number, before=.02, after=.12, **how):
    """Darbietung `number` mit etwas Luft davor und dahinter."""
    a, b = spans(source, **how)[number]
    x = load(source)
    return x[max(0, a - int(before * RATE)):b + int(after * RATE)].copy()


def natural(names):
    return sorted(names, key=lambda n: [int(p) if p.isdigit() else p for p in re.split(r'(\d+)', n)])
