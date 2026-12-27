#!/usr/bin/env python3
"""Schreibt die Partikeleffekte des Spiels nach effects/*.vfx.json und meldet sie in project.json an.

Der Name ist der des Einschlags (`impact`): Die Engine spielt dann Partikel statt des gleichnamigen Modells
(docs/concepts/effekte.md). Feinschliff geht auch im Editor; danach diese Zahlen hier nachziehen.

    python3 tools/make_effects.py
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def burst(name, colour, size, count, speed, life, *, spread=1.4, gravity=-6, drag=1.2, grow=0.0, box=(.2, .1, .2), up=.8, alpha=False, flame=False, streak=0, volume=0, hot=0, start=0.0, over=.10, wind=(0, 0, 0), heat=0):
    """Ein Stoß: `count` Teilchen in den ersten `over` Sekunden, danach fliegen und verlöschen sie. Rauch: alpha=True."""
    window = round(start + over + life * 1.5, 3)
    emitter = {"spawnBox": list(box), "direction": [0, up, 0], "rate": min(1000, round(count / over)), "speed": speed, "spread": spread, "lifetime": life, "grow": grow,
               "gravity": gravity, "wind": list(wind), "drag": drag, "blend": "alpha" if alpha else "additive"}
    if flame: emitter["flame"] = True
    if heat: emitter["temperature"] = heat
    if streak: emitter["streak"] = streak
    if volume: emitter["volume"] = volume  # kleine, beleuchtete Wolken statt flacher Scheiben
    if hot: emitter["heat"] = hot  # glüht zu Beginn und kühlt zu Rauch ab
    edge = over / (window - start)
    return {"id": name, "kind": "particles", "start": start, "end": window, "size": size, "color": list(colour), "emitter": emitter,
            "emissionCurve": [[0, 1], [round(edge, 4), 1], [round(min(1, edge + .002), 4), 0], [1, 0]]}


def steady(name, colour, size, rate, speed, life, *, spread, gravity, drag, grow, box, volume=0, heat=0, streak=0, wind=(.4, 0, .15), seconds=40):
    """Läuft durch, bis die Engine ihn löscht (runtime::Fire, runtime::LastingEffect)."""
    return {"id": name, "kind": "particles", "start": 0, "end": seconds, "size": size, "color": list(colour),
            "emitter": {"spawnBox": list(box), "direction": [0, .9, 0], "rate": rate, "speed": speed, "spread": spread, "lifetime": life, "grow": grow, "gravity": gravity,
                        "wind": list(wind), "drag": drag, **({"blend": "alpha", "volume": volume, "heat": heat} if volume else {"blend": "additive", "streak": streak})}}


def flash(colour, intensity, size, seconds=.35):
    return {"id": "licht", "kind": "light", "start": 0, "end": seconds, "intensity": intensity, "size": size, "color": [*colour, 1],
            "intensityCurve": [[0, 1], [.3, .7], [1, 0]]}


FIRE, EMBER, SMOKE, DUST, GREEN, ICE, VIOLET, STORM, GOLD = ((1, .55, .16, .55), (1, .5, .12, .9), (.20, .18, .17, .34), (.52, .44, .34, .30), (.42, .85, .16, .45), (.55, .85, 1, .5),
                                                             (.72, .32, 1, .5), (.45, .9, 1, .8), (1, .76, .2, .9))
EFFECTS = {
    "barrel-blast": ("Ölfass explodiert", [
        burst("feuerball", (.40, .36, .34, .97), 13, 30, 8.5, 1.4, gravity=2.2, drag=3.0, grow=1.0, alpha=True, volume=7, hot=1.15, spread=1.2, box=(.7, .4, .7), over=.12),
        burst("rauch", (.46, .43, .42, .8), 14, 14, 3.6, 2.4, gravity=1.8, drag=1.4, grow=1.1, alpha=True, volume=4.5, spread=.9, box=(1.0, .5, 1.0), start=.18, over=.3, wind=(.5, 0, .2)),
        burst("glut", EMBER, .5, 90, 13, 1.0, gravity=-11, drag=.7, spread=1.5, streak=.035),
        flash((1, .52, .16), 7, 3.2, .5)]),
    "catapult-hit": ("Stein schlägt ein", [
        burst("staub", (.60, .52, .42, .85), 9.0, 14, 5.2, 1.1, gravity=.2, drag=2.8, grow=1.0, alpha=True, volume=4.5, box=(.7, .1, .7), up=.5),
        burst("brocken", (.42, .36, .30, .95), .42, 36, 7, .8, gravity=-15, drag=.2, alpha=True, spread=1.1)]),
    "stone-hit": ("Wurfstein zerspringt", [
        burst("staub", (.58, .52, .44, .8), 5.0, 9, 3.4, .8, gravity=.2, drag=2.8, grow=.8, alpha=True, volume=4.5, box=(.3, .1, .3), up=.5),
        burst("splitter", (.50, .48, .46, .95), .30, 18, 5, .55, gravity=-14, drag=.2, alpha=True, spread=1.1)]),
    "plague-hit": ("Seuchenträger platzt", [
        burst("wolke", (.42, .66, .16, .85), 11.0, 16, 4.2, 1.5, gravity=.6, drag=2.2, grow=.9, alpha=True, volume=4.5, box=(.5, .4, .5)),
        burst("spritzer", GREEN, .55, 60, 7, .7, gravity=-12, drag=.4, spread=1.3, streak=.02)]),
    "magic-hit": ("Magie entlädt sich", [
        burst("kern", VIOLET, 2.4, 26, 3.2, .45, gravity=0, drag=3, grow=1.0, spread=1.6),
        burst("funken", (.85, .55, 1, .9), .42, 60, 7.5, .6, gravity=-3, drag=1.4, spread=1.7, streak=.03),
        flash((.7, .35, 1), 5, 2.0)]),
    "frost-hit": ("Frost zersplittert", [
        burst("nebel", (.74, .90, 1, .75), 8.0, 11, 3.0, .9, gravity=-.2, drag=2.6, grow=.8, alpha=True, volume=3.5, box=(.6, .1, .6), up=.4),
        burst("splitter", ICE, .36, 44, 6, .6, gravity=-9, drag=.6, spread=1.4, streak=.015)]),
    "flames": ("Ein Untoter brennt", [
        burst("flamme", (1, .27, .035, .55), .75, 16, 2.8, .5, gravity=3.5, drag=.8, spread=.25, box=(.26, .5, .26), streak=.2, over=.45)]),
    "oil-fire": ("Brennendes Öl", [
        steady("qualm", (.34, .30, .29, .75), 3.6, 5, 2.6, 1.5, spread=.3, gravity=2.0, drag=.8, grow=1.0, box=(1.4, .3, 1.0), volume=4, heat=1.0),
        steady("flammen", (1, .27, .035, .50), .7, 26, 4.4, .75, spread=.35, gravity=4.0, drag=.8, grow=0, box=(1.6, .1, 1.5), streak=.22)]),
    "riss": ("Der Riss steht offen", [
        steady("nebel", (.30, .20, .42, .62), 4.2, 5, .9, 3.2, spread=.7, gravity=.05, drag=.6, grow=.9, box=(1.7, .25, 1.1), volume=3, wind=(0, 0, 0), seconds=600),
        steady("giftschein", (.36, 1, .16, .16), 1.5, 9, .5, 1.6, spread=.5, gravity=.5, drag=.8, grow=.5, box=(1.2, 3.4, .3), wind=(0, 0, 0), seconds=600),
        steady("funken", (.55, 1, .25, .95), .30, 110, 1.5, 1.9, spread=1.5, gravity=1.4, drag=.5, grow=0, box=(1.5, 3.8, .35), streak=.05, wind=(0, 0, 0), seconds=600)]),
    "gruft-schein": ("Schein aus dem Eingang der Gruft", [
        steady("nebel", (.24, .42, .20, .55), 3.4, 5, .7, 3.4, spread=.8, gravity=-.02, drag=.6, grow=.9, box=(1.3, .2, 1.6), volume=3, wind=(0, 0, 0), seconds=600),
        steady("saeule", (.30, 1, .20, .16), 2.8, 13, 8.5, 5.0, spread=.05, gravity=.2, drag=.10, grow=.30, box=(.8, .5, .8), wind=(0, 0, 0), seconds=600), # steigt über die Dächer, damit man den Ort von weitem findet
        steady("funken", (.55, 1, .30, .95), .26, 34, 2.6, 3.0, spread=.30, gravity=.5, drag=.2, grow=0, box=(1.6, .6, 1.4), streak=.06, wind=(.1, 0, .05), seconds=600)]),
    "hoehlen-schein": ("Glut und Rauch aus dem Eingang der Drachenhöhle", [
        steady("nebel", (.30, .24, .22, .60), 3.4, 5, .7, 3.4, spread=.8, gravity=-.02, drag=.6, grow=.9, box=(1.3, .2, 1.6), volume=3, wind=(0, 0, 0), seconds=600),
        steady("saeule", (1, .38, .08, .15), 2.8, 13, 8.5, 5.0, spread=.05, gravity=.2, drag=.10, grow=.30, box=(.8, .5, .8), wind=(0, 0, 0), seconds=600), # steigt über die Dächer, damit man den Ort von weitem findet
        steady("funken", (1, .60, .16, .95), .26, 34, 2.6, 3.0, spread=.30, gravity=.5, drag=.2, grow=0, box=(1.6, .6, 1.4), streak=.06, wind=(.1, 0, .05), seconds=600)]),
    "riss-wirbel": ("Wirbel um den Riss, grün", [
        steady("spur", (.45, 1, .22, .9), .55, 90, .3, 1.2, spread=.8, gravity=.1, drag=1.2, grow=0, box=(.05, .05, .05), wind=(0, 0, 0), seconds=600)]),
    "riss-wirbel-violett": ("Wirbel um den Riss, violett", [
        steady("spur", (.70, .25, 1, .9), .60, 90, .3, 1.3, spread=.8, gravity=.1, drag=1.2, grow=0, box=(.05, .05, .05), wind=(0, 0, 0), seconds=600)]),
    "riss-auf": ("Der Riss bricht auf", [
        burst("wolke", (.36, .24, .50, .85), 9, 18, 5.5, 1.8, gravity=.2, drag=2.4, grow=.9, alpha=True, volume=4, box=(1.0, 2.6, .5), spread=1.4),
        burst("blitze", (.60, 1, .30, 1), .42, 110, 13, .9, gravity=-5, drag=.9, spread=1.8, streak=.05, box=(.4, 2.5, .3), over=.15),
        flash((.5, 1, .3), 9, 4.0, .7)]),
    "plopp": ("Ein Untoter platzt wie ein Luftballon", [
        burst("woelkchen", (.93, .92, .84, .8), 2.6, 9, 2.6, .6, gravity=.4, drag=2.6, grow=.9, alpha=True, volume=4, box=(.3, .3, .3), spread=1.6),
        burst("konfetti", (1, .85, .35, .9), .20, 26, 5, .8, gravity=-7, drag=1.0, spread=1.7)]),
    "sternchen": ("Nur noch ein Stern am Himmel", [
        burst("stern", (1, .92, .55, .95), .34, 30, 4.5, .7, gravity=-1.5, drag=1.6, spread=1.9, streak=.04),
        flash((1, .9, .5), 3, 1.6, .25)]),
    "erdpuff": ("Die Erde schließt sich", [
        burst("staub", (.45, .36, .26, .75), 2.4, 8, 1.8, .7, gravity=.2, drag=2.4, grow=.8, alpha=True, volume=4, box=(.5, .1, .5), up=.7)]),
    "sound-hit": ("Schall trifft", [
        burst("druck", (1, .84, .45, .5), 2.6, 16, 5.5, .4, gravity=0, drag=3, grow=1.2, spread=1.6),
        burst("funken", GOLD, .40, 34, 6, .5, gravity=-3, drag=1.2, spread=1.7, streak=.03),
        flash((1, .8, .4), 3.5, 1.6, .25)]),
    "hero-bolt": ("Blitz schlägt ein", [
        burst("funken", STORM, .45, 46, 8, .45, gravity=-10, drag=.8, spread=1.5, streak=.03, over=.06),
        flash((.5, .85, 1), 7, 2.4, .25)]),
    "hero-gold": ("Goldrausch", [burst("glanz", GOLD, .55, 70, 5, 1.1, gravity=-6, drag=.6, spread=.9, box=(1.2, .1, 1.2), over=.3)]),
    "hail-hit": ("Glühender Pfeil schlägt ein", [
        burst("funken", (1, .62, .18, .95), .38, 16, 6, .4, gravity=-9, drag=1.0, spread=1.4, streak=.03, over=.05)]),
    "fire-hit": ("Feuerkugel zerplatzt", [
        burst("feuer", (.42, .36, .32, .95), 10, 14, 7, 1.0, gravity=3, drag=2.6, grow=1.0, alpha=True, volume=6, hot=1.15, box=(.8, .3, .8)),
        burst("glut", EMBER, .45, 54, 10, .9, gravity=-9, drag=.8, spread=1.5, streak=.035),
        flash((1, .52, .16), 5, 2.6, .4)]),
    "roller-hit": ("Feuerwalze rollt darüber", [
        burst("feuer", (.42, .36, .32, .95), 8, 9, 6, .9, gravity=3, drag=2.4, grow=1.0, alpha=True, volume=5, hot=1.15, box=(.7, .2, .7)),
        burst("glut", EMBER, .42, 34, 9, .8, gravity=-7, drag=.8, spread=1.4, streak=.035)]),
    "roller-fire": ("Spur der Feuerwalze", [
        steady("qualm", (.34, .30, .29, .7), 3.0, 4, 2.8, 1.1, spread=.3, gravity=2.0, drag=.8, grow=1.0, box=(1.0, .3, 1.0), volume=4, heat=1.0),
        steady("flammen", (1, .27, .035, .50), .75, 30, 5.0, .7, spread=.35, gravity=4.5, drag=.8, grow=0, box=(1.4, .1, 1.4), streak=.22)]),
    "valkyrie-hit": ("Walküre schlägt zu", [
        burst("licht", (.35, .65, 1, .16), 2.2, 16, 7, .4, gravity=0, drag=3, grow=1.0, spread=1.7),
        burst("federn", (.70, .86, 1, .85), .34, 44, 5, 1.1, gravity=-1.5, drag=1.8, spread=1.7, over=.08),
        flash((.6, .88, 1), 7, 3.0, .35)]),
    "bonus-glanz": ("Bonus aufgehoben", [
        burst("glanz", (1, .94, .62, .95), .42, 60, 6, .8, gravity=-2, drag=1.4, spread=1.7, streak=.04, box=(.4, .6, .4)),
        flash((1, .9, .5), 5, 2.2, .3)]),
    "hero-wind": ("Windschritt", [burst("luft", (.80, .92, 1, .22), 2.2, 30, 4, .6, gravity=.4, drag=1.8, grow=.8, alpha=True, box=(.7, .3, .7), spread=1.3)]),
}


def main():
    (ROOT / "effects").mkdir(exist_ok=True)
    project = json.loads((ROOT / "project.json").read_text(encoding="utf-8"))
    project["assets"] = [a for a in project["assets"] if not a["path"].endswith(".vfx.json")]
    for name, (title, layers) in EFFECTS.items():
        layers = [layer | {"id": f"{k + 1}-{layer['id']}"} for k, layer in enumerate(layers)]
        effect = {"formatVersion": 1, "name": title, "duration": max(layer["end"] for layer in layers), "layers": layers}
        (ROOT / f"effects/{name}.vfx.json").write_text(json.dumps(effect, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        project["assets"].append({"id": name, "path": f"effects/{name}.vfx.json"})
    (ROOT / "project.json").write_text(json.dumps(project, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(len(EFFECTS), "Effekte,", sum(len(e[1]) for e in EFFECTS.values()), "Schichten")


if __name__ == "__main__":
    main()
