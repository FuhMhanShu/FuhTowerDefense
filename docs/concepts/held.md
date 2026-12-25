# Der Held

> Status: **in Arbeit** (M5). Die Tabelle [Schritte](#schritte) zeigt, was schon im Spiel ist.

> Die Spielfigur heißt laut [Story](story.md#figuren) **Wilma**. Im Spiel ist noch der alte Held zu sehen; Figur, Stimme und Texte folgen in
> Schritt 5.4d der [Roadmap](../roadmap.md). Bis dahin heißt sie hier und im Handbuch „der Held“, so wie auf dem Bildschirm.

Der Held ist die Figur des Spielers. Er befehligt die Verteidigung, zieht am Tag los und bringt die Beute heim. Langfristig
erkundet er das [ganze Vogtland](offene-welt.md).

**Leitidee:** Tower Defense trifft Action-Rollenspiel im Stil von Diablo. Am Tag kämpft sich der Held durch Horden und Dungeons und wird
stärker, in der Nacht zahlt sich das in der Verteidigung aus. So gibt es über viele Stunden etwas zu erreichen, nicht nur drei Nächte.

![Held mitten in einer Horde](../images/vision/konzept-held-abenteuer.jpg)

*Konzeptgrafik, keine Spielszene.*

## Tag

- **Steuerung:** aus der Strategiekamera, in der Betriebsart „Held“ ([Anzeige](../handbuch/README.md#zwei-betriebsarten)). Boden anklicken heißt laufen, Gegner anklicken heißt angreifen, Kiste anklicken heißt plündern.
- **Gegner am Tag:** Kleine Gruppen bewachen Gräber und Höhlen. Wer näher kommt, weckt sie ([Handbuch](../handbuch/orte.md#gräber-und-höhle)).
- **Je weiter draußen,** desto stärker die Gegner und desto besser die Beute: Höfe, Friedhof, Steinbruch, [Dungeons](dungeons.md).
- **Rückweg:** Zur Dämmerung sollte er zurück sein.
- **Fällt er,** verliert er die getragene Beute und steht am nächsten Morgen wieder an der Basis. Das Spiel geht weiter.

## Nacht

Er befehligt wie bisher Türme, Tore und Fallen, kann selbst mitkämpfen und stärkt Türme in seiner Nähe leicht.

## Skills und Ausrüstung

Erfahrung gibt es für Tagkämpfe und Funde, getrennt von den Skillpunkten der Türme. Wer besser wird, kommt weiter und schneller ins Land und
trägt mehr heim.

| Zweig | Wirkung |
| --- | --- |
| Kämpfer | mehr Schaden und Leben |
| Kundschafter | schneller, erholt sich schneller |
| Plünderer | bringt mehr heim |

Ausrüstung (Waffe, Rüstung, Tasche) kommt aus Dungeons und bewachten Kisten.

![Ausrüstung, Fund und Skillbaum](../images/vision/konzept-held-ausruestung.jpg)

*Konzeptgrafik, keine Spielszene.*

## Was lange motiviert

| Baustein | Idee |
| --- | --- |
| **Aktive Fähigkeiten** | Rundumschlag, Sprung, Schildstoß, Kriegsruf; auf Tasten mit Abklingzeit |
| **Zufällige Beute** | Seltenheiten von gewöhnlich bis einzigartig, jedes Stück mit eigenen Werten |
| **Stufen** | Erfahrung hebt die Stufe des Helden, jede Stufe gibt einen Skillpunkt |
| **Gegnerhorden** | auch am Tag Gruppen mit Anführern, die besondere Eigenschaften und bessere Beute haben |
| **Beide Seiten hängen zusammen** | Funde verbessern Türme und Mauern, gehaltene Orte bringen Händler, Schmied und Vorräte |
| **Schwierigkeitsgrade** | gehaltene Orte lassen sich mit stärkeren Horden und besserer Beute erneut spielen |

Der Kampf bleibt aus der Strategiekamera steuerbar, damit Bauen und Kämpfen nicht getrennte Spiele werden.

## Technik

- `held.hpp`: Befehle, Rundgang zu den Kisten, Erholung und Rückkehr am Morgen. `heromodel.hpp`: Modell und Bewegungen.
- Laufen, Zuschlagen und Schaden kommen aus der Engine (`runtime::Hero`). Er nutzt dieselbe Wegsuche wie die Horde, kommt aber durchs eigene
  geschlossene Tor (`Obstacle::friendGap`).
- `lairs.hpp`: Wächter wecken, Beute, Rückzug zur Dämmerung. Plätze sind `lair-1` bis `lair-3` (nah nach fern) und `lair-rock` für den Fels.
  Dass Wächter ihm nachstellen und umkehren, macht die Engine (`SpawnRequest::hunt`).
- `gear.hpp`: Regeln für Stufen, Können und Funde, ohne Engine rechenbar. `growth.hpp`: Erfahrung, Fähigkeiten und Knöpfe im Spiel.
  Zufall kommt aus einer Saat im Spielstand: Neu laden ändert einen Fund nicht.
- `crypt.hpp`: Eingang, Treppe und Rückruf zur Dämmerung.
- Startplatz ist `held` im Level, Werte stehen unter `hero` in [`balance.json`](balance.md).

## Schritte

| Schritt | Inhalt | Stand |
| --- | --- | --- |
| 5.1 | läuft, kämpft, plündert ([Handbuch](../handbuch/held.md)) | im Spiel |
| 5.2 | zwei Gräber und eine Höhle je Karte mit Wächtern, Beute nach Entfernung, Tag 150 s | im Spiel |
| 5.3 | [Gruft unter Adorf](dungeons.md), Spielstand am Tag | im Spiel |
| 5.4 | Stufen, Skillbaum, erste aktive Fähigkeiten, Ausrüstung mit zufälligen Werten | im Spiel |
