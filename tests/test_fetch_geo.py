#!/usr/bin/env python3
"""Testet tools/fetch_adorf_geo.py gegen einen lokalen Server, ohne Internet."""
import http.server, io, json, subprocess, sys, tempfile, threading, zipfile
from pathlib import Path

script = Path(__file__).resolve().parents[1] / "tools/fetch_adorf_geo.py"
broken, hits = {"dom1_33304_5578"}, []


class Handler(http.server.BaseHTTPRequestHandler):
    def reply(self, code, body):
        self.send_response(code)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        hits.append(self.path)
        if any(b in self.path for b in broken):
            return self.reply(404, b"")
        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w") as z:
            z.writestr("daten.txt", "x")
        self.reply(200, buf.getvalue())

    def do_POST(self):
        self.rfile.read(int(self.headers["Content-Length"]))
        self.reply(200, json.dumps({"elements": [{"id": 1}]}).encode())

    def log_message(self, *args):
        pass


server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
threading.Thread(target=server.serve_forever, daemon=True).start()
url = f"http://127.0.0.1:{server.server_port}"
with tempfile.TemporaryDirectory() as tmp:
    run = lambda: subprocess.run([sys.executable, script, "--core", "--out", tmp, "--geosn-url", url,
                                  "--overpass-url", url], env={"no_proxy": "127.0.0.1"}, stdout=subprocess.DEVNULL).returncode
    assert run() == 1, "Fehlende Kachel muss gemeldet werden"
    broken.clear()
    hits.clear()
    assert run() == 0
    assert len(hits) == 1 and "dom1_33304_5578" in hits[0], "Nur Fehlendes darf neu geladen werden"
    out = Path(tmp)
    assert len(list(out.glob("*/304_*/daten.txt"))) == 6
    assert (out / "osm/adorf_overpass.json").is_file()
    lizenz = (out / "LIZENZ.txt").read_text(encoding="utf-8")
    assert "dl-de/by-2-0" in lizenz and "OpenStreetMap" in lizenz
print("OK: Geodaten-Download")
