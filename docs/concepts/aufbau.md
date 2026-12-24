# Aufbaustrategie

> Status: **M3 umgesetzt**: Abschnitte ausbauen, Zombies suchen die Lücke oder schlagen sie ein, am Tag wird
> repariert. Tore und Gräben lenken die Horde.

![Palisade und Zaun am Markt, aus dem Spiel](../images/m3-bauabschnitte.png)

**So geht es:** Tagsüber einen Abschnitt anklicken, nochmal klicken baut die nächste Stufe. Zwei Reihen mit je fünf
Abschnitten (7 m) sperren den Markt: `wall-1` bis `wall-5` vor dem Markt, `wall-6` bis `wall-10` vor der Basis. Material liegt in den Kisten (je 8 Holz, 5 Stein, 1 Eisen). Es reicht nie für alles.
Kosten und Leben stehen in [`balance.json`](balance.md), die Regeln in `sections.hpp`.

**Tore:** `wall-3` und `wall-8` in der Mitte jeder Reihe sind Tore. **T** öffnet und schließt sie, auch nachts: das gewählte
Tor, sonst alle. Offen ist es eine Lücke, zu ist es ein Abschnitt wie die anderen.

**Gräben:** Vor jedem anderen Abschnitt liegt ein Platz für einen Spießgraben (`ditch-1` …). Niemand kommt hinüber, und
kein Zombie kann ihn zerstören. Vor dem Tor gibt es keinen, so bleibt die Reihe nie ganz dicht: Gräben lenken alle zum Tor.

![Oben Tor zu und Graben fertig, unten Tor offen: Die Pfeile gehen hindurch](../images/m3-tor-graben.png)

**Flüsse:** Wasser ist in der Engine gesperrt, Brücken sind frei. Geprüft an der echten Elsterbrücke (Markneukirchner
Straße). Im Level selbst liegt die Elster 160 m östlich der Basis, die Horde kommt dort noch nicht vorbei.

![Zombies auf der Elsterbrücke, Testaufbau](../images/m3-bruecke.png)

**Umwege:** Bis zum Platz (`waypoint-2`) ist der Weg fest, danach nehmen die Zombies den kürzesten freien Weg zur Basis.
Tagsüber zeigen rote Pfeile, wo sie laufen werden, und ändern sich mit jedem Bau.

![Pfeile zeigen den Weg durch die Lücke](../images/m3-umweg.png)

**Angriff:** Ist die Reihe zu, nehmen Zombies höchstens etwa 60 m Umweg in Kauf (durch die Gassen wären es 100 m), sonst
schlagen sie den schwächsten Abschnitt ein. Sie verteilen sich davor, das HUD warnt, und die Pfeile zeigen den Abschnitt
schon am Tag. Eine offene Lücke nehmen sie immer lieber.

| Stufe | Hält aus | Reparatur |
| --- | --- | --- |
| Zaun | 30 | Anteil von 5 Holz |
| Palisade | 120 | Anteil von 12 Holz |
| Steinmauer | 500 | Anteil von 10 Stein, 2 Eisen |
| Holztor | 80 | Anteil von 6 Holz, 1 Eisen |
| Eisentor | 350 | Anteil von 6 Stein, 3 Eisen |

Je Sekunde schlägt ein Zombie 1 ab, ein Runner 0,7, ein Tank 8. Unter 60 % sieht der Abschnitt beschädigt aus. Bei 0 ist er
weg und muss neu gebaut werden. Türme schießen 18 m weit und erreichen damit die Angreifer vor der nächsten Reihe.

![Links Angriff auf die Palisade, rechts Bresche in der Steinmauer](../images/m3-angriff.png)

Tagsüber wird nicht nur gelootet, sondern auch die Ortschaft abgeriegelt. Ziel ist, die Horden
auf wenige Engstellen zu lenken, an denen Türme und Fallen wirken.

| Stufe | Kosten | Wirkung |
| --- | --- | --- |
| Zaun | 5 Holz | Bremst kurz |
| Palisade | 12 Holz | Hält Grunts und Runner |
| Steinmauer | 10 Stein, 2 Eisen | Hält auch Tanks, Platz für Türme |
| Holztor, Eisentor | 6 Holz, 1 Eisen; dann 6 Stein, 3 Eisen | Lücke auf Knopfdruck |
| Spießgraben | 8 Holz | Unüberwindbar, lenkt zum Tor |

Flüsse und Hänge aus den Geo-Daten dienen als natürliche Sperren.

## Entschieden

- **Nie ganz sicher:** Komplett abriegeln ist erlaubt. Zombies ohne kurzen freien Weg greifen dann den
  schwächsten Abschnitt an. Schäden werden am nächsten Tag repariert.
- **Feste Bauabschnitte:** Jede Ortschaft hat vorgegebene Abschnitte, die man ausbaut.
  Freies Ziehen von Mauern kommt höchstens später.
- **Nicht in M1:** Die Aufbaustrategie ist [Meilenstein M3](../roadmap.md). Sie braucht TD-06 (Platzierung) und
  die spätere TD-04-Stufe (Pfade bei neuen Hindernissen).

![Belagerungsplan](../images/vision/konzept-bau-plan.png)
![Baumodus](../images/vision/konzept-bau-modus.png)
![Ausbaustufen](../images/vision/konzept-bau-stufen.png)

*Konzeptzeichnungen, keine Spielszenen.*
