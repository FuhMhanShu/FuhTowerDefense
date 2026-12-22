# Tutorial 8: Eigenen Vogtland-Ort importieren

Über `geo_import` oder die geo_prep-Tools:

```sh
python3 FuhGlGraphics/tools/geo_prep/geocode.py --query "Reichenbach, Vogtland, Germany"
python3 FuhGlGraphics/tools/geo_prep/fetch_terrarium.py --bbox LON_MIN LAT_MIN LON_MAX LAT_MAX --zoom 15 --out assets/geo/reichenbach
python3 FuhGlGraphics/tools/geo_prep/fetch_osm.py --heightmap assets/geo/reichenbach.json --out assets/geo/reichenbach_osm
```

Dann in `project.json` als Assets registrieren und ein Level mit `"kind": "geo"` anlegen.

## Nächster Schritt

[Tutorial 9: Zeitreise-Level](09-zeitreise.md)
