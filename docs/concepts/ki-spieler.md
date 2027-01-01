# KI-Spieler für Testläufe

> Status: **läuft**. Er ersetzt keine Menschen, findet aber über Nacht, wo ein Ort zu leicht oder zu schwer ist.

Der KI-Spieler spielt einen Ort bis zum Ende: im echten Spiel, mit denselben Knöpfen, Preisen und Wartezeiten wie du. Er sieht nur, was auch die Anzeige
zeigt, und macht einen Handgriff nach dem anderen.

## Die drei Spieler

| | Anfänger | Normal | Profi |
| --- | --- | --- | --- |
| Ein Handgriff alle | 3,5 s | 1,4 s | 0,6 s |
| Türme | eine Lieblingsart, Ausbau erst am Ende | gemischt, dann reihum ausbauen | immer das mit dem meisten Nutzen je Gold |
| Kisten am Tag | eine | alle | alle |
| Mauern und Fallen | keine | Reihe vor der Basis, 2 Fallen | beide Reihen, 6 Fallen |
| Können und Aspekte | nein | ja | ja |
| Wilma im Kampf | nein | ja, mit Fähigkeiten | ja, früher und öfter |
| Superkraft | nach 12 s | nach 2 s ab 5 Untoten | passend zur Lage ab 8 |
| Ruft die Nacht | nie | wenn nichts mehr zu tun ist | wenn nichts mehr zu tun ist |

Kann er etwas nicht bezahlen, spart er darauf. In Gesprächen sagt er nein, weil er den Ort nicht verlässt.

## Starten

```sh
python3 tools/ki_spieler.py --orte adorf,syrau --saaten 2 --parallel 2
python3 tools/ki_spieler.py --orte alle --profile normal
VOGT_KI=profi build/fuh_tower_defense   # beim Spielen zusehen
```

Eine Partie dauert zwei bis vier Minuten. Jede Partie steht danach als Zeile in `ki.jsonl`: je Nacht Leben, Türme, Mauern, Käufe, Leerlauf am Tag, Stürze von
Wilma und Superkräfte. `VOGT_KI_SAAT` ändert den Zufall des Spielers; ganz gleich verlaufen zwei Partien trotzdem nicht immer.

## Ergebnisse

ERGEBNIS

## Was er nicht kann

- **Ganze Kampagne:** Jeder Ort beginnt frisch. Mit mehr gehaltenen Orten werden die Untoten zäher, das fehlt noch.
- **Freies Bauen:** Er nutzt nur die fünf vorbereiteten Plätze.
- **Ausrüstung, Gräber, Dungeons, Hordensturm:** lässt er aus.
- **Spaß:** misst er nicht. Dafür braucht es fremde Spieler.

`tools/simulate_balance.py` bleibt für den Vergleich einzelner Turmarten ([Balance](balance.md#ganze-partien-simulieren)).

## Für Programmierer

Alles steht in `ki.hpp` und läuft nur mit gesetztem `VOGT_KI`. Das System legt dieselben Ereignisse an wie Maus und Tasten (`runtime::Picked`,
`runtime::Command`). Neue Knöpfe lernt er in `decide()`, ein neues Profil ist eine Zeile in `profiles`. Tests: `tests/ki_test.cpp`, `tests/test_ki_spieler.py`.

**Herkunft und Schutzrechte:** eigener Code, feste Regeln ohne maschinelles Lernen und ohne fremde Bestandteile. Nicht prüfpflichtig: kein neues technisches
Verfahren, nur ein Testwerkzeug.
