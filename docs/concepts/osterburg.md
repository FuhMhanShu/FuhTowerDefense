# Level Osterburg (Weida)

![Startansicht am Tag und in der Nacht, aus dem Spiel](../images/osterburg.png)

Starten: `build/fuh_tower_defense . --level osterburg`. Im Editor steht das Level in der Levelliste.
In der Kampagne kommt es noch nicht vor, der Platz dafür steht als Vorschlag in der [Story](story.md#osterburg-in-weida).

## Ablauf

Die Horde kommt aus der Stadt die Burgauffahrt herauf (205 m, 15 m Höhe), dann über den Bergsporn durch Vorburg und
Kernburg bis zum Bergfried. Auf den Seiten sperrt die Ringmauer, sie ist unzerstörbar.

| Ort | Aufgabe |
| --- | --- |
| Auffahrt | Rollstein 1 rollt bergab, zwei Pulverfässer |
| Vorburg, Westseite | Bauabschnitte 1 bis 5, Tor in der Mitte, Gräben davor |
| Kernburg, Westseite | Bauabschnitte 6 bis 10, Tor in der Mitte, Gräben davor |
| Vor der Vorburg, im Kernburghof | je eine Balkenfalle |
| Bergfried | Basis |

Regeln, Gegner und Preise sind dieselben wie in Adorf. Testlauf mit den Taktiken der CI (20 Leben):

| Taktik | Leben |
| --- | --- |
| Vier Armbrüste, zwei ausgebaut | 10 |
| Katapult und Frost ohne Mauern | 16 |
| Katapult und Frost hinter Zäunen | 17 |
| Ausgebaute Magie mit Armbrust ohne Mauern | 14 |

## Was echt ist und was nicht

- **Belegt:** Burg auf einem Berg mitten in der Stadt, erbaut 1163 bis 1193, Stammsitz der Vögte von Weida, Bergfried 54 m hoch mit
  drei Zinnenkränzen, achteckigem Aufsatz und Türmerstube, Umbauten im Stil der Renaissance
  ([Wikipedia](https://de.wikipedia.org/wiki/Osterburg_(Weida))).
- **Geschätzt:** Durchmesser und Stufen des Bergfrieds, Maße der Schlösser.
- **Erfunden:** Verlauf der Ringmauer, Mauertürme, Lage der Tore, Gelände, Straßen, Häuser und Flussläufe.

Karte und Platzierungen baut `tools/make_osterburg.py`. Echte Höhen- und OSM-Daten können die beiden Dateien
`assets/geo/osterburg.png` und `osterburg_features.json` später ersetzen ([Import](../tutorials/04-geo-import.md)); danach müssen
Weg und Platzierungen an das Gelände angepasst werden.

## Technik

- **Gleiche Orts-IDs wie Adorf:** `waypoint-1`, `wall-1`, `tower-slot-1` und so weiter. Das Spielmodul braucht für ein neues
  Level keinen eigenen Code, `tests/check_project.py` prüft die Liste.
- **Startansicht:** Platzierung `kamera`, ihre Drehung ist die Blickrichtung.
- **Sieg und Niederlage** stehen in der Leveldatei, damit jeder Ort seinen eigenen Text hat.
- **Burgteile** (`osterburg.hpp`) aus dem `MeshBuilder` von FuhGlGraphics: 240 bis 3.200 Dreiecke je Teil. CSG-Formen kennen keine
  Steildächer und bräuchten für große Flächen viel mehr Dreiecke.
- **Feste Körper** in den Prefabs `castle_*` sperren Zombies und Spielfigur.
