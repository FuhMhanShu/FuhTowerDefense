# Wilma, die Heldin

> Status: **in Arbeit** (M5). Die Tabelle [Schritte](#schritte) zeigt, was schon im Spiel ist.

![Wilma von vorn, von hinten und aus der Nähe](../images/wilma.jpg)

Wilma ist die Figur des Spielers ([Story](story.md#figuren)). Sie befehligt die Verteidigung, zieht am Tag los und bringt die Beute heim. Langfristig
erkundet sie das [ganze Vogtland](offene-welt.md).

**Leitidee:** Tower Defense trifft Action-Rollenspiel im Stil von Diablo. Am Tag kämpft sie sich durch Horden und Dungeons und wird
stärker, in der Nacht zahlt sich das in der Verteidigung aus. So gibt es über viele Stunden etwas zu erreichen, nicht nur fünf Nächte.

![Held mitten in einer Horde](../images/vision/konzept-held-abenteuer.jpg)

*Konzeptgrafik, keine Spielszene.*

## Persönlichkeit und Herkunft

Wilma ist 19, frech, geschickt und stur. Die Sagen, Burgen und Geschichte ihrer Heimat faszinieren sie seit der Kindheit. Sie baut ihre Belagerungsmaschinen selbst und glaubt zunächst, jedes Problem mit Technik lösen zu können. Im Prolog folgt sie einer Erscheinung ihrer Ahnen freiwillig durch den Riss. Ihre Reise lehrt sie, Schutz nicht mit Kontrolle zu verwechseln und Verantwortung zu teilen. Die Erklärung ihrer ungewöhnlichen Rückkehr nach einer Niederlage bleibt bis zum Finale verborgen; siehe [Story (Spoiler)](story.md#wilma-und-das-erbe-der-ahnen).

## Aussehen

Vorbild sind die **Walküren und Schildmaiden** der nordischen Sagen, etwa Brünhild. Wilma trägt das als Kostüm vom Mittelaltermarkt, und man sieht
beide Welten:

| Sage | Plauen 2026 |
| --- | --- |
| Reif mit Flügeln und blauem Stein | aus dem Kostümverleih, aus Blech |
| Schwert mit leuchtenden Runen: W I L M A | Armbanduhr am linken Handgelenk |
| roter Umhang mit Pelz und goldenem Flechtband | Bandmaß und Hammer am Gürtel |
| Schulterplatte, Armschienen, zwei blaue Striche auf der Wange | Kragen und Rocksaum aus Plauener Spitze |

Von oben erkennt man sie an Umhang, kupferrotem Haar und Flügeln.

## Tag

- **Steuerung:** aus der Strategiekamera, in der Betriebsart „Wilma“ ([Anzeige](../handbuch/README.md#zwei-betriebsarten)). Boden anklicken heißt laufen, Gegner anklicken heißt angreifen, Kiste anklicken heißt plündern.
- **Gegner am Tag:** Kleine Gruppen bewachen Gräber und Höhlen. Wer näher kommt, weckt sie ([Handbuch](../handbuch/orte.md#gräber-und-höhle)).
- **Je weiter draußen,** desto stärker die Gegner und desto besser die Beute: Höfe, Friedhof, Steinbruch, [Dungeons](dungeons.md).
- **Rückweg:** Zur Dämmerung sollte sie zurück sein.
- **Fällt sie,** verliert sie die getragene Beute und steht am nächsten Morgen wieder an der Basis. Das Spiel geht weiter.

## Nacht

Sie befehligt wie bisher Türme, Tore und Fallen, kann selbst mitkämpfen und stärkt Türme in ihrer Nähe leicht.

## Skills und Ausrüstung

Erfahrung gibt es für Tagkämpfe und Funde, getrennt von den Skillpunkten der Türme. Wer besser wird, kommt weiter und schneller ins Land und
trägt mehr heim.

| Weg | Spielweise | Fähigkeiten | Meisterschaft |
| --- | --- | --- | --- |
| **Klinge** | mitten hinein | Rundumschlag, Klingensturm | Treffer heilen |
| **Sturm** | aus der Entfernung | Blitzschlag, Donnerwetter | kürzere Wartezeiten |
| **Hüterin** | aushalten, die Verteidigung stützen | Kriegsruf, Runenkreis | steht einmal am Tag wieder auf |
| **Spürnase** | schnell und reich | Windschritt, Goldrausch | täglich ein Fund |
| **Sud** | Feuer und Gift | Flammenflasche, Hexennebel | drei Flaschen auf einmal |
| **Hinterhalt** | gezielt und hart | Aus dem Schatten, Fangnetz | schwerere kritische Treffer |

Klinge und Hüterin gehören Wilma, je zwei weitere Wege ihrer Klasse (02.01.2027, ersetzt die vier festen Aspekte):

| Klasse | Lehrmeister | Wege | Stand |
| --- | --- | --- | --- |
| Alchemistin | Marthe, Adorf (`adorf-marthe`) | Sturm, Sud | im Spiel |
| Wegelagerin | Krähe, unterwegs (`wegelagerer`) | Spürnase, Hinterhalt | im Spiel |
| Waldschrätin | der Moosmann, nach drei Stümpfen | – | geplant |
| Raubritterin | ein Raubritter bei der Osterburg | – | geplant |

Neue Klasse: Zeile in `callingKinds` (`gear.hpp`), zwei Wege hinten an `HeroBranch`, vier Fähigkeiten auf Q, J, U und O, Werte in `balance.json`, Szene mit `teaches` in `geschichte.json`. Alte Spielstände mit vier Aspekten bekommen die Klasse, in der mehr Punkte steckten; die übrigen Punkte sind frei.

Fünf Ränge je Weg, 19 Punkte bis Stufe 20: Die Wahl prägt das Spiel fast bis zum Schluss. Zahlen stehen im [Handbuch](../handbuch/held.md#klassen-und-wege).

Ausrüstung (Waffe, Rüstung, Tasche) kommt aus Dungeons und bewachten Kisten.

![Ausrüstung, Fund und Skillbaum](../images/vision/konzept-held-ausruestung.jpg)

*Konzeptgrafik, keine Spielszene.*

## Was lange motiviert

| Baustein | Idee |
| --- | --- |
| **Aktive Fähigkeiten** | zwölf sind im Spiel, zwei je Weg; Ideen: Sprung, Schildstoß |
| **Zufällige Beute** | Seltenheiten von gewöhnlich bis einzigartig, jedes Stück mit eigenen Werten |
| **Stufen** | Erfahrung hebt ihre Stufe, jede Stufe gibt einen Skillpunkt |
| **Gegnerhorden** | auch am Tag Gruppen mit Anführern, die besondere Eigenschaften und bessere Beute haben |
| **Beide Seiten hängen zusammen** | Funde verbessern Türme und Mauern, gehaltene Orte bringen Händler, Schmied und Vorräte |
| **Schwierigkeitsgrade** | gehaltene Orte lassen sich mit stärkeren Horden und besserer Beute erneut spielen |
| **Endlosmodus** | [Hordensturm](endlosmodus.md): unbegrenzt neue Nächte, fortlaufende Beute, Builds und persönliche Rekorde; getrennter Spielstand (geplant für 1.0) |

Der Kampf bleibt aus der Strategiekamera steuerbar, damit Bauen und Kämpfen nicht getrennte Spiele werden.

## Technik

- `held.hpp`: Befehle, Rundgang zu den Kisten, Erholung und Rückkehr am Morgen. `wilma.hpp`: Figur, Stück für Stück als Netz gewebt.
  `heromodel.hpp`: Bewegungen und Fähigkeiten im Bild.
- Laufen, Zuschlagen und Schaden kommen aus der Engine (`runtime::Hero`). Sie nutzt dieselbe Wegsuche wie die Horde, kommt aber durchs eigene
  geschlossene Tor (`Obstacle::friendGap`).
- `lairs.hpp`: Wächter wecken, Beute, Rückzug zur Dämmerung. Plätze sind `lair-1` bis `lair-3` (nah nach fern) und `lair-rock` für den Fels.
  Dass Wächter ihr nachstellen und umkehren, macht die Engine (`SpawnRequest::hunt`).
- `gear.hpp`: Regeln für Stufen, Können und Funde, ohne Engine rechenbar. `growth.hpp`: Erfahrung, Fähigkeiten und Knöpfe im Spiel.
  `aspects.hpp`: Tafel der Aspekte, Runenkreis an Türmen und Mauern.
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
| 5.4g | Vier Aspekte mit acht Fähigkeiten, Stufe 20, Schwierigkeit wächst mit | im Spiel |
