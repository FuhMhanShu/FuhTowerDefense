#!/usr/bin/env python3
"""Vision-Konzeptbilder für FuhTowerDefense: rendert verschiedene Szenen auf CI-Runnern (Mesa EGL)."""
import os
import subprocess
import sys
from pathlib import Path
from PIL import Image

ENGINE_BUILD = os.environ.get("ENGINE_BUILD", "/workspace/github__FuhMhanShu__FuhGameEngine/build-egl")
PROJECT = os.environ.get("PROJECT", "/workspace/github__FuhMhanShu__FuhTowerDefense")
OUT = Path(PROJECT) / "docs" / "images" / "vision"
OUT.mkdir(parents=True, exist_ok=True)

ENV = {
    **os.environ,
    "FUHGL_BACKEND": "surfaceless",
    "EGL_PLATFORM": "surfaceless",
    "LIBGL_ALWAYS_SOFTWARE": "1",
    "MESA_GL_VERSION_OVERRIDE": "3.1FC",
    "MESA_GLSL_VERSION_OVERRIDE": "140",
}

# Vision-Szenen: Name -> zusätzliche Player-Argumente
SCENES = {
    # Basis-Level bei Tag (Standard-Kamera)
    "vision-adorf-tag": [],
    # Gleiche Szene mit Feuer-Effekten (Nacht-Stimmung simulieren)
    "vision-mittelalter-nacht": ["--effect", "campfire", "400", "25", "400"],
    # Mit mehreren Feuern = Zombie-Lager-Feeling
    "vision-zombie-horde": [
        "--effect", "campfire", "100", "2", "100",
        "--effect", "embers", "200", "2", "200",
        "--effect", "magic", "400", "2", "250",
        "--effect", "campfire", "600", "2", "400",
    ],
    # Breites Panorama
    "vision-panorama": [],
}

def shot(name, extra_args):
    ppm = Path("/tmp") / f"vision-{name}.ppm"
    args = [f"{ENGINE_BUILD}/fuhgame_player", PROJECT, "--once", "--screenshot", str(ppm)] + extra_args
    print(f"Rendering {name}...")
    r = subprocess.run(args, capture_output=True, text=True, timeout=120, env=ENV)
    if r.returncode != 0:
        print(f"  FEHLER: {r.stderr[:200]}", file=sys.stderr)
        return False
    if ppm.exists():
        img = Image.open(ppm)
        png = OUT / f"{name}.png"
        img.save(png)
        print(f"  -> {png.name} ({img.size[0]}x{img.size[1]})")
        ppm.unlink()
        return True
    print(f"  Kein PPM: {r.stdout[-200:]}")
    return False

if __name__ == "__main__":
    names = sys.argv[1:] if len(sys.argv) > 1 else list(SCENES.keys())
    ok = 0
    for name in names:
        if shot(name, SCENES.get(name, [])):
            ok += 1
    print(f"\n{ok}/{len(names)} Vision-Bilder in {OUT}")

# Zusätzliche Szenen
SCENES["vision-regen"] = ["--effect", "rain", "400", "30", "400"]
SCENES["vision-magic-storm"] = ["--effect", "magic", "400", "10", "400", "--effect", "embers", "200", "5", "200"]
