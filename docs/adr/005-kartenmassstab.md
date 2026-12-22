# ADR-005: Kartenmaßstab

**Status:** Vorgeschlagen
**Datum:** 2026-12-22

## Kontext

`worldSize` 800 staucht den quadratischen Ausschnitt der Adorf-Höhenkarte (ca. 2,9 km) auf
800 Einheiten, also etwa 1 : 3,6. Die Engine modelliert Gebäude, Straßen und Bäume in 1 Einheit = 1 m.
Seit dem 22.12.2026 sind echte OSM-Daten von Adorf eingebunden. Dadurch stehen Häuser in echter
Größe zu dicht, und die geraden Strecken zwischen einigen Wegpunkten führen durch Häuser.

## Vorschlag

Maßstab 1 : 1: Spielgebiet von ca. 800 m um die Ortsmitte ausschneiden und dafür Höhen- und
OSM-Daten neu holen.

## Alternativen

- `worldSize` 0: ganzer Ausschnitt in echten Metern, sehr große Karte, lange Wege.
- Stauchung beibehalten: Gebäude passen nicht zum Gelände.

## Konsequenzen

Positionen im Level müssen danach neu gesetzt werden.
