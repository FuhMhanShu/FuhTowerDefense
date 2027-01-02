#!/usr/bin/env bash
# Spielt das echte Spiel ohne Fenster durch und prüft das Protokoll. In der CI laufen die Teile nebeneinander.
# Aufruf im Projektordner nach dem Bauen: tests/spielprobe.sh TEIL (legt Projektkopien und *.log an, am besten in einer frischen Kopie)
# Teile:
#   mechanik  Start, Wellen, Türme, Anzeige, Können, Reise
#   welt      Offene Welt, Tutorial, Kamera, Grafik, Held
#   gruft     Gruft, Spielstände, alle Orte, Zäune
#   mauern    Mauern, Fallen, Feuer, Taktiken, weitere Orte
#   horden    Fünf Nächte mit den echten Werten
#   rest      Magie, Ausbau, Superkräfte, freies Bauen, Geschichte, Hordensturm
set -eo pipefail
trap 'echo "ROT: Teil $teil, Zeile $LINENO: $BASH_COMMAND" >&2' ERR
set -E
teil=${1:?Welcher Teil? mechanik welt gruft mauern horden rest}
export FUHGL_BACKEND=${FUHGL_BACKEND:-surfaceless} EGL_PLATFORM=${EGL_PLATFORM:-surfaceless} LIBGL_ALWAYS_SOFTWARE=${LIBGL_ALWAYS_SOFTWARE:-1}

# ---- Was mehrere Teile brauchen ----
# --skip-scenes: Zwischenszenen enden sofort. Gespielt werden sie in teil_welt (Prolog) und teil_rest (Adorf).
# Die Mechanik prüft ein Testspiel mit alten, kleinen Nächten (tests/klein); die Horden kommen am Ende mit den echten Werten.
mkdir klein && cp -r project.json game.json audio.json levels prefabs quests scenes assets effects texts klein/ && cp tests/klein/balance.json klein/
# Adorf ist der Prüfstand; ohne --level beginnt das Spiel mit dem Tutorial.
Q=wait:60,hud:quest.next,wait:10,hud:quest.later,wait:10,hud:quest.next,wait:5 # am dritten Morgen bittet die Kräuterfrau um Hilfe: nein
run() { timeout 150 build/fuh_tower_defense klein --skip-scenes --quality standard --level adorf "$@" 2>&1; }
horde() { timeout 900 build/fuh_tower_defense . --skip-scenes --quality standard --level adorf "$@" 2>&1; }
S=tower-slot-1,tower-slot-1,tower-slot-2,tower-slot-2,tower-slot-3,tower-slot-3
mkdir rich && cp -r klein/balance.json project.json audio.json levels prefabs quests scenes assets effects texts rich/
python3 -c "import json; g = json.load(open('klein/game.json')); [v.update(initial=900) for v in g['variables'] if v['id'] in ('wood', 'stone', 'iron')]; json.dump(g, open('rich/game.json', 'w'))"
C=chest-1,chest-2,chest-3,until:wartet_auf_Befehle:3600
T1=tower-slot-1,tower-slot-1
K=tower-slot-2,tower-slot-2
T3=tower-slot-3,tower-slot-3
T4=tower-slot-4,tower-slot-4
F=wall-1,wall-1,wall-2,wall-2,wall-3,wall-3,wall-4,wall-4,wall-5,wall-5
M=key:b,key:b,key:b
s() { echo "tower-slot-$1,tower-slot-$1"; }
b() { echo "$1,wait:2400,$1,wait:2400,$1,wait:2000"; } # Eine Baustelle nimmt nichts an: warten, dann ausbauen
L=key:k,key:l,key:k

