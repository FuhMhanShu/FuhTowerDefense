# Audiokatalog

Erzeugt von `tools/make_recorded_audio.py --katalog`, nicht von Hand ändern. Wie alles zusammenhängt: [Klänge und Musik](concepts/audio.md).

**Für alle Klänge gilt:** Herkunft: Aufnahmen aus den [Quellen](#quellen) unten, geschichtet und bearbeitet mit den Rezepten in `tools/audio/aufnahmen.py`, Musik mit `tools/audio/musik.py`. Lizenz aller Aufnahmen: CC0 1.0. Welche Aufnahme in welcher Datei steckt: `tools/audio/herkunft.json`. Master: WAV, 48 kHz, 24 Bit; Spiel: OGG Vorbis.

**Prüfstand:** Technik (Format, Spitzen, Stille, Schleifen, Unterschied der Varianten): automatisch, `tests/check_audio.py`. Eingebunden: alle, `tests/check_project.py` und `tests/audio_test.cpp`. **Hörprüfung:** Geräusche in der Hörprobe abgenommen (Projektinhaber, 28.12.2026, je bis zu drei Varianten), außer `muehlrad`, `auftrag-neu`, `auftrag-erledigt` und `pferd`. Musik und das Hören im laufenden Spiel stehen aus: [Abnahme](audio-abnahme.md).

## Musik

| Datei | Länge | Technik | Wann |
| --- | --- | --- | --- |
| `musik/thema.ogg` | 1:15 | Schleife, Stereo, 44.1 kHz, 1289 KB | Startbildschirm |
| `musik/tag.ogg` | 1:42 | Schleife, Stereo, 44.1 kHz, 1767 KB | Tag |
| `musik/daemmerung.ogg` | 0:58 | Schleife, Stereo, 44.1 kHz, 913 KB | Dämmerung |
| `musik/totentanz.ogg` | 1:25 | Schleife, Stereo, 44.1 kHz, 1551 KB | Nacht in Markneukirchen |
| `musik/nacht.ogg` | 1:36 | Schleife, Stereo, 44.1 kHz, 1539 KB | Nacht |
| `musik/koenig.ogg` | 1:12 | Schleife, Stereo, 44.1 kHz, 1160 KB | solange ein Boss lebt |
| `musik/gruft.ogg` | 1:20 | Schleife, Stereo, 44.1 kHz, 1273 KB | unter Tage |
| `musik/sieg.ogg` | 0:27 | Schleife, Stereo, 44.1 kHz, 488 KB | gewonnen |
| `musik/niederlage.ogg` | 1:06 | Schleife, Stereo, 44.1 kHz, 1038 KB | verloren |
| `musik/finale.ogg` | 1:28 | Schleife, Stereo, 44.1 kHz, 1444 KB | Nacht in Plauen |

## Geräusche

| Klang (Dateien) | Varianten | Beschreibung | Länge | Technik | Ereignisse | Quellen |
| --- | --- | --- | --- | --- | --- | --- |
| `armbrust-schuss` | 8 | Abzug aus Holz, Sehne schnellt, Bogen federt, Bolzen zieht ab | 0.6 bis 0.8 s | Mono, 44.1 kHz | `shot.archer-shot` | bolzen, bruch, kenneyrpg, saege, schwung, wm |
| `scharfschuss` | 5 | Große Standarmbrust: schwerere Mechanik, tiefere Sehne, langer Bolzenzug | 0.8 bis 0.9 s | Mono, 44.1 kHz | `shot.sniper-shot` | bolzen, kenney, kenneyrpg, rpg, saege, schwung, wm |
| `armbrust-treffer` | 8 | Bolzen schlägt in Leib und Leder | 0.4 bis 0.6 s | Mono, 44.1 kHz | `hit.archer-hit` | bolzen, kenney, nass, thwack |
| `katapult-schuss` | 6 | Seil spannt, Wurfarm schlägt an den Querbalken, Rahmen schwankt nach | 1.3 bis 1.9 s | Mono, 32/44.1 kHz | `belagerung.blide.wurf`, `shot.catapult-shot` | bolzen, kenney, kenneyrpg, rpg, schwung, wm |
| `katapult-feuer` | 4 | Wie das Katapult, dazu faucht die brennende Kugel davon | 1.6 bis 2.0 s | Mono, 32/44.1 kHz | `shot.fire-shot` | bolzen, kenney, kenneyrpg, rpg, schwung, wm |
| `katapult-treffer` | 6 | Fels schlägt ein: Druck im Boden, Bruch, Splitter prasseln nach | 1.1 bis 1.6 s | Mono, 32 kHz | `belagerung.blide.treffer`, `hit.catapult-hit` | bang, bruch, kenney, mud, rpg, sfx2 |
| `stein-treffer` | 5 | Geworfener Stein trifft | 0.7 bis 0.9 s | Mono, 32/44.1 kHz | `hit.stone-hit` | bruch, kenney, rpg, sfx2 |
| `frost-schuss` | 6 | Eis bricht vom Turm, kalte Luft zieht mit | 0.7 s | Mono, 44.1 kHz | `shot.frost-shot` | bruch, kenney, schwung, sfx2 |
| `frost-treffer` | 6 | Eis splittert auf Körper und Boden | 0.5 bis 1.0 s | Mono, 44.1 kHz | `hit.frost-hit` | bruch, kenney, mud, rpg, sfx2 |
| `magie-schuss` | 6 | Angestrichenes Glas und Klangschale spannen sich, dann reißt Luft | 1.2 bis 1.3 s | Mono, 44.1 kHz | `shot.magic-shot` | kenney, schwung, vcsl |
| `magie-treffer` | 6 | Gebundene Kraft entlädt sich: dumpfer Schlag, Glas und Metall schwingen aus | 1.2 bis 1.6 s | Mono, 32/44.1 kHz | `hit.magic-hit` | bruch, kenney, vcsl |
| `turm-gebaut` | 3 | Zimmerleute: Hammerschläge, Balken rastet ein, Stein setzt sich | 1.7 bis 1.9 s | Mono, 32 kHz | `built.tower` | bruch, kenney, kenneyrpg, rpg, sfx2, wm |
| `holz-gebaut` | 5 | Pfähle und Latten werden festgeschlagen | 0.9 bis 1.5 s | Mono, 32 kHz | `belagerung.sturmleiter.aufstellen`, `build.fence`, `build.palisade`, `build.gate` | bruch, kenney, kenneyrpg, sfx2, wm |
| `stein-gebaut` | 5 | Quader wird geschoben, setzt auf, Mörtelkelle | 1.4 bis 1.6 s | Mono, 32 kHz | `build.stone-wall` | kenney, owl, rpg, schleif, sfx2, wm |
| `graben-gebaut` | 4 | Spaten in Erde, Erdreich fällt | 1.6 bis 1.9 s | Mono, 32 kHz | `build.oil-ditch`, `build.ditch` | kenney, messer, mud, rpg, sfx2 |
| `eisen-gebaut` | 3 | Eisentor wird eingehängt, Kette und Riegel | 1.5 bis 1.6 s | Mono, 44.1 kHz | `build.iron-gate` | kenney, rpg, vcsl, wm |
| `holz-schlag` | 8 | Hiebe gegen Holz, das federt und splittert | 0.4 bis 1.0 s | Mono, 32 kHz | `belagerung.sturmleiter.aufschlag`, `belagerung.schutzwand.treffer`, `struck` | bruch, kenney, kenneyrpg, wm |
| `stein-schlag` | 8 | Hiebe gegen Mauerwerk, Sand rieselt | 0.7 bis 0.9 s | Mono, 32 kHz | `struck.tower`, `struck.stone-wall` | bruch, kenney, rpg, sfx2 |
| `eisen-schlag` | 7 | Hiebe gegen Eisen, das nachklingt und klappert | 0.9 bis 1.2 s | Mono, 32/44.1 kHz | `struck.iron-gate` | kenney, rpg, vcsl, wm |
| `holz-bruch` | 4 | Balken brechen, Bretter fallen | 1.4 bis 1.6 s | Mono, 32 kHz | `broken`, `death.ram`, `death.siege` | bruch, kenney, kenneyrpg, wm |
| `stein-bruch` | 4 | Mauer stürzt ein: Riss, Masse, langes Geröll | 2.4 bis 2.7 s | Mono, 32 kHz | `broken.tower`, `broken.stone-wall` | bang, bruch, kenney, rpg, sfx2 |
| `eisen-bruch` | 3 | Eisentor reißt aus den Angeln | 2.0 bis 2.3 s | Mono, 32 kHz | `broken.iron-gate` | bruch, kenney, rpg, schleif, vcsl, wm |
| `tor-auf` | 3 | Riegel, schwere Angeln, Torflügel schlägt an | 2.0 bis 3.5 s | Mono, 24/32 kHz | `gate.open` | kenney, kenneyrpg, rpg, sfx, wm |
| `tor-zu` | 3 | Torflügel schwingt zu, schlägt, Balken fällt in die Lager | 1.6 s | Mono, 32 kHz | `gate.close` | kenney, kenneyrpg, rpg, sfx, wm |
| `falle-gespannt` | 4 | Sperrklinke rastet Zahn um Zahn, Seil spannt, Bolzen fällt | 1.2 s | Mono, 32 kHz | `build.trap` | kenneyrpg, rpg, vcsl, wm |
| `fass-knall` | 4 | Ölfass platzt: Druck, Dauben fliegen, Flamme rollt aus | 2.4 bis 3.0 s | Mono, 32 kHz | `hit.barrel-blast` | bang, bruch, rpg, sfx2, wm |
| `rollstein` | 1 | Schwerer Fels rollt unregelmäßig, Steinchen springen weg | 4.8 s | Schleife, Mono, 24 kHz | `roll.boulder-stone` | kenney, loops, rpg, sfx2 |
| `balken-kreist` | 1 | Balken kreist am Seil: Luft wird verdrängt, das Lager knarrt | 3.5 s | Schleife, Mono, 24 kHz | `roll.beam-log`, `voice.siege` | kenneyrpg, schwung, wm |
| `feuer-zuendet` | 4 | Öl fängt Feuer: Luft wird angesaugt, Flamme schießt hoch, knistert | 2.5 s | Mono, 44.1 kHz | `hit.fire-hit`, `fire.light` | bang, natur, rpg, terra |
| `feuer-brennt` | 6 | Offenes Feuer: Flackern und Harzknacken | 2.3 bis 3.0 s | Mono, 44.1 kHz | `fire.burn` | fackel, natur, rpg, terra |
| `zombie-stoehnen` | 6 | Zwei Sprecher stöhnen, tief und gebrochen | 1.4 bis 4.3 s | Mono, 32/44.1 kHz | `voice` | kenneyrpg, moans, stoehnen |
| `zombie-murmeln` | 10 | Gemurmel, Röcheln und Brummen, von vier Kehlen | 0.7 bis 3.0 s | Mono, 24/32/44.1 kHz | `voice` | bestie, ghoul, moans |
| `zombie-atem` | 6 | Kriecher: gieriges, feuchtes Atmen dicht am Boden | 2.2 bis 2.7 s | Mono, 24 kHz | `voice.crawler` | ghoul, kenneyrpg, mud |
| `seuche-stimme` | 5 | Seuchenträger: würgt, blubbert | 1.6 bis 3.3 s | Mono, 24 kHz | `voice.plague` | ghoul, nass |
| `laeufer-fauchen` | 6 | Läufer: kurz, gehetzt, heiser | 0.9 bis 1.1 s | Mono, 24/32 kHz | `voice.runner`, `shot.siege-zombie` | fauchen |
| `fackeltraeger` | 4 | Fackelträger: fauchender Ruf, die Fackel flattert | 1.5 bis 2.0 s | Mono, 32 kHz | `voice.torchbearer` | fackel, fauchen, rpg |
| `totengraeber` | 4 | Totengräber: brummt vor sich hin, Spaten klirrt | 1.3 bis 2.0 s | Mono, 24/32 kHz | `voice.digger` | bestie, kenney, mud |
| `koloss-knurren` | 5 | Koloss: große Brust, langes Grollen | 1.4 bis 2.8 s | Mono, 24/32 kHz | `voice.tank`, `siege.comes` | kenney, troll |
| `ramme-ruf` | 4 | Rammbock-Träger ziehen an, der Balken ächzt | 1.3 bis 1.7 s | Mono, 32 kHz | `voice.ram`, `voice.siege`, `siege.comes` | kenneyrpg, rpg, troll, wm |
| `ritter-knurren` | 5 | Untoter Ritter: hohles Stöhnen im Helm, Platten reiben | 1.8 bis 2.5 s | Mono, 32 kHz | `voice.knight` | kenney, moans, rpg, stoehnen |
| `hund-knurren` | 6 | Untoter Hund: echtes Knurren und Schnappen, tiefer gelegt | 1.7 bis 1.9 s | Mono, 32 kHz | `voice.hound` | wut |
| `hund-tod` | 3 | Hund: kurzes Aufbellen, Fall | 0.9 s | Mono, 32 kHz | `death.hound` | kenney, kenneyrpg, wut |
| `koenig-bruellen` | 4 | Untotenkönig: befehlende Stimme, darunter das Vogtshorn | 2.6 bis 3.6 s | Mono, 24 kHz | `voice.king`, `king.rage` | bestie, rpg, troll, vsco |
| `fuerst-bruellen` | 3 | Verfluchter Fürst: hohle, vornehme Klage | 4.1 bis 4.2 s | Mono, 32 kHz | `voice.prince`, `prince.rage` | chant, fauchen, kenney |
| `gruftherr` | 3 | Gruftherr: Stöhnen aus Stein | 3.3 bis 3.5 s | Mono, 24 kHz | `voice.crypt-lord` | fauchen, rpg, schleif |
| `jaeger-ruf` | 3 | Wilder Jäger: Hetzruf, die Meute antwortet | 3.7 bis 3.9 s | Mono, 32 kHz | `voice.hunter`, `hunter.rage` | fauchen, vsco, wut |
| `drache` | 4 | Drache: Grollen aus der Tiefe, Atem, Glut | 3.5 bis 3.6 s | Mono, 24 kHz | `voice.dragon` | bestie, fauchen, rpg, troll |
| `zombie-verletzt` | 8 | Treffer und unterdrückter Laut | 0.5 bis 0.6 s | Mono, 32/44.1 kHz | `hurt` | kenney, nass, zyell |
| `ritter-verletzt` | 6 | Treffer auf Harnisch | 0.6 bis 0.8 s | Mono, 44.1 kHz | `hurt.knight` | bolzen, kenney, rpg |
| `zombie-tod` | 10 | Letzter Laut, der Körper sackt zusammen | 1.0 bis 1.4 s | Mono, 24/32/44.1 kHz | `death` | fauchen, kenney, kenneyrpg, moans, tod, zyell |
| `ritter-tod` | 4 | Ritter fällt, Rüstung schlägt auf | 1.7 bis 1.9 s | Mono, 32 kHz | `death.knight` | bruch, kenney, kenneyrpg, rpg, stoehnen, tod |
| `koloss-tod` | 4 | Koloss: letztes Brüllen, schwerer Sturz | 2.4 bis 3.1 s | Mono, 24/32 kHz | `death.maestro`, `death.ram`, `death.tank`, `death.siege` | bang, kenney, kenneyrpg, rpg, troll |
| `boss-tod` | 4 | Boss fällt: Brüllen bricht ab, Boden bebt, Metall schlägt auf | 4.3 s | Mono, 24/32 kHz | `death.king`, `death.hunter`, `death.giant`, `death.prince`, `death.crypt-lord` | bang, bestie, bruch, kenney, kenneyrpg, troll, vcsl |
| `drache-tod` | 2 | Drache stürzt in seinen Hort | 4.0 bis 4.1 s | Mono, 44.1 kHz | `death.dragon` | bang, bestie, bruch, muenze, rpg, troll |
| `seuche-platzt` | 4 | Seuchenträger platzt: nass, weich, tropft nach | 1.2 bis 1.4 s | Mono, 32 kHz | `hit.plague-hit` | kenney, mud, nass, tier |
| `hieb` | 6 | Untote schlagen zu | 0.6 bis 0.8 s | Mono, 32 kHz | `strike` | kenney, kenneyrpg, schwung |
| `klaue` | 6 | Klauen reißen an Leder und Stoff | 0.5 bis 0.8 s | Mono, 44.1 kHz | `hit.hero-hurt` | kenney, kenneyrpg, schwung |
| `ramme` | 5 | Rammkopf aus Eisen auf Holz, Kette schlägt nach | 1.3 bis 1.9 s | Mono, 32/44.1 kHz | `belagerung.rammbock.stoss`, `strike.ram` | bang, bruch, kenney, kenneyrpg, rpg, wm |
| `schaufel` | 4 | Spaten sticht zu, Grab bricht auf | 1.0 bis 1.5 s | Mono, 32 kHz | `hit.erd-auf` | bruch, kenney, messer, mud, rpg |
| `geiger` | 6 | Untoter Geiger: gespielte Violine, Bogen kratzt, Töne liegen knapp daneben | 2.3 bis 2.8 s | Mono, 32 kHz | `voice.fiddler` | vsco |
| `trommler` | 5 | Untoter Trommler: Rührtrommel mit Seilspannung, im Dreiertakt | 3.9 bis 4.8 s | Mono, 24 kHz | `voice.drummer` | vcsl |
| `tubist` | 5 | Untoter Tubist: gespielte Tuba mit Anstoß und Atem | 2.8 bis 2.9 s | Mono, 24 kHz | `voice.tubist` | vsco |
| `kapellmeister` | 3 | Kapellmeister: Tusch der ganzen Kapelle, der Schluss kippt | 3.5 bis 3.5 s | Mono, 24/32 kHz | `voice.maestro` | vcsl, vsco |
| `schall-stoss` | 4 | Tuba bläst einen Druckstoß | 0.7 s | Mono, 24/32 kHz | `shot.sound-shot` | kenney, schwung, vcsl, vsco |
| `schall-treffer` | 4 | Schalldruck lässt Blech und Boden beben | 0.8 s | Mono, 24/32 kHz | `hit.sound-hit` | kenney, rpg, vcsl, wm |
| `schritt` | 12 | Lederstiefel auf Erde und Gras, Umhang streift | 0.4 bis 0.7 s | Mono, 44.1 kHz | `step` | kenney, kenneyrpg, owl |
| `schritt-stein` | 12 | Lederstiefel auf Steinboden, Steinchen knirschen | 0.6 bis 0.7 s | Mono, 32/44.1 kHz | `step.stone` | kenney, kenneyrpg, rpg, sfx2 |
| `schritt-nass` | 10 | Lederstiefel auf nassem Boden | 0.4 bis 0.6 s | Mono, 44.1 kHz | `step.wet` | kenney, kenneyrpg, mud, sfx2 |
| `schwert` | 10 | Klinge zieht durch und trifft; manchmal hört man Wilma die Kraft an | 0.5 bis 0.7 s | Mono, 44.1 kHz | `swing` | kenney, kenneyrpg, rpg, schwung, wilma |
| `axt` | 8 | Streitaxt: breites Blatt zieht Luft, schlägt schwer ein | 0.6 bis 0.8 s | Mono, 32/44.1 kHz | `swing.axe` | kenney, kenneyrpg, schwung, wilma |
| `dolch` | 8 | Dolch: kurzer, heller Stich | 0.4 bis 0.6 s | Mono, 44.1 kHz | `swing.dagger` | kenney, messer, rpg, schwung, wilma |
| `hammer` | 8 | Kriegshammer: Masse kommt in Schwung, dumpfer Aufschlag, Eisen klingt nach | 0.8 bis 0.9 s | Mono, 32/44.1 kHz | `swing.hammer` | kenney, schwung, vcsl, wilma |
| `stab` | 6 | Runenstab: Holz trifft, die Rune summt kurz | 1.1 s | Mono, 44.1 kHz | `swing.staff` | kenney, schwung, vcsl, wilma, wm |
| `klingensturm` | 2 | Klingensturm: vier Sekunden kreisende Klinge, Umhang schlägt, am Ende federt sie aus | 4.4 s | Mono, 44.1 kHz | `skill.bladestorm` | kenneyrpg, messer, rpg, schwung, wilma |
| `gewitter-zieht-auf` | 2 | Donnerwetter: Böen, Donner grollt heran, die Luft lädt sich auf | 4.8 s | Mono, 32/44.1 kHz | `skill.thunder` | natur, sfx2, terra, vcsl |
| `kraft-endet` | 2 | Eine Fähigkeit klingt ab: zwei leise fallende Harfentöne | 2.3 bis 2.7 s | Mono, 32 kHz | `skill.fades` | schwung, vcsl |
| `wilma-verletzt` | 6 | Wilma wird getroffen: kurzer, echter Schmerzlaut | 0.4 bis 0.7 s | Mono, 44.1 kHz | `hero.hurt` | kenney, kenneyrpg, wilma, wilma3 |
| `wilma-faellt` | 2 | Wilma bricht zusammen, die Klinge fällt aus der Hand | 2.0 bis 2.6 s | Mono, 44.1 kHz | `hero.death` | bruch, kenney, kenneyrpg, owl, wilma, wilma3, wm |
| `rundumschlag` | 3 | Klinge kreist einmal um Wilma | 1.1 bis 1.2 s | Mono, 44.1 kHz | `hit.hero-whirl` | kenney, messer, schwung, wilma |
| `kriegsruf` | 2 | Wilma ruft zum Kampf, Trommel und Horn stehen ihr bei | 2.7 bis 3.8 s | Mono, 32/44.1 kHz | `hit.hero-cry` | ruf, vcsl, vsco |
| `blitz` | 5 | Blitz schlägt ein: Riss, Druck, Donner rollt ab | 2.0 bis 2.6 s | Mono, 32/44.1 kHz | `hit.hero-bolt` | bang, bruch, sfx, sfx2, wm |
| `funken` | 5 | Funken springen über und zischen | 0.3 s | Mono, 44.1 kHz | `hit.hero-spark` | fackel, natur, rpg, wm |
| `runenkreis` | 2 | Runen leuchten auf: Schalen, Psalter und Flöte in D | 3.3 bis 3.4 s | Mono, 44.1 kHz | `hit.hero-circle` | schleif, vcsl |
| `windschritt` | 3 | Wilma verschwindet in einer Bö | 1.0 s | Mono, 44.1 kHz | `hit.hero-wind` | kenneyrpg, schwung, wind1 |
| `goldrausch` | 2 | Münzen regnen, Zimbeln glitzern | 2.0 bis 2.1 s | Mono, 44.1 kHz | `hit.hero-gold` | kenneyrpg, muenze, rpg, vcsl |
| `aufstieg` | 1 | Stufenaufstieg: Horn und Harfe steigen zum hellen D-Dur-Klang | 3.4 s | Mono, 24 kHz | `hero.level` | vcsl, vsco |
| `kiste` | 3 | Truhe: Schloss, Deckel knarrt, Beute klimpert | 1.7 bis 2.2 s | Mono, 44.1 kHz | `chest.open` | kenneyrpg, muenze, rpg, wm |
| `karte` | 3 | Pergament wird ausgebreitet | 1.3 bis 1.9 s | Mono, 44.1 kHz | `journey.map` | kenneyrpg, papier |
| `muenzen` | 6 | Ein paar Münzen | 0.6 bis 1.2 s | Mono, 44.1 kHz | `coins` | kenneyrpg, muenze, rpg |
| `fund` | 2 | Besonderer Fund: Harfenlauf und Schelle | 2.1 bis 2.6 s | Mono, 32 kHz | `gear.found` | vcsl |
| `gruft-auf` | 2 | Steinplatte wird aufgeschoben, kalte Luft | 3.8 bis 3.9 s | Mono, 32 kHz | `lair.wake` | kenney, owl, rpg, schleif, sfx2 |
| `ausruesten` | 4 | Riemen, Schnalle, Leder | 0.6 bis 0.7 s | Mono, 44.1 kHz | `gear.worn` | kenney, kenneyrpg |
| `gelernt` | 1 | Neue Fähigkeit: Psalter im Dreiklang | 2.7 s | Mono, 44.1 kHz | `hero.learned` | vcsl |
| `wut-voll` | 1 | Wut ist voll: drei Trommelschläge, Hörner | 3.1 s | Mono, 24 kHz | `rage.full` | vcsl, vsco |
| `pfeilhagel` | 1 | Salve: viele Sehnen, Pfeile rauschen, prasseln nieder | 4.7 s | Mono, 44.1 kHz | `power.arrows` | bolzen, bruch, schwung, sfx2, wm |
| `feuerwalze` | 1 | Brennender Stamm rollt durch die Horde | 5.5 s | Mono, 44.1 kHz | `power.roller` | bang, kenney, loops, natur, rpg |
| `walkuerensturm` | 1 | Hornruf im Dreiertakt, Schwingen, Reiterinnen | 6.2 s | Mono, 32 kHz | `power.valkyries` | ruf, schwung, vcsl, vsco |
| `walkuere-treffer` | 5 | Speer aus der Luft: Schwinge, Stahl, Aufschlag | 0.8 bis 0.9 s | Mono, 32/44.1 kHz | `hit.valkyrie-hit` | kenney, rpg, schwung, vcsl |
| `pfeil-boden` | 8 | Pfeil bohrt sich in Boden oder Holz | 0.3 bis 0.4 s | Mono, 44.1 kHz | `hit.hail-hit` | bolzen, bruch, kenney, wm |
| `bonus-faellt` | 2 | Ein Bonus liegt bereit: gezupfter Psalter | 2.3 bis 2.4 s | Mono, 44.1 kHz | `bonus.drops` | vcsl |
| `bonus-geholt` | 2 | Bonus eingesammelt: Harfe läuft hoch, Luftzug | 2.1 bis 2.3 s | Mono, 32/44.1 kHz | `bonus.taken` | muenze, schwung, vcsl |
| `frostwelle` | 2 | Frost läuft über den Boden: Luft, Risse, Kristalle | 2.1 bis 2.2 s | Mono, 44.1 kHz | `hit.frost-wave` | bruch, kenney, schwung, sfx2 |
| `feuerwalze-treffer` | 3 | Die Walze überrollt Untote | 1.0 bis 2.2 s | Mono, 32 kHz | `hit.roller-hit` | kenney, rpg, wm |
| `plopp` | 6 | Korken aus der Flasche | 0.4 bis 0.6 s | Mono, 32/44.1 kHz | `hit.plopp` | kenneyrpg, plopp, sfx |
| `sternchen` | 4 | Glöckchen und Triangelglitzern | 1.3 bis 1.9 s | Mono, 44.1 kHz | `hit.sternchen` | kenney, vcsl |
| `erdpuff` | 4 | Staub und Erde stieben auf | 0.5 bis 0.8 s | Mono, 32 kHz | `hit.erdpuff` | kenney, mud, rpg |
| `glocke-gross` | 1 | Die geweihte Glocke: Aufnahme einer alten Kirchenglocke, lang ausklingend, darüber der helle Gegenton | 7.1 s | Mono, 24 kHz | `bell.ring` | phonix, vcsl |
| `chronik` | 2 | Pergamentseite, dann ein leiser Akkord | 3.7 s | Mono, 44.1 kHz | `story.board` | papier, vcsl |
| `glockenteil` | 1 | Ein Teil der Glocke ist gefunden: ihr Ton, Harfe, Horn | 3.7 s | Mono, 24 kHz | `story.part` | phonix, vcsl, vsco |
| `drei-kreuze` | 1 | Drei Axthiebe in den Stumpf, das Holz ächzt | 2.4 s | Mono, 44.1 kHz | `moss.mark` | kenney, kenneyrpg, schwung, wm |
| `ranken` | 1 | Ranken brechen aus dem Boden: Wurzeln knarren, Laub rauscht | 2.6 s | Mono, 44.1 kHz | `moss.vines` | kenney, kenneyrpg, mud, owl, wm |
| `riss-auf` | 1 | Der Zeitriss: Stein spannt sich und bricht, Luft stürzt hinein, Stimmen von weit her | 6.8 s | Mono, 32 kHz | `rift.opens` | bang, bruch, chant, kenney, owl, schleif, schwung, vcsl |
| `horn` | 1 | Das Vogtshorn ruft zur Nacht: d, dann a, rau und fern | 6.6 s | Mono, 24 kHz | `time.dusk` | vcsl, vsco |
| `jagdhorn` | 1 | Der Wilde Jäger: Jagdruf auf dem Vogtshorn, Hufe, Meute | 6.8 s | Mono, 24 kHz | `hunter.comes` | hof, vcsl, vsco, wut |
| `koenig-kommt` | 1 | Der Untotenkönig: Gong, Pauken, das Vogtshorn klingt falsch | 6.4 s | Mono, 24 kHz | `king.comes` | vcsl, vsco |
| `fuerst-kommt` | 1 | Der verfluchte Fürst: Harfe mit falschem Schlusston, Wind, ferner Gong | 6.7 s | Mono, 24 kHz | `prince.comes` | natur, vcsl, vsco |
| `riese-stampft` | 4 | Der Riese vom Schneckenstein: jeder Schritt bricht Stein | 3.1 bis 3.9 s | Mono, 32 kHz | `voice.giant`, `giant.comes` | bang, bruch, kenney |
| `riese-bruellen` | 3 | Der Riese brüllt, Geröll löst sich | 3.4 bis 4.4 s | Mono, 24 kHz | `giant.rage` | bestie, bruch, troll |
| `ort-gehalten` | 1 | Der Ort ist gerettet: Bläser in D-Dur, die Glocke läutet | 6.0 s | Mono, 24 kHz | `journey.held` | phonix, vcsl, vsco |
| `ort-gefallen` | 1 | Der Ort ist verloren: absteigende Bläser, schwere Trommel | 5.6 s | Mono, 24 kHz | `journey.lost` | vcsl, vsco |
| `basis-getroffen` | 4 | Die Basis nimmt Schaden: Balken bersten, Alarmglocke | 1.0 bis 1.4 s | Mono, 32 kHz | `base.hit` | bang, bruch, kenney, phonix, wm |
| `nebelnacht` | 1 | Nebel zieht auf: Wind um die Ecken, zwei Töne, die sich reiben | 7.4 s | Mono, 44.1 kHz | `weather.fog` | natur, terra, vcsl |
| `morgen` | 1 | Der Morgen: Kirchenglocke, Vögel, eine Henne | 6.6 s | Mono, 32 kHz | `time.morning` | phonix, stall, vcsl, vogel |
| `klick` | 4 | Knöchel auf dünnem Holz | 0.1 s | Mono, 32 kHz | `ui.click` | kenney, rpg |
| `nein` | 2 | Zweimal dumpf auf Holz: geht nicht | 0.4 s | Mono, 32/44.1 kHz | `ui.denied` | kenney, kenneyrpg |
| `modus` | 2 | Pergament und eine gezupfte Saite | 1.6 bis 1.8 s | Mono, 44.1 kHz | `ui.mode` | gitarre, kenneyrpg |
| `dorf-frau` | 12 | Frauen im Dorf: erfundene Sprache aus einer echten Stimme, dazu Lachen, Seufzen, Brummeln | 0.5 bis 1.9 s | Mono, 32/44.1 kHz | `voice.villager-woman` | frau |
| `dorf-mann` | 12 | Männer im Dorf: erfundene Sprache aus einer echten Stimme | 1.0 bis 2.5 s | Mono, 32/44.1 kHz | `voice.villager` | mann |
| `gruss-frau` | 4 | Wilma wird gegrüßt | 0.5 bis 0.7 s | Mono, 32/44.1 kHz | `greet.villager-woman` | frau |
| `gruss-mann` | 4 | Wilma wird gegrüßt | 0.4 bis 0.8 s | Mono, 44.1 kHz | `greet.villager` | mann |
| `hund-bellen` | 4 | Dorfhund | 0.4 bis 1.0 s | Mono, 24 kHz | `voice.dog`, `detail.day-milmesgrund` | stall |
| `kuh-muh` | 3 | Kuh auf der Weide | 1.3 bis 2.1 s | Mono, 24 kHz | `voice.cow`, `voice.cow-brown` | hof, phonix, stall |
| `schaf-maeh` | 4 | Schaf auf der Weide | 0.5 bis 1.8 s | Mono, 24/32/44.1 kHz | `voice.sheep-one` | hof, phonix, stall |
| `muehlrad` | 3 | Mühlrad: Wasser rauscht, Schaufeln platschen, die Welle knarrt | 3.3 s | Mono, 32 kHz | `mill.turns` | kenney, kenneyrpg, nass, natur |
| `auftrag-neu` | 1 | Neuer Auftrag: Pergament, zwei gezupfte Töne der Laute | 2.3 s | Mono, 32 kHz | `errand.taken` | gitarre, kenneyrpg |
| `auftrag-erledigt` | 1 | Auftrag erledigt: Laute im Dreiklang, Münzen | 2.4 s | Mono, 44.1 kHz | `errand.done` | gitarre, muenze, rpg |
| `umgebung-tag` | 4 | Tag auf dem Land: Vögel, Wind im Laub | 14.0 s | Stereo, 32 kHz | `ambience.day`, `ambience.day-plauen`, `ambience.day-greiz`, `ambience.day-elsterberg`, `ambience.day-osterburg` und 3 weitere | natur, terra, vogel |
| `umgebung-abend` | 3 | Dämmerung: die Vögel verstummen, Wind und erste Grillen | 14.0 s | Stereo, 24 kHz | `ambience.dusk`, `ambience.dusk-schneckenstein`, `ambience.dusk-aschberg`, `ambience.dusk-schoeneck`, `ambience.dusk-milmesgrund` | natur |
| `umgebung-nacht` | 4 | Nacht: Grillen, kühler Wind | 14.0 s | Stereo, 24 kHz | `ambience.night`, `ambience.night-plauen`, `ambience.night-greiz`, `ambience.night-elsterberg`, `ambience.night-osterburg` und 3 weitere | natur, owl, terra |
| `umgebung-regen` | 3 | Regen auf Feld und Dächer | 14.0 s | Stereo, 32 kHz | `ambience.rain` | natur |
| `umgebung-nebel` | 2 | Nebelnacht: gedämpfter Wind, etwas singt darin | 14.0 s | Stereo, 24 kHz | `ambience.fog` | natur, terra |
| `umgebung-bach` | 3 | Bach oder Fluss in der Nähe, Vögel | 14.0 s | Stereo, 32 kHz | `ambience.day-plauen`, `ambience.day-greiz`, `ambience.day-elsterberg`, `ambience.day-osterburg`, `ambience.day-badelster` und 2 weitere | natur |
| `umgebung-bach-nacht` | 2 | Fluss bei Nacht, Grillen | 14.0 s | Stereo, 32 kHz | `ambience.night-plauen`, `ambience.night-greiz`, `ambience.night-elsterberg`, `ambience.night-osterburg`, `ambience.night-badelster` und 2 weitere | natur |
| `umgebung-berg` | 2 | Höhe: Wind über Fels und Fichten | 14.0 s | Stereo, 32 kHz | `ambience.day-schneckenstein`, `ambience.dusk-schneckenstein`, `ambience.day-aschberg`, `ambience.dusk-aschberg`, `ambience.day-schoeneck` und 1 weitere | natur, terra |
| `umgebung-heute` | 2 | Prolog in der Gegenwart: Siedlung, ferne Straße, Vögel | 14.0 s | Stereo, 32 kHz | `ambience.day-milmesgrund`, `ambience.dusk-milmesgrund` | natur, sfx2 |
| `umgebung-gruft` | 2 | Gruft: Steinraum, Tropfen, ein ferner Luftzug | 14.0 s | Stereo, 24 kHz | `ambience.cave` | terra, tropfen |
| `umgebung-hoehle` | 2 | Drachenhöhle: große Halle, unterirdisches Wasser, tiefes Atmen | 14.0 s | Stereo, 24 kHz | `ambience.cave-drachenhoehle` | terra, tropfen, weichsel |
| `umgebung-stollen` | 2 | Alter Stollen: enger Fels, Wasser rinnt, Balken arbeiten | 14.0 s | Stereo, 24 kHz | `ambience.cave-alter-stollen` | nass, terra, tropfen |
| `umgebung-kapelle` | 2 | Versunkene Kapelle: stehendes Wasser, Schalen schwingen nach | 14.0 s | Stereo, 24 kHz | `ambience.cave-versunkene-kapelle` | natur, terra, tropfen |
| `umgebung-keller` | 2 | Raubritterkeller: Zugluft, Fackeln | 14.0 s | Stereo, 24 kHz | `ambience.cave-raubritterkeller` | fackel, natur, terra |
| `fern-kraehe` | 3 | Krähen in der Ferne | 3.1 bis 3.5 s | Mono, 24 kHz | `detail.day`, `detail.dusk`, `detail.day-milmesgrund`, `detail.day-schneckenstein`, `detail.day-aschberg` | kraehe |
| `fern-werkstatt` | 4 | Handwerker irgendwo im Ort: Schmied, Zimmermann, Säge, Karren | 2.6 bis 5.1 s | Mono, 24 kHz | `detail.day` | bolzen, hof, saege, vcsl, wm |
| `fern-hof` | 4 | Hof in der Nähe: Hennen, Pferd, Schafe | 1.6 bis 2.9 s | Mono, 24 kHz | `detail.day` | hof, stall |
| `fern-stimmen` | 3 | Marktleute in der Ferne, unverständlich | 5.8 bis 6.0 s | Mono, 24 kHz | `detail.day` | terra |
| `fern-knarren` | 4 | Holz und Stein arbeiten in der Nacht | 2.2 bis 2.5 s | Mono, 24 kHz | `belagerung.rammbock.knarren`, `belagerung.schutzwand.schieben`, `detail.dusk`, `detail.night`, `detail.cave` und 1 weitere | kenneyrpg, sfx, wm |
| `fern-geroell` | 3 | Unter Tage löst sich irgendwo ein Stein | 2.7 bis 3.0 s | Mono, 24 kHz | `detail.cave`, `detail.cave-versunkene-kapelle`, `detail.day-schneckenstein`, `detail.day-aschberg` | bruch, kenney, rpg |
| `fern-ahnen` | 3 | Stimmen der Ahnen, kaum zu fassen | 7.2 bis 7.6 s | Mono, 24 kHz | `detail.fog`, `detail.cave-versunkene-kapelle` | chant |

Noch berechnet, ohne Aufnahme (`tools/make_audio.py`): `pferd`.

Absichtlich stumm: `hero.step` und `hero.strike`. Statt ihrer meldet `audio.hpp` `step.<Untergrund>` und `swing.<Waffe>`.

## Quellen

Kürzel wie in `tools/audio/quellen.py`. Alle CC0 1.0: kommerziell nutzbar, ohne Namensnennung; genannt werden die Urheber trotzdem.

| Kürzel | Titel | Urheber | Seite |
| --- | --- | --- | --- |
| `bang` | 25 CC0 bang / firework SFX | rubberduck | <https://opengameart.org/content/25-cc0-bang-firework-sfx> |
| `bestie` | beast or animal | Sammlung lavenderdotpet | <https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds> |
| `bolzen` | Crossbow Firing (561475), Arrow Impact (205938), Hit Impact (369711), wpn 1 generic (446016), Large wooden wagon (675230), Short Choir (444491) | GameWithBepis, Twisted_Euphoria, Mrguff, SlavicMagic, craigsmith, Breviceps | https://freesound.org (Nummern im Titel) |
| `bruch` | 75 CC0 breaking / falling / hit SFX | rubberduck | <https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx> |
| `chant` | Creepy incoherent chanting | OwlishMedia | <https://opengameart.org/content/creepy-incoherent-chanting> |
| `fackel` | ogazuhl sound effects | yd | <https://opengameart.org/content/ogazuhl-sound-effects> |
| `fauchen` | Monster snarls | Darsycho | <https://opengameart.org/content/monster-snarls> |
| `frau` | Voice Clip Packs for Visual Novels and RPGs | cicifyre | <https://opengameart.org/content/voice-clip-packs-for-visual-novels-and-rpgs> |
| `ghoul` | Hungry ghoul | Darsycho | <https://opengameart.org/content/hungry-ghoul> |
| `gitarre` | Spanish classical guitar | FreePats, roberto@zenvoid.org | <https://github.com/freepats/spanish-classical-guitar> |
| `hof` | Cow moos (177253), Flock of sheep (245183), trotting horse (139325), Chicken (316920) | josephsardin, sandeepkurissery, Oscar de Ávila, Rudmer_Rotteveel | https://freesound.org (Nummern im Titel) |
| `kenney` | Impact Sounds | Kenney | <https://kenney.nl/assets/impact-sounds> |
| `kenneyrpg` | RPG Audio | Kenney | <https://kenney.nl/assets/rpg-audio> |
| `kraehe` | Crow caw | zeroisnotnull | <https://opengameart.org/content/crow-caw> |
| `loops` | 30 CC0 SFX loops | rubberduck | <https://opengameart.org/content/30-cc0-sfx-loops> |
| `mann` | Steampunk Fantasy Voices | xathien | <https://opengameart.org/content/steampunk-fantasy-voices> |
| `messer` | Micro Pack: Kitchen Knives | Sammlung lavenderdotpet | <https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds> |
| `moans` | Zombie moans | Darsycho | <https://opengameart.org/content/zombie-moans> |
| `mud` | 25 CC0 mud SFX | rubberduck | <https://opengameart.org/content/25-cc0-mud-sfx> |
| `muenze` | 202 More Sound Effects | OwlishMedia | <https://opengameart.org/content/202-more-sound-effects> |
| `nass` | 40 CC0 water / splash / slime SFX | rubberduck | <https://opengameart.org/content/40-cc0-water-splash-slime-sfx> |
| `natur` | birds (790352), crickets (522299), fireplace (219272), forest (564436), night city (427841), rain (171980, 666624, 833924), singing bowl (573805), stream (454306), wind (331442) | seventhsamurai, Defelozedd94, alienistcog, Fester993, leonelmail, conleec, EricsSoundschmiede, bassimat, hollandm, kyles, The_Sound_Side | https://freesound.org (Nummern im Titel), über https://github.com/Tahaknd/lullo |
| `owl` | Sound Effects Pack | OwlishMedia | <https://opengameart.org/content/sound-effects-pack> |
| `papier` | Books, Paper, Writing | Sammlung lavenderdotpet | <https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds> |
| `phonix` | Old Church Bell (633208), Moo Moo the Cow (700378), Ewe Shetland Sheep Baa (692900) | igroglaz, manofham, satoristudios3 | https://freesound.org (Nummern im Titel) |
| `plopp` | Bottle Plops | Sammlung lavenderdotpet | <https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds> |
| `rpg` | 80 CC0 RPG SFX | rubberduck | <https://opengameart.org/content/80-cc0-rpg-sfx> |
| `ruf` | Female warrior cheer | SkyRae | <https://opengameart.org/content/female-warrior-cheer> |
| `saege` | Japanese Pull Saw | Sammlung lavenderdotpet | <https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds> |
| `schleif` | Scrapes | AntumDeluge | <https://opengameart.org/content/scrapes> |
| `schwung` | Micro Pack: Organic Wooshes | Sammlung lavenderdotpet | <https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds> |
| `sfx` | 100 CC0 SFX | rubberduck | <https://opengameart.org/content/100-cc0-sfx> |
| `sfx2` | 100 CC0 SFX #2 | rubberduck | <https://opengameart.org/content/100-cc0-sfx-2> |
| `stall` | Cow mooing (163727), sheep bleat (210511), Dog bark (449490), Chicken (607245), horse (59569) | felix.blume, Yuval, rodrigocswm, D4XX, 3bagbrew | https://freesound.org (Nummern im Titel) |
| `stoehnen` | Undead moans | AntumDeluge | <https://opengameart.org/content/undead-moans> |
| `terra` | wind1, Forest Ambience, Loopable Dungeon Ambience, Sea and river wave sounds, Fireplace Sound loop, 100 CC0 SFX #2 (Donner), Light cafe background walla (675073), Room Ambience (147300) | Luke.RUSTLTD, TinyWorlds, JaggedStone, RandomMind, PagDev, rubberduck, craigsmith, Littleboot | https://opengameart.org und https://freesound.org, über https://github.com/BrenoBertucci/Terrarium |
| `thwack` | Thwack Sounds | AntumDeluge | <https://opengameart.org/content/thwack-sounds> |
| `tier` | 80 CC0 creature SFX | rubberduck | <https://opengameart.org/content/80-cc0-creature-sfx> |
| `tod` | Death sounds | Exewin | <https://opengameart.org/content/death-sounds-0> |
| `troll` | Big scary troll sounds | Darsycho | <https://opengameart.org/content/big-scary-troll-sounds> |
| `tropfen` | Water drops | CeoxBlackj | <https://opengameart.org/content/water-drops> |
| `vcsl` | Versilian Community Sample Library | Versilian Studios und Mitwirkende | <https://github.com/sgossner/VCSL> |
| `vogel` | Ambient Bird Sounds | isaiah658 | <https://opengameart.org/content/ambient-bird-sounds> |
| `vsco` | VSCO 2 Community Edition | Versilian Studios | <https://github.com/sgossner/VSCO-2-CE> |
| `weichsel` | Sea and river wave sounds | RandomMind | <https://opengameart.org/content/sea-and-river-wave-sounds> |
| `wilma` | Female RPG Voice Starter Pack | cicifyre | <https://opengameart.org/content/female-rpg-voice-starter-pack> |
| `wilma3` | Female RPG Voice Starter Pack | cicifyre | <https://opengameart.org/content/female-rpg-voice-starter-pack> |
| `wind1` | wind whoosh loop | SketchMan3 | <https://opengameart.org/content/wind-whoosh-loop> |
| `wm` | 100 CC0 metal and wood SFX | rubberduck | <https://opengameart.org/content/100-cc0-metal-and-wood-sfx> |
| `wut` | angerdog | MissLav (Sammlung lavenderdotpet) | <https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds> |
| `zyell` | Zombie Skeleton Monster Voice Effects | ArcadeParty | <https://opengameart.org/content/zombie-skeleton-monster-voice-effects> |
