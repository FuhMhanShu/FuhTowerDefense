# Klänge und Musik

Alles, was im Spiel passiert, ist zu hören. Das Spiel liefert Dateien und Zuordnung, die Engine spielt ab
([Klänge und Musik der Engine](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/audio.md)).

| Wo | Was |
| --- | --- |
| `audio.json` | welcher Klang bei welchem Ereignis, Lautstärke, Reichweite, Mischung |
| `assets/audio/` | 633 Geräusche und zehn Musikstücke, OGG |
| `audio.hpp` | meldet, was nur das Spiel weiß: Kiste, Tor, Stufe, Horn, Musikwechsel, Umgebung, Schritte, Hiebe |
| `tools/make_recorded_audio.py`, `tools/audio/` | baut alle Dateien aus freien Aufnahmen |
| [Audiokatalog](../audio-katalog.md) | jeder Klang mit Ereignis, Länge, Varianten und Quellen |
| [Abnahme](../audio-abnahme.md) | was geprüft ist und was noch ein Mensch hören muss |

## Stil

Die Welt klingt glaubwürdig und etwas überzeichnet, wie sie aussieht. Vier Regeln:

1. **Erst das Material, dann der Effekt.** Jeder Klang besteht aus Aufnahmen: Mechanik, Anschlag, Körper, Ausklang. Magie entsteht aus Glas, Klangschalen, Becken und Luft, nie aus Oszillatoren.
2. **Größe durch Schichten.** Ein stärkerer Turm bekommt mehr Holz, Masse und Luft, keine andere Sprache.
3. **Varianten sind andere Darbietungen,** nicht dieselbe Aufnahme in anderer Tonhöhe.
4. **Platz lassen.** Nicht alles ist laut. Was Wilma und Warnungen betrifft, liegt vorn.

| Zeichen | Klang | Wo |
| --- | --- | --- |
| Vogtshorn (Bindung, Bedrohung) | Quinte d-a, Naturhorn, darunter ein grollender Holzton | `horn`, `jagdhorn`, `koenig-kommt`; in `daemmerung`, `nacht`, `koenig`, `finale` |
| Glocke (Hoffnung, Lösung) | Aufnahme einer alten Kirchenglocke, d | `glocke-gross`, `glockenteil`, `ort-gehalten`, `morgen`; Röhrenglocke in `thema`, `finale`, `sieg` |
| Wilma | Motiv d f g a, Flöte und Laute | `thema`; umgeformt in allen Stücken |
| Ahnen | ferne Stimmen, Psalter, Orgelpositiv | `riss-auf`, `fern-ahnen`, `thema` |
| Zeitriss | Stein unter Spannung, Bruch, einstürzende Luft | `riss-auf` |

## Musik

Eigene Kompositionen, Ton für Ton mit aufgenommenen Instrumenten gespielt (`tools/audio/musik.py`): Laute (Konzertgitarre), Barockflöten, Fiedel (Violine), Psalter, Harfe,
Streicher, Horn, Posaune, Tuba, Rahmentrommel, Rührtrommel, große Trommel, Glocken. Jeder Ton wechselt Aufnahme und Anschlag.

| Stück | Wann | Charakter |
| --- | --- | --- |
| `thema` | Startbildschirm | Laute und Flöte, dann Horn, zuletzt alle |
| `tag` | Tag | Dreivierteltakt, Laute, Flöten, Harfe, Rahmentrommel |
| `daemmerung` | Dämmerung | Bordun, Herzschlag, Streicher, das Horn von fern |
| `nacht` | Nacht | treibende Celli, Kriegstrommeln, Horn |
| `totentanz` | Nacht in Markneukirchen (`music` in `assets/reise.json`) | schräger Dreher in d-Moll, zwei Geigen, Tuba, Rührtrommel |
| `finale` | Nacht in Plauen | Horn und Glocke im Wechsel, am Ende Dur |
| `koenig` | solange ein Boss lebt | schneller, Blech und Orgel |
| `gruft` | unter Tage | Psalter, Gläser, Glocken, viel Raum |
| `sieg`, `niederlage` | Ende | hell in Dur; Solovioline und Harfe |

## Klänge

Schüsse, Einschläge, Schläge, Verletzte und Besiegte erkennt die Engine an den Modellnamen, etwa `shot.frost-shot` oder `struck.palisade`.
Für einen neuen Gegner reicht oft nichts: `death.hexe` fällt auf `death` zurück. Einen eigenen Klang bekommt er mit einem Eintrag in `audio.json`.

`audio.hpp` meldet zusätzlich:

