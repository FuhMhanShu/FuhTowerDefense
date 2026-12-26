# Vision – FuhTowerDefense: Zombies im Vogtland

> *„Ein Tower Defense, das an echten Orten spielt – mit Comic-Look, Tag und Nacht,
> und einer Zeitreise durch die Epochen."*

> Dieses Dokument beschreibt das **Ziel**. Den Stand zeigt die [README](../README.md#stand-heute).

## Die Idee in fünf Sätzen

1. Am **Tag** zieht **Wilma** los, schlägt Untote und sammelt Beute, im Stil von Diablo.
2. In der **Nacht** verteidigt sie einen Ort mit Türmen, Mauern und Fallen gegen die Horde.
3. Beides stärkt sich gegenseitig: Beute verbessert die Verteidigung, gehaltene Orte bringen Wilma weiter.
4. Schauplatz ist das **ganze Vogtland**, frei erkundbar, mit echten Orten und echten wie erfundenen **Dungeons**.
5. Die Reise endet in **Plauen**.

![Kreislauf aus Abenteuer, Beute, Verteidigung und neuen Orten](images/vision/konzept-spielkreislauf.jpg)

| Baustein | Konzept | Stand |
| --- | --- | --- |
| Verteidigung in der Nacht | [Handbuch](handbuch/README.md) | im Spiel |
| Wilma | [Wilma](concepts/held.md) | im Spiel: Kampf, vier Aspekte, Ausrüstung |
| Dungeons | [Dungeons](concepts/dungeons.md) | erster im Spiel: Gruft unter Adorf |
| Offenes Vogtland | [Offenes Vogtland](concepts/offene-welt.md) | geplant |
| Geschichte, Epochen, Superwaffen | [Story](concepts/story.md) | Prolog spielbar, Handlung steht |

## Das Kernversprechen

FuhTowerDefense spielt **nicht an Fantasie-Orten**, sondern an **echten Dörfern und Städten des Vogtlands**. Karten entstehen aus OpenStreetMap
und Höhendaten: Gebäude, Straßen, Flüsse und Gelände entsprechen der Wirklichkeit. Wo Daten fehlen, wird frei nachgebaut und so gekennzeichnet.

## Der Tageskreislauf

**Tagsüber looten, ab der Dämmerung verteidigen.** Die Zombiehorden kommen immer mit der Dämmerung.

| Phase | Was passiert |
| --- | --- |
| **Tag** | Mit [Wilma](concepts/held.md) die Umgebung und [Dungeons](concepts/dungeons.md) erkunden, kämpfen und looten, dann bauen |
| **Dämmerung** | Warnung, Rückweg ins Dorf, letzte Vorbereitungen |
| **Nacht** | Horden greifen an, Verteidigung mit Türmen und Fallen |

- Weiter draußen gibt es bessere Beute und stärkere Gegner, und der Rückweg kostet Zeit.
- Die Nächte werden von Tag zu Tag härter.
- „Nacht jetzt starten“ verhindert Leerlauf.

![Konzept: Looten am Tag](images/vision/konzept-loot-tag.png)
![Konzept: Dämmerung](images/vision/konzept-daemmerung.png)
![Konzept: Angriff in der Nacht](images/vision/konzept-nachtangriff.png)

*Konzeptbilder, keine Spielszenen.*

## Wilma, die Heldin

Der Spieler hat eine eigene Figur, [Wilma](concepts/story.md#figuren): Sie befehligt alles, plündert am Tag und erledigt Untote, die ihre Gräber und Höhlen verlassen. Stufen, Fähigkeiten
und zufällige Beute sorgen dafür, dass es über viele Stunden etwas zu erreichen gibt.

![Wilma mitten in einer Horde](images/vision/konzept-held-abenteuer.jpg)
![Ausrüstung, Fund und Skillbaum](images/vision/konzept-held-ausruestung.jpg)

## Dungeons

Unter dem Land liegen Höhlen, Grüfte und Stollen, allen voran die Drachenhöhle Syrau. Dort gibt es die beste Beute, aber oben läuft die Uhr weiter.

![Wilma kämpft in der Drachenhöhle gegen einen Drachen](images/vision/konzept-drachenhoehle.jpg)

## Das ganze Vogtland

Das Vogtland ist ein Sandkasten: Orte rufen um Hilfe, Wilma wählt ihren Weg selbst. Gehaltene Orte werden zu Stützpunkten und schicken Nachschub, gefallene
lassen sich zurückerobern. Unterwegs liegen kleine Dungeons. Mit jedem Ort und jeder Stufe werden die Untoten zäher. Am Ende steht Plauen.
Reise und Dungeons am Weg [sind im Spiel](handbuch/reise.md), das freie Umland folgt ([Konzept](concepts/offene-welt.md)).

![Reisekarte des Vogtlands mit Orten, Dungeon und Ziel Plauen](images/vision/konzept-reisekarte.jpg)

*Konzeptgrafiken, keine Spielszenen. Die Lage der Orte auf der Karte ist ungefähr.*

## Die Säulen der Vision

### 1. Echte Orte – das Vogtland

| Ort | Besonderheit | Level-Idee |
| --- | --- | --- |
| **Adorf** | Bahnhof, Fachwerkhäuser, hügelig | [Marktstadt](concepts/landschaft.md): Mittelalter, spielbar |
| **Weida** | Osterburg, Stammsitz der Vögte | [Burg-Level](concepts/osterburg.md): Mittelalter, spielbar |
| **Reichenbach** | Oberes Vogtland, Talsperre in der Nähe | Staudamm-Level |
| **Markneukirchen** | Stadt des Musikinstrumentenbaus | [Musik-Level](concepts/markneukirchen.md): Mittelalter mit Totenkapelle, spielbar |
| **Klingenthal** | Musikwinkel, Berge | Bergpass-Level |
| **Plauen** | Größte Stadt, Altstadt, Elstertalbrücke | [Am Milmesgrund](concepts/milmesgrund.md): Tutorial, spielbar. Finale: Altstadt und Brücke |
| **Elsterberg** | Burgruine im Bogen der Weißen Elster | [Ruinen-Level](concepts/elsterberg.md): Mittelalter, spielbar |
| **Syrau** | Drachenhöhle mit Tropfsteinen und Seen | [Dungeon](concepts/dungeons.md#drachenhöhle-syrau) mit Drachen |

- Import via `geo_import` (Overpass API + Terrain Tiles)
- Gebäude, Straßen, Flüsse, Seen, Landnutzung kollidieren und sind spielrelevant
- Quellenangaben: [Lizenzen und Quellen](../CREDITS.md)

### 2. Grafik: stilisierter Comic-Look

- **Stil**: Cel-Shading mit dunklen Konturen, siehe [Stilblatt](concepts/stil.md)
- **Basis**: eigene Modelle mit flächigen Farben statt Fotorealismus, Struktur aus Relief-Texturen
- **Tag-Nacht-Zyklus**: `WeatherSystem` mit `setTimeOfDay(0–24h)`, Sonnenstand/-farbe,
  Mond, Sterne, Wetter (Sonne → Wolken → Regen → Gewitter)
- **Hardware-Skalierung**: Tier L (Pi 5, GL 3.1, 720p/30 FPS) bis Tier H (High-End, alle Effekte)

### 3. Gegner: Die Untoten

Vom Kriecher bis zum Zombie-König: [Gegner](handbuch/gegner.md).

### 4. Zeitreise durch die Epochen

Prolog in der Jetztzeit: In Plauen geht ein Riss auf, und **Wilma** gerät hinein.

Sie reist ins Mittelalter, in die Bronzezeit und in die Zukunft und sucht die Ursache. Dämonen sind erst Vorboten für einen zweiten Teil. Details: [Story](concepts/story.md), [Epochen](concepts/epochen.md).

![Die Hölle kehrt wieder](images/vision/konzept-story-kreislauf.png)

Nach der Zukunft führt die Reise zurück: **Finale in der Jetztzeit** mit zwei Enden.

**Superwaffen:** Jede Epoche hat eine, auf die man durch Looten hinarbeitet
([Story](concepts/story.md#superwaffen)).

![Finale in der Jetztzeit](images/vision/konzept-finale-jetztzeit.png)

**Aufbaustrategie:** Ortschaften mit Zäunen, Palisaden, Mauern und Toren abriegeln
([Aufbau](concepts/aufbau.md)).

![Belagerungsplan](images/vision/konzept-bau-plan.png)

### 5. Türme & Skill-System

Türme mit drei Ausbauzweigen: [Türme & Skills](handbuch/tuerme.md).

### 6. Ressourcen & Loot

Im Spiel: Gold von besiegten Gegnern, Gold, Holz, Stein und Eisen aus Kisten, Skillpunkte von starken Gegnern, bewachte Gräber, eine Gruft, Ausrüstung mit zufälligen Werten ([Handbuch](handbuch/README.md)).

Geplant: Steinbrüche und Schmieden als Fundorte, Beute aus zerstörten Barrikaden, weitere Dungeons und Einzelstücke.

### 7. Physik & Umgebung als Waffe

Steine, Balken, Barrikaden: [Fallen](handbuch/fallen.md).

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
