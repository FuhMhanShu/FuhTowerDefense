# Eigene Modelle

Alle Figuren, Türme, Mauern und Höfe sind eigene Modelle. Sie stehen als C++-Code im Spielmodul und entstehen beim Start; nur Runner und Tank
kommen als GLB-Datei. Bilder aller Modelle zeigt das [Handbuch](../handbuch/README.md).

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
| Zombie in Lumpen, Mönch, Ritter | 2.656, 1.500, 2.234 |
| Auto, Fichte, Laterne am Milmesgrund | 1.000, 958, 96 |
| Hausgruppe am Milmesgrund | 26 bis 7.259, ein Modell je Feld |
| Kriecher, Seuchenträger | 3.100, 2.544 |
| König | 4.708 |
| Wilma | etwa 30.000 |

`tests/models_test.cpp` hält die Obergrenzen fest.

## Im Editor ansehen und ändern

`build/fuh_tower_defense . --editor`, dann rechts der Reiter **Meshes**: Er zeigt alle Modelle aus `gameModels()` (`models.hpp`) mit ihrer Bewegung.
Polygone, Größe, Drehung und Farbe lassen sich ändern, ein Modell lässt sich durch eine GLB-Datei ersetzen. Änderungen stehen in `project.json`
unter `meshes` und gelten im Spiel. Der C++-Code bleibt das Original.

In der **3D-Ansicht** stehen Burg, Kisten, Bauplätze, Laternen und Mauern an ihren Plätzen und lassen sich verschieben. **Spielen** startet den
Spieltest in der Strategiekamera. Felder, Höfe, Tageszeit, Wetter und Relief zeigt nur das Spiel selbst.

Zum Ersetzen eines Gegners dieselbe GLB-Datei allen drei Modellen zuordnen, der Editor sucht die passende Animation am Namen aus.

![Editor mit dem Reiter Meshes](../images/editor-meshes.jpg)

## GLB-Figuren erzeugen

`cd tools && python3 make_figures.py --nur-modelle` schreibt Runner, Tank und Verteidiger nach `assets/models/`. Der Verteidiger ist noch nicht im Spiel.
