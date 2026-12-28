# Oberland: Landwüst, Elster, Aschberg

> Status: **im Spiel**. Für Spieler: [Beschauliche Orte](../handbuch/oberland.md).

Starten: `build/fuh_tower_defense . --level landwuest` (ebenso `badelster`, `aschberg`).

## Was echt ist und was nicht

- **Echt:** Gelände, Straßen und ältere Häuser aus [OpenStreetMap und offenen Höhendaten](../../CREDITS.md), Stand 28.12.2026.
- **Erfunden:** Schlachtfeld und Fahrweg, Linde, Brunnenhaus, Berghütte, Blumen, alle Gespräche. Am Aschberg ist der Hang fürs Schlachtfeld stark geebnet.
- **Name:** Das Level heißt `badelster`, im Spiel steht „Elster“: Das „Bad“ passt nicht ins Jahr 1354.

## Technik

- **Drei Nächte:** `placeNights` in `balance.json` bestimmt auch, wie viele Nächte ein Ort hat.
- **Modelle:** `oberland.hpp`. Blumenwiesen (`blumenwiese`) stehen an sieben Stellen am Rand des Schlachtfelds, je 1.560 Dreiecke.
- **Dorflinde:** ein echter Baum aus der Landschaft (`plants`, in `PLACES` als `baum`). Bank und Laternen sind ein eigenes Modell daneben, denn die
  Engine räumt Bäume rund um jede Kulisse.
- **Neuer Ort:** wie bei den [Sagen](sagen.md#neue-sage), ohne Anführer.
