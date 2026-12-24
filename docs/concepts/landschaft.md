# Landschaft: Adorfer Markt

![Tag und Nacht, aus dem Spiel](../images/stand-m2-markt.png)

- **Maßstab 1 : 1**, 800 m um den Markt ([ADR-005](../adr/005-kartenmassstab.md)), Häuser und Straßen
  aus OpenStreetMap.
- **Vegetation:** 6.000 Bäume, 7.000 Büsche, 44.000 Grasbüschel. Wo sie wachsen, bestimmen Landnutzung,
  Klima und Straßen. Um Basis, Bauplätze, Kisten und Wegpunkte bleiben 10 m frei.
- **Wind:** 5 m/s, bei Regen stärker. Gras biegt sich deutlich, Büsche weniger, Bäume kaum.
- **Ambient Life:** Vögel, Insekten und treibende Blätter am Tag, Glühwürmchen nachts, dazu passende
  Geräusche (Vögel, Grillen, Regen, Wind).

## Felder und Höfe

![Oben Felder bei Elsterberg, unten die Osterburg, aus dem Spiel](../images/felder.png)

- **Felder:** Weizen, Roggen, Stoppeln mit Garben, Acker, Kohl, Flachs und Blumenwiesen, dazu schmale Streifen wie in der
  Dreifelderwirtschaft. Sie folgen dem Gelände, haben leicht geschwungene Furchen und Ränder, die in die Wiese übergehen.
- **Höfe:** Bauernhäuser, Scheunen, Ställe, Bauerngärten mit Bienenkörben, Heuwagen, Pflug und Egge, Heuhaufen, eine Bockwindmühle.
- **Vieh und Bäume:** Kühe, Schafe, Hühner, Weiden mit Tränke, Streuobst, Feldhecken, Vogelscheuchen. Mühle und Vieh bewegen sich.
- `tools/farmland.py` verteilt alles auf freie, flache Stellen. Es hält Abstand zu Häusern, Straßen, Flüssen und zum Weg der Horde.
  Die Teile sind nur Kulisse: keine Kollision, kein Einfluss auf die Wege.
- Modelle in `farm.hpp`, Listen im Level unter `world.landscape.fields` und `scenery`, Farbstärke unter `colour`.

## Mittelalterliche Stadt

![Oben links vorher, oben rechts nachher, unten Überblick und Nacht](../images/m2-mittelalter.png)

- **Häuser:** Die heutigen Umrisse bestimmen nur, wo Häuser stehen. Die Engine teilt sie in 7 bis 11 m breite
  Grundstücke und baut Fachwerkhäuser mit Steildach, Gauben und vorkragenden Stockwerken. Wände, Balken und
  Dächer sind bewusst krumm und schief, wie in den Konzeptbildern.
- **Kirchen und Schuppen:** St. Michaelis und die anderen Kirchen sind mittelalterlich, Garagen sind Scheunen.
- **Straßen:** helles Natursteinpflaster mit unregelmäßigem Rand.

## Straßen, Wasser, Licht (M2.3)

![Links vorher, rechts nachher](../images/m2-3-vorher-nachher.png)

- **Straßen:** Pflaster mit Relief, Feldwege mit Schotter. Steine größer als echt, sonst flimmern sie aus der
  Strategieansicht.
- **Brücken:** gepflasterte Fahrbahn, Mauerwerk, Fahrbahn auf Straßenhöhe. Der Fluss läuft mindestens 0,9 m darunter
  ([Bild](../images/bruecke-weisse-elster.png)).
- **Weiße Elster:** fließt sichtbar von Süd nach Nord. OSM kennt sie hier nur als Fläche,
  `tools/crop_geo.py` macht daraus einen Flusslauf.
- **Licht:** orange Abendsonne, bläulicher Mond, knapp ein Drittel der Fenster leuchtet, Laternen
  flackern (`runtime::Lamp`). Das Freiberger Tor glimmt giftgrün: Dort kommen die Zombies her.

Alle Werte stehen in `levels/adorf.json` unter `world.landscape` und `ambience`. Bedeutung der Felder:
[Engine-Doku](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/levels.md).

## Grenzen

- Wind, Gras und Wandrelief gibt es nur im Bild „high“. „standard“ (Raspberry Pi) zeigt einfachere Pflanzen.
- Bäume halten niemanden auf, Zombies laufen hindurch.
- Laternen werfen keine Schatten.
- Bildrate auf echter Hardware ist nicht gemessen.
