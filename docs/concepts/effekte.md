# Effekte aus Partikeln

> Status: **im Spiel**.

![Ein Ölfass explodiert](../images/explosion.jpg)

Explosionen, Staub, Gift und Funken kommen aus dem Partikelsystem von FuhGlGraphics. Der Feuerball besteht aus etwa 30 kleinen Wolken: Jede wird als
Kugel aus Rauschen durchleuchtet, glüht zuerst und kühlt zu Rauch ab.

| Effekt | Wo | Teile |
| --- | --- | --- |
| `barrel-blast` | Ölfass | Feuerball, Rauch, Glut, Lichtblitz |
| `oil-fire`, `flames` | Ölgraben, Pfütze, brennende Untote | Qualm und Funken, dazu Flammen: am Öl auf hoher Stufe räumlich mit flimmernder Luft (die vier nächsten), sonst aus Partikeln; an Pfützen und Untoten zusätzlich Flammenzungen als Modell |
| `catapult-hit`, `stone-hit` | Katapult, Rollstein, Werfer | Staubwolke, Brocken |
| `plague-hit` | Seuchenträger platzt | Giftwolke, Spritzer |
| `magic-hit`, `frost-hit` | Türme Magie und Frost | Kern, Druckwelle, Funken, aufsteigende Lichter; Nebel, Reifring, Splitter, Schnee; dazu das Modell |
| `magic-shot`, `frost-shot`, `fire-shot` | hinter Magiekugel, Frostsplitter und Feuerkugel | leuchtender Schweif, Funken, Flocken, Glut, dazu ein Band auf der Flugbahn |
| `sniper-shot` | hinter dem Bolzen des Scharfschützen | dünnes Band |
| `hero-blade` | jeder Hieb von Wilma | Band an der Spitze der Waffe |
| `riss`, `riss-wirbel`, `riss-wirbel-violett` | Riss am [Milmesgrund](milmesgrund.md), solange er offen ist | Nebel am Boden, Giftschein, Funken, zwei kreisende Spuren |
| `riss-auf` | der Riss bricht auf | Wolke, Blitze, Licht |
| `plopp`, `sternchen`, `erdpuff` | [Abgang](gegner.md#abgang) der Besiegten | Wölkchen und Konfetti, Stern, Staub |
| `erd-auf` | Totengräber holt einen Zombie aus dem Boden | Erdbrocken, Staub |
| `hero-hurt` | ein Schlag trifft Wilma | Funken, roter Schimmer |
| `fire-hit` | [Feuerkugeln](../handbuch/tuerme.md#stufe-4-und-5) | Feuerstoß, Glut, Licht |
| `hail-hit`, `roller-hit`, `roller-fire`, `valkyrie-hit`, `bonus-glanz` | [Superkräfte und Boni](horden.md#wut-superkräfte-boni) | Funken, Feuerstoß, Flammenspur, Licht und Federn, Glanz |
| `hero-bolt`, `hero-spark`, `hero-whirl`, `hero-cry`, `hero-circle`, `hero-wind`, `hero-gold` | Fähigkeiten von [Wilma](held.md) | Funken, Druckwelle, Lichtsäule, Luft, Glanz, zusätzlich zum Modell |

## Bänder

![Wilmas Hieb](../images/klingenschwung.jpg)

Ein Band folgt der Bewegung und klingt aus ([Bewegte Spuren](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/effect-definition.md#bewegte-spuren-vfx-c8)).
Für Wilma sitzt ein Haltepunkt `blade` vorn an der Waffe, ein Marker in `heromodel.hpp` startet den Schwung, wenn sie zuschlägt.
Normale Pfeile haben keins: Bei vielen Türmen wären es zu viele, und Einschläge sind wichtiger.

## Ändern

- **Zahlen:** `tools/make_effects.py` anpassen und ausführen. Es schreibt `effects/*.vfx.json` und meldet sie in `project.json` an.
- **Ansehen:** im Editor, Reiter Effekte. Was dort gefällt, in das Werkzeug zurücktragen, sonst überschreibt es der nächste Lauf.
- **Neuer Effekt:** Er heißt wie der `impact` des Angriffs, eine Spur wie dessen `projectile`. Die Engine spielt ihn dann ohne Code
  ([Effekte für Einschläge](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/effect-definition.md#effekte-für-einschläge)).

## Schwache Geräte

**Menge der Partikel** (100, 60, 30 %) macht die Effekte dünner, ohne dass einer fehlt. Das automatische Anpassen senkt sie mit, und die nächsten Effekte und Lichter haben Vorrang ([Effekt-Budget](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/effekt-budget.md)).
Der Schalter **Partikel** im [Grafikmenü](../handbuch/README.md#grafik-einstellen) stellt auf die einfachen Modelle um. Es laufen höchstens 64 Partikelschichten zugleich (Bild „standard“: 32),
alle weiteren Einschläge erscheinen als Modell. Auf dem Raspberry Pi 5 ist noch nicht gemessen.
