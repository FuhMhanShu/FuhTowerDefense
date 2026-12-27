"""Ändert den Schnellspeicherstand für einen Test: python3 tests/spielstand.py ORDNER '{"waves": {"lives": 5}}'"""
import json
import sys
from pathlib import Path


def merge(into, changes):
    for key, value in changes.items():
        if isinstance(value, dict) and isinstance(into.get(key), dict):
            merge(into[key], value)
        else:
            into[key] = value


path = next(Path(sys.argv[1]).glob("*/quick.json"))
saved = json.loads(path.read_text(encoding="utf-8"))
merge(saved["game"]["modules"]["native.tower-defense"], json.loads(sys.argv[2]))
path.write_text(json.dumps(saved), encoding="utf-8")
