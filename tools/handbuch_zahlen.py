"""Schreibt die Tabellen im Spielhandbuch aus balance.json, assets/reise.json, game.json und prefabs/enemies.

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
          "tank": "Tank", "siege": "Zombie-Katapult", "hound": "Zombiehund", "torchbearer": "Fackelträger", "digger": "Totengräber", "ram": "Rammbock", "king": "König"}
TUERME = {"archer": "Armbrust", "catapult": "Katapult", "frost": "Frost", "magic": "Magie"}
MAUERN = {"fence": "Zaun", "palisade": "Palisade", "stone-wall": "Steinmauer", "gate": "Holztor", "iron-gate": "Eisentor", "ditch": "Spießgraben", "oil-ditch": "Ölgraben"}
FALLEN = {"boulder": "Rollstein", "barrel": "Ölfass", "beam": "Balkenfalle"}


SAGEN = {"hunter": "Wilder Jäger", "giant": "Riese", "prince": "Verfluchter Fürst"}
KAPELLE = {"fiddler": "Geiger", "drummer": "Trommler", "tubist": "Tubist", "maestro": "Kapellmeister"}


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
    def wirkung(e):
        if "aura" not in e: return f"bläst alle {zahl(e['throwInterval'])} s auf Türme und Mauern, {zahl(e['throwRange'])} m weit, {zahl(e['throwDamage'])} Schaden"
        a, teile = e["aura"], []
        if a["speed"] > 1: teile.append(f"{zahl(round(100 * (a['speed'] - 1)))} % schneller")
        if a["strength"] > 1: teile.append(f"schlagen {zahl(a['strength'])}-mal so stark")
        if a["armour"] > 0: teile.append(f"nehmen {zahl(round(100 * a['armour']))} % weniger Schaden")
        return f"alle im Umkreis von {zahl(a['radius'])} m: " + ", ".join(teile)
    out["kapelle"] = tabelle(["Musikant", "Tempo", "Leben", "Gold", "Durchbruch kostet", "Wirkung"], [
        [n, f"{zahl(tempo(i))} m/s", zahl(e["health"]), zahl(e["gold"]), leben(e["lives"]), wirkung(e)] for i, n in KAPELLE.items() for e in [b["enemies"][i]]])
    out["sagen"] = tabelle(["Anführer", "Tempo", "Leben", "Schaden an Mauern", "Gold", "Skillpunkte", "Durchbruch kostet", "Ruft zweimal"], [
        [n, f"{zahl(tempo(i))} m/s", zahl(e["health"]), f"{zahl(e['strength'])} je s", zahl(e["gold"]), str(e["points"]), leben(e["lives"]), f"{e['helpers']} {GEGNER[e['helper']]}"]
        for i, n in SAGEN.items() for e in [b["enemies"][i]]])
    for ort, eigene in b["placeNights"].items():
        alle = {**GEGNER, **KAPELLE, **SAGEN}
        da = {i: n for i, n in alle.items() if any(p.get(i) for nacht in eigene for p in nacht)}
        out[f"naechte-{ort}"] = tabelle(["Nacht", "Pulks", *da.values(), "zusammen"], [
            [str(k + 1), str(len(nacht)), *[str(sum(p.get(i, 0) for p in nacht) or "–") for i in da], str(sum(p.get(i, 0) for p in nacht for i in da))] for k, nacht in enumerate(eigene)])
    for i, n in TUERME.items():
        stufen, zeilen = b["towers"][i]["levels"], []
        for k, s in enumerate(stufen):
            zeile = [str(k + 1), f"{s['cost']} Gold", *([str(s["crew"])] if "crew" in s else []), zahl(s["damage"]), f"{zahl(s['interval'])} s", f"{zahl(s['range'])} m"]
            if s["splash"]:
                zeile.append(f"{zahl(s['splash'])} m")
            if s["slow"]:
                zeile.append(f"{zahl(100 * s['slow'])} % für {zahl(s['slowSeconds'])} s")
            if s.get("mana"):
                zeile.append(str(s["mana"]))
            zeilen.append([*zeile, zahl(b["towers"]["health"][k])])
        kopf = ["Stufe", "Kosten", *(["Schützen"] if "crew" in stufen[0] else []), "Schaden je Schuss", "Schuss alle", "Reichweite"]
        kopf += ["Umkreis"] * bool(stufen[0]["splash"]) + ["Bremst"] * bool(stufen[0]["slow"]) + ["Mana je Schuss"] * bool(stufen[0].get("mana"))
        out["turm-" + i] = tabelle([*kopf, "Hält aus"], zeilen)
    extra = {"crew": lambda n: f"{n} Schützen", "pierce": lambda n: f"durchschlägt {n} weitere", "fireSeconds": lambda n: f"Boden brennt {zahl(n)} s", "pieces": lambda n: f"{n} Brocken mit halbem Schaden"}
    for i, wege in (("archer", {"volley": "Salve", "sniper": "Scharfschütze"}), ("catapult", {"firebomb": "Feuerkugeln", "hail": "Hagelschlag"})):
        out[f"wege-{i}"] = tabelle(["Richtung", "Stufe", "Kosten", "Schaden je Schuss", "Schuss alle", "Reichweite", "Besonders", "Hält aus"], [
            [name, str(k + 4), f"{s['cost']} Gold, {s['iron']} Eisen", zahl(s["damage"]), f"{zahl(s['interval'])} s", f"{zahl(s['range'])} m",
             next(wort(s[w]) for w, wort in extra.items() if w in s), zahl(b["towers"]["health"][k + 3])] for weg, name in wege.items() for k, s in enumerate(b["towers"][i][weg])])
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
    f = b["fire"]
    out["feuer"] = tabelle(["Was brennt", "Dauer", "Reichweite"], [
        ["Ölgraben", f"{zahl(f['ditchSeconds'])} s, einmal je Nacht", f"{zahl(f['ditchReach'])} m um den Graben"],
        ["Pfütze eines Ölfasses", f"{zahl(f['puddleSeconds'])} s", f"{zahl(f['puddleRadius'])} m"],
        ["Ein Untoter", f"{zahl(f['seconds'])} s nach der letzten Berührung, {zahl(f['damage'])} Schaden je s", f"springt bis {zahl(f['spread'])} m weit über, {f['chain']}-mal nacheinander"]])
    w, k = b["rage"], b["bonus"]
    out["wut"] = tabelle(["Superkraft", "Wirkung", "Gut gegen"], [
        ["Pfeilhagel", f"{zahl(w['arrows']['seconds'])} s lang {zahl(round(1 / w['arrows']['beat']))} Pfeile je Sekunde, je {zahl(w['arrows']['damage'])} Schaden auf {zahl(w['arrows']['radius'])} m", "viele Schwache"],
        ["Feuerwalze", f"rollt mit {zahl(w['roller']['speed'])} m/s vom Ort die Horde entlang, {zahl(w['roller']['damage'])} Schaden, wer überlebt, brennt weiter", "lange, dichte Pulks"],
        ["Walkürensturm", f"{zahl(round(w['valkyries']['seconds'] / w['valkyries']['beat']))} Walküren stürzen sich auf die Zähesten, je {zahl(w['valkyries']['damage'])} Schaden auf {zahl(w['valkyries']['radius'])} m; Wilma bekommt {zahl(100 * w['valkyries']['heal'])} % ihrer Leben zurück, auch wenn sie gefallen ist", "Kolosse, Katapulte, den König"]])
    out["boni"] = tabelle(["Bonus", "Wirkung"], [
        ["Doppelter Schaden", f"Türme und Wilma machen {zahl(k['doubleSeconds'])} s lang {zahl(k['doubleFactor'])}-mal so viel Schaden"],
        ["Frost für alle", f"alle Untoten gehen {zahl(k['frostSeconds'])} s lang um {zahl(round(100 * k['frostSlow']))} % langsamer"],
        ["Goldbeutel", f"+{zahl(k['gold'])} Gold"]])
    h = b["hero"]
    out["held"] = tabelle(["Leben", "Schaden", "Schlag alle", "Tempo", "Erholung am Tag", "Bewacht"], [
        [zahl(h["health"]), zahl(h["damage"]), f"{zahl(h['interval'])} s", f"{zahl(h['speed'])} m/s", f"{zahl(h['restPerSecond'])} Leben je s", f"{zahl(h['guard'])} m Umkreis"]])
    g, a = b["growth"], b["gear"]
    p = lambda werte, plus="+": plus + " / ".join(zahl(round(100 * x, 1)) for x in werte) + " %"
    punkte = lambda werte: "+" + " / ".join(zahl(x) for x in werte)
    stufen = g["levels"]
    out["held-stufen"] = tabelle(["Stufe", "Erfahrung insgesamt"], [[f"{i + 2} bis {min(i + 6, len(stufen) + 1)}", " / ".join(zahl(x) for x in stufen[i:i + 5])] for i in range(0, len(stufen), 5)])
    k, s, h2, n, sud, hinterhalt = (g[i] for i in ("blade", "storm", "guard", "scout", "brew", "ambush"))
    out["held-koennen"] = tabelle(["Weg", "Dauerhaft, Rang 1 bis 5", "Fähigkeiten (Rang 1, Rang 3)", "Meisterschaft (Rang 5)"], [
        ["**Klinge**", p(k["damage"]) + " Schaden", "Rundumschlag, Klingensturm", f"Blutdurst: Jeder Treffer heilt {zahl(k['leech'])} Leben"],
        ["**Hüterin**", punkte(h2["health"]) + " Leben, " + p(h2["armour"]) + " Schutz", "Kriegsruf, Runenkreis", f"Walküre: Einmal am Tag steht sie mit {zahl(100 * h2['rise'])} % Leben wieder auf"],
        ["**Sturm** (Alchemistin)", "Hiebe springen auf Nachbarn über: " + p(s["spark"], "") + " Schaden", "Blitzschlag, Donnerwetter", f"Gewitterherz: {zahl(100 * s['quicker'])} % kürzere Wartezeiten"],
        ["**Sud** (Alchemistin)", "Alle Fähigkeiten wirken stärker: " + p(sud["potency"]), "Flammenflasche, Hexennebel", f"Hexenküche: {zahl(sud['flasks'])} Flaschen auf einmal"],
        ["**Spürnase** (Wegelagerin)", p(n["speed"]) + " Tempo, " + p(n["rest"]) + " Erholung, " + p(n["loot"]) + " Beute", "Windschritt, Goldrausch", "Glückspilz: Jeden Tag steckt in einer Kiste auch Ausrüstung"],
        ["**Hinterhalt** (Wegelagerin)", p(hinterhalt["critical"]) + " kritische Treffer", "Aus dem Schatten, Fangnetz", f"Kalte Klinge: Kritische Treffer bringen {zahl(round(100 * hinterhalt['sharper']))} Prozentpunkte mehr"]])
    f = g["abilities"]
    fach, prozent = lambda x: f"{zahl(x)}-facher Schaden", lambda x: f"{zahl(round(100 * x, 1))} %"
    out["held-faehigkeiten"] = tabelle(["Fähigkeit", "Taste", "Weg, Rang", "Wirkung", "Wartezeit"], [[*zeile, f"{zahl(f[i]['wait'])} s"] for i, zeile in (
        ("whirl", ["Rundumschlag", "F", "Klinge 1", f"{fach(f['whirl']['damage'])} an allen im Umkreis von {zahl(f['whirl']['radius'])} m, sie fliegen weg"]),
        ("bladestorm", ["Klingensturm", "X", "Klinge 3", f"{zahl(f['bladestorm']['seconds'])} s lang alle {zahl(f['bladestorm']['beat'])} s {fach(f['bladestorm']['damage'])} ringsum, auch im Laufen"]),
        ("bolt", ["Blitzschlag", "Q", "Sturm 1", f"{fach(f['bolt']['damage'])} an den {zahl(f['bolt']['targets'])} nächsten Untoten, bis {zahl(f['bolt']['reach'])} m weit"]),
        ("thunder", ["Donnerwetter", "J", "Sturm 3", f"{zahl(f['thunder']['seconds'])} s lang schlagen Blitze bis {zahl(f['thunder']['reach'])} m weit ein, je {fach(f['thunder']['damage'])} im Umkreis von {zahl(f['thunder']['radius'])} m"]),
        ("cry", ["Kriegsruf", "G", "Hüterin 1", f"{zahl(f['cry']['seconds'])} s lang schlägt sie {zahl(f['cry']['pace'])}-mal so schnell und nimmt {prozent(f['cry']['armour'])} weniger Schaden"]),
        ("circle", ["Runenkreis", "P", "Hüterin 3", f"heilt Wilma um {prozent(f['circle']['share'])} und flickt Türme und Mauern in der Nähe ebenso"]),
        ("dash", ["Windschritt", "U", "Spürnase 1", f"{zahl(f['dash']['seconds'])} s lang {zahl(f['dash']['pace'])}-mal so schnell, {prozent(f['dash']['armour'])} weniger Schaden"]),
        ("haul", ["Goldrausch", "O", "Spürnase 3", f"{zahl(f['haul']['seconds'])} s lang bringen besiegte Untote {prozent(f['haul']['share'])} mehr Gold"]),
        ("flask", ["Flammenflasche", "U", "Sud 1", f"{fach(f['flask']['damage'])} im Umkreis von {zahl(f['flask']['radius'])} m, bis {zahl(f['flask']['reach'])} m weit; der Boden brennt {zahl(f['flask']['seconds'])} s"]),
        ("mist", ["Hexennebel", "O", "Sud 3", f"{zahl(f['mist']['seconds'])} s lang alle {zahl(f['mist']['beat'])} s {fach(f['mist']['damage'])} im Umkreis von {zahl(f['mist']['radius'])} m, Untote sind dort {prozent(f['mist']['share'])} langsamer"]),
        ("ambush", ["Aus dem Schatten", "Q", "Hinterhalt 1", f"{zahl(f['ambush']['seconds'])} s lang ist jeder Hieb kritisch, sie schlägt {zahl(f['ambush']['pace'])}-mal so schnell"]),
        ("net", ["Fangnetz", "J", "Hinterhalt 3", f"hält Untote im Umkreis von {zahl(f['net']['radius'])} m {zahl(f['net']['seconds'])} s fast fest, {fach(f['net']['damage'])}"]))])
    j = b["journey"]
    ware = lambda w: ", ".join(f"{zahl(w[i])} {n}" for i, n in (("gold", "Gold"), ("wood", "Holz"), ("stone", "Stein"), ("iron", "Eisen")) if w[i])
    out["nachschub"] = tabelle(["Gehaltener Ort", "Schickt jeden Morgen"], [[p["name"], ware(p["supply"])] for p in load("assets/reise.json")["places"] if (ROOT / f"levels/{p['id']}.json").exists()])
    out["zaeher"] = tabelle(["Je gehaltenem Ort", "Je Stufe Wilmas", "Je weiterer Nacht", "Leben eines Ortes", "Geschenk zur Ankunft"], [[f"+{prozent(j['toughPerPlace'])}", f"+{prozent(j['toughPerLevel'])}", f"+{prozent(j['toughPerNight'])}, in manchen Orten ab +{prozent(min(j['toughNights'].values()))}", zahl(j["lives"]), ware(j["arrival"])]])
    werte = (("damage", "Schaden"), ("health", "Leben"), ("armour", "Schutz"), ("speed", "Lauftempo"), ("loot", "Beute"), ("pace", "Schlagtempo"), ("ready", "Kürzere Wartezeit"), ("rest", "Erholung am Tag"), ("leech", "Leben je Treffer"), ("rage", "Wut"))
    punkte = ("health", "leech")
    out["ausruestung"] = tabelle(["Eigenschaft", "Gewöhnlich", "Selten", "Episch", "Einzigartig"], [
        [n, *[("+" + (zahl(x) if k in punkte else zahl(round(100 * x, 1)) + " %")) for x in a[k]]] for k, n in werte])
    # Grundtypen, Einzelstücke und Sets stehen als Tabellen in items.hpp.
    text = (ROOT / "items.hpp").read_text(encoding="utf-8")
    worte = load("texts/de/spiel.json")
    text = re.sub(r'\{"[^"]+", ("unique\.)', r"{\1", text)  # davor steht der Name aus alten Spielständen
    text = re.sub(r'"([\w.-]+)"', lambda m: f'"{worte.get(m[1], m[1])}"', text)
    namen = dict(zip(("Damage", "Health", "Armour", "Speed", "Loot", "Pace", "Ready", "Rest", "Leech", "Rage"),
                     re.findall(r'"([^"]*)"', text[text.index("statNames{"):].split("}")[0])))
    plaetze = dict(zip(("Weapon", "Armour", "Bag", "Shield", "Head", "Hand", "Foot", "Amulet"), re.findall(r'"([^"]*)"', text[text.index("slotNames{"):].split("}")[0])))
    anteile = lambda t: [(namen[k], float(v)) for k, v in re.findall(r"\{(\w+)Stat, (-?[\d.]+)f\}", t)]
    typen = re.findall(r'^    \{"([\w-]+)", "([^"]+)", "([^"]+)", (\w+)Gear, \d, \d, (.*)\}\}?,?', text, re.M)
    nach_id = {i: n for i, n, _, _, _ in typen}
    zeilen = {}
    for _, name, fein, platz, rest in typen:
        gut = ", ".join(n for n, v in anteile(rest) if v > 0)
        schlecht = ", ".join(n for n, v in anteile(rest) if v < 0)
        zeilen.setdefault(plaetze[platz], []).append(f"**{name}** ({gut}" + (f"; weniger {schlecht}" if schlecht else "") + ")")
    out["grundtypen"] = tabelle(["Platz", "Grundtypen"], [[platz, "<br>".join(zeilen[platz])] for platz in ("Waffe", "Zweite Hand", "Kopf", "Brust", "Hände", "Füße", "Amulett", "Tasche")])
    wirkung = [(n, t) for n, t in re.findall(r'\{"([^"]*)", "([^"]*)"\}', text[text.index("powerKindsOfGear{{"):].split("}}};")[0] + "}")]
    wirkung = dict(zip(re.findall(r"\w+Power", text[text.index("enum GearPower"):].split("gearPowers")[0])[1:], wirkung))
    out["einzelstuecke"] = tabelle(["Name", "Art", "Wirkung"], [[f"**{n}**", nach_id[k], f"{wirkung[w][0]}: {wirkung[w][1]}"] for n, k, w in re.findall(r'^    \{"([^"]+)", "([\w-]+)", (\w+Power), ', text, re.M)])
    ortsnamen = {p["id"]: p["name"] for p in load("assets/reise.json")["places"]}
    schluessel = {n: k for k, n in werte}
    def bonus(paar):
        name, anteil = paar
        wert = a[schluessel[name]][2] * anteil
        return f"+{zahl(round(wert, 1)) if schluessel[name] in punkte else zahl(round(100 * wert)) + ' %'} {name}"
    sets = re.findall(r'^    \{"(\w+)", "([^"]+)", \{[^}]*\}, \{([^}]*)\}, (\{\w+Stat, [\d.]+f\}), (\{\w+Stat, [\d.]+f\}), (\w+Power)', text, re.M)
    out["sets"] = tabelle(["Ort", "Set", "Teile", "Zwei Teile", "Alle vier"], [[ortsnamen[o], f"**{n}**", teile.replace('"', ""), bonus(anteile(z)[0]), f"{bonus(anteile(v)[0])}; {wirkung[w][0]}: {wirkung[w][1]}"] for o, n, teile, z, v, w in sets])
    zahlwort = lambda g, i: f"{g.count(i)} {GEGNER[i]}"
    def orte(namen, liste, chef="Gruftherr"):
        def waechter(p):
            boss = p["guards"][:1] if p["boss"] > 1 else []
            rest = p["guards"][len(boss):]
            text = [f"{chef} ({zahl(b['enemies'][i]['health'] * p['boss'])} Leben)" for i in boss]
            return ", ".join(text + [zahlwort(rest, i) for i in GEGNER if i in rest])
        return tabelle(["Fundort", "Wächter", "Beute", "Skillpunkte"], [[n, waechter(p), material(p), str(p["points"] or "–")] for n, p in zip(namen, liste)])
    out["fundorte"] = orte(("Grab 1", "Grab 2", "Höhle"), b["lairs"])
    out["wege"] = orte(("Kammer 1", "Kammer 2", "ganz hinten"), b["ways"], "Anführer")
    out["gruft"] = orte(("Sarkophag 1", "Sarkophag 2", "Altar"), b["crypt"])
    out["drachenhoehle"] = orte(("Knochenlager 1", "Knochenlager 2", "Hort"), b["cave"], "Drache")
    start = {v["id"]: v["initial"] for v in load("game.json")["variables"]}
    out["vorrat"] = tabelle(["", "Gold", "Holz", "Stein", "Eisen"], [
        ["Zu Beginn", *[str(start[k]) for k in ("gold", "wood", "stone", "iron")]], ["Je Kiste", *[str(b["chest"].get(k, 0)) for k in ("gold", "wood", "stone", "iron")]]])
    g = b["story"]
    out["glocke"] = tabelle(["", "Wirkung"], [
        ["**Glocke**", f"{zahl(g['bellStrokes'])} Schläge im Abstand von {zahl(g['bellBeat'])} Sekunden, je {zahl(g['bellDamage'])} Schaden an allen Untoten im Ort, wo sie zäher sind entsprechend mehr. Wirft leichte Gegner zurück"],
        ["**Gezeichneter Stumpf**", f"{zahl(100 * g['vineSlow'])} % langsamer im Umkreis von {zahl(g['vineRadius'])} m"],
        ["**Moosmann als Freund**", f"hält in den großen Nächten alle {zahl(g['vineEvery'])} Sekunden die Horde {zahl(g['vineSeconds'])} Sekunden lang fest"]])
    e = b["endless"]
    menge = lambda n, i: str(min(e["most"], int((e["first"] + e["perNight"] * (n - 1)) * e["share"][i])))
    out["sturm"] = tabelle(["Schwierigkeit", "Untote in Nacht 1", "Nacht 5", "Nacht 10", "Nacht 20", "Leben der Untoten"], [
        [name, *[menge(n, i) for n in (1, 5, 10, 20)], ("+" + zahl(100 * e["tough"][i]) + " %, " if e["tough"][i] else "") + f"dazu {zahl(100 * e['toughPerNight'])} % je Nacht"] for i, name in enumerate(("Normal", "Schwer", "Albtraum"))])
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
