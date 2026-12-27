# Orte halten

> Status: **geplant**, Entscheidung vom 27.12.2026. Heute sind gehaltene Orte für immer sicher und schicken Nachschub ([Reise](../handbuch/reise.md)).

Wer einen Ort dreimal durch die Nacht gebracht hat, hat ihn gewonnen, aber nicht für immer. Der Vogt will jeden Ort zurück
([Story](story.md#der-kern-der-ruf-des-vogts)). Dafür muss Wilma **nicht danebenstehen**: Der Ort verteidigt sich mit dem, was dort gebaut ist.

## So spielt es sich

1. **Unterwegs:** Wilma ist in Elsterberg, in Adorf wird es auch Nacht.
2. **Am Morgen** kommt ein Bote: „Adorf: 74 Untote abgewehrt, ein Turm beschädigt.“
3. **Die Karte** zeigt je Ort, wie sicher er ist und wann es eng wird.
4. **Rückkehr:** jederzeit möglich, über die Karte oder zu Fuß. Wilma baut aus, repariert oder verteidigt die nächste Nacht selbst.

## Zustände

| Zustand | Bedeutung |
| --- | --- |
| **Sicher** | hält die nächsten drei Nächte ohne Hilfe |
| **Angespannt** | hält, verliert aber Leben und Bauten |
| **In Not** | fällt voraussichtlich in der nächsten Nacht. Die Karte meldet das **mindestens zwei Nächte vorher** |
| **Gefallen** | kein Nachschub mehr, zurückerobern wie heute |

## So wird gerechnet

Ohne Wilma läuft kein ganzes Level mit, das wäre für den Raspberry Pi zu viel. Stattdessen ein kurzer Vergleich je Nacht:

- **Stärke des Ortes:** Schaden je Sekunde aller Türme mit Stufen und Skills, Haltezeit der Mauern, Fallen und die Besatzung.
- **Stärke des Angriffs:** wächst langsam mit den Tagen und mit der Zahl der gehaltenen Orte.
- **Ergebnis:** Verluste an Leben, Mauern und Türmen. Alles ist aus dem Spielstand berechnet, neu laden ändert nichts.

Die Formel wird an echten Nächten geeicht: Der automatische Test spielt eine Nacht aus und vergleicht mit der Rechnung.

## Damit es keine Pflichtarbeit wird

- **Immer nur wenige Angriffe:** höchstens ein ferner Ort je Nacht wird ernsthaft angegriffen, das Horn ruft reihum.
- **Besatzung:** Leute aus gehaltenen Orten reparieren morgens selbst, bezahlt aus dem Nachschub des Ortes.
- **Guter Ausbau hält lange:** Wer Baupläne einsetzt ([Beute und Ausbau](beute-ausbau.md)), hat viele Tage Ruhe.
- **Kein Ort fällt ohne Warnung,** und nichts geht endgültig verloren.

## Reihenfolge

1. Rechnung, Zustände und Morgenbericht für ferne Orte.
2. Anzeige auf der Reisekarte: Sicherheit, Warnung, Rückkehr mit einem Klick.
3. Bauen an gehaltenen Orten und die eigene Verteidigung einer späteren Nacht.
4. Besatzung, die repariert.

## Technik

Jeder Ort hat schon einen eigenen Zustand (`journey.hpp`, `placeParts`): Türme, Mauern, Fallen, freie Bauten, Leben. Die Rechnung braucht deshalb kein
geladenes Level und passt in eine Funktion mit Test, ähnlich `tests/journey_test.cpp`.
