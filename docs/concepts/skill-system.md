# Skill-System

Türme haben einen Skill-Baum mit 3 Zweigen (Schaden/Reichweite/Spezial),
der 3 Stufen hat. Skillpunkte kommen von Elite-Gegnern.

## Umsetzung

- `game.skillpoints` Variable
- Turm-Upgrades als Prefab-Varianten (`arrow_tower_lv2`, etc.)
- Regel: `zone_use` auf Turm + `skillpoints >= kosten` → Upgrade
