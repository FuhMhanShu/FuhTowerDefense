# Offenes Vogtland

> Status: **im Spiel**, Ausbau läuft. Das Land lässt sich [zu Fuß](../handbuch/land.md) von Adorf bis Greiz durchqueren. Dazu gibt es die [Reise](../handbuch/reise.md) mit Karte, Hilferufen, gehaltenen und gefallenen Orten und kleinen Dungeons am Weg.

**Ziel ist ein Open-World-Spiel** (27.12.2026): laufen statt nur reisen, Beute überall, jeder Ort bleibt erreichbar.

Das ganze Vogtland ist ein großer Sandkasten, den [Wilma](held.md) frei erkundet. An vielen festen Orten wird verteidigt, und
am Ende der Reise steht **Plauen**.

![Reisekarte im Spiel](../images/reisekarte.jpg)

## So spielt es sich

- **Frei erkunden:** Der Spieler wählt selbst, wohin er zieht. Unterwegs warten Beute, Gräber, Höhlen und [Dungeons](dungeons.md).
- **Feste Anlaufstellen:** Dörfer, Burgen, Mühlen und Brücken sind Orte für den Tower-Defense-Teil. So viele Orte wie möglich sind
  als Level spielbar.
- **Tag und Nacht gelten überall:** Zur Dämmerung sollte Wilma an einem Ort sein, den sie verteidigen kann.
- **Gehaltene Orte müssen gehalten bleiben,** auch ohne Wilma: [Orte halten](orte-halten.md).
- **Rückkehr ist immer möglich,** um auszubauen.
- **Gehaltene Orte sind Stützpunkte:** Sie dienen als Lager, Händler und Startpunkt für weitere Wege.
- **Ziel Plauen:** Die mittelalterliche Altstadt und der Schlossberg bilden das Finale des Grundspiels 1354. Wer mehr Orte gehalten hat, kommt stärker an.

## Anlaufstellen