| Name | Wann |
| --- | --- |
| `step.earth`, `step.wet`, `step.stone` | Wilmas Schritte: draußen, bei Regen, unter Tage |
| `swing.<Waffe>` | Hieb mit `sword`, `axe`, `dagger`, `hammer`, `staff` |
| `skill.bladestorm`, `skill.thunder`, `skill.fades` | Auftakt und Ende von Fähigkeiten, die eine Weile wirken |
| `ambience.<Art>-<Ort>` | alle 11 s ein Stück von 14 s; Art: `day`, `dusk`, `night`, `rain`, `fog`, `cave` |
| `detail.<Art>-<Ort>` | alle 9 bis 26 s etwas Einzelnes ringsum: Schmied, Henne, Krähe, Knarren, Geröll |

`hero.step` und `hero.strike` der Engine sind dafür absichtlich stumm. Kennt `audio.json` einen Ort nicht, gilt die Art allein: Ein neuer Ort klingt sofort richtig.

Regen, Donner, Vögel und Grillen erzeugt auch die Engine selbst, Donner passend zum Blitz. Der Bus `ambient` ist deshalb leiser als früher, die Aufnahmen liegen darüber.

## Belagerungsgeräte

Die [neuen Modellbausteine](modelle.md#belagerungsgeräte) haben eigene, räumliche
Ereignisse mit mehreren vorhandenen Aufnahmevarianten. Die Namen können später
für eine Laufzeitanbindung verwendet werden; zurzeit werden sie nicht ausgelöst.
Die Baustufen teilen sich die Ereignisse. Es werden keine neuen Tondateien
eingeführt und keine vorhandenen Aufnahmen verändert.

| Gerät | Ereignisse | Vorhandene Klangfamilien |
| --- | --- | --- |
| Blide | `belagerung.blide.wurf`, `belagerung.blide.treffer` | `katapult-schuss`, `katapult-treffer` |
| Rammbock | `belagerung.rammbock.stoss`, `belagerung.rammbock.knarren` | `ramme`, `fern-knarren` |
| Sturmleiter | `belagerung.sturmleiter.aufstellen`, `belagerung.sturmleiter.aufschlag` | `holz-gebaut`, `holz-schlag` |
| Schutzwand | `belagerung.schutzwand.schieben`, `belagerung.schutzwand.treffer` | `fern-knarren`, `holz-schlag` |

Pegel, Reichweite und Varianten stehen in `audio.json`. Die Herkunft jedes
Clips ist weiterhin im [Audiokatalog](../audio-katalog.md) und in
`tools/audio/herkunft.json` dokumentiert. Die Hörabnahme im Spiel ist noch offen.

## Mischung

- **Pegel:** Jede Klangfamilie ist so laut wie ihr Vorgänger (`tools/audio/pegel.json`), Spitzen im Master höchstens -1,5 dBTP.
- **Viele Gegner:** Die Engine spielt höchstens 48 Klänge, der leiseste weicht. `cooldown` begrenzt Häufiges, `every` die Stimmen.
- **Nähe:** Bis `near` voll, ab `far` still. Als Wilma hört man, was sie hört, beim Bauen das, worauf die Kamera schaut.
- **Speicher:** Geräusche liegen entpackt mit 16 Bit je Wert im Arbeitsspeicher, zusammen rund 120 MB. Dumpfe Klänge haben deshalb eine kleinere Abtastrate. Musik wird gestreamt.

## Ändern

```sh
tools/audio/hole_quellen.sh                     # einmal: Aufnahmen holen, rund 2,5 GB neben das Repo
python3 tools/make_recorded_audio.py            # alles neu, rund sechs Minuten; braucht numpy, scipy, numba, ffmpeg
python3 tools/make_recorded_audio.py schwert    # nur diese Familie; Musik: musik/thema
python3 tests/check_audio.py                    # Technik prüfen
```

- **Leiser oder lauter:** `gain` in `audio.json`, ganze Gruppen unter `buses`.
- **Anderer Klang:** Rezept in `tools/audio/aufnahmen.py`, jede Schicht ist eine Zeile `S(Aufnahme, Zeitpunkt, Stärke)`.
- **Eigene Aufnahme:** Ordner in `tools/audio/quellen.py` eintragen, im Rezept nennen, Lizenz in [CREDITS.md](../../CREDITS.md).
- **Anhören ohne Spielen:** `build/fuh_tower_defense . --quality standard --pick key:n --ticks 6500 --audio nacht.wav`
- **Früherer berechneter Klangsatz:** `tools/make_audio.py`; er überschreibt Aufnahmen nur mit `--ueberschreiben`.

## Grenzen

- Kein gesprochener Text: Dafür braucht es Sprecher.
- Kein Chor: Freie Aufnahmen eines Chors fehlten, künstliche Stimmen sind ausgeschlossen. Seine Linien spielen Bratschen, Orgel und Psalter.
- Laute, Fiedel und Naturhorn sind durch Konzertgitarre, Violine und Waldhorn vertreten, eine Drehleier fehlt.
- Schritte unterscheiden draußen, Regen und Stein, noch nicht Holz, Gras und Kies.
- Regen und Donner der Engine sind weiter berechnet, ebenso die Tonspur des Spielintros.
