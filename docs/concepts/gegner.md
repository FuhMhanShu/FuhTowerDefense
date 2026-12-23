# Gegner

> Status: Zombie, Runner und Tank sind **im Spiel**, der Rest ist geplant.


Alle folgen einem festen Wegpunkt-Pfad zur Basis. Sie kommen ab der Dämmerung; jede Nacht wird härter.

![Zombie, Runner und Tank im Spiel](../images/gegner-typen.png)

| Typ | Tempo (m/s) | Leben | Gold | Durchbruch kostet | Kommt |
| --- | --- | --- | --- | --- | --- |
| Zombie (Grunt) | 3,0 | 6 | 10 | 1 Leben | ab Nacht 1 |
| Runner | 4,5 | 3 | 8 | 1 Leben | ab Nacht 2, jeder dritte |
| Tank | 1,8 | 24 | 30 | 3 Leben | in Nacht 3, dreimal |

Zwei Armbrüste der Stufe 1 ab Nacht 1 gewinnen knapp, mit 9 von 20 Leben.

**Werte ändern:** Leben, Gold, Durchbruch und Mischung in `enemies.hpp`, Tempo und Größe in
`prefabs/enemies/`, Aussehen in `project.json` unter `meshes` (Editor: Reiter „Meshes“).

**Neuer Gegner:** Prefab mit `npc.agent` und eigenem Tempo oder eigener Größe anlegen (die Engine
verwendet Figuren mit gleichen Werten wieder), drei Meshes `name`, `name-attack` und `name-death`
eintragen, dann einen `EnemyType` in `enemies.hpp` ergänzen, auch in `enemyByName()`.

## Geplant

| Typ | Tempo | Verhalten |
| --- | --- | --- |
| Zombie-Tier | – | Rudel, klein, schwer zu treffen |
| Werfer | 1,2 | Bleibt stehen, wirft Steine auf Türme |
| Zauberer | 1,0 | Magische Angriffe |
| Boss | – | Mehrere Phasen, Endgegner |

Der Tank zertrampelt später auch Barrikaden, sobald es welche gibt (M3).
