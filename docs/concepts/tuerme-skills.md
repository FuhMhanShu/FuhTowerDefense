# Türme & Skill-System

> Status: Armbrust, Katapult, Frost und Magie mit je drei Stufen und der Skillbaum sind **im Spiel**. Die Türme der anderen
> Epochen sind geplant.

![Oben Katapult Stufe 3 und Frost Stufe 2, Stein im Flug; unten Einschlag und verlangsamte Zombies](../images/m4-tuerme.png)

**So geht es:** Bauplatz anklicken, **B** wechselt die Turmart, nochmal klicken baut. Weitere Klicks bauen bis Stufe 3 aus.
Es gibt fünf Bauplätze. Zombies gehen um einen Turm herum.

| Turm | Stufe | Gold | Schaden | alle (s) | Reichweite (m) | Umkreis (m) | Bremst |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Armbrust | 1 / 2 / 3 | 100 / 80 / 120 | 1 / 1,5 / 2,2 | 1 / 0,85 / 0,7 | 18 / 19 / 21 | – | – |
| Katapult | 1 / 2 / 3 | 140 / 110 / 160 | 3 / 5 / 8 | 3,5 / 3,3 / 3 | 26 / 28 / 30 | 2,6 / 2,9 / 3,3 | – |
| Frost | 1 / 2 / 3 | 90 / 80 / 120 | 0,4 / 0,7 / 1,2 | 1,6 / 1,5 / 1,4 | 15 / 16 / 18 | 1,8 / 2,2 / 2,7 | 40 / 50 / 60 % |
| Magie | 1 / 2 / 3 | 160 / 130 / 180 | 10 / 17 / 28 | 2 / 1,9 / 1,8 | 20 / 22 / 24 | – | – |

- **Armbrust:** stark gegen Einzelne.
- **Katapult:** trifft Gruppen und zielt voraus, aber nichts näher als 7 m. Lohnt vor Mauern und Toren.
- **Frost:** nimmt zuerst Gegner, die noch nicht gebremst sind. Gebremste schimmern blau. Mehrere Türme bremsen nicht stärker.
- **Magie:** nimmt immer den stärksten Gegner in Reichweite, gut gegen Tanks und den König. Jeder Schuss kostet 20, 24 oder 28
  Mana. Alle Magie-Türme teilen sich 100 Mana, je Sekunde kommen 3 dazu. Ist es leer, warten sie. Das HUD zeigt den Stand.

![Magie-Turm, Geschoss und Einschlag](../images/m4-magie.png)

**Taktiken** im automatischen Spiel über drei Nächte (mit [Werfern und König](gegner.md)):

| Taktik | Ergebnis |
| --- | --- |
| Katapult und Frost hinter Zäunen | gewonnen, 19 von 20 Leben |
| Katapult und Frost ohne Mauern | gewonnen, 14 |
| Ausgebaute Magie mit Armbrust ohne Mauern | gewonnen, 14 |
| Vier Armbrüste, zwei ausgebaut, ohne Mauern | gewonnen, 10 |
| Zwei Armbrüste ohne Ausbau | verloren |

**Werte ändern:** [`balance.json`](balance.md). Modelle: `weapons.hpp` (Katapult, Kristall, Geschosse, Einschläge) und `tower.hpp`.

## Geplante Türme

| Turm | Epoche | Effekt |
| --- | --- | --- |
| Streitwagen | Antike | Beweglich |
| Laser | Zukunft | Durchschlagend |

## Skillbaum

**K** blättert durch drei Zweige, **L** lernt die gezeigte Stufe. Sie gilt sofort für alle Türme, auch für später gebaute. Ein
Klick in die Welt schließt die Anzeige.

![Nach der ersten Nacht: Schaden Stufe 1 gelernt](../images/m4-skillbaum.png)

| Zweig | Stufe 1 / 2 / 3 |
| --- | --- |
| Schaden | +20 / 40 / 60 % |
| Reichweite | +8 / 16 / 25 % |
| Spezial, Armbrust | lädt 8 / 16 / 25 % schneller |
| Spezial, Katapult | Umkreis +25 / 50 / 80 % |
| Spezial, Frost | bremst +5 / 10 / 15 Prozentpunkte |
| Spezial, Magie | 15 / 30 / 45 % weniger Mana |

- **Preis:** 1, 1 und 2 Skillpunkte je Stufe, 12 für alles.
- **Punkte:** 1 je überstandener Nacht, 1 je Werfer und Tank, 2 für den König. Mehr als 11 gibt es nicht, du musst also wählen.
  Durchgebrochene Gegner geben nichts.

| Taktik im automatischen Spiel | ohne Skills | mit Skills |
| --- | --- | --- |
| Vier Armbrüste, zwei ausgebaut, Zweig Schaden | 10 von 20 Leben | 16 |
| Katapult und Frost, Zweig Schaden oder Spezial | 14 | 16 |

**Werte ändern:** [`balance.json`](balance.md), auch die Punkte je Gegner.
