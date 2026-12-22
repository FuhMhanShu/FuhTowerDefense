# FuhTowerDefense – Zombies im Vogtland

Ein Tower Defense Spiel, das in **echten Orten des Vogtlands** (Sachsen, Deutschland) spielt.
Die Karten basieren auf OpenStreetMap-Daten und echtem Gelände. Verteidige mittelalterliche
Dörfer gegen Wellen von Untoten – mit Türmen, Physik-Fallen und Zeitreisen durch die Epochen.

![Titelbild](docs/images/tutorial/titel.png)

> 📖 **Die komplette Vision** mit allen Features (Zombie-Typen, Zeitreise, Skill-System,
> Physik-Fallen, Hardware-Ziele) ist in [docs/VISION.md](docs/VISION.md) dokumentiert.

## Vision auf einen Blick

| Feature | Beschreibung |
| --- | --- |
| **Echte Orte** | Adorf, Reichenbach, Klingenthal und weitere Vogtland-Orte via OpenStreetMap |
| **Comic-Look** | Realistische Grafik mit leichtem Comic-/Cel-Shading-Look |
| **Tag & Nacht** | Dynamischer Tag-Nacht-Zyklus mit Wetter (Sonne, Regen, Gewitter) |
| **Zombie-Gegner** | Grunt, Runner, Tank, Werfer (schießt auf Türme), Zauberer, Bosse |
| **Zeitreise** | Level in Antike → Mittelalter → Jetztzeit → Zukunft |
| **Physik-Fallen** | Steine von Hängen rollen lassen, Balken, Barrikaden bauen |
| **Skill-System** | Türme über Skillpunkte upgraden (Schaden, Reichweite, Spezial) |
| **Ressourcen** | Gold (Kills), Skillpunkte (Elite-Gegner), Holz/Stein/Eisen (Loot) |
| **Raspberry Pi 5** | Läuft auf Pi 5 mit GL 3.1 (Tier L, 30 FPS), skaliert auf High-End-PC |
| **WebGL** | Spielbar im Browser (geplant, W2 der Engine-Roadmap) |

![Vision: Zombie-Horde im Vogtland](docs/images/vision/konzept-adorf-tag.png)
![Vision: Nacht-Szene](docs/images/vision/konzept-nacht-gewitter.png)
![Vision: Zeitreise](docs/images/vision/konzept-zeitreise-epochen.png)
![Vision: HUD-Konzept](docs/images/vision/konzept-hud-ui.png)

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

## Steuerung

| Taste | Aktion |
| --- | --- |
| **Maus** | Kamera drehen/zoomen, Türme auswählen und platzieren |
| **E** | Interagieren (Turm bauen, Kiste looten, Falle auslösen) |
| **1–9** | Gegenstand/Turm-Schnellwahl |
| **R** | Neustart |
| **F5 / F9** | Schnellspeichern / laden |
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

- [Tutorials](docs/README.md) – Schritt für Schritt das Spiel bauen
- [Entwickler-Doku](docs/entwickler.md) – Engine erweitern, eigene Komponenten
- [Plattform-Tests](docs/tests.md) – Pi 5, Desktop, WebGL
- [Roadmap](docs/roadmap.md) – geplante Features

## Lizenz

MIT License – siehe [LICENSE](LICENSE). Kartendaten © OpenStreetMap contributors (ODbL),
Höhendaten: Terrain Tiles (AWS Open Data, Mapzen/Tilezen).

Powered by [FuhGameEngine](https://github.com/FuhMhanShu/FuhGameEngine) · [FuhGlGraphics](https://github.com/FuhMhanShu/FuhGlGraphics)
