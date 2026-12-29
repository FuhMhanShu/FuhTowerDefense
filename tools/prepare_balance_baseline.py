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
    """Ergänzt die neutralen S7.1-Werte, ohne vorhandene Werte zu überschreiben."""
    baseline = copy.deepcopy(original)
    hero = baseline["hero"]
    critical_fields = ("criticalChance", "criticalMultiplier")
    if all(key not in hero for key in critical_fields):
        hero["criticalChance"] = 0
        hero["criticalMultiplier"] = 1
    elif any(key not in hero for key in critical_fields):
        raise ValueError("Unvollständige S7.1-Werte in der Baseline")
    return baseline


if __name__ == "__main__":
    json.dump(compatible_baseline(json.load(sys.stdin)), sys.stdout, ensure_ascii=False, indent=2)
    print()
