# Level Markneukirchen

![Der Markt mit Riesengeige, Pavillon und Kirche](../images/markneukirchen.jpg)

Starten: `build/fuh_tower_defense . --level markneukirchen`. Auf der [Reise](../handbuch/reise.md) ruft der Ort, sobald Adorf gehalten ist. In der
[Story](story.md#markneukirchen) ist es Kapitel 2d von Akt I.

## Idee

Die Stadt des Musikinstrumentenbaus bekommt Untote, die spielen. Der Riss mischt die Zeiten: 1354 ziehen Musikanten durch den Ort, deren Geigen,
Trommeln und Tuben hier erst Jahrhunderte später gebaut werden. Sie kämpfen kaum selbst, sie treiben die anderen an.

![Die Totenkapelle](../images/totenkapelle.jpg)

| Ort | Aufgabe |
| --- | --- |
| Straße im Osten | hier kommt die Horde aus dem Riss, zwei Pulverfässer |
| Riesengeige | sperrt mit den Abschnitten 1 bis 5 den Markt, dazu Rollstein 1, Balkenfalle 1 und zwei Fässer |
| Pavillon | sperrt mit den Abschnitten 6 bis 10 den Markt, davor Balkenfalle 2, dahinter Rollstein 2 |
| Kleine Burg vor der Kirche | Basis |

Geige und Pavillon sind fest. Die Mauern schließen genau die Lücken bis zu den Häusern, ein Schlupfloch gibt es nicht.

## Was echt ist und was nicht

- **Echt:** Straßen, Häuser, Bäche und Gelände der Altstadt aus [OpenStreetMap und offenen Höhendaten](../../CREDITS.md), Stand 26.12.2026. Der Markt mit
  der Kirche St. Nicolai am Westende, wie er heute liegt. Der Ort hieß 1357 Nuenkirchin und bekam 1360 Marktrechte wie Adorf
  ([Wikipedia](https://www.wikiwand.com/en/articles/Markneukirchen)). Die Geigenmacher-Innung von 1677 gilt als älteste noch bestehende
  Musikinstrumentenbauer-Innung Deutschlands ([Handwerkskammer Chemnitz](https://www.hwk-chemnitz.de/fileadmin/user_upload/Presse/Deutsche-Handwerkszeitung/250523_DHZ_Musikwinkel.pdf)).
- **Erfunden:** Fachwerk an allen Häusern, Höfe und Felder, Riesengeige, Pavillon, Gräber und Höhle, alle Figuren. Die heutigen Grundrisse sind jünger als 1354.
  Zwei Häuser, die heute mitten auf dem Markt stehen, fehlen.

## Technik

- **Karte:** `assets/geo/markneukirchen.*`, ausgeschnitten mit `tools/crop_geo.py` (800 × 800 m). Platzierungen: `tools/make_markneukirchen.py`.
- **Musikanten:** `band.hpp`, Werte in `balance.json` ([Gegner](gegner.md)). Die Wirkung auf andere ist die `Aura` der Engine.
- **Eigene Nächte:** `placeNights` in `balance.json`. So kann jeder Ort seine eigene Mischung bekommen.
- **Kulissen:** `musikstadt.hpp`.
- **Musik:** Nachts läuft der `totentanz`, eingetragen als `music` beim Ort in `assets/reise.json`. Die Instrumente der Untoten spielen in derselben Tonart.
