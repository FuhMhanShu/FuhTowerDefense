# ADR-002: Zombie-KI mit Wegpunkt-Pfaden

**Status:** Vorgeschlagen
**Datum:** 2026-12-22

## Entscheidung

Zombies folgen einem festen Wegpunkt-Pfad (Spawn → Wegpunkte → Basis),
anstatt frei zu patrouillieren. Dafür wird das `npc.agent`-Verhalten um
`follow_path` erweitert.

## Begründung

- Tower Defense braucht vorhersehbare Gegner-Pfade
- Spieler platziert Türme entlang des Pfades
- Engine hat bereits A* Pathfinding auf NavGrid
- Erweiterung: Wegpunkt-Kette statt einzelnem Patrol-Punkt

## Alternativen

- Freies Pathfinding (Zombies suchen sich Weg) – zu unvorhersehbar für TD
- Nur patrol (hin und her) – nicht zielführend

## Konsequenzen

- Engine-Änderung in `npc_agents.hpp/cpp` nötig
- Neue Komponente `zombie.path` mit Wegpunkt-IDs
- NavGrid muss den Pfad als begehbar markieren
