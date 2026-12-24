# Physik-Fallen

> Status: Rollstein und Pulverfass sind **im Spiel**, der Rest ist geplant.

Die Umgebung ist eine Waffe.

![Rollstein in der Straße, dann Fass zündet Fass](../images/m4-fallen.png)

**So geht es:** Am Tag einen Platz anklicken, nochmal klicken baut. Nachts löst ein Klick die Falle sofort aus, am Tag erst der
zweite. Jede Falle wirkt einmal und kann am nächsten Tag neu gebaut werden.

| Falle | Plätze | Kosten | Wirkung |
| --- | --- | --- | --- |
| Rollstein | 2 (`boulder-1`, `boulder-2`) | 4 Holz, 8 Stein | 20 Schaden an jedem, den er überrollt |
| Pulverfass | 4 (`barrel-1` bis `barrel-4`) | 3 Holz, 1 Eisen | 12 Schaden im Umkreis von 4,5 m |

- **Rollstein:** rollt mit der Physik der Engine: Er folgt dem Gelände, prallt von Häusern ab und wird langsamer. An eigenen
  Mauern, Gräben und Türmen zerbricht er, ohne sie zu beschädigen. `boulder-1` rollt die Straße hinauf, aus der die Horde kommt,
  `boulder-2` über den Markt.
- **Kettenreaktion:** Ein Fass geht auch hoch, wenn ein Stein es trifft oder ein anderes Fass in der Nähe explodiert.
  `barrel-1` und `barrel-2` liegen an der Bahn von `boulder-1`.

**Werte ändern:** [`balance.json`](balance.md). Ablauf in `traps.hpp`, Modelle in `trapmodels.hpp`, Richtung des Steins über die Drehung
der Platzierung im Level.

## Geplant

- **Balken-Falle:** Scharnier mit Motor
- **Zerstörbare Kisten:** geben Loot
