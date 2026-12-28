# Pakete für Spieler

Aus dem Quellcode entsteht ein Ordner, der ohne Installation weiterer Programme läuft: `Call of the Vogt` (Programm), `game/` (Daten),
`licenses/` und `LIESMICH.txt`.

| System | Datei |
| --- | --- |
| Windows x64 | Installationsprogramm (`.exe`) und `.zip` |
| Linux x64 | `.tar.gz`, gebaut auf Ubuntu 22.04 (glibc 2.35) |

macOS und Raspberry Pi bauen weiter aus dem Quellcode ([Für Entwickler](entwickler.md)).

## Selbst bauen

```sh
cmake -S . -B build-paket -DCMAKE_BUILD_TYPE=Release -DTD_PAKET=ON -DFUHGAME_ENGINE_DIR=../FuhGameEngine
cmake --build build-paket --config Release --target fuh_tower_defense
cd build-paket && cpack -C Release
```

`TD_PAKET` bindet die Laufzeitbibliotheken des Compilers ein und schaltet unter Windows das Konsolenfenster ab. Das Installationsprogramm
braucht [NSIS](https://nsis.sourceforge.io); ohne NSIS entsteht nur das ZIP. Die Versionsnummer steht in `CMakeLists.txt`.

## Was die CI prüft

`.github/workflows/paket.yml` baut beide Pakete bei jeder Änderung an Bau, Start oder Engine-Stand. Danach packt sie das Spiel aus (Linux) oder
installiert es (Windows) und `tools/paket_pruefen.py` startet es zweimal: aus einem leeren Ordner, mit frischem Benutzerordner, beide mit Umlaut
und Leerzeichen im Namen. Adorf muss laden, das Bild darf nicht leer sein, und das Spiel muss speichern können. Unter Windows wird es danach
wieder deinstalliert.

Nicht geprüft: echte Grafikkarten und Treiber, Ton, Virenscanner. Das Programm ist nicht signiert, Windows warnt deshalb
beim Installieren. Über Steam entfällt die Warnung.

## Herunterladen

Die CI legt die Pakete nur ab, wenn das Repo **privat** ist. In einem öffentlichen Repo könnte sie sonst jeder mit GitHub-Konto laden, und das
widerspricht der [Lizenz](../LICENSE).
