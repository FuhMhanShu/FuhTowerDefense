# Tutorial: Am Milmesgrund, Plauen

![Die Straße am Vormittag](../images/milmesgrund.jpg)

Hier beginnt das Spiel. Einzeln starten: `build/fuh_tower_defense . --level milmesgrund`.

## Ablauf

Plauen, heute. Wilma kommt vom Mittelaltermarkt zurück, das Wohnmobil steht noch auf der Straße. Dann reißt am Ende der Straße die
Luft auf. Ein Feld unter der Uhr sagt, was zu tun ist, ein Pfeil zeigt auf das Ziel.

| Schritt | Aufgabe | Erledigt, wenn |
| --- | --- | --- |
| 1 | auf die Straße klicken | Wilma 5 m gelaufen ist |
| 2 | Marktkiste öffnen | eine Kiste leer ist |
| 3 | Armbrust bauen, der Riss geht auf | ein Turm steht |
| 4 | Zaun bauen | ein Abschnitt steht |
| 5 | Nacht starten | die Dämmerung beginnt; bis dahin wartet die Uhr |
| 6 | sechs Untote abwehren | der Morgen kommt |
| 7 | Wilma in den Riss schicken | Reise nach Adorf |

- **Danach frisch:** Gold, Leben, Tag und Bauten beginnen in Adorf neu, nur die Erfahrung von Wilma kommt mit.
- **Überspringen:** Knopf oben rechts.
- **Code:** `tutorial.hpp`. Die Schritte ergeben sich aus dem Spielstand, darum stimmen sie auch nach dem Laden. Die Gegner stehen in
  `balance.json` unter `tutorialNight`.

![Der Riss am Morgen danach](../images/milmesgrund-riss.jpg)

![Glühende Risse im Asphalt, Nebel, kreisende Funken und Brocken](../images/riss.jpg)

Der Riss besteht aus drei Modellen an einer Stelle (`riftModel`: dunkler Grund, giftgrünes Licht, violetter Strudel), einem flackernden Licht und
[Partikeln](effekte.md). Zwei Wirbel umkreisen ihn und ziehen Spuren. Beim Aufbrechen gibt es Wolke, Blitze und Donner (`rift.opens`).

## Geplante Erzählung (noch nicht im Spiel)

Wilma hat eine persönliche Verbindung zur Geschichte des Vogtlands. Im Morgenlicht erscheint im Riss eine ihr aus einem Familienbild vertraute Frau, weitere Stimmen und kurz eine fremde Silhouette. Sie hört einen Hilferuf und entscheidet sich, den Menschen jenseits des Risses zu helfen und die Ursache der Gefahr für ihre Straße zu finden. Die sieben Tutorialschritte bleiben gleich; kurze Sprechblasen und eine überspringbare Bildtafel ergänzen den siebten Schritt. Weder die Identität des Königs noch Wilmas wahre Herkunft werden vorweggenommen. Siehe [Story (Spoiler)](story.md#prolog-plauen-heute).

## Was echt ist und was nicht

- **Echt:** Straßenverlauf, Gelände, Lage und Form von 463 Gebäuden mit ihren Dachflächen, Dachfarbe (rot oder grau), Bäume und Hecken
  dort, wo die Vermessung Bewuchs zeigt.
- **Hecken** stehen nur, wo ihre ganze Länge Platz hat: weg von Gehweg, Gartenzaun, Haus und Einfahrt.
- **Erfunden:** Farben der Wände, Fenster, Türen, Schornsteine, Solarplatten, Zäune, Einfahrten, Autos und alles in den Gärten. Das Level zeigt
  bewusst keine Hausnummern, Namen oder Kennzeichen.
- Quellen: [CREDITS.md](../../CREDITS.md).

![Blick über Dächer und Gärten](../images/milmesgrund-nah.jpg)

## Wie es gebaut ist

1. `tools/fetch_street_geo.py "Am Milmesgrund" Plauen milmesgrund 350` lädt die offenen Daten nach `geo-raw/` (nicht im Repo).
2. `python3 tools/make_milmesgrund.py` schreibt Höhenkarte, Karte, Hausdaten und Level.
3. `siedlung.hpp` baut daraus die Häuser: Wo eine Dachkante frei ist, hängt das Dach über und darunter steht eine Wand. Nahe der Straße gibt es
   Fensterrahmen, Rollläden, Rinnen und Fallrohre, weiter weg nur Flächen.
4. `vorstadt.hpp` enthält Laternen, Zäune, Autos, Wohnmobil und Gartenmöbel.

Je Feld von 48 oder 90 m sind die Häuser ein Modell plus eines für die Ziegel. Das spart Zeichenaufrufe. Gartenbäume sind Kopien aus dem Wald
der Engine (`plants`) und teilen sich dessen Fernbilder. Putz, Ziegel und Pflaster sind Texturen mit Relief, keine Dreiecke.
