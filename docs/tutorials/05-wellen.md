# Tutorial 5: Wellen konfigurieren

Wellen werden in `game.json` über Regeln und Timer gesteuert.

## Eine Welle definieren

```json
{
  "id": "wave-1",
  "when": {"event": "timer", "source": "wave_timer"},
  "then": [
    {"do": "add", "target": "game.wave", "value": 1},
    {"do": "message", "text": "Welle 1: 5 Zombies!"}
  ]
}
```

## Nächster Schritt

[Tutorial 6: Physik-Fallen bauen](06-physik-fallen.md)
