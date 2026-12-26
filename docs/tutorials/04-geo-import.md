# Tutorial 4: Eigenen Vogtland-Ort importieren

Mit den geo_prep-Tools aus FuhGlGraphics (braucht Internet):

```sh
python3 FuhGlGraphics/tools/geo_prep/geocode.py --query "Reichenbach, Vogtland, Germany"
python3 FuhGlGraphics/tools/geo_prep/fetch_terrarium.py --bbox LON_MIN LAT_MIN LON_MAX LAT_MAX --zoom 15 --out assets/geo/reichenbach
python3 FuhGlGraphics/tools/geo_prep/fetch_osm.py --heightmap assets/geo/reichenbach.json --out assets/geo/reichenbach_osm
```

Dann in `project.json` als Assets registrieren und ein Level mit `"kind": "geo"` anlegen. Am einfachsten zuerst den
[Ort anlegen](05-neuer-ort.md) und danach im Level die beiden Kartendateien gegen die echten tauschen.

Koordinaten für `--bbox` liefert der erste Befehl.

Quellen der neuen Daten in [CREDITS.md](../../CREDITS.md) und `assets/geo/README.md` eintragen und im Level nennen.

## Genauere Daten für Adorf

```sh
python3 tools/fetch_adorf_geo.py          # Gelände, Oberfläche, 3D-Gebäude, OSM
python3 tools/fetch_adorf_geo.py --core   # nur um die Kartenmitte
```

Die Rohdaten landen in `geo-raw/adorf/`. Für diese Karte gibt es noch keinen Konverter.
Der Download von den echten Servern hat am 22.12.2026 funktioniert (rund 190 MB).

Die OSM-Rohdaten lassen sich schon umrechnen:

```sh
python3 FuhGlGraphics/tools/geo_prep/fetch_osm.py --heightmap assets/geo/adorf.json \
  --input geo-raw/adorf/osm/adorf_overpass.json --out assets/geo/adorf_osm
```

## Eine Straße mit echten Häusern

So ist das Tutorial entstanden, für andere Straßen in Sachsen ist es eine Vorlage:

```sh
python3 tools/fetch_street_geo.py "Am Milmesgrund" Plauen milmesgrund 350   # Umkreis 350 m, braucht rasterio und pyproj
python3 tools/make_milmesgrund.py                                          # Karte, Häuser und Level
```

Der zweite Schritt ist auf diese Straße zugeschnitten. Wie die Häuser entstehen: [Am Milmesgrund](../concepts/milmesgrund.md#wie-es-gebaut-ist).
