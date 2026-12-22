# Tutorial 4: Eigenen Vogtland-Ort importieren

Mit den geo_prep-Tools aus FuhGlGraphics (braucht Internet):

```sh
python3 FuhGlGraphics/tools/geo_prep/geocode.py --query "Reichenbach, Vogtland, Germany"
python3 FuhGlGraphics/tools/geo_prep/fetch_terrarium.py --bbox LON_MIN LAT_MIN LON_MAX LAT_MAX --zoom 15 --out assets/geo/reichenbach
python3 FuhGlGraphics/tools/geo_prep/fetch_osm.py --heightmap assets/geo/reichenbach.json --out assets/geo/reichenbach_osm
```

Dann in `project.json` als Assets registrieren und ein Level mit `"kind": "geo"` anlegen.

Koordinaten für `--bbox` liefert der erste Befehl.

Quellen der neuen Daten in [CREDITS.md](../../CREDITS.md) und `assets/geo/README.md` eintragen und im Level nennen.

## Genauere Daten für Adorf

```sh
python3 tools/fetch_adorf_geo.py          # Gelände, Oberfläche, 3D-Gebäude, OSM
python3 tools/fetch_adorf_geo.py --core   # nur um die Kartenmitte
```

Die Rohdaten landen in `geo-raw/adorf/`. Das Spiel liest sie noch nicht, der Konverter fehlt (Roadmap 2.2).
Bisher ist nur der Ablauf mit einem Testserver geprüft, nicht der Download vom echten Server.
