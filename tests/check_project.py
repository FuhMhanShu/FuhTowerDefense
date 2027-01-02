#!/usr/bin/env python3
"""Prüft ohne Engine, ob Projekt, Level und Prefabs zusammenpassen."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
load = lambda p: json.loads((root / p).read_text(encoding="utf-8"))

project = load("project.json")
assets = {a["id"]: a["path"] for a in project["assets"]}
assert len(assets) == len(project["assets"]), "Asset-IDs doppelt"
for i, p in assets.items():
    assert (root / p).is_file(), f"Asset {i} fehlt: {p}"
    if p.startswith("prefabs/"):
        assert load(p)["id"] == i, f"Prefab-ID passt nicht: {p}"

levels = {}
for path in [project["startLevel"], *project["levels"]]:
    level = load(path)
    dungeon = level["world"]["kind"] == "dungeon"
    half = 100 if dungeon else level["world"]["worldSize"] / 2  # Welt ist um den Ursprung zentriert
    ids = [o["id"] for o in level["authored"]]
    assert len(ids) == len(set(ids)), f"{path}: Objekt-IDs doppelt"
    for o in level["authored"]:
        assert o["prefabAsset"] in assets, f"{path}: {o['id']}: unbekanntes Prefab"
        x, _, z = o["transform"]["translation"]
        assert abs(x) <= 0.9 * half and abs(z) <= 0.9 * half, f"{path}: {o['id']}: außerhalb der Welt"
    if path.startswith("levels/land-"):  # offene Welt: keine Horde; Dörfer, Tore und Rudel prüft tests/land_test.cpp
        for i in ["spawn", "kamera", "held"]:
            assert i in ids, f"{path}: {i} fehlt"
        assert level["world"]["landscape"]["walkAll"], f"{path}: Wilma könnte nicht überall laufen"
        source = load(Path(assets[level["world"]["heightmapAsset"]]).with_suffix(".json"))
        assert "Terrain Tiles" in source["attribution"] and "OpenStreetMap" in load(assets[level["world"]["featuresAsset"]])["attribution"], f"{path}: Quelle fehlt"
        continue
    if dungeon:  # keine Wellen und keine Bauplätze, dafür Treppe und Fundorte
        for i in ["spawn", "kamera", "treppe", "ankunft", "lair-1", "lair-2", "lair-3"]:
            assert i in ids, f"{path}: {i} fehlt"
        assert "erfunden" in json.dumps(level["logic"], ensure_ascii=False), f"{path}: Hinweis fehlt, dass der Ort erfunden ist"
        continue
    levels[path] = (level, ids)

# Klänge: jede genannte Datei ist da, jede vorhandene wird gebraucht (die Form prüft die Engine)
audio = load(project["audio"])
named = {f for sound in audio["sounds"].values() for f in sound["files"]} | {track["file"] for track in audio["music"].values()}
stored = {str(p.relative_to(root).as_posix()) for p in (root / "assets/audio").rglob("*.ogg")}
assert named == stored, f"Klänge: {sorted(named ^ stored)} fehlen oder werden nicht gebraucht"

assert "native.tower-defense" in project["modules"], "Spielmodul fehlt"

# Gegner: ein Prefab je Typ; die Modelle baut models.hpp selbst
meshes = {m["id"]: m for m in project.get("meshes", [])}
for m in meshes.values():
    assert "file" not in m or (root / m["file"]).is_file(), f"Mesh {m['id']} fehlt: {m['file']}"
for i in load("balance.json")["enemies"]:
    assert i in assets, f"Prefab {i} fehlt"

# Spielwerte: gültige Form, die Zahlen prüfen das Spiel und tests/towers_test.cpp
balance = load("balance.json")
houses = load("assets/geo/milmesgrund_haeuser.json")  # Häuser des Tutorials (siedlung.hpp)
built = {part["model"] for part in houses["groups"] + houses["paving"]}
placed = {s["model"].removesuffix("-dach") for s in load("levels/milmesgrund.json")["world"]["landscape"]["scenery"] if s["model"].startswith(("siedlung-", "pflaster-"))}
assert built == placed, f"Häuser und Level passen nicht zusammen: {sorted(built ^ placed)[:5]}"
for i in balance["enemies"]:
    assert i in assets, f"Prefab zu {i} aus balance.json fehlt"

# Orte, die das Spielmodul in jedem Level sucht
needed = (["spawn", "zombie-spawn", "base", "kamera", "held", "lair-1", "lair-2", "lair-3", "lair-rock", "boulder-1", "boulder-2"] + [f"waypoint-{n}" for n in range(1, 5)] +
          [f"chest-{n}" for n in range(1, 4)] + [f"wall-{n}" for n in range(1, 11)] + [f"barrel-{n}" for n in range(1, 5)] + ["beam-1", "beam-2"] +
          [f"tower-slot-{n}" for n in range(1, 6)] + [f"ditch-{n}" for n in range(1, 11) if n % 5 != 3])
for path, (level, ids) in levels.items():
    if path == project["startLevel"]:  # Tutorial: nur das Nötige, dafür Riss und Pfeile (tutorial.hpp)
        for i in ["spawn", "zombie-spawn", "base", "kamera", "held", "riss", "ziel", "chest-1", "chest-2", "chest-3", "tower-slot-1", "wall-2", *(f"zeiger-{n}" for n in range(1, 6))]:
            assert i in ids, f"{path}: {i} fehlt"
        continue
    for i in needed:
        assert i in ids, f"{path}: {i} fehlt"
    assert path != "levels/adorf.json" or "gruft" in ids, f"{path}: Eingang zur Gruft fehlt"
    ends = {a["do"] for r in level["logic"]["rules"] for a in r["then"]}
    assert "win" in ends, f"{path}: Regel für das Ende der Reise fehlt"
# Reisekarte: Was es als Level gibt, muss das Spiel auch laden dürfen (Form und Straßen prüft tests/journey_test.cpp)
journey = load("assets/reise.json")
for spot in journey["places"] + journey["ways"]:
    path = f"levels/{spot['id']}.json"
    assert path in project["levels"] or not (root / path).exists(), f"{path} fehlt in project.json"
stops = {p["id"] for p in journey["places"]}
for path, (level, ids) in levels.items():
    assert path == project["startLevel"] or level["id"] in stops, f"{path}: Ort fehlt in assets/reise.json"
assert set(load("balance.json")["journey"]["toughNights"]) <= stops, "balance.json: toughNights nennt einen unbekannten Ort"
# Zwischenszenen: Jede wird gebraucht, und was sie zeigt, steht in ihrem Level (prüft auch das Spiel, aber erst, wenn sie läuft)
films = {s["film"]: s for s in load("assets/geschichte.json")["scenes"] if "film" in s}
files = {a["id"]: a["path"] for a in project["assets"] if a["path"].endswith(".cinematic.json") and a["id"] != "vorspann"}  # der Vorspann kommt beim Programmstart
assert set(films) == set(files), f"Zwischenszenen ohne Datei oder Auslöser: {sorted(set(films) ^ set(files))}"
known = {a["id"] for a in project["assets"]}
for name, scene in films.items():
    film = load(files[name])
    if "place" not in scene and not scene["when"].startswith("tutorial"):  # läuft überall: dann hängt alles an Wilma
        assert '"place"' not in json.dumps({k: film[k] for k in film if k != "cues"}), f"{files[name]}: Die Szene hat keinen festen Ort"
        continue
    ids = {a["id"] for a in load(f"levels/{scene.get('place', 'milmesgrund' if scene['when'].startswith('tutorial') else '')}.json")["authored"]}  # auch Keller
    points = [p for s in film["shots"] for k in s["keys"] for p in (k["eye"], k["look"])] + [k["point"] for a in film.get("actors", []) for k in a["keys"]] + [e["point"] for e in film.get("effects", [])]
    for point in points:
        assert "place" not in point or point["place"] in ids, f"{files[name]}: {point['place']} fehlt im Level"
    for effect in film.get("effects", []):
        assert effect["effect"] in known, f"{files[name]}: Effekt {effect['effect']} fehlt"
variables = {v["id"] for v in load(project["game"])["variables"]}
assert {"gold", "skillpoints", "journey", "fallen", "wood", "stone", "iron", "kits"} <= variables, "HUD-Variablen fehlen"
# Geodaten brauchen Quellenangaben, auch im Spiel: auf dem Startbildschirm (game.json, "credits")
shown = " ".join(load(project["game"]).get("credits", []))
assert "Comic Relief" in shown, "Startbildschirm: Schrift fehlt"
credits = (root / "CREDITS.md").read_text(encoding="utf-8")
for path in assets.values():
    if path.startswith("assets/geo/"):
        assert path in credits or (path.startswith("assets/geo/land-") and "assets/geo/land-*" in credits), f"{path} fehlt in CREDITS.md"
for path, (level, ids) in levels.items():
    source = load(Path(assets[level["world"]["heightmapAsset"]]).with_suffix(".json"))
    assert source["attribution"], f"{path}: Quellenangabe der Höhenkarte fehlt"
    if source["source"] == "handmade":  # eigenes Gelände: ehrlich sagen, dass es keine Vermessung ist
        assert "frei nachgebaut" in shown, f"{path}: Hinweis auf das nachgebaute Gelände fehlt auf dem Startbildschirm"
        continue
    assert "Höhendaten" in shown, f"{path}: Quelle der Höhendaten fehlt auf dem Startbildschirm"
    if source["source"] == "geosn":
        assert "dl-de/by-2-0, Daten verändert" in shown, f"{path}: Quelle GeoSN fehlt auf dem Startbildschirm"
    if level["world"]["featuresAsset"]:
        assert "OpenStreetMap" in shown, f"{path}: OSM-Quellenangabe fehlt auf dem Startbildschirm"

loading = load("assets/laden.json")  # ein Ort ohne Eintrag lädt mit Balken und Spielnamen
for name, words in loading["levels"].items():
    assert (name == "land" or (root / f"levels/{name}.json").exists()) and len(words) == 2, f"laden.json: {name}"
    assert (root / f"assets/hud/laden-{name}.jpg").exists(), f"assets/hud/laden-{name}.jpg fehlt: tools/make_loading_pictures.py {name}"
assert loading["hints"] and all(len(h) < 110 for h in loading["hints"]), "laden.json: Tipps fehlen oder sind zu lang"

# Kein Feld und kein Beet liegt auf einem Weg (braucht numpy; der erste CI-Schritt hat keines)
try:
    import sys
    sys.path.insert(0, str(root / "tools"))
    from clear_ways import shortfalls
except ImportError:
    print("Wege nicht geprüft: numpy fehlt")
else:
    for path in project["levels"]:
        level = load(path)
        if level["world"].get("landscape") and level["world"].get("featuresAsset"):
            assert not (found := shortfalls(level, load(assets[level["world"]["featuresAsset"]]))), f"{path}: {found[0]}: tools/clear_ways.py --schreiben"

# Offene Welt: Abschnitte, Orte und Aufträge gehören zusammen (das Spiel prüft es beim Start noch einmal)
land, tasks = load("assets/land.json"), load("assets/auftraege.json")["tasks"]
assert {f"levels/{i}.json" for i in land["low"]} == {p for p in project["levels"] if p.startswith("levels/land-")}, "Abschnitte und project.json passen nicht zusammen"
gates = {s["place"] for s in land["stops"] if "place" in s}
assert gates <= stops, "Tor zu einem unbekannten Ort: tools/make_land.py"
if stops - gates:  # ein eben angelegter Ort: spielbar über die Reisekarte, nur ohne „Ins Land“; tests/land_test.cpp verlangt alle Tore
    print("Noch ohne Tor im Land:", ", ".join(sorted(stops - gates)))
assert {t["stop"] for t in tasks} == {s["id"] for s in land["stops"] if "way" not in s}, "Jedes Dorf braucht einen Auftrag: tools/make_tasks.py"

print(f"OK: {len(assets)} Assets, {len(levels)} Level, {sum(len(ids) for _, ids in levels.values())} Objekte")
