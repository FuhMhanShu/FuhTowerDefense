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

## Eigene Bewegungen (S6.3)

![Ritter und König im Fotostudio mit ihrer neuen Ganghaltung](../images/s63-gegner.jpg)

`enemy_motion.hpp` verwendet dieselben Gelenke und vorgefertigten Netzbilder wie der Standardzombie.
Der Nahkampf beginnt in der eigenen Ganghaltung, holt aus, erreicht die Trefferpose bei etwa 72 % der
Angriffsphase und kehrt in die Ausgangshaltung zurück (passend zu 0,68 von 0,95 Sekunden im Host).

| Gegner | Gang und Angriff |
| --- | --- |
| Wächter | Speer vor dem Körper, gezielter Stoß |
| Seuchenträger | Schwankender Oberkörper, beidhändiger Angriff |
| Ritter und Gruftherr | Schild oben, Schwert ausholen und zuschlagen |
| Totengräber | Gebückt mit Schaufel, Überkopfhieb |
| Fackelträger | Fackeln seitlich oben, versetzter Angriff |
| Werfer | Stein am Körper tragen, geschlossener Wurfzyklus |
| König | Aufrechter Gang, breiter beidhändiger Angriff |
| Eisfürst | Steifer Gang, seitlicher Schwerthieb |

Die Anzahl der Netzbilder (Gang/Tod/Angriff) bleibt 14/10/10 bei den normalen Humanoiden,
16/12/12 beim König und 14/10/16 beim Werfer. Auch die Geometrie, Haltepunkte, Schrittweiten,
Sterbeanimationen und Spielregeln bleiben unverändert. Bauern, Mönche und Mägde teilen weiterhin
den Standardgang, der Gruftherr verwendet die Ritterbewegungen.
Es gibt noch kein Laufzeit-Blending oder IK und keine neuen Übergänge zwischen Gang und Tod.
Der CPU-Test `tests/enemy_animation_test.cpp` prüft Zyklusgrenzen, Phasen,
Unterscheidbarkeit und gültige Gelenktransformationen.
Ein Adorf-Start mit identischer Engine und identischer Qualitätsstufe (standard) zeigte gegenüber S6.2
für alle 469 geladenen Modelle exakt dieselben Dreiecks-, Bild- und LOD-Zahlen. Die Laufzeitmessung
für 200 Gegner steht noch aus.

Die Änderung ist eine Routineänderung der Gelenkposen im bisherigen analytischen Verfahren
(Quaternionen und Smoothstep), kein neues Animationsverfahren; keine externen Inhalte oder
Abhängigkeiten hinzugefügt.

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

## Animationsübergänge (S6.4, Pilot)

![Horde am Tor in Adorf, gerendert mit dem Pilot-Build](../images/s64-uebergang.jpg)

Der Standardzombie unterstützt mit der neuen Engine vorgefertigte Übergangsclips
zwischen Gang, Nahkampf und Tod. `npc_transition_profile.hpp` nennt die
Varianten für vier Gangphasen und drei Angriffsphasen. `npc_transitions.hpp`
erzeugt sie aus den jeweils vorhandenen Gelenkposen beim Laden des Modells:
Quaternionen-Slerp und Smoothstep laufen nur beim Vorberechnen, nicht pro NPC.

- Beginn des Angriffs aus dem nächsten Ganganker; ab 30 % der Angriffszeit
  entspricht die Pose dem normalen Angriff, insbesondere beim Treffer.
- Rückkehr zum Gang in 0,2 s, unterbrechbar durch einen neuen Angriff.
- Tod aus Gang oder Angriff, mit unverändertem Ende und Abgang.
- 14 Varianten, insgesamt 136 zusätzliche Netzbilder, je 3324 Dreiecke
  und dieselben elf Ausrüstungshaltepunkte. Keine neue Geometrie pro Bild.

Der gewöhnliche Engine-Pin erhält weiterhin die bisherigen Clips.
Die übrigen Kostüme und Gegnertypen sind noch nicht umgestellt; die
Quellposen von S6.3 sind in diesem Stand enthalten. Beim Tod
während des Rückkehrclips sowie beim unterbrochenen Rückkehrclip sind
noch direkte Wechsel möglich. Es gibt kein Laufzeit-Blending.

`tests/npc_transition_test.cpp` prüft Quell-/Zielposen, Trefferzeit,
Dreiecke und Haltepunkte. `tools/benchmark_npc_transitions.py` vergleicht
zwei Spielbinaries in derselben Adorf-Kopie und verlangt 200 gleichzeitig
lebende Gegner. Vorläufige Messung des früheren isolierten S6.4-Piloten (29.12.2026, vor Zusammenführung mit S6.1–S6.3): je 200 gleichzeitig lebende Gegner in Adorf,
davon 40 mit Pilotprofil; Linux x86_64, llvmpipe, Standard, 640×360,
60 Messbilder, beide Builds mit derselben Engine ohne Bullet.

| Messung (Median) | Ohne Pilot | Mit Pilot |
| --- | ---: | ---: |
| Einzelbildvergleich ohne Fortschalten der Simulation | 232,95 ms | 275,38 ms |
| Kamera-Rundlauf, ein Simulationstakt pro Bild | 232,06 ms | 207,47 ms |
| Simulation beim Kamera-Rundlauf | 2,19 ms | 1,88 ms |

Im dynamischen Vergleich lag das 95. Perzentil der Bildzeit bei 288,36 bzw.
284,70 ms; der langsamste Einzelwert lag bei 309,98 bzw. 516,02 ms.
Die beiden einzelnen Messläufe sind widersprüchlich; daraus lässt sich
kein stabiler Laufzeitgewinn ableiten. Das 10-%-Leistungsziel für alle 200
individuell animierten Gegner ist **nicht abgenommen**. Nächste Schritte:
kurze Übergangs-Präfixe statt vollständiger Kopien unveränderter Netzbilder,
wiederholte A/B-Läufe und Messungen auf echter Zielhardware.

Routineänderung: dieselbe vorberechnete Gelenkanimation, vorhandene
Quaternionen-/Smoothstep-Funktionen und eigene Modelle; keine externen
Inhalte oder neuen Abhängigkeiten integriert.

## Geplant

| Typ | Verhalten |
| --- | --- |
| Zauberer | Magische Angriffe |
