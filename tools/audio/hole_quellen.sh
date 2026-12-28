#!/bin/sh
# Holt die freien Aufnahmen (CC0) im festgehaltenen Stand nach FUH_KLANGQUELLEN, sonst ../klangquellen. Rund 2,5 GB, einmalig.
# Nur wer Klänge neu bauen will, braucht das; das Spiel selbst enthält alles.
set -eu
root=$(cd "$(dirname "$0")/../.." && pwd)
target=${FUH_KLANGQUELLEN:-"$root/../klangquellen"}
mkdir -p "$target"

# hole <Ordner> <Repo> <Stand> [Pfade...]
hole() {
    name=$1 url=https://github.com/$2 commit=$3
    shift 3
    [ -d "$target/$name/.git" ] || git clone -q --filter=blob:none --no-checkout "$url" "$target/$name"
    if [ $# -gt 0 ]; then
        git -C "$target/$name" config core.sparseCheckout true
        mkdir -p "$target/$name/.git/info"
        printf '%s\n' "$@" > "$target/$name/.git/info/sparse-checkout"
    fi
    git -C "$target/$name" cat-file -e "$commit^{commit}" 2>/dev/null || git -C "$target/$name" fetch -q --depth 1 origin "$commit"
    git -C "$target/$name" checkout -q "$commit"
    echo "$name: fertig"
}

hole CC0-Public-Domain-Sounds lavenderdotpet/CC0-Public-Domain-Sounds f2b6264f9ab89fabc266914c3654685d68c5a39b '/LICENSE' '/100-*' '/25-*' '/30-cc0-sfx-loops' '/40-*' '/75-*' '/80-*' '/Micro Pack - Organic Wooshes' '/Micro Pack - Kitchen Knives' '/Micro Pack - MadameBerry - Stream Noises' '/bb - Japanese*' '/bb - Books*' '/bb - Bottle*' '/bb - Toolbox*' '/bb - Smol*' '/bb - Novice Cello*' '/bb - Slide*' '/kenney_impactsounds' '/kenney_rpgaudio' '/metal_interactions' '/beast_or_animal' '/angerdog' '/MissLavs Sounds' '/Maximiliano-Stradex-Ambient' '/kenney_casinoaudio'
hole opengameart-sound-effect-10 zuujis-cc0/opengameart-sound-effect-10 538d3bddc49aa1df623de928267b7c7bcdfad7a6 '/README.md' '/LICENSE' '/female-rpg-voice-starter-pack' '/female-warrior-cheer' '/zombie-skeleton-monster-voice-effects' '/undead-moans' '/zombie-moans' '/hungry-ghoul' '/big-scary-troll-sounds' '/monster-snarls' '/monster-5' '/ogazuhl-sound-effects' '/ghostmonster-sounds' '/death-sounds-0' '/hurt-death-sound-effect-for-character' '/creepy-incoherent-chanting' '/steampunk-fantasy-voices' '/dialog-vocal-samples' '/shop-owner-voice' '/ambient-bird-sounds' '/crow-caw' '/horse-trotting' '/fast-hammer-sfx' '/wind-whoosh-loop' '/water-drops' '/catching-fire' '/breathing-tired' '/thwack-sounds' '/scrapes' '/sea-and-river-wave-sounds' '/witch-cackle' '/evil-laugh' '/jahrmarkt-athmo' '/steps-in-wood-floor' '/some-animal-noise' '/yak-imitation' '/old-man-cough' '/tiny-vicious-creature' '/202-more-sound-effects' '/sound-effects-pack' '/voice-clip-packs-for-visual-novels-and-rpgs' '/baoding-balls' '/dynamite-sound-effect' '/open-chest-sfx' '/attack-of-the-enormous-mutant-badgers-sound-effects' '/mutant-frog'
hole VCSL sgossner/VCSL 7f9e4b50cf48d03092cbcb8091c77bc67cd81409 '/LICENSE*' '/README*' '/Aerophones/Edge-blown Aerophones/Baroque*' '/Aerophones/Lip Aerophones/Didgeridoo' '/Aerophones/Edge-blown Aerophones/Renaissance Organ/8*' '/Chordophones/Zithers/Psaltery, Bowed and Plucked' '/Chordophones/Zithers/Harpsichord, English/Sustains/Lute' '/Chordophones/Composite Chordophones/Folk Harp' '/Idiophones/Friction Idiophones/Wine Glasses/Sustains' '/Idiophones/Struck Idiophones/Tubular Bells 1' '/Idiophones/Struck Idiophones/Anvil' '/Idiophones/Struck Idiophones/Gong 1' '/Idiophones/Struck Idiophones/Gong 2' '/Idiophones/Struck Idiophones/Hand Bells, Nepalese' '/Idiophones/Struck Idiophones/Ratchet' '/Idiophones/Struck Idiophones/Sleigh Bells' '/Idiophones/Struck Idiophones/Tambourine 1' '/Idiophones/Struck Idiophones/Suspended Cymbal 1' '/Idiophones/Struck Idiophones/Slit Drum' '/Idiophones/Struck Idiophones/Woodblock' '/Idiophones/Struck Idiophones/Bell Tree' '/Idiophones/Struck Idiophones/Brake Drum' '/Membranophones/Struck Membranophones/Frame Drum' '/Membranophones/Struck Membranophones/Bass Drum 1' '/Membranophones/Struck Membranophones/Snare Drum, Rope Tension' '/Membranophones/Struck Membranophones/Timpani 1' '/Membranophones/Struck Membranophones/Tom 1' '/Membranophones/Struck Membranophones/Darbuka' '/Membranophones/Other Membranophones'
hole VSCO-2-CE sgossner/VSCO-2-CE 52ceb8232052f43e60090dbdccc6eff7d0252ac2 '/LICENSE' '/Brass/F Horn' '/Brass/Tenor Trombone/sus' '/Brass/Tuba' '/Strings/Solo Violin' '/Strings/Cello Section/susvib' '/Strings/Cello Section/spic' '/Strings/Cello Section/trem' '/Strings/Solo Contrabass/SusVib' '/Strings/Solo Contrabass/Spic' '/Strings/Viola Section/susvib' '/Strings/Violin Section/susVib' '/Strings/Violin Section/Trem' '/Strings/Violin Section/Spic' '/Strings/Harp'
hole freepats-guitar freepats/spanish-classical-guitar 6f4eb1b092acc88f5448cea1a0001bd07b971af8
hole lullo Tahaknd/lullo de48175908460aea6495b0b6d689f8f99c14fc03 '/SOUND_LICENSES.md' '/Lullo/Resources/Sounds'
hole Terrarium BrenoBertucci/Terrarium aadc04b5cba78c555f367887a6ecfddae8224f93 '/assets/audio'
hole Unciv yairm210/Unciv 2df2217cb65195e6ab2f32c601c6b521da4f74c3 '/docs/Credits.md' '/android/assets/sounds'
hole bazibo MWest2020/bazibo 737ec56b29b06b51170217b738ec7af83c602a41 '/docs/reference/sound-credits.md' '/web/games/geluiden/sounds'
hole Animal-Sounds DJWoodZ/Animal-Sounds 0fd2848e54f6278c47ed7592e7ff90488e3a6e87 '/README.md' '/src/sounds'
hole phonix ajanec01/phonix 0c2c7d3eb51546d63596b3001567f0785a6f63a5 '/AUDIO_CREDITS.md' '/assets/sounds'
