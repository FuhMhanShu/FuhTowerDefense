#!/usr/bin/env python3
"""Spielt Orte mit verschiedenen Taktiken durch und zeigt, welche hält: das echte Spiel, ohne Bild, Nacht für Nacht mit Spielstand.

Aufruf im Projektordner:
  tools/simulate_balance.py --spiel build/fuh_tower_defense --orte adorf,osterburg --taktiken armbrust,gemischt --parallel 2 --ziel ergebnis.csv
Zusätze: armbrust:ohne-kraft (nie eine Superkraft), armbrust:ruhig (nachts nichts bauen), auch beide.
Mit --wiederholungen N werden N unabhängige Partien je Ort und Taktik gespielt.
Vorhandene Zeilen derselben Messung werden übersprungen; andere Spielwerte oder Programme benötigen eine neue CSV.
Jede Partie beginnt frisch, wie der erste Ort einer Kampagne.
Die Taktiken klicken der Reihe nach alles an; gekauft wird, was das Gold hergibt. Sie sind weder klug noch schnell: ein Vergleich, kein Spieler.
"""
import argparse, csv, hashlib, json, os, re, shutil, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ORTE = "adorf osterburg markneukirchen elsterberg syrau greiz voigtsberg mylau poehl plauen schneckenstein schoeneck aschberg erlbach landwuest badelster".split()
NAECHTE = 5
ARMBRUST, KATAPULT, FROST, MAGIE = range(4)


def tuerme(arten):
    """Erst auf jeden Platz einen Turm, dann alle ausbauen; `arten` wiederholt sich."""
    bau = [f"tower-slot-{i + 1},hud:tower-{arten[i % len(arten)]}" for i in range(5)]
    return ",".join(["key:b"] + bau + [f"tower-slot-{i + 1},hud:upgrade" for i in range(5)] * 2)


def zweimal(*namen):
    return ",".join(f"{name},{name}" for name in namen)


MAUERN = zweimal(*(f"wall-{i}" for i in range(1, 11)))
FALLEN = zweimal("barrel-1", "barrel-2", "barrel-3", "barrel-4", "boulder-1", "boulder-2")
AUSLOESEN = ["barrel-1", "barrel-2", "boulder-1", "barrel-3", "barrel-4", "boulder-2"]
KAMPF = "key:h,go:foe,key:f,key:q,key:g,key:x,key:j,key:p"

# Name: (am Tag, nachts alle zehn Sekunden, zusätzlich einmal der Reihe nach)
TAKTIKEN = {
    "nichts": ("", "", []),
    "kraft": ("", "", []),
    "armbrust": (tuerme([ARMBRUST]), tuerme([ARMBRUST]), []),
    "katapult": (tuerme([KATAPULT]), tuerme([KATAPULT]), []),
    "frost": (tuerme([FROST]), tuerme([FROST]), []),
    "magie": (tuerme([MAGIE]), tuerme([MAGIE]), []),
    "mauern": (MAUERN + "," + tuerme([ARMBRUST]), tuerme([ARMBRUST]), []),
    "fallen": (FALLEN + "," + tuerme([ARMBRUST]), tuerme([ARMBRUST]), AUSLOESEN),
    "wilma": ("", KAMPF, []),
    "gemischt": (tuerme([ARMBRUST, KATAPULT, FROST, ARMBRUST, KATAPULT]) + "," + MAUERN, tuerme([ARMBRUST, KATAPULT, FROST, ARMBRUST, KATAPULT]), []),
    "gemischt-magie": (tuerme([ARMBRUST, MAGIE, FROST, KATAPULT, ARMBRUST]), tuerme([ARMBRUST, MAGIE, FROST, KATAPULT, ARMBRUST]), []),
    "gemischt-ohne-magie": (tuerme([ARMBRUST, KATAPULT, FROST, KATAPULT, ARMBRUST]), tuerme([ARMBRUST, KATAPULT, FROST, KATAPULT, ARMBRUST]), []),
    "alles": (tuerme([ARMBRUST, KATAPULT, FROST, ARMBRUST, KATAPULT]) + "," + FALLEN + "," + MAUERN, tuerme([ARMBRUST, KATAPULT, FROST, ARMBRUST, KATAPULT]) + "," + KAMPF, AUSLOESEN),
}
KISTEN = "chest-1,chest-2,chest-3,until:Kisten_voll:_0:5000"
# Ein Gespräch hält den Tag an. Der Spieler hört zu und lehnt ab wie der KI-Spieler, damit Quests die Türme nicht verfälschen.
def ablehnen():
    absagen = [knoten["config"]["options"][-1]["id"] for datei in sorted((Path(__file__).resolve().parent.parent / "quests").glob("*.quest.json"))
               for knoten in json.loads(datei.read_text(encoding="utf-8"))["nodes"] if knoten["kind"] == "choice"]
    return ",".join(f"hud:quest.next,hud:quest.{absage},hud:quest.next" for absage in dict.fromkeys(absagen))


