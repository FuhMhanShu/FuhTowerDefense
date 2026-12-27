# Offenes Vogtland

> Status: **in Arbeit**. Stufe 1 ist im Spiel: [Reise](../handbuch/reise.md) mit Karte, Hilferufen, gehaltenen und gefallenen Orten und kleinen Dungeons am Weg.

**Ziel ist ein Open-World-Spiel** (27.12.2026): laufen statt nur reisen, Beute überall, jeder Ort bleibt erreichbar.

Das ganze Vogtland ist ein großer Sandkasten, den [Wilma](held.md) frei erkundet. An vielen festen Orten wird verteidigt, und
am Ende der Reise steht **Plauen**.

![Reisekarte im Spiel](../images/reisekarte.jpg)

## So spielt es sich

- **Frei erkunden:** Der Spieler wählt selbst, wohin er zieht. Unterwegs warten Beute, Gräber, Höhlen und [Dungeons](dungeons.md).
- **Feste Anlaufstellen:** Dörfer, Burgen, Mühlen und Brücken sind Orte für den Tower-Defense-Teil. So viele Orte wie möglich sind
  als Level spielbar.
- **Tag und Nacht gelten überall:** Zur Dämmerung sollte Wilma an einem Ort sein, den sie verteidigen kann.
- **Gehaltene Orte müssen gehalten bleiben,** auch ohne Wilma: [Orte halten](orte-halten.md).
- **Rückkehr ist immer möglich,** um auszubauen.
- **Gehaltene Orte sind Stützpunkte:** Sie dienen als Lager, Händler und Startpunkt für weitere Wege.
- **Ziel Plauen:** Die mittelalterliche Altstadt und der Schlossberg bilden das Finale des Grundspiels 1354. Wer mehr Orte gehalten hat, kommt stärker an.

## Anlaufstellen

| Ort | Als Level | Stand |
| --- | --- | --- |
| Am Milmesgrund, Plauen | Straße von heute, [Tutorial](milmesgrund.md) | spielbar |
| Adorf | Marktstadt | spielbar |
| Osterburg in Weida | Burg | spielbar |
| Burgruine Elsterberg | Ruine | spielbar |
| Markneukirchen | [Musikstadt](markneukirchen.md) | spielbar |
| Syrau | Windmühle, Drachenhöhle als [Dungeon](dungeons.md#drachenhöhle-syrau) | [spielbar](syrau.md) |
| Greiz | Oberes Schloss, Elstertal | [spielbar](weitere-orte.md) |
| Oelsnitz | Schloss Voigtsberg; Ahnen-Gruft als Idee | [spielbar](weitere-orte.md) |
| Pöhl | Mittelalterdorf; versunkenes Dorf und Talsperre später | [spielbar](weitere-orte.md) |
| Mylau / Reichenbach | Burg Mylau, Gegenseite des Krieges | [spielbar](weitere-orte.md) |
| Netzschkau / Mylau | Göltzschtalbrücke (2354) | mögliche Fortsetzung |
| Schneckenstein / Grube Tannenberg | fiktiver alter Stollen, späterer Bergwerksdungeon | möglicher DLC/Fortsetzung |
| Burgstein | Ruinen der Wallfahrtskirchen (2026), Ahnenrätsel | mögliche Fortsetzung |
| Schöneck / Klingenthal | Höhenfestung, Bergpass, Arena in späterer Epoche | Idee, spätere Kampagnen |
| Plauen | mittelalterliche Altstadt und Schlossberg, Finale des Grundspiels | [spielbar](weitere-orte.md), Erzählung geplant |

Weitere Orte lassen sich mit dem [Geo-Import](../tutorials/04-geo-import.md) vorbereiten. [Schauplätze](schauplaetze.md) beschreibt Prioritäten, historische Quellen, Epochen und individuelle Mechaniken. Neue Orte sind zunächst optionale Angebote; die Hauptgeschichte bleibt unabhängig davon abschließbar.

## Der Kreislauf

1. **Hilferuf:** Ein Ort bittet um Hilfe. Mehrere rufen zugleich, der Spieler wählt.
2. **Weg:** Unterwegs liegen kleine Dungeons, später freies Land.
3. **Verteidigung:** Fünf Nächte Tower Defense mit eigenem Zustand je Ort.
4. **Folge:** Gehaltene Orte schicken Nachschub, gefallene lassen sich zurückerobern. Die Untoten werden mit jedem Ort und jeder Stufe von Wilma zäher.

## Umsetzung in Stufen

| Stufe | Inhalt | Stand |
| --- | --- | --- |
| 1 | **Reisekarte:** Hilferufe, eigener Zustand je Ort, Nachschub, Dungeons am Weg | im Spiel |
| 2 | **Umland:** Rund um jeden Ort liegt mehr Gelände zum Erkunden, zuerst um Adorf, mit Gräbern, Höhlen und Höfen | offen |
| 2b | **[Orte auf Dauer halten](orte-halten.md):** Angriffe in der Ferne, Warnung auf der Karte, Rückkehr und Ausbau | offen |
| 3 | **Zusammenhängende Welt:** ein verkleinertes Vogtland von etwa 3 × 3 km zum Durchlaufen, Gelände wird nachgeladen. Die Orte darin bleiben 1 : 1 und laden mit kurzer Blende | offen |

Die Orte werden getrennt geladen, damit das Spiel auf dem Raspberry Pi läuft: Adorf allein hat gut drei Millionen Dreiecke.

## Technik

| Vorhanden | Fehlt |
| --- | --- |
| `assets/reise.json`: Orte, Straßen und Dungeons am Weg; `tools/new_place.py` legt einen [neuen Ort](../tutorials/05-neuer-ort.md) an | mehr Orte |
| `journey.hpp`: was mitreist und was wartet; geprüft in `tests/journey_test.cpp` | |
| `journeymap.hpp`: Karte als Tafel der Engine (`GameHud::board`), Grund aus `tools/make_map.py` | |
| `tools/make_ways.py`: kleine Dungeons aus Seeds | Dungeons mit eigenen Regeln oder Rätseln |
| Geländestücke werden beim Laufen nachgeladen | Wegsuche über das Umland: Heute deckt sie höchstens 192 × 192 m ab |
| Import echter Orte aus OpenStreetMap und Höhendaten | Geodaten für das ganze Gebiet, samt Quellenangaben |

**Neuer Ort:** ein Befehl, kein C++: [Tutorial 5](../tutorials/05-neuer-ort.md). Alte Spielstände laufen weiter, der neue Ort ruft einfach mit.

## Offen

- **Maßstab:** Orte bleiben 1 : 1 ([ADR-005](../adr/005-kartenmassstab.md)). Die Strecken dazwischen müssen kürzer sein als in echt, sonst dauert
  jede Reise Stunden.
- **Epochen:** Grundspiel mit Mittelalter 1354, kurzem Prolog und Epilog in der Gegenwart ([Story](story.md#ablauf)). Bronzezeit und Zukunft sind mögliche [Fortsetzungen](fortsetzungen.md) nach Verkaufserfolg. Spätere Epochen können dieselbe Landschaft mit anderen Bauwerken nutzen.
