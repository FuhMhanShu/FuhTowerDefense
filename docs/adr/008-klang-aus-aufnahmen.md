# ADR 008: Klang aus freien Aufnahmen statt berechnet

Stand: 28.12.2026. Akzeptiert, Geräusche vom Projektinhaber gehört ([Abnahme](../audio-abnahme.md)).

**Lage:** Alle Klänge und die Musik wurden berechnet (`tools/make_audio.py`). Stimmen, Holz und Streicher klangen künstlich.

**Entscheidung:** Geräusche werden aus Aufnahmen geschichtet, Musik mit aufgenommenen Einzeltönen gespielt. Erlaubt ist nur CC0 1.0: kommerziell nutzbar, ohne Pflichten, auch in einem öffentlichen Repo.
Die Rezepte bleiben Code, damit sich jeder Klang ändern und neu bauen lässt. Rohaufnahmen und Master liegen nicht im Repo.

**Verworfen:** FilmCow-SFX (eigene Bedingungen, Weitergabe ungeklärt), GPL-Klangsätze, Chor unter CC BY (nicht erreichbar), künstlicher Chor und Sprachausgabe (Qualität).

**Folgen:** mehr Arbeitsspeicher (rund 240 statt 64 MB), 29 statt 14 MB auf der Platte. `make_audio.py` bleibt als Rückfall, überschreibt Aufnahmen aber nicht mehr.
