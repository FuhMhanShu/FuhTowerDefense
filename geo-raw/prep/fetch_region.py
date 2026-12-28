#!/usr/bin/env python3
"""Lädt ein ganzes Gebiet grob aus OpenStreetMap: Hauptstraßen, Flüsse, Wälder, Seen, Orte. Ergebnis in Grad, vereinfacht, .json.gz."""
import gzip, json, math, sys, time, urllib.parse, urllib.request
west, south, east, north = map(float, sys.argv[1:5]); out = sys.argv[5]
SERVERS = ["https://overpass-api.de/api/interpreter", "https://overpass.kumi.systems/api/interpreter", "https://overpass.private.coffee/api/interpreter"]
def ask(what, box):
    query = f"[out:json][timeout:300][bbox:{box[1]},{box[0]},{box[3]},{box[2]}];({what};);out geom;"
    for round_ in range(3):
        for server in SERVERS:
            try:
                r = urllib.request.Request(server, urllib.parse.urlencode({"data": query}).encode(), {"User-Agent": "fuhtowerdefense-geo/1.0"})
                j = json.load(urllib.request.urlopen(r, timeout=330))
                if "remark" in j and "error" in j["remark"]: raise RuntimeError(j["remark"])
                return j["elements"]
            except Exception as e: print(server, e, flush=True); time.sleep(20)
    raise SystemExit("keine Antwort")
def slim(points, tol):  # Douglas-Peucker in Metern
    k = math.cos(math.radians(50.5)) * 111320
    p = [(a * k, b * 111200) for a, b in points]; keep = {0, len(p) - 1}; stack = [(0, len(p) - 1)]
    while stack:
        a, b = stack.pop(); best, at = tol, -1
        dx, dy = p[b][0] - p[a][0], p[b][1] - p[a][1]; n = math.hypot(dx, dy)
        for i in range(a + 1, b):
            d = abs(dx * (p[i][1] - p[a][1]) - dy * (p[i][0] - p[a][0])) / n if n > 1 else math.hypot(p[i][0] - p[a][0], p[i][1] - p[a][1])
            if d > best: best, at = d, i
        if at >= 0: keep.add(at); stack += [(a, at), (at, b)]
    return [[round(points[i][0], 5), round(points[i][1], 5)] for i in sorted(keep)]
def line(e): return [(q["lon"], q["lat"]) for q in e.get("geometry", []) if q]
box = (west, south, east, north); res = {"bbox": box}
res["roads"] = [{"kind": e["tags"]["highway"], "ref": e["tags"].get("ref", ""), "points": slim(line(e), 15)} for e in ask('way["highway"~"^(primary|secondary|tertiary)$"]', box) if e["type"] == "way"]
res["rivers"] = [{"name": e["tags"].get("name", ""), "points": slim(line(e), 15)} for e in ask('way["waterway"="river"]', box) if e["type"] == "way"]
res["places"] = [{"name": e["tags"].get("name", ""), "kind": e["tags"]["place"], "people": e["tags"].get("population", ""), "at": [e["lon"], e["lat"]]} for e in ask('node["place"~"^(city|town|village|hamlet|suburb)$"]', box) if e["type"] == "node"]
def rings(e):
    if e["type"] == "way": return [line(e)]
    left = [line(m) for m in e.get("members", []) if m.get("role") != "inner" and m["type"] == "way" and m.get("geometry")]; done = []
    while left:
        ring = left.pop()
        moved = True
        while moved and ring[0] != ring[-1]:
            moved = False
            for i, other in enumerate(left):
                if other[0] == ring[-1]: ring += other[1:]
                elif other[-1] == ring[-1]: ring += other[::-1][1:]
                else: continue
                left.pop(i); moved = True; break
        if ring[0] == ring[-1]: done.append(ring)
    return done
def area(r):
    k = math.cos(math.radians(50.5)) * 111320 * 111200
    return abs(sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(r, r[1:] + r[:1]))) / 2 * k if r else 0
def areas(what, least, tol, n):
    seen, got = set(), []
    for i in range(n):
        for j in range(n):
            part = (west + (east - west) * i / n, south + (north - south) * j / n, west + (east - west) * (i + 1) / n, south + (north - south) * (j + 1) / n)
            for e in ask(what, part):
                if (e["type"], e["id"]) in seen: continue
                seen.add((e["type"], e["id"]))
                got += [slim(r[:-1], tol) for r in rings(e) if len(r) > 4 and area(r) > least]
            time.sleep(3)
    return got
res["lakes"] = areas('way["natural"="water"];relation["natural"="water"]', 60000, 15, 1)
res["forest"] = areas('way["landuse"="forest"];relation["landuse"="forest"];way["natural"="wood"];relation["natural"="wood"]', 40000, 30, 4)
print({k: len(v) for k, v in res.items()})
gzip.open(out, "wt").write(json.dumps(res, ensure_ascii=False, separators=(",", ":")))
