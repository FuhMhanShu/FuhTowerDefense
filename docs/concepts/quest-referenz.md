# Referenzquest – Wellengegner verfolgen (Engine QE-03B.2b.3)

Der Beispielgraph [defeat-wave-npc.quest.json](../../tests/quests/defeat-wave-npc.quest.json)
nutzt die echte Anforderung `towerdefense::spawnOf` aus `waves.hpp`
und den gemeinsamen World-Query-Zugriff der Engine. Die Story, das
Tutorial und die Wellensteuerung bleiben unverändert.

## Vertrag

`registerQuestObjectives` in `quest_objectives.hpp` registriert
`native.tower-defense.defeat-spawned-npc` Version 1 im bestehenden
Spielmodul. Das Ziel liest ausschließlich Host-Fakten. Es ist optional;
der Beispielgraph ist **nicht** in der Kampagnen-Manifestdatei registriert.
Die Engine sperrt momentan Spielstände für Quest-Projekte (QE-10).
Eine automatische Aktivierung des Beispiels würde deshalb die
Spielstände beeinträchtigen und ist bewusst ausgeschlossen.

Beim Annehmen wird der konkrete Gegner einmal über
`npc.incarnation` (Level-Scope, gegenwärtiger Wellenname) ermittelt.
Die Bindings `level` und `incarnation` halten die exakte Identität;
`accept` ist die Entscheidung des Aufrufers. Danach wird der
frühere Name nicht erneut zur Auflösung verwendet.

| Ergebnis | Folge im Graph |
| --- | --- |
| Ablehnen | Cancel, kein Eingriff in die Welt |
| Annehmen | Ziel beobachten |
| `npc.defeated` = true | Complete |
| Destroyed (vor beobachteter Niederlage) | Fail |
| Unknown / Unloaded / Unavailable | Warten |
| InvalidAddress / ProviderError | Diagnose; kein erfundener Erfolg |

Die IDs gelten innerhalb eines Spiels über Levelwechsel hinweg als
nicht wiederverwendbar. In einem neu aufgebauten Level ist eine alte,
nicht rekonstruierte Inkarnation Unknown. Das Beispiel führt bewusst
keine Belohnung, Inventarmutation oder automatische Wiederaufnahme aus;
das folgt mit dem allgemeinen Action-/Event- und Persistenzvertrag
der Engine. Der endgültige Umgang mit verlassenen Zielen ist eine
spätere fachliche Quest-Entscheidung.

## Abnahme

```sh
cmake --build build --target quest_reference_test
ctest --test-dir build -R '^vogtland_quest_reference$' --output-on-failure
```

Der Test verwendet den unveränderten SpawnRequest des Spiels, einen
kleinen neutralen Kollisionsboden, echte `ModuleScene`, `NpcAgents`,
`NativeModuleCatalog` und `QuestHost`. Er prüft Annehmen/Ablehnen,
Niederlage, Despawn, erneute Namens-/Slotvergabe, pausierten Quest-Tick,
Unloaded und getrennte Level-Epochen. Kein OpenGL-Fenster nötig.
Die Spiel-CI führt den Test mit der festgepinnten Engine aus.

Prüfbedarf (30.12.2026): bestehender Quest-Strategy-/Adapter-Vertrag,
keine neuen technischen Verfahren, Abhängigkeiten oder fremden Inhalte.
Keine kommerzielle Freigabe.
