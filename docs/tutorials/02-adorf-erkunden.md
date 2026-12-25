# Tutorial 2: Adorf im Editor erkunden

```sh
build/fuh_tower_defense . --editor
```

Der Editor öffnet das Startlevel „Am Milmesgrund“. Adorf holst du im Reiter **Spiel** aus der Levelliste, oder du gibst unten
`level_open {"id":"adorf"}` ein.

Die Objekte stehen in `levels/adorf.json`. Die Karte ist 800 m breit, X und Z reichen von -400 bis 400, 1 Einheit ist 1 m.

| Objekt | Ort X / Z |
| --- | --- |
| `zombie-spawn` | -83 / -73 (Freiberger Tor) |
| `waypoint-1` bis `waypoint-4` | -74/-52, -61/2, -35/8, 15/-3 |
| `base` | 60 / -13 |
| `tower-slot-1` bis `tower-slot-5` | -68/10, -14/-5, 32/4, 0/11, 44/0 |
| `chest-1` bis `chest-3` | -16/13, 44/-21, -94/19 |
| `wall-1` bis `wall-10`, `ditch-…` | zwei Reihen vor dem Markt und vor der Basis |
| `boulder-…`, `barrel-…`, `beam-…` | Fallen |
| `held` | hier steht die Spielfigur am Anfang |
| `kamera` | Startansicht, die Drehung ist die Blickrichtung |

Diese Namen sucht das Spielmodul in jeder Karte, nur das Tutorial braucht weniger. `tests/check_project.py` meldet, wenn einer fehlt.

**Ausprobieren:** `tower-slot-2` verschieben, speichern, **Spielen** drücken. Die Höhe Y muss zum Gelände passen.

Gebäude, Straßen und Gewässer kommen aus OpenStreetMap und lassen sich hier nicht verschieben. Felder und Höfe stehen im Level unter
`world.landscape` und sind nur im Spiel zu sehen.

Weiter: [Eigenen Gegner anlegen](03-neue-zombies.md)
