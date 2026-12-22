#!/usr/bin/env python3
"""Lädt amtliche Geodaten und OSM-Rohdaten für das Level Adorf (nur Python-Standardbibliothek).

  python3 tools/fetch_adorf_geo.py             Gelände, Oberfläche, 3D-Gebäude, OSM
  python3 tools/fetch_adorf_geo.py --core      nur die 2 Kacheln um die Kartenmitte
  python3 tools/fetch_adorf_geo.py --dop       zusätzlich Luftbilder 20 cm RGB+Infrarot (groß)

Produkte (2-km-Kacheln, EPSG:25833, Höhen DHHN2016):
  dgm1  Gelände ohne Bewuchs und Gebäude, 1 m
  dom1  Oberfläche mit Bäumen und Dächern, 1 m   (dom1 - dgm1 = Baum- und Gebäudehöhe)
  lod2  Gebäude mit Dachform, CityGML
  dop   Luftbild; Rot + Infrarot trennen Vegetation von Dächern (NDVI)
  osm   Straßen, Wege, Gewässer, Landnutzung, Einzelbäume, Zäune, Mauern (WGS84)

Fertige Dateien werden übersprungen, ein Abbruch ist also unkritisch.
Die Links stammen vom Batch-Download (Stand 22.12.2026). Bei HTTP 404 dort neu nachsehen:
https://www.geodaten.sachsen.de/batch-download-4719.html
"""
import argparse, json, os, shutil, sys, time, urllib.error, urllib.parse, urllib.request, zipfile
from pathlib import Path

GEOSN = "https://geocloud.landesvermessung.sachsen.de/public.php/dav/files"
OVERPASS = "https://overpass-api.de/api/interpreter"
PRODUCTS = {
    "dgm1": "JCcXyifaNdLDnxZ/dgm1_33{e}_{n}_2_sn_tiff.zip",
    "dom1": "S6wwnFwX7882sZm/dom1_33{e}_{n}_2_sn_tiff.zip",
    "lod2": "AyJqXpJAZJXomCb/lod2_33{e}_{n}_2_sn_citygml.zip",
    "dop": "sX3GPcdBMGrfXT9/dop20rgbi_33{e}_{n}_2_sn_tiff.zip",
}
# Ausschnitt aus assets/geo/adorf.json und die Kacheln, die ihn abdecken (Südwestecke in km).
BBOX = (12.228, 50.311, 12.294, 50.337)
TILES = [(e, n) for e in (302, 304, 306) for n in (5576, 5578)]
CORE = [(304, 5576), (304, 5578)]  # die Kartenmitte liegt nur 240 m von der Kachelgrenze
QUERY = """[out:json][timeout:180][bbox:{s},{w},{n},{e}];
(nwr[highway];nwr[building];nwr["building:part"];nwr[waterway];nwr[natural];nwr[landuse];
 nwr[leisure];nwr[barrier];nwr[railway];nwr[man_made];nwr[historic];nwr[amenity];);
out body;>;out skel qt;"""
LICENSE = """Gelände, Oberfläche, Gebäude, Luftbilder:
  Quelle: GeoSN, dl-de/by-2-0 (https://www.govdata.de/dl-de/by-2-0)
  https://www.geodaten.sachsen.de
  Nach dem Umrechnen den Zusatz "Daten verändert" angeben.
OSM: (c) OpenStreetMap contributors, ODbL (https://www.openstreetmap.org/copyright)
"""


def fetch(url, dest, data=None):
    """Lädt nach dest.part und benennt erst nach vollständigem Download um."""
    part = dest.with_name(dest.name + ".part")
    for attempt in range(4):
        try:
            req = urllib.request.Request(url, data=data, headers={"User-Agent": "FuhTowerDefense-geo"})
            with urllib.request.urlopen(req, timeout=240) as r, open(part, "wb") as f:
                shutil.copyfileobj(r, f, 1 << 20)
                size = r.headers.get("Content-Length")
            if size and part.stat().st_size != int(size):
                raise OSError("unvollständig")
            os.replace(part, dest)
            return
        except urllib.error.HTTPError as ex:
            if ex.code not in (429, 500, 502, 503, 504) or attempt == 3:
                raise
        except OSError:
            if attempt == 3:
                raise
        time.sleep(5 * 2 ** attempt)


def get_tile(product, e, n, out, base):
    url = f"{base}/{PRODUCTS[product].format(e=e, n=n)}"
    folder = out / product / f"{e}_{n}"
    done = folder / ".fertig"
    if done.exists():
        return "vorhanden"
    folder.mkdir(parents=True, exist_ok=True)
    archive = folder / url.rsplit("/", 1)[1]
    fetch(url, archive)
    with zipfile.ZipFile(archive) as z:
        bad = z.testzip()
        if bad:
            raise OSError(f"ZIP defekt: {bad}")
        z.extractall(folder)
    mb = archive.stat().st_size / 1e6
    archive.unlink()
    done.touch()
    return f"{mb:.1f} MB"


def get_osm(out, url):
    dest = out / "osm" / "adorf_overpass.json"
    if dest.exists():
        return "vorhanden"
    dest.parent.mkdir(parents=True, exist_ok=True)
    w, s, e, n = BBOX
    raw = dest.with_name("roh.json")
    fetch(url, raw, urllib.parse.urlencode({"data": QUERY.format(s=s, w=w, n=n, e=e)}).encode())
    doc = json.loads(raw.read_text(encoding="utf-8"))
    if doc.get("remark") or not doc.get("elements"):
        raise OSError("Overpass: " + doc.get("remark", "leere Antwort"))
    os.replace(raw, dest)
    return f"{len(doc['elements'])} Elemente"


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--out", type=Path, default=Path("geo-raw/adorf"))
    p.add_argument("--core", action="store_true", help="nur die 2 Kacheln um die Kartenmitte")
    p.add_argument("--dop", action="store_true", help="auch Luftbilder laden (groß)")
    p.add_argument("--geosn-url", default=GEOSN, help=argparse.SUPPRESS)
    p.add_argument("--overpass-url", default=OVERPASS, help="anderer Overpass-Server")
    a = p.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    (a.out / "LIZENZ.txt").write_text(LICENSE, encoding="utf-8")
    jobs = [(f"{pr} {e}_{n}", lambda pr=pr, e=e, n=n: get_tile(pr, e, n, a.out, a.geosn_url))
            for pr in ["dgm1", "dom1", "lod2"] + ["dop"] * a.dop for e, n in (CORE if a.core else TILES)]
    jobs.append(("osm", lambda: get_osm(a.out, a.overpass_url)))
    failed = 0
    for i, (name, job) in enumerate(jobs, 1):
        print(f"[{i}/{len(jobs)}] {name} ... ", end="", flush=True)
        try:
            print(job())
        except (OSError, ValueError, zipfile.BadZipFile) as ex:
            failed += 1
            print(f"FEHLER: {ex}")
    print(f"{failed} Fehler, erneut starten lädt nur Fehlendes." if failed else f"Fertig: {a.out}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
