// Gegenstände für Wilma: Plätze, Werte, Grundtypen, Einzelstücke, Sets und Funde. Reine Rechnung ohne Engine, geprüft in
// tests/growth_test.cpp. Zahlen kommen aus balance.json ("gear"), hier stehen nur Anteile davon.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "texts.hpp"

namespace towerdefense {

/// Die ersten drei gab es schon in alten Spielständen: Reihenfolge nicht ändern.
enum GearSlot { WeaponGear, ArmourGear, BagGear, ShieldGear, HeadGear, HandGear, FootGear, AmuletGear, gearSlots };
constexpr std::array<Word, gearSlots> slotNames{"slot.weapon", "slot.armour", "slot.bag", "slot.shield", "slot.head", "slot.hand", "slot.foot", "slot.amulet"};

/// Leben, Erholung je Treffer in Punkten, alles andere als Anteil. Die ersten fünf wie in alten Spielständen.
enum GearStat { DamageStat, HealthStat, ArmourStat, SpeedStat, LootStat, PaceStat, ReadyStat, RestStat, LeechStat, RageStat, gearStats };
constexpr std::array<Word, gearStats> statNames{"stat.damage", "stat.health", "stat.armour", "stat.speed", "stat.loot", "stat.pace", "stat.ready", "stat.rest", "stat.leech", "stat.rage"};
/// So heißen sie in balance.json.
constexpr std::array<const char*, gearStats> statKeys{"damage", "health", "armour", "speed", "loot", "pace", "ready", "rest", "leech", "rage"};
/// Beiname nach der stärksten Zusatzeigenschaft.
constexpr std::array<Word, gearStats> statEpithets{"epithet.damage", "epithet.health", "epithet.armour", "epithet.speed", "epithet.loot", "epithet.pace", "epithet.ready", "epithet.rest", "epithet.leech", "epithet.rage"};

enum Rarity { Common, Rare, Epic, Unique, rarities };
constexpr std::array<Word, rarities> rarityNames{"rarity.common", "rarity.rare", "rarity.epic", "rarity.unique"};

/// Wirkungen, die es nur auf Einzelstücken und vollen Sets gibt.
enum GearPower { NoPower, WhirlPower, SparkPower, RisePower, StormPower, FlamePower, BerserkPower, HarvestPower, DwarfPower, gearPowers };
struct GearPowerKind { Word name, text; };
constexpr std::array<GearPowerKind, gearPowers> powerKindsOfGear{{
    {"", ""},
    {"gearpower.whirl", "gearpower.whirl.text"},
    {"gearpower.spark", "gearpower.spark.text"},
    {"gearpower.rise", "gearpower.rise.text"},
    {"gearpower.storm", "gearpower.storm.text"},
    {"gearpower.flame", "gearpower.flame.text"},
    {"gearpower.berserk", "gearpower.berserk.text"},
    {"gearpower.harvest", "gearpower.harvest.text"},
    {"gearpower.dwarf", "gearpower.dwarf.text"}}};

struct Share { int stat = -1; float share = 0.f; };
/// Grundtyp: was er immer kann (Anteil am Tabellenwert) und was er kostet (negativ, wächst nicht mit der Seltenheit).
struct GearKind {
    const char* id; ///< Bild `item-<id>`
    Word name, fine; ///< Übersetzungsschlüssel für Grundtyp und epische Fassung
    GearSlot slot;
    int w, h;                     ///< Fächer in der Tasche
    std::array<Share, 3> stats;
};
inline constexpr std::array<GearKind, 25> gearKinds{{
    // Waffen: ausgewogen, langsam und schwer, schnell, für Fähigkeiten
    {"sword", "item.sword", "item.sword.fine", WeaponGear, 2, 2, {{{DamageStat, 1.f}, {PaceStat, .3f}, {}}}},
    {"axe", "item.axe", "item.axe.fine", WeaponGear, 2, 2, {{{DamageStat, 1.7f}, {PaceStat, -1.6f}, {}}}},
    {"dagger", "item.dagger", "item.dagger.fine", WeaponGear, 1, 2, {{{DamageStat, .35f}, {PaceStat, 1.4f}, {}}}},
    {"hammer", "item.hammer", "item.hammer.fine", WeaponGear, 2, 2, {{{DamageStat, 1.4f}, {ArmourStat, .8f}, {SpeedStat, -1.6f}}}},
    {"staff", "item.staff", "item.staff.fine", WeaponGear, 1, 3, {{{DamageStat, .5f}, {ReadyStat, 1.8f}, {}}}},
    // Zweite Hand
    {"round-shield", "item.round-shield", "item.round-shield.fine", ShieldGear, 2, 2, {{{ArmourStat, 1.2f}, {}, {}}}},
    {"tower-shield", "item.tower-shield", "item.tower-shield.fine", ShieldGear, 2, 3, {{{ArmourStat, 2.f}, {HealthStat, .5f}, {SpeedStat, -1.5f}}}},
    {"parry", "item.parry", "item.parry.fine", ShieldGear, 1, 2, {{{DamageStat, .6f}, {PaceStat, .7f}, {ArmourStat, -.7f}}}},
    // Kopf
    {"cap", "item.cap", "item.cap.fine", HeadGear, 1, 1, {{{HealthStat, .8f}, {PaceStat, .3f}, {}}}},
    {"helm", "item.helm", "item.helm.fine", HeadGear, 2, 2, {{{HealthStat, 1.f}, {ArmourStat, 1.f}, {PaceStat, -1.f}}}},
    {"wings", "item.wings", "item.wings.fine", HeadGear, 2, 2, {{{HealthStat, .5f}, {SpeedStat, .7f}, {RageStat, .4f}}}},
    // Brust
    {"mail", "item.mail", "item.mail.fine", ArmourGear, 2, 2, {{{HealthStat, 1.2f}, {ArmourStat, 1.f}, {}}}},
    {"plate", "item.plate", "item.plate.fine", ArmourGear, 2, 3, {{{HealthStat, 1.8f}, {ArmourStat, 1.8f}, {SpeedStat, -2.f}}}},
    {"fur", "item.fur", "item.fur.fine", ArmourGear, 2, 2, {{{HealthStat, 1.2f}, {RestStat, 1.f}, {SpeedStat, .4f}}}},
    // Hände
    {"gloves", "item.gloves", "item.gloves.fine", HandGear, 1, 1, {{{PaceStat, 1.f}, {}, {}}}},
    {"gauntlets", "item.gauntlets", "item.gauntlets.fine", HandGear, 2, 2, {{{DamageStat, .5f}, {ArmourStat, .8f}, {PaceStat, -.8f}}}},
    {"thief", "item.thief", "item.thief.fine", HandGear, 1, 1, {{{LootStat, .6f}, {PaceStat, .4f}, {}}}},
    // Füße
    {"boots", "item.boots", "item.boots.fine", FootGear, 1, 2, {{{SpeedStat, 1.f}, {}, {}}}},
    {"greaves", "item.greaves", "item.greaves.fine", FootGear, 2, 2, {{{ArmourStat, 1.f}, {HealthStat, .5f}, {SpeedStat, -1.2f}}}},
    // Amulett
    {"rune", "item.rune", "item.rune.fine", AmuletGear, 1, 1, {{{ReadyStat, 1.f}, {}, {}}}},
    {"amber", "item.amber", "item.amber.fine", AmuletGear, 1, 1, {{{HealthStat, .8f}, {RestStat, .7f}, {}}}},
    {"fang", "item.fang", "item.fang.fine", AmuletGear, 1, 1, {{{LeechStat, 1.f}, {DamageStat, .3f}, {HealthStat, -1.f}}}},
    {"eye", "item.eye", "item.eye.fine", AmuletGear, 1, 1, {{{RageStat, 1.f}, {}, {}}}},
    // Tasche
    {"pouch", "item.pouch", "item.pouch.fine", BagGear, 1, 1, {{{LootStat, 1.f}, {}, {}}}},
    {"flask", "item.flask", "item.flask.fine", BagGear, 2, 1, {{{RestStat, 1.f}, {LootStat, .3f}, {HealthStat, .4f}}}}}};
constexpr int kindAt(const char* id) {
    for (std::size_t i = 0; i < gearKinds.size(); ++i) {
        const char *a = gearKinds[i].id, *b = id;
        while (*a && *a == *b) ++a, ++b;
        if (*a == *b) return int(i);
    }
    return -1;
}
/// So waren die drei Plätze gemeint, als es noch keine Grundtypen gab.
constexpr int firstKind(int slot) {
    if (slot == ArmourGear) return kindAt("mail");
    for (std::size_t i = 0; i < gearKinds.size(); ++i) if (gearKinds[i].slot == slot) return int(i);
    return 0;
}

/// Einzelstück: fester Name, feste Zusatzwerte, eine Wirkung und eine Geschichte.
struct UniqueKind {
    const char* saved; ///< so steht es seit jeher im Spielstand: nie ändern
    Word name;
    const char* kind;
    GearPower power;
    std::array<Share, 3> stats;
    Word story;
};
inline constexpr std::array<UniqueKind, 12> uniqueKinds{{
    {"Henkerstahl", "unique.axe", "axe", WhirlPower, {{{HealthStat, .5f}, {RageStat, .6f}, {LeechStat, .5f}}}, "unique.axe.text"},
    {"Natternzahn", "unique.dagger", "dagger", SparkPower, {{{LeechStat, .9f}, {DamageStat, .6f}, {SpeedStat, .4f}}}, "unique.dagger.text"},
    {"Löwenzorn", "unique.sword", "sword", FlamePower, {{{HealthStat, .6f}, {ArmourStat, .4f}, {RageStat, .5f}}}, "unique.sword.text"},
    {"Walkürenschild", "unique.shield", "round-shield", RisePower, {{{HealthStat, .8f}, {RestStat, .5f}, {SpeedStat, .4f}}}, "unique.shield.text"},
    {"Rabenhelm", "unique.helm", "wings", StormPower, {{{ReadyStat, .8f}, {DamageStat, .4f}, {PaceStat, .4f}}}, "unique.helm.text"},
    {"Bärenkleid", "unique.fur", "fur", BerserkPower, {{{DamageStat, .7f}, {ArmourStat, .5f}, {LeechStat, .4f}}}, "unique.fur.text"},
    {"Schmiedefäuste", "unique.gauntlets", "gauntlets", FlamePower, {{{HealthStat, .8f}, {DamageStat, .5f}, {RageStat, .4f}}}, "unique.gauntlets.text"},
    {"Siebenmeilenstiefel", "unique.boots", "boots", HarvestPower, {{{SpeedStat, .8f}, {RestStat, .6f}, {HealthStat, .5f}}}, "unique.boots.text"},
    {"Auge des Moosmanns", "unique.rune", "rune", SparkPower, {{{RestStat, .9f}, {ReadyStat, .6f}, {HealthStat, .5f}}}, "unique.rune.text"},
    {"Zwergensack", "unique.pouch", "pouch", DwarfPower, {{{LootStat, .6f}, {HealthStat, .5f}, {SpeedStat, .3f}}}, "unique.pouch.text"},
    {"Glockenhammer", "unique.hammer", "hammer", StormPower, {{{HealthStat, .7f}, {ReadyStat, .6f}, {RageStat, .5f}}}, "unique.hammer.text"},
    {"Krähenschreck", "unique.thief", "thief", DwarfPower, {{{LootStat, .6f}, {PaceStat, .6f}, {DamageStat, .4f}}}, "unique.thief.text"}}};

/// Ortsset: Teile gibt es nur in diesem Ort und seiner Unterwelt. Zwei tragen: `two`, alle vier: `four` und die Wirkung.
struct GearSet { const char* place; Word name; std::array<const char*, 4> kinds; std::array<Word, 4> pieces; Share two, four; GearPower power; };
inline constexpr std::array<GearSet, 5> gearSets{{
    {"adorf", "set.adorf", {"axe", "helm", "greaves", "rune"}, {"set.adorf.1", "set.adorf.2", "set.adorf.3", "set.adorf.4"}, {ArmourStat, 1.f}, {LeechStat, 1.5f}, HarvestPower},
    {"syrau", "set.syrau", {"mail", "gauntlets", "tower-shield", "eye"}, {"set.syrau.1", "set.syrau.2", "set.syrau.3", "set.syrau.4"}, {HealthStat, 1.5f}, {ArmourStat, 1.2f}, FlamePower},
    {"osterburg", "set.osterburg", {"sword", "plate", "round-shield", "helm"}, {"set.osterburg.1", "set.osterburg.2", "set.osterburg.3", "set.osterburg.4"}, {HealthStat, 1.5f}, {DamageStat, 1.2f}, RisePower},
    {"elsterberg", "set.elsterberg", {"hammer", "thief", "flask", "cap"}, {"set.elsterberg.1", "set.elsterberg.2", "set.elsterberg.3", "set.elsterberg.4"}, {LootStat, 1.f}, {PaceStat, 1.5f}, DwarfPower},
    {"markneukirchen", "set.markneukirchen", {"dagger", "wings", "boots", "fang"}, {"set.markneukirchen.1", "set.markneukirchen.2", "set.markneukirchen.3", "set.markneukirchen.4"}, {RageStat, 1.2f}, {PaceStat, 1.5f}, StormPower}}};

struct GearItem {
    int slot = -1, rarity = Common; ///< slot -1: nichts
    std::array<float, gearStats> stats{};
    int kind = 0, unique = -1, set = -1, level = 1;
    int x = -1, y = -1;             ///< oberstes linkes Fach in der Tasche
    bool fresh = false;             ///< noch nicht angesehen
    explicit operator bool() const { return slot >= 0; }
    const GearKind& type() const { return gearKinds[std::size_t(kind)]; }
    GearPower power() const { return unique >= 0 ? uniqueKinds[std::size_t(unique)].power : NoPower; }
};

// Aus balance.json
inline std::array<std::array<float, rarities>, gearStats> gearValues{}; ///< mittlerer Wert je Seltenheit
inline std::array<float, 3> findChance{};                     ///< Grab 1, Grab 2, Höhle; in der Gruft immer
inline float dropChance = 0.f, gearPerLevel = 0.f, extraShare = .5f, setChance = 0.f; ///< Beute besiegter Untoter, Zuwachs je Stufe, Anteil einer Zusatzeigenschaft, Setteil statt Episch
inline float mostArmour = 0.f, mostReady = 0.f;
struct GearPowerValues { int whirlEvery = 8, flameEvery = 6; float spark = 0.f, rise = 0.f, stormSeconds = 8.f, berserkBelow = 0.f, berserk = 1.f, harvest = 0.f, dwarfGold = 0.f; };
inline GearPowerValues gearPowerValues{};

/// 0..1, xorshift: gleiche Saat, gleiche Funde. Die Saat liegt im Spielstand, neu laden ändert den Fund also nicht.
inline float roll(std::uint32_t& seed) {
    if (seed == 0) seed = 1;
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return float(seed & 0xFFFFFFu) / 16777216.f;
}
inline int pick(std::uint32_t& seed, int count) { return std::min(int(roll(seed) * float(count)), count - 1); }

inline float tidyStat(int stat, float value) {
    if (stat == HealthStat) return value < 0.f ? std::min(-1.f, std::round(value)) : std::max(1.f, std::round(value));
    const float steps = stat == LeechStat ? 10.f : 100.f, least = 1.f / steps, tidy = std::round(value * steps) / steps;
    return value < 0.f ? std::min(-least, tidy) : std::max(least, tidy);
}

struct FindWish { int depth = 0, least = Common, slot = -1, level = 1; std::string place = {}; };
/// Ein Fund. `depth` 0 = nahes Grab .. 5 = Altar der Gruft: weiter draußen wird es seltener; `least` ist die schlechteste mögliche
/// Seltenheit, `level` Wilmas Stufe (spätere Funde sind besser), `place` der Ort für dessen Set.
inline GearItem findGear(std::uint32_t& seed, const FindWish& wish) {
    GearItem piece;
    piece.level = std::max(1, wish.level);
    const int any = pick(seed, gearSlots);
    piece.slot = wish.slot >= 0 ? wish.slot : any;
    const float luck = 1.f - std::pow(1.f - roll(seed), 1.f / (1.f + .35f * float(wish.depth))); // kleiner = besser
    piece.rarity = std::max(wish.least, luck < .02f ? int(Unique) : luck < .10f ? int(Epic) : luck < .36f ? int(Rare) : int(Common));
    std::vector<int> choice;
    for (std::size_t i = 0; i < gearKinds.size(); ++i) if (gearKinds[i].slot == piece.slot) choice.push_back(int(i));
    piece.kind = choice[std::size_t(pick(seed, int(choice.size())))];
    std::array<Share, 3> extras{};
    bool fixed = false;
    if (piece.rarity == Unique) { // eines für diesen Platz, jeder Platz hat mindestens eines
        choice.clear();
        for (std::size_t i = 0; i < uniqueKinds.size(); ++i) if (gearKinds[std::size_t(kindAt(uniqueKinds[i].kind))].slot == piece.slot) choice.push_back(int(i));
        piece.unique = choice[std::size_t(pick(seed, int(choice.size())))];
        piece.kind = kindAt(uniqueKinds[std::size_t(piece.unique)].kind);
        extras = uniqueKinds[std::size_t(piece.unique)].stats;
        fixed = true;
    } else if (piece.rarity == Epic) {
        for (std::size_t i = 0; i < gearSets.size(); ++i)
            if (wish.place == gearSets[i].place && roll(seed) < setChance) {
                int part = pick(seed, 4);
                for (int k = 0; k < 4; ++k) if (gearKinds[std::size_t(kindAt(gearSets[i].kinds[std::size_t(k)]))].slot == wish.slot) part = k;
                piece.set = int(i);
                piece.kind = kindAt(gearSets[i].kinds[std::size_t(part)]);
                piece.slot = gearKinds[std::size_t(piece.kind)].slot;
            }
    }
    const float grown = 1.f + gearPerLevel * float(piece.level - 1);
    const auto give = [&](int stat, float share) {
        const auto& values = gearValues[std::size_t(stat)];
        const float value = share < 0.f ? values[Common] * share : values[std::size_t(piece.rarity)] * share * grown * (.85f + .3f * roll(seed));
        piece.stats[std::size_t(stat)] = tidyStat(stat, piece.stats[std::size_t(stat)] + value);
    };
    for (const auto& main : piece.type().stats) if (main.stat >= 0) give(main.stat, main.share);
    if (fixed) { for (const auto& extra : extras) give(extra.stat, extra.share); return piece; }
    for (int extra = 0; extra < piece.rarity;) { // je Seltenheit eine weitere, kleinere Eigenschaft
        const int stat = pick(seed, gearStats);
        if (piece.stats[std::size_t(stat)] != 0.f) continue; // höchstens fünf von zehn sind belegt
        give(stat, extraShare);
        ++extra;
    }
    return piece;
}

inline std::string gearName(const GearItem& piece) {
    if (!piece) return tr("gear.nothing");
    if (piece.unique >= 0) return uniqueKinds[std::size_t(piece.unique)].name;
    const auto& kind = piece.type();
    if (piece.set >= 0) {
        const auto& set = gearSets[std::size_t(piece.set)];
        for (std::size_t i = 0; i < 4; ++i) if (kindAt(set.kinds[i]) == piece.kind) return set.pieces[i];
    }
    const std::string name = (piece.rarity >= Epic ? kind.fine : kind.name).str();
    if (piece.rarity == Common) return name;
    int best = -1; // die stärkste Eigenschaft, die nicht vom Grundtyp kommt
    float most = 0.f;
    for (int stat = 0; stat < gearStats; ++stat) {
        if (std::any_of(kind.stats.begin(), kind.stats.end(), [&](const Share& main) { return main.stat == stat; })) continue;
        const float worth = piece.stats[std::size_t(stat)] / std::max(1e-4f, gearValues[std::size_t(stat)][Common]);
        if (worth > most) most = worth, best = stat;
    }
    return best < 0 ? name : tr("gear.named", {{"item", name}, {"epithet", statEpithets[std::size_t(best)]}});
}
inline std::string gearRarity(const GearItem& piece) {
    return piece.set >= 0 ? tr("gear.set", {{"name", gearSets[std::size_t(piece.set)].name}}) : rarityNames[std::size_t(piece.rarity)].str();
}
inline std::string gearSort(const GearItem& piece) { ///< "Seltene Waffe" ohne Beugung: "Waffe, selten"
    return slotNames[std::size_t(piece.slot)].str() + ", " + gearRarity(piece);
}
inline std::string statText(int stat, float value) {
    const std::string sign = value < 0.f ? "-" : "+";
    value = std::abs(value);
    if (stat == HealthStat) return sign + std::to_string(int(std::lround(value)));
    if (stat == LeechStat) return sign + decimal(value);
    return sign + std::to_string(int(std::lround(value * 100.f))) + " %";
}

/// Verkaufspreis in Gold; auch die Reihenfolge beim Ordnen.
inline int gearWorth(const GearItem& piece) {
    if (!piece) return 0;
    float sum = 0.f;
    for (int stat = 0; stat < gearStats; ++stat) sum += piece.stats[std::size_t(stat)] / std::max(1e-4f, gearValues[std::size_t(stat)][Common]);
    constexpr float better[rarities] = {1.f, 1.3f, 1.8f, 3.f};
    return std::max(2, int(std::lround(5.f * sum * better[std::size_t(piece.rarity)])));
}

// ---- Die Tasche: Fächer wie im Koffer ------------------------------------------------------------------------------------
constexpr int bagColumns = 10, bagRows = 6;

inline bool bagFits(const std::vector<GearItem>& bag, const GearItem& piece, int x, int y) {
    const auto& kind = piece.type();
    if (x < 0 || y < 0 || x + kind.w > bagColumns || y + kind.h > bagRows) return false;
    return std::none_of(bag.begin(), bag.end(), [&](const GearItem& other) {
        return &other != &piece && other.x >= 0 && x < other.x + other.type().w && other.x < x + kind.w && y < other.y + other.type().h && other.y < y + kind.h;
    });
}
inline bool bagPlace(const std::vector<GearItem>& bag, GearItem& piece) { ///< erstes freies Fach
    for (int x = 0; x < bagColumns; ++x)
        for (int y = 0; y < bagRows; ++y)
            if (bagFits(bag, piece, x, y)) { piece.x = x; piece.y = y; return true; }
    return false;
}
/// Große zuerst, dann nach Platz und Wert. Was gar nicht passt, bleibt mit x = -1 am Ende.
inline void bagTidy(std::vector<GearItem>& bag) {
    std::stable_sort(bag.begin(), bag.end(), [](const GearItem& a, const GearItem& b) {
        const int big = a.type().w * a.type().h, other = b.type().w * b.type().h;
        return big != other ? big > other : a.slot != b.slot ? a.slot < b.slot : gearWorth(a) > gearWorth(b);
    });
    std::vector<GearItem> placed;
    for (auto& piece : bag) { piece.x = piece.y = -1; bagPlace(placed, piece); placed.push_back(piece); }
    bag = std::move(placed);
}

} // namespace towerdefense
