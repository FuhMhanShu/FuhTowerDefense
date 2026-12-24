# Gegner

> Status: acht Gegner sind **im Spiel**: Zombie (in fünf Kleidern), Kriecher, Runner, Werfer, Seuchenträger, Ritter, Tank und König.

Alle folgen einem festen Wegpunkt-Pfad zur Basis. Sie kommen ab der Dämmerung; jede Nacht wird härter.

![Oben alle Figuren als Aufstellung, unten Wächter und Mönch bei Nacht](../images/gegner-typen.png)

| Typ | Tempo (m/s) | Leben | Gold | Durchbruch kostet | Nacht 1 / 2 / 3 |
| --- | --- | --- | --- | --- | --- |
| Zombie | 3,0 | 6 | 10 | 1 Leben | 8 / 3 / 2 |
| Kriecher | 2,6 | 4 | 8 | 1 Leben | – / 2 / 1 |
| Runner | 4,5 | 3 | 8 | 1 Leben | – / 4 / 4 |
| Werfer | 2,2 | 8 | 15 | 1 Leben | – / 2 / 2 |
| Seuchenträger | 2,3 | 9 | 14 | 1 Leben | – / 1 / 1 |
| Ritter | 2,1 | 14 | 22 | 2 Leben | – / – / 2 |
| Tank | 1,8 | 24 | 30 | 3 Leben | – / – / 3 |
| König (Boss) | 1,4 | 90 | 150 | 10 Leben | – / – / 1, als Letzter |

- **Zombie:** kommt als Bauer, Mönch, Magd, Wächter oder in Lumpen (`zombieLooks`). Die Werte sind gleich.
- **Kriecher:** hat keine Beine mehr und zieht sich mit den Armen voran.
- **Seuchenträger:** platzt, wenn er fällt: 5 Schaden im Umkreis von 3,2 m an anderen Untoten, aber auch an Mauern und Türmen.
  Also früh und mitten in der Horde treffen. Kommt er durch, platzt er nicht.
- **Ritter:** Schild und Platten halten viel aus, sein Schwert schlägt viermal so stark auf Mauern wie ein Zombie.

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
