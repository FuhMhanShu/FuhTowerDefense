# Anforderungen an die Bibliotheken

Stand: 25.12.2026. Der verwendete Engine-Stand steht in `engine.commit`. Verbindlich geplant wird in den Roadmaps der jeweiligen Repos;
diese Liste ist der Bedarf des Spiels. Regel: Spielregeln bleiben im Spiel, Wiederverwendbares
geht in die Bibliothek.

## FuhGameEngine

Die Pakete [TD-01 bis TD-08](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/roadmap.md)
decken Spawnen, Kamera, Wege, Kampf, Bauen und Effekte ab; der genaue Stand steht dort. Zusätzlich:

| ID | Bedarf | Heute | Ab |
| --- | --- | --- | --- |
| GE-01 ✅ | Modulzustand in Spielständen und beim Levelwechsel | `NativeModule::state`, `TravelRequest` | M5 |
| GE-02 | Tageszeit und Wetter im laufenden Spiel ändern | Erledigt: Uhrzeit und Wetter steuert das Spielmodul | M1/M2 |
| GE-03 | Viele animierte Figuren (Instancing oder gebackene Animation, LOD) | Erledigt: fertige Animationsbilder mit Detailstufen; Messung auf dem Pi 5 offen | M2 |
| GE-04 | Wege bei neuen Hindernissen neu berechnen (TD-04 Ausbaustufe) | Erledigt | M3 |
| GE-05 | Zerstörbare Objekte mit Leben, Kollision wird entfernt | Erledigt: `runtime::Obstacle` | M3 |
| GE-06 | Nahkampf mit Animationsmarkern | Erledigt: `runtime::Hero` schlägt zu, Bilder je Bewegung | M5 |
| GE-07 | Inventar-Bildschirm, Ausrüstung mit Werten | Erledigt: Karten mit Farbe, Vergleich und Wartezeit im gezeichneten HUD; Werte berechnet das Spiel | M5 |
| GE-08 | Einstellungsmenü, gestaltbare Menüs, Bildtafeln | Start- und Pausenmenü vorhanden | M6 |
| GE-09 | Export eines Spiels mit nativem Modul | In TD-01 als offen genannt | M6 |
| GE-10 | Mehrsprachigkeit | Offen (HUD-3) | M6 (Release 1.0) |
| GE-11 | Eigene animierte glTF-Modelle importieren und in Spiel und Player darstellen | Erledigt: Reiter „Meshes“ und `meshes` in `project.json` | M2 |
| GE-12 | Comic-Look (Cel-Stufen, Konturen) in Spiel und Player | Erledigt für „high“ (`--style comic`); ohne OpenGL 3.3 kein Comic-Look | Probe in M1, M2 |
| GE-13 | Eigene Quellenangaben des Spiels in den Credits des Startmenüs | Erledigt: `credits` in `game.json`, auf dem Startbildschirm | M2 |
| GE-14 | Klänge und Musik eines Spiels als Projektdatei, abgespielt zum Geschehen, Lautstärke im Menü | Erledigt: `audio.json`, `runtime::PlaySound`, `runtime::Music`; der Ton war vorher auf jedem Rechner stumm | M5 |
| GE-15 | Bausteine für das Tutorial: Anleitungsfeld, Neubeginn beim Reisen, Dachtexturen, einzelne Bäume, mitteleuropäisches Klima | Erledigt: `GameHud::guide`, `TravelRequest::fresh`, `surfaceMaterial`, `landscape.plants`, `landscape.climate` | M5 |

Der Player setzt Objekte nicht auf das Gelände: Die Höhe steht im Level (`tools/level_kit.py` rechnet sie aus).

## FuhGlGraphics

| ID | Bedarf | Heute | Ab |
| --- | --- | --- | --- |
| GL-01 | Bessere Wege, Straßen, Brücken | Erledigt: Pflaster und Feldwege mit Relief, Brücken passen an die Ufer | M2 |
| GL-02 | Besseres Licht, vor allem Dämmerung und Nacht | Erledigt: Abendsonne, Mond, Fensterlicht, Laternen und Fackeln, die sechs nächsten werfen Schatten | M2 |
| GL-03 | Skelett-Animation aus glTF prüfen (eigene Modelle) | glTF-Lader mit Skinning vorhanden | M2 |
| GL-04 | Skinning-Ersatz ohne SSBO (Pi 5) | GPU-Skinning braucht SSBO, sonst keine Verformung | M2 |
| GL-05 | Bronzezeit: Siedlung, Stollen, passende Props | nur Antike-Props mit Säulen | M7, nur bei späterer Produktionsentscheidung |
| GL-06 | Epoche `future` | Fehlt | M8, nur bei späterer Produktionsentscheidung |
| GL-07 | Riss-Effekt | Riss-Effekt offen; Dämonenmodelle kommen aus dem Spiel | M6: mittelalterliches Finale; zusätzliche Dämonen erst bei Fortsetzung |

## FuhGLCore

Für das Desktop-Spiel ist nach heutigem Stand wenig nötig; GPU-Zeitmessung (`Query`) ist schon da.

| ID | Bedarf | Heute | Ab |
| --- | --- | --- | --- |
| CO-01 | Gamepad nativ (Windows, Linux) | Nur im Browser-Adapter gefunden | Optional |
| CO-02 | WebGL-Unterstützung | W0–W3 umgesetzt, Gerätetests offen | Optional |
