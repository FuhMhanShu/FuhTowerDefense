#!/usr/bin/env python3
"""Lässt KI-Spieler ganze Orte durchspielen und zeigt, wo es zu leicht oder zu schwer ist.

  python3 tools/ki_spieler.py --spiel build/fuh_tower_defense --orte adorf,osterburg --saaten 2 --parallel 2 --ziel ki.jsonl

Jede Partie beginnt frisch, wie der erste Ort einer Kampagne. Das Ziel bekommt je Partie eine Zeile JSON, der Bericht kommt auf
den Bildschirm. Fertige Partien mit denselben Werten werden übersprungen. Was die Spieler können: docs/concepts/ki-spieler.md
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

ORTE = "adorf osterburg markneukirchen elsterberg syrau greiz voigtsberg mylau poehl plauen schneckenstein schoeneck aschberg erlbach landwuest badelster".split()
PROFILE = ("anfaenger", "normal", "profi")


def lesen(text):
    """Aus der Ausgabe des Spiels: die Nächte und das Ende (None, wenn die Partie nicht fertig wurde)."""
    naechte, ende = [], None
    for zeile in text.splitlines():
        if zeile.startswith("KI-Nacht "): naechte.append(json.loads(zeile[9:]))
        elif zeile.startswith("KI-Ende "): ende = json.loads(zeile[8:])
    return naechte, ende


def kennung(spiel, projekt):
    summe = hashlib.sha256()
    for datei in (spiel, projekt / "balance.json"):
        summe.update(datei.read_bytes())
    return summe.hexdigest()[:16]


def partie(spiel, projekt, ort, profil, saat, werte, modelle):
    ordner = Path(tempfile.mkdtemp(prefix="ki-"))
    zeile = {"ort": ort, "profil": profil, "saat": saat, "werte": werte, "naechte": [], "ergebnis": "", "fehler": ""}
    try:
        if modelle and modelle.exists(): # spart zehn Sekunden Rechenzeit je Partie
            (ordner / "cache").mkdir()
            shutil.copy(modelle, ordner / "cache/models.bin")
        lauf = subprocess.run([str(spiel), str(projekt), "--skip-scenes", "--quality", "standard", "--language", "de", "--size", "320x180", "--level", ort, "--pick", "until:KI_fertig:100000,until:KI_fertig:100000"],
                              capture_output=True, text=True, errors="replace", timeout=3600, env={**os.environ, "VOGT_KI": profil, "VOGT_KI_SAAT": str(saat), "FUHGAME_SAVE_DIR": str(ordner)})
        zeile["naechte"], ende = lesen(lauf.stdout)
        if lauf.returncode: zeile["fehler"] = f"Abbruch {lauf.returncode}: {(lauf.stderr or lauf.stdout).strip()[-300:]}"
        elif not ende: zeile["fehler"] = "Partie wurde nicht fertig"
        else: zeile["ergebnis"] = ende["ergebnis"]
    except subprocess.TimeoutExpired:
        zeile["fehler"] = "zu lang"
    finally:
        shutil.rmtree(ordner, ignore_errors=True)
    return zeile


def voll(nacht):
    """Alle fünf Türme auf Stufe 3: mehr geht ohne Bauplan nicht."""
    tuerme = nacht["tuerme"].split()
    return len(tuerme) >= 5 and all(int(turm[-1]) >= 3 for turm in tuerme)


def urteile(partien):
    """Auffälligkeiten je Ort; gedacht als Hinweis, wo man nachsehen sollte."""
    hinweise = []
    for ort in dict.fromkeys(p["ort"] for p in partien):
        hier = [p for p in partien if p["ort"] == ort and not p["fehler"]]
        von = lambda profil: [p for p in hier if p["profil"] == profil]
        leben = lambda p: p["naechte"][-1]["leben"] if p["naechte"] else 0
        if von("anfaenger") and all(p["ergebnis"] == "gehalten" for p in von("anfaenger")): hinweise.append(f"{ort}: Auch ein Anfänger hält den Ort immer.")
        if von("normal") and all(p["ergebnis"] == "gefallen" for p in von("normal")): hinweise.append(f"{ort}: Zu schwer, ein normaler Spieler verliert immer.")
        if von("normal") and all(p["ergebnis"] == "gehalten" and sum(n["verloren"] for n in p["naechte"]) == 0 for p in von("normal")): hinweise.append(f"{ort}: Zu leicht, ein normaler Spieler verliert kein einziges Leben.")
        if any(p["ergebnis"] == "gefallen" for p in von("profi")): hinweise.append(f"{ort}: Selbst der Profi verliert hier.")
        frueh = [next((n["tag"] for n in p["naechte"] if voll(n)), None) for p in von("normal") + von("profi")]
        if frueh and all(tag and tag <= 3 for tag in frueh): hinweise.append(f"{ort}: Nach Nacht {max(frueh)} ist alles ausgebaut, danach fehlt ein Ziel.")
        if von("normal") and von("anfaenger") and min(map(leben, von("anfaenger"))) > max(map(leben, von("normal"))): hinweise.append(f"{ort}: Der Anfänger steht besser da als der normale Spieler.")
    return hinweise


def bericht(partien):
    zeilen = ["| Ort | Spieler | Ergebnis | Leben nach jeder Nacht | Türme am Ende | Wilma fällt |", "| --- | --- | --- | --- | --- | --- |"]
    for p in sorted(partien, key=lambda p: (ORTE.index(p["ort"]) if p["ort"] in ORTE else 99, PROFILE.index(p["profil"]), p["saat"])):
        ende = p["naechte"][-1] if p["naechte"] else None
        ergebnis = "**Fehler:** " + p["fehler"] if p["fehler"] else "hält" if p["ergebnis"] == "gehalten" else f"fällt in Nacht {ende['tag']}" if ende else "fällt"
        zeilen.append(f"| {p['ort']} | {p['profil']} {p['saat']} | {ergebnis} | {' '.join(str(n['leben']) for n in p['naechte'])} | {ende['tuerme'] if ende else ''} | {sum(n['wilma_faellt'] for n in p['naechte'])} × |")
    hinweise = urteile(partien)
    return "\n".join(zeilen + ["", "Auffällig:" if hinweise else "Nichts Auffälliges."] + ["- " + h for h in hinweise])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--spiel", type=Path, default=Path("build/fuh_tower_defense"))
    parser.add_argument("--projekt", type=Path, default=Path("."))
    parser.add_argument("--orte", default="adorf")
    parser.add_argument("--profile", default=",".join(PROFILE))
    parser.add_argument("--saaten", type=int, default=1, help="so viele Partien je Ort und Spieler")
    parser.add_argument("--parallel", type=int, default=1)
    parser.add_argument("--ziel", type=Path, default=Path("ki.jsonl"))
    parser.add_argument("--modelle", type=Path, help="fertige models.bin aus dem Datenordner des Spiels")
    wahl = parser.parse_args()
    orte = ORTE if wahl.orte == "alle" else wahl.orte.split(",")
    profile = wahl.profile.split(",")
    if fremd := [p for p in profile if p not in PROFILE]: parser.error("Unbekannter Spieler: " + ", ".join(fremd))
    if wahl.saaten < 1 or wahl.parallel < 1: parser.error("--saaten und --parallel ab 1")
    spiel, werte = wahl.spiel.resolve(), kennung(wahl.spiel, wahl.projekt)
    fertig = {}
    if wahl.ziel.exists():
        for zeile in wahl.ziel.read_text(encoding="utf-8").splitlines():
            p = json.loads(zeile)
            if p["werte"] == werte and not p["fehler"]: fertig[(p["ort"], p["profil"], p["saat"])] = p
    gewollt = [(ort, profil, saat) for ort in orte for profil in profile for saat in range(1, wahl.saaten + 1)]
    partien = [fertig[g] for g in gewollt if g in fertig]
    with ThreadPoolExecutor(wahl.parallel) as helfer, wahl.ziel.open("a", encoding="utf-8") as ziel:
        laufend = [helfer.submit(partie, spiel, wahl.projekt.resolve(), *g, werte, wahl.modelle) for g in gewollt if g not in fertig]
        for eine in as_completed(laufend):
            p = eine.result()
            partien.append(p)
            ziel.write(json.dumps(p, ensure_ascii=False) + "\n")
            ziel.flush()
            print(f"{p['ort']}, {p['profil']} {p['saat']}: {p['fehler'] or p['ergebnis']}", file=sys.stderr, flush=True)
    print(bericht(partien))
    return 1 if any(p["fehler"] for p in partien) else 0


if __name__ == "__main__":
    sys.exit(main())
