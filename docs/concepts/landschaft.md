# Landschaft: Adorfer Markt

![Tag und Nacht, aus dem Spiel](../images/stand-m2-markt.png)

- **Maßstab 1 : 1**, 800 m um den Markt ([ADR-005](../adr/005-kartenmassstab.md)), Häuser und Straßen
  aus OpenStreetMap, Häuser nach Mittelalter-Regeln der Engine.
- **Vegetation:** 6.000 Bäume, 7.000 Büsche, 44.000 Grasbüschel. Wo sie wachsen, bestimmen Landnutzung,
  Klima und Straßen. Um Basis, Bauplätze, Kisten und Wegpunkte bleiben 10 m frei.
- **Wind:** 5 m/s, bei Regen stärker. Gras biegt sich deutlich, Büsche weniger, Bäume kaum.
- **Ambient Life:** Vögel, Insekten und treibende Blätter am Tag, Glühwürmchen nachts, dazu passende
  Geräusche (Vögel, Grillen, Regen, Wind).

## Straßen, Wasser, Licht (M2.3)

![Links vorher, rechts nachher](../images/m2-3-vorher-nachher.png)

- **Straßen:** Kopfsteinpflaster mit Relief, Feldwege mit Schotter. Steine doppelt so groß wie echt, sonst
  flimmern sie aus der Strategieansicht.
- **Brücken:** gepflasterte Fahrbahn, Mauerwerk, Fahrbahn auf Straßenhöhe.
- **Weiße Elster:** fließt sichtbar von Süd nach Nord. OSM kennt sie hier nur als Fläche,
  `tools/crop_geo.py` macht daraus einen Flusslauf.
- **Licht:** orange Abendsonne, bläulicher Mond, knapp ein Drittel der Fenster leuchtet, Laternen
  flackern (`runtime::Lamp`). Das Freiberger Tor glimmt giftgrün: Dort kommen die Zombies her.

Alle Werte stehen in `levels/adorf.json` unter `world.landscape` und `ambience`. Bedeutung der Felder:
[Engine-Doku](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/levels.md).

## Grenzen

- Wind, Gras und Wandrelief gibt es nur im Bild „high“. „standard“ (Raspberry Pi) zeigt einfachere Pflanzen.
- Bäume halten niemanden auf, Zombies laufen hindurch.
- Weit weg vom Markt fehlt beim Schwenken Gelände: Geladen wird rund um die Spielfigur, nicht um die Kamera.
- Laternen werfen keine Schatten.
- Bildrate auf echter Hardware ist nicht gemessen.
