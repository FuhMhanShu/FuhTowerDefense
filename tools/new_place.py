#!/usr/bin/env python3
"""Legt einen neuen Ort der Reise an: Karte, Level und alle Einträge. Danach ist er sofort spielbar.

    python3 tools/new_place.py netzschkau Netzschkau 12.40 50.70 --about "Marktflecken" --road elsterberg

Steht der Ort schon als Ankündigung in assets/reise.json (wie Plauen), reicht die Kennung: python3 tools/new_place.py plauen
Länge und Breite in Grad. Anpassen: Texte und Nachschub in assets/reise.json, Gelände und Plätze in tools/make_<ort>.py.
"""
import argparse
import json
import re
import subprocess
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def write(path, text):
    path.write_text(text, encoding="utf-8")


def tidy(data):
    """Wie in reise.json üblich: kurze Listen und Nachschub in einer Zeile."""
    text = json.dumps(data, indent=2, ensure_ascii=False)
    text = re.sub(r'\[\s+("[^"]+"),\s+("[^"]+")\s+\]', r"[\1, \2]", text)
    return re.sub(r'\{\s+("gold": \d+),\s+("wood": \d+),\s+("stone": \d+),\s+("iron": \d+)\s+\}', r"{\1, \2, \3, \4}", text) + "\n"


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("id", help="Kennung: Kleinbuchstaben, Ziffern, Bindestrich")
    p.add_argument("name", nargs="?")
    p.add_argument("lon", nargs="?", type=float)
    p.add_argument("lat", nargs="?", type=float)
    p.add_argument("--about", default="Dorf", help="zweite Zeile auf der Karte")
    p.add_argument("--road", help="Kennung des Nachbarorts, zu dem die Straße führt")
    p.add_argument("--needs", type=int, default=1, help="so viele gehaltene Orte, bis der Hilferuf kommt")
    a = p.parse_args()
    if not re.fullmatch(r"[a-z0-9-]+", a.id):
        p.error("Kennung: nur Kleinbuchstaben, Ziffern und Bindestrich")
    level, builder = ROOT / f"levels/{a.id}.json", ROOT / f"tools/make_{a.id.replace('-', '_')}.py"
    for path in (level, builder):
        if path.exists():
            p.error(f"{path.relative_to(ROOT)} gibt es schon")

    journey_path = ROOT / "assets/reise.json"
    journey = json.loads(journey_path.read_text(encoding="utf-8"))
    places = {x["id"]: x for x in journey["places"]}
    if a.id in {x["id"] for x in journey["ways"]}:
        p.error(f"{a.id} heißt schon ein Dungeon am Weg")
    if a.id not in places:
        area = journey["map"]
        if not a.name or a.lon is None or a.lat is None or a.road not in places:
            p.error("ein neuer Ort braucht Name, Länge, Breite und --road mit einem dieser Orte: " + ", ".join(places))
        if not (area["west"] < a.lon < area["east"] and area["south"] < a.lat < area["north"]):
            p.error(f"liegt nicht auf der Karte ({area['west']} bis {area['east']} Ost, {area['south']} bis {area['north']} Nord)")
        places[a.id] = {"id": a.id, "name": a.name, "about": a.about, "lon": a.lon, "lat": a.lat, "label": "right", "picture": "home", "needs": a.needs,
                        "call": "Die Untoten stehen vor unserem Dorf. Haltet mit uns fünf Nächte aus!",
                        "thanks": "Das Dorf ist sicher. Jeden Morgen schicken wir euch, was wir entbehren können.",
                        "supply": {"gold": 20, "wood": 4, "stone": 0, "iron": 0}}
        journey["places"].append(places[a.id])
        journey["roads"].append([a.road, a.id])
    name = places[a.id]["name"]

    text = (ROOT / "tools/vorlage_ort.py").read_text(encoding="utf-8")
    for mark, value in (("@NAME@", name), ("@DATEI@", a.id.replace("-", "_")), ("@ID@", a.id), ("@SAAT@", str(zlib.crc32(a.id.encode()) % 9000 + 1000))):
        text = text.replace(mark, value)
    write(builder, text)
    subprocess.run([sys.executable, str(builder)], cwd=ROOT, check=True)
    write(journey_path, tidy(journey))

    # Quellenangabe: Das Gelände ist erfunden, CREDITS.md muss die Dateien nennen (tests/check_project.py).
    path = ROOT / "CREDITS.md"
    write(path, path.read_text(encoding="utf-8").rstrip("\n") + f"\n\n**{name}:** `assets/geo/{a.id}.png` und `assets/geo/{a.id}_features.json`, frei nachgebaut mit `tools/{builder.name}`, keine Vermessungsdaten.\n")
    path = ROOT / "game.json"
    game = json.loads(path.read_text(encoding="utf-8"))
    game["credits"] = [re.sub(r"^(.*): Gelände und Stadt frei nachgebaut", lambda m: f"{m[1]}, {name}: Gelände und Stadt frei nachgebaut", c) for c in game["credits"]]
    write(path, json.dumps(game, indent=2, ensure_ascii=False) + "\n")
    subprocess.run([sys.executable, str(ROOT / "tools/handbuch_zahlen.py")], cwd=ROOT, check=True)
    print(f"{name} steht auf der Karte. Ansehen: build/fuh_tower_defense . --level {a.id}")


if __name__ == "__main__":
    main()
