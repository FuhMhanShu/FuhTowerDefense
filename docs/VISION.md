successfully downloaded text file (SHA: ec15021bdca0b72e135ca94efe57b285cd507bcf)successfully downloaded text file (SHA: 1349e2bbd86a3dfdb294803dc3ed0d1399025309)# Vision – FuhTowerDefense: Zombies im Vogtland

> *„Ein Tower Defense, das an echten Orten spielt – mit Comic-Look, Tag und Nacht,
> und einer Zeitreise durch die Epochen."*

## Das Kernversprechen

FuhTowerDefense ist ein Tower Defense, das **nicht an Fantasie-Orten**, sondern an
**echten Dörfern und Städten des Vogtlands** in Sachsen spielt. Die Karten werden
über OpenStreetMap und Höhendaten importiert – Gebäude, Straßen, Flüsse und Gelände
entsprechen der Realität. Darauf baut ein strategisches Wellen-System gegen
Zombie-Horden auf.

## Die Säulen der Vision

### 1. Echte Orte – das Vogtland

| Ort | Besonderheit | Level-Idee |
| --- | --- | --- |
| **Adorf** | Bahnhof, Fachwerkhäuser, hügelig | Tutorial-Level: Mittelalter |
| **Reichenbach** | Oberes Vogtland, Talsperre in der Nähe | Staudamm-Level |
| **Klingenthal** | Musikwinkel, Berge | Bergpass-Level |
| **Plauen** | Größte Stadt, Altstadt, Elstertalbrücke | Finale: Brückenverteidigung |
| **Elsterberg** | Rosenstadt, hügelige Landschaft | Rosen-Garten-Level |

- Import via `geo_import` (Overpass API + Terrain Tiles)
- Gebäude, Straßen, Flüsse, Seen, Landnutzung kollidieren und sind spielrelevant
- Attribution: © OpenStreetMap contributors (ODbL)

### 2. Grafik: Realismus + leichter Comic-Look

- **Basis**: Realistische 3D-Grafik mit PBR-Materialien, SSAO, SSR, Bloom, volumetrischem Nebel
- **Comic-Look**: Post-Processing-Pass `Effect::ComicLook` (Posterize + Sobel-Kanten) als
  wählbarer Look – gibt dem Realismus eine leichte Comic-Stilistik
- **Tag-Nacht-Zyklus**: `WeatherSystem` mit `setTimeOfDay(0–24h)`, Sonnenstand/-farbe,
  Mond, Sterne, Wetter (Sonne → Wolken → Regen → Gewitter)
- **Hardware-Skalierung**: Tier L (Pi 5, GL 3.1, 720p/30 FPS) bis Tier H (High-End, alle Effekte)

### 3. Gegner: Die Untoten

| Typ | Verhalten | Besonderheit |
| --- | --- | --- |
| **Grunt** | Langsam, steady | Standard-Zombie |
| **Runner** | Schnell, wenig Leben | Sprintet zwischen Türmen durch |
| **Tank** | Langsam, viel Leben | Zertrampelt Barrikaden |
| **Zombie-Tier** | Rudel, klein | Hunde, Ratten – schwer zu treffen |
| **Werfer** | Bleibt stehen, wirft Steine | Zerstört Türme aus der Distanz |
| **Zauberer** | Magischer Angriff | Feurbälle, kann geheilt werden? |
| **Boss** | Riesig, mehrere Phasen | Zombie-König, Endgegner |

- Alle folgen einem festen **Wegpunkt-Pfad** (Spawn → … → Basis)
- Nachts (im Tag-Nacht-Zyklus) sind Zombies **stärker** – taktische Entscheidung wann man kämpft

### 4. Zeitreise durch die Epochen

Das Spiel beginnt im **Mittelalter** und führt durch eine Zeitreise:

| Level | Epoche | `era` | Besonderheiten |
| --- | --- | --- | --- |
| 1–3 | **Mittelalter** | `medieval` | Burgen, Fachwerk, Katapulte, Armbrust-Türme |
| 4–5 | **Antike** | `antique` | Säulen, griechische Tempel, Streitwagen-Türme |
| 6–7 | **Jetztzeit** | `modern` | Moderne Gebäude, Autos, Scharfschützen-Türme |
| 8+ | **Zukunft** | `future` (geplant) | Sci-Fi-Türme, Laser, Drohnen |

- Epoche wechselt die Architektur (`prop.period` era), die Props und die Turm-Typen
- Gleicher Ort, andere Zeit – z.B. Adorf im Mittelalter vs. Adorf heute

### 5. Türme & Skill-System

Jeder Turm hat einen **Skill-Baum** mit 3 Zweigen:

```
         Basis-Turm (Stufe 1)
        /     |     \
    Schaden  Reichweite  Spezial
      |        |         |
    Stufe 2  Stufe 2   Stufe 2
      |        |         |
    Stufe 3  Stufe 3   Stufe 3 (Max)
```

