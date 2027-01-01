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

## Belagerungsgeräte

Die vier Geräte in `siegemodels.hpp` sind eigenständige **Modell- und Klangbausteine**,
noch keine spielbaren Einheiten. Das vorhandene Zombie-Katapult bleibt unverändert.
Der Modellursprung sitzt auf dem Boden, die Vorderseite zeigt nach −Z.

| Gerät | Stufe 1 | Stufe 2 | Stufe 3 | Aktionsclip |
| --- | --- | --- | --- | --- |
| Blide | freies A-Gestell, beweglicher Arm und Gegengewicht | höheres Gestell, verstärktes Gegengewicht | Eisenlager und Winde | Wurfarm und Schleuder schwingen, Gegengewicht hängt frei |
| Rammbock | fahrbares offenes Gestell | geneigtes Holzdach und Verstrebung | Eisenverkleidung, Reifräder und Seitenschutz | Balken und Aufhängungen stoßen vor und zurück |
| Sturmleiter | hölzerne Holme und Sprossen | längere Leiter, Eisenbeschläge | weitere Sprossen und Querbeschläge | Leiter richtet sich um den Fußpunkt auf |
| Schutzwand | stehender Brettschirm auf Kufen | größere Fläche mit Stoffbespannung | Eisenbeschläge an Oberkante und Querleiste | Schirm neigt sich nach vorn und zurück |

