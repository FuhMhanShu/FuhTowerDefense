# Eigene Modelle

Alle Figuren, Türme, Mauern und Höfe sind eigene Modelle. Sie stehen als C++-Code im Spielmodul und entstehen beim Start.
Bilder aller Modelle zeigt das [Handbuch](../handbuch/README.md).

## Regeln

- Maßgeblich ist das [Stilblatt](stil.md).
- Figuren haben drei Modelle: Laufen, Angriff (`-attack`), Sterben (`-death`), jeweils als fertige Einzelbilder.
- Herkunft und Lizenz stehen in [CREDITS.md](../../CREDITS.md).

## So wenig Dreiecke wie möglich

- **Struktur aus Texturen:** `materials.hpp` ordnet den Farben ein Material zu (Holz, Rinde, Stroh, Heu, Stein, Eisen, Stoff, Haut, Laub, Erde,
  leuchtend). Die Engine legt im Bild „high“ Parallax und Normal Map darüber. Neue Modelle nehmen diese Farben.
- **Einfache Körper zuerst:** `kit.hpp` baut Kästen, Stangen und Kugeln. `sculpt` (CSG) nur für Figuren, Laub, Vieh und Breschen.
- **Figuren:** `lighten()` vereinfacht einmal in der Ruhepose und behält die Gelenke. Hüte und Waffen sind starre Kit-Teile am Gelenk.
- **Wilma** ist die Ausnahme: Es gibt sie nur einmal, sie ist oft nah im Bild, und in der Ferne zeichnet die Engine die leichten Stufen. `wilma.hpp` webt
  Kleidung, Haar und Schmuck als eigene Flächen (`Weaver`); Gesicht, Riemen und Runen werden feiner vereinfacht als der Rest.
- **Mauerwerk** mit eigenen Koordinaten (Turm, Burg, Mauer) hat die Steintextur der Engine (`Masonry`).
- **Detailstufen** wählt die Engine nach Abstand.

| Modell | Dreiecke |
| --- | --- |
| Turm Stufe 1 | 604 |
| Kiste | 556 |
| Laterne | 322 |
| Tor | 2.356 |
| Zombie in Lumpen | 3.324 |
| Runner, Tank | 3.510, 2.230 |
| Zombiehund, Rammbock | 2.962, 4.966 |
| Auto, Fichte, Laterne am Milmesgrund | 1.000, 958, 96 |
| Hausgruppe am Milmesgrund | 26 bis 7.259, ein Modell je Feld |
| Kriecher, Seuchenträger | 3.100, 2.544 |
| König | 4.642 |
| Wilma | etwa 30.000 |

`tests/models_test.cpp` hält die Obergrenzen fest.

## NPC-Details

- Gegner inklusive Gruftherr, Totenkapelle, Nachtvolk, Sagengestalten und Belagerungsmannschaft erhalten genauer zu ihren Modellfarben passende Anker für die vorhandenen Materialreliefs (Stoff/Lumpen, Haut/Fäulnis, Metall, Stein, Holz und leuchtende Augen). Das korrigiert unter anderem die vorher zu allgemeine Zuordnung des Gruftherrn.
- Schütze und Scharfschütze haben getrennte, auf ihre tatsächliche Uniform abgestimmte Materialfarben. Dorfbewohner haben deutlichere Gesichter, Hutband und Schürzentasche.
- Kühe, Schafe, Pferde, Rehe, Hunde und Hühner bekommen sparsame Augen-/Gesichtsdetails und passendes vorhandenes Oberflächenrelief. Die Drachenaugen erhalten einen dunklen Pupillenschlitz.
- `npcdetail.hpp` nutzt die vorhandenen MeshBuilder-Flächen: vier Dreiecke je Auge einschließlich Glanzpunkt. Sie werden an Kopf-/Gelenkpositionen erzeugt, nicht als getrennte Renderobjekte. Die Materialänderungen selbst verändern keine Dreieckszahl.
- Die Engine bestimmt Detailstufen und das Relief im High-Profil unverändert; die Farb- und Geometriedetails bleiben auch in Standard sichtbar. Keine Änderung an Modell-IDs, Animationstakt, Haltepunkten, Kollisionsregeln oder Dreiecksbudgets.

