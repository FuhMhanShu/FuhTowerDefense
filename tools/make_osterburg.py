#!/usr/bin/env python3
"""Baut das Level Osterburg (Weida): Gelände, Stadt, Flüsse und Platzierungen.

Aufruf im Projektordner: python3 tools/make_osterburg.py

Das Gelände ist frei nachgebaut, keine Vermessungsdaten: ein Bergsporn mit der Burg, darunter Stadt und Fluss.
Später können echte Daten assets/geo/osterburg.* ersetzen, das Level nennt nur die Dateien.
x zeigt nach Osten, z nach Süden, 1 Einheit = 1 m, die Kartenmitte ist (0, 0).
"""
import numpy as np

from level_kit import Objects, box, houses, river, road, smooth, to_line, write_level, write_map

TOP = 27.0            # Burgplateau
SOURCE = "Gelände und Stadtplan der Osterburg: frei nachgebaut für FuhTowerDefense, keine Vermessungsdaten"

# Weg der Horde mit Höhen: Burgauffahrt, dann durch beide Tore zum Bergfried.
ROUTE = [(-92, 98, 8.0), (-83, 73, 11.5), (-74, 50, 16.5), (-66, 24, 22.0), (-61, -2, 25.8), (-48, 0, 26.6), (-36, 0, TOP), (62, 0, TOP)]
WEIDA = [(-330, 232), (-240, 222), (-150, 232), (-60, 226), (40, 214), (130, 220), (220, 206), (330, 212)]
AUMA = [(-330, 292), (-250, 284), (-190, 262), (-158, 233)]
STREETS = [
    [(-300, 128), (-200, 124), (-130, 118), (-92, 98)],
    [(-92, 98), (-60, 122), (0, 134), (70, 130), (150, 134), (300, 122)],
    [(-300, 176), (-160, 172), (-40, 178), (60, 174), (170, 178), (300, 168)],
    [(-160, 121), (-160, 172)], [(-60, 122), (-52, 177)], [(20, 134), (24, 176)], [(110, 131), (112, 176)], [(200, 130), (202, 176)],
    [(-232, 126), (-228, 174)], [(-110, 118), (-106, 175)], [(155, 134), (157, 177)], [(250, 126), (252, 171)],
    [(-160, 146), (-56, 150)], [(111, 154), (201, 153)],
]
BRIDGE = [(-20, 178), (-24, 204), (-26, 236), (-28, 262)]
CHURCH = (66, 152)
SOUTH = [(-28, 262), (-120, 276), (-300, 296)], [(-28, 262), (100, 260), (300, 268)]


def terrain(x, z):
    x, z = np.asarray(x, dtype=float), np.asarray(z, dtype=float)
    river, _ = to_line(x, z, WEIDA)
    valley = 2.5 + 7 * smooth((river - 12) / 150)
    hills = 22 * smooth((-z - 90) / 200) + 16 * smooth((z - 262) / 60)
    hills = hills + 26 * smooth(1 - np.hypot(x - 280, z + 280) / 120)  # Waldkuppe in der Ecke; Bodenfarben richten sich nach dem höchsten Punkt
    ground = valley + hills + .8 * np.sin(x / 31) * np.sin(z / 27)
    # Der Sporn: im Osten breit mit der Burg, nach Westen ein schmaler Rücken.
    castle = np.maximum(np.maximum(-46 - x, x - 94), np.abs(z) - 35)
    castle = np.where(castle > 0, np.hypot(np.maximum(np.maximum(-46 - x, x - 94), 0), np.maximum(np.abs(z) - 35, 0)), castle)
    ground = np.maximum(ground, ground + (TOP - ground) * smooth(1 - castle / 48))
    ridge, _ = to_line(x, z, [(-60, -8), (-140, -40), (-260, -95)])
    ground = np.maximum(ground, ground + (24.5 - ground) * smooth(1 - ridge / 62))
    ground = np.where(castle <= 0, TOP, ground)
    path, height = to_line(x, z, ROUTE)
    blend = smooth(1 - (path - 6) / 15)
    return ground * (1 - blend) + height * blend


def make_map():
    south = list(SOUTH)
    buildings = houses(terrain, STREETS + south, [BRIDGE], (WEIDA, AUMA), ROUTE[1:], CHURCH, 1163)  # Saat: Baubeginn der Burg
    roads = ([road([p[:2] for p in ROUTE])] + [road(s) for s in STREETS] +
             [road(BRIDGE[:2]), road(BRIDGE[1:3], bridge=True), road(BRIDGE[2:])] + [road(s) for s in south] +
             [road([(-61, -2), (-140, -42), (-292, -108)], "track", 3.5)])
    landuse = [{"kind": "meadow", "rings": box(-298, 184, 298, 296)}, {"kind": "built", "rings": box(-298, 104, 298, 190)},
               {"kind": "meadow", "rings": box(-298, -298, 298, -60)}, {"kind": "meadow", "rings": box(104, -72, 298, 100)},
               {"kind": "forest", "rings": box(-298, -298, -190, -120)}, {"kind": "forest", "rings": box(-60, -298, 40, -238)},
               {"kind": "forest", "rings": box(210, -298, 298, -190)}, {"kind": "forest", "rings": box(236, -60, 298, 60)},
               {"kind": "forest", "rings": box(-298, -72, -150, 80)}, {"kind": "built", "rings": box(-58, -34, 97, 82)}]
    return write_map("osterburg", SOURCE, terrain, [river("Auma", AUMA, 7.0), river("Weida", WEIDA, 13.0)], roads, buildings, landuse)


