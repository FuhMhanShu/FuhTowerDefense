# Lizenzen und Quellen

Diese Datei ist die zentrale Quelle für alle Lizenzangaben des Spiels. Stand: 28.12.2026.

## Was die Spiel-Lizenz abdeckt

Die [proprietäre Lizenz des Spiels](LICENSE) (alle Rechte vorbehalten, [Kurzfassung](LICENSING.md)) gilt für den eigenen Code, die Level und Spielregeln, die eigenen Modelle
(`assets/models/`), die Klänge und die Musik (`assets/audio/`, eigene Kompositionen und Abmischungen aus freien Aufnahmen, siehe [Aufnahmen](#aufnahmen)) und die Bilder (`docs/images/`). Die Bilder im Handbuch
und in der Doku stammen aus dem Spiel (`tools/make_images.py`), Konzeptbilder unter `docs/images/vision/` aus Skripten.

**Nicht** darunter fallen die Geodaten von Adorf, Markneukirchen, Syrau, Plauen, Greiz, Voigtsberg, Mylau, Pöhl, Schöneck, Schneckenstein, Erlbach, Landwüst, Bad Elster und Aschberg (`assets/geo/adorf*`, `assets/geo/markneukirchen*`, `assets/geo/syrau*`, `assets/geo/plauen*`, `assets/geo/greiz*`, `assets/geo/voigtsberg*`, `assets/geo/mylau*`, `assets/geo/poehl*`, `assets/geo/schoeneck*`, `assets/geo/schneckenstein*`, `assets/geo/erlbach*`, `assets/geo/landwuest*`, `assets/geo/badelster*`, `assets/geo/aschberg*`, `assets/geo/milmesgrund*`) und der offenen Welt (`assets/geo/land-*`, `assets/land.json`, `geo-raw/`). Dafür gelten die Lizenzen unten.

## Im Repo enthaltene Daten

`assets/geo/adorf.png` und `adorf.json` (Höhen von Adorf) und der Ausschnitt
`assets/geo/adorf-markt.png` mit `adorf-markt.json` stammen aus den
[Terrain Tiles](https://registry.opendata.aws/terrain-tiles/) (AWS Open Data, Mapzen/Tilezen).
Die Kacheln fassen mehrere Quellen zusammen
([vollständige Liste](https://github.com/tilezen/joerd/blob/master/docs/attribution.md)):

- EU-DEM: Produced using Copernicus data and information funded by the European Union - EU-DEM layers
- SRTM und GMTED2010: courtesy of the U.S. Geological Survey
- ETOPO1: DOC/NOAA/NESDIS/NCEI, U.S. National Oceanic and Atmospheric Administration

`assets/geo/adorf_osm.json` und der Ausschnitt `assets/geo/adorf-markt_osm.json` (Gebäude, Straßen,
Gewässer, Landnutzung) sind aus OpenStreetMap abgeleitet: © OpenStreetMap contributors. Beide Dateien stehen unter der
[Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/),
siehe [openstreetmap.org/copyright](https://www.openstreetmap.org/copyright). Stand: 22.12.2026.

`assets/geo/markneukirchen.png` mit `markneukirchen.json` (Höhen) und `assets/geo/markneukirchen_features.json` (Gebäude, Straßen, Gewässer, Landnutzung) haben dieselben
Quellen und Lizenzen wie bei Adorf: Terrain Tiles und © OpenStreetMap contributors (ODbL). Stand: 26.12.2026, zwei Gebäude auf dem Markt entfernt.

`assets/geo/syrau.png` mit `syrau.json` (Höhen) und `assets/geo/syrau_features.json` haben ebenfalls diese Quellen und Lizenzen: Terrain Tiles und © OpenStreetMap contributors
(ODbL). Stand: 27.12.2026, verändert mit `tools/make_syrau.py`: zwei erfundene Kalkrippen, Neubauten und kleine Wege weggelassen, ein Fahrweg ergänzt.

Dieselben Quellen und Lizenzen haben `assets/geo/plauen.png` mit `plauen.json` und `assets/geo/plauen_features.json`, `assets/geo/greiz.png` mit `greiz.json` und `assets/geo/greiz_features.json`, `assets/geo/voigtsberg.png` mit `voigtsberg.json` und `assets/geo/voigtsberg_features.json`, `assets/geo/mylau.png` mit `mylau.json` und `assets/geo/mylau_features.json`, `assets/geo/poehl.png` mit `poehl.json` und `assets/geo/poehl_features.json`:
Terrain Tiles und © OpenStreetMap contributors (ODbL). Stand: 27.12.2026, verändert mit `tools/make_orte.py`: Schlachtfeld und Burgplatz geebnet, Neubauten
weggelassen, ein Fahrweg ergänzt; in Pöhl dazu das Tal unter der Talsperre und das alte Dorf frei nachgebaut.

Ebenso `assets/geo/schoeneck.png` mit `schoeneck.json` und `assets/geo/schoeneck_features.json`, `assets/geo/schneckenstein.png` mit `schneckenstein.json` und `assets/geo/schneckenstein_features.json`, `assets/geo/erlbach.png` mit `erlbach.json` und `assets/geo/erlbach_features.json`, `assets/geo/landwuest.png` mit `landwuest.json` und `assets/geo/landwuest_features.json`, `assets/geo/badelster.png` mit `badelster.json` und `assets/geo/badelster_features.json`, `assets/geo/aschberg.png` mit `aschberg.json` und `assets/geo/aschberg_features.json`:
Terrain Tiles und © OpenStreetMap contributors (ODbL). Stand: 28.12.2026, verändert mit `tools/make_orte.py`: Schlachtfeld geebnet, Neubauten weggelassen,
ein Fahrweg ergänzt; am Schneckenstein dazu eine erfundene Bergmannssiedlung.

`assets/geo/milmesgrund.png`, `milmesgrund.json`, `assets/geo/milmesgrund_features.json` und `milmesgrund_haeuser.json` (Straße „Am Milmesgrund“, Plauen)
baut `tools/make_milmesgrund.py` aus zwei Quellen, geladen mit `tools/fetch_street_geo.py` am 25.12.2026:

- Straßen, Bach und Landnutzung: © OpenStreetMap contributors, Open Database License 1.0. `milmesgrund_features.json` steht unter der ODbL.
- Gelände, Bewuchs, Gebäude (LoD2) und mittlere Dachfarben aus dem Luftbild: GeoSN, [dl-de/by-2-0](https://www.govdata.de/dl-de/by-2-0),
  <https://www.geodaten.sachsen.de>, Daten verändert.

Das Luftbild selbst liegt nicht im Repo. Hausnummern und Namen fehlen; Wände, Fenster, Gärten und Autos sind erfunden.

`assets/geo/osterburg.png`, `osterburg.json` und `assets/geo/osterburg_features.json` (Level Osterburg, Weida) sowie `assets/geo/elsterberg.png`, `elsterberg.json` und
`assets/geo/elsterberg_features.json` (Burgruine Elsterberg) sind eigene Arbeit aus `tools/make_osterburg.py` und `tools/make_elsterberg.py`: frei nachgebaut, ohne Karten- oder Vermessungsdaten. Dafür gilt die Spiel-Lizenz.

## Vorgesehene Daten für Adorf (noch nicht im Repo)

Die offene Welt (`assets/geo/land-*`, 84 Abschnitte, dazu `assets/land.json`) ist aus denselben beiden Quellen gebaut: Höhen aus den
Terrain Tiles, Straßen, Flüsse, Teiche, Wälder und Ortsnamen aus OpenStreetMap (© OpenStreetMap contributors, ODbL), Stand 28.12.2026.
`tools/make_land.py` verkleinert sie auf 1:8, verlegt Straßen neu und lässt Dörfer weg; Häuser, Mühlen, Stege und Felder sind erfunden.
`tools/make_tasks.py` erfindet die Aufträge dazu.

`tools/fetch_adorf_geo.py` lädt sie (und die OSM-Rohdaten) nach `geo-raw/`; der Ordner wird nicht eingecheckt.

| Daten | Quellenangabe | Lizenz |
| --- | --- | --- |
| Gelände, Oberfläche, 3D-Gebäude, Luftbilder | Quelle: GeoSN, dl-de/by-2-0, <https://www.geodaten.sachsen.de> | [Datenlizenz Deutschland – Namensnennung 2.0](https://www.govdata.de/dl-de/by-2-0) |

Regeln, sobald daraus Spieldaten werden:

- Bei umgerechneten GeoSN-Daten den Zusatz „Daten verändert“ angeben.
- Aus OSM abgeleitete Datensätze stehen beim Veröffentlichen wieder unter der ODbL.
- OSM- und GeoSN-Daten in getrennten Dateien halten, damit die Lizenzen nicht vermischt werden.
- Quelle in `assets/geo/README.md`, in der JSON-Datei neben den Daten und im Spiel nennen.

## Engine und Bibliotheken

- Powered by [FuhGameEngine](https://github.com/FuhMhanShu/FuhGameEngine) by FuhMhanShu
- Powered by [FuhGlGraphics](https://github.com/FuhMhanShu/FuhGlGraphics) by FuhMhanShu
- Powered by [FuhGLCore](https://github.com/FuhMhanShu/FuhGLCore) by FuhMhanShu

Alle drei stehen, anders als das Spiel, unter PolyForm Noncommercial 1.0.0 (Quelltext einsehbar, nicht Open Source).
Kommerzielle Nutzung braucht eine kostenpflichtige Lizenz des Rechteinhabers.
Schrift der Anzeige: [Comic Relief](https://github.com/loudifier/Comic-Relief), SIL Open Font License 1.1
([Lizenztext](licenses/ComicRelief-OFL.txt)), als Bilddaten in `comicfont.hpp`.
Fremdbibliotheken der Engine (u. a. Bullet, miniaudio, stb_vorbis) stehen mit Lizenztexten in deren
[THIRD_PARTY.md](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/THIRD_PARTY.md).

## Aufnahmen

Geräusche und Musik in `assets/audio/` sind aus Aufnahmen gebaut, die ihre Urheber unter [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) freigegeben haben: kommerziell nutzbar, ohne Namensnennung.
Danke an rubberduck, Kenney, Versilian Studios (VCSL, VSCO 2 CE), FreePats, OwlishMedia, Darsycho, AntumDeluge, cicifyre, xathien und alle anderen.
**Vollständige Liste mit Seiten:** [Audiokatalog](docs/audio-katalog.md#quellen); welche Aufnahme in welcher Datei steckt: `tools/audio/herkunft.json`. Rohaufnahmen liegen nicht im Repo.

## Startsequenz und Videodekoder

- [PL_MPEG](https://github.com/phoboslab/pl_mpeg), Dominic Szablewski, MIT, unveränderter Single-Header
  unter `third_party/pl_mpeg/pl_mpeg.h`, Revision `c871f2be022ece7ef4f64230b4fb8e1fb9eb6023`.
  [Vollständiger MIT-Lizenztext](licenses/PL_MPEG-MIT.txt). Kommerziell verwendbar unter Beibehaltung der Lizenzhinweise.
- FuhGameEngine-Logo: vom Projektinhaber bereitgestellt, unverändert in `assets/startup/FuhGameEngine.png`.
- Ninja-Animation: eigene prozedurale Grafik, Spiel-Lizenz.
- Trailer-Prototypen 01/02: eigens generierte Konzeptgrafiken, Musik, deutsche fiktionale Erzählerstimme und Atmosphäre; Schnitt und Medien siehe [Spielintro](docs/concepts/spielintro.md).
- Im GL-Core eingebettete 8×8-Schrift: Daniel Hepper, basierend auf der IBM VGA-Schrift von Marcel Sondaar, Public Domain.
- FFmpeg ist ausschließlich ein Autorenwerkzeug zur Offline-Konvertierung, keine Laufzeitabhängigkeit.

## Wo die Angaben im Spiel stehen

- Dreistufige Startsequenz: Engine-Logo und Urheber, Bibliotheken, Schrift und Geodaten mit Lizenzhinweisen; vollständige Texte in dieser Datei und den Lizenzverzeichnissen.
- Vorhandene Engine-Credits aus `game.json` bleiben erhalten.
- Im laufenden Spiel stehen keine Hinweise

## Vor einer Veröffentlichung

- [ ] `LICENSE`, `LICENSING.md`, `CREDITS.md`, `assets/geo/README.md` und die Lizenztexte der Engine liegen dem Spiel bei
- [ ] Alle verwendeten Datenquellen werden im Spiel genannt
- [ ] Herkunft und Lizenz neuer Modelle, Klänge und Schriften sind hier eingetragen

## Grenze der offenen Welt

- `assets/land-grenze.json`: GeoBasis-DE / Bundesamt für Kartographie und Geodäsie (BKG), 2021, über geoBoundaries, [dl-de/by-2-0](https://www.govdata.de/dl-de/by-2-0). [Datensatz DEU-ADM0-19620994](https://www.geoboundaries.org/data/snapshots/1c423398df24ddf6e730b116567d2181c9782778d0459c3f3b76ca2f9f12b6bc/gbOpen/DEU/ADM0/geoBoundaries-DEU-ADM0.geojson). Daten verändert: auf das Spielgebiet zugeschnitten, gerundet und in Spielkoordinaten projiziert. Kein amtlicher Grenznachweis.
