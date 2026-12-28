# Landschaft

![Adorf am Vormittag](../images/adorf.jpg)

- **Plauen:** Die Straße des Tutorials hat eigene Häuser aus Vermessungsdaten: [Am Milmesgrund](milmesgrund.md).
- **Adorf:** Maßstab 1 : 1, 800 m um den Markt ([ADR-005](../adr/005-kartenmassstab.md)), Häuser und Straßen
  aus OpenStreetMap.
- **Vegetation:** 6.000 Bäume, 7.000 Büsche, 44.000 Grasbüschel. Wo sie wachsen, bestimmen Landnutzung,
  Klima und Straßen. Um Basis, Bauplätze, Kisten und Wegpunkte bleiben 10 m frei.
- **Baumarten:** Laubbäume, dazu gruppenweise Fichten (`conifers`, etwa ein Drittel). Im Bild „high“ haben die Kronen echte Blätter und Nadelzweige.
- **Wind:** 5 m/s, bei Regen stärker. Gras biegt sich deutlich, Büsche weniger, Bäume kaum.
- **Ambient Life:** Vögel, Insekten und treibende Blätter am Tag, Glühwürmchen nachts, dazu passende
  Geräusche (Vögel, Grillen, Regen, Wind).

## Felder und Höfe

![Felder bei Elsterberg](../images/felder.jpg)
![Hof bei Adorf](../images/hof.jpg)
![Die Weiße Elster bei Elsterberg, am Ufer Schafe](../images/leben.jpg)

- **Felder:** Weizen, Roggen, Stoppeln mit Garben, Acker, Kohl, Flachs und Blumenwiesen, dazu schmale Streifen wie in der
  Dreifelderwirtschaft. Sie folgen dem Gelände, haben leicht geschwungene Furchen und Ränder, die in die Wiese übergehen.
- **Höfe:** Bauernhäuser, Scheunen, Ställe, Bauerngärten mit Bienenkörben, Heuwagen, Pflug und Egge, Heuhaufen, eine Bockwindmühle.
- **Relief:** Boden, Äcker, Feldwege und Fachwerkbalken sind Texturen mit Parallax und Normal Map, keine Dreiecke.
- **Feldwege:** Von jedem Hof führt ein Weg mit Radspuren zur Straße, von Feldern, Weiden und Mühle zum nächsten Weg. Im
  Hof verbinden sie Haus, Scheune und Stall.
- **Maßstab:** Alles ist in Metern gebaut und an einem Zombie (1,86 m) gemessen: Haustür 2,1 m, Kuh 1,5 m, Bauernhaus 8 m,
  Scheune 9,6 m. Stadthäuser haben Giebel von etwa 6 bis 12 m Breite.
- **Vieh und Bäume:** Kühe, Schafe, Hühner, Weiden mit Tränke, Streuobst, Feldhecken, Vogelscheuchen. Mühle und Vieh bewegen sich.
- **Leben:** Drei Vogelschwärme kreisen über jedem Ort. Kühe und Schafe gehen umher und grasen, Rehe und ein Hirsch stehen am Waldrand.
  In den Straßen sind Bauern, Bäuerinnen und Hunde unterwegs; in der Dämmerung gehen sie heim, morgens kommen sie wieder. Bei
  starkem Regen fliegen keine Vögel. Flüsse tragen Schaumstreifen mit der Strömung, auch im Bild „standard“.
- `tools/farmland.py` verteilt alles auf freie, flache Stellen. Es hält Abstand zu Häusern, Straßen, Flüssen und zum Weg der Horde.
- **Fest oder nicht:** Durch Häuser, Scheunen, Burgen, Ruinen, Zäune, Hecken, Heu und Autos läuft niemand, weder Wilma noch Zombies. Beete, Wäscheleinen und
  Bäume halten niemanden auf (`standing()` in `models.hpp`).
- **Ebene Standplätze:** Türme, Mauern, Gräben, Fallen, Kisten, Gräber und Höfe stehen auf ebenem Boden, Zäune legen sich an den Hang.
  `python3 tools/ground.py` schreibt die Plätze in die Level; nach dem Verschieben eines Platzes noch einmal aufrufen.
- Nur Tiere und Dorfbewohner neu verteilen: `python3 tools/farmland.py osterburg leben`. Modelle dazu in `folk.hpp`.
- Modelle in `farm.hpp`, Listen im Level unter `world.landscape.fields` und `scenery`, Farbstärke unter `colour`.

## Mittelalterliche Stadt

- **Kein Haus wie das andere:** Fachwerk, verbretterte Obergeschosse oder Giebel, Steinhäuser; Ziegel in vier Farbtönen, Schindeln oder Stroh, teils mit
  Krüppelwalm. Stroh liegt fast nur auf frei stehenden Häusern, in den Gassen wäre die Brandgefahr zu groß.

- **Häuser:** Die heutigen Umrisse bestimmen nur, wo Häuser stehen. Die Engine teilt sie in 7 bis 11 m breite
  Grundstücke und baut Fachwerkhäuser mit Steildach, Gauben und vorkragenden Stockwerken. Wände, Balken und
  Dächer sind bewusst krumm und schief, wie in den Konzeptbildern.
- **Kirchen und Schuppen:** St. Michaelis und die anderen Kirchen sind mittelalterlich, Garagen sind Scheunen.
- **Straßen:** helles Natursteinpflaster mit unregelmäßigem Rand.

## Straßen, Wasser, Licht

- **Straßen:** Pflaster mit Relief, Feldwege mit Schotter. Steine größer als echt, sonst flimmern sie aus der
  Strategieansicht.
- **Brücken:** gepflasterte Fahrbahn, Mauerwerk, Fahrbahn auf Straßenhöhe. Der Fluss läuft mindestens 0,9 m darunter.
- **Weiße Elster:** fließt sichtbar von Süd nach Nord. OSM kennt sie hier nur als Fläche,
  `tools/crop_geo.py` macht daraus einen Flusslauf.
- **Licht:** orange Abendsonne, bläulicher Mond, knapp ein Drittel der Fenster leuchtet, Laternen
  flackern (`runtime::Lamp`). Das Freiberger Tor glimmt giftgrün: Dort kommen die Zombies her.

Alle Werte stehen in `levels/adorf.json` unter `world.landscape` und `ambience`. Bedeutung der Felder:
[Engine-Doku](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/levels.md).

## Fackeln und Laternen

![Fackeln und Laternen bei Nacht](../images/nacht-lichter.jpg)

Fackeln stehen am Weg der Horde, Laternen an Straßen und auf den Höfen (`tools/farmland.py`). Das Licht gehört zum Modell
(`ModelMesh::lamp`), eine neue Laterne in `scenery` leuchtet also von selbst. Es ist mit Absicht schwach: Es zeigt den Weg,
der Mond bleibt das Hauptlicht.

## Stimmung

`world.landscape.mood` schaltet einen eigenen Nachbearbeitungsschritt der Engine ein: Nebel in Senken am Abend und in der
Nacht, warme Lichter und kühle Schatten nach Sonnenstand, etwas Schärfe für das Relief, dezent dunklere Ecken.

## Grenzen

- Wind, Gras und Wandrelief gibt es nur im Bild „high“. „standard“ (Raspberry Pi) zeigt einfachere Pflanzen.
- Bäume halten niemanden auf, Zombies laufen hindurch.
- Schatten werfen nur die sechs Lampen nahe der Kamera und nur im Bild „high“.
- Bildrate auf echter Hardware ist nicht gemessen.
