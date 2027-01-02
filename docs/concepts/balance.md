# Spielwerte in `balance.json`

> Status: **im Spiel**.

Kosten, Schaden, Leben, Wellen und Skills stehen in `balance.json` im Projektordner. Datei ändern, Spiel neu starten, fertig.
Ein neuer Build ist nicht nötig.

| Abschnitt | Inhalt |
| --- | --- |
| `time` | Länge von Tag und Dämmerung, Abstand zwischen zwei Gegnern im selben Pulk (Sekunden) |
| `towers` | je Turm und Stufe Kosten, Schaden, Abstand der Schüsse, Reichweite, Umkreis, Bremse; `push`: so weit fliegen Getroffene (Meter); `health`: Leben je Stufe; `crew`: Schützen; `volley`, `sniper`, `firebomb`, `hail`: Stufe 4 und 5 je Richtung, dazu `iron` und `pierce`, `fireSeconds` oder `pieces`; `manaMax`, `manaPerSecond` und `mana` für die Magie |
| `skills` | Preis je Stufe, Punkte je Nacht, Bonus je Zweig (0.2 = 20 %) |
| `enemies` | Leben, verlorene Leben beim Durchbruch, Gold, Skillpunkte, Stärke gegen Mauern; Extras für Werfer, Zombie-Katapult, Seuchenträger und Anführer (`helper`, `helpers`, `ragePace`, `rageStrength`) |
| `tutorialNight` | dasselbe für die eine Nacht im [Tutorial](milmesgrund.md) |
| `nights` | jede Nacht (1 bis 14, der Ort ist nach der letzten gehalten) als Liste von [Pulks](horden.md#technik): Zeit und Anzahl je Gegnerart |
| `walls` | Kosten und Leben je Stufe; `acceptedDetour`: Umweg in Metern, den Zombies laufen, statt eine Mauer einzuschlagen |
| `free` | [freies Bauen](freies-bauen.md): `towers`, `traps` und `sections` (Mauerstücke), so viele mehr als vorbereitete Plätze; `rise`: Aufschlag je weiterem Bau |
| `traps` | Kosten, Schaden, Größe, Zündzeit, Tempo des Rollsteins, Tempo, Umdrehungen und Pause des Balkens, `beamBrake`: Schwung je Treffer, `push`: Flugweite |
| `chest` | Inhalt einer Kiste |
| `growth` | Wilma: Erfahrung je Stufe (`levels`, insgesamt), Erfahrung je Gold eines Gegners, Kiste und Fundort, Werte der Wege je Rang (`blade`, `storm`, `guard`, `scout`, `brew`, `ambush`), `betterPerRank`: so viel stärker wird eine Fähigkeit mit jedem weiteren Rang, `abilities`: Wartezeit, Schaden, Reichweite |
| `gear` | [Ausrüstung](beute-ausbau.md#wilmas-ausrüstung): Fundchance in Grab 1, Grab 2, Höhle; `drop`: Chance je Untotem, den Wilma besiegt; mittlerer Wert je Eigenschaft und Seltenheit, `perLevel`: Zuwachs je Stufe; `extra`: Anteil einer Zusatzeigenschaft; `set`: Setteil statt Episch; `mostArmour`, `mostReady`: Obergrenzen; `powers`: Wirkungen der Einzelstücke |
| `hero` | Leben, Schaden und Tempo von Wilma, Erholung am Tag, `guard`: Umkreis in Metern, den sie bewacht; `notice`: so nah weckt sie Wächter; `criticalChance`: Chance (0–1) je normalem Nahkampfschlag, `criticalMultiplier`: Schadensfaktor (1–3) |
| `fire` | [Öl und Feuer](../handbuch/fallen.md#öl-und-feuer): Schaden, Dauer, Überspringen, Anteil bei Regen |
| `rage` | [Wut](../handbuch/wut.md): `need` Punkte bis voll; Serie: Pause in Sekunden, alle `seriesStep` Besiegte `seriesBonus` mehr, höchstens `seriesMost`-mal; je Superkraft Dauer, Takt oder Tempo, Schaden, Umkreis, Stoß, `heal` |
| `bonus` | `every`: ungefähr nach so vielen Besiegten einer, `seconds`: so lange liegt er, dazu Gold, Dauer und Stärke von doppeltem Schaden und Frost |
| `placeNights` | eigene Nächte je Ort, aufgebaut wie `nights`; `nacht-der-glocke` ist die eine Nacht, in der Marga gießt |
| `endless` | [Hordensturm](endlosmodus.md): Untote in Nacht 1 (`first`), je Nacht mehr (`perNight`), höchstens (`most`), `bossEvery`, Sekunden von Pulk zu Pulk, Nachschub `gold` (Anfang, je Nacht, höchstens), `share` und `tough` je Schwierigkeit |
| `story` | [Geschichte](story.md): `kingHealth` (so vielfaches Leben hat der König im Finale), `bell…` (Schaden, Rückstoß, Schläge und Takt der Glocke), `vine…` (Ranken des Moosmanns: Umkreis, Bremse, Takt und Dauer in den großen Nächten) |
| `journey` | [Reise](offene-welt.md): Leben je Ort, `toughPerPlace`, `toughPerLevel` und `toughPerNight` (so viel zäher werden Untote je gehaltenem Ort, je Stufe und je Nacht), `toughNights` (eigener Wert je Ort), `toughPlaces` (mehr Orte zählen dafür nicht), Geschenk zur Ankunft. Nachschub und Texte der Orte stehen in `assets/reise.json` |
| `lairs`, `crypt`, `cave`, `ways` | Grab 1, Grab 2 und Höhle; zwei Sarkophage und Altar der Gruft; zwei Knochenlager und Hort der Drachenhöhle; die drei Kammern der Dungeons am Weg: `guards` (Gegner aus `enemies`, höchstens neun), `boss` (so vielfaches Leben hat der erste) und die Beute |

**Nicht hier:** Startvorräte stehen in `game.json`, Partikeleffekte in [`effects/`](effekte.md), Tempo und Größe der Gegner in `prefabs/enemies/`.

**Fehler:** Das Spiel prüft die Datei beim Start. Fehlt ein Wert oder ist einer falsch geschrieben oder unsinnig, startet es
nicht und nennt die Stelle, zum Beispiel:

```text
Spielwerte ungültig: ./balance.json: towers.archer.levels[1].damage: -1 liegt nicht zwischen 0 und 100000
```

**Balance prüfen:** Im Projektordner

```sh
cmake --build build --target towers_test sections_test growth_test journey_test
build/towers_test && build/sections_test && build/growth_test && build/journey_test
```

**Handbuch:** `python3 tools/handbuch_zahlen.py` schreibt die Tabellen im [Handbuch](../handbuch/README.md) neu. Die CI meldet veraltete Tabellen.

Die Tests lesen dieselbe Datei und prüfen die Spielidee: Jede Stufe ist besser als die davor, jeder Turm behält seine Rolle, die
Punkte reichen nicht für alles, und eine Mauerreihe ist an Tag 1 bezahlbar. Danach spielt die CI schwache und starke Taktiken über alle fünf Nächte: Die schwachen müssen verlieren, die starken gewinnen.

## Ganze Partien simulieren

Wie schwer ein Ort für Anfänger, normale Spieler und Profis ist, zeigt der [KI-Spieler](ki-spieler.md). Hier geht es um einzelne Taktiken.

`tools/simulate_balance.py` spielt Orte mit festen Taktiken durch: das echte Spiel ohne Bild, Nacht für Nacht mit Spielstand. Eine Partie dauert
eine bis drei Minuten.

```sh
python3 tools/simulate_balance.py --orte adorf,syrau --taktiken armbrust,magie,gemischt:ohne-kraft --parallel 2 --ziel ergebnis.csv
```

Stand 29.12.2026, je eine Partie. „hält, 40“ heißt: alle fünf Nächte überstanden, 40 von 40 Leben übrig.

| Taktik | Adorf | Osterburg | Markneukirchen | Syrau |
| --- | --- | --- | --- | --- |
| nichts tun | fällt in Nacht 1 | fällt in Nacht 1 | fällt in Nacht 1 | – |
| nur Wilma | fällt in Nacht 1 | fällt in Nacht 1 | fällt in Nacht 1 | – |
| nur Armbrüste | hält, 40 | hält, 40 | hält, 40 | hält, 40 |
| nur Katapulte | hält, 40 | hält, 40 | hält, 40 | hält, 40 |
| nur Frost | hält, 15 | hält, 40 | hält, 34 | hält, 40 |
| nur Magie | fällt in Nacht 4 | fällt in Nacht 5 | fällt in Nacht 5 | fällt in Nacht 4 |
| Mauern und Armbrüste | hält, 40 | hält, 40 | hält, 40 | hält, 40 |
| Fallen und Armbrüste | hält, 40 | hält, 40 | hält, 40 | hält, 40 |
| Armbrust, Katapult, Frost, Mauern | hält, 8 | hält, 40 | hält, 40 | hält, 40 |
| nur Armbrüste, ohne Superkraft | hält, 40 | hält, 40 | – | – |
| nur Katapulte, ohne Superkraft | hält, 40 | hält, 40 | – | – |
| nur Frost, ohne Superkraft | hält, 14 | hält, 25 | – | – |
| gemischt, ohne Superkraft | fällt in Nacht 5 | hält, 40 | – | – |

Zwei Partien derselben Taktik gleichen sich nicht ganz, weil es auf Sekunden ankommt: In Adorf hielt die gemischte Taktik einmal mit 8 und einmal mit 28 Leben, Magie
fiel einmal in Nacht 4 und einmal in Nacht 5.

**Was daraus folgt:**

- **Eine Turmart reicht.** Fünf Armbrüste oder Katapulte auf Stufe 3 halten alle vier Orte samt König, ohne ein verlorenes Leben. Niemand muss mischen.
- **Magie hält keinen der vier Orte,** obwohl sie am teuersten ist.
- **Mischen lohnt sich nicht:** In Adorf kostet die gemischte Taktik mehr Leben als Armbrüste oder Katapulte allein.
- **Die Superkraft entscheidet selten:** Armbrüste, Katapulte und Frost halten Adorf und Osterburg auch ohne sie.

**Grenzen:** Jede Partie beginnt frisch, wie der erste Ort einer Kampagne. Mit gehaltenen Orten werden die Untoten zäher, das ist hier nicht gespielt.
Die Taktiken klicken stur der Reihe nach und ersetzen keinen Menschen. Zwölf der sechzehn Orte und der Hordensturm sind noch nicht simuliert.

### S9 – erster Spielwert-Versuch: Magie

Die Ergebnisse oben gelten für die bisherigen Werte. Magie richtet sich gegen starke Gegner und soll einen gemischten Aufbau ergänzen, nicht die anderen Türme verdrängen. Der gemeinsame Manavorrat bleibt unverändert (100, Regeneration 7/s). Die Kosten der drei Stufen sinken von 160/130/180 auf 140/110/160 Gold, der Schaden steigt von 12/20/34 auf 15/27/45. Reichweite, Flächengröße und Schussabstände bleiben unverändert. Armbrust, Katapult und Frost bleiben zunächst unverändert, damit die Wirkung der Magie isoliert messbar ist.

Die beiden neuen Taktiken `gemischt-magie` und `gemischt-ohne-magie` unterscheiden sich ausschließlich im zweiten Turm (Magie statt Katapult). Sie verzichten auf Mauern, damit deren Kosten den Vergleich nicht verzerren. Mit `:ohne-kraft` kann die Rolle der Türme getrennt von Superkräften geprüft werden. `--wiederholungen` wiederholt jede Kombination mit einem eigenen Spielstand. Die CSV speichert die Wiederholungsnummer und eine Prüfsumme über Programm, `balance.json` und Simulationsskript; Ergebnisse anderer Werte werden nicht stillschweigend weiterverwendet. Bei geändertem Inhalt anderer Projektdateien ebenfalls eine neue CSV wählen.

```sh
FUHGL_BACKEND=surfaceless EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 \
  python3 tools/simulate_balance.py --orte adorf,syrau --taktiken magie:ohne-kraft,gemischt-magie:ohne-kraft,gemischt-ohne-magie:ohne-kraft --wiederholungen 2 --parallel 2 --ziel magie-neu.csv
```

Für einen Vergleich mit den bisherigen Werten dieselben Taktiken auf einer Projektkopie mit der vorherigen `balance.json` spielen (`--projekt PFAD`, `--spiel PFAD`, neues `--ziel`). Die Simulation unterscheidet den Tod Wilmas von einer verlorenen Basis; fehlende oder unvollständige Spielprotokolle gelten als technische Fehler und werden erneut versucht. Ein technischer Fehler führt zu Exitcode 1, nicht zu einem gezählten Verlust.

Der separate GitHub-Actions-Workflow `balance-vergleich.yml` startet bei Änderungen an den Spielwerten oder der Simulation je eine Adorf-Partie pro Taktik und Variante (Basis des PRs und neue Werte), alle sechs nebeneinander. Gleiche Werte ergeben dieselbe Partie. Die CSV-Dateien werden als Artefakte abgelegt; technische Fehler lassen den Lauf scheitern, das spielerische Ergebnis muss ausgewertet werden.

Die neuen Werte sind ein erster Versuch; die Abnahme von S9 setzt reale Partien aller Orte und Hordensturm voraus. Keine neue Technologie, keine fremden Bestandteile: reine Anpassung vorhandener Spielwerte und Tests.

**Neuer Wert:** in `balance.json` eintragen und in `balance.hpp` mit seinen Grenzen lesen.


### S7.1: Kritische Nahkampftreffer

Wilma hat bei gewöhnlichen Nahkampfschlägen eine Chance von 10 %, 150 % des aktuellen Schadens
(inklusive Ausrüstung und Kriegsruf) anzurichten. Das erhöht den rechnerischen mittleren
Nahkampfschaden um 5 % vor Rüstung und Übertrefferschaden; die angezeigten Grundwerte bleiben
unverändert. Magie, Türme, Gift und Feuer würfeln nicht mit. Die Engine kennzeichnet tatsächliche
kritische Schadensereignisse durch eine um 25 % größere Zahl und ein Ausrufezeichen, auch ohne
Farberkennung. Gleichzeitige Schäden können in derselben Zahl zusammengefasst werden.
Die unabhängige Zufallsfolge verwendet den schon für Beutefunde eingesetzten xorshift32 und
bleibt beim Speichern und Reisen erhalten (alte Spielstände starten mit Standard-Saat).
Die Testwelt `tests/klein` schaltet kritische Treffer aus, damit bestehende Smoke-Tests unverändert bleiben.

Der S9-CI-Vergleich mit dem Stand vor S7.1 ergänzt ausschließlich die damals fehlenden
Pflichtfelder mit neutralen Werten (Chance 0, Faktor 1, siehe `tools/prepare_balance_baseline.py`).
Vorhandene Werte werden nicht überschrieben; dadurch bleibt die alte Taktikmessung mit dem
aktuellen, streng prüfenden Spielbuild vergleichbar.


### S7.2: Kamerareaktionen

Ein sichtbarer kritischer Nahkampftreffer, Wilmas erlittene Treffer, Rundumschlag, Blitz und
der erste Puls von Donnerwetter können einen kurzen Bildversatz auslösen. Er dauert 180 ms,
mit mindestens 360 ms zwischen Impulsen. Die optischen Stärken sind in `growth.hpp` unter
`combatFeedback` definiert, ändern keinen Schaden, keine Abklingzeit und keine Zufallsfolge.
Dauerschaden und automatische Türme fordern keinen Impuls an. Die Engine verarbeitet nur
Schaden im Sichtfeld, bis höchstens 30 m vom Kamerafokus; mehrere Treffer addieren sich nicht.
**Einstellungen → Lesen und Sehen → Kamerareaktionen** schaltet die Darstellung unabhängig von Blitzen ab.
Die Einstellung wird gespeichert, beim Reisen und in Menüs klingt der Effekt nicht nach.
Die Weltprojektion der Schadenszahlen folgt dem Bildversatz; Klickstrahlen und Kameraführung bleiben stabil.
Die Sichtprüfung am Zielgerät steht aus.


### S7.3 Trefferpause

Kritische Nahkampftreffer halten Wilmas Kontaktpose und bei überlebenden Gegnern
die zuletzt gezeigte Pose für 65 ms. Rundumschlag (60 ms), Blitz (50 ms) und
der erste Puls von Gewitterschlag (65 ms) halten nur die getroffenen Gegnerposen.
Wiederkehrende Pulse und normale Treffer lösen keine Pause aus. Pro Figur
gilt eine Mindestzeit von 250 ms zwischen Pausen und die Engine begrenzt sie
auf 75 ms. Tod und Bewegung haben Vorrang; die Welt, Schadensregeln,
Abklingzeiten und Eingaben laufen weiter. Keine zusätzlichen Modelle, Effekte
oder Warteaufrufe. Unter Einstellungen → Lesen und Sehen kann die Trefferpause
unabhängig von Kamerareaktionen abgeschaltet werden. Die gefühlte Wirkung
im laufenden Spiel muss noch auf Zielhardware geprüft werden.
