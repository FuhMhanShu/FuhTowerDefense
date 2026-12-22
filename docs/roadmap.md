# Roadmap – FuhTowerDefense

Engine-Aufgaben werden **nicht** hier geführt, sondern in der
[Engine-Roadmap (TD-01–TD-08)](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/roadmap.md).
Hier steht nur, was das Spiel braucht. Stand: 22.12.2026.

## M0 · Gerüst ✅

- [x] Projekt, Level Adorf mit Höhendaten, Basis-Prefabs, HUD-Variablen

## M1 · Mini-Level komplett spielbar (aktuell)

Ein Pfad, ein Zombie-Typ, ein Turm-Typ, 3 Tage: looten, bauen, nachts je eine Welle.
Nur Sammeln – kein Inventar, keine Ausrüstung, kein Nahkampf.

| Aufgabe | Engine-Paket | Abnahme |
| --- | --- | --- |
| Spiel als natives Modul | TD-01 (A, B.1 vorhanden) | Eigener Host lädt Adorf und führt feste Ticks aus |
| Zombies spawnen und entfernen | TD-02 | Nach Neustart keine Reste, Projektdateien unverändert |
| Kamera und Bauplatz-Auswahl | TD-03 | Bauplatz per Maus wählbar, ohne Spielfigur |
| Pfad zur Basis | TD-04 | Zombie erreicht die Basis, Leben sinkt um 1 |
| Turmangriff | TD-05 | Headless-Test: Turm besiegt Zombie, Gold steigt |
| Bauen und UI | TD-06 | Gold wird nur bei gültigem Bau abgezogen |
| Looten am Tag | – (Spiel) | 3 Kisten geben Holz/Stein, nur tagsüber neu gefüllt |
| Tag → Dämmerung → Nacht | – (Spiel) | Welle startet erst ab der Dämmerung, auch per „Nacht jetzt starten“ |
| 3 Nächte, Sieg, Niederlage | – (Spiel) | Beide Spielausgänge per Test erreichbar |

## M2 · Dieses Level auf Top-Niveau

| Aufgabe | Engine-Paket | Abnahme |
| --- | --- | --- |
| Echte Adorf-OSM-Daten, Maßstab festlegen | – | Gebäude und Straßen passen zum Gelände ([ADR-005](adr/005-kartenmassstab.md)) |
| Modelle für Zombie, Turm, Basis | – | Keine Platzhalter (Kapsel, Kiste) mehr |
| Treffer-Effekte und Sound | TD-07 | Jeder Treffer ist sichtbar und hörbar |
| Performance | TD-08 | Messwerte für Pi 5 dokumentiert, Ziel 30 FPS bei 720p |

## Backlog (erst nach M2)

Aufbaustrategie (Sperren, Tore, Gräben; braucht TD-04 mit Hindernissen und TD-06),
Weitere Gegner und Türme, Superwaffen je Epoche, Finale in der Jetztzeit, Skillbaum, Physik-Fallen, Wetter, Action-RPG-Ausbau des Lootens (Inventar, Ausrüstung; Engine M8), Comic-Look als Option,
weitere Vogtland-Orte, Zeitreise, Speichern/Export, WebGL, Release.
