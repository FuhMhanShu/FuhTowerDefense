# Tutorial 3: Eigenen Gegner anlegen

## Ohne Programmieren: Werte und Mischung

1. In `balance.json` unter `enemies` Leben, Gold oder Stärke ändern.
2. Unter `nights` die Reihenfolge der Gegner ändern, zum Beispiel einen `"knight"` in die erste Nacht setzen.
3. Spiel neu starten. Ein Tippfehler stoppt den Start und nennt die Stelle.

Tempo und Größe stehen in `prefabs/enemies/`, zum Beispiel `speed` in `runner.json`.

## Ohne Programmieren: anderes Aussehen

Im Editor im Reiter **Meshes** `runner`, `runner-attack` und `runner-death` durch eine eigene GLB-Datei ersetzen
([Modelle](../concepts/modelle.md#im-editor-ansehen-und-ändern)).

## Neuer Typ

Ein ganz neuer Typ braucht ein Prefab, drei Modelle und wenige Zeilen C++: [Neuer Gegner](../concepts/gegner.md#neuer-gegner).

Weiter: [Vogtland-Ort importieren](04-geo-import.md)
