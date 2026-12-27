# Roadmap – FuhTowerDefense

Stand: 25.12.2026. Was die Bibliotheken dafür liefern müssen, steht in den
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
| M6 | **Demo:** Prolog + Mittelalter als exportiertes Spiel | L | Engine M10 |
| M7 | Akt II: Bronzezeit | L | GL Epoche |
| M8 | Akt III: Zukunft | XL | GL neue Epoche |
| M9 | Finale in der Jetztzeit, Dämonen | L | GL Dämonen |
| M10 | Release 1.0 | L | Engine M10 |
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
| 5.4e | Prolog und Adorf erzählen: Sprechblasen, eine Bildtafel, überspringbar | GE-08 | Wer beide Level spielt, kann die Handlung nacherzählen |
| 5.5 | Drachenhöhle Syrau mit Drachen | Höhlenwände | Boss ist besiegbar, Einzelstück als Beute |
| 5.4g ✅ | Wilma: vier [Aspekte](concepts/held.md) mit acht Fähigkeiten, Schwierigkeit wächst mit (26.12.2026) | GE-07 | Jeder Aspekt bringt sie messbar weiter |
| 5.6 ✅ | [Reise](handbuch/reise.md) (vorgezogen, 26.12.2026): Karte, Hilferufe, eigener Zustand je Ort, Nachschub, Zurückerobern, drei Dungeons am Weg ([Offenes Vogtland](concepts/offene-welt.md), Stufe 1) | GE-01 | Drei Orte lassen sich nacheinander halten; Wilma, Vorräte und Skills reisen mit |
| 5.6a ✅ | [Markneukirchen](concepts/markneukirchen.md) mit der Totenkapelle, vierter Ort der Reise und Kapitel 2d; neue Orte per Befehl ([Tutorial 5](tutorials/05-neuer-ort.md)) (26.12.2026) | – | Musikanten machen die Horde messbar gefährlicher |
| 5.4h ✅ | [Öl und Feuer](handbuch/fallen.md#öl-und-feuer): Ölgräben, brennende Pfützen, Feuer springt im Pulk über (26.12.2026) | TD-08 | Ein Ölgraben im dichten Pulk ersetzt einen ausgebauten Turm |
| 5.9a ✅ | [Freies Bauen](concepts/freies-bauen.md), Teil 1: Türme und Fallen beliebig setzen | GE-06 | Türme und Fallen stehen, wo der Spieler will |
| 5.9b ✅ | [Freies Bauen](concepts/freies-bauen.md#mauern-ziehen), Teil 2: Mauern, Tore und Gräben ziehen | GE-06 | Jede Karte ist ohne feste Bauplätze zu halten |
| 5.9c ✅ | [Fünf Nächte je Ort](concepts/horden.md) mit 72 bis 386 Untoten, Wilma steigt halb so schnell auf, 40 statt 50 Leben (27.12.2026) | Spiel | Eine Turmart allein verliert, gemischt gewinnt |
| 5.10 ◐ | (Armbrust, Katapult und Baupläne fertig, 27.12.2026) [Türme](concepts/beute-ausbau.md#türme-fünf-stufen) in fünf Stufen mit zwei Richtungen: mehrere Schützen, Feuerkugeln; Baupläne als Beute | TD-08 | Ein Bauplan verändert messbar, wie ein Ort zu halten ist |
| 5.11 | [Fallen](concepts/beute-ausbau.md#fallen-drei-stufen) in drei Stufen | TD-08 | Jede Stufe räumt mehr ab |
| 5.12 | [Ausrüstung](concepts/beute-ausbau.md#wilmas-ausrüstung) mit acht Plätzen, Sets, sichtbar an Wilma | GE-07 | Beute aus jeder Gegend lohnt sich |
| 5.13 | [Orte halten](concepts/orte-halten.md): ferne Orte verteidigen sich selbst, Rückkehr und Ausbau jederzeit | GE-01 | Ein gut gebauter Ort hält zehn Nächte ohne Wilma, ein schwacher warnt zwei Nächte vorher |
| 5.14 ◐ | [Düstere Dungeons](concepts/dungeons.md#düster-groß-und-unberechenbar): Dunkelheit, große Räume und Bosse fertig (27.12.2026); offen sind Ebenen, schiefe Wände, Höhlen, Tiere und Zwerge | TD-08 | Kein Gang gleicht dem anderen |
| 5.15 | [Der Moosmann](concepts/story.md#der-moosmann) und der Wilde Jäger | Spiel | Der Wald wird zum Verbündeten |
| 5.8 | Umland von Adorf zum Erkunden (Offenes Vogtland, Stufe 2) | AI-3 | Wilma läuft über die Ortsgrenze hinaus und zurück |
| 5.7 | Geweihte Glocke: Teile finden, bauen, auslösen ([Story](concepts/story.md)) | TD-07 | In einem Durchlauf erreichbar |

**Abnahme:** Spielstand laden ergibt dieselbe Nacht; die Glocke ist in einem Durchlauf erreichbar.

## M6 · Demo (Prolog + Mittelalter)

- Prolog in der Jetztzeit und ganzer Akt I mit der Nacht der Glocke
- Hauptmenü, Einstellungen, Zwischensequenzen als Bildtafeln (GE-08)
- Export als fertiges Spiel für Windows und Linux (GE-09)

**Abnahme:** Fremde Person installiert und spielt durch, ohne Hilfe. Erst danach weitere Epochen.

## M7 · Bronzezeit (Akt II)

Siedlung und Stollen über der Elster, eigene Gegner und Türme (eigene Modelle), Streitwagen, Donnerstein.
Braucht GL-05. **Abnahme:** Neuer Akt entsteht ohne Änderung an der Spiellogik aus M1–M5.

## M8 · Zukunft (Akt III)

Laser, Drohnen, Riss-Kollapsor. Die Epoche `future` gibt es noch nicht (GL-06).

## M9 · Finale in der Jetztzeit

Der Riss öffnet sich erneut: Riss-Siegel aus den drei Relikten, erste Dämonen (eigene Modelle), der Vogt als Boss mit Phasen (GL-07), zwei Enden und Ausblick auf [spätere Kampagnen](concepts/story.md#ausblick-spätere-kampagnen).

## M10 · Release 1.0

Balancing, Barrierearmut (Schriftgröße, Flackern aus), Deutsch und Englisch
(GE-10), [Lizenz-Checkliste](../CREDITS.md#vor-einer-veröffentlichung) abarbeiten, Leistung auf Pi 5 und Desktop messen, reproduzierbarer Release-Build.

## Offene Welt

Das ganze Vogtland als Sandkasten, viele feste Orte verteidigen, am Ende Plauen: [Konzept](concepts/offene-welt.md). Die Reise gibt es seit M5,
das Umland beginnt mit Adorf (5.8), die zusammenhängende Welt folgt nach der Demo (M6). **Abnahme je Stufe:** für sich spielbar.

**Reihenfolge ab 27.12.2026:** 5.10 Türme, 5.11 Fallen, 5.12 Ausrüstung, 5.13 Orte halten, 5.8 Umland, dazwischen die Kapitel der Story. Erst wenn Beute sich lohnt, lohnt sich mehr Land.

## Optionale Schauplätze

Die [Schauplatzplanung](concepts/schauplaetze.md) priorisiert weitere Orte im historischen Vogtland, ohne die Pflichtgeschichte oder M6 zu erweitern.

- **Nach der Demo, Mittelalter:** Greiz (Burg und Flussübergang), Oelsnitz (Voigtsberg), Pöhl (altes Dorf), Mylau (Gegenseite des Krieges). Zuerst Prototypen mit vorhandener Level-Pipeline, dann Spieltest und Auswahl.
- **M7 / Bronzezeit:** fiktiver Vorläuferstollen am Schneckenstein als freiwilliger Dungeon; Arus Haupthandlung bleibt an der Elster.
- **M8 / Zukunft:** optional Göltzschtalbrücke, Pöhl-Staumauer; vertikale Gegner und Energieversorgung erst nach Machbarkeitsprüfung.
- **M9 / Gegenwart:** optionales Riss-Echo des versunkenen Pöhl und Ahnenrätsel am Burgstein, ohne vorzeitige Enthüllung.
- **Spätere Kampagnen:** Schöneck, Klingenthal, weitere Burgen, Grenzregionen, Egerland und tiefere Dungeons. Auswahl erst nach M10.

**Abnahme:** Jeder neue Ort hat eine eigene spielerische Funktion, historisch passende Geometrie, Quellen und Lizenzvermerke, funktionierenden Spielstand und keine zwingende Abhängigkeit der Hauptstory. Die zwei Hauptenden bleiben ohne alle neuen Nebenorte erreichbar.

## Optional

Browser-Version (Engine-Stufen W0–W4), Gamepad (CO-01), weitere Vogtland-Orte.

## Risiken

| Risiko | Folge | Gegenmaßnahme |
| --- | --- | --- |
| Viele animierte Zombies auf Pi 5 (heute höchstens 16 Menschen) | Keine Horde | Früh in M1 eine Lastszene messen (GE-03) |
| Engine und Spiel ändern sich gleichzeitig | Spiel bricht | Commit festpinnen, Update als eigener PR |
| Vier Epochen sind sehr viel Inhalt | Kein fertiges Spiel | Demo (M6) zuerst, danach neu entscheiden |
| Mauern und Wegfindung | Zombies bleiben hängen | Feste Bauabschnitte, Headless-Tests je Kombination |
| Comic-Look auf Pi 5 zu teuer | Stil nicht haltbar | GE-12 früh messen |
