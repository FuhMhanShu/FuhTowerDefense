# Gegner: Technik

> Werte, Bilder und Tipps stehen im [Handbuch](../handbuch/gegner.md). Hier steht, wie Gegner gebaut sind.

- **Weg:** Bis `waypoint-2` ist der Weg fest, danach sucht die Engine den kürzesten freien Weg zur Basis ([Mauern](aufbau.md)).
- **Zahlen:** Leben, Gold, Stärke und Mischung je Nacht in [`balance.json`](balance.md), Tempo und Größe in `prefabs/enemies/`.
- **Typen:** `enemies.hpp`, Ablauf der Nacht in `waves.hpp`, Prüfung in `tests/models_test.cpp`.

| Modelle | Datei |
| --- | --- |
| Zombie in Lumpen | `zombie.hpp` |
| Bauer, Mönch, Magd, Wächter, Kriecher, Seuchenträger, Ritter | `undead.hpp` |
| Werfer, König | `horde.hpp` |
| Geiger, Trommler, Tubist, Kapellmeister | `band.hpp` |
| Zombie-Katapult samt Zombie im Flug | `siege.hpp` |
| Runner, Tank, Zombiehund, Fackelträger, Totengräber, Rammbock | `nachtvolk.hpp` |

## Besonderheiten

- **Kleider:** `zombieLooks` nennt die fünf Modelle, `modelOf` verteilt sie nach der laufenden Nummer. Jede Nacht sieht gleich aus.
- **Werfer:** `throwRange`, `throwDamage`, `throwInterval` gehen als `SpawnRequest::ranged` an die Engine.
- **Zombie-Katapult:** `siege` in `balance.json`. `rounds` begrenzt die Würfe, jeder `cargoEvery`-te trägt einen Zombie. Die Engine meldet mit
  `runtime::Landed`, wo er aufkommt; `waves.hpp` lässt ihn dort aufstehen und mitzählen. `Waves::sieges` steuert Warnung und Klang.
- **Seuchenträger:** `burstRadius` und `burstDamage` gehen als `SpawnRequest::burst` an die Engine.
- **Totenkapelle:** `aura` in `balance.json` (Umkreis, Tempo, Schlagkraft, Schutz) geht als `SpawnRequest::aura` an die Engine. Mehrere Musikanten
  verstärken sich nicht, je Wert zählt der beste. Der Tubist wirft Schall wie der Werfer Steine, auch auf Mauern. Die Noten über den Köpfen stecken in den Bildern des Laufs.
- **Eigene Nächte:** `placeNights` nennt je Ort eigene Nächte, so viele er haben soll, sonst gilt `nights`.
- **Totengräber:** `raise` in `balance.json` (Sekunden, Anzahl, Höchstzahl). `waves.hpp` lässt die Zombies neben ihm aufstehen und mitzählen.
- **Fackelträger:** wie der Seuchenträger ein `burst`, dazu `fireSeconds`: So lange brennt der Boden, wo er fällt.
- **Schläge gegen Wilma:** Untote bleiben vor ihr stehen, holen aus und treffen erst, wenn der Schlag fällt. Weicht sie zurück, geht er daneben.
  Trifft er, zuckt sie und leuchtet rot, dazu Effekt und Klang `hero-hurt`. Den Ablauf kennt die Engine (`runtime::Hero`).
- **König:** Phasen in `kingPhase`, Helfer und Raserei in `balance.json`.
- **Nachts lesbar:** Augen und Beulen haben das leuchtende Material `glow` (`materials.hpp`). Die Engine zeichnet Figuren mit weniger
  Tusche und einem hellen Rand.

## Abgang

![Der Mönch wird zum Ballon, die Magd zur Rakete](../images/abgang.jpg)

Besiegte bleiben etwa zwei Sekunden liegen und verabschieden sich dann. Wer welchen Abgang bekommt, steht in `abgang.hpp`, die Bewegungen
kennt die Engine (`runtime::Leave`):

| Abgang | Wer |
| --- | --- |
| Ballon: bläht sich auf, schwebt davon, plopp | Tank, Trommler, König (langsam) |
| Rakete: duckt sich, schießt in den Himmel, ein Stern bleibt | Runner, Tubist |
| Pfannkuchen: wird platt und überschlägt sich | Ritter |
| Pirouette: dreht sich klein | Geiger, Kapellmeister |
| Maulwurf: wühlt sich in den Boden | Kriecher, Seuchenträger, Zombie-Katapult |
| von allem etwas, reihum | einfache Zombies, Werfer |

## Neuer Gegner

1. Prefab in `prefabs/enemies/` mit eigenem Tempo oder eigener Größe (die Engine verwendet Figuren mit gleichen Werten wieder) und
   Eintrag unter `assets` in `project.json`.
2. Drei Modelle `name`, `name-death` und `name-attack`: im Code wie in `undead.hpp` oder als GLB unter `meshes`.
3. `EnemyType` in `enemies.hpp`, Zahlen in `balance.json`, Name in `balance.hpp`.
4. In eine Nacht einsortieren, `tools/handbuch_zahlen.py` ausführen, Porträt in `tools/image_list.py` ergänzen.

## Geplant

| Typ | Verhalten |
| --- | --- |
| Zauberer | Magische Angriffe |
