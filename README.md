# Call of the Vogt

Ein Action-Rollenspiel mit Tower Defense an **echten Orten des Vogtlands**, unterwegs zur offenen Welt. Das Repository heißt weiter FuhTowerDefense. Tagsüber plünderst und baust du, ab der Dämmerung greifen Untote an:
mit Türmen, Mauern und Fallen hältst du in der Kampagne fünf Nächte je Ort durch. Der [Endlosmodus](docs/concepts/endlosmodus.md) bietet unbegrenzt aufeinanderfolgende Untotenwellen und gehört fest zur Vollversion 1.0.

**Die Geschichte:** Wilma baut auf Mittelaltermärkten Katapulte vor und kennt die Sagen ihrer Heimat seit ihrer Kindheit. Als in ihrer Straße in Plauen ein Riss aufgeht, folgt sie den Stimmen ihrer Ahnen ins Jahr 1354. Ein unheimlicher Hornruf verfolgt sie durch das mittelalterliche Vogtland. Wie es weitergeht: [Story (Spoiler)](docs/concepts/story.md).

**Veröffentlichungsziel:** ein eigenständiges, kostenpflichtiges Mittelalter-Spiel (1354) mit abgeschlossener Kampagne und Finale in Plauen. Der kurze Gegenwartsprolog und Epilog rahmen die Geschichte. Bronzezeit und Zukunft werden erst nach einem erfolgreichen Verkauf als DLCs oder Fortsetzungen erwogen; sie gehören nicht zu Version 1.0. [Fortsetzungsplanung](docs/concepts/fortsetzungen.md).

![Adorf am Vormittag](docs/images/adorf.jpg)

| | |
| --- | --- |
| ![Die Horde an der Palisade](docs/images/angriff.jpg) | ![Der König vor der Mauer](docs/images/koenig.jpg) |
| ![Die Straße Am Milmesgrund](docs/images/milmesgrund.jpg) | ![Der Riss am Morgen nach der ersten Nacht](docs/images/milmesgrund-riss.jpg) |
| ![Der Rollstein ist unterwegs](docs/images/rollstein.jpg) | ![Osterburg am Tag und bei Nacht](docs/images/osterburg.jpg) |

*Diese Bilder stammen aus dem Spiel.*

**[Zum Spielhandbuch](docs/handbuch/README.md)**: Gegner, Waffen, Mauern, Fallen, Gebäude und Taktik mit Bildern und Werten.

**[Spielintro – Prototyp 02](docs/concepts/spielintro.md):** 90 Sekunden stilisierter Motion-Comic „Der Ruf der Ahnen“ mit verschmitzter deutscher Erzählung, neuer Musik und atmosphärischen Effekten. Als nativer dreistufiger Splash-Prototyp eingebunden; noch kein finaler Werbetrailer.

## Schnellstart

```sh
tools/build.sh                                   # holt die Engine im festgepinnten Stand und baut das Spiel

build/fuh_tower_defense .                        # Tutorial „Am Milmesgrund“ in Plauen, danach Adorf
build/fuh_tower_defense . --level adorf          # gleich nach Adorf
build/fuh_tower_defense . --level osterburg      # Osterburg in Weida
build/fuh_tower_defense . --level elsterberg     # Burgruine Elsterberg
build/fuh_tower_defense . --level markneukirchen # Markneukirchen, Stadt der Musikinstrumente

build/fuh_tower_defense . --quality standard     # schwächere Hardware
build/fuh_tower_defense . --benchmark-stages all # Bildzeit in sechs Grafikstufen messen
build/fuh_tower_defense . --editor               # Editor
```

Ruckelt es, spart das Spiel nach wenigen Sekunden von selbst Schatten, Lampen und Bildpunkte. Reicht das nicht: im Menü **Einstellungen → Grafik → Einfache Grafik
(schneller)** einschalten, das ist die Darstellung wie auf dem Raspberry Pi. `--savings 4` beginnt gleich sparsam, `--megapixels 1.3` zeichnet weniger Bildpunkte (sonst höchstens 2,3 Millionen), `--quality standard` nimmt die einfache Grafik. Der erste Start nach jedem Bauen lädt länger, weil er die Modelle berechnet.

