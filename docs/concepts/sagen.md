# Sagen: Technik und Quellen

> Status: **im Spiel**. Für Spieler: [Sagengestalten](../handbuch/sagen.md).

Starten: `build/fuh_tower_defense . --level schoeneck` (ebenso `schneckenstein`, `erlbach`).

## Quellen

| Ort | Sage | Quelle |
| --- | --- | --- |
| Schöneck | Das Holzweibchen im Schönecker Walde | J. A. E. Köhler, „Volksbrauch, Aberglauben, Sagen …“ (1867), nacherzählt bei [Sagenpfade](https://sagenpfa.de/sage.php?map=ja&stat=987) |
| Schneckenstein | Die Tränen der kleinen Nixen | [Vogtlandmuseum Plauen](https://www.vogtlandmuseum-plauen.de/vogtlandmuseum/vogtlaendische-sagen), Tafel am Felsenweg 4 |
| Erlbach | Der Hohe Stein | [Vogtlandmuseum Plauen](https://www.vogtlandmuseum-plauen.de/vogtlandmuseum/vogtlaendische-sagen) |

**Erfunden:** Aussehen und Kampf der Gestalten, alle Gespräche, dass der Riss sie weckt, und wie es ausgeht. Die Texte im Spiel sind eigene.

## Was echt ist und was nicht

- **Echt:** Gelände, Straßen und ältere Häuser aus [OpenStreetMap und offenen Höhendaten](../../CREDITS.md), Stand 28.12.2026.
- **Erfunden:** das geebnete Schlachtfeld mit Fahrweg, die drei Kreuze, das versunkene Schloss, die Siedlung am Schneckenstein.
- **Verschoben:** Topasfelsen und Hoher Stein stehen im Spiel neben dem Schlachtfeld, in Wirklichkeit ein Stück entfernt. Auf der Reisekarte liegt der
  Schneckenstein etwas zu weit nördlich, damit sich die Namen nicht überdecken.

## Technik

- **Anführer:** `isLeader()` in `enemies.hpp`: König, Wilder Jäger, Riese, Fürst. `helper`, `helpers`, `ragePace`, `rageStrength` in `balance.json` gelten für jeden.
  `Waves::leader` sagt, wer gerade da ist. Höchstens einer je Nacht, er kommt zuletzt.
- **Eigene Nächte:** `placeNights` in `balance.json`.
- **Modelle:** `sagen.hpp`. Der Jäger hat ein eigenes Skelett mit 19 Gelenken für Pferd und Reiter, Riese und Fürst nehmen das der Zombies.
- **Riese:** wirft wie das Zombie-Katapult über `SpawnRequest::ranged` mit `rounds`. Getroffen wird er bis 4 m Höhe, mehr erlaubt `npc.agent` nicht.
- **Fürst:** `aura` wie beim Kapellmeister.
- **Klänge:** `<id>.comes`, `<id>.rage`, `voice.<id>`, `death.<id>` in `audio.json`.
- **Level:** `tools/make_orte.py`, Eintrag in `PLACES`. `wahrzeichen` stellt Kulissen ans Schlachtfeld.
- **Gespräche:** `assets/geschichte.json`, auch am Tag vor der letzten Nacht (`last-day` mit `place`).

## Neue Sage

1. Ort in `PLACES`, `assets/reise.json`, `assets/laden.json`, `CREDITS.md` und unter `modes` in `game.json`.
2. Anführer: `EnemyType`, Werte, Prefab, drei Modelle, Klänge.
3. Nächte in `placeNights`, Gespräche, Porträt in `storyart.hpp`.
4. `tools/handbuch_zahlen.py`, `tools/make_images.py`, `tools/make_loading_pictures.py` ausführen.

## Ideen

Der versteinerte Mönch „Schwarzer Stein“ bei Grünbach (passt zum Moosmann), der Reichenbacher Drache, die Kräuterfrau von Zwota, die Nixensteine an der Elster.
