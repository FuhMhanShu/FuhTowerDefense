# Tutorial 5: Neuen Ort auf die Reisekarte setzen

Ein neuer Ort braucht einen Befehl und kein C++. Nötig sind Python mit numpy und Pillow.

```sh
python3 tools/new_place.py netzschkau Netzschkau 12.40 50.70 --about Marktflecken --road elsterberg
build/fuh_tower_defense . --level netzschkau
```

Kennung, Name, Länge und Breite in Grad, zweite Zeile auf der Karte und der Nachbarort, zu dem die Straße führt. Der Ort ist sofort spielbar:
ein Dorf auf einer Kuppe mit Auffahrt, Bauplätzen, Mauern, Fallen, Kisten, Gräbern und Höhle. Steht er schon als Ankündigung auf der Karte,
reicht die Kennung: `python3 tools/new_place.py plauen`.

## Anpassen

| Was | Wo |
| --- | --- |
| Name, Lage, Bild, Hilferuf, Dank, Nachschub | `assets/reise.json`, Liste `places` |
| Ab wie vielen gehaltenen Orten er ruft | dort `needs`: 0 sofort, 1 nach dem ersten Ort |
| Straßen auf der Karte | dort `roads` |
| Kleine Dungeons an einer Straße | dort `ways`, das Level baut `tools/make_ways.py` |
| Gelände, Straßen, Häuser, Bauplätze | `tools/make_<ort>.py`, danach neu ausführen |
| Häuschen auf dem Kartenbild | `python3 tools/make_map.py` malt die Karte neu |

Das Spiel prüft `reise.json` beim Start und nennt bei einem Fehler die Stelle. Ohne Level in `levels/` bleibt ein Ort als Ankündigung grau.

## Wissen

- **Englisch:** `python3 tests/check_texts.py` nennt die neuen Sätze, die in `texts/en/orte.json` noch fehlen ([Texte und Sprachen](../concepts/texte.md)).
- **Ende der Reise:** Die Kampagne endet in Plauen. Neue Orte sind Zusatz und können immer gehalten werden.
- **Ladebildschirm:** Name und Unterzeile in `assets/laden.json` eintragen, dann `python3 tools/make_loading_pictures.py ORT` für das Bild. Ohne Eintrag stehen Spielname und Balken da.
- **Offene Welt:** Ein neuer Ort ist zuerst nur über die Reisekarte erreichbar. Sein Tor im [Land](../concepts/offene-welt.md#das-land) entsteht, wenn `tools/make_land.py` neu läuft.
- **Alte Spielstände** laufen weiter. Nur eine schon gewonnene Reise bleibt gewonnen.
- **Schwierigkeit:** Sie wächst höchstens bis `toughPlaces` in `balance.json`, damit viele Orte spielbar bleiben.
- **Eigene Burgen und Ruinen** sind Modelle in C++, Vorbild sind `osterburg.hpp` und `elsterberg.hpp`. Alles andere geht ohne.
- **Plätze:** Die Horde findet Wege höchstens auf 192 × 192 m rund um ihren Weg. Gräber, Höhle und Kisten müssen darin liegen.

Prüfen: `python3 tests/check_project.py` und `build/journey_test`.
