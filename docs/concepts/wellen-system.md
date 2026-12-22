# Wellen-System

Wellen werden über `game.json` Regeln + Timer gesteuert.

## Ablauf

1. `wave_timer` läuft ab → Ereignis `timer`
2. Regel erhöht `game.wave` um 1
3. Spawn-Regeln für die neue Welle feuern
4. Nächster Timer startet

## Variablen

- `game.wave` – aktuelle Wellennummer
- `game.gold` – Gold für Türme
- `game.lives` – Leben der Basis
- `game.skillpoints` – für Upgrades
