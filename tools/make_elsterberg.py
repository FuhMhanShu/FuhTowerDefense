#!/usr/bin/env python3
"""Baut das Level Burgruine Elsterberg: Burgberg im Bogen der Weißen Elster, Stadt im Süden, Platzierungen.

Aufruf im Projektordner: python3 tools/make_elsterberg.py

Belegt sind Lage im Flussbogen, Größe (rund 1,5 ha), fünf Rundtürme, Palas, Kapelle, Brunnen und Graben.
Gelände, Grundriss und Straßen sind frei nachgebaut, keine Vermessungsdaten.
"""
import numpy as np

from level_kit import Objects, box, houses, river, road, smooth, to_line, write_level, write_map

TOP = 27.0  # Burgplateau
SOURCE = "Gelände und Stadtplan der Burgruine Elsterberg: frei nachgebaut für FuhTowerDefense, keine Vermessungsdaten"

# Weg der Horde mit Höhen: vom Markt den Schlossberg hinauf, durch das Tor, im Vorhof nach Westen zum Palas.
ROUTE = [(62, 104, 13.0), (38, 78, 18.0), (0, 62, 24.0), (0, 48, 26.6), (0, 40, TOP), (0, -10, TOP), (-14, -18, TOP), (-58, -18, TOP)]
ELSTER = [(-330, 96), (-250, 60), (-190, 22), (-150, -42), (-112, -104), (-30, -134), (58, -124), (108, -66), (130, 6), (196, 44), (330, 30)]
STREETS = [
    [(62, 104), (62, 150), (62, 204), (62, 254)],
    [(-190, 152), (-120, 148), (-60, 146), (0, 148), (62, 150), (120, 148), (180, 146), (290, 150)],
    [(-220, 206), (-122, 202), (-60, 200), (0, 202), (62, 204), (122, 202), (180, 200), (290, 210)],
    [(-190, 250), (62, 254), (182, 255), (285, 258)],
    [(-120, 148), (-122, 202)], [(-60, 146), (-60, 200), (-62, 252)], [(0, 148), (0, 202)], [(120, 148), (122, 202)],
    [(180, 146), (180, 200), (182, 255)], [(232, 148), (234, 206)], [(-172, 151), (-174, 204)],
]
CHURCH = (30, 176)
BRIDGE = [(62, 104), (118, 92), (152, 62), (164, 4), (232, -22)]


def terrain(x, z):
    x, z = np.asarray(x, dtype=float), np.asarray(z, dtype=float)
    water, _ = to_line(x, z, ELSTER)
    ground = 3 + 8 * smooth((water - 14) / 120) + 5 * smooth((z - 60) / 140) + .8 * np.sin(x / 29) * np.sin(z / 33)
    # Jenseits des Flusses steigen die Hänge an.
    beyond = np.maximum(np.maximum(-z - 168, -x - 222), np.where(z < 30, x - 215, -1))
    ground = ground + 24 * smooth(beyond / 150)
    ground = ground + 26 * smooth(1 - np.hypot(x - 270, z + 280) / 120)  # Waldkuppe in der Ecke; Bodenfarben richten sich nach dem höchsten Punkt
    inside = lambda x0, z0, x1, z1: np.hypot(np.maximum(np.maximum(x0 - x, x - x1), 0), np.maximum(np.maximum(z0 - z, z - z1), 0))
    hill = np.minimum(inside(-27, -46, 28, 44), inside(-81, -46, 28, 10))
    ground = np.maximum(ground, ground + (TOP - ground) * smooth(1 - hill / 44))
    ground = np.where(hill <= 0, TOP, ground)
    path, height = to_line(x, z, ROUTE)
    blend = smooth(1 - (path - 6) / 14)
    return ground * (1 - blend) + height * blend


def make_map():
    buildings = houses(terrain, STREETS, [BRIDGE], (ELSTER,), ROUTE[:3], CHURCH, 1354)  # Saat: Jahr der Zerstörung
    roads = ([road([p[:2] for p in ROUTE])] + [road(s) for s in STREETS] +
             [road(BRIDGE[:3]), road(BRIDGE[2:4], bridge=True), road(BRIDGE[3:])])
    landuse = [{"kind": "built", "rings": box(-240, 118, 298, 298)}, {"kind": "meadow", "rings": box(-298, -298, 298, -140)},
               {"kind": "meadow", "rings": box(-298, -140, -150, 118)}, {"kind": "meadow", "rings": box(140, -140, 298, 60)},
               {"kind": "forest", "rings": box(-298, -298, -230, -170)}, {"kind": "forest", "rings": box(-90, -298, 20, -246)},
               {"kind": "forest", "rings": box(190, -298, 298, -200)}, {"kind": "forest", "rings": box(-298, -40, -248, 40)},
               {"kind": "scrub", "rings": box(-120, -100, 100, -48)}, {"kind": "meadow", "rings": box(-150, 40, -30, 118)},
               {"kind": "built", "rings": box(-84, -48, 60, 100)}]
    return write_map("elsterberg", SOURCE, terrain, [river("Weiße Elster", ELSTER, 16.0)], roads, buildings, landuse)


