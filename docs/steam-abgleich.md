# Abgleich mit dem Auftrag vom 28.12.2026

Stand: 28.12.2026, abends. Jeder Punkt des Auftrags mit dem heutigen Stand und dem Arbeitspaket (S1 bis S15), das die Lücke schließt. Reihenfolge, Umfang und Abnahme der
Pakete stehen in [Weg zur Steam-Qualität](steam-qualitaet.md). Diese Seite wird mit jedem abgeschlossenen Paket nachgeführt.

**✅** vorhanden und automatisch geprüft · **◐** vorhanden, aber unter dem Anspruch oder nicht vollständig geprüft · **⬜** fehlt.
Ein ✅ sagt nichts über Spielspaß: **Kein Punkt ist bisher von fremden Spielern getestet.**

## 1. Grundlagen

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Ist-Zustand aller vier Repos | ✅ | Diese Seite und die Tabelle „Ist-Zustand“ in [Weg zur Steam-Qualität](steam-qualitaet.md#ist-zustand) | – |
| Eigenständigkeit, Story, Vogtland, Humor | ✅ | [Story](concepts/story.md), Orte aus echten Geodaten im Maßstab 1 : 1, eigener Comic-Stil | laufend |
| Keine geschützten Inhalte | ◐ | Regeln in [AGENTS.md](../AGENTS.md), Quellen in [CREDITS.md](../CREDITS.md). Grafikverfahren (Voxel-GI, HBAO, TAA) noch ungeprüft | S15 |

## 2. Figuren und Animationen

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Wilma | ◐ | Detaillierte Figur mit sichtbarer Ausrüstung. Fehlt: Mimik, Umgang mit Technik in Gesten | S6, S8 |
| Untote und Spezialgegner | ◐ | 20 Gegnerarten, Verkleidungen. Gewöhnliche ähneln sich in Hose, Haltung und Gesicht | S8 |
| Endgegner | ◐ | König, Fürst, Riese, Drache mit eigener Gestalt. König und Fürst mit eigenen Bewegungen; weitere Bossphasen offen | S6, S8, S10 |
| Bogenschützen | ◐ | Stehen auf den Türmen. Fehlt: Spannen, Zielen, Reaktion | S6 |
| Einwohner, Tiere, Sagengestalten | ◐ | Dorfleute, Vieh, Wild, Moosmann. Einfache Bewegung | S6, S8 |
| Gehen, Laufen, Richtungswechsel | ◐ | Wilma mit doppelt so vielen Einzelbildern; Gangbrücken mit neuer Engine; keine Zwischenbilder zur Laufzeit, keine Drehung im Schritt | S6 |
| Kampfbewegungen, Ausweichen, Treffer | ◐ | Hieb, Rundumschlag, Ausweichen, Zucken. Wilmas Hieb und Standardangriff der Untoten mit überarbeiteten Phasen, acht eigene Gegnerprofile; keine zustandsübergreifenden Übergänge | S6, S7 |
| Fähigkeiten, Superkräfte | ◐ | Wirkung sichtbar, Wilmas Haltung dazu kaum | S6 |
| Interaktionen, Ruhe, Gesichter | ⬜ | Keine Geste an Kisten und bei Leuten, keine Mimik | S6, S8 |
| Zustandsautomat, Blending, Skelett, IK | ⬜ | Figuren sind vorgerechnete Einzelbilder. Skelette gibt es nur beim Erzeugen in FuhGlGraphics | S6 |
| Horden bleiben billig | ✅ | Gleiche Haltung = ein Zeichenaufruf, 400 Untote gemessen ([Horden](concepts/horden.md)) | S6 hält das |

## 3. Kampfsystem und Trefferfeedback

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Treffer sichtbar | ◐ | Schadenszahlen, Aufleuchten, Zucken. S7.3: kurze lokale Pose-Pause bei schweren Treffern, abschaltbar. Keine Richtung; Sichtprüfung offen | S7 |
| Physikalische Reaktionen, Rückstoß, Druckwellen | ✅ | Fässer, Rollsteine, Balken und Katapult schleudern Getroffene | – |
| Partikel, Feuer, Magie | ✅ | Eigene Effekte je Waffe, brennendes Öl springt über | – |
| Waffen- und Gegnerklänge | ✅ | 201 Klänge aus freien Aufnahmen | S13 |
| Kritische Treffer | ✅ | Wilmas Nahkampf: 10 % Chance, 150 % Schaden, größere Schadenszahl mit `!` | S7.1 |
| Fähigkeiten gegen viele | ✅ | Rundumschlag, Kreis, drei Superkräfte | S9 |
| Zerstörung der Verteidigung | ◐ | Mauern und Türme nehmen Schaden und fallen. Keine Zwischenstufen im Aussehen | S7 |
| Bosskämpfe | ◐ | Ankunft mit Glocke und Klang. Keine angekündigten Angriffe, keine Phasen | S10 |
| Kamerareaktionen | ◐ | S7.2: kurze, begrenzte Reaktionen auf Treffer; abschaltbar unter Lesen und Sehen. Visuelle Abnahme offen | S7 |
| Übersicht in der Horde | ◐ | Heller Rand um Gegner bei Nacht, Zahlen zusammengefasst. Nie mit Spielern geprüft | S7, S15 |

## 4. Balancing und Langzeitmotivation

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Alle Werte an einer Stelle | ✅ | `balance.json`, Tabellen im Handbuch werden daraus geprüft | – |
| Gegner, Kosten, Fähigkeiten, Belohnungen | ◐ | Simulation: Armbrüste, Katapulte oder Frost gewinnen jeweils allein, Magie nie. Erster gezielter Magie-Versuch, noch keine Abnahme | S9 |
| Ausrüstung und Seltenheit | ◐ | Vier Seltenheiten, Zusatzeigenschaften, Sets. Nutzen je Bauart nicht vermessen | S9 |
| Schwierigkeitsgrade | ◐ | Drei im Hordensturm. **In der Kampagne keine Wahl** | S9 |
| Bossmechaniken | ⬜ | siehe 3 | S10 |
| Kampagnenfortschritt | ◐ | Zehn Orte, beide Enden im Test erreichbar. Spieldauer und Tempo unbekannt | S9, S15 |
| Endlosmodus | ◐ | Wellen bis Nacht 999.999 berechnet, gespielt nur wenige | S9, S12 |
| Automatische Simulation | ◐ | [`tools/simulate_balance.py`](concepts/balance.md#ganze-partien-simulieren) spielt ganze Partien mit Wiederholungen und getrennten Vergleichsdateien. Vier von sechzehn Orten im Ausgangsstand geprüft. Dazu der [KI-Spieler](concepts/ki-spieler.md) in drei Spielstärken, der nach Lage entscheidet. Hordensturm und ganze Kampagne offen | S9 |
| Menschliche Spieltests | ⬜ | Keine | S15 |

## 5. Grafikstil

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Licht und Schatten | ◐ | Sonne, Lampen, Umgebungsschatten, indirektes Licht auf starken Karten (nicht auf echter Karte gemessen) | S11, S12 |
| Materialien, Landschaft, Gebäude | ✅ | Relief ohne Dreiecke, Wege, Brücken, Mühlen, Wildblumen, Wind | S11 prüft |
| Wasser, Nebel, Wetter, Tag und Nacht | ✅ | Regen mit nassem Boden, Bodennebel, Uhrzeit | – |
| Dungeons | ◐ | Fünf, dunkel, große Hallen. Offen: mehrere Ebenen, Tiere, Zwerge ([Roadmap 5.14](roadmap.md)) | S11 |
| Ladebild, Menüs | ◐ | Ladebild mit Fortschritt; Menüs sind geordnete Listen, aber schlicht | S11 |
| Verbindliches Stilhandbuch | ◐ | [Stilblatt](concepts/stil.md) mit Merkmalen. Fehlt: Farbpaletten, Musterbilder, Prüfliste | S11 |

## 6. Oberfläche und Bedienung

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Hauptmenü, Einstellungen | ✅ | Eine Seite „Einstellungen“ mit Gruppen, je Schalter für Bild und Anzeige ein erklärender Satz | – |
| HUD, Inventar, Vergleich, Skillbaum, Karte, Baumenü | ✅ | Einheitlich, mit Vergleichskarte beim Überfahren | S5 prüft |
| Dialoge, Tooltips, Ergebnis | ✅ | Dialoge überspringbar, Karte zu jedem Knopf mit Vergleich beim Ausbau, Ergebnis der Nacht am Morgen | S15 prüft |
| Tutorial | ◐ | Sieben Schritte, überspringbar. Nie ohne Entwicklerhilfe geprüft | S15 |
| Auflösungen | ◐ | Vollbild (F11), 50 bis 150 %. Anzeige mit Bildern geprüft in 720p, 1080p, 4K, 16:10 und 21:9, aber auf keinem echten Bildschirm | S15 |
| Schriftgröße, Farbsehschwäche | ◐ | [Lesen und Sehen](handbuch/README.md#lesen-und-sehen): drei Größen, Blau und Orange, Blitze aus. Mit Betroffenen nicht geprüft; bei 130 % und 720p stehen die Orte im Süden der Karte eng | S15 |
| Freie Tastenbelegung, Gamepad | ◐ | Alle Tasten im Menü änderbar und gespeichert, Knöpfe und Hinweise ziehen mit. Gamepad eingebaut, aber noch mit keinem echten Controller ausprobiert | S3 |

## 7. Audio und Musik

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Kampf, Umgebung, Gegner, Wetter, Menü | ✅ | 201 Klänge, Umgebung je Ort ([Klänge und Musik](concepts/audio.md)) | – |
| Räumlicher Klang | ◐ | Laut nach Nähe | S13 |
| Stimmen | ◐ | Laute und Gemurmel, kein gesprochener Text | S13 (Entscheidung) |
| Dynamische Musik | ◐ | Zehn Stücke mit Überblendung je Lage. Kein eigenes für Vorbereitung und Erkunden | S13 |
| Nur nutzbare Inhalte | ✅ | Jede Aufnahme mit Lizenz in [CREDITS.md](../CREDITS.md), geprüft in der CI | S15 |

## 8. Internationalisierung

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Abstrahierte Texte | ✅ | Kein Text für den Spieler im Code, geprüft von `tests/check_texts.py` ([Texte und Sprachen](concepts/texte.md)) | S4 |
| Deutsch und Englisch | ◐ | Menüs, Dialoge, Tutorial, Gegenstände, Fähigkeiten, Aufträge und Meldungen in beiden Sprachen, Wahl im Menü. Englisch ist noch nicht von einem Menschen lektoriert; Handbuch und Beilagen des Pakets nur auf Deutsch | S4 |
| Weitere Sprachen ohne Umbau | ✅ | Ein Ordner unter `texts/` je Sprache. Schriften für andere Alphabete fehlen | S4 |

## 9. Leistung und Stabilität

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| LOD, Instancing, Culling, Hintergrundladen, Caching | ✅ | In Engine und FuhGlGraphics, Abschnittswechsel ohne Standbild | – |
| Wegfindung, Kollision, Physik der Horde | ✅ | Gemessen mit 400 Untoten | S12 |
| Reproduzierbare Messung | ◐ | Benchmark in Stufen mit Bericht. In der CI nur Software-Grafik | S12 |
| 60 Bilder je Sekunde auf Mittelklasse-PC | ⬜ | **Nie gemessen** | S12 |
| Mindestanforderungen | ⬜ | Erst nach Messung | S12 |
| Speicherlecks, Langzeit | ◐ | Speicher bei fünf Abschnittswechseln stabil. Kein Lauf über Stunden | S12 |
| Schwache Hardware | ◐ | Einfache Grafik, Sparautomatik. Raspberry Pi 5 und MacBook nach den Umbauten nicht gemessen | S12 |

## 10. Architektur

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Allgemeines in die Engine, Spiel im Spiel | ✅ | Schichten in der Engine-CI geprüft, [Schnittstellen für Spiele](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/spiel-schnittstellen.md) | laufend |
| Dokumentierte Schnittstellen, Kompatibilität | ✅ | Doku im selben PR, alte Spielstände laden weiter | laufend |
| Lizenzen dokumentiert | ◐ | Inventar vorhanden, rechtliche Prüfung offen | S15 |

## 11. Qualitätssicherung

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Unit-, Integrations-, Regressions-, Spielstand-, Gameplay-Tests | ✅ | [Tests](tests.md), ganze Partien in der CI | laufend |
| Kampagne mit beiden Enden | ◐ | Glocke, Finale und beide Enden im Test, mit gesetzten Spielständen statt am Stück | S15 |
| Rendering-Tests | ◐ | Bild lädt und ist nicht leer. Kein Vergleich mit Musterbildern | S11 |
| Leistungstests mit Grenzwert | ⬜ | Zahlen der CI sagen nichts über echte Geräte | S12 |
| Balancing- und Langzeittests | ⬜ | Fehlen | S9, S12 |
| Hohe Wellen im Endlosmodus | ◐ | Nur gerechnet | S9 |
| Fehlende Handtests gekennzeichnet | ✅ | „Mensch“ in den Paketen, dieser Abgleich | laufend |

## 12. Steam

| Anforderung | Stand | Was da ist, was fehlt | Paket |
| --- | --- | --- | --- |
| Windows-Paket | ◐ | Installationsprogramm, in der CI installiert und gestartet. Nie auf einem echten PC | S1 (Mensch) |
| Linux | ✅ | Archiv, in der CI gestartet | S1 |
| Stabile Spielstände | ✅ | Überstehen Updates, Sicherungskopie | S2 |
| Errungenschaften, Cloud | ⬜ | Braucht das Steamworks-Konto | S14 |
| Hardwareanforderungen | ⬜ | siehe 9 | S12 |
| Screenshots, Trailer | ⬜ | Bilder der Doku, Prototyp des Intros | S14 |
| Lizenz- und Urheberangaben | ◐ | Liegen dem Paket bei, Prüfung offen | S15 |
| Angabe KI-generierter Inhalte | ⬜ | Fehlt | S14 |
| Offline ohne Steam | ✅ | Das Spiel kennt Steam nicht | S14 hält das |

## 13. Vorgehen

Analyse, Schwachstellen, Roadmap und Übernahme in die Doku sind erledigt. Die Umsetzung läuft Paket für Paket, jedes mit Tests, Doku und eigenem PR. Die
abschließende Prüfung ist S15.

## Was als Nächstes kommt

1. **S4 Sprache:** umgesetzt, es fehlt das Lektorat durch einen Menschen.
2. **S3 Rest:** Probe mit echten Controllern, danach Feinschliff.
3. **S5 Einstellungen und Barrierearmut:** umgesetzt, es fehlt die Probe mit Betroffenen.
4. **S9 Balancing-Simulation,** weil S7 und S10 ohne sie blind an den Werten drehen.
5. **S6 bis S8, S10:** Bewegung, Kampfgefühl, Figuren, Bosse.
6. **S11 bis S15.**

S12 beginnt sofort, sobald Messwerte von einem Spiele-PC, dem MacBook oder dem Raspberry Pi vorliegen.
