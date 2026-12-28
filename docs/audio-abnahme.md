# Abnahme des Klangs

Stand: 28.12.2026. **Geräusche: abgenommen.** Der Projektinhaber hat am 28.12.2026 alle 154 Familien in der Hörprobe gehört, je bis zu drei Varianten, einzeln und nicht im Spiel. Ergebnis: alle passen, nichts zu ändern.

**Offen:** die zehn Musikstücke, die danach ergänzten `muehlrad`, `auftrag-neu` und `auftrag-erledigt` und alles im laufenden Spiel.

## Geprüft (automatisch)

| Was | Ergebnis | Womit |
| --- | --- | --- |
| Alle 643 Dateien vorhanden, benutzt, mit Herkunft | bestanden | `tests/check_project.py`, `tests/check_audio.py` |
| Format, Kanäle, Spitzen, Stille am Rand, Enden ohne Klick, Schleifennaht | bestanden | `tests/check_audio.py` |
| Keine zwei fast gleichen Varianten | bestanden | `tests/check_audio.py` |
| Quellen nicht übersteuert | bestanden | einmalige Messung |
| Stimmung aller 24 Instrumente, Tonarten der Musik | bestanden | einmalige Messung |
| Jeder Ort klingt zu jeder Tageszeit und bei jedem Wetter; Schritte, Waffen | bestanden | `tests/audio_test.cpp` |
| Nacht in Adorf (Testwerte) und Markneukirchen (echte Werte), Gruft, je rund 2 Minuten, ohne Bild | läuft, kein Name fehlt, kein hartes Übersteuern | Spiel mit `--audio` |

## Offen: im laufenden Spiel hören

Als Einzelklang passt alles; hier geht es um Zusammenspiel, Lautstärke und Zeitpunkt. Je Zeile abhaken, wer und wann. Am besten mit Kopfhörer, PC-Lautsprechern und kleinen Lautsprechern, und mit jemandem, der nicht weiß, wie die Klänge entstanden sind.

| Situation | Worauf achten | Gehört von, am |
| --- | --- | --- |
| **Dorfleute** (`dorf-frau`, `dorf-mann`, `gruss-mann`) | Silben echter Stimmen neu gemischt: Klingt es nach Sprache oder nach Schnitt? Schimmert Englisch durch? | |
| **Wilma** (`wilma-verletzt`, `kriegsruf`, `schwert`) | zu hell oder zu „Anime“? Passt der Kriegsruf zu ihr? Er stammt von einer anderen Sprecherin | |
| Zombies, Läufer, Kriecher | unheimlich, nicht grotesk; ermüdet es in der fünften Nacht? | |
| Bosse und Drache | sofort von gewöhnlichen Gegnern zu unterscheiden? | |
| Totenkapelle in Markneukirchen | mehrere Musikanten zugleich, dazu der Totentanz: erträglich? | |
| Armbrust, Katapult, Frost, Magie | Gewicht, Treffer zur richtigen Zeit | |
| Holz, Stein, Eisen, Einsturz | Material erkennbar? | |
| Glocke, Vogtshorn, Zeitriss | als Zeichen wiederzuerkennen? | |
| Umgebung bei Tag, Dämmerung, Nacht, Regen, Nebel | zu leise, zu laut? Doppelt mit den Vögeln der Engine? | |
| Gruft, Höhle, Stollen, Kapelle, Keller | verschieden genug? | |
| Alle acht Fähigkeiten, Wut und Superkräfte | verständlich mitten in der Schlacht? | |
| Musik: alle zehn Stücke | Balance, Spielweise, Länge | |
| Tutorial, Finale in Plauen, Hordensturm, Gewitter, Menüs | noch nicht einmal im Lauf geprüft | |
| Raspberry Pi 5, Windows, MacBook | Ladezeit und rund 120 MB für Geräusche | |

## Nicht enthalten

Gesprochene Dialoge (Deutsch, Englisch), Chor, Drehleier, eigene Musik für Hordensturm, Epilog und Abspann, Schritte je Bodenart über drei hinaus, neue Tonspur für das Spielintro,
Aufnahme eines Pferdeschnaubens (noch berechnet), eigene Klänge für Rückkehr nach der Niederlage, Kauf und Verkauf, Moosmann-Stimme, Klang beim Öffnen einzelner Menüs.

## Rechte

Alle Aufnahmen sind auf ihren Seiten oder in den Sammlungen als CC0 1.0 ausgewiesen ([Liste](audio-katalog.md#quellen)). Die meisten kamen über Sammlungen auf GitHub, nicht von der Ursprungsseite.
Vor dem Verkauf des Spiels die Ursprungsseiten stichprobenartig öffnen und die Lizenz festhalten, vor allem für `mann`, `wilma`, `frau`, `ruf` und `phonix`.