| Ort | Als Level | Stand |
| --- | --- | --- |
| Am Milmesgrund, Plauen | Straße von heute, [Tutorial](milmesgrund.md) | spielbar |
| Adorf | Marktstadt | spielbar |
| Osterburg in Weida | Burg | spielbar |
| Burgruine Elsterberg | Ruine | spielbar |
| Markneukirchen | [Musikstadt](markneukirchen.md) | spielbar |
| Syrau | Windmühle, Drachenhöhle als [Dungeon](dungeons.md#drachenhöhle-syrau) | [spielbar](syrau.md) |
| Greiz | Oberes Schloss, Elstertal | [spielbar](weitere-orte.md) |
| Oelsnitz | Schloss Voigtsberg; Ahnen-Gruft als Idee | [spielbar](weitere-orte.md) |
| Pöhl | Mittelalterdorf; versunkenes Dorf und Talsperre später | [spielbar](weitere-orte.md) |
| Mylau / Reichenbach | Burg Mylau, Gegenseite des Krieges | [spielbar](weitere-orte.md) |
| Netzschkau / Mylau | Göltzschtalbrücke (2354) | mögliche Fortsetzung |
| Schneckenstein / Grube Tannenberg | fiktiver alter Stollen, späterer Bergwerksdungeon | möglicher DLC/Fortsetzung |
| Burgstein | Ruinen der Wallfahrtskirchen (2026), Ahnenrätsel | mögliche Fortsetzung |
| Schöneck / Klingenthal | Höhenfestung, Bergpass, Arena in späterer Epoche | Idee, spätere Kampagnen |
| Plauen | mittelalterliche Altstadt und Schlossberg, Finale des Grundspiels | [spielbar](weitere-orte.md), Erzählung geplant |

Weitere Orte lassen sich mit dem [Geo-Import](../tutorials/04-geo-import.md) vorbereiten. [Schauplätze](schauplaetze.md) beschreibt Prioritäten, historische Quellen, Epochen und individuelle Mechaniken. Neue Orte sind zunächst optionale Angebote; die Hauptgeschichte bleibt unabhängig davon abschließbar.

## Der Kreislauf

1. **Hilferuf:** Ein Ort bittet um Hilfe. Mehrere rufen zugleich, der Spieler wählt.
2. **Weg:** Unterwegs liegen kleine Dungeons, später freies Land.
3. **Verteidigung:** Fünf Nächte Tower Defense mit eigenem Zustand je Ort.
4. **Folge:** Gehaltene Orte schicken Nachschub, gefallene lassen sich zurückerobern. Die Untoten werden mit jedem Ort und jeder Stufe von Wilma zäher.

## Umsetzung in Stufen

| Stufe | Inhalt | Stand |
| --- | --- | --- |
| 1 | **Reisekarte:** Hilferufe, eigener Zustand je Ort, Nachschub, Dungeons am Weg | im Spiel |
| 2 | **Umland:** geht in Stufe 3 auf | ersetzt |
| 2b | **[Orte auf Dauer halten](orte-halten.md):** Angriffe in der Ferne, Warnung auf der Karte, Rückkehr und Ausbau | offen |
| 3 | **Zusammenhängende Welt:** 84 Abschnitte, Dörfer, Mühlen, 332 Aufträge, Rudel, Truhen. Orte bleiben 1 : 1 und laden hinter ihrem Tor | im Spiel |
| 4 | **Verstreute Quests:** eigene kleine Geschichten mit Entscheidung und Folge, abseits der Wege zu finden | gewünscht (01.01.2027) |
| 5 | **[Dungeons in mehreren Ebenen](dungeons.md#düster-groß-und-unberechenbar):** unterschiedliche Bauarten im ganzen Land, sie füllen sich regelmäßig neu | gewünscht (01.01.2027) |
| 6 | **Dörfer als Schauplätze:** Entdeckte Orte lassen sich betreten, verteidigen und zurückerobern. Welche und wie viele der über 280 Dörfer, ist offen | gewünscht (01.01.2027) |

Die Orte werden getrennt geladen, damit das Spiel auf dem Raspberry Pi läuft: Adorf allein hat gut drei Millionen Dreiecke.

## Das Land

| Frage | Antwort |
| --- | --- |
| Woher? | Echte Höhen (Terrain Tiles) und OpenStreetMap, waagerecht 1 : 8, senkrecht 1 : 4 verkleinert, erzeugt von `tools/make_land.py` |
| Aufbau | 7 × 12 Abschnitte `land-SSZZ` (Spalte, Zeile) mit 640 m Kern und 80 m Rand, der sich mit dem Nachbarn deckt |
| Übergang | 12 m hinter der Kerngrenze an dieselbe Stelle des Nachbarn; er wird ab 170 m vom Mittelpunkt im Hintergrund gebaut |
| Regeln | `land.hpp`, Karte und Ziele in `assets/land.json`, Aufträge in `assets/auftraege.json` |
| Aufträge | 48 für die großen Orte von Hand geschrieben, die übrigen setzt `tools/make_tasks.py` aus Bausteinen zusammen |
| Am Weg | Mühle (`farm.hpp`), Planwagen, Kobelwagen und Pferde (`wagon.hpp`), Tor und Zeichen (`wayside.hpp`) |
| Prüfung | `land_test alle`: Jedes Ziel jedes Abschnitts ist erreichbar, Adorf und Greiz hängen zusammen. `tools/clear_ways.py`: kein Feld und kein Beet auf einem Weg |

**Übergang ohne Knopf:** `Threshold` (`journey.hpp`) löst aus, wenn Wilma bis auf 3,3 m herankommt und vorher mehr als 10 m entfernt war. Draußen ist die Stelle das
Stadttor, im Ort `zombie-spawn`, das Ende der Straße (`LandStop::roadEnd`, beim Start aus dem Level gelesen). `arrivalOnFoot()` wählt die Ankunft: am Straßenende, in den
letzten 60 Sekunden des Tages an der Basis. Den Ladebildschirm zwischen Ort und Land gibt es weiterhin. `land_test orte` prüft die Straßenenden aller 16 Orte.

**Neu erzeugen** (braucht die Rohdaten aus dem Branch `geo/vogtland`): `python3 tools/make_land.py --roh ORDNER`, danach immer `python3 tools/make_tasks.py`.

**Gemessen** (28.12.2026, zwei langsame Kerne ohne Grafikkarte): Der Wechsel dauert 55 bis 100 ms, vorher waren es rund 2 s. Der Nachbar entsteht ab 170 m vom
Mittelpunkt im Hintergrund und liegt beim Übergang schon auf der Grafikkarte, die Musik läuft durch. Dafür braucht das Spiel rund 500 MB mehr Speicher.
MacBook und Raspberry Pi sind noch nicht gemessen. Technik: [Welt aus Abschnitten](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/spiel-schnittstellen.md#welt-aus-abschnitten).

## Technik

| Vorhanden | Fehlt |
| --- | --- |
| `assets/reise.json`: Orte, Straßen und Dungeons am Weg; `tools/new_place.py` legt einen [neuen Ort](../tutorials/05-neuer-ort.md) an | mehr Orte |
| `journey.hpp`: was mitreist und was wartet; geprüft in `tests/journey_test.cpp` | |
| `journeymap.hpp`: Karte als Tafel der Engine (`GameHud::board`), Grund aus `tools/make_map.py` | |
| `tools/make_ways.py`: kleine Dungeons aus Seeds | Dungeons mit eigenen Regeln oder Rätseln |
| Wegsuche über den ganzen Abschnitt (600 × 600 m in 0,07 s) | fahrende Wagen |
| Import echter Orte aus OpenStreetMap und Höhendaten, auch für das ganze Gebiet | Begegnungen unterwegs |

**Neuer Ort:** ein Befehl, kein C++: [Tutorial 5](../tutorials/05-neuer-ort.md). Alte Spielstände laufen weiter, der neue Ort ruft einfach mit.

## Offen

- **Maßstab:** Orte bleiben 1 : 1 ([ADR-005](../adr/005-kartenmassstab.md)). Die Strecken dazwischen müssen kürzer sein als in echt, sonst dauert
  jede Reise Stunden.
- **Epochen:** Grundspiel mit Mittelalter 1354, kurzem Prolog und Epilog in der Gegenwart ([Story](story.md#ablauf)). Bronzezeit und Zukunft sind mögliche [Fortsetzungen](fortsetzungen.md) nach Verkaufserfolg. Spätere Epochen können dieselbe Landschaft mit anderen Bauwerken nutzen.

## Korrekturen: Grenze, Kartensymbole und Abschnittswechsel

- Die Reisekarte benutzt die inverse Mercator-Projektion des Geländes für Wilma, Tore und Aufträge. Der bereits erzeugte Geländestand wurde anhand der 16 Ortsanker kalibriert; neue Generierungen speichern die exakten Projektionsparameter.
- Die Deutschland/Tschechien-Grenze basiert auf dem eigens zugeschnittenen BKG-/geoBoundaries-Datensatz (siehe [CREDITS](../../CREDITS.md)). Der äußere Geländerand sowie die Staatsgrenze begrenzen die Figur; auch Kampfpfade und alte Spielstände werden geprüft. Die Grenze ist eine Spielgrenze, keine amtliche Vermessung.
- `tools/land_border.py` verlegt unzulässige Auftragsanker, Fundorte und den Erlbacher Zugang auf die deutsche Seite, ohne deren IDs und damit Spielstände zu ändern. Nach einer Neugenerierung des Lands das Werkzeug erneut mit der dokumentierten GB-Quelldatei aufrufen und den vollständigen Landtest ausführen. Die tschechische Landschaft darf in der Ferne sichtbar bleiben.
- Beim Wechsel basiert die Vorladeposition auf dem laufenden Navigationspfad. Die gespeicherte Fußposition und Kamera beziehen sich auf denselben Simulationsstand. Der Wechsel lädt weiterhin einen separaten Level; eine vollständig nahtlose Welt ist damit noch nicht garantiert.
