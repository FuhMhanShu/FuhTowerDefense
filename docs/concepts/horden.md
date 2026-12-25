# Horden, Massenvernichtung und Boni

> Status: **in Arbeit**. Schritt 1 ist fertig, die Nächte im Spiel haben noch 8, 12 und 16 Gegner.

Wenige einzelne Zombies machen das Spiel zäh. Künftig kommen ganze Schwärme, und der Spieler bekommt die Mittel, sie reihenweise wegzuräumen.

![300 Zombies stauen sich vor dem Tor in Adorf](../images/vision/konzept-horde.jpg)

*Messlauf im Spiel mit 300 Zombies.*

## Schritte

| Schritt | Inhalt | Stand |
| --- | --- | --- |
| 1 | Messen, Engine schneller machen, Schwarmverhalten | fertig |
| 2 | Nächte mit etwa 60, 120 und 200 Gegnern, stärkere Flächenwaffen, Balance neu | offen |
| 3 | Zombie-Katapult | offen |
| 4 | Wutleiste, Superkräfte, Boni | offen |

## Horde

- **Schwärme:** Die meisten sind schwach und kommen in dichten Pulks. Tanks, Ritter und Werfer bleiben selten und gefährlich.
- **Zombie-Katapult:** beschießt Mauern und Türme von weit hinten und schleudert Zombies über die Mauer. Wilma muss hinaus und es ausschalten.
- **Später:** ein Rammbock fürs Tor, Zombies, die sich an der Mauer auftürmen.

## Massenvernichtung

- **Vorhandenes stärker:** Rollstein, Pulverfass und Katapult räumen ganze Gruppen ab, Pulverfässer lösen Ketten aus.
- **Neu:** Öl und Feuerpfeile, das Feuer springt im Schwarm über.
- **Wilma:** Der Rundumschlag schleudert Zombies weg.

## Boni

- **Serie:** Viele Besiegte kurz hintereinander füllen eine Wutleiste. Ist sie voll, wählt man eine Superkraft: Pfeilhagel, Feuerwalze oder Walkürensturm.
- **Beute im Kampf:** Manche lassen kurze Boni fallen, etwa doppelten Schaden, Frost für alle oder Gold. Wilma muss sie holen.
- **Nach jeder Nacht:** eine von drei Belohnungen.

## Technik

- **Abstand:** `spawnOf()` in `waves.hpp` setzt `SpawnRequest::space`: 1 m, Tank 1,8 m, König 3 m. Den Rest macht die Engine
  ([Mengen und Schwärme](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/game-logic.md#mengen-und-schwärme)).
- **Obergrenze:** 500 Gegner je Nacht in `balance.json`, 512 Figuren gleichzeitig in der Engine.
- **Gemessen** mit Mauern und vier Türmen in Adorf, auf einem Server ohne Grafikkarte: 400 Zombies kosten im Mittel 2,6 ms je Takt, im
  langsamsten 5,1 ms. 16,7 ms wären erlaubt. Wie flüssig das Bild auf echter Hardware ist, muss noch gemessen werden.
