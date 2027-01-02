"""A/B-Messung mit 200 gleichzeitig lebenden Gegnern im echten Player.

Beide Programme müssen mit derselben Engine und denselben Build-Optionen
gebaut sein. Es werden nur Kopien der Spieldaten geändert. Die Ausgabe ist
ein Software-Rendering-Test, wenn LIBGL_ALWAYS_SOFTWARE gesetzt ist.
"""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

from make_images import rich

def run(binary, project, save, size, frames):
    # Die Mauern halten die Horde zusammen; keine Türme töten Gegner.
    walls = ",".join(f"wall-{index}" for index in range(1, 6) for _ in range(4))
    picks = f"{walls},key:n,wait:5400,look:-34/0:34,view:34/50/45"
    env = {**os.environ, "XDG_DATA_HOME": str(save), "FUHGAME_SAVE_DIR": str(save / "games")}
    save.mkdir(parents=True, exist_ok=True)
    report = save / "benchmark.json"
    cmd = [str(binary), str(project), "--skip-scenes", "--quality", "standard", "--level", "adorf",
           "--size", size, "--pick", picks, "--benchmark", str(frames),
           "--benchmark-stages", "standard", "--report", str(report)]
    result = subprocess.run(cmd, env=env, text=True, capture_output=True, timeout=600)
    log = result.stdout + result.stderr
    if result.returncode:
        raise RuntimeError(f"Player fehlgeschlagen: {log[-2500:]}")
    if not re.search(r"Spawned 200, removed 0, NPCs present 200\b", log):
        raise RuntimeError(f"200 gleichzeitige NPCs nicht belegt: {log[-1500:]}")
    if re.search(r"Unknown model|Cannot spawn|Cannot remove", log):
        raise RuntimeError(f"Modell- oder Spawnfehler: {log[-1500:]}")
    found = re.search(r"Benchmark standard: .*?median ([0-9.]+) ms, slowest ([0-9.]+) ms, 95 % within ([0-9.]+) ms", log)
    if not found:
        raise RuntimeError(f"Keine Messwerte: {log[-1500:]}")
    # The stage advances the simulation once per frame and rotates the camera.
    # Do not confuse these numbers with a static rendering benchmark.
    measured = json.loads(report.read_text())
    stage = measured["stages"][0]
    return {"npcs_present": 200, "frames": stage["frames"], "width": stage["width"],
            "height": stage["height"], "renderer": measured["machine"]["graphics"],
            "frame_ms": stage["frameMs"], "simulation_ms": stage["simulationMs"]}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--before", required=True, type=Path)
    parser.add_argument("--after", required=True, type=Path)
    parser.add_argument("--size", default="640x360")
    parser.add_argument("--frames", type=int, default=60)
    parser.add_argument("--runs", type=int, default=3)
    args = parser.parse_args()
    if args.runs < 1 or not 1 <= args.frames <= 10000:
        parser.error("--runs muss positiv sein, --frames zwischen 1 und 10000")
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        project = root / "project"
        project.mkdir()
        rich(project)
        balance = json.loads((project / "balance.json").read_text())
        balance["nights"][0] = [{"at": 0, "zombie": 200}]
        balance["time"]["spawnSeconds"] = .02
        balance["enemies"]["zombie"]["strength"] = .01
        (project / "balance.json").write_text(json.dumps(balance))
        results = {"before": [], "after": []}
        for index in range(args.runs):
            order = ("before", "after") if index % 2 == 0 else ("after", "before")
            for variant in order:
                binary = getattr(args, variant).resolve()
                sample = run(binary, project, root / variant, args.size, args.frames)
                results[variant].append(sample)
                print(variant, index + 1, sample, flush=True)
        print(json.dumps(results, indent=2))

if __name__ == "__main__":
    main()
