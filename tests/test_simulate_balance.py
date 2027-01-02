"""Regressionsprüfungen für den Taktikvergleich, ohne Grafik oder Spielbuild."""
import csv
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import simulate_balance as balance
from prepare_balance_baseline import compatible_baseline


def lauf(tag, leben=40, zusatz=""):
    """Nachbildung der abschließenden Debug-Zeilen des nativen Spielhosts."""
    return subprocess.CompletedProcess([], 0,
        f"Native HUD: Tag {tag} (7 Uhr)\n"
        f"Native HUD: Besiegt: 12, durchgebrochen: 0, Leben {leben}, Gräber offen: 0\n"
        f"Native HUD: {zusatz}\n", "")


# Ohne zweite Seite und ohne Bauzeit, wie vor dem 01.01.2027
SOFORT = {"sides": {}, "build": {"crews": 2, "help": 1, "wall": [0], "ditch": [0], "trap": 0, "repair": 0,
                                  "archer": [0], "catapult": [0], "frost": [0], "magic": [0], "kitsPerLair": 0, "kitChest": 1}}


class SimulationTest(unittest.TestCase):
    def test_baseline_vor_s71_bleibt_neutral(self):
        original = {"hero": {"damage": 4}, "towers": [{"damage": 2}]}
        result = compatible_baseline(original)
        self.assertEqual(result, {"hero": {"damage": 4, "criticalChance": 0, "criticalMultiplier": 1},
                                  "towers": [{"damage": 2}], **SOFORT})
        self.assertNotIn("criticalChance", original["hero"])

    def test_baseline_mit_s71_behaelt_werte(self):
        original = {"hero": {"damage": 7, "criticalChance": .2, "criticalMultiplier": 2}, "sides": {"adorf": {}}, "build": {"crews": 3, "kitsPerLair": 1, "kitChest": 2}}
        self.assertEqual(compatible_baseline(original), original)
        with self.assertRaises(ValueError):
            compatible_baseline({"hero": {"criticalChance": .2}})

    def test_baseline_mit_einer_bauzeit_fuer_alle_tuerme(self):
        original = {"hero": {"criticalChance": .2, "criticalMultiplier": 2}, "sides": {}, "build": {"tower": [10, 12]}, "journey": {"toughPerNight": .42}}
        result = compatible_baseline(original)
        self.assertEqual(result["build"], {"archer": [10, 12], "catapult": [10, 12], "frost": [10, 12], "magic": [10, 12], "kitsPerLair": 0, "kitChest": 1})
        self.assertEqual(result["journey"], {"toughPerNight": .42, "toughNights": {}})
        self.assertIn("tower", original["build"])

    def test_abbruch_zeigt_fehlerursache(self):
        failure = subprocess.CompletedProcess([], 1, "", "Spielwerte ungültig: hero.criticalChance")
        with patch.object(balance.subprocess, "run", return_value=failure):
            zeile = balance.partie(Path("spiel"), Path("projekt"), "adorf", "magie", 1, "abc")
        self.assertIn("hero.criticalChance", zeile["fehler"])

    def test_wilmas_tod_ist_keine_niederlage(self):
        naechte = [lauf(tag + 1, zusatz="Wilma ist gefallen") for tag in range(1, 5)]
        naechte.append(lauf(5, zusatz="Karte: Adorf, gehalten: 1, Adorf ist gehalten!"))
        with patch.object(balance.subprocess, "run", side_effect=naechte) as prozess:
            zeile = balance.partie(Path("spiel"), Path("projekt"), "adorf", "magie", 1, "abc")
        self.assertEqual(prozess.call_count, 5)
        self.assertEqual((zeile["gehalten"], zeile["naechte"], zeile["fehler"]), (1, 5, ""))
        self.assertIn("--language", prozess.call_args.args[0])

    def test_basis_verloren(self):
        with patch.object(balance.subprocess, "run", return_value=lauf(1, leben=0)):
            zeile = balance.partie(Path("spiel"), Path("projekt"), "adorf", "nichts", 1, "abc")
        self.assertEqual((zeile["gehalten"], zeile["leben"], zeile["fehler"]), (0, 0, ""))

    def test_unvollstaendige_letzte_nacht_ist_fehler(self):
        with patch.object(balance.subprocess, "run", side_effect=[lauf(tag) for tag in (2, 3, 4, 5, 5)]):
            zeile = balance.partie(Path("spiel"), Path("projekt"), "adorf", "magie", 1, "abc")
        self.assertIn("ohne bestätigten Sieg", zeile["fehler"])

    def test_fehlendes_protokoll_ist_fehler(self):
        with patch.object(balance.subprocess, "run", return_value=subprocess.CompletedProcess([], 0, "", "")):
            zeile = balance.partie(Path("spiel"), Path("projekt"), "adorf", "magie", 1, "abc")
        self.assertIn("ohne Basisleben", zeile["fehler"])

    def test_resume_pro_messung_und_wiederholung(self):
        with tempfile.TemporaryDirectory() as ordner:
            ziel = Path(ordner) / "messung.csv"
            with ziel.open("w", encoding="utf-8", newline="") as datei:
                writer = csv.writer(datei)
                writer.writerow(["ort", "taktik", "wiederholung", "messung", "fehler"])
                writer.writerow(["adorf", "magie", 1, "abc", ""])
                writer.writerow(["adorf", "magie", 2, "abc", "Abbruch"])
            self.assertEqual(balance.fertige_partien(ziel, "abc"), {("adorf", "magie", 1)})
            with self.assertRaises(ValueError):
                balance.fertige_partien(ziel, "andere")

    def test_geaenderte_spielwerte_erhalten_neue_kennung(self):
        with tempfile.TemporaryDirectory() as ordner:
            projekt = Path(ordner)
            spiel = projekt / "spiel"
            spiel.write_bytes(b"Spielbuild")
            werte = projekt / "balance.json"
            werte.write_text("{}", encoding="utf-8")
            vorher = balance.messungskennung(spiel, projekt)
            self.assertEqual(vorher, balance.messungskennung(spiel, projekt))
            werte.write_text('{"magic":15}', encoding="utf-8")
            self.assertNotEqual(vorher, balance.messungskennung(spiel, projekt))

    def test_gemischte_taktiken_unterscheiden_sich_nur_durch_einen_turm(self):
        ohne = balance.nacht("gemischt-ohne-magie:ohne-kraft", 1)
        mit = balance.nacht("gemischt-magie:ohne-kraft", 1)
        self.assertIn("tower-slot-2,hud:tower-3", mit)
        self.assertEqual(mit.replace("tower-slot-2,hud:tower-3", "tower-slot-2,hud:tower-1"), ohne)
        self.assertNotIn("hud:power-arrows", mit)


if __name__ == "__main__":
    unittest.main()
