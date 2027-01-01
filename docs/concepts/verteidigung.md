# Verteidigung: Seiten und Bauzeit

> Status: **läuft**, die zweite Seite bisher nur in Adorf.

Ziel: Der Tag soll Zeit für Nebenaufgaben lassen, und wo du zuerst baust, soll zählen.

## Woher die Horde kommt

`balance.json`, Abschnitt `sides`: je Ort eine Platzierung (`from`) und je Nacht ein Anteil (`share`, 0 bis 0,6).

- Die Verteilung ist gleichmäßig und immer gleich (`fromSide()` in `enemies.hpp`).
- Anführer und Zombie-Katapulte kommen immer auf der Hauptstraße. Im Tutorial und im Hordensturm gibt es keine zweite Seite.
- Wer von der Seite kommt, sucht sich den Weg zur Basis selbst.

**Ein neuer Ort** braucht eine Platzierung `zombie-spawn-2` auf einer freien Straße, 80 bis 190 m Laufweg von der Basis und abseits des Hauptwegs.
Eine Suche auf dem Wegegitter hat am 01.01.2027 in allen 16 Orten mindestens eine solche Stelle gefunden. Ob sie gut aussieht, muss man ansehen.

## Bauzeit

`balance.json`, Abschnitt `build`: Bautrupps, Dauer je Stufe und Wilmas Hilfe. Eine Dauer von 0 heißt sofort fertig, so bleibt das Testspiel `tests/klein` schnell.

| Datei | Inhalt |
| --- | --- |
| `works.hpp` | Zustand der Baustellen, Spielstand, `underWork()` für Mauern, Fallen und Türme |
| `bau.hpp` | Ablauf, Anzeige, Gerüste |

Ein Turm im Bau steht schon im Weg, hat aber Reichweite 0. Ein Mauerstück beginnt mit einem Viertel seiner Kraft. Baustellen bleiben beim Verlassen des Ortes stehen.

## Offen

- Zweite Seite in den übrigen 15 Orten
- Beute, die das Bauen beschleunigt
- Prüfen mit echten Spielern und auf dem Pi 5

**Schutzrechte:** nicht prüfpflichtig, Spielregeln, Zeitgeber und eigene Modelle ohne fremde Bestandteile.
