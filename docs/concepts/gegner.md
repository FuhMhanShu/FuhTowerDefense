# Gegner

> Status: Zombie, Runner, Tank, Werfer und König (Boss) sind **im Spiel**, der Rest ist geplant.


Alle folgen einem festen Wegpunkt-Pfad zur Basis. Sie kommen ab der Dämmerung; jede Nacht wird härter.

![Zombie, Runner und Tank im Spiel](../images/gegner-typen.png)

| Typ | Tempo (m/s) | Leben | Gold | Durchbruch kostet | Kommt |
| --- | --- | --- | --- | --- | --- |
| Zombie (Grunt) | 3,0 | 6 | 10 | 1 Leben | ab Nacht 1 |
| Runner | 4,5 | 3 | 8 | 1 Leben | ab Nacht 2, jeder dritte |
| Tank | 1,8 | 24 | 30 | 3 Leben | in Nacht 3, dreimal |
| Werfer | 2,2 | 8 | 15 | 1 Leben | ab Nacht 2, zweimal |
| König (Boss) | 1,4 | 90 | 150 | 10 Leben | Nacht 3, als Letzter |

![Links der König, rechts Werfer und Tank unter Beschuss, der Stein fliegt schon](../images/m4-werfer-koenig.png)

- **Werfer:** bleibt 13 m vor einem Turm stehen und wirft alle 2,4 s einen Stein (5 Schaden), bis der Turm fällt. Türme halten je
  Stufe 40, 65 oder 100 aus. Am Morgen sind sie wieder heil, ein Ausbau repariert sofort. Zerstörte sind weg, das HUD meldet es.
- **König:** Bei zwei und bei einem Drittel seines Lebens ruft er je drei Zombies zu sich. Danach ist er rasend: 60 % schneller und
  fast doppelt so stark gegen Mauern. Das HUD zeigt sein Leben.

Zwei Armbrüste ohne Ausbau reichen seitdem nicht mehr: Die Werfer zerstören sie.

**Werte ändern:** Leben, Gold, Durchbruch und Mischung in [`balance.json`](balance.md), Tempo und Größe in
`prefabs/enemies/`, Aussehen in `project.json` unter `meshes` (Editor: Reiter „Meshes“).

**Neuer Gegner:** Prefab mit `npc.agent` und eigenem Tempo oder eigener Größe anlegen (die Engine
verwendet Figuren mit gleichen Werten wieder), drei Meshes `name`, `name-attack` und `name-death`
eintragen (oder wie Werfer und König in `horde.hpp` aus CSG bauen), dann in `enemies.hpp` einen `EnemyType` und seinen Eintrag in `enemyTypes` ergänzen, dazu die Zahlen in `balance.json` und den Namen in `balance.hpp`.

## Geplant

| Typ | Tempo | Verhalten |
| --- | --- | --- |
| Zombie-Tier | – | Rudel, klein, schwer zu treffen |
| Zauberer | 1,0 | Magische Angriffe |