teil_mechanik() { # Start, Wellen, Türme, Anzeige, Können, Reise
timeout 200 build/fuh_tower_defense . --skip-scenes --level adorf --benchmark 3 --screenshot smoke.ppm 2>&1 | tee smoke.log
grep -q "world 800 x 800" smoke.log
grep -Eq "walkable cells [1-9]" smoke.log
grep -q "Benchmark high" smoke.log
grep -Eq "[1-9][0-9]* plants in view as impostors" smoke.log
grep -q "Native HUD: Tag 1 " smoke.log
python3 -c "from PIL import Image; Image.open('smoke.ppm').save('smoke.png')"
# Der Film vom Programmstart, wie ihn das Pausemenü unter "Szenen" zeigt.
VOGT_SZENE=vorspann timeout 150 build/fuh_tower_defense klein --quality standard --level adorf --once --size 640x360 --ticks 1 --pick wait:60 --screenshot film.ppm 2>&1 | tee film.log
grep -q "^Cinematic: vorspann" film.log
python3 -c "from PIL import Image, ImageStat; assert min(ImageStat.Stat(Image.open('film.ppm').convert('L')).stddev) > 20, 'Film bleibt dunkel'"
# Am Tag keine Zombies.
run --ticks 900 | tee calm.log
grep -q "Spawned 0, removed 0" calm.log
# Nacht mit N starten, ohne Türme: 8 Zombies brechen durch, danach Tag 2.
run --pick key:n --ticks 7000 | tee night.log
grep -q "Spawned 8, removed 8" night.log
grep -q "NPC steps into water or walls: 0" night.log
grep -Eq "^Cues:.* base.hit=[1-9].* time.dusk=1 time.morning=1" night.log # Klänge: docs/concepts/audio.md
if grep -q "^No sound" night.log; then exit 1; fi
grep -Eq "Native HUD: Besiegt.* Leben 12," night.log
grep -q "Native HUD: Tag 2 " night.log
if grep -Eq "Cannot (spawn|remove)|Unknown variable" night.log; then exit 1; fi
# Zwei Türme passen ins Gold, der dritte nicht; sie besiegen Zombies.
run --pick $S,key:n --ticks 7000 | tee build.log
grep -q "Native HUD: Zu wenig Gold" build.log
grep -q "Native HUD: Türme: 2" build.log
grep -Eq "Native HUD: Besiegt: [1-9]" build.log
grep -Eq "^Cues:.* built.tower=2 .*death=[1-9].* shot.archer-shot=[1-9].* ui.denied=1" build.log
# Der KI-Spieler bringt einen Ort allein zu Ende und verklemmt sich an keiner Tafel (docs/concepts/ki-spieler.md).
VOGT_KI=normal timeout 400 build/fuh_tower_defense klein --skip-scenes --quality standard --level adorf --pick until:KI_fertig:90000 2>&1 | tee ki.log
grep -Eq '^KI-Ende .*"gekauft":[0-9]+.*"ergebnis":"(gehalten|gefallen)"' ki.log
# Kisten: einmal am Tag, nicht ab der Dämmerung, am nächsten Tag wieder voll.
run --pick chest-1,until:wartet_auf_Befehle:3600,chest-1,until:wartet_auf_Befehle:3600 | tee loot.log
grep -q "Native HUD: Die Kiste ist leer" loot.log
run --pick chest-1,until:wartet_auf_Befehle:3600,key:n,chest-2 | tee dusk.log
grep -q "Native HUD: Looten geht nur am Tag" dusk.log
run --pick chest-1,until:wartet_auf_Befehle:3600,key:n,until:Tag_2:9000,chest-1,until:wartet_auf_Befehle:3600 | tee day.log
grep -q "Native HUD: Kiste: +30 Gold" day.log
grep -q "Native HUD: Kisten voll: 2" day.log
# Gezeichnete Anzeige: Karten bauen und lernen, der Klick auf den Boden bewegt den Helden nur in seiner Betriebsart.
run --pick wait:5,hud:tower-2,hud:tower-2,tower-slot-1,hud:tower-0,wall-2,hud:section,hud:skills,hud:skill-0,wait:5 | tee hud.log
test "$(grep -c "HUD button .*: pressed" hud.log)" = 6
grep -q "Native HUD: Türme: 1" hud.log
grep -q "Native HUD: Zu wenig Punkte. Schaden 0/3" hud.log
run --pick wait:5,hud:minimap,wait:5,hud:minimap,wait:5,hud:minimap,wait:5 | tee minikarte.log # groß, zu, wieder da
test "$(grep -c "HUD button minimap: pressed" minikarte.log)" = 3
run --pick tower-slot-1,go:-40/7,wait:5,hud:halt | tee hudbuild.log
grep -q "Native HUD: Wilma 40/40: wartet" hudbuild.log
grep -q "HUD button halt: not there" hudbuild.log
run --pick hud:mode-hero,hud:chests,until:Kisten_voll:_0:6000 | tee hudhero.log
grep -q "Native HUD: Kisten voll: 0" hudhero.log
# Können und Ausrüstung: Erfahrung für besiegte Wächter, Fund mit Werten, beides überlebt Speichern und Laden.
mkdir strong && cp -r klein/game.json project.json audio.json levels prefabs quests scenes assets effects texts strong/
sed 's/"levels": \[20, 50, 95, 150/"levels": [1, 2, 3, 4/' klein/balance.json > strong/balance.json
timeout 240 build/fuh_tower_defense strong --skip-scenes --quality standard --level adorf --pick chest-1,until:Kiste:_+:3000,key:k,hud:learn-0,hud:aspect-2-1,hud:learn-2,key:k,lair-1,until:noch_2:5000,hud:whirl,hud:cry,until:Grab_1:_+:4000,wait:5,save,load,key:i,wait:5 2>&1 | tee growth.log
test "$(grep -c "HUD button .*: pressed" growth.log)" = 5
grep -Eq "Native HUD: Wilma .*, Stufe [4-9]" growth.log
run --pick key:h,hud:whirl | tee novice.log
grep -q "HUD button whirl: not there" novice.log # erst mit dem ersten Rang der Klinge
# Klassen: Wer Marthe und Krähe kennt, wählt eine. Alle Fähigkeiten beider Klassen wirken; Blitze und Feuer besiegen Untote, der Runenkreis heilt.
mkdir storm && cp -r klein/game.json project.json audio.json levels prefabs quests scenes assets effects texts storm/
python3 -c "import json; b = json.load(open('klein/balance.json')); b['growth'].update(levels=list(range(1, 20)), chestXp=99); json.dump(b, open('storm/balance.json', 'w'))"
klasse() { FUHGAME_SAVE_DIR=$PWD/klasse timeout 240 build/fuh_tower_defense storm --skip-scenes --quality standard --level adorf --pick "$1" 2>&1; }
klasse wait:10,save > /dev/null
python3 tests/spielstand.py klasse '{"story": {"seen": {"adorf-marthe": 1, "wegelagerer": 1}}}'
ways() { for b in $*; do printf "hud:aspect-$b-1,hud:learn-$b,hud:learn-$b,hud:learn-$b,"; done; }
for class in "witch 0 2 1 4" "highwayman 0 2 3 5"; do
  set -- $class
  klasse load,wait:5,chest-1,until:Kiste:_+:3000,key:k,hud:class-$1,hud:choose-$1,$(ways $2 $3 $4 $5)key:k,key:h,key:n,wait:2100,go:foe,wait:330,key:u,key:1,key:j,key:x,key:3,key:g,key:p,key:o,key:q,until:Tag_2:9000 | tee $1.log
  test "$(grep -c "HUD button .*: pressed" $1.log)" = 18
  grep -Eq "^Impact effects: [1-9][0-9]*, failed systems: 0" $1.log # Blitze, Feuer und Netz als Partikel
  grep -Eq "^Animation marks: [1-9]" $1.log # Wilmas Hieb zieht ein Band
  if grep -Eq "Never shown|Unknown model|^No sound" $1.log; then exit 1; fi
done
grep -Eq "^Cues:.* hit.fire-hit=[1-9].*hit.hero-bolt=[1-9].*hit.hero-circle=1 hit.hero-cry=1 .*hit.hero-mist=[1-9].*hit.hero-whirl=[1-9]" witch.log
grep -Eq "^Cues:.* hit.hero-circle=1 hit.hero-cry=1 hit.hero-gold=1 .*hit.hero-net=1 .*hit.hero-whirl=[1-9].*hit.hero-wind=[12]" highwayman.log
# Reise: Adorf halten, nach Elsterberg ziehen, dort bauen, zurück und wieder hin; beides steht noch.
mkdir reise && cp -r klein/balance.json project.json audio.json levels prefabs quests scenes assets effects texts reise/
python3 -c "import json; g = json.load(open('klein/game.json')); [v.update(initial=3000) for v in g['variables'] if v['id'] == 'gold']; json.dump(g, open('reise/game.json', 'w'))"
T=$(for i in 1 2 3 4 5; do printf "tower-slot-$i,tower-slot-$i,tower-slot-$i,"; done)
timeout 400 build/fuh_tower_defense reise --skip-scenes --quality standard --level adorf --pick ${T}key:n,until:Tag_2:9000,key:n,until:Tag_3:9000,$Q,key:n,until:Adorf_ist_gehalten:12000,wait:320,hud:place-elsterberg,hud:explore-raubritterkeller,until:Kammern_offen:_3:300,treppe,until:legt_zusammen:900,tower-slot-1,tower-slot-1,wait:10,key:m,hud:place-adorf,hud:travel,until:Türme:_5:200,key:m,hud:place-elsterberg,hud:travel,until:Türme:_1:200,key:m,wait:5 2>&1 | tee journey.log
if grep -Eq "Never shown|not there|disabled|Cannot (spawn|remove)|Unknown (variable|model)" journey.log; then exit 1; fi
test "$(grep -c "^Travel: " journey.log)" = 4 # der Hinweg führt durch einen Dungeon am Weg
grep -q "Travel: raubritterkeller at ankunft" journey.log
grep -q "Native HUD: Karte: Elsterberg, gehalten: 1" journey.log
# Die Kräuterfrau: in Adorf verjagt, in Osterburg kommen deshalb acht mehr (docs/concepts/quests.md).
U=tower-slot-1,tower-slot-1,tower-slot-1,tower-slot-2,tower-slot-2,tower-slot-2,tower-slot-3,tower-slot-3
timeout 400 build/fuh_tower_defense reise --skip-scenes --quality standard --level adorf --pick ${T}key:n,until:Tag_2:9000,key:n,until:Tag_3:9000,wait:60,hud:quest.next,wait:10,hud:quest.drive,wait:10,hud:quest.next,wait:10,key:n,until:Adorf_ist_gehalten:12000,wait:320,hud:place-osterburg,hud:travel,until:legt_zusammen:2400,hud:story-skip,wait:5,$U,key:n,until:Tag_2:12000,wait:60,hud:quest.next,wait:10 2>&1 | tee marthe.log
if grep -Eq "Never shown|not there|disabled" marthe.log; then exit 1; fi
grep -q "Quest: Vor dem Tor hängt Marthes Laterne" marthe.log
# Ein neuer Ort: ein Befehl, danach steht er auf der Karte, Wilma findet Kisten und Höhle, und die Horde kommt an.
mkdir neu && cp -r assets texts levels prefabs quests scenes effects tools tests docs licenses ./*.json ./*.md items.hpp quests.hpp LICENSE neu/
(cd neu && python3 tools/new_place.py netzschkau Netzschkau 12.40 50.70 --about Marktflecken --road elsterberg && python3 tests/check_project.py && python3 tests/check_docs.py && ../build/journey_test)
cp klein/balance.json neu/
timeout 400 build/fuh_tower_defense neu --skip-scenes --quality standard --level netzschkau --pick key:m,hud:place-netzschkau,until:Karte:_Netzschkau:60,key:m,chest-1,chest-2,chest-3,until:Kisten_voll:_0:4000,lair-3,until:Höhle:_+:5400,tower-slot-1,tower-slot-1,key:n,until:Tag_2:9000 2>&1 | tee neu.log
if grep -Eq "Never shown|not there|found no way|Unknown model" neu.log; then exit 1; fi
grep -Eq "Native HUD: Besiegt: [1-9]" neu.log
# Ein Ort fällt: Die Karte öffnet sich von selbst, zurückerobern beginnt mit leeren Bauplätzen.
mkdir fall && cp -r klein/game.json project.json audio.json levels prefabs quests scenes assets effects texts fall/
python3 -c "import json; b = json.load(open('klein/balance.json')); b['journey']['lives'] = 5; json.dump(b, open('fall/balance.json', 'w'))"
timeout 240 build/fuh_tower_defense fall --skip-scenes --quality standard --level adorf --pick tower-slot-5,tower-slot-5,key:n,until:ist_gefallen:9000,key:m,hud:travel,until:legt_zusammen:200,wait:5 2>&1 | tee lost.log
if grep -Eq "Never shown|not there|disabled" lost.log; then exit 1; fi
grep -q "Travel: adorf at held" lost.log
grep -q "Native HUD: Türme: 0" lost.log
grep -Eq "Native HUD: Besiegt: 0, durchgebrochen: 0, Leben 5," lost.log
}

teil_welt() { # Offene Welt, Tutorial, Kamera, Grafik, Held
# Offene Welt: hinüber in den Nachbarabschnitt und zurück; er ist vorbereitet, und niemand wartet auf ihn.
timeout 400 build/fuh_tower_defense . --skip-scenes --quality standard --level land-0310 --pick wait:30,go:-66/-335,wait:1100,live:20,wait:6500,go:-66/340,live:20,wait:2000 2>&1 | tee land.log
test "$(grep -c "^Groundwork: [1-9]" land.log)" = 2
grep -q "Level land-0309 was built ahead" land.log
grep -q "^Travel: land-0310" land.log
if grep -Eq "unable to|Never shown|Cannot" land.log; then exit 1; fi
(unset FUHGAME_SAVE_DIR; tests/querfeldein.sh land-0302 290 -300 290 -345 land-0301) # fern jeder Straße
# Tutorial: Start ohne --level, alle Schritte bis zur Reise nach Adorf; die Leben beginnen dort neu, die Erfahrung bleibt.
start() { timeout 200 build/fuh_tower_defense . --quality standard "$@" 2>&1; }
Z=$(python3 -c "import json; p = {o['id']: o['transform']['translation'] for o in json.load(open('levels/milmesgrund.json'))['authored']}; print('%g/%g' % (p['ziel'][0], p['ziel'][2]))")
start --pick wait:3,scene:skip,wait:3,key:h,wait:30,go:$Z,wait:240,chest-1,until:Kiste:_+:3000,tower-slot-1,wait:5,tower-slot-1,wait:30,wall-2,wait:5,wall-2,wait:600,key:n,wait:605,scene::600,scene:skip,until:Tag_2:9000,wait:5,scene:skip,wait:5,look:riss:40,riss,wait:3600 | tee tutorial.log
grep -q "^Level milmesgrund" tutorial.log
for film in garten riss morgen hinein; do grep -q "^Cinematic over: prolog-$film" tutorial.log; done # die vier Szenen des Prologs
if grep -E "^Cinematic .*:.*(missing|no )" tutorial.log; then exit 1; fi
grep -q "Travel: adorf" tutorial.log
grep -Eq "^Cues:.* hit\.(plopp|sternchen|erdpuff)=[1-9].* rift.opens=2" tutorial.log # der Riss bricht auf und verschluckt Wilma, Besiegte verabschieden sich
grep -Eq "Native HUD: Besiegt.* Leben 40," tutorial.log
grep -q "Native HUD: Türme: 0" tutorial.log
grep -q "Native HUD: Tag 1 " tutorial.log
if grep -Eq "Never shown|Cannot (spawn|remove)|found no way" tutorial.log; then exit 1; fi
start --pick wait:3,scene:skip,wait:30,hud:tutorial-skip,wait:30 | tee skip.log # wer es kennt, springt weiter
grep -q "Travel: adorf" skip.log
# Wilma geht bis an die Hauswand, nicht hindurch; die Kamera bleibt bei ihr und weicht dem Haus aus.
start --pick wait:3,scene:skip,wait:3,key:h,go:68.9/22,wait:600,hero | tee house.log
grep -Eq "^Solid scenery: [1-9][0-9]{3,}" house.log
grep -Eq "^Hero at 6[0-5]\.[0-9]+/[0-9.]+ standing, camera (2[6-9]|3[0-9])[0-9.]* m, [5-7][0-9.]* degrees, step [1-9]" house.log
# Controller: Steuerkreuz rechts wählt Wilma, der linke Stick schickt sie los.
run --pick wait:5,hero,pad:0/0/0/0/16384:3,wait:60,pad:0/1/0/0/0:120,hero | tee pad.log
test "$(grep "^Hero at" pad.log | head -2 | cut -d' ' -f3 | sort -u | wc -l)" = 2
# Grafikschalter: Das Bild ohne Extras ist ein anderes, unbekannte Namen werden gemeldet.
run --size 480x270 --pick wait:30 --menu graphics --screenshot look.ppm | tee look.log
grep -q "Menu pause: 12 items" look.log
run --size 480x270 --pick wait:30 --menu graphics --graphics all=off --screenshot plain.ppm > plain.log
if cmp -s look.ppm plain.ppm; then exit 1; fi
# Lesen und Sehen: Die große Anzeige ist ein anderes Bild, unbekannte Größen werden gemeldet.
run --size 480x270 --pick wait:5 --screenshot size100.ppm > size.log
run --size 480x270 --pick wait:5 --comfort textsize=130 --screenshot size130.ppm > size.log
if cmp -s size100.ppm size130.ppm; then exit 1; fi
if run --ticks 1 --comfort textsize=200 > wrong.log 2>&1; then exit 1; fi
if run --ticks 1 --graphics mond=on > wrong.log; then exit 1; fi
grep -q "Unknown option" wrong.log
# Benchmark: zwei Stufen nacheinander, mit Bericht (Zahlen von llvmpipe sagen nichts über echte Geräte).
run --size 320x180 --pick key:n,wait:200 --benchmark 3 --benchmark-stages minimal,standard --report bench.json | tee bench.log
grep -Eq "^minimal +240x135" bench.log
grep -q '"heaviestFluentStage"' bench.json
# Held: erreicht jede Kiste auf jeder Karte, kämpft auf Befehl, fällt gegen die Übermacht und steht am Morgen wieder da.
for level in adorf osterburg elsterberg; do
  run --level $level --pick chest-1,chest-2,chest-3,until:wartet_auf_Befehle:3600 | tee hero.log
  grep -q "Native HUD: Kisten voll: 0" hero.log
  if grep -q "found no way" hero.log; then exit 1; fi
done
# Fundorte: Der Held besiegt die Wächter der Höhle auf jeder Karte und bekommt die Beute; zur Dämmerung sind Wächter weg.
for level in adorf osterburg elsterberg; do
  run --level $level --pick look:lair-3:40,lair-3,until:Höhle:_+:5400 | tee cave.log
  grep -q "Native HUD: .*Höhle: +110 Gold.*2 Bausätze" cave.log
done
run --pick look:lair-1:40,lair-1,until:Grab_1:_noch:4000,key:n,wait:5 | tee lairdusk.log
if grep -q "Never shown" lairdusk.log; then exit 1; fi
grep -q "removed 3, NPCs present 1" lairdusk.log
# Ohne Knopf: die Straße hinaus ins Land und durchs Stadttor wieder hinein
run --pick wait:5,key:h,wait:3,go:-83/-71.5,until:Unterwegs_im:3000,wait:30,go:-66/-228,wait:400,go:-66/-244,until:Tag_1:3000,wait:5,hero | tee zufuss.log
if grep -q "Never shown" zufuss.log; then exit 1; fi
grep -q "Travel: land-0310" zufuss.log
grep -q "Travel: adorf at zombie-spawn" zufuss.log
}

teil_gruft() { # Gruft, Spielstände, alle Orte, Zäune
# Gruft und Spielstand (GE-01): Oben Gebautes, Gold und Uhr überstehen Hin- und Rückweg, der Gruftherr ist besiegbar.
export FUHGAME_SAVE_DIR=$PWD/saves
run --pick tower-slot-1,tower-slot-1,wall-1,wall-1,wait:5,look:gruft:40,gruft,until:Sarkophage_offen:3000,lair-1,until:Sarkophag_1:_+:3000,lair-2,until:Sarkophag_2:_+:3000,lair-3,until:Gruftherr:_+:4000,save,treppe,until:Kisten_voll:3000,wait:30 | tee crypt.log
if grep -Eq "Never shown|Not saved" crypt.log; then exit 1; fi
grep -q "Travel: gruft at ankunft" crypt.log
grep -q "Travel: adorf at gruft" crypt.log
grep -q "Native HUD: Türme: 1" crypt.log
grep -q "Native HUD: Abschnitte gebaut: 1 von 18" crypt.log
if grep -q "Native HUD: Tag 1 (7 Uhr" crypt.log; then exit 1; fi
run --pick load,wait:5 | tee cryptload.log
grep -q "Native HUD: Sarkophage offen: 0" cryptload.log
# Inventar: Die Beute der Gruft ist im Spielstand, Tafel, Vergleichskarte und Ordnen gehen, abgelegt wird in die Tasche.
# Ein Update ändert das Level: Der Spielstand lädt trotzdem.
mkdir neuer && cp -r klein/balance.json klein/game.json project.json audio.json levels prefabs quests scenes assets effects texts neuer/
python3 -c "import json; s = json.load(open('$(ls saves/*/quick.json)')); p = 'neuer/levels/' + s['level'] + '.json'; d = json.load(open(p)); d['authored'].reverse(); d['authored'][0]['transform']['translation'][1] += 0.01; json.dump(d, open(p, 'w'))"
timeout 240 build/fuh_tower_defense neuer --skip-scenes --quality standard --level adorf --pick load,wait:5 2>&1 | tee neuer.log
grep -q "from an older version" neuer.log && grep -q "Loaded save game" neuer.log
run --pick load,wait:5,key:i,tip:bag-0,hud:bag-tidy,hud:gear,wait:5,save | tee bag.log
if grep -Eq "not there|Never shown" bag.log; then exit 1; fi
python3 -c "import glob, json; g = json.dumps(json.load(open(glob.glob('saves/*/quick.json')[0]))); assert '\"worn' in g and '\"kind\"' in g"
# Zur Dämmerung ruft die Glocke ihn hinaus.
run --level gruft --pick lair-1,wait:200,key:n,wait:60 | tee cryptdusk.log
grep -q "Native HUD: Dämmerung, Tag 1" cryptdusk.log
# Drachenhöhle unter Syrau: Hin- und Rückweg, der Drache wacht auf und ist besiegbar, die Horde findet durch den Hohlweg.
run --level syrau --pick tower-slot-1,wait:5,gruft,until:Schätze_offen:3000,lair-1,until:Knochenlager_1:_+:4000,lair-2,until:Knochenlager_2:_+:5000,lair-3,until:Drache:_+:6000,wait:20,treppe,until:Kisten_voll:5000,wait:30 | tee cave.log
if grep -Eq "Never shown|Unknown model|^No sound" cave.log; then exit 1; fi
grep -q "Travel: drachenhoehle at ankunft" cave.log
grep -q "Travel: syrau at gruft" cave.log
run --level syrau --pick key:n,wait:5500 | tee syrau.log
grep -Eq "Besiegt: [1-9]" syrau.log
if grep -q "found no way" syrau.log; then exit 1; fi
# Die übrigen Orte der Geschichte: Wilma holt alle Kisten und die Höhle, eine Horde ohne Gegenwehr kommt an, keiner geht durch Burgmauern.
for place in plauen greiz voigtsberg mylau poehl landwuest badelster aschberg; do
  run --level $place --pick chest-1,chest-2,chest-3,until:Kisten_voll:_0:5000,lair-3,until:Höhle:_+:6000,key:n --ticks 8000 | tee $place.log
  if grep -Eq "Never shown|not there|found no way|Unknown model" $place.log; then exit 1; fi
  grep -q "Spawned 21, removed 21" $place.log
  grep -q "NPC steps into water or walls: 0" $place.log
