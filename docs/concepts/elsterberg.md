# Level Burgruine Elsterberg

![Startansicht am Tag, aus dem Spiel](../images/elsterberg.png)

Starten: `build/fuh_tower_defense . --level elsterberg`. In der Kampagne kommt es noch nicht vor, siehe Vorschlag in der
[Story](story.md#burgruine-elsterberg).

## Ablauf

Zeit: kurz nach 1354. Die Burg ist im Vogtländischen Krieg zerstört worden, der Wiederaufbau hat begonnen. Zwischen Ruinen und
Baugerüst kommt die Horde vom Markt den Schlossberg herauf (187 m), durch das Tor in den Vorhof und knickt dort nach Westen zum
Palas ab. Türme an der Innenecke erreichen beide Höfe.

| Ort | Aufgabe |
| --- | --- |
| Schlossberg | Rollstein 1 rollt bergab, zwei Pulverfässer, Balkenfalle 1 |
| Tor am Vorhof | Bauabschnitte 1 bis 5, Gräben davor |
| Zwischen Vorhof und Haupthof | Bauabschnitte 6 bis 10, Gräben davor |
| Palas | Basis |

Testlauf mit den Taktiken der CI (20 Leben):

| Taktik | Leben |
| --- | --- |
| Vier Armbrüste, zwei ausgebaut | 10 |
| Katapult und Frost ohne Mauern | 14 |
| Katapult und Frost hinter Zäunen | 17 |
| Ausgebaute Magie mit Armbrust ohne Mauern | 15 |

## Was echt ist und was nicht

- **Belegt:** Lage in einem Bogen der Weißen Elster am Nordrand der Altstadt, rund 1,5 Hektar, Bau um 1200 bis 1225 durch die Herren
  von Lobdeburg, Zerstörung 1354, Wiederaufbau bis 1366 mit Ringmauer, fünf Rundtürmen und Trockengraben, Palas mit Rittersaal,
  Kapelle, Brunnen und Hungerturm ([Wikipedia](https://de.wikipedia.org/wiki/Burgruine_Elsterberg),
  [Stadt Elsterberg](https://elsterberg.de/burgruine.html)).
- **Erfunden:** Grundriss, Maße, Lage von Tor und Gebäuden, Gelände, Straßen und Häuser. Die zweite Ringmauer und das Rote Haus fehlen.

Karte und Platzierungen baut `tools/make_elsterberg.py`, Gemeinsames mit der [Osterburg](osterburg.md) steht in `tools/level_kit.py`.
Die Ruinen stehen in `elsterberg.hpp`: Mauern aus Spalten von einem Meter mit schräger Bruchkante, Moos und Schutt.
