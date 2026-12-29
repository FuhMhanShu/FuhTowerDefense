# Weg zur Steam-Qualität

Stand: 28.12.2026. Ziel ist ein Spiel, das 19,99 € wert ist. Grundlage ist der Auftrag vom 28.12.2026. Jeder einzelne Punkt des Auftrags steht im [Abgleich](steam-abgleich.md). Diese Seite nennt die Schwachstellen, die Arbeitspakete in
ihrer Reihenfolge und wann ein Paket fertig ist. Der Umfang von 1.0 steht in [Release 1.0](release-1.0.md), der Verlauf in der [Roadmap](roadmap.md).

**Regel:** Ein Haken heißt, dass die genannte Prüfung bestanden ist. Was nur ein Mensch prüfen kann, steht als „Mensch“ dabei und bleibt offen, bis es jemand getan hat.

## Ist-Zustand

| Bereich | Stark | Lücke | Beleg |
| --- | --- | --- | --- |
| Auslieferung | Pakete für Windows und Linux, in der CI gestartet (S1) | nie auf einem echten Spiele-PC | [Pakete](paket.md) |
| Spielstände | überstehen Levelwechsel und Updates, Sicherungskopie (S2) | – | CI lädt nach einer Leveländerung |
| Fenster und Eingabe | Vollbild, Auflösung 50 bis 150 % | Gamepad ohne Probe am Gerät | – |
| Sprache | einheitliches Deutsch | **kein Englisch**, rund 550 Anzeigetexte stehen im Code, dazu die Texte der JSON-Dateien | Zählung im Quelltext |
| Barrierearmut | große Schrift, klare Symbole | keine Schriftgröße, keine Hilfe bei Farbsehschwäche | keine Einstellung vorhanden |
| Animation | viele eigene Figuren, Gang, Schlag, Tod, Ausweichen | Einzelbilder ohne Zwischenbild und Übergang, keine Mimik | `visualFrame` wählt ein Bild |
| Kampfgefühl | Druckwellen, Schadenszahlen, Partikel, Wut, Superkräfte | keine kritischen Treffer, keine Kamerareaktion, kein kurzes Innehalten bei schweren Treffern | nicht in `balance.json` und Kamera |
| Figuren | klare Silhouetten bei Boss, Ritter, Musikanten; Wilma sehr gut | gewöhnliche Untote ähneln sich in Hose, Haltung und Gesicht | Bilder im Handbuch |
| Balance | Werte in einer Datei, sechs Taktiken im Test | keine Simulation über viele Partien, Endlosmodus nur rechnerisch geprüft | `tests/sturm_test.cpp` |
| Menüs | Anzeige und Inventar sind stimmig | Einstellungen sind eine lange Liste ohne Gruppen und Erklärung | Bild Grafikmenü |
| Leistung | Benchmark in Stufen, Automatik | **keine Messung auf einem üblichen Spiele-PC**, Mac und Pi nach den Umbauten offen | [Tests](tests.md) |
| Ton | 201 Klänge aus Aufnahmen, Musik je Lage | wenig Raumklang, keine Musik für Vorbereitung und Erkunden | [Klänge und Musik](concepts/audio.md) |
| Steam | – | keine Errungenschaften, keine Cloud, keine KI-Angabe, kein Trailer | – |
| Spieltests | viele automatische | **noch kein fremder Spieler** | – |

## Arbeitspakete

