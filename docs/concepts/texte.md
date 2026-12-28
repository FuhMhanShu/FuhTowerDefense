# Texte und Sprachen

Das Spiel spricht Deutsch und Englisch. Im Code stehen nur Schlüssel, die Worte liegen in `texts/`. Wie die Engine sie findet, beschreibt
FuhGameEngine, `docs/concepts/texte.md`.

| Datei | Inhalt |
| --- | --- |
| `texts/languages.json` | angebotene Sprachen, die erste ist die Hauptsprache |
| `texts/de/spiel.json`, `texts/en/spiel.json` | alles aus dem Spielcode: Schlüssel und Text |
| `texts/en/geschichte.json`, `orte.json`, `auftraege.json`, `level.json` | Sätze aus den Daten: Der deutsche Satz ist der Schlüssel |

Geschichte, Orte, Aufträge und Level bleiben deutsch bei ihren Daten (`assets/`, `levels/`). So stehen Szene und Satz zusammen, und wer übersetzt,
sieht beide Sprachen nebeneinander.

## Einen Text hinzufügen

```cpp
hud.notes.push_back(tr("loot.empty"));                                  // "Die Kiste ist leer"
hud.notes.push_back(tr("land.chest", {{"gold", gold}, {"goods", what}})); // "Truhe: +{gold} Gold, {goods}"
board.title = trn("aspect.title", points, {{"level", level}});           // aspect.title.one oder .other, mit {count}
struct TrapKind { const char* id; Word name; };                          // Tabellen halten den Schlüssel
```

1. Schlüssel nach Thema benennen (`gear.`, `story.`, `land.`), in beide `spiel.json` eintragen, alphabetisch.
2. Ganze Sätze mit Platzhaltern, nie aus Stücken zusammensetzen: Die Wortstellung ist je Sprache anders.
3. `python3 tests/check_texts.py` ausführen, die CI tut es auch.

Die Prüfung meldet fehlende, überflüssige und doppelte Schlüssel, abweichende Platzhalter, unübersetzte Sätze aus den Daten und Text im Code.
Ausgenommen sind Fehlermeldungen beim Laden der Daten und die Zeilen für Protokoll und Tests; sie sind mit `Protokoll` gekennzeichnet und bleiben deutsch.

Tasten nie als Buchstaben schreiben, sondern als `{key:n}`: Spieler können sie ändern. Neue Tasten kommen in `game.json` unter `controls`.

## Begriffe im Englischen

| Deutsch | Englisch | Warum |
| --- | --- | --- |
| Vogt, Vögtin | Vogt, Lady Vogt | trägt den Namen des Spiels und des Landes |
| Untote, die Toten | undead, the dead | „Zombie“ nur, wo es auch im Deutschen steht |
| Moosmann, Holzweibchen | Moss Man, Wood Wife | Sagengestalten, wörtlich |
| Wilder Jäger | Wild Huntsman | üblicher Name der Sage |
| Ortsnamen, Vornamen | unverändert | echte Orte |

## Eine weitere Sprache

Ordner `texts/<kürzel>/` mit denselben Dateien anlegen und in `languages.json` eintragen. Was fehlt, erscheint auf Deutsch. Die Schrift Comic Relief kennt
lateinische Buchstaben mit Akzenten, soweit sie in `comicfont.hpp` gezeichnet sind; Kyrillisch und andere Alphabete brauchen eine neue Schrift.
Sprachen mit mehr als zwei Zahlformen (Polnisch, Tschechisch) brauchen eine Erweiterung der Engine.

## Offen

- Das Englische ist von einer KI übersetzt. Vor dem Verkauf muss es ein Mensch mit Englisch als Muttersprache lesen.
- Handbuch, `LIESMICH.txt` und die Namen im Spielstand sind nur deutsch.
- Lange Texte in anderen Schriftgrößen: Paket S5 ([Weg zur Steam-Qualität](../steam-qualitaet.md)).
