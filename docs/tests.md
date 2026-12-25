# Tests

## Heute automatisiert (`.github/workflows/ci.yml`)

- Projekt, Level und Prefabs passen zusammen (`tests/check_project.py`)
- Geodaten haben Quellenangaben, auch im Spiel (`tests/check_project.py`)
- Geodaten-Download gegen einen lokalen Testserver (`tests/test_fetch_geo.py`)
- Linux x64: Player lädt Adorf, die Horde hat begehbares Gelände (surfaceless)
- Hohe und Standard-Qualität rendern, Zeitmessung läuft (llvmpipe, keine echten FPS-Werte)
- Ganze Partien: Wellen, Mauern, Türme, Fallen, Skills, vier Taktiken bis zum Sieg, zwei bis zur Niederlage
- Tutorial: alle Schritte bis zur Reise nach Adorf, Neustart der Vorräte, Überspringen
- Level Osterburg und Elsterberg: Nacht ohne Türme, Rollstein, eine Taktik bis zum Sieg
- Modelle, Maßstab und Dreiecke (`tests/models_test.cpp`), Spielwerte (`tests/towers_test.cpp`, `tests/sections_test.cpp`), Stufen und Ausrüstung des Helden (`tests/growth_test.cpp`)
- Klänge: Jede Datei aus `audio.json` ist da und wird gebraucht (`tests/check_project.py`); in ganzen Nächten klingen Horn, Schüsse, Tode, Treffer der Basis und der Morgen (Ausgabezeile `Cues:`)
- Uhr und Wetterplan (`tests/sky_test.cpp`)
- Tabellen im Handbuch passen zu `balance.json`, Verweise und Bilder der Doku sind vorhanden (`tests/check_docs.py`)

Pi 5 und andere Plattformen werden noch nicht getestet.

## Zielplattformen

| Plattform | Tier | Grafik | Status | Testanleitung |
| --- | --- | --- | --- | --- |
| Raspberry Pi 5 | L | GL/GLES 3.1 | Ziel, ungetestet | siehe unten |
| Linux x64 | M/H | GL 3.3+ | CI-Smoke | CI |
| Linux ARM64, macOS, Windows | L–H | GL 3.1+ | geplant | – |
| Browser (WebGL 2) | L/M | WASM | geplant (Engine W2) | – |

## Manuell (Pi 5)

```sh
FUHGL_BACKEND=surfaceless build/fuh_tower_defense . --benchmark-stages all --size 1280x720 \
  --pick tower-slot-1,tower-slot-1,key:n,wait:600 --report pi5.json
```

Das misst Adorf bei Nacht mit anrückender Horde in sechs Grafikstufen und nennt am Ende die höchste flüssige. Auf dem Pi 5 laufen wegen OpenGL 3.1
nur `minimal` und `standard`. Bedeutung der Stufen und des Berichts:
[Benchmark der Engine](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/benchmark.md). Im Browser geht das erst mit dem Web-Player.
