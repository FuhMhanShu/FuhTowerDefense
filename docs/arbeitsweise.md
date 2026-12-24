# Arbeitsweise

## Ablauf

1. Je Aufgabe ein Issue mit Abnahmekriterium.
2. Fehlt etwas in der Engine: Issue im Engine-Repo, im Spiel-Issue verlinken.
3. Ein Branch und ein PR je Aufgabe.

## Definition of Done (im selben PR)

- [ ] Feature läuft und erfüllt das Abnahmekriterium
- [ ] Test vorhanden
- [ ] Doku angepasst, inkl. „Stand heute“ in der README
- [ ] Bei sichtbaren Änderungen: echter Screenshot
- [ ] Größere Entscheidung als ADR festgehalten

## Doku-Regeln

- Jedes Thema hat **eine** Quelle, alles andere verlinkt dorthin.
- `handbuch/` für Spielende: Werte kommen aus `balance.json`, Tabellen nie von Hand ändern.
- `tutorials/` nur für Dinge, die heute funktionieren.
- `concepts/` für Technik, Inhalte und Geplantes. Geplantes ist als solches gekennzeichnet.
- Spielbilder nur mit `tools/make_images.py` ([Anleitung](entwickler.md#bilder-der-doku)).
- Konzeptbilder immer als solche kennzeichnen.