def make_level(low):
    objects = Objects(terrain, low)
    place = objects.place
    place("spawn", "spawn_point", 0, -4)
    place("zombie-spawn", "spawn_point", -83, 73)
    for i, (x, z) in enumerate([(-74, 50), (-61, -2), (-35, -7), (15, 5)], 1):
        place(f"waypoint-{i}", "waypoint", x, z)
    place("held", "waypoint", 50, -12, 90)  # hier steht der Held am Anfang
    for name, x, z, turn in (("lair-1", -30, 60, -48), ("lair-2", 60, 30, 13), ("lair-3", -90, 70, -60), ("lair-rock", -92.9, 71.7, -60)):
        place(name, "waypoint", x, z, turn)  # zwei Gräber und eine Höhle, der Fels steht dahinter
    place("kamera", "waypoint", 8, 2, -50)  # Startansicht: über den Hof, rechts der Bergfried
    place("base", "base", 64, 0)
    for i, (x, z) in enumerate([(-68, -10), (-14, 6), (33, 8), (0, -10), (46, -7)], 1):
        place(f"tower-slot-{i}", "tower_slot", x, z)
    # Rollsteine: der erste die Auffahrt hinunter, der zweite zum inneren Tor hinaus.
    place("boulder-1", "waypoint", -61.5, 6, 160)
    place("boulder-2", "waypoint", 17, 1.5, 90)
    for i, (x, z) in enumerate([(-65.4, 20), (-64.6, 15.5), (-50, -3), (-45.5, -2.3)], 1):
        place(f"barrel-{i}", "waypoint", x, z)
    place("beam-1", "waypoint", -40, -3.4, 0)  # Balkenfallen: Ruhelage weg vom Weg
    place("beam-2", "waypoint", 40, 3.4, 180)
    for i, (x, z) in enumerate([(-16, -13), (40, -14), (-88, -18)], 1):
        place(f"chest-{i}", "loot_chest", x, z)
    # Zwei Reihen quer über den Sporn: vor der Vorburg und vor der Kernburg, dazwischen je ein Tor.
    for row, x in enumerate((-27, 26)):
        for i in range(5):
            place(f"wall-{row * 5 + i + 1}", "wall_section", x, -14 + 7 * i, 90)
        for i in (0, 1, 3, 4):
            place(f"ditch-{row * 5 + i + 1}", "wall_section", x - 6, -14 + 7 * i, 90)
    place("lichtung-2", "waypoint", -46, 31)
    place("lichtung", "waypoint", -32, 40)  # um Platzierungen wächst kein Baum: freie Sicht für die Startkamera
    # Die Burg: Ringmauer (Außenseite -Z, gedreht), Mauertürme, Schlösser, Bergfried.
    ring = [(-18, -19.4, 0), (-4, -19.4, 0), (10, -19.4, 0), (24, -19.4, 0), (74, -19.4, 0),
            (-18, 19.4, 180), (-4, 19.4, 180), (10, 19.4, 180), (24, 19.4, 180), (60, 19.4, 180), (74, 19.4, 180),
            (81.6, -13, -90), (81.6, 0, -90), (81.6, 13, -90)]
    for i, (x, z, turn) in enumerate(ring, 1):
        place(f"ringmauer-{i}", "castle_wall", x, z, turn)
    for i, (x, z) in enumerate([(-27, -20), (-27, 20), (26, -20), (26, 20), (81.6, -19.4), (81.6, 19.4)], 1):
        place(f"mauerturm-{i}", "castle_tower", x, z)
    place("altes-schloss", "castle_old_palace", 49, -24.6)
    place("neues-schloss", "castle_new_palace", 42, 24.2, 180)
    place("bergfried", "castle_keep", 70, 0)
    place("fackel-1", "waypoint", 60, -6)
    place("fackel-2", "waypoint", 60, 6)

    write_level("osterburg", objects, 1163, {"trees": 3300},
                ["Osterburg, Weida: Halte den Bergfried!", "Gelände und Stadt: frei nachgebaut, keine Kartendaten"],
                "Der Bergfried ist gefallen! Die Zombies haben die Osterburg.", "Drei Nächte überstanden. Die Osterburg hält stand!",
                {"weather": "clear", "timeOfDay": 14, "wind": 0.35}, look=(40, -120))


if __name__ == "__main__":
    make_level(make_map())
