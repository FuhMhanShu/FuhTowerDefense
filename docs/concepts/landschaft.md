# Landschaft: Adorfer Markt

![Tag und Nacht, aus dem Spiel](../images/stand-m2-markt.png)

- **Maßstab 1 : 1**, 800 m um den Markt ([ADR-005](../adr/005-kartenmassstab.md)), Häuser und Straßen
  aus OpenStreetMap, Häuser nach Mittelalter-Regeln der Engine.
- **Vegetation:** 6.000 Bäume, 7.000 Büsche, 44.000 Grasbüschel. Wo sie wachsen, bestimmen Landnutzung,
  Klima und Straßen. Um Basis, Bauplätze, Kisten und Wegpunkte bleiben 10 m frei.
- **Wind:** 5 m/s, bei Regen stärker. Gras biegt sich deutlich, Büsche weniger, Bäume kaum.
- **Ambient Life:** Vögel, Insekten und treibende Blätter am Tag, Glühwürmchen nachts, dazu passende
  Geräusche (Vögel, Grillen, Regen, Wind).

Alle Werte stehen in `levels/adorf.json` unter `world.landscape` und `ambience`. Bedeutung der Felder:
[Engine-Doku](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/levels.md).

## Grenzen

- Wind, Gras und Wandrelief gibt es nur im Bild „high“. „standard“ (Raspberry Pi) zeigt einfachere Pflanzen.
- Bäume halten niemanden auf, Zombies laufen hindurch.
- Flüsse und Teiche werden noch nicht als Wasser gezeichnet.
- Bildrate auf echter Hardware ist nicht gemessen.