done
# Die Orte der Sagen: dasselbe, und am Ende kommt ihr eigener Anführer (tests/klein: eine Nacht).
for pair in schoeneck:hunter schneckenstein:giant erlbach:prince; do
  place=${pair%%:*}
  run --level $place --pick chest-1,chest-2,chest-3,until:Kisten_voll:_0:5000,lair-3,until:Höhle:_+:6000,key:n --ticks 8000 | tee $place.log
  if grep -Eq "Never shown|not there|found no way|Unknown model|Cannot spawn|^No sound" $place.log; then exit 1; fi
  grep -q "Spawned 18, " $place.log
  grep -q "NPC steps into water or walls: 0" $place.log
  grep -Eq "^Cues:.* ${pair##*:}.comes=1 .*voice.${pair##*:}=" $place.log
done
# Ein geladener Spielstand führt zur selben Nacht.
run --pick tower-slot-1,tower-slot-1,wall-1,wall-1,wait:5,save,key:n,until:Tag_2:9000,save && cp saves/*/quick.json night1.json
run --pick tower-slot-1,tower-slot-1,wall-1,wall-1,wait:5,save && run --pick load,key:n,until:Tag_2:9000,save && cp saves/*/quick.json night2.json
python3 - <<'PY'
import json
a, b = (json.load(open(f"night{n}.json"))["game"] for n in (1, 2))
assert a["values"] == b["values"], (a["values"], b["values"])
assert a["modules"]["native.tower-defense"]["clock"]["day"] == 2
assert all(a["modules"]["native.tower-defense"][k] == b["modules"]["native.tower-defense"][k] for k in ("towers", "walls", "waves", "loot", "journey"))
print("Gleiche Nacht:", a["values"])
PY
run --pick key:n,wait:300,save | tee nosave.log
grep -q "Not saved: Speichern geht nur am Tag" nosave.log
run --pick key:h,go:-40/7,key:n,wait:2250,go:foe --ticks 600 | tee fight.log
grep -Eq "Native HUD: Besiegt: [1-9]" fight.log
python3 -c "import json; b = json.load(open('klein/balance.json')); b['hero'].update(health=2, damage=0.2); json.dump(b, open('weak.json', 'w'))" && mkdir weak && cp -r klein/game.json project.json audio.json levels prefabs quests scenes assets effects texts weak/ && mv weak.json weak/balance.json
timeout 150 build/fuh_tower_defense weak --skip-scenes --quality standard --level adorf --pick key:h,go:-61/2,key:n,until:ist_gefallen:4000 2>&1 | tee fallen.log
if grep -q "Never shown" fallen.log; then exit 1; fi
timeout 150 build/fuh_tower_defense weak --skip-scenes --quality standard --level adorf --pick key:h,go:-61/2,key:n,until:Tag_2:9000,wait:5 2>&1 | tee risen.log
grep -Eq "Native HUD: Wilma 2/2: wartet" risen.log
# Alle Abschnitte zu: Der Held kommt durch sein eigenes Tor hinaus zur Kiste und zurück.
run --pick chest-1,chest-2,until:wartet_auf_Befehle:3600,wall-1,wall-1,wall-2,wall-2,wall-3,wall-3,wall-4,wall-4,wall-5,wall-5,chest-3,until:wartet_auf_Befehle:3600 | tee owngate.log
grep -q "Native HUD: Kisten voll: 0" owngate.log
if grep -q "found no way" owngate.log; then exit 1; fi
# Bauabschnitte: kosten Material, bleiben über Nacht stehen, Bauen nur am Tag.
run --pick wall-1,wall-1,wall-2,wall-2,wall-2 | tee wall.log
grep -q "Native HUD: Abschnitt 2: Zaun, Zu wenig Material" wall.log
run --pick wall-1,wall-1,key:n,wall-1,wall-1 | tee wallnight.log
grep -q "Native HUD: Abschnitt 1: Zaun, Bauen geht nur am Tag" wallnight.log
run --pick chest-1,chest-2,until:wartet_auf_Befehle:3600,wall-2,wall-2,wall-2,key:n,wait:7000,wall-2 | tee wallday.log
grep -q "Native HUD: Tag 2 " wallday.log
grep -q "Native HUD: Abschnitt 2: Steinmauer, gebaut" wallday.log # auf der Palisade vom Vortag
# Vier von fünf Abschnitten zu: Die Horde nimmt die Lücke und lässt die Zäune heil.
F=chest-1,chest-2,until:wartet_auf_Befehle:3600,wall-1,wall-1,wall-2,wall-2,wall-3,wall-3,wall-4,wall-4
run --pick $F,key:n --ticks 7000 | tee gap.log
grep -q "Native HUD: Abschnitt 4: Zaun$" gap.log || grep -q "Native HUD: Abschnitt 4: Zaun, gebaut" gap.log
grep -q "Spawned 8, removed 8" gap.log
grep -q "NPC steps into water or walls: 0" gap.log
test "$(grep "Route preview" gap.log | sort -u | wc -l)" -ge 2 # der Weg ändert sich mit dem Bau
# Reihe geschlossen: Sie schlagen den Zaun ein und kommen durch.
run --pick $F,wall-5,wall-5,key:n,wait:3000 | tee breach.log
grep -Eq "Native HUD: (ANGRIFF auf|DURCHBRUCH bei) Abschnitt" breach.log
run --pick $F,wall-5,wall-5,key:n --ticks 7000 | tee through.log
grep -q "Spawned 8, removed 8" through.log
grep -q "NPC steps into water or walls: 0" through.log
}

