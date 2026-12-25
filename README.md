# FuhTowerDefense – Zombies im Vogtland

Ein Tower Defense, das an **echten Orten des Vogtlands** spielt. Tagsüber plünderst und baust du, ab der Dämmerung greifen Untote an:
mit Türmen, Mauern und Fallen hältst du drei Nächte durch.

![Adorf am Vormittag](docs/images/adorf.jpg)

| | |
| --- | --- |
| ![Die Horde an der Palisade](docs/images/angriff.jpg) | ![Der König vor der Mauer](docs/images/koenig.jpg) |
| ![Der Rollstein ist unterwegs](docs/images/rollstein.jpg) | ![Osterburg am Tag und bei Nacht](docs/images/osterburg.jpg) |

*Diese Bilder stammen aus dem Spiel.*

**[Zum Spielhandbuch](docs/handbuch/README.md)**: Gegner, Waffen, Mauern, Fallen, Gebäude und Taktik mit Bildern und Werten.

## Schnellstart

```sh
tools/build.sh                                   # holt die Engine im festgepinnten Stand und baut das Spiel

build/fuh_tower_defense .                        # Tutorial „Am Milmesgrund“ in Plauen, danach Adorf
build/fuh_tower_defense . --level adorf          # gleich nach Adorf
build/fuh_tower_defense . --level osterburg      # Osterburg in Weida
build/fuh_tower_defense . --level elsterberg     # Burgruine Elsterberg

build/fuh_tower_defense . --quality standard     # schwächere Hardware
build/fuh_tower_defense . --benchmark 300        # Bildzeit messen
build/fuh_tower_defense . --editor               # Editor
```

Ruckelt es, spart das Spiel nach wenigen Sekunden von selbst Schatten, Lampen und Bildpunkte. Reicht das nicht: `--savings 3` beginnt gleich
sparsam, `--quality standard` nimmt die einfache Grafik. Der erste Start nach jedem Bauen lädt länger, weil er die Modelle berechnet.

Die wichtigsten Tasten: **B** und **H** wechseln zwischen Bauen und Held, **Linksklick** wählt, baut und schickt den Helden, **T** öffnet Tore, **K** und **L** sind der Skillbaum, **N** startet
die Nacht. Alle Tasten: [Steuerung](docs/handbuch/README.md#steuerung).

## Stand heute

Drei Karten sind einzeln spielbar, das Kampfsystem ist fertig. Es fehlen Kampagne, Speichern und ein fertiges Installationspaket.

| Im Spiel | Fehlt noch |
| --- | --- |
| Adorf und die Straße „Am Milmesgrund“ mit echten Geodaten, Osterburg und Elsterberg frei nachgebaut | echte Geländedaten für die beiden Burgen |
| Held als Spielfigur: läuft auf Klick, kämpft, plündert Kisten, bewachte Gräber und Höhlen, dazu Stufen, Können, Ausrüstung | Drachen und Einzelstücke |
| Gruft unter Adorf als erster Dungeon, Speichern am Tag | Drachenhöhle Syrau, Reisekarte |
| [Klänge und Musik](docs/concepts/audio.md): 64 Ereignisse, acht Stücke, Lautstärke im Menü | gesprochene Texte, echte Aufnahmen für Stimmen |
| Acht Gegner, dazu fünf Kleider für den einfachen Zombie | Zauberer, Zombie-Tiere, Dämonen |
| Armbrust, Katapult, Frost, Magie mit je drei Stufen, Skillbaum | Türme der anderen Epochen |
| Zaun, Palisade, Steinmauer, Tore, Gräben, freie Wegsuche der Horde | |
| Rollstein, Pulverfass, Balkenfalle | |
| Tag, Dämmerung, Nacht, Regen, Gewitter, Laternen und Fackeln mit Schatten | Einfluss des Wetters auf das Spiel |
| Comic-Look mit Relief, Felder, Höfe, Vieh, Wind | Messwerte vom PC und Raspberry Pi 5 |
| [Spielwerte](docs/concepts/balance.md) in `balance.json`, Modelle im Editor änderbar | Superwaffe, Inventar, Spielstand |

**Das Ziel:** Tower Defense trifft Action-Rollenspiel, im ganzen Vogtland frei erkundbar, mit Dungeons und dem Finale in Plauen.

![Konzeptgrafik: Kreislauf aus Abenteuer und Verteidigung](docs/images/vision/konzept-spielkreislauf.jpg)

Wie es weitergeht: [Roadmap](docs/roadmap.md). Wohin es soll: [Vision](docs/VISION.md).

## Projektstruktur

```
FuhTowerDefense/
├── balance.json          # Spielwerte: Kosten, Schaden, Leben, Wellen
├── game.json             # Vorräte und Anzeige
├── project.json          # Projektmanifest
├── levels/               # milmesgrund (Tutorial), adorf, osterburg, elsterberg, gruft
├── prefabs/              # Gegner, Basis, Bauplätze, Burgteile
├── assets/               # Karten und GLB-Figuren
├── *.hpp, main.cpp       # Spielmodul: Regeln und Modelle
├── tools/                # Bauen, Karten, Handbuch-Tabellen, Bilder
├── tests/                # Tests für Daten, Modelle, Werte und Doku
├── engine.commit         # festgepinnter Engine-Stand
└── docs/                 # Handbuch, Tutorials, Technik
```

Mehr dazu: [Dokumentation](docs/README.md) und [Entwickler-Doku](docs/entwickler.md).

## Lizenz

Code, Level und eigene Modelle: [PolyForm Noncommercial 1.0.0](LICENSE), kostenlos für Privatleute, Schulen und andere
nichtkommerzielle Nutzung. Wer damit Geld verdienen will, braucht eine kostenpflichtige Lizenz: [Wer darf was?](LICENSING.md)
Für die Engine gilt dasselbe. Geodaten haben eigene Lizenzen, siehe [Lizenzen und Quellen](CREDITS.md). Kartendaten © OpenStreetMap contributors (ODbL).
Höhendaten: Terrain Tiles (AWS Open Data, Mapzen/Tilezen), u. a.
mit EU-DEM/Copernicus.

Powered by [FuhGameEngine](https://github.com/FuhMhanShu/FuhGameEngine) · [FuhGlGraphics](https://github.com/FuhMhanShu/FuhGlGraphics) by FuhMhanShu
