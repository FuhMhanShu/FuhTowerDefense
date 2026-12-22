# Tutorial 3: Zombie-Prefab anlegen

1. `prefabs/enemies/zombie_grunt.json` kopieren, z. B. als `zombie_sprinter.json`.
2. In der Kopie `id` ändern und bei `npc.agent` Werte anpassen (`speed`, `radius`, `height`).
3. In `project.json` unter `assets` eintragen:

```json
{"id": "zombie_sprinter", "path": "prefabs/enemies/zombie_sprinter.json"}
```

4. Im Editor ins Level setzen und speichern.

Der Zombie patrouilliert nur. Pfad, Leben und Angriff fehlen noch, siehe [Gegner](../concepts/gegner.md).

Weiter: [Vogtland-Ort importieren](04-geo-import.md)
