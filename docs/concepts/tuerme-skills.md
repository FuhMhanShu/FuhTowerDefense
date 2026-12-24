# Türme & Skill-System

> Status: Armbrust, Katapult und Frost mit je drei Stufen sind **im Spiel**. Magie, Skillbaum und die anderen Epochen
> sind geplant.

![Oben Katapult Stufe 3 und Frost Stufe 2, Stein im Flug; unten Einschlag und verlangsamte Zombies](../images/m4-tuerme.png)

**So geht es:** Bauplatz anklicken, **B** wechselt die Turmart, nochmal klicken baut. Weitere Klicks bauen bis Stufe 3 aus.
Es gibt fünf Bauplätze. Zombies gehen um einen Turm herum.

| Turm | Stufe | Gold | Schaden | alle (s) | Reichweite (m) | Umkreis (m) | Bremst |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Armbrust | 1 / 2 / 3 | 100 / 80 / 120 | 1 / 1,5 / 2,2 | 1 / 0,85 / 0,7 | 18 / 19 / 21 | – | – |
| Katapult | 1 / 2 / 3 | 140 / 110 / 160 | 3 / 5 / 8 | 3,5 / 3,3 / 3 | 26 / 28 / 30 | 2,6 / 2,9 / 3,3 | – |
| Frost | 1 / 2 / 3 | 90 / 80 / 120 | 0,4 / 0,7 / 1,2 | 1,6 / 1,5 / 1,4 | 15 / 16 / 18 | 1,8 / 2,2 / 2,7 | 40 / 50 / 60 % |

- **Armbrust:** stark gegen Einzelne.
- **Katapult:** trifft Gruppen und zielt voraus, aber nichts näher als 7 m. Lohnt vor Mauern und Toren.
- **Frost:** nimmt zuerst Gegner, die noch nicht gebremst sind. Gebremste schimmern blau. Mehrere Türme bremsen nicht stärker.

**Taktiken** im automatischen Spiel über drei Nächte (mit [Werfern und König](gegner.md)):

| Taktik | Ergebnis |
| --- | --- |
| Katapult und Frost hinter Zäunen | gewonnen, 19 von 20 Leben |
| Katapult und Frost ohne Mauern | gewonnen, 14 |
| Vier Armbrüste, zwei ausgebaut, ohne Mauern | gewonnen, 10 |
| Zwei Armbrüste ohne Ausbau | verloren |

**Werte ändern:** `towers.hpp`. Modelle: `weapons.hpp` (Katapult, Kristall, Geschosse, Einschläge) und `tower.hpp`.

## Geplante Türme

| Turm | Epoche | Effekt |
| --- | --- | --- |
| Magie | Mittelalter | Hoher Schaden, Mana-Kosten |
| Streitwagen | Antike | Beweglich |
| Laser | Zukunft | Durchschlagend |

## Skillbaum

3 Zweige (Schaden, Reichweite, Spezial) mit je 3 Stufen. Skillpunkte geben Elite-Gegner und Bosse.
