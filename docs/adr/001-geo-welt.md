# ADR-001: Geo-Welt statt prozeduraler Welt

**Status:** Akzeptiert
**Datum:** 2026-12-22

## Entscheidung

FuhTowerDefense verwendet echte Geo-Daten (OpenStreetMap + Höhendaten) statt
prozedural generierter Welten. Jeder Level entspricht einem realen Ort im Vogtland.

## Begründung

- Authentizität: Spieler erkennen echte Orte wieder
- OSM-Daten sind frei verfügbar und detailliert
- Die Engine unterstützt `geo_import` nativ
- Terrain-Kollision und Gebäude-Kollision kommen aus denselben Daten

## Konsequenzen

- Overpass API als externe Abhängigkeit beim Import
- Datenquellen müssen im Spiel genannt werden, siehe [Lizenzen und Quellen](../../CREDITS.md)
- Große Weltareas brauchen Streaming (bereits in Engine)
