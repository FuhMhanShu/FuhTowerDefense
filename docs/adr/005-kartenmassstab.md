# ADR-005: Kartenmaßstab

**Status:** Angenommen und umgesetzt
**Datum:** 2026-12-22, umgesetzt 2026-12-23

## Kontext

`worldSize` 800 staucht den quadratischen Ausschnitt der Adorf-Höhenkarte (ca. 2,9 km) auf
800 Einheiten, also etwa 1 : 3,6. Die Engine modelliert Gebäude, Straßen und Bäume in 1 Einheit = 1 m.
Seit dem 22.12.2026 sind echte OSM-Daten von Adorf eingebunden. Dadurch stehen Häuser in echter
Größe zu dicht, und die geraden Strecken zwischen einigen Wegpunkten führen durch Häuser.

## Entscheidung

Maßstab 1 : 1: 800 m rund um den Markt. `tools/crop_geo.py` schneidet Höhen und OSM-Daten aus der
großen Karte `adorf` aus und schreibt `adorf-markt`; neue Downloads waren nicht nötig.

## Alternativen

- `worldSize` 0: ganzer Ausschnitt in echten Metern, sehr große Karte, lange Wege.
- Stauchung beibehalten: Gebäude passen nicht zum Gelände.

## Konsequenzen

Alle Positionen sind neu: Die Zombies kommen durch das Freiberger Tor, laufen die Freiberger Straße
hinunter und über den Markt zur Burg an dessen Ostseite (gut 200 m). Die Höhen haben etwa 3 m
Auflösung; genauere Daten von GeoSN können später folgen.
