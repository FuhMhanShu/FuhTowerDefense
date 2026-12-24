# Anforderungen an die Bibliotheken

Stand: 22.12.2026, geprüft gegen FuhGameEngine `ba8d6a7`, FuhGlGraphics `cd6aefc`,
FuhGLCore `2e5f0ab`. Verbindlich geplant wird in den Roadmaps der jeweiligen Repos;
diese Liste ist der Bedarf des Spiels. Regel: Spielregeln bleiben im Spiel, Wiederverwendbares
geht in die Bibliothek.

## FuhGameEngine

Die Pakete [TD-01 bis TD-08](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/roadmap.md)
bestehen bereits. Offen sind TD-01B.2b und TD-02 bis TD-08. Zusätzlich:

| ID | Bedarf | Heute | Ab |
| --- | --- | --- | --- |
| GE-01 | Modulzustand in Spielständen | In TD-01 als offen genannt | M5 |
| GE-02 | Tageszeit und Wetter im laufenden Spiel ändern | Ambiente je Level, Wetterwechsel offen | M1/M2 |
| GE-03 | Viele animierte Figuren (Instancing oder gebackene Animation, LOD) | Höchstens 16, CPU-Skinning | Messen in M1, Umsetzen in M2 |
| GE-04 | Wege bei neuen Hindernissen neu berechnen (TD-04 Ausbaustufe) | Folgestufe | M3 |
| GE-05 | Zerstörbare Objekte mit Leben, Kollision wird entfernt | Über TD-02/TD-05 zu lösen | M3 |
| GE-06 | Nahkampf mit Animationsmarkern | Animationsgraph offen | M5 |
| GE-07 | Inventar-Bildschirm, Ausrüstung mit Werten | Gegenstände vorhanden, Rest offen | M5 |
| GE-08 | Einstellungsmenü, gestaltbare Menüs, Bildtafeln | Start- und Pausenmenü vorhanden | M6 |
| GE-09 | Export eines Spiels mit nativem Modul | In TD-01 als offen genannt | M6 |
| GE-10 | Mehrsprachigkeit | Offen (HUD-3) | M10 |
| GE-11 | Eigene animierte glTF-Modelle importieren und in Spiel und Player darstellen | Im Engine-Code kein Aufruf des glTF-Laders gefunden | M2, Probe in M1 |
| GE-12 | Comic-Look (Cel-Stufen, Konturen) in Spiel und Player | Erledigt für „high“ (`--style comic`); ohne OpenGL 3.3 kein Comic-Look | Probe in M1, M2 |
| GE-13 | Eigene Quellenangaben des Spiels in den Credits des Startmenüs | Startmenü nennt nur Engine und Grafik; Spiel zeigt die Quelle als Meldung beim Levelstart | M2 |

Beim Neuaufbau von M0 aufgefallen: Der Player setzt Objekte nicht auf das Gelände, die Höhe steht
von Hand im Level (betrifft TD-02).

## FuhGlGraphics

| ID | Bedarf | Heute | Ab |
| --- | --- | --- | --- |
| GL-01 | Bessere Wege, Straßen, Brücken | Erledigt: Pflaster mit Relief, Brücken passen an die Ufer | M2 |
| GL-02 | Besseres Licht, vor allem Dämmerung und Nacht | Erledigt: Abendsonne, Mond, Fensterlicht, Laternen und Fackeln, die sechs nächsten werfen Schatten | M2 |
| GL-03 | Skelett-Animation aus glTF prüfen (eigene Modelle) | glTF-Lader mit Skinning vorhanden | M2 |
| GL-04 | Skinning-Ersatz ohne SSBO (Pi 5) | GPU-Skinning braucht SSBO, sonst keine Verformung | M2 |
| GL-05 | Antike: germanische Siedlung, passende Props | Antike-Props, Siedlung prüfen | M7 |
| GL-06 | Epoche `future` | Fehlt | M8 |
| GL-07 | Riss-Effekt | Riss-Effekt offen; Dämonenmodelle kommen aus dem Spiel | M9 |

## FuhGLCore

Für das Desktop-Spiel ist nach heutigem Stand wenig nötig; GPU-Zeitmessung (`Query`) ist schon da.

| ID | Bedarf | Heute | Ab |
| --- | --- | --- | --- |
| CO-01 | Gamepad nativ (Windows, Linux) | Nur im Browser-Adapter gefunden | Optional |
| CO-02 | WebGL-Unterstützung | W0–W3 umgesetzt, Gerätetests offen | Optional |
