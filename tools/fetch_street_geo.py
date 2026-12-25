#!/usr/bin/env python3
"""Lädt die offenen Geodaten rund um eine Straße in Sachsen und schneidet sie klein aus.

    pip install numpy pillow pyproj rasterio lxml
    python3 tools/fetch_street_geo.py "Am Milmesgrund" Plauen milmesgrund 350

Ergebnis in geo-raw/ZIEL: osm.json (OpenStreetMap), gelaende.png und oberflaeche.png (Zentimeter über `base`, 1 m je Pixel),
gebaeude.json (Grundriss, Dachflächen, Höhen aus LoD2), luftbild.jpg (20 cm) und lage.json. Alles in EPSG:25833.
Quellen: © OpenStreetMap contributors (ODbL); GeoSN, dl-de/by-2-0, Daten verändert.
"""
import io
import json
import sys
import tempfile
import time
import urllib.parse
import urllib.request
import zipfile
from pathlib import Path

import numpy as np
import rasterio
from lxml import etree
from PIL import Image
from pyproj import Transformer
from rasterio.merge import merge

sys.path.insert(0, str(Path(__file__).parent))
from fetch_adorf_geo import GEOSN, PRODUCTS  # noqa: E402

OVERPASS = ["https://overpass-api.de/api/interpreter", "https://overpass.kumi.systems/api/interpreter", "https://overpass.private.coffee/api/interpreter"]
to_utm = Transformer.from_crs(4326, 25833, always_xy=True)
to_geo = Transformer.from_crs(25833, 4326, always_xy=True)


def get(url, data=None, tries=5):
    for attempt in range(tries):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, data=data, headers={"User-Agent": "FuhTowerDefense-geo"}), timeout=300) as r:
                return r.read()
        except Exception as error:  # noqa: BLE001
            print("noch einmal:", url[:80], error, flush=True)
            time.sleep(8 * (attempt + 1))
    raise SystemExit("Nicht erreichbar: " + url)


def overpass(query):
    for server in OVERPASS * 2:
        try:
            return json.loads(get(server, urllib.parse.urlencode({"data": query}).encode(), 2))
        except (SystemExit, ValueError):
            continue
    raise SystemExit("Overpass antwortet nicht")


def main():
    street, city, name, radius = sys.argv[1], sys.argv[2], sys.argv[3], float(sys.argv[4])
    out = Path("geo-raw") / name
    out.mkdir(parents=True, exist_ok=True)
    found = overpass(f'[out:json][timeout:90];area["name"="{city}"]["boundary"="administrative"]->.a;(way["highway"]["name"="{street}"](area.a););out geom;')
    points = [to_utm.transform(p["lon"], p["lat"]) for w in found["elements"] for p in w["geometry"]]
    if not points: raise SystemExit("Straße nicht gefunden")
    xs, ys = zip(*points)
    cx, cy = round((min(xs) + max(xs)) / 2), round((min(ys) + max(ys)) / 2)
    west, south, east, north = cx - radius, cy - radius, cx + radius, cy + radius
    print("Straße:", len(found["elements"]), "Wege,", round(max(xs) - min(xs)), "x", round(max(ys) - min(ys)), "m, Mitte", cx, cy, flush=True)
    corners = [to_geo.transform(x, y) for x in (west, east) for y in (south, north)]
    s, w, n, e = min(c[1] for c in corners), min(c[0] for c in corners), max(c[1] for c in corners), max(c[0] for c in corners)
    osm = overpass(f"[out:json][timeout:180][bbox:{s},{w},{n},{e}];(nwr[highway];nwr[building];nwr[waterway];nwr[natural];nwr[landuse];nwr[leisure];"
                   "nwr[barrier];nwr[amenity];nwr[power];nwr[man_made];nwr[tourism];nwr[playground];);out body;>;out skel qt;")
    for element in osm["elements"]:  # keine Hausnummern, Namen von Anwohnern oder Firmen
        element["tags"] = {k: v for k, v in element.get("tags", {}).items() if not k.startswith(("addr:", "contact:", "operator", "phone", "website"))}
    (out / "osm.json").write_text(json.dumps(osm, ensure_ascii=False))
    print("OSM:", len(osm["elements"]), flush=True)
    tiles = sorted({(int(x // 2000) * 2, int(y // 2000) * 2) for x in (west, east) for y in (south, north)})
    print("Kacheln:", tiles, flush=True)

    folder = tempfile.mkdtemp()

    def raster(product, count):
        opened = []
        for te, tn in tiles:
            archive = zipfile.ZipFile(io.BytesIO(get(f"{GEOSN}/{PRODUCTS[product].format(e=te, n=tn)}")))
            for file in archive.namelist():
                if file.lower().endswith((".tif", ".tiff")): opened.append(rasterio.open(archive.extract(file, folder)))
        data, transform = merge(opened, bounds=(west, south, east, north), indexes=list(range(1, count + 1)))
        print(product, data.shape, transform, flush=True)
        return data

    ground = raster("dgm1", 1)[0].astype(float)
    surface = raster("dom1", 1)[0].astype(float)
    base = float(np.floor(ground[ground > -100].min()))
    for file, data in (("gelaende", ground), ("oberflaeche", surface)):
        Image.fromarray(np.clip((data - base) * 100, 0, 65535).astype(np.uint16)).save(out / f"{file}.png")
    photo = raster("dop", 3)
    Image.fromarray(np.moveaxis(photo, 0, -1).astype(np.uint8)).save(out / "luftbild.jpg", quality=88)

    buildings = []
    for te, tn in tiles:
        archive = zipfile.ZipFile(io.BytesIO(get(f"{GEOSN}/{PRODUCTS['lod2'].format(e=te, n=tn)}")))
        for file in archive.namelist():
            if not file.lower().endswith((".gml", ".xml")): continue
            for _, node in etree.iterparse(io.BytesIO(archive.read(file)), tag="{*}cityObjectMember", huge_tree=True):
                for part in node.iter("{*}Building", "{*}BuildingPart"):
                    faces = {"ground": [], "roof": [], "wall": []}
                    for tag, key in (("GroundSurface", "ground"), ("RoofSurface", "roof"), ("WallSurface", "wall")):
                        for face in part.iter("{*}" + tag):
                            if face.getparent().getparent() is not part: continue
                            for ring in face.iter("{*}exterior"):
                                numbers = [float(v) for v in " ".join(t for t in ring.itertext()).split()]
                                faces[key].append([[round(numbers[i] - cx, 2), round(numbers[i + 1] - cy, 2), round(numbers[i + 2] - base, 2)] for i in range(0, len(numbers) - 2, 3)])
                    flat = [p for f in faces["ground"] + faces["roof"] for p in f]
                    if not flat or not any(abs(p[0]) < radius and abs(p[1]) < radius for p in flat): continue
                    text = lambda tag: next((v.text for v in part.iter("{*}" + tag)), None)
                    buildings.append({"roof": text("roofType"), "function": text("function"), "height": text("measuredHeight"), "ground": faces["ground"], "roofs": faces["roof"]})
                node.clear()
    (out / "gebaeude.json").write_text(json.dumps(buildings))
    print("Gebäude:", len(buildings), flush=True)
    (out / "lage.json").write_text(json.dumps({"crs": "EPSG:25833", "center": [cx, cy], "radius": radius, "base": base, "geo": [s, w, n, e],
        "sources": ["© OpenStreetMap contributors, ODbL", "GeoSN, dl-de/by-2-0, Daten verändert"], "date": time.strftime("%Y-%m-%d")}, ensure_ascii=False, indent=1))


if __name__ == "__main__":
    main()
