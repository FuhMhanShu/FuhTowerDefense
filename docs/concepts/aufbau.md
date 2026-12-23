# Aufbaustrategie

> Status: **3.1 umgesetzt** (Abschnitte ausbauen). Zombies nehmen bisher weiter ihren festen Weg durch die Lücke;
> Umwege (3.2) und Angriffe auf Mauern (3.3) fehlen noch.

![Palisade und Zaun am Markt, aus dem Spiel](../images/m3-bauabschnitte.png)

**So geht es:** Tagsüber einen Abschnitt anklicken, nochmal klicken baut die nächste Stufe. Zwei Reihen mit je vier
Abschnitten (7 m) sperren den Markt bis auf eine Lücke von 7 m: `wall-1` bis `wall-4` vor dem Markt, `wall-5` bis `wall-8`
vor der Basis. Material liegt in den Kisten (je 8 Holz, 5 Stein, 1 Eisen). Es reicht nie für alles.
Kosten und Stufen stehen in `sections.hpp`.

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
