"""Rendert alle Spielbilder der Doku neu, mit dem echten Spiel und ohne Nachbearbeitung.

    python3 tools/make_images.py                 # alle Bilder nach docs/images
    python3 tools/make_images.py ritter level    # nur Bilder, deren Name so beginnt
    python3 tools/make_images.py --liste         # Namen zeigen

Szenen kommen aus den echten Levels. Porträts entstehen in einem Fotostudio: einer Kopie des Projekts mit einer flachen
Wiese, auf der Figuren, Türme und Gebäude nebeneinander stehen. Die Kopie liegt in einem temporären Ordner.
Ohne Bildschirm: FUHGL_BACKEND=surfaceless davor setzen.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

from level_kit import Objects, outcome

ROOT = Path(__file__).resolve().parents[1]
OUT = Path(os.environ.get("BILDER", ROOT / "docs/images"))
MORNING = "wait:2500"  # gegen 10 Uhr: Sonne von der Seite

# ---- Fotostudio ----
FIGURES = ["zombie", "zombie-farmer", "zombie-monk", "zombie-maid", "zombie-guard", "crawler", "runner", "thrower", "plague", "knight", "tank", "king", "fiddler", "drummer", "tubist", "maestro", "hound", "torchbearer", "digger", "ram", "prince"]
HELD = "hero-idle"
HOUSES = {"farmhouse": 0, "barn": 0, "stable": 0, "windmill": 0, "castle-keep": 0, "castle-old-palace": 0, "castle-new-palace": 0, "castle-tower": 0,
          "ruin-tower": 0, "ruin-tower-rebuilt": 0, "hunger-tower": 0, "ruin-palas": 0, "ruin-chapel": 0, "ruin-well": 0}
SMALL = ["lantern", "torch", "haystack", "hay-cart", "field-tools", "garden", "scarecrow", "apple-tree", "cow", "cow-brown", "sheep", "chickens",
         "villager", "villager-woman", "stag-walk", "deer", "dog-walk", "wohnmobil", "siege", "riesengeige", "musikpavillon", "drei-kreuze"]
# Separate Studio-Plätze: drei Stufen je Gerät in einer Reihe, außerhalb der
# vorhandenen Ausstellungsstücke. Nur das Fotostudio wird verändert.
SIEGE_ROWS = {"blide": -240, "rammbock": -80, "sturmleiter": 80, "schutzwand": 240}
SIEGE_Z = -260
SIEGE_SPACING = 4.8
HUGE = ["hunter", "giant", "topasfelsen", "hoher-stein", "dorflinde", "brunnenhaus", "berghuette", "blumenwiese"]


def spot(name):
    """Platz eines Ausstellungsstücks im Studio."""
    if name in FIGURES:
        return -120 + 12 * FIGURES.index(name), 0
    if name == HELD:
        return -140, 0
    if name in HOUSES:
        i = list(HOUSES).index(name)
        return -240 + 80 * (i % 7), -110 - 90 * (i // 7)
    if name in HUGE:
        return -210 + 60 * HUGE.index(name), 160
    return -90 + 16 * SMALL.index(name), 60


def studio(folder):
    """Kopie des Projekts, in der Adorf durch die flache Wiese ersetzt ist."""
    shutil.copytree(ROOT / "assets", folder / "assets", ignore=shutil.ignore_patterns("*_osm*", "adorf.png"))
    shutil.copytree(ROOT / "prefabs", folder / "prefabs")
    shutil.copytree(ROOT / "quests", folder / "quests")
    shutil.copytree(ROOT / "effects", folder / "effects")
    shutil.copytree(ROOT / "texts", folder / "texts")
    for name in ("balance.json", "project.json", "audio.json"):
        shutil.copy(ROOT / name, folder / name)
    shutil.copytree(ROOT / "levels", folder / "levels")  # die Reisekarte prüft, ob es die Orte gibt
    size = 640
    height = np.zeros((size + 1, size + 1), np.uint16)
    height[0, 0] = 65535  # die Karte braucht zwei verschiedene Höhen, eine Ecke stört nicht
    Image.fromarray(height).save(folder / "assets/geo/studio.png")
    info = {"encoding": "gray16", "projection": "local", "source": "handmade", "attribution": "Fotostudio", "minMeters": 0.0, "maxMeters": 1.0,
            "metersPerPixel": 1.0, "width": size + 1, "height": size + 1}
    (folder / "assets/geo/studio.json").write_text(json.dumps(info))
    (folder / "assets/geo/studio_features.json").write_text(json.dumps({
        "format": "fuhgl-geo-features", "version": 1, "coordinates": "heightmap-pixels", "heightmapWidth": size + 1, "heightmapHeight": size + 1,
        "attribution": "Fotostudio", "rivers": [], "lakes": [], "roads": [], "buildings": [], "landuse": []}))
    things = Objects(lambda x, z: 0.0, 0.0)
    put = things.place
    put("spawn", "spawn_point", 0, 200)
    put("zombie-spawn", "spawn_point", -200, 250)
    for i, x in enumerate((-150, -100, 100, 150)):
        put(f"waypoint-{i + 1}", "waypoint", x, 250)
    put("base", "base", 200, 250)
    put("burg", "waypoint", 200, 250)
    put("kamera", "waypoint", 0, 100)
    put("held", "waypoint", 150, 0)
    for i in range(3):
        put(f"lair-{i + 1}", "waypoint", -120 + 40 * i, 200, 0)
    put("lair-rock", "waypoint", -40, 203.4, 0)
    put("gruft", "waypoint", 0, 160, 0)
    for i in range(5):  # Türme: Stufe 1 bis 3 nebeneinander
        put(f"tower-slot-{i + 1}", "tower_slot", -60 + 8 * i, 110)
    for i in range(3):
        put(f"chest-{i + 1}", "loot_chest", 40 + 4 * i, 110)
    for n in range(1, 11):  # zwei Mauerreihen, davor die Gräben
        x, z = 60 + 7 * ((n - 1) % 5), 150 + 30 * ((n - 1) // 5)
        put(f"wall-{n}", "wall_section", x, z)
        if n % 5 != 3:
            put(f"ditch-{n}", "wall_section", x, z + 3.5)
    put("boulder-1", "waypoint", -120, 150, 150)
    put("boulder-2", "waypoint", -100, 150, 150)
    for n in range(4):
        put(f"barrel-{n + 1}", "waypoint", -80 + 7 * n, 150)
    put("beam-1", "waypoint", -30, 150, 40)
    put("beam-2", "waypoint", -10, 150, 40)
    scenery = [{"model": n, "x": spot(n)[0], "z": spot(n)[1], "turn": 20.0 if n.startswith("villager") else 200.0} for n in [HELD, *FIGURES, *SMALL, *HUGE]]
    scenery += [{"model": n, "x": -200 + 1.55 * (i % 6), "z": 60.0 * (i // 6), "turn": 190.0} for i, n in enumerate(FIGURES)]  # Gruppenbild
    scenery += [{"model": n, "x": spot(n)[0], "z": spot(n)[1], "turn": float(turn)} for n, turn in HOUSES.items()]
    scenery += [{"model": f"belagerung-{device}-{stage}", "x": x + (stage - 2) * SIEGE_SPACING,
                 "z": SIEGE_Z, "turn": {"blide": 257.0, "sturmleiter": 195.0}.get(device, 215.0)} for device, x in SIEGE_ROWS.items() for stage in range(1, 4)]
    level = json.loads((ROOT / "levels/adorf.json").read_text(encoding="utf-8"))
    level["authored"] = list(things)
    look = level["world"]["landscape"]
    level["world"].update(heightmapAsset="studio-map", featuresAsset="studio-features", worldSize=size, grid=161)
    look.update(trees=0, bushes=0, grass=0, life=False, fields=[], paths=[], scenery=scenery)
    level["logic"]["rules"] = outcome()
    (folder / "levels/adorf.json").write_text(json.dumps(level))
    project = json.loads((folder / "project.json").read_text(encoding="utf-8"))
    project["startLevel"], project["levels"] = "levels/adorf.json", []
    gone = [a for a in project["assets"] if not (folder / a["path"]).exists()]
    project["assets"] = [a for a in project["assets"] if a not in gone] + [
        {"id": "studio-map", "path": "assets/geo/studio.png"}, {"id": "studio-features", "path": "assets/geo/studio_features.json"}]
    (folder / "project.json").write_text(json.dumps(project))
    fill(ROOT / "game.json", folder / "game.json")
    game = json.loads((folder / "game.json").read_text(encoding="utf-8"))
    game["modes"] = []  # der Hordensturm verlangt alle Orte
    (folder / "game.json").write_text(json.dumps(game))


def rich(folder):
    """Kopie des Projekts mit vollen Vorräten, damit eine Szene schnell aufgebaut ist."""
    for name in ("assets", "prefabs", "quests", "levels", "effects", "texts"):
        shutil.copytree(ROOT / name, folder / name)
    shutil.copy(ROOT / "balance.json", folder)
    shutil.copy(ROOT / "project.json", folder)
    shutil.copy(ROOT / "audio.json", folder)
    fill(ROOT / "game.json", folder / "game.json")


def boss(folder):
    """Volle Vorräte, und schon in der ersten Nacht kommen alle Gegnertypen."""
    rich(folder)
    balance = json.loads((folder / "balance.json").read_text(encoding="utf-8"))
    balance["nights"][0] = [{"at": 0, "king": 1, "tank": 1, "knight": 2, "thrower": 2, "plague": 2, "zombie": 18, "crawler": 3, "runner": 5}]
    (folder / "balance.json").write_text(json.dumps(balance))


def besieged(folder):
    """Volle Vorräte, und in der ersten Nacht kommt ein Zombie-Katapult."""
    rich(folder)
    balance = json.loads((folder / "balance.json").read_text(encoding="utf-8"))
    balance["nights"][0] = [{"at": 0, "siege": 1, "zombie": 4}, {"at": 12, "zombie": 14}]
    (folder / "balance.json").write_text(json.dumps(balance))


def veteran(folder):
    """Volle Vorräte und ein Held, der schnell aufsteigt."""
    rich(folder)
    balance = json.loads((folder / "balance.json").read_text(encoding="utf-8"))
    balance["growth"].update(levels=list(range(1, 20)), chestXp=99)
    (folder / "balance.json").write_text(json.dumps(balance))


def quiet(folder):
    """Volle Vorräte und Nächte mit einem einzigen Zombie: So ist ein Ort schnell gehalten."""
    veteran(folder)
    balance = json.loads((folder / "balance.json").read_text(encoding="utf-8"))
    balance["nights"] = [[{"at": 0, "zombie": 1}] for _ in balance["nights"]]
    (folder / "balance.json").write_text(json.dumps(balance))


def looted(folder):
    """Volle Vorräte, eine zähe Wilma, und jeder Untote, den sie besiegt, lässt Ausrüstung fallen."""
    rich(folder)
    balance = json.loads((folder / "balance.json").read_text(encoding="utf-8"))
    balance["gear"]["drop"] = 1
    balance["hero"].update(health=300, damage=12)
    (folder / "balance.json").write_text(json.dumps(balance))


def parade(folder):
    """In Markneukirchen marschiert in Nacht 1 nur die Totenkapelle, an den Orten der Sagen kommt gleich ihr Anführer."""
    rich(folder)
    balance = json.loads((folder / "balance.json").read_text(encoding="utf-8"))
    balance["placeNights"]["markneukirchen"][0] = [{"at": 0, "zombie": 5, "fiddler": 2, "drummer": 2, "tubist": 2, "maestro": 1}]
    for place, pack in {"schoeneck": {"zombie": 3, "hound": 7, "hunter": 1}, "schneckenstein": {"zombie": 7, "crawler": 5, "giant": 1}, "erlbach": {"zombie": 5, "knight": 6, "prince": 1}}.items():
        balance["placeNights"][place][0] = [{"at": 0, **pack}]
    (folder / "balance.json").write_text(json.dumps(balance))


def furious(folder, every=100000):
    """Volle Vorräte, die Wut ist nach einem Besiegten voll; einer von `every` lässt einen Bonus fallen."""
    rich(folder)
    balance = json.loads((folder / "balance.json").read_text(encoding="utf-8"))
    balance["rage"]["need"] = 1
    balance["bonus"]["every"] = every
    (folder / "balance.json").write_text(json.dumps(balance))


def built(folder, game, env, level, towers):
    """Spielstand, in dem Türme beliebiger Stufe stehen und alle Baupläne gefunden sind; `load` holt ihn. towers: Platz -> (Art, Stufe ab 0, Richtung)."""
    subprocess.run([str(game.resolve()), ".", "--level", level, "--quality", "standard", "--pick", "wait:5,save,wait:5", "--screenshot", str(folder / "leer.ppm")], cwd=folder, capture_output=True, env=env, check=True)
    file = next(Path(env["XDG_DATA_HOME"]).rglob("quick.json"))
    save = json.loads(file.read_text(encoding="utf-8"))
    state = save["game"]["modules"]["native.tower-defense"]
    state["plans"] = {plan: 1 for plan in ("volley", "sniper", "firebomb", "hail")}
    state["towers"]["built"] = {slot: {"type": t, "level": n} | ({"path": p} if p >= 0 else {}) for slot, (t, n, p) in towers.items()}
    file.write_text(json.dumps(save), encoding="utf-8")


def fill(source, target):
    game = json.loads(source.read_text(encoding="utf-8"))
    for v in game["variables"]:
        if v["id"] in ("gold", "wood", "stone", "iron"):
            v["initial"] = 999
    target.write_text(json.dumps(game))


def tele(x, z, high, turn, tilt, away=60, middle=.5):
    """Kamera weit weg mit engem Bildwinkel, `high` Meter passen ins Bild. Gezielt wird auf die Mitte der Höhe: Der Blick
    auf einen Punkt über dem Boden trifft den Boden ein Stück dahinter."""
    tilt = max(tilt, np.degrees(np.arcsin(14.01 / away)))
    behind = high * middle / np.tan(np.radians(tilt))
    x, z = x - np.sin(np.radians(turn)) * behind, z - np.cos(np.radians(turn)) * behind
    fov = 2 * np.degrees(np.arctan(high * 1.15 / 2 / away))
    return f"look:{x:.2f}/{z:.2f}:{away},view:{tilt:.1f}/{turn}/{max(fov, 2):.2f}"


def figure(name, high=2.1, turn=15, middle=.5):
    return "studio", ["--no-hud", "--pick", f"{MORNING},{tele(*spot(name), high, turn, 14, middle=middle)}"]


def thing(x, z, high, turn=25, clicks="", tilt=18, away=90, middle=.45):
    return "studio", ["--no-hud", "--pick", f"{clicks}{MORNING},{tele(x, z, high, turn, tilt, away, middle)}"]


def model(name, high, turn=25, **more):
    return thing(*spot(name), high, turn, **more)


def scene(level, *steps, hud=False, full=False, everyone=False, trained=False, siege=False, calm=False, band=False, gear=False, rage=False, loot=False, towers=None, extra=()):
    """Szene aus einem echten Level; `full` spielt mit vollen Vorräten, `everyone` dazu mit allen Gegnern in Nacht 1."""
    return ("@" if gear else "&" if loot else "$" if rage else "^" if band else "~" if calm else "%" if siege else "*" if trained else "!" if everyone else "+" if full else "") + level, [*([] if hud else ["--no-hud"]), *extra, *([towers] if towers else []), *(["--pick", ",".join((["load,wait:3"] if towers else []) + list(steps))] if steps else [])]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("namen", nargs="*")
    parser.add_argument("--liste", action="store_true")
    parser.add_argument("--spiel", default=ROOT / "build/fuh_tower_defense", type=Path)
    parser.add_argument("--parallel", type=int, default=2)
    args = parser.parse_args()
    from image_list import pictures  # die Liste der Bilder, getrennt von der Technik
    chosen = {n: p for n, p in pictures().items() if not args.namen or any(n.startswith(w) for w in args.namen)}
    if args.liste:
        print("\n".join(chosen))
        return 0
    with tempfile.TemporaryDirectory() as temporary:
        folder = Path(temporary)
        (folder / "studio").mkdir()
        studio(folder / "studio")
        (folder / "rich").mkdir()
        rich(folder / "rich")
        (folder / "boss").mkdir()
        boss(folder / "boss")
        (folder / "besieged").mkdir()
        besieged(folder / "besieged")
        (folder / "veteran").mkdir()
        veteran(folder / "veteran")
        (folder / "quiet").mkdir()
        quiet(folder / "quiet")
        (folder / "looted").mkdir()
        looted(folder / "looted")
        (folder / "parade").mkdir()
        parade(folder / "parade")
        (folder / "furious").mkdir()
        furious(folder / "furious")
        (folder / "lucky").mkdir()
        furious(folder / "lucky", 2)

        def render(job):
            number, (place, options) = job
            shot = folder / f"{number}.ppm"
            where = folder / "studio" if place == "studio" else folder / {"+": "rich", "!": "boss", "*": "veteran", "%": "besieged", "~": "quiet", "^": "parade", "@": "looted", "$": "furious", "&": "lucky"}[place[0]] if place[0] in "+!*%~^$&@" else ROOT
            level = ["--editor"] if place == "editor" else [] if place == "studio" else ["--level", place.strip("+!*%~^$&@")]
            env = {**os.environ}
            if "--szenen" in options:  # mit Zwischenszenen (docs/concepts/zwischenszenen.md)
                options = [o for o in options if o != "--szenen"]
                env.update(VOGT_SZENEN="1", FUHGAME_SAVE_DIR=str(folder / f"szenen-{number}"))
            towers = [o for o in options if isinstance(o, dict)]
            if towers:
                options = [o for o in options if not isinstance(o, dict)]
                env["XDG_DATA_HOME"] = str(folder / f"save-{number}")
                built(where, args.spiel, env, place.strip("+!*%~^$&@"), towers[0])
            run = subprocess.run([str(args.spiel.resolve()), ".", *level, "--screenshot", str(shot), *options], cwd=where, capture_output=True, text=True,
                                 env=env)
            if run.returncode or not shot.exists():
                print(f"FEHLER {place} {options}\n{run.stdout[-600:]}{run.stderr[-600:]}", file=sys.stderr)
                return None
            return Image.open(shot).convert("RGB")

        jobs = [shot for p in chosen.values() for shot in p["shots"]]
        with ThreadPoolExecutor(args.parallel) as pool:
            shots = iter(pool.map(render, enumerate(jobs)))
            failed = 0
            for name, p in chosen.items():
                parts = [next(shots) for _ in p["shots"]]
                if None in parts:
                    failed += 1
                    continue
                if p.get("crop"):  # mittiger Ausschnitt, Breite zu Höhe
                    parts = [centre(i, p["crop"]) for i in parts]
                if p.get("trim"):  # Himmel oder Wiese oben abschneiden
                    parts = [i.crop((0, round(i.height * p["trim"]), i.width, i.height)) for i in parts]
                sheet = grid(parts, p.get("columns", 1))
                if p.get("size"):
                    sheet.thumbnail(p["size"], Image.LANCZOS)
                target = OUT / f"{name}.jpg"
                target.parent.mkdir(parents=True, exist_ok=True)
                sheet.save(target, quality=88)
                print(target, sheet.size, flush=True)
    return 1 if failed else 0


def centre(image, ratio):
    width, height = image.size
    w = min(width, round(height * ratio))
    return image.crop(((width - w) // 2, 0, (width - w) // 2 + w, height))


def grid(parts, columns):
    width, height, gap = *parts[0].size, 6
    rows = -(-len(parts) // columns)
    sheet = Image.new("RGB", (columns * width + (columns - 1) * gap, rows * height + (rows - 1) * gap), "white")
    for i, part in enumerate(parts):
        sheet.paste(part, (i % columns * (width + gap), i // columns * (height + gap)))
    return sheet


if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).parent))
    raise SystemExit(main())
