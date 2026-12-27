# Plauen 1354, Greiz, Voigtsberg, Mylau und Pöhl

![Die Vorstadt von Plauen](../images/plauen.jpg)

Starten: `build/fuh_tower_defense . --level plauen` (ebenso `greiz`, `voigtsberg`, `mylau`, `poehl`). Auf der [Reise](../handbuch/reise.md) rufen die Orte nach
und nach, je mehr schon gehalten sind. Plauen kommt nach fünf gehaltenen Orten und ist das Ziel.

| Ort | In der [Story](story.md) | Karte |
| --- | --- | --- |
| Plauen | Finale „Der letzte Ruf“ | Vorstadt vor Mauer und Tor, dahinter Kirche und Schloss der Vögte auf dem Berg |
| Greiz | Das Erbe der Vögte | Die Horde kommt aus dem Westen, die Burg liegt über dem Elstertal im Rücken |
| Voigtsberg (Oelsnitz) | Die Festung | Burgweg zwischen Fachwerkhäusern, die Burg steht direkt hinter der Basis |
| Mylau | Die Gegenseite des Krieges | Straße zur kleinen Reichsburg, viel Wald |
| Pöhl | Das Dorf im Tal | Kirche und Höfe, wo heute die Talsperre liegt |

![Greiz, Voigtsberg, Mylau und Pöhl](../images/weitere-orte.jpg)

## Was echt ist und was nicht

- **Echt:** Lage, Gelände, Straßen und ältere Häuser aus [OpenStreetMap und offenen Höhendaten](../../CREDITS.md), Stand 27.12.2026.
- **Erfunden:** das geebnete Schlachtfeld mit Fahrweg, Form und genauer Platz der Burgen, die Stadtmauer von Plauen, das Fachwerk, Höfe und alle Figuren.
- **Pöhl** ist am stärksten erfunden: Den Grund des Stausees kennen die Höhendaten nicht, das Tal darunter ist nachgebaut, das Dorf frei gestellt.

## Technik

- **Ein Befehl:** `python3 tools/make_orte.py [ORT…]` baut die Level aus je einer Beschreibung in `PLACES`. Alle fünf haben denselben Aufbau des Schlachtfelds,
  eigen sind Karte, Richtung, Burg, Wald und Wetter. Neue Ausschnitte entstehen mit `--roh`.
- **Freiraum:** Höfe, Weiden und Mühle halten Abstand von Burg und Stadtmauer (`keep` in `tools/farmland.py`).
- **Feste Burgen:** Mauern, Türme und Schlösser sind Kulisse mit Kollision.
- **Finale:** `"finale": true` in `assets/reise.json`. Die Reise ist gewonnen, wenn Plauen gehalten ist.

## Noch offen

Dialoge, die Nacht der Glocke, der Schlusskampf mit Enthüllung und Wahl sowie eigene Aufgaben je Ort, etwa die Flussfurt in Greiz.