**Modell-API:** `belagerung-<gerät>-<1|2|3>` (IDs: `blide`, `rammbock`, `sturmleiter`,
`schutzwand`), dazu jeweils `-aktion` als 16 vorberechnete Einzelbilder. Bild 0
und 15 sind die Ruhepose. Die Clips bewegen nur das Modell; sie erzeugen keine
Geschosse, Treffer, Kollisionen, Ressourcen, Gegner oder Regeln. Kein automatischer
Klangtrigger; dafür stehen die [Klangereignisse](audio.md#belagerungsgeräte) bereit.

| Gerät | Dreiecke pro Bild (Stufe 1 / 2 / 3) |
| --- | ---: |
| Blide | 220 / 268 / 328 |
| Rammbock | 696 / 768 / 984 |
| Sturmleiter | 264 / 360 / 444 |
| Schutzwand | 108 / 120 / 144 |

Alle 24 Katalogeinträge bleiben unter 1.200 Dreiecken je Bild und die gesamten
Vertex- und Indexrohdaten brauchen rund 5,85 MiB. Brettfugen, Maserung und
Eisenstruktur kommen wie bei anderen Modellen aus den bestehenden Relieftexturen.
Eine FPS-Messung auf dem Raspberry Pi 5 steht aus.

**Prüfen:** `cmake --build build --target siegemodels_test && build/siegemodels_test`
prüft Stufen, Materialanker, Bewegung, Bodenkontakt, Indizes, Geometriebudget
und Speicherbedarf. Die Studio-Reihen erzeugt
`python3 tools/make_images.py belagerung` (vier Geräte, jeweils Stufen 1 bis 3
von links nach rechts).

### Studio-Aufnahmen

Echte Spielbilder (hohe Grafikqualität, Linux/EGL mit Software-Rendering),
jeweils Stufe 1, 2 und 3 von links nach rechts:

![Blide: alle drei Baustufen](../images/belagerung-blide.jpg)
![Rammbock: alle drei Baustufen](../images/belagerung-rammbock.jpg)
![Sturmleiter: alle drei Baustufen](../images/belagerung-sturmleiter.jpg)
![Schutzwand: alle drei Baustufen](../images/belagerung-schutzwand.jpg)

**Herkunft/Prüfstatus (2027-01-01, Basis 9bdd671):** eigenständig erstellte
Modellgeometrie mit unveränderten Primitiven, Materialankern und vorberechneten
Posen der gepinnten Grafik-/Engine-Versionen. Routineänderung ohne neues
technisches Verfahren; daher keine gesonderte Patentrecherche. Keine neuen
externen Assets, Abhängigkeiten oder Lizenzänderungen. Die Klangereignisse
verweisen ausschließlich auf bereits katalogisierte Aufnahmen
(`tools/audio/herkunft.json`, [CREDITS](../../CREDITS.md)).
Die kommerzielle Freigabe und Prüfung der bestehenden Engine-Lizenzen bleiben
wie bisher beim Eigentümer ([LICENSING](../../LICENSING.md)); dies ist keine FTO-Freigabe.

## Bewegungen (S6.1)

Wilmas Skelett wird wie bisher beim Start in fertige Mesh-Bilder umgerechnet. Die
gemeinsame Clip-Beschreibung in `heromodel.hpp` bestimmt die Phasen für Netz und
Ausrüstung gleichermaßen.

| Bewegung | Bisherige Bilder | Neue Bilder |
| --- | ---: | ---: |
| Laufen | 16 | 32 |
| Ruhe | 10 | 20 |
| Angriff | 12 | 24 |
| Sterben | 10 | 20 |

Schleifen enthalten das abschließende, identische Bild nicht doppelt. Der einmalige
Sturz enthält dagegen die Endpose. Wilmas Schlag beginnt am Treffer, schwingt aus,
erreicht bei 40 % die Bereitschaftspose und holt zum nächsten Treffer aus. Der
Sturz beginnt in ihrer eigenen Ruhepose. Der gemeinsame Standardangriff der Untoten
holt aus, trifft bei etwa 72 % der Phase und kehrt in die Ausgangspose zurück.
Die bisherigen Bildzahlen der Horde bleiben erhalten; Schaden, Schlagdauer und
Spielwerte ändern sich nicht.

`tests/animation_test.cpp` prüft Zyklusgrenzen, Schlüsselposen, kleinere
Gelenksprünge gegenüber der gröberen Abtastung derselben Bewegung, identische
Netztopologie, Dreiecksbudgets und die elf Ausrüstungshaltepunkte. Die zusätzlichen
Wilma-Bilder benötigen mehr vorberechnete Mesh-Daten. Eine Messung auf Zielhardware
mit 200 Gegnern steht noch aus. Zustandsübergreifende Übergänge, Zwischenbilder
zur Laufzeit, IK und ein Vergleichsfilm gehören zu den offenen S6-Arbeiten.

![Wilma und Untote im Kampf in Adorf (Standard-Grafikprofil)](../images/s6-kampf.jpg)

**Herkunft:** eigene Anpassung vorhandener Posen, Phasen und Abtastung; dieselbe
Mesh-Erzeugung und Rendertechnik wie zuvor, keine fremden Assets oder neuen
Abhängigkeiten. Routineänderung gemäß AGENTS.md, kein neues Animationsverfahren
und keine kommerzielle Freigabe.

## Gangübergänge (S6.2)

Wilma erhält acht feste Ganganker (alle 4 der 32 Gangbilder) und je sechs
vorbereitete Brückenbilder von ihrer Ruhepose zum jeweiligen Anker. Beim Anlaufen
wird die erste Brücke vorwärts abgespielt, beim Anhalten die zur nächstliegenden
Gangphase rückwärts. Ein neuer Laufbefehl während des Anhaltens dreht die
Abspielrichtung derselben Brücke um. Anschließend beginnt der normale Clip exakt
an seinem Endpunkt; Netz und Ausrüstung nutzen dieselbe Pose. Dauer: 0,18 s.

Die Brücken sind eine Erweiterung der bisherigen Modell-Aufbereitung mit
vorhandenen Gelenktransformationen und Core-Mathematik. Es gibt keine automatische
Mesh-Interpolation zur Laufzeit. Beim Wechsel zur nächsten Gangphase kann ein
Restposensprung von bis zu zwei Gangbildern entstehen; der Ausschlag des Atems
beim Anlaufen ist ebenfalls nicht vollständig abgeglichen. Angriff und Tod bleiben
direkt an die Spielereignisse gekoppelt. Die Horde erhält keine weiteren Bilder
oder Zeichenaufrufe. 48 zusätzliche Mesh-Bilder werden für Wilma vorbereitet;
eine Messung der Ladezeit, des Speichers und der Bildzeiten auf Zielhardware fehlt.

![Wilma nach einem Laufbefehl in Adorf (Standard-Grafikprofil)](../images/s62-anlaufen.jpg)

Die Funktion wird nur mit einer Engine aktiviert, die
`FUHGAME_HERO_LOCOMOTION` bereitstellt; mit dem bisherigen Pin spielt das Spiel
die bisherigen Clips ab. Der Engine-Pin enthält die S6.2- und S6.4-Erweiterungen.
`tests/animation_test.cpp` vergleicht Netz- und Ausrüstungsendpunkte aller acht
Brücken mit dem Gang- und Ruheclip. Das Laufzeit-Blending aller Figuren und der
200-Gegner-Vergleich bleiben offen. Eigene Posen, keine fremden Assets oder neuen
Abhängigkeiten, keine kommerzielle Freigabe.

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
