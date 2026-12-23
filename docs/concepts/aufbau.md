# Aufbaustrategie

> Status: **3.1 und 3.2 umgesetzt**: Abschnitte ausbauen, Zombies suchen sich die Lücke.
> Angriffe auf Mauern und Reparatur (3.3) fehlen noch.

![Palisade und Zaun am Markt, aus dem Spiel](../images/m3-bauabschnitte.png)

**So geht es:** Tagsüber einen Abschnitt anklicken, nochmal klicken baut die nächste Stufe. Zwei Reihen mit je fünf
Abschnitten (7 m) sperren den Markt: `wall-1` bis `wall-5` vor dem Markt, `wall-6` bis `wall-10` vor der Basis. Material liegt in den Kisten (je 8 Holz, 5 Stein, 1 Eisen). Es reicht nie für alles.
Kosten und Stufen stehen in `sections.hpp`.

**Umwege:** Bis zum Platz (`waypoint-2`) ist der Weg fest, danach nehmen die Zombies den kürzesten freien Weg zur Basis.
Tagsüber zeigen rote Pfeile, wo sie laufen werden, und ändern sich mit jedem Bau. Alle Stufen sperren gleich gut. Bis 3.3
bleibt in jeder Reihe eine Lücke offen, sonst kämen die Zombies nicht weiter und die Nacht würde nie enden.

![Pfeile zeigen den Weg durch die Lücke](../images/m3-umweg.png)

Tagsüber wird nicht nur gelootet, sondern auch die Ortschaft abgeriegelt. Ziel ist, die Horden
auf wenige Engstellen zu lenken, an denen Türme und Fallen wirken.

| Stufe | Kosten | Wirkung |
| --- | --- | --- |
| Zaun | 5 Holz | Bremst kurz |
| Palisade | 12 Holz | Hält Grunts und Runner |
| Steinmauer | 10 Stein, 2 Eisen | Hält auch Tanks, Platz für Türme |

Dazu Tore und Gräben. Flüsse und Hänge aus den Geo-Daten dienen als natürliche Sperren.

## Entschieden

- **Nie ganz sicher:** Komplett abriegeln ist erlaubt. Zombies ohne freien Weg greifen dann den
  schwächsten Abschnitt an. Schäden werden am nächsten Tag repariert.
- **Feste Bauabschnitte:** Jede Ortschaft hat vorgegebene Abschnitte, die man ausbaut.
  Freies Ziehen von Mauern kommt höchstens später.
- **Nicht in M1:** Die Aufbaustrategie ist [Meilenstein M3](../roadmap.md). Sie braucht TD-06 (Platzierung) und
  die spätere TD-04-Stufe (Pfade bei neuen Hindernissen).

![Belagerungsplan](../images/vision/konzept-bau-plan.png)
![Baumodus](../images/vision/konzept-bau-modus.png)
![Ausbaustufen](../images/vision/konzept-bau-stufen.png)

*Konzeptzeichnungen, keine Spielszenen.*
