# Quests im Graph-Editor

Seit dem 01.01.2027 stehen neue Nebenaufgaben als Graphen in [quests/](../../quests/) statt im Code. Ausgeführt und gespeichert werden sie von der
Engine ([Quests im laufenden Spiel](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/quest-ablauf.md)).
Hauptgeschichte, Glocke und Moosmann bleiben, wie sie sind (`story.hpp`, `assets/geschichte.json`).

## Stand heute

| Quest | Wo | Was passiert |
| --- | --- | --- |
| `kraeuterfrau` | Adorf, dritter Morgen | Marthe bittet um Hilfe. Aufnehmen kostet 40 Gold und bringt im nächsten Ort bis zu 10 Leben, Verjagen bringt 40 Gold und dort 8 Untote mehr |
| `mutprobe` | Hordensturm | Wer die Nacht vor Mittag ruft, bekommt 5 Untote mehr und nach dem Sieg 75 Gold. Ohne Gespräch |

**Marthe ist erfunden.** Sie geht auf keine überlieferte Sage zurück.

## Eine Quest ändern

```sh
build/fuh_tower_defense . --editor
```

Reiter **Quests**, Quest anklicken, **Quest öffnen**, **Graph öffnen**. Links läuft der Test ohne Spiel.
Anleitung: [Tutorial 50 der Engine](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/tutorials/50-quest-graph.md).

Texte stehen in `texts/de/quests.json` und `texts/en/quests.json`, im Graph nur ihre Schlüssel. Ein Gesicht heißt `speaker.NAME` (`storyart.hpp`).

## Was das Spiel den Quests anbietet

Alles in [quests.hpp](../../quests.hpp), Namen beginnen mit `native.tower-defense.`

| Name | Art | Bedeutung |
| --- | --- | --- |
| `morning` | Ereignis | Nacht überstanden: `level`, `day` (neuer Tag), `storm` (Hordensturm). Kommt erst, wenn Geschichte, Karte und Belohnung zu sind |
| `dusk` | Ereignis | Nacht beginnt: dazu `early`, wenn sie vor Mittag gerufen wurde |
| `wave-add` | Aktion | `count` Zombies zusätzlich, heute oder in der nächsten Nacht, höchstens 40 |
| `lives-add` | Aktion | `count` Leben zurück, höchstens bis zum vollen Ort |
| `note` | Aktion | kurze Meldung, `text` ist ein Textschlüssel |
| `defeat-spawned-npc` | Ziel | bestimmten Gegner besiegen ([Referenz](quest-referenz.md)) |

Gold, Holz, Stein und Eisen ändert `engine.legacy.variable.add`.

## Regeln

- Solange jemand auf eine Antwort wartet, steht am Tag die Zeit, und die Nacht lässt sich nicht rufen.
- Jede Quest hat einen Weg, sie abzulehnen.
- Folgen zeigt das Spiel vorher an („Heute Nacht kommen 8 Untote mehr“).

## Geprüft

`tests/quests_test.cpp`: alle Wege beider Quests, Folgen im nächsten Ort, Nachschub auf einer echten Welle, Speichern.
Die CI spielt dazu die Kräuterfrau über zwei Orte und die Mutprobe im Hordensturm.

**Offen:** Spieltests, ob Preise und Folgen gut gewählt sind. Messung auf dem Pi 5.
