# Dokumentation

**Call of the Vogt** ist der Spieltitel; das Repository heißt FuhTowerDefense. Die Dokumentation unterscheidet den aktuell spielbaren Entwicklungsstand von der geplanten kostenpflichtigen Vollversion.

- [Release 1.0 – Stand und Abnahme](release-1.0.md)
- [Roadmap](roadmap.md) für die einzelnen Entwicklungsschritte
- [Weg zur Steam-Qualität](steam-qualitaet.md): Schwachstellen, Arbeitspakete, Abnahme
- [Abgleich mit dem Auftrag](steam-abgleich.md): jeder Punkt mit Stand und Arbeitspaket
- [Quests im Graph-Editor](concepts/quests.md): Nebenaufgaben ohne Programmieren ändern und testen
- [Texte und Sprachen](concepts/texte.md): Deutsch und Englisch, neue Texte, weitere Sprachen
- [Pakete für Spieler](paket.md): Windows und Linux

## Spielen

- **[Spielhandbuch](handbuch/README.md):** [Wilma](handbuch/held.md), [Gegner](handbuch/gegner.md), [Türme und Skills](handbuch/tuerme.md),
  [Mauern, Tore, Gräben](handbuch/mauern.md), [Fallen](handbuch/fallen.md), [Orte und Gebäude](handbuch/orte.md), [Taktik](handbuch/taktik.md)

## Tutorials

1. [Spiel starten](tutorials/01-starten.md)
2. [Adorf im Editor erkunden](tutorials/02-adorf-erkunden.md)
3. [Eigenen Gegner anlegen](tutorials/03-neue-zombies.md)
4. [Vogtland-Ort importieren](tutorials/04-geo-import.md)
5. [Neuen Ort auf die Reisekarte setzen](tutorials/05-neuer-ort.md)

## Technik und Konzepte

Die Konzeptseiten kennzeichnen vorhandene Funktionen und geplante Erweiterungen. Das Spielhandbuch beschreibt den aktuellen Spielstand.

| Thema | Seite |
| --- | --- |
| Handlung und Figuren | [Story des Mittelalter-Grundspiels](concepts/story.md), [Epochen](concepts/epochen.md), [mögliche Fortsetzungen/DLCs](concepts/fortsetzungen.md) |
| Cinematic und Spielintro | [Prototyp 02 – Der Ruf der Ahnen](concepts/spielintro.md) (MP4-Referenz und integrierter Splash-Prototyp), [Zwischenszenen](concepts/zwischenszenen.md) |
| Zahlen ändern | [balance.json](concepts/balance.md) |
| Orte automatisch durchspielen lassen | [KI-Spieler](concepts/ki-spieler.md) |
| Seiten und Bauzeit verstehen | [Verteidigung](concepts/verteidigung.md) |
| Spielmechanik | [Gegner](concepts/gegner.md), [Horden und Boni](concepts/horden.md), [Beute und Ausbau](concepts/beute-ausbau.md), [Orte halten](concepts/orte-halten.md), [Türme und Skills](concepts/tuerme-skills.md), [Mauern](concepts/aufbau.md), [Fallen](concepts/physik-fallen.md), [Tag, Nacht, Wetter und Wellen](concepts/tag-nacht.md) |
| Aussehen | [Stilblatt](concepts/stil.md), [Modelle](concepts/modelle.md), [Landschaft](concepts/landschaft.md), [Effekte](concepts/effekte.md) |
| Karten | [Am Milmesgrund (Tutorial)](concepts/milmesgrund.md), [Osterburg](concepts/osterburg.md), [Burgruine Elsterberg](concepts/elsterberg.md), [Schöneck, Schneckenstein, Erlbach](concepts/story.md#sagen-und-sagengestalten), [Landwüst, Elster, Aschberg](concepts/oberland.md), [Plauen, Greiz, Voigtsberg, Mylau, Pöhl](concepts/weitere-orte.md), [Markneukirchen](concepts/markneukirchen.md), [Syrau](concepts/syrau.md) |
| Klänge und Musik | [Klänge und Musik](concepts/audio.md), [Audiokatalog](audio-katalog.md), [Abnahme](audio-abnahme.md) |
| Heldin und Dungeons (M5) | [Wilma](concepts/held.md), [Dungeons](concepts/dungeons.md) |
| Bauen | [Freies Bauen](concepts/freies-bauen.md) |
| Endlosmodus (geplant für 1.0) | [Hordensturm – Überlebensmodus](concepts/endlosmodus.md) |
| Eigener Ort (Idee) | [Dritter Modus: Dein Ort](concepts/eigener-ort.md) |
| Reise und Sandbox | [Offenes Vogtland](concepts/offene-welt.md), [Schauplätze und regionale Levelideen](concepts/schauplaetze.md) |

## Projekt

- [Vision](VISION.md) und [Roadmap](roadmap.md)
- [Entwickler-Doku](entwickler.md), [Tests](tests.md), [Arbeitsweise](arbeitsweise.md)
- [Engine-Anforderungen](engine-anforderungen.md)
- [Lizenzen und Quellen](../CREDITS.md), [Wer darf was?](../LICENSING.md)

## Entscheidungen (ADR)

| Nr. | Thema | Status |
| --- | --- | --- |
| [001](adr/001-geo-welt.md) | Geo-Welt statt prozeduraler Welt | Akzeptiert |
| [002](adr/002-zombie-ki.md) | Wegpunkte, danach freie Wegsuche | Akzeptiert, erweitert |
| [003](adr/003-natives-modul.md) | Spiellogik als natives Modul | Akzeptiert |
| [004](adr/004-engine-version.md) | Engine-Version festpinnen | Akzeptiert |
| [005](adr/005-kartenmassstab.md) | Kartenmaßstab 1 : 1 | Akzeptiert |
| [006](adr/006-lizenz.md) | Lizenz: nichtkommerziell frei | Ersetzt durch 007 |
| [007](adr/007-lizenz-proprietaer.md) | Lizenz: proprietär, keine kostenlose Nutzung | Akzeptiert |
| [008](adr/008-klang-aus-aufnahmen.md) | Klang aus freien Aufnahmen statt berechnet | Akzeptiert |
