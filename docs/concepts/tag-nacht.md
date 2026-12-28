# Tag, Nacht, Wetter und Wellen

![Morgen, Mittag, Nacht, Gewitter](../images/himmel-wetter.jpg)

| Tag | Tagsüber | Nacht |
| --- | --- | --- |
| 1 | sonnig, später wolkig | klar, Mond geht auf |
| 2 | wolkig, dann bedeckt | Regen |
| 3 | sonnig, dann bedeckt | Gewitter |
| etwa jeder dritte ab 2 | Morgennebel, der sich bald auflöst | Nebel statt Regen oder Gewitter |

![Bodennebel in der Nacht](../images/bodennebel.jpg)

- **Phasen:** Tag, Dämmerung, Nacht (`daycycle.hpp`). Längen stehen unter `time` in [`balance.json`](balance.md).
- **Welle:** eine je Nacht, sie beginnt mit der Dämmerung. Reihenfolge und Mischung stehen unter `nights`, der Ablauf in `waves.hpp`.
- **Endlosmodus (geplant für 1.0):** [Hordensturm](endlosmodus.md) verwendet denselben Tag-Nacht-Kreislauf, erzeugt neue Pulks für die nächste Nacht und besitzt keine letzte Nacht. Der Kampagnenablauf bleibt unverändert.
- **Morgen:** Ist der letzte Gegner weg, beginnt der nächste Tag. Kisten sind voll, Türme heil, es gibt einen Skillpunkt.
- **Uhr und Wetterplan:** `sky.hpp`, geprüft in `tests/sky_test.cpp`. **V** schaltet das Wetter zum Ansehen durch.
- **Bodennebel:** `foggyNight()` in `sky.hpp` legt die Nebelnächte je Ort fest. Der Nebel reicht einem Zombie bis zur Brust, dazu heult der Wind (`weather.fog`).
  Weil es trocken bleibt, brennt Öl in diesen Nächten so lange wie bei klarem Himmel.
- **Himmel und Wetter** zeigt nur das Bild „high“, den Nebel auch „standard“ als tiefen Dunst. Einfluss auf das Spiel ist geplant.
