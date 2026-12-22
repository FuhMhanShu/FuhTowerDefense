# ADR-003: Spiellogik als natives Modul

**Status:** Vorgeschlagen
**Datum:** 2026-12-22

## Kontext

`main.cpp` startet den Player per `system()`; eigene Logik ist so nicht möglich.

## Entscheidung

Die Spiellogik wird ein statisch gelinktes Modul (`native.tower-defense`) mit eigenem Host (TD-01).

## Alternativen

Nur JSON-Regeln: reicht nicht für Spawnen, Pfade und Kampf.

## Konsequenzen

- Der Standard-Player lehnt das Projekt dann ab; CI muss den eigenen Host bauen.
- Speichern und Export fehlen bis zu späteren TD-01-Stufen.
