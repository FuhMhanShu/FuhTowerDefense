# Level Syrau

![Der Hohlweg von Syrau](../images/syrau.jpg)

Starten: `build/fuh_tower_defense . --level syrau`, die Höhle direkt: `--level drachenhoehle`. Auf der [Reise](../handbuch/reise.md) ruft der Ort, sobald Adorf
gehalten ist. In der [Story](story.md) ist es Kapitel 2a von Akt I, der Teil der Glocke ist das Erz.

## Idee

Die Horde kommt durch einen Hohlweg zwischen zwei Kalkrippen. Sie ist damit gut zu treffen, aber der Weg fällt nach Osten ab: Rollsteine laufen bergauf
kürzer, und hinter der zweiten Reihe ist es nicht mehr weit bis zur Burg. Darunter liegt die [Drachenhöhle](dungeons.md#drachenhöhle-syrau).

## Was echt ist und was nicht

- **Echt:** Straßen, ältere Häuser, die Kirche und das Gelände aus [OpenStreetMap und offenen Höhendaten](../../CREDITS.md), Stand 27.12.2026. Es gibt hier eine
  Straße „An der Hohle“. Die Drachenhöhle wurde 1928 entdeckt.
- **Erfunden:** die Kalkrippen und der Fahrweg auf der Wiese nördlich der Kirche, das Fachwerk, Höfe, Gräber und alle Figuren. Der Eingang zur Höhle liegt in
  Wirklichkeit weiter südlich im Dorf. Neubauten und Gewerbe sind weggelassen, die heutigen Grundrisse sind trotzdem jünger als 1354.

## Technik

- **Karte:** `tools/crop_geo.py` (Mitte 450 400, 800 × 800 m), danach `tools/make_syrau.py`. Alle Platzierungen passen in 192 × 192 m, so weit reicht die Wegsuche der Engine.
- **Höhle:** `tools/make_drachenhoehle.py`, Seed 2. Fels, See und Kristalle erzeugt die Engine (`cave`, `rugged`, `grandRooms`).
- **Drache:** `dragon.hpp`. Jede Haltung ist ein Satz Zahlen, daraus entstehen Gang, Feuerstoß, Sterben und Schlaf. Werte unter `cave` in [`balance.json`](balance.md).
- **Unterwelten:** Tabelle `cellars` in `journey.hpp`. Eine Zeile mehr, und auch ein anderer Ort hat eine.
