# Beute und Ausbau

> Status: **in Arbeit**. Im Spiel: fünf Stufen für Armbrust und Katapult mit [Bauplänen](../handbuch/tuerme.md#stufe-4-und-5). Dazu [Ausrüstung](#wilmas-ausrüstung) mit acht Plätzen. Offen: Richtungen für Frost und Magie, Fallenstufen, Bauteile.

Looten soll sich lohnen. Darum entscheidet Beute, **was** man bauen und tragen kann, Gold und Material nur, **wie viel**.

## Drei Arten Beute

| Beute | Wofür | Woher |
| --- | --- | --- |
| **Baupläne** | schalten Stufe 4 und 5 von Türmen und Stufe 2 und 3 von Fallen frei, für alle Orte, für immer | Bosse, Dungeons, letzte Nacht eines Ortes. Jeder Plan hat einen festen Fundort |
| **Ausrüstung** | macht Wilma stärker, zufällige Werte | überall, weiter draußen besser |
| **Bauteile** (Zahnräder, Sehnen, Schwefel) | bezahlen die hohen Stufen | Werkstätten, Burgen, starke Gegner |

## Türme: fünf Stufen

Stufe 1 bis 3 bleiben, sehen aber künftig nach mehr aus. Mit Stufe 4 wählt man **eine von zwei Richtungen**, Stufe 5 vollendet sie.

| Turm | Stufe 1 bis 3 | Richtung A | Richtung B | Stand |
| --- | --- | --- | --- | --- |
| **Armbrust** | ein, zwei, drei **Schützen** auf der Plattform, jeder zielt für sich | **Salve:** fünf Schützen | **Scharfschütze:** Bolzen durchschlägt eine ganze Reihe | im Spiel |
| **Katapult** | größere Steine | **Feuerkugeln:** brennende Pfütze, Feuer springt über | **Hagelschlag:** Stein zerspringt in sechs bis acht Brocken | im Spiel |
| **Frost** | größerer Umkreis | **Eisgefängnis:** friert Getroffene kurz ganz ein | **Splittereis:** Gefrorene platzen beim Tod | offen |
| **Magie** | mehr Schaden | **Kettenblitz:** springt auf vier weitere | **Bannkreis:** schwächt alles im Umkreis, auch den König | offen |

### So ist es gebaut

- **Werte:** `towers.hpp` (`TowerPath`, `levelOf`), Zahlen in [`balance.json`](balance.md) unter `volley`, `sniper`, `firebomb` und `hail`.
- **Baupläne:** `plans.hpp` nennt je Richtung Level und Fundort, immer den hintersten (`lair-3`). Ein neuer Plan ist eine Zeile. Wer einen Dungeon vor
  dieser Fassung geleert hat, bekommt den Plan beim Laden.
- **Schützen, Durchschlag, Brocken und Bodenfeuer** sind Felder von `runtime::Attacker` in der Engine.
- **Gemessen** in Adorf, Nacht 3, ein einziger Turm in der Mitte, sonst nichts gebaut, nach 200 Sekunden:

| Turm | Durchgebrochen | Leben des Ortes |
| --- | --- | --- |
| Armbrust Stufe 3 | 25 | 19 |
| Salve Stufe 4 / 5 | 0 / 1 | 50 / 49 |
| Scharfschütze Stufe 5 | 0 | 50 |
| Katapult Stufe 3 | 27 | 19 |
| Feuerkugeln Stufe 4 / 5 | 6 / 2 | 44 / 48 |
| Hagelschlag Stufe 4 / 5 | 7 / 3 | 43 / 47 |

## Fallen: drei Stufen

| Falle | Stufe 2 | Stufe 3 |
| --- | --- | --- |
| **Rollstein** | Eisenbänder: rollt weiter, bremst weniger ab | rollt brennend und zündet Ölgräben an |
| **Ölfass** | größere Pfütze | drei Fässer mit Kettenzündung |
| **Balkenfalle** | Eisenspitzen, mehr Umdrehungen | löst von selbst aus, sobald ein Pulk da ist |
| **Ölgraben** | brennt zweimal je Nacht | klebt: Brennende laufen langsamer |

## Wilmas Ausrüstung

Im Spiel. Bedienung und alle Tabellen: [Handbuch](../handbuch/held.md#ausrüstung).

![Inventar mit Vergleich](../images/held-ausruestung.jpg)

- **Acht Plätze, 25 Grundtypen.** Jeder Grundtyp hat eine Stärke, schwere Stücke einen Nachteil. So gibt es selten ein „immer besser“: Der Turmschild
  schützt am meisten, macht aber langsam.
- **Vergleich statt Rechnen.** Die Tafel zeigt nicht die Zahlen des Stücks, sondern was sich an Wilma ändert, samt Aspekten, Sets und Obergrenzen.
  Vorteile stehen oben, Nachteile unten, das Urteil in einem Satz darunter.
- **Sets nach Gegend, Einzelstücke mit Wirkung.** Setteile kommen nur aus dem eigenen Ort, damit sich eine Reise dorthin lohnt.
- **Man sieht es.** Jedes Stück ist ein eigenes 3D-Modell, das Wilma in der Welt und im Inventar trägt. Episches, Setteile und Einzelstücke schimmern.
  Wächter an Gräbern und in Höhlen tragen dieselben Modelle, auf ihre Größe gestreckt.
- **Noch offen:** Eigene Formen für Setteile und Einzelstücke, bisher sehen sie aus wie ihr Grundtyp; Überzähliges in Bauteile zerlegen statt verkaufen; Türme schießen neben dem Baumeister schneller.

### So ist es gebaut

- **`items.hpp`:** Plätze, Grundtypen, Einzelstücke, Sets, Funde und die Fächer der Tasche. Ein neues Stück ist eine Zeile, sein Bild `item-<Grundtyp>`
  rechnet `itemshots.hpp` beim Start aus dem Modell in `worn.hpp` (`itemShot()` wählt den Blickwinkel). Ohne Modell, heute nur bei den Stiefeln, gilt das
  gemalte Bild aus `itemart.hpp`. **`gear.hpp`:** tragen, tauschen, verkaufen und `compareGear()`. **`inventory.hpp`:** beschreibt die Tafel.
- **`worn.hpp`:** die 3D-Modelle der Stücke und die Haltepunkte der Figuren. `reference()` ist das Grundmaß (Wilma), `measured()` misst jede andere Figur
  am selben Skelett aus. Ein neuer Held braucht nur seine Maße, dann passt ihm alles.
- **Engine:** Haltepunkte und Strecken stehen in „Tragen“ (`docs/concepts/tragen.md` in FuhGameEngine). `GameHud::inventory` zeichnet Figur, Fächer und Vergleichskarte für jedes Spiel.
- **Alte Spielstände** behalten ihre drei Stücke. Ohne Grundtyp werden sie Schwert, Kettenhemd und Lederbeutel.

### Balance

Mit acht statt drei Plätzen bringt jedes Stück weniger als früher. Gemessen in `tests/growth_test.cpp`, immer das Beste aus allen Funden, ohne Aspekte:

| Stufe | Funde | Schaden | Zähigkeit (Leben und Schutz) |
| --- | --- | --- | --- |
| 3 | 8 | × 1,4 | × 1,4 |
| 8 | 30 | × 1,6 | × 1,8 |
| 14 | 80 | × 1,8 | × 2,5 |
| 20 | 200 | × 2,3 | × 2,8 |

Die Funde wachsen mit Wilmas Stufe so langsam, dass Türme die Nacht weiter entscheiden. Der höchste Schutz sinkt von 65 auf 60 %.

## Reihenfolge

1. ✅ **Armbrust und Katapult:** mehr Schützen, fünf Stufen, zwei Richtungen.
2. ✅ **Baupläne** als Beute mit festem Fundort, Anzeige auf der Reisekarte.
3. **Frost und Magie** mit ihren Richtungen, **Fallen** in drei Stufen.
4. ✅ **Ausrüstung:** acht Plätze, Tafel mit Figur und Vergleich, Sets, Einzelstücke, sichtbar an Wilma und Wächtern. Offen: Zerlegen, eigene Formen für Sets.

## Regeln für die Umsetzung

- Alle Zahlen in [`balance.json`](balance.md), Tests wie bisher: Jede Stufe ist besser, jeder Turm behält seine Rolle.
- Das Spiel bleibt ohne Baupläne gewinnbar, nur knapper. Kein Plan darf Pech brauchen.
- Alte Spielstände laden weiter: Was schon da war, bleibt.
