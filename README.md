# FuhTowerDefense – Zombies im Vogtland

Ein Tower Defense Spiel, das in **echten Orten des Vogtlands** (Sachsen, Deutschland) spielt.
Die Karten basieren auf echtem Gelände, dazu Gebäude, Straßen und Gewässer aus OpenStreetMap. Verteidige mittelalterliche
Dörfer gegen Wellen von Untoten – mit Türmen, Physik-Fallen und Zeitreisen durch die Epochen.

> ⚠️ **Früher Prototyp: M1 ist mit Platzhaltern spielbar.** Alles unter „Vision“ ist geplant.

## Stand heute

| Vorhanden | Fehlt noch (M1) |
| --- | --- |
| Zombie, Turm, Armbrustschütze, Kisten und Basis als CSG-Modelle mit Animation | Animationen der übrigen Modelle |
| Level Adorf mit Gelände, Gebäuden und Straßen (Maßstab noch gestaucht) | Maßstab 1 : 1, Dachformen, Gras |
| Weitere Level: [Osterburg in Weida](docs/concepts/osterburg.md) (`--level osterburg`) und [Burgruine Elsterberg](docs/concepts/elsterberg.md) (`--level elsterberg`), Gelände frei nachgebaut | echte Kartendaten, Platz in der Kampagne |
| Felder, Bauernhöfe, Vieh, Obstwiesen und Windmühlen in allen Leveln ([Landschaft](docs/concepts/landschaft.md#felder-und-höfe)) | |
| Eigenes Spielmodul, hohe Grafikqualität, Zeitmessung | Spiellogik im Modul |
| Zombies laufen zur Basis; Türme bauen und schießen | Tests mit fünf Spielern (Tor zu M2) |
| Tag, Dämmerung, Nacht; Welle ab Dämmerung („N“ startet sie) | |
| 3 Kisten am Tag plündern | |
| Himmel mit Sonne, Mond, Wolken, Regen und Gewitter; flache Kamera mit Horizont | |
| Fallen: Rollstein, Pulverfässer mit Kettenreaktion, Balkenfalle | |
| 5 Bauplätze; Armbrust, Katapult, Frost und Magie mit je drei Stufen | |
| Skillbaum: Schaden, Reichweite, Spezial | |
| [Spielwerte](docs/concepts/balance.md) in `balance.json`, ohne neuen Build änderbar | |
| 18 Bauabschnitte: Zaun, Palisade, Steinmauer, Tore, Gräben; Zombies suchen die Lücke oder schlagen Mauern ein, am Tag wird repariert | |
| Je Nacht eine Welle (8, 12, 16 Gegner): Zombie in fünf Kleidern; ab Nacht 2 Runner, Werfer, Kriecher und Seuchenträger; in Nacht 3 Ritter, Tank und König | Zauberer, Zombie-Tiere |
| HUD mit Gold, Leben, Welle, Tag | Tag-Nacht, Sieg |
| Alle Modelle im Editor ansehen, ändern, durch animierte GLB ersetzen | |

![Aktueller Stand im Player: Morgen, Mittag, Nacht, Gewitter](docs/images/himmel-wetter.png)

## Vision (geplant)

Zombie-Wellen, Türme mit Skillbaum, Physik-Fallen, Tag und Nacht, Zeitreise durch die Epochen –
an echten Orten des Vogtlands. Details: [docs/VISION.md](docs/VISION.md).

![Konzeptbild, keine Spielszene](docs/images/vision/konzept-adorf-tag.png)

*Konzeptbild, keine Spielszene.*

## Schnellstart

```sh
# Engine im festgepinnten Stand holen und das Spiel bauen
tools/build.sh

# Spielen (hohe Grafik ab OpenGL 3.3, darunter automatisch Standard, auch Pi 5)
build/fuh_tower_defense .
build/fuh_tower_defense . --level osterburg
build/fuh_tower_defense . --level elsterberg

# schwächere Hardware, Messung, Editor
build/fuh_tower_defense . --quality standard
build/fuh_tower_defense . --benchmark 300
build/fuh_tower_defense . --editor
```

## Steuerung (Engine-Player)

| Taste | Aktion |
| --- | --- |
| **W A S D** | Kamera verschieben |
| **Mausrad** | Zoom |
| **C** | Übersicht von oben und zurück |
| **Rechte Maustaste**, **Bild auf/ab** | Kamera neigen (rechte Maustaste dreht auch) |
| **Q / E** | Kamera drehen |
| **N**, **V** | Nacht starten, Wetter durchschalten |
| **B** | Turmart wechseln (Armbrust, Katapult, Frost, Magie) |
| **K**, **L** | Skillbaum durchblättern, Stufe lernen |
| **T** | Tore öffnen oder schließen (das gewählte, sonst alle) |
| **Tab** | Figur steuern (dort: E interagieren, Maus schaut) |
| **1–9** | Gegenstand benutzen |
| **R** | Neustart |
| **F5 / F9** | Speichern / Laden |
| **Esc** | Pausenmenü |

## Projektstruktur

```
FuhTowerDefense/
├── project.json          # Projektmanifest
├── game.json             # Spielregeln (Gold, Leben, Wellen, Items)
├── levels/               # Level (adorf, osterburg, elsterberg)
├── prefabs/
│   ├── enemies/          # Zombie-Typen
│   ├── towers/           # Turm-Typen
│   └── ...               # Wegpunkte, Basis, Bauplätze, Kisten
├── assets/geo/           # Höhendaten + Modelle unter assets/models/
├── engine.commit         # festgepinnter Engine-Stand
└── docs/                 # Dokumentation & Tutorials
```

## Dokumentation

- [Übersicht](docs/README.md) – Tutorials, Konzepte, Entscheidungen
- [Entwickler-Doku](docs/entwickler.md) – Engine erweitern, eigene Komponenten
- [Plattform-Tests](docs/tests.md) – Pi 5, Desktop, WebGL
- [Roadmap](docs/roadmap.md) – Meilensteine mit Abnahmekriterien
- [Arbeitsweise](docs/arbeitsweise.md) – Definition of Done, Doku-Regeln

## Lizenz

Code, Level und eigene Modelle: [PolyForm Noncommercial 1.0.0](LICENSE), kostenlos für Privatleute, Schulen und andere
nichtkommerzielle Nutzung. Wer damit Geld verdienen will, braucht eine kostenpflichtige Lizenz: [Wer darf was?](LICENSING.md)
Für die Engine gilt dasselbe. Geodaten haben eigene Lizenzen, siehe [Lizenzen und Quellen](CREDITS.md). Kartendaten © OpenStreetMap contributors (ODbL).
Höhendaten: Terrain Tiles (AWS Open Data, Mapzen/Tilezen), u. a.
mit EU-DEM/Copernicus.

Powered by [FuhGameEngine](https://github.com/FuhMhanShu/FuhGameEngine) · [FuhGlGraphics](https://github.com/FuhMhanShu/FuhGlGraphics) by FuhMhanShu