Nächste Schritte: [Abgleich](steam-abgleich.md#was-als-nächstes-kommt). Reihenfolge: zuerst, was Tests durch Fremde ermöglicht und was sich später nur teuer ändern lässt, danach Spielgefühl und Bild, zuletzt der Store.

| Nr. | Paket | Größe | Braucht | Fertig, wenn |
| --- | --- | --- | --- | --- |
| S1 | **Pakete für Windows und Linux** | M | – | CI baut beide, entpackt sie in einen leeren Ordner und startet dort ein Level. Mensch: auf einem fremden PC gestartet |
| S2 | **Spielstände überleben Updates** | M | – | Ein Spielstand aus einer älteren Version lädt; Test mit einer geänderten Levelfassung; Sicherungskopie bei jedem Speichern |
| S3 | **Vollbild, Tasten, Gamepad** | L | FuhGLCore | Vollbild auf Windows, Linux, macOS; jede Taste änderbar und gespeichert; Mensch: Gamepad |
| S4 | **Deutsch und Englisch** | L | – | Kein Anzeigetext im Code (CI-Prüfung), jeder Schlüssel in beiden Sprachen, Umschalten im Menü. Mensch: Lektorat Englisch. **Umgesetzt, Lektorat offen** ([Texte und Sprachen](concepts/texte.md)) |
| S5 | **Einstellungen und Barrierearmut** | M | S3, S4 | Gruppen mit Erklärung, Schriftgröße in drei Stufen, Farben für Farbsehschwäche; Bilder in 720p, 1080p, 4K und 16:10. **Umgesetzt, Probe mit Betroffenen offen** ([Abgleich](steam-abgleich.md)) |
| S6 | **Animation** | L | Engine | S6.1: [dichtere Wilma-Zyklen und Untotenangriff](concepts/modelle.md#bewegungen-s61); S6.2: vorbereitete Gangbrücken (Engine-Pin aktualisiert); S6.3: [acht eigene Gegnerprofile](concepts/gegner.md#eigene-bewegungen-s63); S6.4: [Pilot für Standardzombie-Übergänge](concepts/gegner.md#animationsübergänge-s64-pilot); offen: Übergänge für alle Gegner, Horde mit 200 höchstens 10 % teurer, Vergleichsfilm |
| S7 | **Kampfgefühl** | M | S6 | S7.1: kritische Nahkampftreffer; S7.2: abschaltbare Kamerareaktionen; S7.3: lokale abschaltbare Trefferpause; offen: gerichtete Trefferreaktion; Mensch: „fühlt sich gut an“ |
| S8 | **Figuren** | L | S6 | Je Gegnerart eigene Silhouette, Haltung und Kleidung; Gesichter mit Ausdruck; Bildvergleich |
| S9 | **Balance** | L | – | Simulation spielt jede Karte mit vielen Taktiken; keine gewinnt überall, jede Waffe ist irgendwo die beste; Endlosmodus bis Nacht 100 gespielt |
| S10 | **Bosskämpfe** | M | S6, S7 | Jeder Boss hat angekündigte Angriffe und mindestens zwei Phasen |
| S11 | **Stilhandbuch und Bild** | M | – | Farbpaletten, Maße und Musterbilder; jede Karte einmal dagegen geprüft |
| S12 | **Leistung** | M | S1 | Messwerte von einem Mittelklasse-PC, Mac und Pi; 60 Bilder je Sekunde in Full HD; vier Stunden Endlosmodus ohne wachsenden Speicher |
| S13 | **Ton** | M | – | Musik wechselt ohne Bruch zwischen Erkunden, Bauen und Kampf; Lizenz jeder Datei in den CREDITS |
| S14 | **Steam** | M | S1–S4 | Errungenschaften und Cloud, das Spiel läuft auch ohne Steam; Angabe zu KI-Inhalten; Store-Bilder und Trailer aus dem Spiel |
| S15 | **Abschlussprüfung** | M | alle | Kampagne mit beiden Enden, Hordensturm, Installation; fünf fremde Spieler ohne Hilfe |

## Nebenbefunde

- Das Wayland-Fenster von FuhGLCore (EGL-Backend) nutzt falsche Protokollnummern. Das Paket nimmt X11, das unter Wayland über XWayland läuft.
- Schutzrechte der eingebauten Grafikverfahren sind noch nicht geprüft. [AGENTS.md](../AGENTS.md) verlangt das vor dem Verkauf, es gehört zu S15.

## Was nur Rico entscheiden oder tun kann

- Steamworks-Konto anlegen (100 US-Dollar je Spiel) und die App-ID liefern; ohne sie bleiben S14-Funktionen eine Attrappe.
- Auf echter Hardware testen: ein Windows-PC mit Grafikkarte, MacBook, Raspberry Pi.
- Fremde Testspieler finden, das Englische lesen lassen, Lizenztext und Namen rechtlich prüfen lassen.

## Verlauf

| Datum | Paket | Stand |
| --- | --- | --- |
| 28.12.2026 | Analyse, Plan | fertig |
| 28.12.2026 | S1 | Windows-Installationsprogramm und Linux-Archiv bauen, starten und speichern in der CI. Mensch: auf einem echten PC offen |
| 28.12.2026 | S2 | Ältere Spielstände laden, Sicherungskopie, Prüfung mit geändertem Level in der CI |
| 28.12.2026 | S3 | Vollbild (F11, Menü) fertig, geprüft unter X11; Windows und macOS nur übersetzt. Tasten und Gamepad offen |
| 28.12.2026 | S3 | Freie Tastenbelegung im Menü. Esc verlässt unter macOS den Vollbildmodus nicht mehr (auf einem Mac noch zu prüfen) |
| 28.12.2026 | S3 | Gamepad: Wilma läuft mit dem Stick, Zeiger, Menü, alle Fähigkeiten. Nur mit gedachtem Controller geprüft |
| 28.12.2026 | S11 | Indirektes Licht (Voxel-GI) an auf Grafikkarten mit OpenGL 4.3, der Raspberry Pi zeichnet wie bisher. Messung auf echter Karte und Schutzrechtsprüfung offen |
