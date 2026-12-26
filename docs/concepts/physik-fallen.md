# Fallen: Technik

> Bedienung, Werte und Bilder stehen im [Handbuch](../handbuch/fallen.md).

| Falle | Plätze | Baustein der Engine |
| --- | --- | --- |
| Rollstein | `boulder-1`, `boulder-2` | `runtime::Body`: echte Physik, folgt dem Gelände |
| Ölfass | `barrel-1` bis `barrel-4` | `runtime::Blast`, dazu `runtime::Sensor` für die Kettenreaktion |
| Balkenfalle | `beam-1`, `beam-2` | `runtime::Swing`: Scharnier mit Motor, jeder Treffer bremst |

- **Frei gesetzte Fallen** bekommen die nächsten Nummern, z. B. `boulder-3`: [Freies Bauen](freies-bauen.md).
- **Richtung** des Steins und Ruhelage des Balkens: Drehung der Platzierung im Level.
- Ablauf in `traps.hpp`, Arten in `trapkinds.hpp`, Modelle in `trapmodels.hpp`, Zahlen in [`balance.json`](balance.md).

**Geplant:** zerstörbare Kisten, die Beute geben.