GESPRAECH = ablehnen()
LERNEN = ",".join(f"hud:aspect-{zweig}-1,hud:learn-{zweig}" for zweig in (0, 2))  # Klinge und Hüterin; für mehr fehlt die Klasse


def nacht(taktik, tag):
    """Zusätze nach dem Namen: „:ohne-kraft“ löst nie eine Superkraft aus, „:ruhig“ baut nachts nichts."""
    taktik, *zusatz = taktik.split(":")
    am_tag, nachts, der_reihe = TAKTIKEN[taktik]
    schritte = ["load,wait:5" if tag > 1 else "wait:5"]
    if taktik != "nichts":
        schritte += [KISTEN, "key:b,key:k,key:l,key:l,key:k", "key:h,key:k," + LERNEN + ",key:k"]
    schritte += [GESPRAECH, "wait:60", GESPRAECH]
    if am_tag: schritte += [am_tag, "wait:2400", am_tag, "wait:2400"] # erst bauen lassen, dann ausbauen: Im Bau nimmt ein Platz nichts an
    ende = f"Tag_{tag + 1}" if tag < NAECHTE else "gehalten:_1"
    schritte += [GESPRAECH, "key:n,wait:1500"]
    for runde in range(16):
        schritte.append(f"until:{ende}:600") # ist die Nacht früher vorbei, geht es ohne Warten weiter
        if taktik != "nichts" and "ohne-kraft" not in zusatz: schritte.append("hud:power-arrows")
        if runde < len(der_reihe): schritte.append(der_reihe[runde])
        if nachts and "ruhig" not in zusatz: schritte.append(nachts)
    return ",".join(schritte + [f"until:{ende}:9000", "wait:30", "save", "wait:5"])


def zahl(muster, text):
    treffer = re.findall(muster, text)
    return int(treffer[-1]) if treffer else 0


def partie(spiel, projekt, ort, taktik, wiederholung, messung):
    ordner = Path(tempfile.mkdtemp(prefix="partie-"))
    zeile = {"ort": ort, "taktik": taktik, "wiederholung": wiederholung, "messung": messung, "naechte": 0, "gehalten": 0, "leben": 0, "besiegt": 0, "verlauf": "", "fehler": ""}
    verlauf = []
    try:
        for tag in range(1, NAECHTE + 1):
            lauf = subprocess.run([str(spiel), str(projekt), "--skip-scenes", "--quality", "standard", "--language", "de", "--size", "320x180", "--level", ort, "--pick", nacht(taktik, tag)],
                                  capture_output=True, text=True, errors="replace", timeout=900, env={**os.environ, "FUHGAME_SAVE_DIR": str(ordner)})
            text = lauf.stdout + lauf.stderr
            if lauf.returncode:
                # Bei einem Startfehler (z. B. ungültige Werte) die Ursache in CI
                # ausgeben, statt nur den allgemeinen Rückgabecode zu melden.
                ausgabe = lauf.stderr.strip() or lauf.stdout.strip()
                detail = " ".join(ausgabe.splitlines()[-3:])[-600:]
                zeile["fehler"] = f"Abbruch {lauf.returncode} in Nacht {tag}" + (f": {detail}" if detail else "")
                break
            hud = "\n".join(zeile for zeile in text.splitlines() if zeile.startswith("Native HUD: "))
            if not re.search(r"Besiegt: \d+, durchgebrochen: \d+, Leben \d+", hud):
                zeile["fehler"] = f"Nacht {tag}: Protokoll ohne Basisleben"
                break
            zeile["leben"] = zahl(r"durchgebrochen: \d+, Leben (\d+)", hud)
            zeile["besiegt"] = zahl(r"Besiegt: (\d+)", hud)
            verlauf.append(str(zeile["leben"]))
            # Wilma kann sterben und am Morgen wieder aufstehen. Nur die Basis entscheidet die Partie.
            if zeile["leben"] == 0:
                break
            ist_gehalten = "ist gehalten" in hud
            if not ist_gehalten and tag < NAECHTE and not re.search(rf"Native HUD: Tag {tag + 1} ", hud):
                zeile["fehler"] = f"Nacht {tag} endet nicht"
                break
            zeile["naechte"] = tag
            if ist_gehalten:
                zeile["gehalten"] = 1
                break
            if tag == NAECHTE:
                zeile["fehler"] = f"Nacht {tag} ohne bestätigten Sieg oder Niederlage"
    except OSError as fehler:
        zeile["fehler"] = str(fehler)
    except subprocess.TimeoutExpired:
        zeile["fehler"] = "zu lang"
    finally:
        shutil.rmtree(ordner, ignore_errors=True)
    zeile["verlauf"] = " ".join(verlauf)
    return zeile



