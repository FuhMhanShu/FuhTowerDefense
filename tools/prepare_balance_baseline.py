#!/usr/bin/env python3
"""Bereitet alte Balance-Daten für einen Vergleich mit dem aktuellen Spielbuild vor.

Nur bekannte, gemeinsam eingeführte Pflichtfelder werden ergänzt. Die Baseline
muss den damaligen Spielzustand nachbilden, nicht die aktuellen Standardwerte.
Aufruf: git show BASE:balance.json | python3 tools/prepare_balance_baseline.py
"""
import copy
import json
import sys


def compatible_baseline(original):
    """Ergänzt neutrale Werte für spätere Pflichtfelder, ohne vorhandene Werte zu überschreiben."""
    baseline = copy.deepcopy(original)
    hero = baseline["hero"]
    critical_fields = ("criticalChance", "criticalMultiplier")
    if all(key not in hero for key in critical_fields):
        hero["criticalChance"] = 0
        hero["criticalMultiplier"] = 1
    elif any(key not in hero for key in critical_fields):
        raise ValueError("Unvollständige S7.1-Werte in der Baseline")
    # Vor dem 01.01.2027: keine zweite Angriffsseite, alles sofort fertig gebaut.
    baseline.setdefault("sides", {})
    baseline.setdefault("build", {"crews": 2, "help": 1, "tower": [0], "wall": [0], "ditch": [0], "trap": 0, "repair": 0})
    build = baseline["build"]
    # Vor dem 02.01.2027: eine Bauzeit für alle Türme, keine Bausätze, in jedem Ort gleich zähe Nächte.
    if "tower" in build:
        seconds = build.pop("tower")
        build.update({kind: list(seconds) for kind in ("archer", "catapult", "frost", "magic")})
    build.setdefault("kitsPerLair", 0)
    build.setdefault("kitChest", 1)
    if "journey" in baseline:
        baseline["journey"].setdefault("toughNights", {})
    return baseline


if __name__ == "__main__":
    json.dump(compatible_baseline(json.load(sys.stdin)), sys.stdout, ensure_ascii=False, indent=2)
    print()
