# Stilblatt

> Status: **entschieden** am 22.12.2026: stilisierter Comic-Look wie beim CSG-Zombie.
> Am 23.12.2026 auf 40 Prozent abgeschwächt (`--comic 40`, Voreinstellung des Spiels; `--comic 100` ist der alte Look); warmes Gegenlicht an den Kanten zur Sonne ist seit 23.12.2026 dabei.

![Referenz](../images/vision/modell-zombie-csg.png)

## Merkmale

- **Licht:** wenige klare Helligkeitsstufen (Cel-Shading), warmes Gegenlicht am Rand
- **Kontur:** dunkle Linien an Silhouette und Überschneidungen
- **Farben:** flächig und gedeckt, keine Fototexturen; Leuchtfarbe nur für Wichtiges (Augen, Riss)
- **Formen:** lesbar auf Entfernung, leicht überzeichnet (Kopf, Hände, Wunden)
- **Proportionen:** menschlich, rund 1,85 m, keine Blockfiguren
- **Maßstab:** 1 Einheit = 1 m, Bezug ist der Zombie mit 1,86 m (geprüft in `tests/models_test.cpp`)

| Bauteil | Maß |
|---|---|
| Turm | Tür 2,1 m, Plattform 6,5 m |
| Palisade | Stämme 26 cm dick, 3 m hoch |
| Steinmauer | Wehrgang 2,9 m, Zinnen 4 m |
| Magie-Geschoss | Kugel 35 cm |

![Links Palisade, Tor und Steinmauer, rechts der Magie-Turm](../images/m4-massstab.png)

## Technik

Stärke seit 23.12.2026: 10 Farbstufen und kräftigere Linien. In der Ferne verblassen Innenlinien, sonst würden
Fachwerkwände schwarz.

Die Engine nutzt den Comic-Pass von FuhGlGraphics im Bild „high“ (OpenGL 3.3, GE-12). Darunter,
auch auf dem Raspberry Pi mit Desktop-GL 3.1, bleibt das Bild „standard“ ohne Comic-Look. Die
Leistung ist noch nicht gemessen.

![Aus der Engine](../images/comic-stil-engine.png)