def messungskennung(spiel, projekt):
    """Bindet die CSV an die Werte, den Spielbuild und diese Version der Taktiken."""
    kennung = hashlib.sha256()
    for datei in (spiel, projekt / "balance.json", Path(__file__)):
        with datei.open("rb") as quelle:
            for block in iter(lambda: quelle.read(1024 * 1024), b""):
                kennung.update(block)
    return kennung.hexdigest()


def fertige_partien(ziel, messung):
    """Nur erfolgreiche, zur aktuellen Messung gehörende Zeilen wiederverwenden."""
    if not ziel.exists() or ziel.stat().st_size == 0:
        return set()
    with ziel.open(encoding="utf-8", newline="") as datei:
        leser = csv.DictReader(datei)
        if not {"ort", "taktik", "wiederholung", "messung", "fehler"} <= set(leser.fieldnames or []):
            raise ValueError("Altes CSV-Format: Bitte eine neue --ziel-Datei verwenden.")
        fertig = set()
        for zeile in leser:
            if zeile["messung"] != messung:
                raise ValueError("Andere Spielwerte, anderer Build oder andere Taktiken: neues --ziel wählen.")
            if not zeile["fehler"]:
                fertig.add((zeile["ort"], zeile["taktik"], int(zeile["wiederholung"])))
        return fertig


def main():
    eingabe = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    eingabe.add_argument("--spiel", type=Path, default=Path("build/fuh_tower_defense"))
    eingabe.add_argument("--projekt", type=Path, default=Path("."))
    eingabe.add_argument("--orte", default=",".join(ORTE))
    eingabe.add_argument("--taktiken", default=",".join(TAKTIKEN))
    eingabe.add_argument("--parallel", type=int, default=1)
    eingabe.add_argument("--wiederholungen", type=int, default=1)
    eingabe.add_argument("--ziel", type=Path, default=Path("balance-simulation.csv"))
    wahl = eingabe.parse_args()
    if wahl.parallel < 1 or wahl.wiederholungen < 1:
        eingabe.error("--parallel und --wiederholungen müssen positiv sein")
    orte = list(dict.fromkeys(wahl.orte.split(",")))
    taktiken = list(dict.fromkeys(wahl.taktiken.split(",")))
    for taktik in taktiken:
        name, *zusaetze = taktik.split(":")
        if name not in TAKTIKEN or any(z not in {"ohne-kraft", "ruhig"} for z in zusaetze):
            eingabe.error(f"Unbekannte Taktik: {taktik}")
    spiel, projekt = wahl.spiel.resolve(), wahl.projekt.resolve()
    try:
        messung = messungskennung(spiel, projekt)
        fertig = fertige_partien(wahl.ziel, messung)
    except (OSError, ValueError) as fehler:
        eingabe.error(str(fehler))
    offen = [(ort, taktik, nummer) for ort in orte for taktik in taktiken
             for nummer in range(1, wahl.wiederholungen + 1) if (ort, taktik, nummer) not in fertig]
    fehlerzahl = 0
    with ThreadPoolExecutor(wahl.parallel) as arbeiter:
        for zeile in arbeiter.map(lambda auftrag: partie(spiel, projekt, *auftrag, messung), offen):
            print(*zeile.values(), sep=" | ", flush=True)
            if zeile["fehler"]:
                fehlerzahl += 1
                continue  # nicht speichern; beim nächsten Aufruf erneut versuchen
            neu = not wahl.ziel.exists() or wahl.ziel.stat().st_size == 0
            with wahl.ziel.open("a", encoding="utf-8", newline="") as datei:
                schreiber = csv.DictWriter(datei, fieldnames=list(zeile))
                if neu:
                    schreiber.writeheader()
                schreiber.writerow(zeile)
    return 1 if fehlerzahl else 0


if __name__ == "__main__":
    raise SystemExit(main())
