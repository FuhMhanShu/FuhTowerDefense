# Tag, Nacht und Wetter

> Status: **umgesetzt** für Uhrzeit, Wetterplan und Himmel (Bild „high“); Einfluss auf das Spiel ist geplant.

![Morgen, Mittag, Nacht, Gewitter](../images/himmel-wetter.png)

| Tag | Tagsüber | Nacht |
| --- | --- | --- |
| 1 | sonnig, später wolkig | klar, Mond geht auf |
| 2 | wolkig, dann bedeckt | Regen |
| 3 | sonnig, dann bedeckt | Gewitter |

Plan und Uhr stehen in `sky.hpp`, die Länge von Tag und Dämmerung in [`balance.json`](balance.md). **V** schaltet das Wetter zum Ansehen durch.

