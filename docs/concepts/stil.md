# Stilblatt

> Status: **entschieden** am 22.12.2026: stilisierter Comic-Look wie beim CSG-Zombie.
> Noch nicht in der Engine nachgewiesen.

![Referenz](../images/vision/modell-zombie-csg.png)

## Merkmale

- **Licht:** wenige klare Helligkeitsstufen (Cel-Shading), warmes Gegenlicht am Rand
- **Kontur:** dunkle Linien an Silhouette und Überschneidungen
- **Farben:** flächig und gedeckt, keine Fototexturen; Leuchtfarbe nur für Wichtiges (Augen, Riss)
- **Formen:** lesbar auf Entfernung, leicht überzeichnet (Kopf, Hände, Wunden)
- **Proportionen:** menschlich, rund 1,85 m, keine Blockfiguren

## Technik

Das Referenzbild stammt aus `tools/make_zombie_csg.py`, nicht aus der Engine. FuhGlGraphics
hat einen Comic-Pass (`shaders/deferred/comic.frag`) im Deferred-Renderer; die Engine nutzt ihn
noch nicht (GE-12). Ob er auf dem Pi 5 schnell genug ist, muss gemessen werden.
