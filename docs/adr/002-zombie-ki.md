# ADR-002: Zombie-KI mit Wegpunkt-Pfaden

**Status:** Akzeptiert, in M3 erweitert: Ab `waypoint-2` suchen die Zombies den kürzesten freien Weg ([Mauern](../concepts/aufbau.md))
**Datum:** 2026-12-22

## Entscheidung

Zombies folgen einem festen Wegpunkt-Pfad (Spawn → Wegpunkte → Basis),
anstatt frei zu patrouillieren. 

## Begründung

- Tower Defense braucht vorhersehbare Gegner-Pfade
- Spieler platziert Türme entlang des Pfades
- Engine hat bereits A* Pathfinding auf NavGrid
- Erweiterung: Wegpunkt-Kette statt einzelnem Patrol-Punkt

## Alternativen

- Freies Pathfinding (Zombies suchen sich Weg) – zu unvorhersehbar für TD
- Nur patrol (hin und her) – nicht zielführend

## Konsequenzen

- Pfade kommen aus den Engine-Paketen TD-04 (Routen) und TD-02 (Spawnen), nicht aus
  einer eigenen `npc.agent`-Erweiterung im Spiel.
- Das Spiel definiert nur Wegpunkte und Reaktion auf die Ankunft.