Prüfung: `tests/models_test.cpp` kontrolliert Materialanker, Augengeometrie und die bestehenden Polygonbudgets.
Zweite Detailrunde:
- Schützen erhalten Schulterpanzer, Köcherriemen, Schnallen und Beinschutz. Die Dorfbewohner tragen Weste bzw. Mieder, Kragen, Verschlüsse, Manschetten und Gürtelzubehör; die flachen Akzente bleiben fest an ihren bisherigen Gelenken.
- Vierbeiner haben unterschiedlich geformte Brust, Keulen, Schnauzen und Gelenke, die im Kreuzgang mitbewegt werden. Kühe erhalten Hufe, Schafe rundere Köpfe und Pferde ausgeprägtere Mähnen. Hühner erhalten dreiteilige Rümpfe, Schwanzfedern, Kammspitzen und Zehen.
- Lokaler CPU-Test mit festgepinnten Core-/Graphics-Quellen: Zombie 3.324, Schütze/Scharfschütze 2.006, Dorfbewohner 1.698, Dorfbewohnerin 2.112, Kuh (grasend) 1.294, Hund (gehend) 1.106, Hirsch (gehend) 1.140, Pferd (gehend) 974 und Hühnergruppe 1.608 Dreiecke (höchster Wert der jeweils lokal geprüften Bilder). Die bisherigen Budgets bleiben bestehen; 15 lokale Modellprüfungen erfolgreich. Die zusätzlichen Tests prüfen außerdem die Materialzuordnung und das Vorhandensein der Verschlüsse in den Dorfbewohner-Animationsbildern.
Dritte Detailrunde (Reliefatlas, High-Profil): Die Grafikbibliothek erhält sieben neue Oberflächen für Leder, Fell, Wolle, Federn, Schuppen, Horn und Messing. Die Zuordnung in `materials.hpp` unterscheidet Tierfamilien und Rüstungsteile; Zombiehaut und Lumpen behalten ihr bisheriges Relief. `engine.commit` verweist auf den zugehörigen Engine-Entwurf (FuhGameEngine#224, FuhGlGraphics#247). Bei neu erzeugten Animationsnetzen projiziert die Bibliothek nun jedes Bild; dadurch können Texturmuster etwas wandern. Kein zusätzliches Mesh-Dreieck oder zusätzlicher Material-Draw-Call; der Atlas wächst von 4×4 auf 5×5 Zellen. 84 lokale CPU-Prüfungen des Atlas und 15 lokale Modellprüfungen samt Projektion bestanden. Routineerweiterung vorhandener Methoden, keine fremden Assets oder neuen Drittanbieter-Abhängigkeiten; keine kommerzielle Freigabe.
Die Offline-Prüfung deckte außerdem falsch orientierte Dreieckskanten der Drachenringe auf. Die Dreiecksreihenfolge wurde an die analytischen Oberflächennormalen angepasst. In der geprüften Ruhepose stimmen nun alle 2.568 Dreiecke mit ihren Normalen überein; 48 zusätzliche Dreiecke einer gekrümmten Test-Röhre sind ebenfalls korrekt orientiert. Keine Änderung der Dreieckszahl.
Die tatsächliche Optik im Spiel und die Bildzeiten sind gesondert abzunehmen; dies sind keine GPU-Benchmarks.

**Herkunft:** eigene Anpassungen der vorhandenen Modelle und Farbzuordnung. Routineänderung gemäß AGENTS.md: nur bereits im Projekt eingesetzte CSG-Formen, MeshBuilder-Quads, Vertexfarben und bestehende Engine-Materialien; kein neues Rendering-, Animations- oder Vereinfachungsverfahren, keine externen Assets oder Abhängigkeiten. Keine rechtliche Freigabe.

## Im Editor ansehen und ändern

`build/fuh_tower_defense . --editor`, dann rechts der Reiter **Meshes**: Er zeigt alle Modelle aus `gameModels()` (`models.hpp`) mit ihrer Bewegung.
Polygone, Größe, Drehung und Farbe lassen sich ändern, ein Modell lässt sich durch eine GLB-Datei ersetzen. Änderungen stehen in `project.json`
unter `meshes` und gelten im Spiel. Der C++-Code bleibt das Original.

In der **3D-Ansicht** stehen Burg, Kisten, Bauplätze, Laternen und Mauern an ihren Plätzen und lassen sich verschieben. **Spielen** startet den
Spieltest in der Strategiekamera. Felder, Höfe, Tageszeit, Wetter und Relief zeigt nur das Spiel selbst.

Zum Ersetzen eines Gegners dieselbe GLB-Datei allen drei Modellen zuordnen, der Editor sucht die passende Animation am Namen aus.

![Editor mit dem Reiter Meshes](../images/editor-meshes.jpg)

## GLB-Figuren erzeugen

`cd tools && python3 make_figures.py --nur-modelle` schreibt Figuren nach `assets/models/`. Zurzeit nutzt das Spiel keine davon.
