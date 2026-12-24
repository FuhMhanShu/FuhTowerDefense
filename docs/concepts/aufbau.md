# Mauern, Tore, Gräben: Technik

> Bedienung, Preise und Bilder stehen im [Handbuch](../handbuch/mauern.md).

- **Feste Abschnitte:** `wall-1` bis `wall-5` sind die erste Reihe, `wall-6` bis `wall-10` die zweite, je 7 m breit. `wall-3` und `wall-8`
  sind Tore, vor den anderen liegt `ditch-…`. Freies Ziehen von Mauern kommt höchstens später.
- **Nie ganz sicher:** Komplett abriegeln ist erlaubt. Ohne freien Weg innerhalb von `acceptedDetour` greift die Horde den schwächsten Abschnitt an.
- **Wegsuche:** Die Engine rechnet Wege neu, sobald sich ein `Obstacle` ändert (`Obstacle::gap` ist das offene Tor). Ein Test zählt Schritte
  durch Wasser und Mauern, erlaubt sind null.
- **Flüsse** sind gesperrt, Brücken frei. In Adorf und Elsterberg kommt die Horde daran nicht vorbei.
- **Beschädigt** sieht ein Abschnitt unter 60 % aus (`damagedShare`).

Regeln in `sections.hpp`, Ablauf in `walls.hpp`, Modelle in `barriers.hpp`, Prüfung in `tests/sections_test.cpp`.

## Konzeptzeichnungen

![Belagerungsplan](../images/vision/konzept-bau-plan.png)
![Baumodus](../images/vision/konzept-bau-modus.png)
![Ausbaustufen](../images/vision/konzept-bau-stufen.png)

*Konzeptzeichnungen, keine Spielszenen.*