| Turm-Typ | Epoche | Spezial-Effekt |
| --- | --- | --- |
| **Armbrust-Turm** | Mittelalter | Schneller Schuss, niedriger Schaden |
| **Katapult** | Mittelalter | AoE-Flächenschaden, langsam |
| **Frost-Turm** | Mittelalter | Verlangsamt Zombies im Radius |
| **Magie-Turm** | Mittelalter | Hoher Schaden, Mana-Kosten |
| **Streitwagen** | Antike | Beweglicher Turm |
| **Laser-Turm** | Zukunft | Durchschlagender Strahl |

### 6. Ressourcen & Loot

| Ressource | Quelle | Verwendung |
| --- | --- | --- |
| **Gold** | Jeder getötete Zombie | Türme bauen |
| **Skillpunkte** | Elite-Gegner, Bosse | Turm-Upgrades |
| **Holz** | Loot-Kisten, zerstörte Barrikaden | Holz-Türme, Fallen |
| **Stein** | Felsbrocken, Steinbrüche in der Karte | Stein-Türme, Mauern |
| **Eisen** | Elite-Zombies, Schmieden | Upgrade-Materialien |

### 7. Physik & Umgebung als Waffe

Die Bullet-Physik ist zentraler Bestandteil – die **Umgebung ist eine Waffe**:

- **Steine von Hängen rollen lassen**: Große Felsbrocken (`physics.body`, hohe Masse)
  liegen auf Hügeln. Per Falle auslösbar → rollen den Hang hinunter und zerquetschen Zombies
- **Balken-Fallen**: `joints` (hinge) mit Motor – Balken fällt herunter
- **Barrikaden bauen**: Mit Holz/Stein Mauern platzieren, die Zombies aufhalten
- **Kettenreaktionen**: Stein trifft Fass → Explosion → mehr Schaden
- **Zerstörbare Umgebung**: Türme können Kisten/Fässer angreifen → Loot

### 8. Hardware & Plattformen

| Plattform | Tier | Status |
| --- | --- | --- |
| **Raspberry Pi 5** | L (GL 3.1, 30 FPS) | 🎯 Primärziel |
| Desktop (Linux/Win/macOS) | M/H | ✅ CI grün |
| ARM64 Boards | L/M | geplant |
| **Browser (WebGL 2)** | L/M | geplant (Engine W2) |

- Automatische Tier-Erkennung (GL-Version, GPU, RAM)
- Gameplay identisch auf allen Tiers – nur Optik skaliert (Prinzip P10)

## Stimmungsbilder (Konzept)

Concept-Art im Comic-Look (dicke schwarze Outlines, kräftige Farben), erstellt als SVG → PNG:

| Bild | Szene |
| --- | --- |
| ![Adorf bei Tag](images/vision/vision-adorf-tag.png) | Mittelalterliches Adorf, Wehrturm, Zombie-Horde am Horizont |
| ![Nacht](images/vision/vision-nacht.png) | Mond, Fackeln, leuchtende Zombie-Augen – „Die Nacht gehört den Untoten" |
| ![Zeitreise](images/vision/vision-zeitreise.png) | Antike (Tempel) → Mittelalter (Burg) → Zukunft (Sci-Fi-Turm) |
| ![Kampf](images/vision/vision-kampf.png) | Turm schießt Pfeil, Stein rollt Hang hinunter, Explosion auf Zombies |
| ![Panorama](images/vision/vision-panorama.png) | Vogtland-Berge, Tal mit Dorf, Fluss, Kirche |
| ![HUD](images/vision/vision-hud.png) | Comic-Style UI: Gold/Leben/Welle oben links, Turm-Leiste unten, Upgrade-Panel rechts |

### Erweiterte Konzeptbilder (KI-generiert)

KI-renderte Konzeptgrafiken im Comic-Look, die die Vision ausweiten:

| Bild | Szene |
| --- | --- |
| ![Adorf bei Tag](images/vision/konzept-adorf-tag.svg) | Mittelalterliches Adorf mit Wehrtürmen, Zombie-Horde am Horizont |
| ![Nachtgewitter](images/vision/konzept-nacht-gewitter.svg) | Nacht und Gewitter: Mond, Fackeln, leuchtende Zombie-Augen am Dorftor |
| ![Zeitreise](images/vision/konzept-zeitreise-epochen.svg) | Zeitreise-Panorama: Antike, Mittelalter, Jetztzeit, Zukunft |
| ![Kampf mit Physik-Fallen](images/vision/konzept-kampf-physikfallen.svg) | Katapult, Felsbrocken, Balkenfalle, explodierende Kettenreaktion |
| ![Boss-Finale Plauen](images/vision/konzept-plauen-bossfinale.svg) | Zombie-König an der Elstertalbrücke, Laser-Turm im Einsatz |
| ![HUD/UI](images/vision/konzept-hud-ui.svg) | Comic-Style UI: Ressourcen, Turmleiste, Skillbaum, Tag-Nacht-Anzeige |

## Technische Basis

- **FuhGameEngine** (C++17, CMake): ECS, Physik (Bullet3), Spiellogik (Regeln/Variablen), Editor, Player
- **FuhGlGraphics**: Deferred Renderer, prozedurale Generatoren, Geo-Import, Weather, Comic-Look
- **Projektformat**: JSON (project.json, levels/, prefabs/, game.json)
- **Lizenz**: MIT (Spiel), Source-Available (Engine), ODbL (OSM-Daten)
