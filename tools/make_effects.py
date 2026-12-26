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


def steady(name, colour, size, rate, speed, life, *, spread, gravity, drag, grow, box, volume=0, heat=0, streak=0):
    """Brennt durch, bis die Engine ihn löscht (runtime::Fire)."""
    return {"id": name, "kind": "particles", "start": 0, "end": 40, "size": size, "color": list(colour),
            "emitter": {"spawnBox": list(box), "direction": [0, .9, 0], "rate": rate, "speed": speed, "spread": spread, "lifetime": life, "grow": grow, "gravity": gravity,
                        "wind": [.4, 0, .15], "drag": drag, **({"blend": "alpha", "volume": volume, "heat": heat} if volume else {"blend": "additive", "streak": streak})}}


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
    "sound-hit": ("Schall trifft", [
        burst("druck", (1, .84, .45, .5), 2.6, 16, 5.5, .4, gravity=0, drag=3, grow=1.2, spread=1.6),
        burst("funken", GOLD, .40, 34, 6, .5, gravity=-3, drag=1.2, spread=1.7, streak=.03),
        flash((1, .8, .4), 3.5, 1.6, .25)]),
    "hero-bolt": ("Blitz schlägt ein", [
        burst("funken", STORM, .45, 46, 8, .45, gravity=-10, drag=.8, spread=1.5, streak=.03, over=.06),
        flash((.5, .85, 1), 7, 2.4, .25)]),
    "hero-gold": ("Goldrausch", [burst("glanz", GOLD, .55, 70, 5, 1.1, gravity=-6, drag=.6, spread=.9, box=(1.2, .1, 1.2), over=.3)]),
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
