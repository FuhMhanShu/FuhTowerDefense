#!/usr/bin/env python3
"""Screenshot-Tool für FuhTowerDefense: rendert Frames auf CI-Runnern (Mesa EGL surfaceless)."""
import os
import subprocess
import sys
from pathlib import Path
from PIL import Image

ENGINE_BUILD = os.environ.get("ENGINE_BUILD", "/workspace/github__FuhMhanShu__FuhGameEngine/build-egl")
PROJECT = os.environ.get("PROJECT", "/workspace/github__FuhMhanShu__FuhTowerDefense")
OUT = Path(PROJECT) / "docs" / "images" / "tutorial"
OUT.mkdir(parents=True, exist_ok=True)

ENV = {
    **os.environ,
    "FUHGL_BACKEND": "surfaceless",
    "EGL_PLATFORM": "surfaceless",
    "LIBGL_ALWAYS_SOFTWARE": "1",
    "MESA_GL_VERSION_OVERRIDE": "3.1FC",
    "MESA_GLSL_VERSION_OVERRIDE": "140",
}

def shot(name, extra_args=None):
    ppm = Path("/tmp") / f"td-{name}.ppm"
    args = [f"{ENGINE_BUILD}/fuhgame_player", PROJECT, "--once", "--screenshot", str(ppm)]
    if extra_args:
        args += extra_args
    print(f"Rendering {name}...")
    r = subprocess.run(args, capture_output=True, text=True, timeout=120, env=ENV)
    print(r.stdout)
    if r.returncode != 0:
        print(r.stderr, file=sys.stderr)
        return False
    if ppm.exists():
        img = Image.open(ppm)
        png = OUT / f"{name}.png"
        img.save(png)
        print(f"  -> {png} ({img.size[0]}x{img.size[1]})")
        ppm.unlink()
        return True
    return False

SHOTS = {
    "01-titel": None,
    "02-adorf-uebersicht": None,
    "02-pfad": None,
    "02-tower-slots": None,
    "titel": None,
}

if __name__ == "__main__":
    names = sys.argv[1:] if len(sys.argv) > 1 else list(SHOTS.keys())
    ok = 0
    for name in names:
        if shot(name, SHOTS.get(name)):
            ok += 1
    print(f"{ok}/{len(names)} Screenshots erstellt in {OUT}")