teil_mauern() { # Mauern, Fallen, Feuer, Taktiken, weitere Orte
# Palisaden und zwei Türme halten Nacht 1; am Tag wird repariert (Projektkopie mit mehr Material).
P=$(for i in 1 2 3 4 5; do printf "wall-$i,wall-$i,wall-$i,"; done)
timeout 150 build/fuh_tower_defense rich --skip-scenes --quality standard --level adorf --pick tower-slot-1,tower-slot-1,tower-slot-2,tower-slot-2,${P}key:n,wait:7000,wall-1,wall-2,wall-2 2>&1 | tee repair.log
grep -Eq "Native HUD: Besiegt.* Leben 20," repair.log
grep -q "Native HUD: Abschnitt 2: Palisade, repariert" repair.log
# Tor: zu hält es, mit T offen läuft die Horde hindurch und lässt die Mauern stehen.
timeout 150 build/fuh_tower_defense rich --skip-scenes --quality standard --level adorf --pick ${P}wall-3,key:n,key:t --ticks 7000 2>&1 | tee gate.log
grep -q "Native HUD: Abschnitt 3: Eisentor offen" gate.log
grep -q "Spawned 8, removed 8" gate.log
grep -Eq "Native HUD: Besiegt.* Leben 12," gate.log
if grep -q "DURCHBRUCH" gate.log; then exit 1; fi
# Gräben vor der ganzen Reihe lenken zum Tor; niemand läuft durch Wasser, Graben oder Mauer.
G=$(for i in 1 2 4 5; do printf "ditch-$i,ditch-$i,"; done)
timeout 150 build/fuh_tower_defense rich --skip-scenes --quality standard --level adorf --pick ${G}wall-3,wall-3,key:n --ticks 7000 2>&1 | tee ditch.log
grep -q "Spawned 8, removed 8" ditch.log
for log in gate ditch; do grep -q "NPC steps into water or walls: 0" $log.log; done
# Fallen: Der Rollstein überrollt Zombies und zündet zwei Fässer, die Kette lässt drei von sechs Fallen übrig.
X=boulder-1,boulder-1,boulder-2,boulder-2,barrel-1,barrel-1,barrel-2,barrel-2,barrel-3,barrel-3,barrel-4,barrel-4
timeout 150 build/fuh_tower_defense rich --skip-scenes --quality standard --level adorf --pick $X,key:n,wait:1950,boulder-1,wait:300 2>&1 | tee traps.log
grep -q "Native HUD: Rollstein 1: ausgelöst, Fallen scharf: 3" traps.log
grep -Eq "Native HUD: Besiegt: [3-8]" traps.log # das brennende Öl holt sich weitere
# Balkenfalle: mehrmals in einer Nacht, erst nach dem Aufziehen; am nächsten Tag ist sie verbraucht.
B=chest-1,chest-2,until:wartet_auf_Befehle:3600,beam-1,beam-1,key:n,wait:2300,beam-1,wait:60
run --pick $B,beam-1 | tee beam.log
grep -Eq "Native HUD: Balkenfalle 1: wird aufgezogen, noch [1-9]" beam.log
run --pick $B,wait:500,beam-1,wait:560,beam-1,wait:560,beam-1,wait:5000 | tee beams.log
grep -Eq "Native HUD: Besiegt: [4-8]" beams.log
grep -q "Native HUD: Balkenfalle 1: leer, Fallen scharf: 0" beams.log
run --pick key:n,barrel-1 | tee notrap.log
grep -q "Native HUD: Ölfass 1: Bauen geht nur am Tag" notrap.log
# Spielwerte ohne neuen Build ändern: eine Kiste gibt 77 statt 30 Gold. Ein Tippfehler stoppt den Start und nennt die Stelle.
sed -i 's/"chest": {"gold": 30/"chest": {"gold": 77/' rich/balance.json
timeout 150 build/fuh_tower_defense rich --skip-scenes --quality standard --level adorf --pick chest-1,until:wartet_auf_Befehle:3600 2>&1 | tee values.log
grep -q "Native HUD: Kiste: +77 Gold" values.log
sed -i 's/"gold": 77/"gould": 77/' rich/balance.json
if build/fuh_tower_defense rich --ticks 1 > broken.log 2>&1; then exit 1; fi
grep -q "chest.gould: unbekannt" broken.log
# Ohne Türme verloren; zwei Türme ohne Ausbau fallen den Werfern und dem König zum Opfer.
run --pick key:n,wait:7000,key:n,wait:12000 | tee lost.log
grep -q "ist gefallen" lost.log
run --pick $S,key:n,wait:7000,key:n,wait:8000,$Q,key:n,wait:12000 | tee thrown.log
grep -q "ist gefallen" thrown.log
grep -q "Native HUD: Türme: 0" thrown.log
cp klein/balance.json rich/ # der Tippfehler von oben
# Öl und Feuer: Ein Klick zündet den Ölgraben, er brennt aus, am nächsten Tag ist er wieder voll.
O=ditch-2,ditch-2,ditch-2,ditch-4,ditch-4,ditch-4
timeout 400 build/fuh_tower_defense rich --skip-scenes --quality standard --level adorf --pick $O,key:n,wait:900,ditch-2,until:Feuer:_1_brennen:60,until:Feuer:_0_brennen:1200,ditch-2,wait:5,until:Tag_2:9000,key:n,wait:900,ditch-2,ditch-4,until:3_gez:60 2>&1 | tee fire.log
if grep -Eq "Never shown|Unknown model|^No sound" fire.log; then exit 1; fi
grep -Eq "^Cues:.* fire.burn=[1-9].* fire.light=3" fire.log
# Markneukirchen: Neben Riesengeige und Pavillon sind die Reihen dicht, die Kapelle spielt, der Tubist schießt.
for row in 0 5; do
  Y=$(for i in 1 2 3 4 5; do printf "wall-$((i + row)),wall-$((i + row)),wall-$((i + row)),"; done)
  timeout 400 build/fuh_tower_defense rich --skip-scenes --quality standard --level markneukirchen --pick ${Y}key:n,wait:4500 2>&1 | tee market.log
  grep -Eq "durchgebrochen: 0" market.log
  grep -Eq "^Cues:.* strike=[1-9]" market.log
done
timeout 400 build/fuh_tower_defense rich --skip-scenes --quality standard --level markneukirchen --pick chest-1,chest-2,chest-3,until:Kisten_voll:_0:5000,tower-slot-1,tower-slot-1,tower-slot-1,tower-slot-2,tower-slot-2,tower-slot-3,tower-slot-3,key:n,until:Tag_2:9000,key:n,until:Tag_3:9000 2>&1 | tee band.log
if grep -Eq "Never shown|found no way|Unknown model|^No sound" band.log; then exit 1; fi
grep -Eq "^Cues:.* hit.sound-hit=[1-9].* shot.sound-shot=[1-9].* voice.drummer=[1-9].* voice.fiddler=[1-9]" band.log
grep -q "^Track: tag" band.log
# Drei Taktiken gewinnen: ausgebaute Armbrüste, Katapult mit Frost, dasselbe hinter Zäunen mit den meisten Leben.
run --pick $C,$T1,$K,key:n,until:Tag_2:9000,$C,$K,$T3,key:n,until:Tag_3:9000,$Q,$C,$T1,$T4,$K,key:n,wait:12000 | tee won.log
grep -q "ist gehalten" won.log
run --pick $C,key:b,key:b,$K,tower-slot-4,key:b,tower-slot-4,key:n,until:Tag_2:9000,$C,$K,key:n,until:Tag_3:9000,$Q,$C,$K,$T4 | tee built.log
grep -q "Native HUD: Ausgebaut. Frost Stufe 2" built.log
run --pick $C,key:b,key:b,$K,tower-slot-4,key:b,tower-slot-4,key:n,until:Tag_2:9000,$C,$K,key:n,until:Tag_3:9000,$Q,$C,$K,$T4,key:n,wait:12000 | tee tactic.log
grep -q "ist gehalten" tactic.log
grep -q "Spawned 42, removed 42" tactic.log # 36 und sechs, die der König ruft
run --pick $C,$F,key:b,$K,tower-slot-4,key:b,tower-slot-4,key:n,until:Tag_2:9000,$C,$F,$K,key:n,until:Tag_3:9000,$Q,$C,$F,$K,$T4,key:n,wait:13000 | tee walls.log
grep -q "ist gehalten" walls.log
# Am Tag ist das Mana voll.
run --pick $M,$K | tee mana.log
grep -q "Native HUD: Türme: 1, Mana 100/100" mana.log
for log in won tactic walls; do grep -q "NPC steps into water or walls: 0" $log.log; done
# Zweites Level Osterburg: ohne Türme brechen acht durch, der Rollstein trifft auf der Auffahrt.
run --level osterburg --pick key:n --ticks 7000 | tee weida.log
grep -q "Spawned 8, removed 8" weida.log
grep -Eq "Native HUD: Besiegt.* Leben 12," weida.log
run --level osterburg --pick chest-1,chest-2,until:wartet_auf_Befehle:3600,boulder-1,boulder-1,key:n,wait:1400,boulder-1,wait:420 | tee weidastone.log
grep -Eq "Native HUD: Besiegt: [2-9]" weidastone.log
grep -q "NPC steps into water or walls: 0" weida.log
# Drittes Level Elsterberg: der Weg knickt im Hof ab.
run --level elsterberg --pick key:n --ticks 7000 | tee elster.log
grep -q "Spawned 8, removed 8" elster.log
run --level elsterberg --pick chest-1,chest-2,until:wartet_auf_Befehle:3600,boulder-1,boulder-1,key:n,wait:1300,boulder-1,wait:300 | tee elsterstone.log
grep -Eq "Native HUD: Besiegt: [2-9]" elsterstone.log
grep -q "NPC steps into water or walls: 0" elster.log
# Skillbaum: Die erste Nacht gibt genau einen Punkt.
run --pick $S,key:n,wait:7000,key:k,key:l | tee skill.log
grep -q "Native HUD: Gelernt. Schaden 1/3" skill.log
run --pick $S,key:n,wait:7000,key:k,key:l,key:l | tee poor.log
grep -q "Native HUD: Zu wenig Punkte. Schaden 1/3" poor.log
# Alle Gegner haben eigene Modelle, nicht die Standardfigur der Engine.
grep -q "Model runner:" won.log
grep -q "Model tank-death:" won.log
grep -q "Model king:" won.log
grep -q "Model thrower-attack:" won.log
if grep -Eq "Unknown model|Cannot" won.log; then exit 1; fi
}

