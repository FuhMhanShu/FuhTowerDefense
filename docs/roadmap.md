# Roadmap – FuhTowerDefense

Stand: 27.12.2026. Was die Bibliotheken dafür liefern müssen, steht in den
[Engine-Anforderungen](engine-anforderungen.md) (IDs `GE-`, `GL-`, `CO-`).

Größe ist eine grobe, relative Schätzung (S, M, L, XL), keine Zeitangabe.

## Überblick

| Meilenstein | Ergebnis | Größe | Braucht vor allem |
| --- | --- | --- | --- |
| M0 ✅ | Gerüst: Projekt, Level Adorf, Prefabs | – | – |
| M1 ✅ | Mini-Level komplett spielbar (3 Tage) | L | TD-01 bis TD-06 |
| M2 ◐ | Dieses Level auf Top-Niveau | XL | TD-07, TD-08, GL Grafik |
| M3 ✅ | Aufbaustrategie: Adorf abriegeln | L | TD-04 Ausbaustufe |
| M4 ✅ | Kampftiefe: Gegner, Türme, Fallen, Skills | L | TD-05, TD-07 |
| **M5** | Wilma, Looten, Dungeons, Superwaffe, Spielstand | XL | Engine M8, M9 |
| M6 | **Release 1.0 – eigenständiges Mittelalter-Vollspiel mit Endlosmodus** | XL | Engine-Export, Mittelalter-Finale, Endlosmodus, Qualitätssicherung |
| M7 (optional) | Bronzezeit als DLC oder Fortsetzung | L/XL | erst nach Verkaufserfolg, GL Epoche |
| M8 (optional) | Zukunft als DLC oder Fortsetzung | XL | erst nach Verkaufserfolg, GL neue Epoche |
| M9 (optional) | weitere Kampagnen (Tiefe, Gegenwart, Egerland) | offen | separate Produktionsentscheidung |
| M10 | entfällt als Releaseblocker: Release 1.0 ist M6 | – | – |
| Optional | Browser-Version, Gamepad | L | W0–W4 |

M3, M4 und M5 bauen auf M2 auf, ihre Reihenfolge kann nach Spieltests getauscht werden.

## M0 · Gerüst ✅

Am 22.12.2026 neu aufgesetzt.

- [x] Projekt, Level Adorf (Gelände), Testpfad, Basis, Bauplätze, Kisten, Zombie, HUD-Variablen
- [x] Engine-Stand festgepinnt ([ADR-004](adr/004-engine-version.md))
- [x] CI prüft Projekt und lädt das Level

## M1 · Mini-Level komplett spielbar ✅

Mittelalter-Adorf: ein Pfad, ein Zombie-Typ, ein Turm-Typ, 3 Tage looten, bauen, nachts je
eine Welle. Nur Sammeln – kein Inventar, keine Ausrüstung, kein Nahkampf.

| Schritt | Aufgabe | Anforderung | Abnahme |
| --- | --- | --- | --- |
| 1.1 ✅ | Spiel als natives Modul, eigener Host, Engine-Commit festgepinnt | TD-01 (A, B.1 vorhanden) | Host lädt Adorf, CI baut ihn |
| 1.2 ✅ | Zombies spawnen und entfernen | TD-02 | Nach Neustart keine Reste |
| 1.3 ✅ | Kamera und Bauplatz-Auswahl | TD-03 | Bauplatz per Maus wählbar |
| 1.4 ✅ | Pfad zur Basis | TD-04 | Zombie erreicht die Basis, Leben sinkt |
| 1.5 ✅ | Turmangriff | TD-05 | Headless-Test: Turm besiegt Zombie |
| 1.6 ✅ | Bauen und UI | TD-06 | Gold nur bei gültigem Bau abgezogen |
| 1.7 ✅ | Looten am Tag (3 Kisten) | Spiel | Nur tagsüber neu gefüllt |
| 1.8 ✅ | Tag → Dämmerung → Nacht, „Nacht jetzt starten“ | Spiel, GE-02 | Welle erst ab Dämmerung |
| 1.9 ✅ | 3 Nächte, Sieg, Niederlage | Spiel | Beide Ausgänge per Test |

