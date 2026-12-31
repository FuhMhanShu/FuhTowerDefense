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
    """Ergänzt neutrale Werte für Felder, die der aktuelle Build erwartet, ohne vorhandene zu überschreiben."""
    baseline = copy.deepcopy(original)
    hero = baseline["hero"]
    critical_fields = ("criticalChance", "criticalMultiplier")
    if all(key not in hero for key in critical_fields):
        hero["criticalChance"] = 0
        hero["criticalMultiplier"] = 1
    elif any(key not in hero for key in critical_fields):
        raise ValueError("Unvollständige S7.1-Werte in der Baseline")
    # Turm-Pfade ab 5.10: Der Build erwartet freeze/shatter/chain/hex mit je 2 Stufen.
    # Neutrale Werte: identisch mit Stufe 3, damit sich das Spielverhalten nicht ändert.
    towers = baseline.get("towers", {})
    for turret, paths in (("frost", ("freeze", "shatter")), ("magic", ("chain", "hex"))):
        if turret in towers and "levels" in towers[turret]:
            stage3 = towers[turret]["levels"][2]
            for path in paths:
                if path not in towers[turret]:
                    neutral = copy.deepcopy(stage3)
                    neutral["cost"] = 1
                    neutral["iron"] = 0
                    towers[turret][path] = [neutral, copy.deepcopy(neutral)]
    return baseline


if __name__ == "__main__":
    json.dump(compatible_baseline(json.load(sys.stdin)), sys.stdout, ensure_ascii=False, indent=2)
    print()