def make_level(low):
    objects = Objects(terrain, low)
    place = objects.place
    place("spawn", "spawn_point", 6, 6)
    place("zombie-spawn", "spawn_point", 62, 104)
    for i, (x, z) in enumerate([(38, 78), (0, 62), (-7, 50), (8, -14)], 1):
        place(f"waypoint-{i}", "waypoint", x, z)
    place("held", "waypoint", -50, -29, -90)  # hier steht der Held am Anfang
    for name, x, z, turn in (("lair-1", 40, 40, 53), ("lair-2", -60, 40, -8), ("lair-3", 30, -40, 98), ("lair-rock", 33.4, -40.5, 98)):
        place(name, "waypoint", x, z, turn)  # zwei Gräber und eine Höhle, der Fels steht dahinter
    place("kamera", "waypoint", -26, 0, 38)  # Startansicht: vom Tor über beide Höfe zum Palas
    place("lichtung-1", "waypoint", -34, 22)  # um Platzierungen wächst kein Baum: freie Sicht
    place("lichtung-2", "waypoint", 32, 48)
    place("base", "base", -58.3, -18)  # vor dem Tor: Das Ziel muss begehbar sein
    for i, (x, z) in enumerate([(-9, 55), (-8, 8), (10, 26), (-28, -9), (-45, -27)], 1):
        place(f"tower-slot-{i}", "tower_slot", x, z)
    # Rollsteine: der erste den Schlossberg hinunter, der zweite durch das Tor hinaus.
    place("boulder-1", "waypoint", 5, 63.5, 247)
    place("boulder-2", "waypoint", 0, 10, 180)
    for i, (x, z) in enumerate([(22, 70.6), (17.8, 69), (-7, 30), (-5.6, 34.6)], 1):
        place(f"barrel-{i}", "waypoint", x, z)
    place("beam-1", "waypoint", .8, 51.5, 270)
    place("beam-2", "waypoint", -42, -14.6, 180)
    for i, (x, z) in enumerate([(13, 14), (-50, -5), (-32, 64)], 1):
        place(f"chest-{i}", "loot_chest", x, z)
    # Erste Reihe im Süden am Halsgraben, zweite quer durch den Hof vor dem Palas.
    for i in range(5):
        place(f"wall-{i + 1}", "wall_section", -14 + 7 * i, 40, 180)
        place(f"wall-{i + 6}", "wall_section", -20, -31.75 + 7 * i, -90)
        if i != 2:
            place(f"ditch-{i + 1}", "wall_section", -14 + 7 * i, 46, 180)
            place(f"ditch-{i + 6}", "wall_section", -14, -31.75 + 7 * i, -90)
    # Ringmauer: Außenseite -Z, gedreht. Vorhof im Osten, Haupthof im Westen.
    walls = [(18.7, z, -90) for z in (33, 19, 5, -9, -23, -30)] + [(x, -36.4, 0) for x in (12, -2, -16, -30, -44, -58, -65)] + \
            [(-72, z, 90) for z in (-30, -18, -6)] + [(x, .9, 180) for x in (-65, -51, -37, -27)] + [(-18.7, z, 90) for z in (33, 19, 8)]
    for i, (x, z, turn) in enumerate(walls, 1):
        place(f"ruinenmauer-{i}", "ruin_wall", x, z, turn)
    for i, (x, z) in enumerate([(20.6, 41), (-20.6, 41), (-72, -36.4), (-72, .9)], 1):
        place(f"ruinenturm-{i}", "ruin_tower", x, z)
    place("hungerturm", "castle_tower", 18.7, -36.4)
    place("palas", "ruin_palas", -65, -18, 90)
    place("kapelle", "ruin_chapel", 10, -29)
    place("brunnen", "ruin_well", -34, -29)
    place("fackel-1", "waypoint", -55, -25)
    place("fackel-2", "waypoint", -55, -11)
    write_level("elsterberg", objects, 1354, {"trees": 3000, "bushes": 4000, "wind": 5, "windDirection": 200},
                ["Burgruine Elsterberg: Halte den Palas!", "Gelände und Stadt: frei nachgebaut, keine Kartendaten"],
                "Der Palas ist gefallen! Die Zombies haben Elsterberg.", "Drei Nächte überstanden. Elsterberg steht wieder auf!",
                {"weather": "clear", "timeOfDay": 14, "wind": 0.3}, look=(-120, -100))


if __name__ == "__main__":
    make_level(make_map())
