# KI-Spieler für Testläufe

> Status: **läuft**. Er ersetzt keine Menschen, findet aber über Nacht, wo ein Ort zu leicht oder zu schwer ist.

Der KI-Spieler spielt einen Ort bis zum Ende: im echten Spiel, mit denselben Knöpfen, Preisen und Wartezeiten wie du. Er sieht nur, was auch die Anzeige
zeigt, und macht einen Handgriff nach dem anderen.

## Die drei Spieler

| | Anfänger | Normal | Profi |
| --- | --- | --- | --- |
| Ein Handgriff alle | 3,5 s | 1,4 s | 0,6 s |
| Türme | eine Lieblingsart, Ausbau erst am Ende | gemischt, dann reihum ausbauen, nur am Tag | wie Normal, Ausbau schon vor dem fünften Turm |
| Kisten am Tag | eine | alle | alle |
| Mauern und Fallen | keine | Reihe vor der Basis, 2 Fallen | Reihe vor der Basis, 6 Fallen |
| Können und Aspekte | nein | ja | ja |
| Wilma im Kampf | nein | ja, mit Fähigkeiten | ja, früher und öfter |
| Superkraft | nach 12 s | nach 2 s ab 5 Untoten | passend zur Lage ab 8 |
| Ruft die Nacht | nie | wenn nichts mehr zu tun ist und alles steht | ebenso |

Kann er etwas nicht bezahlen, spart er darauf. In Gesprächen sagt er nein, weil er den Ort nicht verlässt.

## Starten

```sh
python3 tools/ki_spieler.py --orte adorf,syrau --saaten 2 --parallel 2
python3 tools/ki_spieler.py --orte alle --profile normal
VOGT_KI=profi build/fuh_tower_defense --level adorf   # beim Spielen zusehen
```

Alle Läufe starten mit `--skip-scenes`: Zwischenszenen enden sofort und kosten keine Spielzeit.

Eine Partie dauert zwei bis vier Minuten. Jede Partie steht danach als Zeile in `ki.jsonl`: je Nacht Leben, Türme, Mauern, Käufe, Leerlauf am Tag, Stürze von
Wilma und Superkräfte. `VOGT_KI_SAAT` ändert den Zufall des Spielers; ganz gleich verlaufen zwei Partien trotzdem nicht immer.

## Ergebnisse

Stand 02.01.2027: Bauzeit je Turmart, zweite Seite in allen Orten, Untote je Nacht 70 % zäher, in fünf Orten weniger (`toughNights`). Je eine Partie, Leben nach jeder Nacht
(Start: 40):

| Ort | Anfänger | Normal | Profi |
| --- | --- | --- | --- |
| Adorf | 40 26 10 **0** | 40 26 26 26 26 | 40 36 31 31 31 |
| Osterburg | nicht gemessen | 40 40 40 40 40 | nicht gemessen |
| Elsterberg | nicht gemessen | 40 40 40 40 25 | nicht gemessen |
| Syrau | nicht gemessen | 40 37 30 30 15 | nicht gemessen |
| Markneukirchen | nicht gemessen | 40 40 40 40 40 | nicht gemessen |
| Greiz | nicht gemessen | 40 38 38 38 23 | nicht gemessen |
| Landwüst (drei Nächte) | nicht gemessen | 39 32 32 | nicht gemessen |
| Mylau | nicht gemessen | 40 38 38 38 38 | nicht gemessen |
| Pöhl | nicht gemessen | 40 30 30 30 15 | nicht gemessen |
| Schöneck | nicht gemessen | 35 18 18 18 6 | nicht gemessen |
| Schneckenstein | nicht gemessen | 40 30 30 30 24 | nicht gemessen |
| Erlbach | nicht gemessen | 40 24 24 24 10 | nicht gemessen |
| Voigtsberg | nicht gemessen | 40 25 25 25 25 | nicht gemessen |
| Bad Elster, Aschberg (drei Nächte) | nicht gemessen | 40 40 40 | nicht gemessen |
| Plauen | nicht gemessen | 37 27 27 27 12 | 37 37 35 35 20 |

**Was daraus folgt:**

- **Der normale Spieler verliert jetzt Leben,** hält aber jeden Ort. Osterburg, Markneukirchen, Bad Elster und Aschberg sind für ihn noch zu leicht.
- **Überall 70 % war zu viel:** Schöneck, Erlbach und Voigtsberg fielen dann, Mylau einmal. Eine zweite Partie in Adorf endete mit 31 statt 26, so groß ist der Zufall.
- **Wer fast nichts tut, verliert Adorf** in der vierten Nacht.
- **Zwei Mauerreihen waren schlechter als eine:** Mit denselben Türmen verlor der Profi Adorf, sobald er auch die vordere Reihe baute. Vermutlich reicht das
  Material dann für keine Reihe richtig, und die Horde bricht gesammelt durch. Er baut deshalb nur noch die hintere.
- **Frisch begonnen:** Auf der Reise kommen bis zu 40 % für gehaltene Orte dazu, aber auch Ausrüstung, Stufen und Baupläne. Das ist nicht gemessen.

**Hängt eine Nacht,** meldet er nach 400 Sekunden mit `KI-Haenger`, welche Untoten wo stehen, und gibt nach 800 mit `haengt` auf. So fiel auf, dass zwei große
Untote endlos um einen Wegpunkt kreisten (behoben in der FuhGameEngine).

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