Die wichtigsten Tasten: **B** und **H** wechseln zwischen Bauen und Wilma, **Linksklick** wählt, baut und schickt Wilma, **T** öffnet Tore, **K** und **L** sind der Skillbaum, **N** startet
die Nacht. Alle Tasten: [Steuerung](docs/handbuch/README.md#steuerung).

## Stand heute

Spielbar sind das Tutorial in Plauen und danach die [Reise](docs/handbuch/reise.md) durch zehn mittelalterliche Orte bis zum Finale in Plauen, mit [Gesprächen, Glocke und zwei Enden](docs/handbuch/geschichte.md). Dazu kommen die Gruft unter Adorf, die Drachenhöhle unter Syrau und drei Dungeons am Weg. Jeder Ort hat fünf Nächte; gespeichert wird am Tag. Das Kampfsystem ist spielbar, wird aber weiter ausgebaut und ausbalanciert. Die [Balancing-Simulation](docs/concepts/balance.md#s9--erster-spielwert-versuch-magie) vergleicht wiederholt reine und gemischte Turmtaktiken; Magie wird zuerst gezielt angepasst.

Der [Hordensturm](docs/handbuch/hordensturm.md) bietet dazu Nächte ohne Ende an jedem befreiten Ort. Spieltests mit fremden Spielern und fertige Installationspakete fehlen noch. Der aktuelle Entwicklungsstand ist nicht der geplante Verkaufsumfang. [Release-Checkliste 1.0](docs/release-1.0.md).

| Im Spiel | Noch offen / in Arbeit |
| --- | --- |
| [Tutorial](docs/concepts/milmesgrund.md) mit Anleitung Schritt für Schritt; [Story](docs/concepts/story.md) mit Dialogen, [Zwischenszenen](docs/concepts/zwischenszenen.md), Bildtafeln, Nebenaufgabe und Abspann | Visionen und Erinnerungsfunde |
| Adorf, Markneukirchen und die Straße „Am Milmesgrund“ mit echten Geodaten, Osterburg und Elsterberg frei nachgebaut | echte Geländedaten für die beiden Burgen |
| Wilma als Spielfigur: läuft auf Klick, kämpft, plündert Kisten, bewachte Gräber und Höhlen, dazu vier Aspekte mit acht Fähigkeiten und [Ausrüstung](docs/concepts/beute-ausbau.md#wilmas-ausrüstung) mit Inventar, Vergleich, Sets und Einzelstücken, sichtbar an der Figur | eigene Formen für Setteile |
| Reisekarte mit Hilferufen, Nachschub und Zurückerobern; Gruft unter Adorf, Drachenhöhle unter Syrau, drei Dungeons am Weg, Speichern am Tag | freies Umland |
| [Deutsch und Englisch](docs/concepts/texte.md), Wahl im Menü | Lektorat des Englischen durch einen Menschen |
| [Klänge und Musik](docs/concepts/audio.md): fast 200 Ereignisse aus echten Aufnahmen, zehn Stücke, Umgebung je Ort, Lautstärke im Menü | [Hörprüfung](docs/audio-abnahme.md), gesprochene Texte, Chor |
| [Animationen S6.1](docs/concepts/modelle.md#bewegungen-s61): dichtere Wilma-Zyklen und überarbeiteter Standardangriff der Untoten; [Gangbrücken](docs/concepts/modelle.md#gangübergänge-s62) mit neuer Engine; [individuelle Gegnerbewegungen S6.3](docs/concepts/gegner.md#eigene-bewegungen-s63) | Laufzeit-Blending, weitere Figuren, Leistungsmessung |
| [Kampfgefühl S7.1](docs/concepts/balance.md#s71-kritische-nahkampftreffer): Wilmas Nahkampf kann kritisch treffen, mit größerer Schadenszahl und Ausrufezeichen | gerichtete Trefferreaktion, Sichtprüfung |
| [S7.2: Kamerareaktionen](docs/handbuch/README.md#lesen-und-sehen): kurze Reaktion bei kritischen Schlägen, erlittenen Treffern und ausgewählten Zaubern, abschaltbar | Sichtprüfung |
| [S7.3: Trefferpause](docs/concepts/balance.md#s73-trefferpause): 50–65 ms lokale Pose, abschaltbar; keine Spielzeitverzögerung | Sichtprüfung |
| [Belagerungsgeräte](docs/concepts/modelle.md#belagerungsgeräte): 12 Modelle und Aktionsclips im Modellkatalog, passende Klänge | Spielmechanik, Pi-5-Messung und Hörabnahme |
| Acht Gegner, dazu fünf Kleider für den einfachen Zombie | Zauberer, Zombie-Tiere, Dämonen |
| Armbrust, Katapult, Frost, Magie; Armbrust und Katapult mit fünf Stufen, Bauplänen und zwei Ausbaurichtungen | Ausbaurichtungen für Frost und Magie, Fallenstufen |
| Freies Bauen: Türme, Fallen, Zaun, Palisade, Steinmauer, Tore und Gräben; freie Wegsuche der Horde | Balancing, Verteidigung gehaltener Orte in Wilmas Abwesenheit |
| Rollstein, Ölfass, Balkenfalle, Ölgräben und sich ausbreitendes Feuer | weitere Ausbaustufen |
| [Horden](docs/concepts/horden.md) in Pulks, Druckwellen, Zombie-Katapult, [Wut, Superkräfte und Boni](docs/handbuch/wut.md) | Rammbock, Angriffe aus mehreren Richtungen |
| Tag, Dämmerung, Nacht, Regen, Gewitter, Laternen und Fackeln mit Schatten | Einfluss des Wetters auf das Spiel |
| Comic-Look mit Relief, [NPC-Oberflächen und Gesichtsdetails](docs/concepts/modelle.md#npc-details), Felder, Höfe, Vieh, Wind | Visuelle NPC-Abnahme, Messwerte vom PC und Raspberry Pi 5 |
| [Spielwerte](docs/concepts/balance.md) in `balance.json`, Modelle im Editor änderbar | – |

**Animationsentwicklung:** [S6.4-Pilot für den Standardzombie](docs/concepts/gegner.md#animationsübergänge-s64-pilot), nur mit neuer Engine; weitere Gegnertypen und Leistungsabnahme offen.

**Das Ziel:** Tower Defense trifft Action-Rollenspiel im mittelalterlichen Vogtland, mit Dungeons, freier Erkundung und einem eigenständigen Finale in Plauen 1354.

![Konzeptgrafik: Kreislauf aus Abenteuer und Verteidigung](docs/images/vision/konzept-spielkreislauf.jpg)

Wie es weitergeht: [Roadmap](docs/roadmap.md) und [Release-Checkliste 1.0](docs/release-1.0.md). Wohin es soll: [Vision](docs/VISION.md).

## Projektstruktur

```
FuhTowerDefense/
├── balance.json          # Spielwerte: Kosten, Schaden, Leben, Wellen
├── game.json             # Vorräte und Anzeige
├── project.json          # Projektmanifest
├── levels/               # Tutorial, vier Verteidigungsorte, Gruft und drei Weg-Dungeons
├── prefabs/              # Gegner, Basis, Bauplätze, Burgteile
├── audio.json            # Zuordnung der Klänge und Musik
├── assets/               # Karten, Klänge, Musik und GLB-Figuren
├── *.hpp, main.cpp       # Spielmodul: Regeln und Modelle
├── tools/                # Bauen, Karten, Handbuch-Tabellen, Bilder
├── tests/                # Tests für Daten, Modelle, Werte und Doku
├── engine.commit         # festgepinnter Engine-Stand
└── docs/                 # Handbuch, Tutorials, Technik
```

Mehr dazu: [Dokumentation](docs/README.md) und [Entwickler-Doku](docs/entwickler.md).

## Lizenz

Alle Rechte vorbehalten: Das Spiel steht niemandem kostenlos zur Verfügung, jede Nutzung braucht eine bezahlte [Lizenz](LICENSE). [Wer darf was?](LICENSING.md)
Die Engine bleibt unter PolyForm Noncommercial. Geodaten haben eigene Lizenzen, siehe [Lizenzen und Quellen](CREDITS.md). Kartendaten © OpenStreetMap contributors (ODbL).
Höhendaten: Terrain Tiles (AWS Open Data, Mapzen/Tilezen), u. a.
mit EU-DEM/Copernicus. Gelände und Häuser in Plauen: GeoSN, dl-de/by-2-0, Daten verändert.

Powered by [FuhGameEngine](https://github.com/FuhMhanShu/FuhGameEngine) · [FuhGlGraphics](https://github.com/FuhMhanShu/FuhGlGraphics) by FuhMhanShu
