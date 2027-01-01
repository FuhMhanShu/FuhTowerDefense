# Tests

## Heute automatisiert (`.github/workflows/ci.yml`)

Der Job `bauen` baut das Spiel einmal. Danach laufen `modelltests` und die sechs Teile der **Spielprobe** nebeneinander. Die Abläufe stehen in
`tests/spielprobe.sh`; ein Teil allein: `tests/spielprobe.sh mauern` in einer frischen Kopie des Projekts. Wird ein Teil rot, nennt die letzte Zeile
den Befehl, die Protokolle hängen als `spielprobe-TEIL` am Lauf.

- Projekt, Level und Prefabs passen zusammen (`tests/check_project.py`)
- Geodaten haben Quellenangaben, auch im Spiel (`tests/check_project.py`)
- Geodaten-Download gegen einen lokalen Testserver (`tests/test_fetch_geo.py`)
- Linux x64: Player lädt Adorf, die Horde hat begehbares Gelände (surfaceless)
- Hohe und Standard-Qualität rendern, Zeitmessung läuft (llvmpipe, keine echten FPS-Werte)
- Ganze Partien: Wellen, Mauern, Türme, Fallen, Skills, vier Taktiken bis zum Sieg, zwei bis zur Niederlage
- Tutorial: alle Schritte bis zur Reise nach Adorf, Neustart der Vorräte, Überspringen
- Öl und Feuer: Ölgraben zündet per Klick und durch ein Fass, brennt aus und ist am Morgen wieder voll
- Turmstufen: Ohne Bauplan geht Stufe 4 nicht, die Höhle bei Adorf gibt ihn frei, der Spielstand behält Plan und Richtung (`tests/towers_test.cpp` prüft Werte und Fundorte)
- Wut und Boni: Alle drei Superkräfte zünden und treffen, Wilma holt einen Bonus; Regeln der Serie in `tests/growth_test.cpp`
- Level Markneukirchen: Mauern neben Riesengeige und Pavillon sind dicht, die Totenkapelle spielt und schießt, Wilma erreicht Kisten, Gräber und Höhle
- Level Osterburg und Elsterberg: Nacht ohne Türme, Rollstein, eine Taktik bis zum Sieg
- S6.4-Pilot: Modell- und Haltepunktprüfung der Übergangsclips (`tests/npc_transition_test.cpp`, mit neuer Engine); [200-NPC-Vergleich](concepts/gegner.md#animationsübergänge-s64-pilot)
- Horden mit 60, 120 und 200 Gegnern gegen sechs Taktiken, die Mechanik mit kleinen Nächten aus `tests/klein`
- Bewegungszyklen, Schlüsselposen, Gelenksprünge, Netztopologie und Ausrüstungshaltepunkte (`tests/animation_test.cpp`); individuelle Gegnerzyklen und Trefferphasen (`tests/enemy_animation_test.cpp`)
- Belagerungsgeräte: 24 Katalogeinträge/Clips, Materialfarben, Stufen, Bewegung und Budget (`tests/siegemodels_test.cpp`); Klangereignisse und Herkunft (`tests/check_audio.py`)
- Modelle, Maßstab und Dreiecke (`tests/models_test.cpp`), Spielwerte (`tests/towers_test.cpp`, `tests/sections_test.cpp`), Stufen und Ausrüstung von Wilma (`tests/growth_test.cpp`)
- Klänge: Jede Datei aus `audio.json` ist da und wird gebraucht (`tests/check_project.py`); in ganzen Nächten klingen Horn, Schüsse, Tode, Treffer der Basis und der Morgen (Ausgabezeile `Cues:`)
- Klangdateien: Format, Spitzen, Stille, Schleifen, Unterschied der Varianten, Katalog (`tests/check_audio.py`); Umgebung, Schritte und Waffen (`tests/audio_test.cpp`)
- Uhr und Wetterplan (`tests/sky_test.cpp`)
- Neuer Ort: `tools/new_place.py` legt ihn in einer Kopie an, Wilma und die Horde finden dort ihren Weg
- Tabellen im Handbuch passen zu `balance.json` und `assets/reise.json`, Verweise und Bilder der Doku sind vorhanden (`tests/check_docs.py`)

- Benchmark: zwei Grafikstufen nacheinander mit Bericht
- Gruft, Spielstand, Stufen, Fähigkeiten und Ausrüstung

- Offene Welt: über Straßen und querfeldein in den Nachbarabschnitt (`tests/querfeldein.sh`)
- Pakete: Windows-Installer und Linux-Archiv in einen leeren Ordner, zweimal starten ([Pakete](paket.md))

Ganze Partien spielt die CI nur unter Linux x64; unter Windows prüft sie Installation, Start und ein Bild. Die Engine baut und testet sie zusätzlich unter Linux ARM64, Windows und macOS.

## Zusätzliche Abnahme für Version 1.0 (noch offen)

Die folgende Abnahme ergänzt die vorhandenen CI-Tests und ist noch nicht als bestanden zu werten:

- Kampagne vom Prolog bis zum mittelalterlichen Finale in Plauen, beide Enden erreichbar; Dialoge überspringbar und Handlung nachvollziehbar.
- Endlosmodus: Einstieg ohne Kampagnenabschluss, Übergang von Nacht 5 zu Nacht 6, hohe Nachtindizes, kontrollierte Gegnerzahl, Niederlage und Rekord.
- Spielstände: Nacht und Ressourcen nach Laden unverändert; getrennte Kampagnen- und Endlosdaten; kein Überschreiben des jeweils anderen Modus.
- Installation, Start und vollständiger Spielablauf auf den vorgesehenen Windows- und Linux-Releaseplattformen.
- Externe Spieltests zu Verständlichkeit, Schwierigkeit, Abwechslung, Leistung und Stabilität.

Details: [Release-Checkliste](release-1.0.md) und [Endlosmodus](concepts/endlosmodus.md).

## Zielplattformen

| Plattform | Tier | Grafik | Status | Testanleitung |
| --- | --- | --- | --- | --- |
| Raspberry Pi 5 | L | GL/GLES 3.1 | Ziel, ungetestet | siehe unten |
| Linux x64 | M/H | GL 3.3+ | CI-Smoke | CI |
| macOS | M | GL 3.3+ | von Hand gestartet (MacBook Pro 2018, 25.12.2026): läuft, ruckelt aber. Danach in Adorf gut zwei Drittel weniger Zeichenaufrufe und eine Grenze für Retina-Bildpunkte, neue Messung fehlt | siehe unten |
| Windows, Linux ARM64 | L–H | GL 3.1+ | Spiel ungetestet | – |
| Browser (WebGL 2) | L/M | WASM | geplant (Engine W2) | – |

## Manuell (Pi 5, Mac, PC)

```sh
build/fuh_tower_defense . --level adorf --benchmark-stages all --size 1280x720 \
  --pick tower-slot-1,tower-slot-1,key:n,wait:600 --report messung.json
```

Auf dem Pi ohne Bildschirm `FUHGL_BACKEND=surfaceless` davorsetzen.

Das misst Adorf bei Nacht mit anrückender Horde in sechs Grafikstufen und nennt am Ende die höchste flüssige. Auf dem Pi 5 laufen wegen OpenGL 3.1
nur `minimal` und `standard`. Bedeutung der Stufen und des Berichts:
[Benchmark der Engine](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/benchmark.md). Im Browser geht das erst mit dem Web-Player.
