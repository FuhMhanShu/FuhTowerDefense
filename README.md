# FuhTowerDefense – Zombies im Vogtland

Ein Tower Defense Spiel, das in **echten Orten des Vogtlands** (Sachsen, Deutschland) spielt.
Die Karten basieren auf OpenStreetMap-Daten und echtem Gelände. Verteidige mittelalterliche
Dörfer gegen Wellen von Untoten – mit Türmen, Physik-Fallen und Zeitreisen durch die Epochen.

> ⚠️ **Frühes Gerüst – noch nicht spielbar.** Alles unter „Vision“ ist geplant.

## Stand heute

| Vorhanden | Fehlt noch |
| --- | --- |
| Level Adorf mit Höhendaten | Gebäude/Straßen von Adorf (derzeit Plauen-Ausschnitt) |
| Prefabs für 3 Zombies, Basis, Wegpunkte, Bauplätze | Zombies laufen den Pfad nicht |
| HUD mit Gold, Leben, Welle, Ressourcen | Wellen, Türme bauen und schießen |
| Figur begehen (Engine-Player) | Sieg, Tag-Nacht, Fallen, Zeitreise |

![Aktueller Stand im Player](docs/images/tutorial/titel.png)

## Vision (geplant)

Zombie-Wellen, Türme mit Skillbaum, Physik-Fallen, Tag und Nacht, Zeitreise durch die Epochen –
an echten Orten des Vogtlands. Details: [docs/VISION.md](docs/VISION.md).

![Konzeptbild, keine Spielszene](docs/images/vision/konzept-adorf-tag.png)

*Konzeptbild, keine Spielszene.*

## Schnellstart

```sh
# Engine bauen (einmalig)
cd FuhGameEngine
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4

# Spiel starten
./build/fuhgame_player ../FuhTowerDefense
```

Oder mit dem Editor bearbeiten:

```sh
./build/fuhgame_editor ../FuhTowerDefense
```

## Steuerung (Engine-Player)

| Taste | Aktion |
| --- | --- |
| **W A S D**, **Leertaste** | Laufen, Springen |
| **Maus**, **Mausrad** | Kamera |
| **C** | Kameramodus wechseln |
| **E** | Interagieren |
| **1–9** | Gegenstand benutzen |
| **R** | Neustart |
| **F5 / F9** | Speichern / Laden |
| **Esc** | Pausenmenü |

## Projektstruktur

```
FuhTowerDefense/
├── project.json          # Projektmanifest
├── game.json             # Spielregeln (Gold, Leben, Wellen, Items)
├── levels/               # Level (adorf.json, ...)
├── prefabs/
│   ├── enemies/          # Zombie-Typen
│   ├── towers/           # Turm-Typen
│   ├── projectiles/      # Projektile
│   └── ...               # Wegpunkte, Basis, Tower-Slots
├── assets/geo/           # Höhendaten + OSM-Daten der Vogtland-Orte
├── effects/              # VFX-Rezepte (Partikel, Licht)
└── docs/                 # Dokumentation & Tutorials
```

## Dokumentation

- [Übersicht](docs/README.md) – Tutorials, Konzepte, Entscheidungen
- [Entwickler-Doku](docs/entwickler.md) – Engine erweitern, eigene Komponenten
- [Plattform-Tests](docs/tests.md) – Pi 5, Desktop, WebGL
- [Roadmap](docs/roadmap.md) – Meilensteine mit Abnahmekriterien
- [Arbeitsweise](docs/arbeitsweise.md) – Definition of Done, Doku-Regeln

## Lizenz

MIT License – siehe [LICENSE](LICENSE). Kartendaten © OpenStreetMap contributors (ODbL),
Höhendaten: Terrain Tiles (AWS Open Data, Mapzen/Tilezen).

Powered by [FuhGameEngine](https://github.com/FuhMhanShu/FuhGameEngine) · [FuhGlGraphics](https://github.com/FuhMhanShu/FuhGlGraphics)
