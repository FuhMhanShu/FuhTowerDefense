#!/usr/bin/env python3
"""Startet ein entpacktes oder installiertes Spiel wie ein fremder Spieler (docs/paket.md).

Aufruf: tools/paket_pruefen.py ORDNER [--bild DATEI.png]

Arbeitsordner und Benutzerordner sind leer und heißen mit Umlaut und Leerzeichen, das Quellprojekt kennt das Spiel nicht.
"""
import argparse, os, pathlib, shutil, subprocess, sys, tempfile

NEEDED = ["LIESMICH.txt", "game/project.json", "game/balance.json", "game/assets/startup", "licenses/LICENSE", "licenses/CREDITS.md",
          "licenses/ComicRelief-OFL.txt", "licenses/PL_MPEG-MIT.txt", "licenses/FuhGameEngine/LICENSE", "licenses/FuhGameEngine/THIRD_PARTY.md",
          "licenses/FuhGameEngine/LICENSE.miniaudio.txt", "licenses/FuhGameEngine/LICENSE.stb_vorbis.txt"]


def fail(text):
    sys.exit("FEHLER: " + text)


def brightness(ppm):
    """Hellste und mittlere Helligkeit eines P6-Bildes."""
    data = ppm.read_bytes()
    magic, width, height, _, pixels = data.split(maxsplit=4) if data[:2] == b"P6" else fail("kein PPM-Bild")
    count = int(width) * int(height) * 3
    pixels = data[-count:]
    return max(pixels), sum(pixels) / count, len(set(pixels[::97]))


def main():
    # Windows-Konsolen der CI kennen sonst keine Umlaute.
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser()
    parser.add_argument("ordner", type=pathlib.Path)
    parser.add_argument("--bild", type=pathlib.Path)
    args = parser.parse_args()
    root = args.ordner.resolve()
    missing = [name for name in NEEDED if not (root / name).exists()]
    if missing:
        fail("im Paket fehlt: " + ", ".join(missing))
    game = root / ("Call of the Vogt.exe" if os.name == "nt" else "Call of the Vogt")
    if not game.is_file():
        fail(f"{game} fehlt")

    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as temp:
        home = pathlib.Path(temp) / "Jörg Müller"
        desk = home / "leerer Ordner"
        desk.mkdir(parents=True)
        env = {k: v for k, v in os.environ.items() if k not in ("FUHGAME_SAVE_DIR", "XDG_DATA_HOME")}
        env.update(HOME=str(home), APPDATA=str(home))
        picture = desk / "bild.ppm"
        # Der zweite Start muss die gespeicherten Figuren des ersten finden.
        for run in (1, 2):
            done = subprocess.run([str(game), "--skip-scenes", "--level", "adorf", "--quality", "standard", "--size", "640x360", "--screenshot", str(picture)],
                                  cwd=desk, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=900)
            log = done.stdout.decode("utf-8", "replace")
            print(f"--- Start {run}, Ende mit {done.returncode}\n" + log[-3000:])
            if done.returncode != 0:
                fail(f"Start {run} endet mit {done.returncode}")
            for text in ("Native HUD: Tag 1", "load, collision, movement and depth readback passed"):
                if text not in log:
                    fail(f"Start {run}: „{text}“ fehlt in der Ausgabe")
        most, mean, tones = brightness(picture)
        print(f"Bild: hellster Wert {most}, Mittel {mean:.0f}, {tones} Töne")
        if most < 150 or not 20 < mean < 235 or tones < 60:
            fail("das Bild ist leer oder einfarbig")
        if not list(home.rglob("models.bin")):
            fail("Das Spiel konnte nichts im Benutzerordner speichern")
        if args.bild:
            shutil.copy(picture, args.bild.with_suffix(".ppm"))
    print("Paket OK")


if __name__ == "__main__":
    main()
