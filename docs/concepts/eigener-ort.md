# Dritter Modus: Dein Ort

> Status: **Idee, vorgemerkt am 27.12.2026.** Die Kampagne wird zuerst fertig. Umfang und Termin sind offen.

## Ziel

Neben Kampagne und [Endlosmodus](endlosmodus.md) gibt es einen dritten Modus: Der Spieler holt seinen eigenen Ort im Vogtland ins Spiel und verteidigt ihn.
Alles geht im Spielmenü. Niemand muss ein Skript starten, eine Datei suchen oder den Editor öffnen.

## So soll es sich anfühlen

1. Im Hauptmenü **Dein Ort** wählen.
2. Ortsnamen eintippen oder auf der Karte des Vogtlands antippen, den Ausschnitt verschieben.
3. Kurz warten: Gelände, Straßen und Häuser werden geholt, daraus entsteht das Level.
4. Vorschau ansehen, bei Bedarf Basis und Richtung der Horde ändern, spielen.
5. Der Ort bleibt gespeichert und lässt sich danach ohne Internet spielen.

## Was es dafür schon gibt

| Baustein | Heute | Fehlt |
| --- | --- | --- |
| Kartendaten holen und umrechnen | `geo_import` im Editor der Engine | Aufruf aus dem Spielmenü, Ladeanzeige, verständliche Fehler |
| Schlachtfeld, Bauplätze, Kisten, Gräber | `tools/make_orte.py` und [neue Orte per Befehl](../tutorials/05-neuer-ort.md) | dieselben Regeln im Spiel selbst, in C++ und für beliebige Straßen |
| Fachwerk statt Neubauten | Generator der Engine | – |
| Karte und Ortsliste | [Reisekarte](../handbuch/reise.md) | Suche nach Ortsnamen, Ausschnitt wählen |

## Zu klären

- **Erlaubnis der Datenquellen:** Viele Spieler dürfen die offenen Server nicht überlasten. Zu prüfen sind Nutzungsregeln, Zwischenspeicher oder ein mitgeliefertes Datenpaket für das Vogtland.
- **Lizenz:** Hinweis auf OpenStreetMap und die Höhendaten auch bei eigenen Orten, wie bisher auf dem Startbildschirm.
- **Spielbarkeit:** Jeder Ort braucht einen freien Weg für die Horde. Das Spiel prüft ihn und schlägt sonst einen anderen Ausschnitt vor.
- **Offline:** Ohne Internet bleiben gespeicherte Orte spielbar, das Menü sagt klar, warum ein neuer gerade nicht geht.
- **Allgemein halten:** Holen und Umrechnen gehören als neutrale Schnittstelle in die Engine, die Regeln für das Schlachtfeld ins Spiel.
