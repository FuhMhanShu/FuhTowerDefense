#!/usr/bin/env python3
"""Prüft die Texte des Spiels: python3 tests/check_texts.py

- texts/de und texts/en kennen dieselben Schlüssel und dieselben Platzhalter {name}.
- Jeder Satz aus den Daten (Geschichte, Orte, Aufträge, Ladebild, Level, game.json) ist übersetzt; nichts Übersetztes ist überflüssig.
- Jeder Schlüssel im Code steht in den Dateien und umgekehrt.
- Im Code steht kein Text für den Spieler. Ausgenommen sind Fehlermeldungen beim Laden der Daten und die Zeilen für Protokoll und
  Tests (NativeModule::readout): Funktionen, über denen „/// Protokoll“ steht, und Zeilen mit „// Protokoll“.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
errors = []
QUESTS = set()  # Schlüssel aus quests/*.json
CONTROLS = []  # aus game.json: Ihre Titel sind Schlüssel aus spiel.json
FILES = sorted(ROOT.glob("*.hpp")) + [ROOT / "main.cpp", ROOT / "startup/splash.cpp"]  # im Startbild stehen sonst nur Namen und Lizenzkürzel


def load(path):
    def once(pairs):
        keys = [key for key, _ in pairs]
        for key in {key for key in keys if keys.count(key) > 1}:
            errors.append(f"{path.relative_to(ROOT)}: „{key}“ steht doppelt")
        return dict(pairs)
    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=once)


def language(name):
    texts = {}
    for path in sorted((ROOT / "texts" / name).glob("*.json")):
        for key, value in load(path).items():
            if key in texts:
                errors.append(f"{path.relative_to(ROOT)}: „{key}“ steht schon in einer anderen Datei")
            if not value.strip():
                errors.append(f"{path.relative_to(ROOT)}: „{key}“ ist leer")
            texts[key] = value
    return texts


def holders(text):
    return set(re.findall(r"\{([\w:]+)\}", text))


def quest_keys(quest):
    """Textschlüssel eines Questgraphen: Gespräche, Antworten, Tagebuch, Meldungen und Sprecher."""
    for node in quest["nodes"]:
        config = node.get("config", {})
        yield from (config[key] for key in ("text", "title") if key in config)
        yield from (option["text"] for option in config.get("options", []) if "text" in option)
        if "speaker" in config:
            yield "speaker." + config["speaker"]
        if node.get("action", {}).get("id") == "native.tower-defense.note":
            yield node["action"]["arguments"]["text"]


def scene_keys():
    """Textschlüssel der Zwischenszenen. Ein Wort ohne Punkt ist ein Name und steht so da."""
    for path in (ROOT / "scenes").glob("*.cinematic.json"):
        scene = load(path)  # der Name steht im Pausemenü, wenn man sie dort wiederfindet
        yield from (word for word in (scene.get("name", ""),) if re.fullmatch(r"film\.[a-z0-9.-]+", word))
        for caption in scene.get("captions", []):
            yield from (word for word in (caption["text"], caption.get("speaker", "")) if re.fullmatch(r"film\.[a-z0-9.-]+", word))


def data_texts():
    """Deutsche Sätze, die bei den Daten stehen."""
    out = set()
    story = load(ROOT / "assets/geschichte.json")
    out |= {person["name"] for person in story["people"]} | set(story["credits"])
    for scene in story["scenes"]:
        out |= {line[1] for line in scene.get("lines", [])} | ({scene["title"]} if "title" in scene else set())
    journey = load(ROOT / "assets/reise.json")
    for place in journey["places"]:
        out |= {place["about"], place["call"], place["thanks"]}
    for way in journey["ways"]:
        out |= {way["name"], way["about"], way["text"], way["keeper"]}
    loading = load(ROOT / "assets/laden.json")
    out |= {word for pair in loading["levels"].values() for word in pair} | set(loading["hints"])
    game = load(ROOT / "game.json")
    CONTROLS.extend(game.get("controls", []))
    out |= set(game["credits"]) | {mode["title"] for mode in game["modes"]} | {start["title"] for mode in game["modes"] for start in mode["starts"]}
    for task in load(ROOT / "assets/auftraege.json")["tasks"]:
        out |= {task[key] for key in ("who", "title", "thing", "ask", "thanks")}

    def messages(value):
        if isinstance(value, dict):
            if isinstance(value.get("text"), str):
                out.add(value["text"])
            for part in value.values():
                messages(part)
        elif isinstance(value, list):
            for part in value:
                messages(part)
    for path in (ROOT / "quests").glob("*.json"):  # Quests nennen Schlüssel, siehe quest_keys
        QUESTS.update(quest_keys(load(path)))
    for path in (ROOT / "levels").glob("*.json"):
        messages(json.loads(path.read_text(encoding="utf-8")))
    return out - {""}


STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')
GERMAN = re.compile(r"[äöüßÄÖÜ„“–]|^ ?[A-Z][a-z]{2,}|[A-Za-z]{2,}[:!?,.]? [A-Za-z]{2,}|^[ ,:]+[a-z]{3,}")
DIAGNOSE = re.compile(r"in\.fail\(|\berror = |std::cerr|\bfail\(|return fail|#include|throw std::runtime_error|refused\(")
NAMES = {"Wilma", "Wilma ", "Call of the Vogt"}  # in jeder Sprache gleich
KEY = re.compile(r"[a-z][\w-]*(\.[\w-]+)+")


def code():
    """(Datei, Zeile, Text) aller Zeichenketten, ohne Kommentare und ohne Prüfausgaben."""
    for path in FILES:
        skip = False
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            if line.startswith("/// Protokoll"):
                skip = True
            elif skip and line.startswith("}"):
                skip = False
                continue
            log = skip or path.name == "splash.cpp" or "// Protokoll" in line or "(Protokoll)" in line or DIAGNOSE.search(line)
            for match in STRING.finditer(line):
                before = STRING.sub("", line[:match.start()])
                if "//" in before:
                    break
                yield path.name, number, match.group(1), bool(log)


def main():
    german, english, data = language("de"), language("en"), data_texts()
    for key in sorted(german.keys() - english.keys()):
        errors.append(f"texts/en: „{key}“ fehlt")
    for key in sorted(data - english.keys()):
        errors.append(f"texts/en: Satz aus den Daten fehlt: „{key}“")
    for key in sorted(english.keys() - german.keys() - data):
        errors.append(f"texts/en: „{key}“ gibt es im Deutschen nicht (mehr)")
    for key, value in english.items():
        if holders(value) != holders(german.get(key, key)):
            errors.append(f"texts/en: „{key}“ braucht die Platzhalter {sorted(holders(german.get(key, key)))}")
    used = set()
    saved = set(re.findall(r'\{"([^"]+)", "unique\.', (ROOT / "items.hpp").read_text(encoding="utf-8")))  # Namen aus alten Spielständen
    sources = "\n".join(path.read_text(encoding="utf-8") for path in FILES)
    for name in re.findall(r'\btr\("([^"]+)"', sources):
        if name not in german and not name.startswith(("engine.", "{key:")):
            errors.append(f"Schlüssel „{name}“ steht im Code, aber nicht in texts/de")
    for name in re.findall(r'\btrn\("([^"]+)"', sources):
        for form in (".one", ".other"):
            if name + form not in german:
                errors.append(f"Schlüssel „{name}{form}“ steht im Code, aber nicht in texts/de")
    for file, number, text, log in code():
        used.add(text)
        if not log and text not in NAMES and text not in saved and text not in german and not KEY.fullmatch(text) and GERMAN.search(text):
            errors.append(f"{file}:{number}: Text im Code: „{text}“")
    for key in sorted(QUESTS):
        used.add(key)
        if key not in german:
            errors.append(f"Quest-Schlüssel „{key}“ fehlt in texts/de")
    for key in scene_keys():
        used.add(key)
        if key not in german:
            errors.append(f"Zwischenszene: Schlüssel „{key}“ fehlt in texts/de")
    for control in CONTROLS:
        used.add(control["title"])
        if control["title"] not in german:
            errors.append(f"game.json: Taste {control['key']}: „{control['title']}“ fehlt in texts/de")
    keys = {control["key"] for control in CONTROLS}
    for key, value in [*german.items(), *english.items()]:
        for name in holders(key) | holders(value):
            if name.startswith("key:") and name[4:] not in keys:
                errors.append(f"„{key}“ nennt die Taste {name[4:]}, die nicht in game.json steht")
    for key in sorted(german):
        if key not in used and re.sub(r"\.(one|other)$", "", key) not in used:
            errors.append(f"texts/de: „{key}“ benutzt niemand")
    for error in errors:
        print("FEHLER:", error)
    if errors:
        return 1
    print(f"Texte: {len(german)} Schlüssel, {len(data)} Sätze aus den Daten, Deutsch und Englisch vollständig")
    return 0


if __name__ == "__main__":
    sys.exit(main())
