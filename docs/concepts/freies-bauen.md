# Freies Bauen: Technik

> Bedienung und Bilder stehen im [Handbuch](../handbuch/tuerme.md#bauen-wo-du-willst).

Türme, Fallen, Mauern, Tore und Gräben stehen, wo der Spieler will.

## Ablauf

1. Eine Karte (`hud:tower-0`, `hud:place-boulder` …) legt in `placing.hpp` ein `runtime::Siting` an: Modell, Grundfläche, Reichweite, Abstände.
2. Die Engine zeigt die Vorschau an der Maus und prüft den Boden. Der Klick kommt als `runtime::Picked` mit `ground`, `at` und `fits` zurück.
3. Nach der Zahlung legt das Spiel ein `runtime::Site` an. Ab da ist der Platz eine gewöhnliche Platzierung: Turm, Falle, Feuer und Klang
   benutzen dieselben Systeme wie an den vorbereiteten Plätzen.

Freie Plätze bekommen die nächsten Nummern: `tower-slot-6`, `boulder-3`, `barrel-5`. Mauern zählen ab `wall-11`, Gräben ab `ditch-11`, frei gesetzte Tore heißen `gate-11`. So bleibt alter Code und jeder alte Spielstand gültig.

## Mauern ziehen

`Siting::piece` schaltet die Engine auf Linien um (`lineKinds` in `placing.hpp`). Jedes passende Stück wird einzeln bezahlt: Reicht das Material
nicht für alle, stehen die ersten. Danach sind es gewöhnliche Abschnitte in `walls.hpp`. `rowOf` findet verbundene Stücke für „Ganze Reihe“.

## Regeln

| Regel | Wo |
| --- | --- |
| Höchstzahl und Aufschlag | `free` in [`balance.json`](balance.md) |
| Abstand: Basis 7 m, Burg 9 m, Gräber der Horde 14 m | `siting.away` in `placing.hpp` |
| Boden frei und eben genug | `runtime::siteFits` der Engine |
| Nicht in oder an Häuser, Burgen, Kulissen, nicht unter Dächer | `runtime::siteClear` der Engine: Kollision des ganzen Turms bis zu den Zinnen |
| Weg ganz zugebaut: Die Horde schlägt sich durch einen Turm | `Obstacle` mit Leben |
| Alles voller Gräben: Die Horde füllt einen auf (`walls.ditchFill`), aber erst ab 400 m Umweg | `Obstacle::shielded` |
| Verbrauchtes und Zerstörtes gibt den Platz am Tag frei | `placingSystem` |

Der Turm steht auf der höchsten Stelle seiner Grundfläche. Darunter reicht das Modell `tower-footing` bis in den Hang.

## Testen

`--pick hud:tower-0,site:-50/12` setzt einen Turm, `hover:X/Z` zeigt nur die Vorschau. `hud:group-2,hud:place-wall,site:-74/14,site:-50/13` zieht einen Zaun. Der CI-Lauf „Freies Bauen“ prüft belegten Boden,
Höchstzahl, Spielstand und eine Nacht.

**Offen:** Die Preise der zusätzlichen Türme sind gerechnet, nicht über ganze Reisen durchgespielt.
