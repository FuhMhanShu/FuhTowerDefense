# Eigene Modelle

> Status: **entschieden**, noch nicht umgesetzt. Stand: 22.12.2026.

FuhTowerDefense verwendet eigene Modelle für **Zombies, Monster, Menschen und Dämonen**.
Alle passen zu einem gemeinsamen Stil. Die Generatoren der Bibliotheken dienen höchstens als
Platzhalter.

## Regeln

- Maßgeblich ist das [Stilblatt](stil.md).
- Format glTF/GLB, mit Skelett und Animationen (mindestens Stehen, Laufen, Angreifen, Sterben).
- Gleiche Körperformen teilen sich ein Skelett, damit Animationen wiederverwendbar sind.
- Detailstufen für Horden; Budgets werden nach der Lastmessung in M1 festgelegt.
- Modelle liegen im Spiel-Repo; Herkunft und Lizenz stehen in [CREDITS.md](../../CREDITS.md).

## Stand: Platzhalter

Grunt, Runner, Tank und Verteidiger liegen in `assets/models/` (je mit `_lod1`), erzeugt von
`tools/make_zombie_csg.py` und `tools/make_figures.py`. Sie sind **Platzhalter** und werden im
Verlauf der Entwicklung verbessert, spätestens bis Roadmap-Schritt 2.4.

![Figuren](../images/vision/modell-figuren.png)

Noch zu verbessern: weniger Dreiecke, Tank und Verteidiger detaillierter, weichere Gelenke,
Stehen. Runner und Tank haben Laufen, Angriff und Sterben und sind im Spiel.

## Stand im Spiel: CSG-Modelle mit Skelett und LOD

Der Zombie (`zombie.hpp`) übernimmt Formen, Skelett und Schlurfgang aus dem GIF-Generator und
entsteht beim Start mit `fuhgl::render::sculpt`: 6.000 Dreiecke, 16 Animationsbilder, je drei
Detailstufen. Turm (6.300) und Armbrustschütze (9.700, 12 Bilder je Schuss) kommen aus
`tower.hpp`; der Schütze dreht sich zum Ziel. Kisten (klappen beim Plündern auf) und
Basis (wehende Fahne) stehen in `props.hpp`. `tests/models_test.cpp` prüft alle. Kein glTF: Die Modelle stehen als Code im Spielmodul.

![Laufzyklus, einfache Vorschau](../images/modell-zombie-csg.png)
![Turm und Schuss, einfache Vorschau](../images/modell-turm-csg.png)

### Dreiecke sparen

- `lighten()` in `lighten.hpp` ruft `reduceMesh` **einmal in der Ruhepose** auf und ordnet die Gelenke
  wieder zu. Einzeln reduzierte Animationsbilder würden flimmern. Nicht für Flächen, die sich erst
  später wellen (Fahne).
- Mauerfugen von Turm und Burg sind keine Dreiecke mehr, sondern eine Steintextur mit Relief
  (Parallax Mapping der Engine, nur Bild „high“): `splitMasonry()` trennt das Mauerwerk ab.
- Regel für neue Modelle: Zuerst prüfen, ob ein Render-Feature der Engine das Detail liefern kann.

![Turm mit Relieftextur, aus dem Spiel](../images/turm-parallax.png)

Runner und Tank kommen dagegen als GLB ins Spiel: Einträge unter `meshes` in `project.json` nennen Datei,
Animation und Polygonanteil. Quelle ist die `_lod1`-Datei, das lädt schneller (6.000 und 7.300 Dreiecke).
Neu erzeugen: `cd tools && python3 make_figures.py --nur-modelle`.

Offen: Menschen, weitere Gegner.

![Kiste und Basis, einfache Vorschau](../images/modell-kiste-basis-csg.png)

## Modelle im Editor ansehen und ändern

`build/fuh_tower_defense . --editor`, dann rechts der Reiter **Meshes**: Er zeigt alle Modelle aus
`gameModels()` (`models.hpp`) mit ihrer Bewegung. Polygone, Größe, Drehung und Farbe lassen sich ändern,
ein Modell lässt sich durch eine GLB-Datei ersetzen. Änderungen stehen in `project.json` unter `meshes`
und gelten im Spiel. Der C++-Code bleibt das Original.

In der **3D-Ansicht** stehen Burg, Kisten, Bauplätze, Laternen und Mauern als echte Modelle an ihren Platzierungen und
lassen sich anklicken und verschieben. **Spielen** startet den Spieltest in der Strategiekamera: Klicks wählen und bauen,
**N** startet die Nacht, **C** wechselt zur Figur. Tageszeit, Wetter, Lampenlicht und Relief zeigt nur das Spiel selbst.

Ein Gegner besteht aus `zombie` (Laufen), `zombie-attack` und `zombie-death`. Zum Ersetzen dieselbe GLB-Datei
allen dreien zuordnen, der Editor sucht die passende Animation am Namen aus. Zum Ausprobieren liegen
`runner.glb` (Rennen), `tank.glb` (Gehen) und `verteidiger.glb` (Angriff) in `assets/models/`. Der
Verteidiger enthält nur diese eine Animation, Runner und Tank auch Angriff (`attack`) und Sterben (`death`). Mehr: Seite „Meshes“ in der Engine-Doku.

![Zombie im Editor, 40 % der Polygone](../images/editor-meshes.png)

## Offen

- Wer die Modelle baut und mit welchem Werkzeug.

**Sterben:** `zombie-death` (10 Bilder, `dieFrames`): einknicken, nach hinten kippen, liegen.
Der Player spielt sie einmal an der Stelle des Besiegten (`SpawnRequest::deathModel`).

**Angriff:** `zombie-attack` (12 Bilder): ausholen und zuschlagen, einmal bei Ankunft an der
Burgmauer (`arriveModel`, `arriveDistance` 2,9 m).

**Kulisse:** `lantern` (Wegpunkte, Flamme flackert), `build-site` (Bauplätze), `graves`
(Zombie-Spawn), alle in `props.hpp`, gesetzt von `decoSystem`.

![Kulisse](../images/modell-kulisse-csg.png)
