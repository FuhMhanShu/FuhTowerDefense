# Dungeons

> Status: **in Arbeit** (M5). Im Spiel ist die [Gruft unter Adorf](../handbuch/orte.md#gruft-unter-adorf).

Unter dem Vogtland liegen Höhlen, Grüfte und Stollen. Der [Held](held.md) findet ihre Eingänge am Tag auf der Karte und geht hinein.

- **Die Uhr läuft oben weiter.** Tiefer gibt es bessere Beute, aber zur Dämmerung sollte er zurück sein.
- **Am Ende** wartet ein Boss mit einem Einzelstück: Ausrüstung oder ein Teil der [Superwaffe](story.md#superwaffen).

| Dungeon | Art | Besonderheit |
| --- | --- | --- |
| Gruft unter Adorf ✅ | fiktiv | kurz, für den Einstieg: sieben Räume, zwei Sarkophage, Gruftherr |
| Drachenhöhle Syrau | echt, frei nachgebaut | Tropfsteine, Höhlenseen, Drache als Boss |
| Gewölbe unter der Osterburg | fiktiv | Kerker, untote Ritter |
| Verlassener Bergstollen | fiktiv | Eisen und Stein, Einsturz als Falle |

Weitere echte und erfundene Orte können folgen.

![Die Gruft von oben und der Kampf mit dem Gruftherrn](../images/gruft.jpg)

*Spielszenen.*

## So entsteht ein Dungeon

1. Level mit `"kind": "dungeon"` anlegen, Vorbild ist `levels/gruft.json`. Räume, Möbel und Licht erzeugt die Engine aus dem Seed.
2. Platzierungen setzen: `kamera`, `treppe`, `ankunft` und `lair-1` bis `lair-3`.
3. Wächter und Beute stehen in [`balance.json`](balance.md) unter `crypt`.

`crypt.hpp` führt den Helden hinein und hinaus. `state.hpp` sammelt vorher den Zustand aller Systeme, `kept.hpp` gibt ihn im nächsten Level
zurück. Derselbe Zustand steht im Spielstand (F5, F9). Gespeichert wird nur am Tag: Dann ist keine Welle unterwegs, und ein geladener
Spielstand führt zur selben Nacht.

## Drachenhöhle Syrau

![Der Held kämpft in der Drachenhöhle gegen einen Drachen](../images/vision/konzept-drachenhoehle.jpg)

*Konzeptgrafik, keine Spielszene.*

Die Tropfsteinhöhle liegt bei Plauen. Sie wurde am 14. März 1928 bei Arbeiten im Steinbruch entdeckt, ist rund 550 m lang, etwa 15 m tief und hat
mehrere verbundene Höhlenseen. Der Name geht auf eine Sage zurück: Ein Drache soll in Syrau sein Unwesen getrieben haben.

**Im Spiel** kennt sie im Mittelalter noch niemand, der Held entdeckt sie zuerst. Grundriss, Eingang und Drache sind erfunden und werden so
gekennzeichnet.

Quellen: [Freizeitmonster](https://freizeitmonster.de/aktivitaeten/orte/drachenhoehle-syrau-186781),
[Geocaching](https://www.geocaching.com/geocache/GC28GG8_drachenhohle-syrau), [Komoot zur Sage](https://blog.komoot.nl/guide/3791175/caves-in-vogtlandkreis)

## Was die Engine braucht

| Vorhanden | Fehlt |
| --- | --- |
| Dungeons aus Räumen und Gängen | natürliche Höhlenwände, Tropfsteine, Höhlenseen |
| Levelwechsel und Spielstand samt Türmen, Mauern, Gold und Uhr (GE-01) | – |
