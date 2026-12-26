# Stilblatt

> Entschieden am 22.12.2026: stilisierter Comic-Look. Seit dem 23.12.2026 dezent mit 40 Prozent Stärke (`--comic 40` ist voreingestellt).

![Haus, Turm und Boden mit Relief](../images/relief.jpg)

## Merkmale

- **Licht:** Helligkeitsstufen (Cel-Shading), warmes Gegenlicht an Kanten zur Sonne
- **Kontur:** dunkle Linien am Umriss; in der Ferne verblassen Innenlinien
- **Farben:** kräftig und flächig, keine Fototexturen. Leuchtfarbe nur für Wichtiges (Augen, Beulen, Kristalle, Feuer)
- **Relief:** Fugen, Maserung, Stroh und Dellen kommen aus Texturen mit Parallax und Normal Map, nicht aus Dreiecken
- **Figuren:** weniger Tusche als die Umgebung, nachts ein heller Rand, damit man sie erkennt
- **Formen:** lesbar auf Entfernung, leicht überzeichnet
- **Maßstab:** 1 Einheit = 1 m, Bezug ist der Zombie mit 1,86 m (geprüft in `tests/models_test.cpp`)

| Bauteil | Maß |
|---|---|
| Turm | Tür 2,1 m, Plattform 6,5 m |
| Palisade | Stämme 26 cm dick, 3 m hoch |
| Steinmauer | Wehrgang 2,9 m, Zinnen 4 m |
| Bauernhaus, Scheune | 8 m, 9,6 m |
| Kuh | 1,5 m |

## Anzeige

![Anzeige beim Bauen und bei Wilma](../images/anzeige.jpg)

Papier, dicke Tusche, harter Schatten, Druckpunkte in der Ecke. Kleine Bilder statt Wörter: Vorräte als Stämmchen, Münzen, Steine und Barren.
Orange heißt Bauen, Blau heißt Wilma, Rot heißt Gefahr. Bilder in `hudart.hpp` (im Code gezeichnet), Inhalt, Farben und Maße in `hud.hpp`, Schrift Comic Relief in `comicfont.hpp`. Die Engine zeichnet
nur, was das Spiel beschreibt; Bilder, Schrift und Stil liegen hier. Schrift neu erzeugen (mit der `.ttf`-Datei von Comic Relief):
`python3 ../FuhGameEngine/tools/make_hud_font.py ComicRelief-Bold.ttf comicfont.hpp towerdefense::comicfont "<Lizenzzeile>"`.

## Technik

Der Comic-Pass kommt aus FuhGlGraphics und läuft im Bild „high“ (ab OpenGL 3.3). Darunter, auch auf dem Raspberry Pi mit OpenGL 3.1, bleibt das
Bild „standard“ ohne Comic-Look und Relief, aber mit Himmel, Dunst, Schatten und Bodenstruktur. Die Leistung auf echter Hardware ist noch nicht gemessen.

## Referenz vom Anfang

![Konzept: CSG-Zombie](../images/vision/modell-zombie-csg.png)

*Konzeptbild, keine Spielszene.*
