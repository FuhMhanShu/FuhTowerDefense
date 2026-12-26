# Türme und Skills: Technik

> Werte, Bilder und Tipps stehen im [Handbuch](../handbuch/tuerme.md).

- **Rollen:** Armbrust gegen Einzelne, Katapult gegen Gruppen, Frost bremst, Magie gegen die Stärksten. `tests/towers_test.cpp` prüft, dass jede
  Stufe besser ist als die davor und jeder Turm seine Rolle behält.
- **Baustein der Engine:** `runtime::Attacker` mit `splash`, `slow`, `minRange` und `strongest`.
- **Leben:** Jeder Turm ist ein `Obstacle` mit Leben, deshalb treffen ihn Werfer, Zombie-Katapulte und platzende Seuchenträger.
- **Skillpunkte** reichen nie für alles, auch das prüft der Test.
- Arten in `towers.hpp`, Bauplätze in `slots.hpp`, [freies Bauen](freies-bauen.md) in `placing.hpp`, Skills in `skillkinds.hpp` und `skills.hpp`, Modelle in `tower.hpp` und `weapons.hpp`,
  Zahlen in [`balance.json`](balance.md).

## Geplant

| Turm | Epoche | Effekt |
| --- | --- | --- |
| Streitwagen | Bronzezeit | Beweglich |
| Laser | Zukunft | Durchschlagend |
