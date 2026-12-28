# Arbeitsweise

## Ablauf

1. Je Aufgabe ein Issue mit Abnahmekriterium.
2. Fehlt etwas in der Engine: Issue im Engine-Repo, im Spiel-Issue verlinken.
3. Ein Branch und ein PR je Aufgabe.

## Definition of Done (im selben PR)

- [ ] Feature läuft und erfüllt das Abnahmekriterium
- [ ] Test vorhanden
- [ ] Neue Texte in `texts/de` und `texts/en`, keine im Code ([Texte und Sprachen](concepts/texte.md))
- [ ] Doku angepasst, inkl. „Stand heute“ in der README
- [ ] Bei sichtbaren Änderungen: echter Screenshot
- [ ] Größere Entscheidung als ADR festgehalten
- [ ] Schutzrechte, Herkunft und Lizenzen gemäß [AGENTS.md](../AGENTS.md) geprüft (oder begründet nicht erforderlich); offene Fragen beim Eigentümer, keine ungeklärte Auslieferung

## Doku-Regeln

- Jedes Thema hat **eine** Quelle, alles andere verlinkt dorthin.
- `handbuch/` für Spielende: Werte kommen aus `balance.json`, Tabellen nie von Hand ändern.
- `tutorials/` nur für Dinge, die heute funktionieren.
- `concepts/` für Technik, Inhalte und Geplantes. Geplantes ist als solches gekennzeichnet.
- Spielbilder nur mit `tools/make_images.py` ([Anleitung](entwickler.md#bilder-der-doku)).
- Konzeptbilder immer als solche kennzeichnen.

## Rechte- und Lizenzprüfung

Die verbindlichen Regeln für alle KI-Helfer stehen zentral in [AGENTS.md](../AGENTS.md). Vor prüfpflichtigen Änderungen die technische Vorprüfung dokumentieren; vor kommerziellen Releases die exakte Auslieferung prüfen. Ungeklärte Fälle vertraulich an den Eigentümer melden und die betroffene Auslieferung zurückstellen.
