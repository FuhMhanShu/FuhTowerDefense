"""Prüft die Doku: Handbuch-Tabellen aktuell, alle Verweise, Sprungmarken und Bilder vorhanden, keine verwaisten Bilder."""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
pages = [*ROOT.glob("*.md"), *(ROOT / "docs").rglob("*.md")]
errors, used = [], set()


def anchors(page):
    text = re.sub(r"```.*?```", "", page.read_text(encoding="utf-8"), flags=re.S)
    return {re.sub(r"[^\w\- ]", "", h.strip().lower()).replace(" ", "-") for h in re.findall(r"^#+ (.*)$", text, flags=re.M)}


for page in pages:
    text = re.sub(r"```.*?```", "", page.read_text(encoding="utf-8"), flags=re.S)
    for link in re.findall(r"\]\(([^)\s]+)\)", text):
        if re.match(r"[a-z]+:", link):
            continue
        path, _, mark = link.partition("#")
        target = (page.parent / path).resolve() if path else page
        if not target.exists():
            errors.append(f"{page.relative_to(ROOT)}: {link} fehlt")
        elif mark and target.suffix == ".md" and mark not in anchors(target):
            errors.append(f"{page.relative_to(ROOT)}: Sprungmarke {link} fehlt")
        used.add(target)
for image in (ROOT / "docs/images").rglob("*"):
    if image.is_file() and "vision" not in image.parts and image.resolve() not in used:
        errors.append(f"{image.relative_to(ROOT)} wird nirgends gezeigt")
if subprocess.run([sys.executable, str(ROOT / "tools/handbuch_zahlen.py"), "--pruefen"]).returncode:
    errors.append("Handbuch-Tabellen veraltet")
print("\n".join(errors) or f"Doku: {len(pages)} Seiten in Ordnung")
sys.exit(1 if errors else 0)
