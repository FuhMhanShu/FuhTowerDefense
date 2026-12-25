# Offenes Vogtland

> Status: **Vision**, noch nicht im Spiel. Heute führt das Tutorial nach Adorf, zwei weitere Karten sind einzeln startbar.

Das ganze Vogtland ist ein großer Sandkasten, den der [Held](held.md) frei erkundet. An vielen festen Orten wird verteidigt, und
am Ende der Reise steht **Plauen**.

![Reisekarte des Vogtlands](../images/vision/konzept-reisekarte.jpg)

*Konzeptgrafik. Die Lage der Orte ist ungefähr, die Reiseroute ein Beispiel.*

## So spielt es sich

- **Frei erkunden:** Der Spieler wählt selbst, wohin er zieht. Unterwegs warten Beute, Gräber, Höhlen und [Dungeons](dungeons.md).
- **Feste Anlaufstellen:** Dörfer, Burgen, Mühlen und Brücken sind Orte für den Tower-Defense-Teil. So viele Orte wie möglich sind
  als Level spielbar.
- **Tag und Nacht gelten überall:** Zur Dämmerung sollte der Held an einem Ort sein, den er verteidigen kann.
- **Gehaltene Orte bleiben sein:** Sie dienen als Lager, Händler und Startpunkt für weitere Wege.
- **Ziel Plauen:** Die größte Stadt mit Altstadt und Elstertalbrücke ist das Finale. Wer mehr Orte gehalten hat, kommt stärker an.

## Anlaufstellen

| Ort | Als Level | Stand |
| --- | --- | --- |
| Am Milmesgrund, Plauen | Straße von heute, [Tutorial](milmesgrund.md) | spielbar |
| Adorf | Marktstadt | spielbar |
| Osterburg in Weida | Burg | spielbar |
| Burgruine Elsterberg | Ruine | spielbar |
| Syrau | Windmühle, Drachenhöhle als [Dungeon](dungeons.md#drachenhöhle-syrau) | Idee |
| Reichenbach, Klingenthal | Talsperre, Bergpass | Idee |
| Plauen | Altstadt und Elstertalbrücke, Finale | Idee |

Weitere Orte lassen sich mit dem [Geo-Import](../tutorials/04-geo-import.md) vorbereiten.

## Umsetzung in Stufen (Vorschlag)

| Stufe | Inhalt |
| --- | --- |
| 1 | **Reisekarte:** Karte des Vogtlands mit Anlaufstellen, die nach und nach aufgehen. Held, Vorräte und Skills reisen mit |
| 2 | **Umland:** Rund um jeden Ort liegt mehr Gelände zum Erkunden, mit Gräbern, Höhlen und Höfen |
| 3 | **Zusammenhängende Welt:** Gelände wird beim Laufen nachgeladen, Orte und Dungeons liegen darin |

Den Spielstand für Stufe 1 gibt es. Jede Stufe ist für sich spielbar.

## Technik

| Vorhanden | Fehlt |
| --- | --- |
| Geländestücke werden beim Laufen nachgeladen | Wegsuche über das Umland: Heute deckt sie höchstens 192 × 192 m ab |
| Import echter Orte aus OpenStreetMap und Höhendaten | Geodaten für das ganze Gebiet, samt Quellenangaben |
| Levelwechsel | vorhanden (GE-01); fehlt: getrennter Zustand je Ort |

## Offen

- **Maßstab:** Orte bleiben 1 : 1 ([ADR-005](../adr/005-kartenmassstab.md)). Die Strecken dazwischen müssen kürzer sein als in echt, sonst dauert
  jede Reise Stunden.
- **Epochen:** Entschieden: Mittelalter, Bronzezeit, Zukunft, dann die Gegenwart ([Story](story.md#ablauf)). Vorschlag: In jeder [Epoche](epochen.md) dieselbe Karte mit anderem Aussehen, das Finale in Plauen spielt in der Jetztzeit.
