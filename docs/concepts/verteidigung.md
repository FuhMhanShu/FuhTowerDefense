# Verteidigung: Seiten und Bauzeit

> Status: **läuft**, die zweite Seite gibt es in allen 16 Orten.

Ziel: Der Tag soll Zeit für Nebenaufgaben lassen, und wo du zuerst baust, soll zählen.

## Woher die Horde kommt

`balance.json`, Abschnitt `sides`: je Ort eine Platzierung (`from`) und je Nacht ein Anteil (`share`, 0 bis 0,6).

- Die Verteilung ist gleichmäßig und immer gleich (`fromSide()` in `enemies.hpp`).
- Anführer und Zombie-Katapulte kommen immer auf der Hauptstraße. Im Tutorial und im Hordensturm gibt es keine zweite Seite.
- Wer von der Seite kommt, sucht sich den Weg zur Basis selbst.

**Ein neuer Ort** braucht eine Platzierung `zombie-spawn-2`, 90 bis 135 m Laufweg von der Basis:

- Mindestens zwei Bauplätze liegen höchstens 18 m neben dem Weg (Reichweite der Armbrust), zusammen auf rund 45 m. Sonst läuft die Seite
  unbehelligt durch: In einem Versuch ohne diese Regel verlor der normale KI-Spieler neun von 13 gemessenen Orten.
- Ein Teil des Wegs liegt abseits der Hauptstraße.
- Liegen Platzierungen weiter als rund 175 m auseinander, braucht die Landschaft `"walkAll": true`, sonst fehlt am Rand der Boden.

## Bauzeit

`balance.json`, Abschnitt `build`: Bautrupps, Dauer je Turmart und Stufe (`archer`, `catapult`, `frost`, `magic`) und Wilmas Hilfe. Eine Dauer von 0 heißt sofort fertig, so bleibt das Testspiel `tests/klein` schnell.

| Datei | Inhalt |
| --- | --- |
| `works.hpp` | Zustand der Baustellen, Spielstand, `underWork()` für Mauern, Fallen und Türme |
| `bau.hpp` | Ablauf, Anzeige, Gerüste |

Ein Turm im Bau steht schon im Weg, hat aber Reichweite 0. Ein Mauerstück beginnt mit einem Viertel seiner Kraft. Baustellen bleiben beim Verlassen des Ortes stehen.

## Bausätze

Beute, die das Bauen beschleunigt: Ein Bausatz stellt die vorderste Baustelle sofort fertig (`useKit()` in `works.hpp`).

- **Vorrat:** der Spielwert `kits` in `game.json`. Er reist mit wie Gold; alte Spielstände beginnen bei 0.
- **Fundorte:** `build.kitsPerLair` (je Lager, im hintersten einer mehr) und `build.kitChest` (jede wievielte Truhe im Land) in `balance.json`.
- **Kaufen** kann man sie nicht, sonst wäre Gold wieder gleich Bauzeit.

## Minikarte

Gewünscht am 01.01.2027. Die Engine zeichnet (`hud::HudMap`), das Spiel sagt, was darauf steht.

- **Zustand und Alarme:** `minimap.hpp`. Ein Alarm beginnt, wenn ein Bauwerk Kraft oder der Ort Leben verliert, und dauert 5 Sekunden, bei Zerstörung 10.
- **Marken, Farben, Sichtweiten:** `miniMapHud()` in `hud.hpp`.
- **Nicht dabei:** Dungeons, das offene Land und das Tutorial. Häuser versperren keine Sicht.

## Offen

- Prüfen mit echten Spielern und auf dem Pi 5

**Schutzrechte:** nicht prüfpflichtig, Spielregeln, Zeitgeber und eigene Modelle ohne fremde Bestandteile.