**Noch offen:** Fünf Testspieler ohne Erklärung; macht der Wechsel aus Looten und Verteidigen Spaß?

## M2 · Dieses Level auf Top-Niveau (es fehlt die Messung)

| Schritt | Aufgabe | Anforderung | Abnahme |
| --- | --- | --- | --- |
| 2.1 ✅ | [Comic-Stil](concepts/stil.md) (entschieden) in der Engine umsetzen | GE-12 | Testbild aus der Engine passt zum Stilblatt |
| 2.2 ✅ | Echte Adorf-OSM-Daten, Maßstab festlegen | [ADR-005](adr/005-kartenmassstab.md) | Gebäude und Straßen passen zum Gelände |
| 2.3 ✅ | Straßen, Brücken, Licht verbessern | GL-01, GL-02 | Vorher/Nachher-Bilder aus dem Spiel |
| 2.4 ✅ | [Eigene Modelle](concepts/modelle.md) für Zombie und Menschen, dazu Turm und Basis; animiert | GE-03, GE-11 | Keine Platzhalter mehr, Stil passt zum Stilblatt |
| 2.5 ✅ | Dämmerung und Nacht sichtbar, Wetter | GE-02 | Licht wechselt fließend |
| 2.6 ✅ | Treffer-Effekte und Sound | TD-07 | Jeder Treffer sichtbar und hörbar |
| 2.7 ◐ | Performance mit vielen Gegnern | TD-08, GE-03, GL-04 | Messwerte Pi 5, Ziel 30 FPS bei 720p |

Dazu in M2 gekommen (23.12.2026): dichte Vegetation, Gras, Wind, Tiere und treibende Blätter
([Landschaft](concepts/landschaft.md)). Für 2.7 kommt die Struktur
aller Modelle aus Relief-Texturen statt aus Dreiecken ([Modelle](concepts/modelle.md)); die Messung auf dem Pi 5 fehlt noch. Ebenfalls dazu: Fachwerkstadt mit
Natursteinpflaster und ein etwas kräftigerer Comic-Look.

## M3 · Aufbaustrategie ✅

Konzept: [Aufbau](concepts/aufbau.md).

| Schritt | Aufgabe | Anforderung | Abnahme |
| --- | --- | --- | --- |
| 3.1 ✅ | Feste Bauabschnitte, Zaun, Palisade, Steinmauer | TD-06 | Bau kostet Material, bleibt bis zum nächsten Tag |
| 3.2 ✅ | Wege neu berechnen bei Hindernissen | GE-04 | Zombies nehmen die Lücke |
| 3.3 ✅ | Mauern angreifen, beschädigen, reparieren | TD-05, GE-05 | Ohne freien Weg fällt der schwächste Abschnitt |
| 3.4 ✅ | Tore, Gräben, Flüsse als Sperre | GE-04 | Kein Zombie läuft durch Wasser oder Mauer |

## M4 · Kampftiefe ✅

