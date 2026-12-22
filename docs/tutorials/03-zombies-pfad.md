# Tutorial 3: Zombies und den Pfad verstehen

Zombies sind NPCs (`npc.agent`) mit verschiedenen Typen:

| Typ | Speed | Beschreibung |
| --- | --- | --- |
| **Grunt** | 1.5 m/s | Standard-Zombie |
| **Runner** | 3.5 m/s | Schneller, schwacher Läufer |
| **Tank** | 0.8 m/s | Langsam, viel Leben |
| **Werfer** | 1.2 m/s | Wirft Steine auf Türme (geplant) |
| **Zauberer** | 1.0 m/s | Magische Angriffe (geplant) |

## Prefab-Struktur

Jeder Zombie ist ein Prefab in `prefabs/enemies/`:

```json
{
  "id": "zombie_grunt",
  "entities": [{
    "id": "base",
    "components": [
      {"type": "npc.agent", "fields": {"behavior": "patrol", "speed": 1.5, ...}}
    ]
  }]
}
```

## Nächster Schritt

[Tutorial 4: Türme platzieren und upgraden](04-tuerme.md)