teil_horden() { # Fünf Nächte mit den echten Werten
# Fünf Nächte mit den echten Werten: 72 bis 386 Gegner. Ohne Türme ist in Nacht 1 Schluss, zwei Türme reichen nicht, vier
# ausgebaute Armbrüste allein auch nicht. Der normale KI-Spieler hält Adorf, Osterburg und Markneukirchen. Ein Fass mitten im Pulk räumt mindestens acht ab.
n() { echo "key:n,$P,until:Tag_$1:16000"; }
f() { echo "key:n,wait:2400,barrel-1,wait:900,barrel-2,wait:600,boulder-1,$P,$P,$1"; }
P=until:Wut_150/150:7000,hud:power-arrows
D=barrel-1,barrel-1,barrel-2,barrel-2,boulder-1,boulder-1
N=key:n,until:Tag
horde --pick key:n,wait:16000 | tee horde0.log
grep -q "ist gefallen" horde0.log
grep -q "Native HUD: Nacht 1 " horde0.log
horde --pick $T1,$K,${N}_2:16000,${N}_3:16000,$Q,${N}_4:16000,key:n,wait:16000 | tee horde1.log
grep -q "ist gefallen" horde1.log
horde --pick $C,$T1,$K,${N}_2:16000,$C,$K,$T3,${N}_3:16000,$Q,$C,$T1,$T4,$K,${N}_4:16000,$C,$T3,$T4,$T1,${N}_5:16000,$C,$T1,$K,$T3,$T4,key:n,wait:30000 | tee horde2.log
grep -q "ist gefallen" horde2.log
ki() { VOGT_KI=normal VOGT_KI_SAAT=1 horde --level $1 --pick until:KI_fertig:100000,until:KI_fertig:100000; }
ki adorf | tee horde3.log
ki osterburg | tee horde4.log
ki markneukirchen | tee horde5.log
for n in 3 4 5; do grep -q "ist gehalten" horde$n.log; grep -q "NPC steps into water or walls: 0" horde$n.log; done
grep -Eq "Spawned 1[01][0-9][0-9], removed 1" horde3.log # alle fünf Nächte zusammen
}

