# Physik-Fallen

> Status: Rollstein, Pulverfass und Balkenfalle sind **im Spiel**, der Rest ist geplant.

Die Umgebung ist eine Waffe.

![Rollstein in der Straße, dann Fass zündet Fass](../images/m4-fallen.png)

**So geht es:** Am Tag einen Platz anklicken, nochmal klicken baut. Nachts löst ein Klick die Falle sofort aus, am Tag erst der
zweite. Stein und Fass wirken einmal, der Balken die ganze Nacht. Am nächsten Tag lassen sich benutzte Fallen neu bauen.

| Falle | Plätze | Kosten | Wirkung |
| --- | --- | --- | --- |
| Rollstein | 2 (`boulder-1`, `boulder-2`) | 4 Holz, 8 Stein | 20 Schaden an jedem, den er überrollt |
| Pulverfass | 4 (`barrel-1` bis `barrel-4`) | 3 Holz, 1 Eisen | 12 Schaden im Umkreis von 4,5 m |
| Balkenfalle | 2 (`beam-1`, `beam-2`) | 8 Holz, 2 Eisen | drei Umdrehungen, 6 Schaden je Treffer, 3,8 m Reichweite, nach 8 s wieder bereit |

- **Rollstein:** rollt mit der Physik der Engine: Er folgt dem Gelände, prallt von Häusern ab und wird langsamer. An eigenen
  Mauern, Gräben und Türmen zerbricht er, ohne sie zu beschädigen. `boulder-1` rollt die Straße hinauf, aus der die Horde kommt,
  `boulder-2` über den Markt.
- **Balkenfalle:** Ein Balken mit Dornen dreht sich an einem Pfosten, wie ein Scharnier mit Motor. Jeder Treffer bremst ihn. Sie ist die
  einzige Falle, die man in einer Nacht mehrmals auslösen kann; die Anzeige zählt die Sekunden zum Aufziehen herunter. Ein
  unbenutzter Balken bleibt über Nacht stehen.
- **Kettenreaktion:** Ein Fass geht auch hoch, wenn ein Stein oder Balken es trifft oder ein anderes Fass in der Nähe explodiert.
  `barrel-1` und `barrel-2` liegen an der Bahn von `boulder-1`.

![Balkenfalle in Adorf](../images/m4-balkenfalle.png)

**Werte ändern:** [`balance.json`](balance.md). Ablauf in `traps.hpp`, Modelle in `trapmodels.hpp`, Richtung des Steins und Ruhelage
des Balkens über die Drehung der Platzierung im Level.

## Geplant

- **Zerstörbare Kisten:** geben Loot