- Gegner: Runner ✅, Tank ✅, Werfer ✅, Boss (König) ✅, Kriecher ✅, Seuchenträger ✅, Ritter ✅, Zombie-Katapult ✅ ([Gegner](handbuch/gegner.md))
- Türme: Katapult ✅, Frost ✅, Ausbaustufen ✅, Magie ✅ ([Türme](handbuch/tuerme.md))
- [Physik-Fallen](concepts/physik-fallen.md): Rollstein ✅, Ölfass ✅, Balkenfalle ✅
- [Skillbaum](handbuch/tuerme.md#skillbaum) ✅
- [Balancing-Werte in `balance.json`](concepts/balance.md) ✅, automatischer Test spielt Nächte headless durch ✅

**Abnahme:** Mindestens zwei deutlich verschiedene Taktiken gewinnen das Level. Erfüllt: Vier gewinnen auf Adorf, Osterburg und Elsterberg ([Taktik](handbuch/taktik.md)).

Dazu gekommen (24.12.2026): zweites Level [Osterburg in Weida](concepts/osterburg.md), einzeln startbar, ebenso die [Burgruine Elsterberg](concepts/elsterberg.md). Der Platz in der
Handlung steht in der [Story](concepts/story.md): beide sind Kapitel von Akt I.

## M5 · Wilma, Looten, Dungeons, Superwaffe (in Arbeit)

Konzepte: [Wilma](concepts/held.md), [Dungeons](concepts/dungeons.md).

| Schritt | Aufgabe | Anforderung | Abnahme |
| --- | --- | --- | --- |
| 5.1 ✅ | Wilma läuft per Klick, kämpft und plündert | TD-03, GE-06 | Sie erreicht jede Kiste auf jeder Karte |
| 5.2 ✅ | Gräber und Höhlen mit Wächtern, Beute nach Entfernung, längerer Tag | GE-04 | Weiter draußen lohnt sich, ist aber riskant: Nach der Höhle bleiben Wilma etwa 45 von 60 Leben |
| 5.3 ✅ | Gruft unter Adorf als erster Dungeon, dazu der Spielstand | GE-01 | Gold, Mauern und Uhr überstehen den Wechsel; ein geladener Spielstand führt zur selben Nacht |
| 5.4 ✅ | Stufen, Skillbaum für Wilma, aktive Fähigkeiten, Ausrüstung mit zufälligen Werten | GE-07 | Mit Skills kommt sie messbar weiter |
| 5.4a ✅ | [Klänge und Musik](concepts/audio.md) (vorgezogen, 25.12.2026) | GE-14 | Jedes Ereignis im Spiel ist zu hören, Lautstärke im Menü |
| 5.4c ✅ | [Tutorial „Am Milmesgrund“](concepts/milmesgrund.md): Straße in Plauen aus offenen Geodaten, sieben Schritte, Prolog (25.12.2026) | GE-15 | Wer das Spiel nicht kennt, baut, kämpft und reist ohne Handbuch |
| 5.4b ✅ | Story überarbeitet: Handlung vom Prolog bis zu zwei Enden, Figuren, Ausblick auf Teil 2 ([Story](concepts/story.md)) | – | Handlung und Figuren stehen fest |
| 5.4d ✅ | Aus dem Helden wird [Wilma](concepts/held.md): Figur nach dem Vorbild der Walküren, Porträt, Stimme, Texte (25.12.2026) | – | Im Spiel und im Handbuch ist überall Wilma zu sehen, zu hören und zu lesen |
| 5.4f ✅ | [Horden](concepts/horden.md) (vorgezogen): Schwärme, große Nächte in Pulks und Druckwellen fertig (25.12.2026), Zombie-Katapult (26.12.2026), [Wutleiste, drei Superkräfte und Boni](handbuch/wut.md) (27.12.2026) | TD-08 | Eine Nacht mit 200 Gegnern ist gewinnbar und läuft flüssig |
| 5.4e ✅ | Prolog und alle Orte erzählen: [Gespräche und Bildtafeln](concepts/story.md#umsetzung), überspringbar (27.12.2026) | GE-08 | Wer beide Level spielt, kann die Handlung nacherzählen |
| 5.5 ✅ | [Syrau](concepts/syrau.md) mit Drachenhöhle und Drachen | Höhlenwände | Boss ist besiegbar, Einzelstück als Beute |
| 5.7 ✅ | [Plauen 1354, Greiz, Voigtsberg, Mylau und Pöhl](concepts/weitere-orte.md) auf der Reise (27.12.2026) | – | Alle Orte der Geschichte sind spielbar, Plauen ist das Ziel |
| 5.4g ✅ | Wilma: vier [Aspekte](concepts/held.md) mit acht Fähigkeiten, Schwierigkeit wächst mit (26.12.2026) | GE-07 | Jeder Aspekt bringt sie messbar weiter |
| 5.6 ✅ | [Reise](handbuch/reise.md) (vorgezogen, 26.12.2026): Karte, Hilferufe, eigener Zustand je Ort, Nachschub, Zurückerobern, drei Dungeons am Weg ([Offenes Vogtland](concepts/offene-welt.md), Stufe 1) | GE-01 | Drei Orte lassen sich nacheinander halten; Wilma, Vorräte und Skills reisen mit |
| 5.6a ✅ | [Markneukirchen](concepts/markneukirchen.md) mit der Totenkapelle, vierter Ort der Reise und Kapitel 2d; neue Orte per Befehl ([Tutorial 5](tutorials/05-neuer-ort.md)) (26.12.2026) | – | Musikanten machen die Horde messbar gefährlicher |
| 5.4h ✅ | [Öl und Feuer](handbuch/fallen.md#öl-und-feuer): Ölgräben, brennende Pfützen, Feuer springt im Pulk über (26.12.2026) | TD-08 | Ein Ölgraben im dichten Pulk ersetzt einen ausgebauten Turm |
| 5.9a ✅ | [Freies Bauen](concepts/freies-bauen.md), Teil 1: Türme und Fallen beliebig setzen | GE-06 | Türme und Fallen stehen, wo der Spieler will |
| 5.9b ✅ | [Freies Bauen](concepts/freies-bauen.md#mauern-ziehen), Teil 2: Mauern, Tore und Gräben ziehen | GE-06 | Jede Karte ist ohne feste Bauplätze zu halten |
| 5.9c ✅ | [Fünf Nächte je Ort](concepts/horden.md) mit 72 bis 386 Untoten, Wilma steigt halb so schnell auf, 40 statt 50 Leben (27.12.2026) | Spiel | Eine Turmart allein verliert, gemischt gewinnt |
| 5.10 ◐ | (Armbrust, Katapult und Baupläne fertig, 27.12.2026) [Türme](concepts/beute-ausbau.md#türme-fünf-stufen) in fünf Stufen mit zwei Richtungen: mehrere Schützen, Feuerkugeln; Baupläne als Beute | TD-08 | Ein Bauplan verändert messbar, wie ein Ort zu halten ist |
| 5.11 | [Fallen](concepts/beute-ausbau.md#fallen-drei-stufen) in drei Stufen | TD-08 | Jede Stufe räumt mehr ab |
| 5.12 ✅ | [Ausrüstung](concepts/beute-ausbau.md#wilmas-ausrüstung) mit acht Plätzen, Inventar mit Vergleich, Sets und Einzelstücken, als 3D-Modelle an Wilma und Wächtern | GE-07 | Beute aus jeder Gegend lohnt sich |
| 5.13 | [Orte halten](concepts/orte-halten.md): ferne Orte verteidigen sich selbst, Rückkehr und Ausbau jederzeit | GE-01 | Ein gut gebauter Ort hält zehn Nächte ohne Wilma, ein schwacher warnt zwei Nächte vorher |
| 5.14 ◐ | [Düstere Dungeons](concepts/dungeons.md#düster-groß-und-unberechenbar): Dunkelheit, große Räume und Bosse fertig (27.12.2026); offen sind Ebenen, schiefe Wände, Höhlen, Tiere und Zwerge | TD-08 | Kein Gang gleicht dem anderen |
| 5.15 ✅ | [Der Moosmann](concepts/story.md#der-moosmann) und [drei Sagen](concepts/sagen.md): Wilder Jäger, Riese, Fürst (28.12.2026) | Spiel | Der Wald wird zum Verbündeten |
| 5.8 | Umland von Adorf zum Erkunden (Offenes Vogtland, Stufe 2) | AI-3 | Wilma läuft über die Ortsgrenze hinaus und zurück |
| 5.7 | Geweihte Glocke: Teile finden, bauen, auslösen ([Story](concepts/story.md)) | TD-07 | In einem Durchlauf erreichbar |

**Abnahme:** Spielstand laden ergibt dieselbe Nacht; die Glocke ist in einem Durchlauf erreichbar.

## M6 · Release 1.0 – vollständiges Mittelalter-Spiel

Die Arbeitspakete dafür stehen in [Weg zur Steam-Qualität](steam-qualitaet.md). Die [Release-Checkliste](release-1.0.md) fasst den aktuellen Stand und die Abnahme für diesen Meilenstein zusammen.

Ziel ist ein eigenständiges, kostenpflichtiges Action-RPG mit Tower Defense im Jahr 1354. Keine Demo und kein Early-Access-Zwang; die Käufer erhalten eine vollständige Geschichte mit eigenem Ende und Abspann.

| Paket | Umfang / Abnahme |
| --- | --- |
| 6A · Kampagne ◐ (spielbar, 27.12.2026; Spieltests offen) | kurzer Gegenwartsprolog, Adorf, Syrau, Osterburg, Elsterberg, Neukirchen, Nacht der Glocke; alle notwendigen Teile sammeln und die Handlungsfolge verstehen |
| 6B · Eigenständiges Finale ◐ (spielbar, 27.12.2026; Spieltests offen) | Plauen 1354 (Altstadt, mittelalterlicher Schlossberg), letzte Verteidigung, Heinrich als Endgegner, Offenbarung der Ahnen, zwei vollständig erreichbare Enden; kurzer Epilog und Abspann |
| 6C · Inhalt und Wiederbespielbarkeit | freiwillige mittelalterliche Abenteuer (Greiz, Voigtsberg, Pöhl, Mylau nach Auswahl), Dungeons, Ausrüstung, Ausbau, Schwierigkeit und freies Spielen; keine zwingende Abhängigkeit von späteren Epochen |
| 6D · [Endlosmodus](concepts/endlosmodus.md) ◐ (spielbar, 28.12.2026; Spieltests offen) | eigenständige Partie, unbegrenzte Wellen, aktive Kämpfe, Ausbau, Beute, Schwierigkeit, Rekorde und getrennter stabiler Spielstand; Wellenanbieter und hohe Nachtindizes getestet |
| Idee · [Dein Ort](concepts/eigener-ort.md) | dritter Modus: eigenen Ort im Vogtland direkt im Spielmenü importieren und verteidigen; erst nach der Kampagne, noch keinem Release zugeordnet |
| 6E · Bedienung und Technik | Hauptmenü, Einstellungen, Bildtafeln und Dialoge (GE-08), Export Windows/Linux (GE-09), Deutsch/Englisch (GE-10), Riss-Effekte für Finale, barrierearme Optionen, stabile Spielstände |
| 6F · Releasequalität | Balancing, Hardwaremessungen, reproduzierbarer Build, Lizenz-Checkliste, externe Spieltests, Trailer, Store-Seite und Veröffentlichung |

**Abnahme:** Fremde Personen können das Spiel ohne Hilfe installieren, die Kampagne vollständig spielen und ein verständliches, abgeschlossenes Ende erreichen. Der eigenständige Endlosmodus bietet alle befreiten Orte an und führt nach Nacht fünf und bei hohen Nachtindizes zu weiteren spielbaren Wellen; Kampagnenspielstände und Endlosrekorde bleiben getrennt. Kein Hinweis auf fehlende Inhalte oder Bedarf an Bronzezeit/Zukunft, um zu gewinnen. Umfang und Preis werden anhand des fertigen Inhalts und externer Spieltests bestimmt. Eine optionale Marketingdemo kann separat aus dem fertigen Spiel geschnitten werden, ist aber kein eigener Produktmeilenstein und ersetzt niemals die Vollversion.

## Nach Verkaufsstart: Entscheidung über DLCs oder Fortsetzungen

Die Entwicklung weiterer Epochen setzt ersten wirtschaftlichen Erfolg voraus. Verkäufe, Rezensionen, Community-Nachfrage, Supportaufwand, verfügbare Zeit und Budget werden geprüft. Ob DLC oder eigenständiges Spiel, wird dann entschieden; kein Umfang oder Datum ist zugesagt.

- **M7 – mögliche Bronzezeit:** Arus Geschichte, Siedlung und Stollen, eigene Gegner, Türme, Streitwagen, Donnerstein. GL-05 erst bei Freigabe.
- **M8 – mögliche Zukunft:** Laser, Drohnen, Riss-Kollapsor, Brückenkämpfe. GL-06 erst bei Freigabe.
- **M9 – weitere mögliche Kampagnen:** Gegenwart, Tiefe, Dämonen und zusätzliche Gebiete. Kein unverzichtbares Finale der ursprünglichen Mittelalter-Handlung.
- **M10:** Die früher dort vorgesehenen Release- und Qualitätsanforderungen wurden zu M6 vorgezogen. Keine zusätzliche Voraussetzung für den ersten Verkauf.

Siehe [Fortsetzungen](concepts/fortsetzungen.md).

## Offene Welt

Das ganze Vogtland als Sandkasten, viele feste Orte verteidigen, am Ende Plauen: [Konzept](concepts/offene-welt.md). Die Reise gibt es seit M5,
seit dem 28.12.2026 auch das ganze Land zu Fuß mit Dörfern und Aufträgen. Der Wechsel zwischen Abschnitten läuft ohne Standbild. Offen: fahrende Wagen, Messung auf Mac und Pi. Die zusammenhängende Welt wird als Teil des Mittelalter-Spiels in sinnvoller Ausbaustufe angestrebt; sie blockiert den Release nicht, wenn die Reisekarte eine vollständige und abwechslungsreiche Kampagne ermöglicht. **Abnahme je Stufe:** für sich spielbar.

**Reihenfolge ab 27.12.2026:** 5.10 Türme, 5.11 Fallen, 5.12 Ausrüstung, 5.13 Orte halten, 5.8 Umland, dazwischen die Kapitel der Story. Erst wenn Beute sich lohnt, lohnt sich mehr Land.

## Optionale Schauplätze

Die [Schauplatzplanung](concepts/schauplaetze.md) priorisiert weitere Orte im historischen Vogtland. Zuerst wird die Mittelalter-Kernkampagne samt Finale fertiggestellt. Greiz (Burg und Flussübergang), Oelsnitz (Voigtsberg), das alte Pöhl und Mylau sind Kandidaten für Version 1.0; Auswahl nach Umfang und Spieltests.

Schneckenstein (Bronzezeit), Göltzschtalbrücke und Pöhl-Staumauer (Zukunft), versunkenes Pöhl und Burgstein (Gegenwart) sowie Schöneck, Klingenthal, Egerland und weitere Burgen gehören in mögliche spätere Kampagnen.

**Abnahme:** Jeder neue Ort hat eine eigene spielerische Funktion, historisch passende Geometrie, Quellen und Lizenzvermerke, funktionierenden Spielstand und keine zwingende Abhängigkeit der Hauptstory. Beide Hauptenden bleiben ohne alle neuen Nebenorte erreichbar.

## Optional

Browser-Version (Engine-Stufen W0–W4), Gamepad (CO-01), weitere Vogtland-Orte.

## Risiken

| Risiko | Folge | Gegenmaßnahme |
| --- | --- | --- |
| Viele animierte Zombies auf Pi 5 (heute höchstens 16 Menschen) | Keine Horde | Früh in M1 eine Lastszene messen (GE-03) |
| Engine und Spiel ändern sich gleichzeitig | Spiel bricht | Commit festpinnen, Update als eigener PR |
| Vier Epochen sind sehr viel Inhalt | Kein fertiges Spiel | Vollwertiges Mittelalter-Spiel 1.0 zuerst; weitere Epochen nur nach Verkaufserfolg |
| Mauern und Wegfindung | Zombies bleiben hängen | Feste Bauabschnitte, Headless-Tests je Kombination |
| Comic-Look auf Pi 5 zu teuer | Stil nicht haltbar | GE-12 früh messen |


## Engine-Quest-Referenz (QE-03B.2b.3)

- [x] Optionaler lesender Objective-Adapter für konkrete Wellengegner und isolierter [Referenzgraph](concepts/quest-referenz.md).
- [ ] Engine-Pin übernehmen, Referenztest und bisherige Spiel-CI vollständig abnehmen.
- [ ] Kampagnen-Quests, Belohnungen und Spielstand erst nach den entsprechenden Engine-Verträgen (QE-05/QE-10).
