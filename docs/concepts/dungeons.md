# Dungeons

> Status: **in Arbeit** (M5). Im Spiel sind die [Gruft unter Adorf](../handbuch/orte.md#gruft-unter-adorf) sowie [drei Dungeons am Weg](../handbuch/reise.md#kleine-dungeons-am-weg).

Unter dem Vogtland liegen Höhlen, Grüfte und Stollen. [Wilma](held.md) findet ihre Eingänge am Tag auf der Karte und geht hinein.

- **Gruft unter Adorf:** Die Uhr läuft oben weiter; zur Dämmerung ruft die Glocke Wilma hinaus.
- **Weg-Dungeons:** Die Uhr steht, bis Wilma den Dungeon verlässt.
- **Beute:** Wächter und Anführer bewachen Ressourcen und Ausrüstung. Weitere Einzelstücke und Teile der [Superwaffe](story.md#superwaffen) sind Teil des Kampagnenkonzepts.

| Dungeon | Art | Besonderheit |
| --- | --- | --- |
| Gruft unter Adorf ✅ | fiktiv | kurz, für den Einstieg: sieben Räume, zwei Sarkophage, Gruftherr |
| Raubritterkeller ✅ | fiktiv | Dungeon am Weg |
| Versunkene Kapelle ✅ | fiktiv | Dungeon am Weg |
| Alter Stollen ✅ | fiktiv | Dungeon am Weg |
| Drachenhöhle Syrau | echt, frei nachgebaut | Tropfsteine, Höhlenseen, Drache als Boss |
| Gewölbe unter der Osterburg | fiktiv | Kerker, untote Ritter |
| Verlassener Bergstollen | fiktiv | Eisen und Stein, Einsturz als Falle |
| Gruft unter Voigtsberg | fiktiv, reale Burg als Rahmen | Erinnerungsstück, untote Burgwächter |
| Versunkenes Pöhl (mögliche Fortsetzung) | fiktives Riss-Echo des realen Dorfes | Erinnerung aus 1354, Wasserpfade optional |
| Schneckenstein / Grube Tannenberg (mögliche Fortsetzung) | reale Landschaft, fiktiver Dungeon | Kristalle, seltene Beute, mehrere Ebenen |
| Burgstein-Kammer (mögliche Fortsetzung) | fiktiv, reale Kirchenruinen als Rahmen | Klangrätsel, Ahnenvision ohne Enthüllung |

Weitere echte und erfundene Orte können folgen. Die geplanten Dungeons sind freiwillig; Details zu Epochen und Quellen stehen in [Schauplätze](schauplaetze.md). Wasser- und Mehr-Ebenen-Mechaniken benötigen gesonderte Machbarkeitsprüfung.

![Die Gruft von oben und der Kampf mit dem Gruftherrn](../images/gruft.jpg)

*Spielszenen.*

## Düster, groß und unberechenbar

Entscheidung vom 27.12.2026: Dungeons sollen dunkel, verwinkelt und bevölkert sein.

| Schritt | Inhalt | Stand |
| --- | --- | --- |
| 1 | Licht nur von Fackeln und Wilmas Laterne (`gloom`, `Hero::lantern`), Räume anderthalbmal so lang und breit, mehr Wächter, starker Boss im letzten Raum | fertig |
| 2 | Spinnweben, Knochen, Schutt und Stützbalken (`decay`) | fertig |
| 3 | Schiefe Wände, krumme Böden und Decken (`crooked`), große Kapellen und Speisesäle (`grandRooms`), Waffenkammer, Bibliothek, Grabkammer, Kerker und Küche (`armories`, `libraries`, `crypts`, `prisons`, `kitchens`) | fertig |
| 3b | Tropfendes Wasser und eigene Klänge je Raum | offen |
| 4 | Mehrere Ebenen: Treppe hinab, jede tiefer gefährlicher, der Boss ganz unten | offen |
| 5 | Wanddurchbruch zu einer Höhle, zufällig in manchen Dungeons: Dahinter liegen Tropfsteine, ein Tiernest und Beute | offen |
| 6 | Bewohner: Ratten, Fledermäuse und Spinnen; fiese Zwerge, die Gold stehlen, Fallen legen und durch Löcher fliehen | offen |

## So entsteht ein Dungeon

1. Level mit `"kind": "dungeon"` anlegen, Vorbild ist `levels/gruft.json`. Räume, Möbel und Licht erzeugt die Engine aus dem Seed.
2. Platzierungen setzen: `kamera`, `treppe`, `ankunft` und `lair-1` bis `lair-3`.
3. Wie verfallen und wie groß: `gloom`, `decay`, `crooked`, `grandRooms` und die Anteile der Raumarten im Block `dungeon`
   ([alle Felder](https://github.com/FuhMhanShu/FuhGameEngine/blob/main/docs/concepts/levels.md#dungeon-welt-v2)). Ein anderer `seed` ergibt einen anderen Grundriss, danach die Platzierungen neu setzen.
4. Wächter und Beute stehen in [`balance.json`](balance.md) unter `crypt`.

`crypt.hpp` führt Wilma hinein und hinaus. `state.hpp` sammelt vorher den Zustand aller Systeme, `kept.hpp` gibt ihn im nächsten Level
zurück. Derselbe Zustand steht im Spielstand (F5, F9). Gespeichert wird nur am Tag: Dann ist keine Welle unterwegs, und ein geladener
Spielstand führt zur selben Nacht.

## Drachenhöhle Syrau

![Wilma kämpft in der Drachenhöhle gegen einen Drachen](../images/vision/konzept-drachenhoehle.jpg)

*Konzeptgrafik, keine Spielszene.*

Die Tropfsteinhöhle liegt bei Plauen. Sie wurde am 14. März 1928 bei Arbeiten im Steinbruch entdeckt, ist rund 550 m lang, etwa 15 m tief und hat
mehrere verbundene Höhlenseen. Der Name geht auf eine Sage zurück: Ein Drache soll in Syrau sein Unwesen getrieben haben.

**Spielbar** ab Level [Syrau](syrau.md). **Im Spiel** kennt sie im Mittelalter noch niemand, Wilma entdeckt sie zuerst. Grundriss, Eingang und Drache sind erfunden und werden so
gekennzeichnet.

Quellen: [Freizeitmonster](https://freizeitmonster.de/aktivitaeten/orte/drachenhoehle-syrau-186781),
[Geocaching](https://www.geocaching.com/geocache/GC28GG8_drachenhohle-syrau), [Komoot zur Sage](https://blog.komoot.nl/guide/3791175/caves-in-vogtlandkreis)

## Was die Engine braucht

| Vorhanden | Fehlt |
| --- | --- |
| Dungeons aus Räumen und Gängen, Naturhöhlen mit Hallen, Seen und Tropfsteinen | – |
| Levelwechsel und Spielstand samt Türmen, Mauern, Gold und Uhr (GE-01) | – |
