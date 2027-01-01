# Horden, Massenvernichtung und Boni

> Status: **im Spiel**. Offen sind der Rammbock und eine Belohnung nach jeder Nacht.

Wenige einzelne Zombies machen das Spiel zäh. Künftig kommen ganze Schwärme, und der Spieler bekommt die Mittel, sie reihenweise wegzuräumen.

![300 Zombies stauen sich vor dem Tor in Adorf](../images/vision/konzept-horde.jpg)

*Messlauf im Spiel mit 300 Zombies.*

## Schritte

| Schritt | Inhalt | Stand |
| --- | --- | --- |
| 1 | Messen, Engine schneller machen, Schwarmverhalten | fertig |
| 2 | Fünf Nächte mit 72, 138, 214, 259 und 386 Gegnern in Pulks, Druckwellen, stärkere Flächenwaffen, neue Balance | fertig |
| 2b | [Öl und Feuer](../handbuch/fallen.md#öl-und-feuer), das Feuer springt über | fertig |
| 3 | Zombie-Katapult | fertig |
| 4 | Wutleiste, Superkräfte, Boni | fertig |

## Horde

- **Schwärme:** Die meisten sind schwach und kommen in dichten Pulks. Tanks, Ritter und Werfer bleiben selten und gefährlich.
- **Zombie-Katapult (im Spiel):** beschießt Mauern und Türme von weit hinten und schleudert Zombies über die Mauer. Wilma muss hinaus und es
  ausschalten. Eines kommt in Nacht 2, danach zwei je Nacht.
- **Später:** ein Rammbock fürs Tor, Zombies, die sich an der Mauer auftürmen.

## Massenvernichtung

- **Druckwelle (im Spiel):** Ölfass, Rollstein, Balken und Katapult schleudern Getroffene weg. Ein Fass im richtigen Moment räumt zwölf auf einmal ab.
- **Umkreis (im Spiel):** Auch die Magie trifft jetzt alle dicht um ihr Ziel.
- **Feuer (im Spiel):** Ölgräben und Pfützen, das Feuer springt im Schwarm über.
- **Wilma (im Spiel):** Der Rundumschlag schleudert Zombies weg.

![Ein Fass mitten im Pulk](../images/druckwelle.jpg)

## Wut, Superkräfte, Boni

Für Spieler erklärt im [Handbuch](../handbuch/wut.md), Zahlen in [`balance.json`](balance.md) unter `rage` und `bonus`.

![Walkürensturm](../images/walkuerensturm.jpg)

| Teil | So arbeitet er |
| --- | --- |
| Wut (`rage.hpp`) | Jeder Besiegte bringt 1 Punkt, in einer Serie bis 2,5. Während eine Superkraft wirkt, füllt sich nichts |
| Pfeilhagel | Geschosse vom Himmel auf zufällige Untote, überall auf der Karte. Zu jedem Treffer fliegen drei Pfeile nur fürs Auge |
| Feuerwalze | Eine Front läuft vom Ort nach außen. Wen sie erreicht, der brennt; alle paar Meter bleibt ein Feuer stehen |
| Walkürensturm | Alle 0,45 s stürzt eine Walküre auf den Zähesten, den noch keine hatte. Wilma steht dabei wieder auf |
| Boni | Zufall mit Netz: frühestens nach 12, spätestens nach 48 Besiegten. Die Saat liegt im Spielstand |

Wer wo steht, liefert die Engine (`runtime::Lookout`), Boni sind `runtime::Pickup`. Das System heißt `powerSystem()` in `powers.hpp`.

**Gemessen** in Adorf, der Spieler löst immer sofort aus: sieben bis acht Superkräfte in fünf Nächten. Mit halb so teurer Leiste gewann dieselbe
Aufstellung ohne einen einzigen Durchbruch, deshalb kostet eine Superkraft 150 Punkte. Wut ersetzt keine Verteidigung.

**Noch offen:** nach jeder Nacht eine von drei Belohnungen.

## Endlosmodus

Die festen Kampagnennächte bleiben bestehen. Für Version 1.0 ist zusätzlich [Hordensturm](endlosmodus.md) als eigenständige Überlebenspartie mit unbegrenzten aufeinanderfolgenden Nächten, variierenden Gegnergruppen und Nachtbelohnungen geplant. Die vorhandenen Spawn-Grenzen bleiben zunächst wirksam; der Modus erhöht nicht unbegrenzt die Zahl gleichzeitig aktiver Figuren.

## Technik

- **Pulks:** `nights` in [`balance.json`](balance.md) ist je Nacht eine Liste wie `{"at": 14, "zombie": 12}`. `at` zählt in Sekunden ab der Dämmerung, im
  Pulk mischen sich die Arten im Abstand von `spawnSeconds`.
- **Tests:** Die Mechanik prüft ein Testspiel mit kleinen Nächten (`tests/klein/balance.json`), die Horden laufen mit den echten Werten. Ein neues Feld in
  `balance.json` gehört deshalb in beide Dateien.
- **Abstand:** `spawnOf()` in `waves.hpp` setzt `SpawnRequest::space`: 1 m, Tank 1,8 m, König 3 m. Den Rest macht die Engine
  ([Mengen und Schwärme](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/game-logic.md#mengen-und-schwärme)).
- **Obergrenze:** 4000 Gegner je Nacht in `balance.json`, 4096 Figuren gleichzeitig in der Engine.
- **Ferne Modelle:** Jeder Untote hat eine zweite Fassung mit 280 bis 600 statt 2.200 bis 3.700 Dreiecken, die ab etwa 20 m zu sehen ist.
  Sie entsteht aus derselben Form mit gröberem Raster (`farVoxel` in `zombie.hpp`). Wer einen Gegner baut, gibt `ModelMesh::distant` mit;
  `models_test` prüft Größe, Bilder und Dreiecke.
- **Gemessen** mit Mauern und vier Türmen in Adorf, auf einem Server ohne Grafikkarte: 400 Zombies kosten im Mittel 2,6 ms je Takt, im
  langsamsten 5,1 ms. 16,7 ms wären erlaubt. Wie flüssig das Bild auf echter Hardware ist, muss noch gemessen werden.
- **Viele hundert:** 2000 Zombies liefen in Adorf gleichzeitig, der Spieltakt lag auf demselben Server bei rund 8 ms. Die Nächte der Kampagne
  bleiben kleiner. Auf Raspberry Pi 5 und echter Grafikkarte ist das nicht gemessen.

![400 Untote auf dem Marktplatz von Adorf, ein Testlauf](../images/grosse-horde.jpg)
