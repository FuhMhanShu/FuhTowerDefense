#!/usr/bin/env python3
"""Baut das Level @NAME@: Gelände, Häuser und Platzierungen.

Aufruf im Projektordner: python3 tools/make_@DATEI@.py

Angelegt von tools/new_place.py als Startpunkt: ein Dorf auf einer Kuppe, von Anfang an spielbar. Das Gelände ist erfunden, keine Vermessungsdaten.
Vorbilder für eigene Bauwerke sind make_osterburg.py und make_elsterberg.py. Was in jedem Level stehen muss, prüft tests/check_project.py.
x zeigt nach Osten, z nach Süden, 1 Einheit = 1 m, die Kartenmitte ist (0, 0).
"""
import numpy as np

from level_kit import Objects, box, houses, river, road, smooth, to_line, write_level, write_map

NAME, SEED = "@ID@", @SAAT@
SOURCE = "Gelände und Ortsplan von @NAME@: frei nachgebaut für FuhTowerDefense, keine Vermessungsdaten"
TOP = 16.0  # Höhe der Kuppe

# Weg der Horde mit Höhen: vom Dorfrand die Auffahrt hinauf, dann durch beide Reihen Mauern.
ROUTE = [(-112, 74, 5.0), (-98, 50, 8.0), (-82, 24, 12.0), (-70, 2, 15.4), (-52, 0, TOP), (-36, 0, TOP), (62, 0, TOP)]
BROOK = [(-330, 196), (-210, 186), (-90, 196), (40, 184), (170, 192), (330, 180)]
STREETS = [[(-300, 96), (-200, 90), (-112, 74)], [(-112, 74), (-60, 100), (20, 108), (120, 104), (300, 112)],
           [(-200, 90), (-196, 150)], [(-60, 100), (-56, 156)], [(60, 107), (64, 152)], [(180, 106), (184, 156)]]
CHURCH = (112, 136)


def terrain(x, z):
    x, z = np.asarray(x, dtype=float), np.asarray(z, dtype=float)
    brook, _ = to_line(x, z, BROOK)
    ground = 1.5 + 4 * smooth((brook - 8) / 90) + 20 * smooth((-z - 110) / 180) + 12 * smooth((z - 214) / 80)
    ground = ground + .7 * np.sin(x / 33) * np.sin(z / 29)
    # Die Kuppe: oben eben, die Hänge zu steil für die Horde. So führt nur die Auffahrt hinauf.
    away = np.hypot(np.maximum(np.maximum(-54 - x, x - 92), 0), np.maximum(np.abs(z) - 24, 0))
    ground = ground + (TOP - ground) * smooth(1 - away / 22)
    path, height = to_line(x, z, ROUTE)
    blend = smooth(1 - (path - 5) / 12)
    return ground * (1 - blend) + height * blend


def make_map():
    buildings = houses(terrain, STREETS, [], (BROOK,), ROUTE[1:], CHURCH, SEED)
    roads = [road([p[:2] for p in ROUTE])] + [road(s) for s in STREETS]
    landuse = [{"kind": "meadow", "rings": box(-298, -298, 298, 298)}, {"kind": "built", "rings": box(-298, 80, 298, 160)},
               {"kind": "forest", "rings": box(-298, -298, 298, -170)}, {"kind": "forest", "rings": box(-298, 236, 298, 298)}]
    return write_map(NAME, SOURCE, terrain, [river("Bach", BROOK, 5.0)], roads, buildings, landuse)


def make_level(low):
    objects = Objects(terrain, low)
    place = objects.place
    place("spawn", "spawn_point", 0, -4)
    place("zombie-spawn", "spawn_point", -98, 50)
    for i, (x, z) in enumerate([(-82, 24), (-66, 0), (-35, -7), (15, 5)], 1):
        place(f"waypoint-{i}", "waypoint", x, z)
    place("held", "waypoint", 50, -10, 90)  # hier steht Wilma am Anfang
    for name, x, z, turn in (("lair-1", -34, 70, 0), ("lair-2", 70, 66, 0), ("lair-3", -66, 56, -60), ("lair-rock", -68.9, 57.7, -60)):
        place(name, "waypoint", x, z, turn)  # zwei Gräber und eine Höhle, der Fels steht dahinter
    place("kamera", "waypoint", 8, 2, -50)
    place("base", "base", 64, 0)
    place("burg", "waypoint", 64, 0)  # kleine Burg an der Basis (models.hpp); eigene Bauwerke ersetzen sie
    for i, (x, z) in enumerate([(-58, -9), (-14, 6), (33, 8), (0, -10), (46, -7)], 1):
        place(f"tower-slot-{i}", "tower_slot", x, z)
    place("boulder-1", "waypoint", -70, 6, 160)  # rollt die Auffahrt hinunter
    place("boulder-2", "waypoint", 17, 1.5, 90)
    for i, (x, z) in enumerate([(-80, 20), (-76, 13), (-50, -3), (-45.5, -2.3)], 1):
        place(f"barrel-{i}", "waypoint", x, z)
    place("beam-1", "waypoint", -40, -3.4, 0)  # Balkenfallen: Ruhelage weg vom Weg
    place("beam-2", "waypoint", 40, 3.4, 180)
    for i, (x, z) in enumerate([(-16, -13), (40, -14), (74, 14)], 1):
        place(f"chest-{i}", "loot_chest", x, z)
    # Zwei Reihen quer über die Kuppe. Abschnitt 3 und 8 liegen auf dem Weg, dort kommt kein Graben hin.
    for row, x in enumerate((-27, 26)):
        for i in range(5):
            place(f"wall-{row * 5 + i + 1}", "wall_section", x, -14 + 7 * i, 90)
        for i in (0, 1, 3, 4):
            place(f"ditch-{row * 5 + i + 1}", "wall_section", x - 6, -14 + 7 * i, 90)
    place("fackel-1", "waypoint", 58, -6)
    place("fackel-2", "waypoint", 58, 6)
    write_level(NAME, objects, SEED, {"trees": 3000}, ["@NAME@: Halte das Dorf!"], "", "",
                {"weather": "clear", "timeOfDay": 14, "wind": 0.35}, look=(40, -120))


if __name__ == "__main__":
    make_level(make_map())
