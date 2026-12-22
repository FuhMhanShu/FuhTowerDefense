# Tutorial 2: Level Adorf erkunden

```sh
build/fuh_tower_defense . --editor
```

Die Objekte stehen in `levels/adorf.json`. Die Welt reicht in X und Z von -400 bis 400,
die Mitte ist 0 / 0. Die Höhe Y muss zum Gelände passen.

| Objekt | Position X / Z |
| --- | --- |
| Spieler-Start | 0 / 0 |
| Zombie | -60 / -60 |
| Wegpunkte 1–4 | -40/-40 → -10/-35 → 10/-10 → 20/20 |
| Basis | 40 / 40 |
| Bauplätze 1–3 | -28/-46, 2/-30, 3/18 |
| Kisten 1–3 | -5/5, 30/-15, -30/20 |

Gebäude, Straßen und Gewässer kommen aus OpenStreetMap. Die Karte ist noch etwa 1 : 3,6 gestaucht
([ADR-005](../adr/005-kartenmassstab.md)), gerade Strecken zwischen Wegpunkten führen teils durch Häuser.

Weg, Bauplätze und Kisten sind bisher nur Daten und Auslösezonen mit Platzhaltern.

Weiter: [Zombie-Prefab anlegen](03-neue-zombies.md)
