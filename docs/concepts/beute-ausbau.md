# Beute und Ausbau

> Status: **in Arbeit**. Im Spiel: fünf Stufen für Armbrust und Katapult mit [Bauplänen](../handbuch/tuerme.md#stufe-4-und-5). Offen: Richtungen für Frost und Magie, Fallenstufen, Bauteile, Ausrüstung.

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

Heute: Waffe, Rüstung, Tasche. Künftig **acht Plätze**, und man sieht ihr an, was sie trägt.

| Platz | Beispiel | Typische Werte |
| --- | --- | --- |
| Waffe | Schwert, Streitaxt, Speer | Schaden, Tempo, Reichweite |
| Schild oder zweite Klinge | Löwenschild | Schutz oder Schaden |
| Kopf | Flügelhelm | Leben |
| Brust | Kettenhemd | Schutz |
| Hände | Schmiedehandschuhe | Schlagtempo |
| Füße | Botenstiefel | Laufen |
| Amulett | Runenstein | Fähigkeiten laden schneller |
| Tasche | Händlertasche | Beute |

- **Sets nach Gegend:** vier Teile von einem Ort ergeben eine Zusatzwirkung. Weida: Rittertracht. Elsterberg: Baumeister, Türme in ihrer Nähe schießen
  schneller. Markneukirchen: Spielmann, Wut füllt sich schneller. Syrau: Drachenhaut, feuerfest.
- **Einzelstücke** haben einen festen Namen, eine Geschichte und eine Wirkung, die es sonst nicht gibt.
- **Überzähliges** zerlegt sie in Bauteile. So wird aus jedem Fund ein Stück Turm.

## Reihenfolge

1. ✅ **Armbrust und Katapult:** mehr Schützen, fünf Stufen, zwei Richtungen.
2. ✅ **Baupläne** als Beute mit festem Fundort, Anzeige auf der Reisekarte.
3. **Frost und Magie** mit ihren Richtungen, **Fallen** in drei Stufen.
4. **Ausrüstung:** acht Plätze, Tafel mit Figur, Sets, Zerlegen, sichtbar an Wilma.

## Regeln für die Umsetzung

- Alle Zahlen in [`balance.json`](balance.md), Tests wie bisher: Jede Stufe ist besser, jeder Turm behält seine Rolle.
- Das Spiel bleibt ohne Baupläne gewinnbar, nur knapper. Kein Plan darf Pech brauchen.
- Alte Spielstände laden weiter: Drei Stufen und drei Plätze bleiben, was sie waren.