teil_rest() { # Magie, Ausbau, Superkräfte, freies Bauen, Geschichte, Hordensturm
# Magie mit Wilma draußen: Sie schaltet in Nacht 2 das Zombie-Katapult aus.
H=wait:4200,key:h,go:-66/-18
horde --pick $C,$T1,tower-slot-2,$M,tower-slot-2,key:n,$H,until:Tag_2:14000,key:b,$C,$K,key:n,$H,until:Tag_3:14000,wait:10 | tee horde6.log
grep -Eq "^Cues:.* death.siege=1" horde6.log
grep -Eq "^Cues:.* shot.magic-shot=[1-9]" horde6.log
# Bauplan: Die Höhle bei Adorf gibt die Salve frei; vorher geht Stufe 4 nicht. Fünf Schützen schießen, der Spielstand behält Plan und Richtung.
ausbau() { XDG_DATA_HOME="$PWD/saves-turm" timeout 200 build/fuh_tower_defense voll --skip-scenes --quality standard --level adorf --pick "$1" 2>&1; }
U=tower-slot-3,wait:1500,tower-slot-3,wait:1500,tower-slot-3,wait:1800,tower-slot-3,wait:5 # jede Stufe erst fertig bauen
mkdir voll && cp -r project.json audio.json balance.json levels prefabs quests scenes assets effects texts voll/ && cp rich/game.json voll/
python3 -c "import json; g = json.load(open('rich/game.json')); [v.update(initial=5000) for v in g['variables'] if v['id'] == 'gold']; json.dump(g, open('voll/game.json', 'w'))"
ausbau $U,hud:upgrade-0,wait:5 | tee plan1.log
grep -q "HUD button upgrade-0: disabled" plan1.log
ausbau lair-3,until:Baupläne_1/4:6000,key:b,$U,wait:1800,hud:upgrade-0,wait:2000,hud:upgrade,wait:5,save,wait:5 | tee plan2.log
grep -q "Native HUD: Ausgebaut. Armbrust fertig ausgebaut" plan2.log
grep -q "Model tower-5:" plan2.log
ausbau load,wait:5,key:n,wait:4500 | tee plan3.log
grep -Eq "^Cues:.* shot.archer-shot=[1-9][0-9]" plan3.log
grep -q "Baupläne 1/4" plan3.log
# Wut und Boni: Mit kleiner Leiste zünden alle drei Superkräfte, Wilma holt einen Bonus; im Tutorial gibt es beides nicht.
mkdir wut && cp -r project.json audio.json levels prefabs quests scenes assets effects texts wut/ && cp rich/game.json wut/
python3 -c "import json; b = json.load(open('balance.json')); b['rage']['need'] = 3; b['bonus']['every'] = 2; json.dump(b, open('wut/balance.json', 'w'))"
wut() { timeout 200 build/fuh_tower_defense wut --skip-scenes --quality standard --level adorf --pick "$1" 2>&1; }
wut tower-slot-2,hud:tower-0,key:n,until:Wut_3/3:6000,hud:power-valkyries,wait:320,until:Wut_3/3:4000,hud:power-roller,wait:520,until:Wut_3/3:4000,hud:power-arrows,wait:60 | tee wut1.log
test "$(grep -c "HUD button power-.*: pressed" wut1.log)" = 3
grep -Eq "^Cues:.* hit.hail-hit=[1-9].* hit.valkyrie-hit=[1-9].* power.arrows=1 power.roller=1 power.valkyries=1" wut1.log
grep -q "Superkräfte 3 (Pfeilhagel)" wut1.log
wut tower-slot-2,hud:tower-0,key:n,until:Boni_0/1:6000,hud:fetch,until:Boni_1/:3000 | tee wut2.log
grep -Eq "^Cues:.* bonus.drops=[1-9].* bonus.taken=[1-9]" wut2.log
if grep -E "Unknown model|not there|Never shown" wut?.log; then exit 1; fi
timeout 200 build/fuh_tower_defense wut --quality standard --level milmesgrund --pick wait:3,scene:skip,wait:200 2>&1 | tee wut3.log
if grep -q "Wut [0-9]" wut3.log; then exit 1; fi
# Zombie-Katapult allein: bewirft den Turm von außerhalb seiner Reichweite und schleudert Zombies; Wilma schaltet es aus.
mkdir belagert && cp -r project.json audio.json levels prefabs quests scenes assets effects texts belagert/ && cp rich/game.json belagert/
python3 -c "import json; b = json.load(open('balance.json')); b['nights'][0] = [{'at': 0, 'siege': 1}]; json.dump(b, open('belagert/balance.json', 'w'))"
siege() { timeout 150 build/fuh_tower_defense belagert --skip-scenes --quality standard --level adorf --pick "$1" 2>&1; }
siege $T1,key:n,wait:9000 | tee siege1.log
grep -Eq "^Cues:.* shot.siege-zombie=5 siege.comes=1 struck.tower=5" siege1.log # zehn Würfe, dann rollt es vor
siege $T1,key:h,go:-60/0,wait:1500,key:n,wait:2400,go:-70/-26,wait:2600 | tee siege2.log
grep -Eq "^Cues:.* death.siege=1" siege2.log
grep -q "Native HUD: Türme: 1" siege2.log
if grep -E "Cannot (spawn|remove)|Unknown model" siege?.log; then exit 1; fi
if grep -hE "Cannot (spawn|remove)" horde?.log; then exit 1; fi
timeout 150 build/fuh_tower_defense voll --skip-scenes --quality standard --level adorf --pick barrel-3,barrel-3,barrel-4,barrel-4,key:n,wait:2690,barrel-3,wait:90 2>&1 | tee blast.log
grep -Eq "Native HUD: Besiegt: (8|9|[1-9][0-9])" blast.log
# Freies Bauen: Türme und Fallen neben den Bauplätzen, belegter Boden abgelehnt, höchstens acht Türme, Speichern und Laden, eine Nacht damit.
python3 -c "import json; g = json.load(open('voll/game.json')); [v.update(initial=9000) for v in g['variables'] if v['id'] == 'gold']; json.dump(g, open('voll/game.json', 'w'))"
setzen() { FUHGAME_SAVE_DIR=$PWD/frei timeout 200 build/fuh_tower_defense voll --skip-scenes --quality standard --level adorf --pick "$1" 2>&1; }
A=hud:tower-0,site:-50/12,site:-50/12,site:-40/14,site:-46/18,site:-52/20,site:-58/20,site:-74/12,site:-74/2,site:-80/10,site:-80/2
setzen $A,hud:group-1,hud:place-beam,key:r,site:-70/20,wait:3,hud:place-stop,save | tee frei1.log
test "$(grep -c "does not fit" frei1.log)" -eq 1
grep -q "Native HUD: Türme: 8" frei1.log
setzen hud:tower-0,site:-59/-32,site:-49/-35,site:-56/24,site:-40/-38,hud:group-1,hud:place-barrel,site:-59/-32 | tee haus.log # an und in Häusern
if grep "Placed at" haus.log | grep -vq "does not fit"; then exit 1; fi
setzen load,wait:5 | tee frei2.log
grep -q "Native HUD: Türme: 8" frei2.log
grep -q "Native HUD: frei gebaut: 9" frei2.log
setzen hud:tower-0,site:-50/12,site:-74/2,site:-74/12,hud:group-1,hud:place-boulder,site:-40/14,hud:place-stop,key:n,wait:1950,boulder-3,until:Tag_2:9000,wait:10 | tee frei3.log
grep -q "Native HUD: frei gebaut: 3" frei3.log # der Rollstein ist verbraucht, sein Platz wieder frei
grep -q "Native HUD: Türme: 3" frei3.log
grep -q "NPC steps into water or walls: 0" frei3.log
# Mauern ziehen: vier Stücke, eines wird Tor, die Reihe wird ausgebaut, eines abgerissen, eines geht nicht durchs Haus; Speichern und Laden.
Z=hud:group-2,hud:place-wall,site:-74/14,site:-50/13,hud:place-stop
setzen $Z,hud:place-gate,wall-12,wait:5,hud:place-stop,save,wait:900,wall-13,hud:row,wait:3,wall-11,hud:remove,wait:300 | tee ziehen1.log
grep -q "Native HUD: frei gebaut: 3" ziehen1.log
grep -Eq "^Cues:.* build.fence=1 build.gate=1 build.palisade=1" ziehen1.log
setzen load,wait:5 | tee ziehen2.log
grep -q "Native HUD: Abschnitte gebaut: 4 von 22" ziehen2.log
setzen hud:group-2,hud:place-wall,site:-55/20,site:-55/40 | tee ziehen3.log
grep -q "Native HUD: Abschnitte gebaut: 1 von 19" ziehen3.log
# Der gezogene Graben schließt die Lücke in der Reihe: Die Horde bleibt nicht stehen und läuft durch keinen Graben.
setzen hud:group-2,hud:place-ditch,site:-33.6/4.1,site:-32.1/10.9,hud:place-stop,ditch-1,ditch-1,ditch-2,ditch-2,ditch-4,ditch-4,ditch-5,ditch-5,key:n,until:ist_gefallen:14000 | tee ziehen4.log
if grep -q "Never shown" ziehen4.log; then exit 1; fi
grep -q "NPC steps into water or walls: 0" ziehen4.log
# Die Geschichte: Stumpf des Moosmanns, Nacht der Glocke, Finale mit beiden Enden.
# Adorf inszeniert: Die Ankunft läuft ganz durch, in der letzten Nacht tritt der gekrönte Tote auf. Alles steht in den Leveln, nichts fehlt.
mkdir kino && cp -r klein/balance.json project.json audio.json levels prefabs quests scenes assets effects texts kino/
python3 -c "import json; g = json.load(open('klein/game.json')); [v.update(initial=3000) for v in g['variables'] if v['id'] == 'gold']; json.dump(g, open('kino/game.json', 'w'))"
T=$(for i in 1 2 3 4 5; do printf "tower-slot-$i,tower-slot-$i,tower-slot-$i,"; done)
timeout 400 build/fuh_tower_defense kino --quality standard --level adorf --pick wait:5,scene::4400,wait:5,${T}key:n,until:Tag_2:9000,key:n,until:Tag_3:9000,$Q,key:n,wait:640,scene::600,scene:skip,wait:5,until:Adorf_ist_gehalten:12000,wait:60,scene::3100 2>&1 | tee szenen.log
for film in adorf-ankunft adorf-gekroenter adorf-aufbruch; do grep -q "^Cinematic over: $film" szenen.log; done
if grep -q "Never shown" szenen.log; then exit 1; fi
if grep -E "^Cinematic .*:.*(missing|no |is not there)" szenen.log; then exit 1; fi
story() { FUHGAME_SAVE_DIR=$PWD/geschichte timeout 300 build/fuh_tower_defense klein --skip-scenes --quality standard --level "$1" --pick "$2" 2>&1; }
HELD='"adorf": 1, "syrau": 1, "osterburg": 1, "elsterberg": 1, "markneukirchen": 1'
PARTS='"parts": {"kloeppel": 1, "erz": 1, "krone": 1, "form": 1, "ton": 1}'
story adorf stumpf,until:Stümpfe_1:3000,hud:story-skip,wait:5,save | tee moos.log
grep -Eq "^Cues:.* moss.mark=1" moos.log
python3 tests/spielstand.py geschichte "{\"journey\": {\"held\": {$HELD}, \"visited\": {$HELD}}, \"story\": {$PARTS}, \"clock\": {\"day\": 3}, \"waves\": {\"day\": 3, \"nights\": 3}}"
story adorf load,wait:30,hud:cast,until:Szene_nacht-der-glocke:12000 | tee glocke.log
if grep -Eq "Never shown|not there" glocke.log; then exit 1; fi
grep -Eq "^Cues:.* bell.ring=1 .*king.comes=1 .*story.board=1" glocke.log
grep -q "Glocke gegossen" glocke.log
story plauen wait:30,save > /dev/null
python3 tests/spielstand.py geschichte "{\"journey\": {\"bell\": 1, \"held\": {$HELD}, \"visited\": {$HELD, \"plauen\": 1}}, \"story\": {$PARTS, \"stumps\": {\"adorf\": 1, \"greiz\": 1, \"syrau\": 1}}, \"clock\": {\"day\": 3}, \"waves\": {\"day\": 2, \"nights\": 2, \"lives\": 40}}"
story plauen load,wait:30,key:n,wait:1500,hud:bell,until:Szene_enthuellung:16000,save | tee finale.log
if grep -Eq "Never shown|not there" finale.log; then exit 1; fi
grep -Eq "^Cues:.* bell.ring=3 .*king.comes=1 .*moss.vines=[1-9]" finale.log
SKIP=hud:story-skip,wait:5
story plauen load,wait:5,$SKIP,hud:ending-release,wait:5,$SKIP,$SKIP,hud:story-on,wait:5 | tee ende1.log
if grep -Eq "not there|Game won" ende1.log; then exit 1; fi
grep -q "Ende release" ende1.log
story plauen load,wait:5,$SKIP,hud:ending-horn,wait:5,$SKIP,$SKIP,hud:story-end,wait:5 | tee ende2.log
grep -q "Game won" ende2.log
# Endlosmodus: eigener Spielstand, Belohnung nach der Fürstennacht, Ende mit Rekord, noch einmal.
sturm() { FUHGAME_SAVE_DIR=$PWD/sturm timeout 300 build/fuh_tower_defense klein --skip-scenes --quality standard --mode hordensturm --level adorf --pick "$1" 2>&1; }
sturm wait:20,hud:sturm-grade-0,wait:20,save | tee sturm1.log
grep -q "Hordensturm: Normal, überstanden 0" sturm1.log
test ! -e sturm/*/quick.json # die Kampagne bleibt unberührt
python3 tests/spielstand.py sturm '{"waves": {"lives": 100}}' quick-hordensturm
sturm load,wait:5,key:n,until:Tag_2:9000,key:n,until:Belohnung:12000,wait:5,hud:sturm-lives,wait:5,save | tee sturm2.log
if grep -Eq "Never shown|not there" sturm2.log; then exit 1; fi
grep -q "überstanden 2" sturm2.log
sturm wait:20,hud:sturm-grade-0,wait:20,key:n,until:Nacht_1:2000,until:Tag_2:9000 | tee mut.log
grep -q "Spawned 9, removed 9" mut.log # Mutprobe: vier und fünf
python3 tests/spielstand.py sturm '{"waves": {"lives": 1}}' quick-hordensturm
sturm load,wait:5,key:n,until:vorbei:9000,wait:5,hud:sturm-again,wait:30 | tee sturm3.log
grep -q "Once more" sturm3.log
grep -q "Hordensturm: Schwierigkeit wählen" sturm3.log
python3 -c "import glob, json; assert json.load(open(glob.glob('sturm/*/sturm-rekorde.json')[0]))['adorf-0']['nights'] == 2"
}

declare -F "teil_$teil" > /dev/null || { echo "Unbekannter Teil $teil" >&2; exit 2; }
"teil_$teil"
echo "Spielprobe $teil: alles in Ordnung"
