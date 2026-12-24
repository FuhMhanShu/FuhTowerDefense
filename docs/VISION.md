successfully downloaded text file (SHA: ec15021bdca0b72e135ca94efe57b285cd507bcf)successfully downloaded text file (SHA: 1349e2bbd86a3dfdb294803dc3ed0d1399025309)# Vision – FuhTowerDefense: Zombies im Vogtland

> *„Ein Tower Defense, das an echten Orten spielt – mit Comic-Look, Tag und Nacht,
> und einer Zeitreise durch die Epochen."*

> Dieses Dokument beschreibt das **Ziel**. Den Stand zeigt die [README](../README.md#stand-heute).

## Das Kernversprechen

FuhTowerDefense ist ein Tower Defense, das **nicht an Fantasie-Orten**, sondern an
**echten Dörfern und Städten des Vogtlands** in Sachsen spielt. Die Karten werden
über OpenStreetMap und Höhendaten importiert – Gebäude, Straßen, Flüsse und Gelände
entsprechen der Realität. Darauf baut ein strategisches Wellen-System gegen
Zombie-Horden auf.

## Der Tageskreislauf

**Tagsüber looten, ab der Dämmerung verteidigen.** Die Zombiehorden kommen immer mit der Dämmerung.

| Phase | Was passiert |
| --- | --- |
| **Tag** | Im Action-RPG-Stil die Umgebung erkunden und looten, dann bauen |
| **Dämmerung** | Warnung, Rückweg ins Dorf, letzte Vorbereitungen |
| **Nacht** | Horden greifen an, Verteidigung mit Türmen und Fallen |

- Weiter draußen gibt es bessere Beute, aber der Rückweg kostet Zeit.
- Die Nächte werden von Tag zu Tag härter.
- „Nacht jetzt starten“ verhindert Leerlauf.

![Konzept: Looten am Tag](images/vision/konzept-loot-tag.png)
![Konzept: Dämmerung](images/vision/konzept-daemmerung.png)
![Konzept: Angriff in der Nacht](images/vision/konzept-nachtangriff.png)

*Konzeptbilder, keine Spielszenen.*

## Die Säulen der Vision

### 1. Echte Orte – das Vogtland

| Ort | Besonderheit | Level-Idee |
| --- | --- | --- |
| **Adorf** | Bahnhof, Fachwerkhäuser, hügelig | Tutorial-Level: Mittelalter |
| **Weida** | Osterburg, Stammsitz der Vögte | [Burg-Level](concepts/osterburg.md): Mittelalter, spielbar |
| **Reichenbach** | Oberes Vogtland, Talsperre in der Nähe | Staudamm-Level |
| **Klingenthal** | Musikwinkel, Berge | Bergpass-Level |
| **Plauen** | Größte Stadt, Altstadt, Elstertalbrücke | Finale: Brückenverteidigung |
| **Elsterberg** | Burgruine im Bogen der Weißen Elster | [Ruinen-Level](concepts/elsterberg.md): Mittelalter, spielbar |

- Import via `geo_import` (Overpass API + Terrain Tiles)
- Gebäude, Straßen, Flüsse, Seen, Landnutzung kollidieren und sind spielrelevant
- Quellenangaben: [Lizenzen und Quellen](../CREDITS.md)

### 2. Grafik: stilisierter Comic-Look

- **Stil**: Cel-Shading mit dunklen Konturen, siehe [Stilblatt](concepts/stil.md)
- **Basis**: eigene Modelle mit flächigen Farben statt Fotorealismus
- **Tag-Nacht-Zyklus**: `WeatherSystem` mit `setTimeOfDay(0–24h)`, Sonnenstand/-farbe,
  Mond, Sterne, Wetter (Sonne → Wolken → Regen → Gewitter)
- **Hardware-Skalierung**: Tier L (Pi 5, GL 3.1, 720p/30 FPS) bis Tier H (High-End, alle Effekte)

### 3. Gegner: Die Untoten

Vom Grunt bis zum Zombie-König: [Gegner](concepts/gegner.md).

### 4. Zeitreise durch die Epochen

Prolog in der Jetztzeit: Man entdeckt Spuren früherer Horden.

Die Hölle öffnet sich in großen Abständen: zuerst in der Antike, dann im Mittelalter, dann in
der Zukunft. Später folgen Dämonen. Details: [Story](concepts/story.md), [Epochen](concepts/epochen.md).

![Die Hölle kehrt wieder](images/vision/konzept-story-kreislauf.png)

Nach der Zukunft führt die Reise zurück: **Finale in der Jetztzeit**.

**Superwaffen:** Jede Epoche hat eine, auf die man durch Looten hinarbeitet
([Story](concepts/story.md#superwaffen)).

![Finale in der Jetztzeit](images/vision/konzept-finale-jetztzeit.png)

**Aufbaustrategie:** Ortschaften mit Zäunen, Palisaden, Mauern und Toren abriegeln
([Aufbau](concepts/aufbau.md)).

![Belagerungsplan](images/vision/konzept-bau-plan.png)

### 5. Türme & Skill-System

Türme mit drei Ausbauzweigen: [Türme & Skills](concepts/tuerme-skills.md).

### 6. Ressourcen & Loot

| Ressource | Quelle | Verwendung |
| --- | --- | --- |
| **Gold** | Jeder getötete Zombie | Türme bauen |
| **Skillpunkte** | Elite-Gegner, Bosse | Turm-Upgrades |
| **Holz** | Loot-Kisten, zerstörte Barrikaden | Holz-Türme, Fallen |
| **Stein** | Felsbrocken, Steinbrüche in der Karte | Stein-Türme, Mauern |
| **Eisen** | Elite-Zombies, Schmieden | Upgrade-Materialien |

### 7. Physik & Umgebung als Waffe

Steine, Balken, Barrikaden: [Physik-Fallen](concepts/physik-fallen.md).

### 8. Plattformen

Primärziel Raspberry Pi 5 (30 FPS), skaliert bis High-End-PC. Gameplay überall gleich.
Status je Plattform: [Plattform-Tests](tests.md).

## Konzeptbilder (keine Spielszenen)

| Bild | Szene |
| --- | --- |
| ![Adorf bei Tag](images/vision/konzept-adorf-tag.png) | Adorf bei Tag |
| ![Nacht und Gewitter](images/vision/konzept-nacht-gewitter.png) | Nacht und Gewitter |
| ![Zeitreise](images/vision/konzept-zeitreise-epochen.png) | Zeitreise |
| ![Kampf mit Physik-Fallen](images/vision/konzept-kampf-physikfallen.png) | Kampf mit Physik-Fallen |
| ![Boss-Finale Plauen](images/vision/konzept-plauen-bossfinale.png) | Boss-Finale Plauen |
| ![HUD-Konzept](images/vision/konzept-hud-ui.png) | HUD-Konzept |

## Technische Basis

- **FuhGameEngine** (C++17, CMake): ECS, Physik (Bullet3), Spiellogik (Regeln/Variablen), Editor, Player
- **FuhGlGraphics**: Deferred Renderer, prozedurale Generatoren, Geo-Import, Weather, Comic-Look
- **Projektformat**: JSON (project.json, levels/, prefabs/, game.json)
- **Lizenz**: PolyForm Noncommercial 1.0.0 (Spiel und Engine), eigene Lizenzen für Geodaten, siehe [Lizenzen und Quellen](../CREDITS.md)
