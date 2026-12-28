# Geodaten

## Adorf

Das Spiel nutzt den Ausschnitt `adorf-markt` (800 × 800 m um den Markt, 1 Einheit = 1 m), erzeugt mit
`python3 tools/crop_geo.py assets/geo/adorf 615 592 800 assets/geo/adorf-markt`. Quelle ist die große Karte:

`adorf.png` (Höhen, 16 Bit) und `adorf.json` (Ausschnitt, Maßstab, Quelle): 1538 × 950 Pixel zu
je rund 3 m.

`adorf_osm.json`: 1668 Gebäude, 608 Straßen und Wege, 27 Wasserläufe, 23 Seen und Teiche, 248 Flächen
(Stand 22.12.2026). Koordinaten sind Pixel der Höhenkarte. Umgerechnet mit `fetch_osm.py` aus FuhGlGraphics.
Höhe oder Stockwerke fehlen bei fast allen Gebäuden, die Engine schätzt sie dann.

Kartendaten: © OpenStreetMap contributors, [ODbL](https://www.openstreetmap.org/copyright). Auch die
umgerechnete Datei `adorf_osm.json` steht unter der ODbL.

Höhendaten: Terrain Tiles (AWS Open Data, Mapzen/Tilezen). Enthält u. a. EU-DEM (Produced using
Copernicus data and information funded by the European Union - EU-DEM layers), SRTM und GMTED2010
(courtesy of the U.S. Geological Survey) und ETOPO1 (NOAA).
[Vollständige Liste](https://github.com/tilezen/joerd/blob/master/docs/attribution.md)

Diese Daten stehen nicht unter der Lizenz des Spiels, siehe [CREDITS.md](../../CREDITS.md).

## Markneukirchen

`markneukirchen.png`, `markneukirchen.json` und `markneukirchen_features.json`: 800 × 800 m um den Markt, Stand 26.12.2026, Quellen und Lizenzen wie bei Adorf. Geladen mit
`fetch_terrarium.py` und `fetch_osm.py` aus FuhGlGraphics (`--bbox 12.310 50.299 12.350 50.323 --zoom 15`), ausgeschnitten mit `tools/crop_geo.py … 470 430 800`.

## Am Milmesgrund (Plauen)

`milmesgrund.png` und `milmesgrund.json` (Höhen, 600 × 600 m, 1 Pixel = 1 m), `milmesgrund_features.json` (Straßen, Bach, Landnutzung) und
`milmesgrund_haeuser.json` (Dachflächen, Wege), erzeugt mit `python3 tools/make_milmesgrund.py`, Stand 25.12.2026.
Quellen: © OpenStreetMap contributors (ODbL); GeoSN, dl-de/by-2-0, Daten verändert. Siehe [Level](../../docs/concepts/milmesgrund.md).

## Osterburg (Weida)

`osterburg.png`, `osterburg.json` und `osterburg_features.json`: 600 × 600 m, 1 Pixel = 1 m, frei nachgebaut mit
`python3 tools/make_osterburg.py`. Keine Kartendaten, siehe [Level Osterburg](../../docs/concepts/osterburg.md).

## Elsterberg

`elsterberg.png`, `elsterberg.json` und `elsterberg_features.json`: wie bei der Osterburg, erzeugt mit `python3 tools/make_elsterberg.py`.

## Offene Welt

`land-SSZZ.png`, `.json` und `_features.json` (84 Abschnitte, je 800 × 800 m, 1 Pixel = 2 m), erzeugt mit `python3 tools/make_land.py`, Stand 28.12.2026.
Quellen: Terrain Tiles (Höhen), © OpenStreetMap contributors (ODbL), verkleinert und verändert. Siehe [Offenes Vogtland](../../docs/concepts/offene-welt.md#das-land).
