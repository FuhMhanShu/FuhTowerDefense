# ADR-004: Engine-Version festpinnen

**Status:** Vorgeschlagen
**Datum:** 2026-12-22

## Kontext

Die CI klont immer den neuesten Engine-Stand; fremde Änderungen können das Spiel brechen.

## Entscheidung

Der feste Engine-Commit steht in `engine.commit` (Start: `ba8d6a7`). Updates kommen als eigener PR.

## Konsequenzen

- CI baut genau diesen Commit (`tools/build_engine.sh`).
- Neue TD-Funktionen erst nach Anheben des Commits.
