#!/usr/bin/env python3
"""Auswertung der KI-Partien (tools/ki_spieler.py), ohne das Spiel zu starten."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ki_spieler as ki


def partie(profil, ergebnis, leben, tuerme="archer3 archer3 archer3 archer3 archer3", fehler=""):
    vorher, naechte = 40, []
    for tag, rest in enumerate(leben, 1):
        naechte.append({"tag": tag, "leben": rest, "verloren": vorher - rest, "tuerme": tuerme, "wilma_faellt": 0})
        vorher = rest
    return {"ort": "adorf", "profil": profil, "saat": 1, "naechte": naechte, "ergebnis": ergebnis, "fehler": fehler}


class Auswertung(unittest.TestCase):
    def test_lesen(self):
        naechte, ende = ki.lesen('Start\nKI-Nacht {"tag":1}\nNative HUD: x\nKI-Nacht {"tag":2}\nKI-Ende {"ergebnis":"gehalten"}\n')
        self.assertEqual(([n["tag"] for n in naechte], ende["ergebnis"]), ([1, 2], "gehalten"))
        self.assertIsNone(ki.lesen("Abbruch")[1])

    def test_zu_leicht(self):
        text = "\n".join(ki.urteile([partie("anfaenger", "gehalten", [40, 40]), partie("normal", "gehalten", [40, 40])]))
        self.assertIn("Auch ein Anfänger", text)
        self.assertIn("kein einziges Leben", text)
        self.assertIn("Nach Nacht 1 ist alles ausgebaut", text)

    def test_zu_schwer(self):
        text = "\n".join(ki.urteile([partie("normal", "gefallen", [20, 0], "archer1"), partie("profi", "gefallen", [30, 0], "archer2")]))
        self.assertIn("Zu schwer", text)
        self.assertIn("Selbst der Profi", text)

    def test_gut(self):
        self.assertEqual(ki.urteile([partie("anfaenger", "gefallen", [30, 0], "archer1"), partie("normal", "gehalten", [38, 21], "archer2"), partie("profi", "gehalten", [40, 39], "archer2")]), [])

    def test_fehler_zaehlt_nicht(self):
        kaputt = partie("normal", "", [], fehler="zu lang")
        self.assertEqual(ki.urteile([kaputt]), [])
        self.assertIn("**Fehler:** zu lang", ki.bericht([kaputt]))


if __name__ == "__main__":
    unittest.main()
