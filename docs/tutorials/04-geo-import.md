# Tutorial 4: Eigenen Vogtland-Ort importieren

Mit den geo_prep-Tools aus FuhGlGraphics (braucht Internet):

```sh
python3 FuhGlGraphics/tools/geo_prep/geocode.py --query "Reichenbach, Vogtland, Germany"
python3 FuhGlGraphics/tools/geo_prep/fetch_terrarium.py --bbox LON_MIN LAT_MIN LON_MAX LAT_MAX --zoom 15 --out assets/geo/reichenbach
python3 FuhGlGraphics/tools/geo_prep/fetch_osm.py --heightmap assets/geo/reichenbach.json --out assets/geo/reichenbach_osm
```

Dann in `project.json` als Assets registrieren und ein Level mit `"kind": "geo"` anlegen.

Koordinaten für `--bbox` liefert der erste Befehl.
