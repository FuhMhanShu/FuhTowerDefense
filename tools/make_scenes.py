#!/usr/bin/env python3
"""Schreibt die Zwischenszenen nach assets/szenen/. Ändern geht hier oder im Editor (Reiter Szenen); wer den Editor nimmt, trägt es hier nach.

    python3 tools/make_scenes.py          schreiben
    python3 tools/make_scenes.py --check  nur prüfen, ob die Dateien dazu passen
"""
import json
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parents[1]


def at(place, x, y, z):
    return {"place": place, "offset": [x, y, z]}


def key(ms, eye, look, fov=42, ease="linear", **more):
    return {"at": ms, "eye": eye, "look": look, "fov": fov, "ease": ease, **more}


def black(name, start, end, a, b):
    return {"id": name, "start": start, "end": end, "from": a, "to": b}


def title(start, end, place, time):
    return {"id": "titel", "start": start, "end": end, "kind": "title", "text": place, "speaker": time}


scenes = {
    # Plauen heute: vom Riss am Ende der Straße über die Häuser zu Wilma.
    "szene-milmesgrund": {
        "formatVersion": 1, "name": "scene.home", "duration": 11000, "bars": 0.1, "release": 1800, "once": True, "replay": True,
        "shots": [
            {"id": "strasse", "start": 0, "end": 6200, "path": "curve", "keys": [
                key(0, at("riss", -10, 30, 26), at("riss", 40, 2, -44), 46),
                key(2800, at("riss", 26, 22, -6), at("ziel", 0, 1, 0), 44),
                key(6200, at("ziel", -4, 11, 16), at("held", 0, 1, 0), 40)]},
            {"id": "wilma", "start": 6200, "end": 11000, "blend": 1400, "avoid": True, "keys": [
                key(0, at("held", 3.4, 2.1, 5.2), at("held", 0, 1.3, 0), 36, blur=0.5),
                key(4800, at("held", 2.2, 1.9, 4.2), at("held", 0, 1.35, 0), 33, blur=0.6)]}],
        "fades": [black("auf", 0, 1400, 1, 0)],
        "captions": [title(1600, 5600, "scene.home.place", "scene.home.time")],
    },
    # Ankunft im Jahr 1354: über Burg und Dächer, dann zu Wilma. Danach spricht Marga sie an.
    "szene-adorf": {
        "formatVersion": 1, "name": "scene.adorf", "duration": 11000, "bars": 0.1, "release": 1800, "once": True, "replay": True,
        "shots": [
            {"id": "burg", "start": 0, "end": 6400, "path": "curve", "keys": [
                key(0, at("burg", 46, 34, 44), at("burg", -6, 2, 0), 46),
                key(3200, at("burg", 6, 27, 52), at("burg", -30, 0, 6), 44),
                key(6400, at("burg", -40, 32, 48), at("held", -6, 0, 0), 42)]},
            {"id": "wilma", "start": 6400, "end": 11000, "blend": 1400, "avoid": True, "keys": [
                key(0, at("held", -5.4, 2.3, 3.0), at("held", 0, 1.3, 0), 36, blur=0.5),
                key(4600, at("held", -4.2, 2.0, 2.2), at("held", 0, 1.35, 0), 33, blur=0.6)]}],
        "fades": [black("auf", 0, 1400, 1, 0)],
        "captions": [title(1600, 5800, "scene.adorf.place", "scene.adorf.time")],
    },
    # Der Film vom Programmstart, zum Wiederansehen im Pausemenü.
    "szene-vorspann": {
        "formatVersion": 1, "name": "scene.film", "duration": 90000, "replay": True, "duck": 1,
        "fades": [{"id": "grund", "start": 0, "end": 300, "from": 1, "to": 1}, black("zu", 89000, 90000, 0, 1)],
        "pictures": [{"id": "film", "start": 0, "end": 90000, "soft": 0, "picture": "vorspann-film", "fit": "contain"}],
        "cues": [{"id": "stille", "at": 0, "kind": "music", "name": "", "fade": 300}, {"id": "ton", "at": 0, "kind": "voice", "name": "vorspann-ton"}],
    },
}

bad = []
for name, scene in scenes.items():
    path = root / "assets/szenen" / f"{name}.cinematic.json"
    text = json.dumps(scene, ensure_ascii=False, indent=1) + "\n"
    if "--check" in sys.argv:
        if not path.is_file() or json.loads(path.read_text(encoding="utf-8")) != scene:
            bad.append(path.name)
    else:
        path.write_text(text, encoding="utf-8")
if bad:
    sys.exit("Passt nicht zu tools/make_scenes.py: " + ", ".join(bad))
