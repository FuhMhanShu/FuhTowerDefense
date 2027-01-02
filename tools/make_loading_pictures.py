#!/usr/bin/env python3
"""Nimmt die Bilder der Ladebildschirme im Spiel auf: assets/hud/laden-<level>.jpg

python3 tools/make_loading_pictures.py [LEVEL …] [--spiel build/fuh_tower_defense]
"""
import argparse
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUTSIDE = "wait:900"
# Blick auf den Ort; ohne Eintrag die Ansicht, mit der er beginnt.
SHOTS = {
    "land": "wait:60,look:-152/36:44,view:19/300/26,wait:2",  # die Mühle bei Netzschkau
    "gruft": "wait:60,look:-6/-4:40,view:48/20/45,wait:2",
    "drachenhoehle": "wait:60,look:32/0:44,view:42/20/45,wait:2",
    "raubritterkeller": "wait:30,look:-4/-1:22,view:46/20/45,wait:2",
    "versunkene-kapelle": "wait:30,look:-1/-5:18,view:46/20/45,wait:2",
    "alter-stollen": "wait:30,look:-4/0:22,view:46/20/45,wait:2",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("level", nargs="*")
    parser.add_argument("--spiel", default=ROOT / "build/fuh_tower_defense", type=Path)
    args = parser.parse_args()
    names = args.level or [*sorted(p.stem for p in (ROOT / "levels").glob("*.json") if not p.stem.startswith("land-")), "land"]
    with tempfile.TemporaryDirectory() as folder:
        for name in names:
            shot = Path(folder) / "bild.ppm"
            subprocess.run([args.spiel, ROOT, "--skip-scenes", "--quality", "high", "--no-hud", "--size", "1280x720", "--level", "land-0303" if name == "land" else name, "--pick", SHOTS.get(name, OUTSIDE),
                            "--ticks", "1", "--screenshot", shot], check=True, stdout=subprocess.DEVNULL, timeout=400)
            Image.open(shot).save(ROOT / f"assets/hud/laden-{name}.jpg", quality=82)
            print(name, flush=True)


if __name__ == "__main__":
    main()
