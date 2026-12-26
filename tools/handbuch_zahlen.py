"""Schreibt die Tabellen im Spielhandbuch aus balance.json, game.json und prefabs/enemies.

    python3 tools/handbuch_zahlen.py            # Tabellen neu schreiben
    python3 tools/handbuch_zahlen.py --pruefen  # nur prüfen (CI): Fehler, wenn eine Tabelle veraltet ist

Eine Tabelle steht in docs/handbuch zwischen <!-- zahlen:NAME --> und <!-- /zahlen -->.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GEGNER = {"zombie": "Zombie", "crawler": "Kriecher", "runner": "Runner", "thrower": "Werfer", "plague": "Seuchenträger", "knight": "Ritter",
          "tank": "Tank", "siege": "Zombie-Katapult", "king": "König"}
TUERME = {"archer": "Armbrust", "catapult": "Katapult", "frost": "Frost", "magic": "Magie"}
MAUERN = {"fence": "Zaun", "palisade": "Palisade", "stone-wall": "Steinmauer", "gate": "Holztor", "iron-gate": "Eisentor", "ditch": "Spießgraben"}
FALLEN = {"boulder": "Rollstein", "barrel": "Pulverfass", "beam": "Balkenfalle"}


def load(name):
    return json.loads((ROOT / name).read_text(encoding="utf-8"))


def zahl(x):
    return f"{x:g}".replace(".", ",")


def material(v):
    return ", ".join(f"{v[k]} {n}" for k, n in (("gold", "Gold"), ("wood", "Holz"), ("stone", "Stein"), ("iron", "Eisen")) if v.get(k)) or "–"


def tabelle(kopf, zeilen):
    return "\n".join(["| " + " | ".join(kopf) + " |", "|" + " --- |" * len(kopf), *("| " + " | ".join(z) + " |" for z in zeilen)])


def tempo(name):
    found = []

    def walk(node):
        if isinstance(node, dict):
            if "speed" in node:
                found.append(node["speed"])
            node = list(node.values())
        if isinstance(node, list):
            for child in node:
                walk(child)
    walk(load(f"prefabs/enemies/{name}.json"))
    return found[0]


def tabellen():
    b, out = load("balance.json"), {}
    leben = lambda n: f"{n} Leben"
    out["gegner"] = tabelle(["Gegner", "Tempo", "Leben", "Schaden an Mauern", "Gold", "Skillpunkte", "Durchbruch kostet"], [
        [n, f"{zahl(tempo(i))} m/s", zahl(e["health"]), f"{zahl(e['strength'])} je s", zahl(e["gold"]), str(e["points"] or "–"), leben(e["lives"])]
        for i, n in GEGNER.items() for e in [b["enemies"][i]]])
    out["naechte"] = tabelle(["Nacht", "Pulks", *GEGNER.values(), "zusammen"], [
        [str(k + 1), str(len(nacht)), *[str(sum(p.get(i, 0) for p in nacht) or "–") for i in GEGNER], str(sum(p.get(i, 0) for p in nacht for i in GEGNER))] for k, nacht in enumerate(b["nights"])])
    for i, n in TUERME.items():
        stufen, zeilen = b["towers"][i]["levels"], []
        for k, s in enumerate(stufen):
            zeile = [str(k + 1), f"{s['cost']} Gold", zahl(s["damage"]), f"{zahl(s['interval'])} s", f"{zahl(s['range'])} m"]
            if s["splash"]:
                zeile.append(f"{zahl(s['splash'])} m")
            if s["slow"]:
                zeile.append(f"{zahl(100 * s['slow'])} % für {zahl(s['slowSeconds'])} s")
            if s.get("mana"):
                zeile.append(str(s["mana"]))
            zeilen.append([*zeile, zahl(b["towers"]["health"][k])])
        kopf = ["Stufe", "Kosten", "Schaden", "Schuss alle", "Reichweite"]
        kopf += ["Umkreis"] * bool(stufen[0]["splash"]) + ["Bremst"] * bool(stufen[0]["slow"]) + ["Mana je Schuss"] * bool(stufen[0].get("mana"))
        out["turm-" + i] = tabelle([*kopf, "Hält aus"], zeilen)
    s = b["skills"]
    prozent = lambda key, plus="+": plus + " / ".join(zahl(round(100 * x, 1)) for x in s[key]) + " %"
    out["skills"] = tabelle(["Zweig", "Wirkung Stufe 1 / 2 / 3"], [
        ["Schaden", prozent("damage") + " Schaden, alle Türme"], ["Reichweite", prozent("range") + " Reichweite, alle Türme"],
        ["Spezial: Armbrust", prozent("reload", "") + " schneller laden"], ["Spezial: Katapult", prozent("splash") + " Umkreis"],
        ["Spezial: Frost", prozent("slow") + "-Punkte Bremswirkung"], ["Spezial: Magie", prozent("mana", "") + " weniger Mana"]])
    out["mauern"] = tabelle(["Bauwerk", "Kosten", "Hält aus"], [
        [n, material(w), zahl(w["health"]) if "health" in w else "unzerstörbar"] for i, n in MAUERN.items() for w in [b["walls"][i]]])
    out["fallen"] = tabelle(["Falle", "Kosten", "Schaden", "Umkreis"], [
        [n, material(t), zahl(t["damage"]), f"{zahl(t['radius'])} m"] for i, n in FALLEN.items() for t in [b["traps"][i]]])
    h = b["hero"]
    out["held"] = tabelle(["Leben", "Schaden", "Schlag alle", "Tempo", "Erholung am Tag", "Bewacht"], [
        [zahl(h["health"]), zahl(h["damage"]), f"{zahl(h['interval'])} s", f"{zahl(h['speed'])} m/s", f"{zahl(h['restPerSecond'])} Leben je s", f"{zahl(h['guard'])} m Umkreis"]])
    g, a = b["growth"], b["gear"]
    p = lambda werte, plus="+": plus + " / ".join(zahl(round(100 * x, 1)) for x in werte) + " %"
    punkte = lambda werte: "+" + " / ".join(zahl(x) for x in werte)
    out["held-stufen"] = tabelle(["Stufe", *[str(i + 2) for i in range(len(g["levels"]))]], [["Erfahrung", *[zahl(x) for x in g["levels"]]]])
    out["held-koennen"] = tabelle(["Zweig", "Wirkung Stufe 1 / 2 / 3"], [
        ["Kampf", p(g["damage"]) + " Schaden, " + punkte(g["health"]) + " Leben"], ["Erkundung", p(g["speed"]) + " Tempo, " + p(g["rest"]) + " Erholung"],
        ["Beute", p(g["loot"]) + " Beute aus Kisten und Gräbern"]])
    w, c = g["whirl"], g["cry"]
    out["held-faehigkeiten"] = tabelle(["Fähigkeit", "Taste", "Ab Stufe", "Wirkung", "Wartezeit"], [
        ["Rundumschlag", "F", str(w["level"]), f"{zahl(w['damage'])}-facher Schaden an allen im Umkreis von {zahl(w['radius'])} m", f"{zahl(w['wait'])} s"],
        ["Kriegsruf", "G", str(c["level"]), f"{zahl(c['seconds'])} s lang schlägt sie {zahl(c['pace'])}-mal so schnell und nimmt {zahl(100 * c['armour'])} % weniger Schaden", f"{zahl(c['wait'])} s"]])
    out["ausruestung"] = tabelle(["Eigenschaft", "Gewöhnlich", "Selten", "Episch", "Einzigartig"], [
        [n, *[("+" + (zahl(x) if k == "health" else zahl(round(100 * x, 1)) + " %")) for x in a[k]]] for k, n in
        (("damage", "Schaden (Waffe)"), ("health", "Leben (Rüstung)"), ("armour", "Schutz (Rüstung)"), ("loot", "Beute (Tasche)"), ("speed", "Tempo"))])
    zahlwort = lambda g, i: f"{g.count(i)} {GEGNER[i]}"
    def orte(namen, liste):
        def waechter(p):
            boss = p["guards"][:1] if p["boss"] > 1 else []
            rest = p["guards"][len(boss):]
            text = [f"Gruftherr ({zahl(b['enemies'][i]['health'] * p['boss'])} Leben)" for i in boss]
            return ", ".join(text + [zahlwort(rest, i) for i in GEGNER if i in rest])
        return tabelle(["Fundort", "Wächter", "Beute", "Skillpunkte"], [[n, waechter(p), material(p), str(p["points"] or "–")] for n, p in zip(namen, liste)])
    out["fundorte"] = orte(("Grab 1", "Grab 2", "Höhle"), b["lairs"])
    out["gruft"] = orte(("Sarkophag 1", "Sarkophag 2", "Altar"), b["crypt"])
    start = {v["id"]: v["initial"] for v in load("game.json")["variables"]}
    out["vorrat"] = tabelle(["", "Gold", "Holz", "Stein", "Eisen"], [
        ["Zu Beginn", *[str(start[k]) for k in ("gold", "wood", "stone", "iron")]], ["Je Kiste", *[str(b["chest"].get(k, 0)) for k in ("gold", "wood", "stone", "iron")]]])
    return out


def main():
    pruefen, alt, neu = "--pruefen" in sys.argv, [], tabellen()
    benutzt = set()
    for seite in sorted((ROOT / "docs/handbuch").glob("*.md")):
        text = seite.read_text(encoding="utf-8")

        def ersetze(m):
            benutzt.add(m[1])
            return f"<!-- zahlen:{m[1]} -->\n{neu[m[1]]}\n<!-- /zahlen -->"
        fertig = re.sub(r"<!-- zahlen:([\w-]+) -->\n.*?<!-- /zahlen -->", ersetze, text, flags=re.S)
        if fertig != text:
            alt.append(seite.name)
            if not pruefen:
                seite.write_text(fertig, encoding="utf-8")
    if set(neu) - benutzt:
        print("Nicht im Handbuch:", ", ".join(sorted(set(neu) - benutzt)))
        return 1
    if pruefen and alt:
        print("Veraltete Tabellen in", ", ".join(alt), "– tools/handbuch_zahlen.py ausführen")
        return 1
    print("Handbuch: Zahlen aktuell")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
