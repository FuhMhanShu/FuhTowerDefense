# Tag, Nacht, Wetter und Wellen

![Morgen, Mittag, Nacht, Gewitter](../images/himmel-wetter.jpg)

| Tag | Tagsüber | Nacht |
| --- | --- | --- |
| 1 | sonnig, später wolkig | klar, Mond geht auf |
| 2 | wolkig, dann bedeckt | Regen |
| 3 | sonnig, dann bedeckt | Gewitter |

- **Phasen:** Tag, Dämmerung, Nacht (`daycycle.hpp`). Längen stehen unter `time` in [`balance.json`](balance.md).
- **Welle:** eine je Nacht, sie beginnt mit der Dämmerung. Reihenfolge und Mischung stehen unter `nights`, der Ablauf in `waves.hpp`.
- **Morgen:** Ist der letzte Gegner weg, beginnt der nächste Tag. Kisten sind voll, Türme heil, es gibt einen Skillpunkt.
- **Uhr und Wetterplan:** `sky.hpp`, geprüft in `tests/sky_test.cpp`. **V** schaltet das Wetter zum Ansehen durch.
- **Himmel und Wetter** zeigt nur das Bild „high“. Einfluss auf das Spiel ist geplant.
