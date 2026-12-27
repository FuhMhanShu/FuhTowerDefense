// Gegenstände für Wilma: Plätze, Werte, Grundtypen, Einzelstücke, Sets und Funde. Reine Rechnung ohne Engine, geprüft in
// tests/growth_test.cpp. Zahlen kommen aus balance.json ("gear"), hier stehen nur Anteile davon.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace towerdefense {

/// Die ersten drei gab es schon in alten Spielständen: Reihenfolge nicht ändern.
enum GearSlot { WeaponGear, ArmourGear, BagGear, ShieldGear, HeadGear, HandGear, FootGear, AmuletGear, gearSlots };
constexpr std::array<const char*, gearSlots> slotNames{"Waffe", "Brust", "Tasche", "Zweite Hand", "Kopf", "Hände", "Füße", "Amulett"};

/// Leben, Erholung je Treffer in Punkten, alles andere als Anteil. Die ersten fünf wie in alten Spielständen.
enum GearStat { DamageStat, HealthStat, ArmourStat, SpeedStat, LootStat, PaceStat, ReadyStat, RestStat, LeechStat, RageStat, gearStats };
constexpr std::array<const char*, gearStats> statNames{"Schaden", "Leben", "Schutz", "Lauftempo", "Beute", "Schlagtempo", "Kürzere Wartezeit", "Erholung am Tag", "Leben je Treffer", "Wut"};
/// So heißen sie in balance.json.
constexpr std::array<const char*, gearStats> statKeys{"damage", "health", "armour", "speed", "loot", "pace", "ready", "rest", "leech", "rage"};
/// Beiname nach der stärksten Zusatzeigenschaft.
constexpr std::array<const char*, gearStats> statEpithets{"der Wucht", "des Bären", "der Mauer", "des Windes", "der Elster", "der Wespe", "der Runen", "des Waldes", "des Wolfs", "des Zorns"};

enum Rarity { Common, Rare, Epic, Unique, rarities };
constexpr std::array<const char*, rarities> rarityNames{"gewöhnlich", "selten", "episch", "einzigartig"};

/// Wirkungen, die es nur auf Einzelstücken und vollen Sets gibt.
enum GearPower { NoPower, WhirlPower, SparkPower, RisePower, StormPower, FlamePower, BerserkPower, HarvestPower, DwarfPower, gearPowers };
struct GearPowerKind { const char *name, *text; };
constexpr std::array<GearPowerKind, gearPowers> powerKindsOfGear{{
    {"", ""},
    {"Henkerskreis", "Jeder achte Hieb wird ein Rundumschlag."},
    {"Funkenflug", "Jeder Hieb springt auf einen Nachbarn über."},
    {"Letzter Stand", "Einmal je Nacht steht Wilma wieder auf."},
    {"Rabengewitter", "Im Kampf trifft alle paar Sekunden ein Blitz."},
    {"Drachenatem", "Jeder sechste Hieb entfacht Flammen."},
    {"Bärenwut", "Schwer verwundet schlägt sie viel härter zu."},
    {"Erntedank", "Wer durch sie fällt, gibt ihr Leben zurück."},
    {"Zwergenglück", "Wer durch sie fällt, lässt mehr Gold fallen."}}};

struct Share { int stat = -1; float share = 0.f; };
/// Grundtyp: was er immer kann (Anteil am Tabellenwert) und was er kostet (negativ, wächst nicht mit der Seltenheit).
struct GearKind {
    const char *id, *name, *fine; ///< Bild `item-<id>`, Name, Name der epischen Fassung
    GearSlot slot;
    int w, h;                     ///< Fächer in der Tasche
    std::array<Share, 3> stats;
};
inline constexpr std::array<GearKind, 25> gearKinds{{
    // Waffen: ausgewogen, langsam und schwer, schnell, für Fähigkeiten
    {"sword", "Schwert", "Runenklinge", WeaponGear, 2, 2, {{{DamageStat, 1.f}, {PaceStat, .3f}, {}}}},
    {"axe", "Streitaxt", "Henkersaxt", WeaponGear, 2, 2, {{{DamageStat, 1.7f}, {PaceStat, -1.6f}, {}}}},
    {"dagger", "Dolch", "Schattendolch", WeaponGear, 1, 2, {{{DamageStat, .35f}, {PaceStat, 1.4f}, {}}}},
    {"hammer", "Kriegshammer", "Donnerhammer", WeaponGear, 2, 2, {{{DamageStat, 1.4f}, {ArmourStat, .8f}, {SpeedStat, -1.6f}}}},
    {"staff", "Runenstab", "Seherstab", WeaponGear, 1, 3, {{{DamageStat, .5f}, {ReadyStat, 1.8f}, {}}}},
    // Zweite Hand
    {"round-shield", "Rundschild", "Löwenschild", ShieldGear, 2, 2, {{{ArmourStat, 1.2f}, {}, {}}}},
    {"tower-shield", "Turmschild", "Burgschild", ShieldGear, 2, 3, {{{ArmourStat, 2.f}, {HealthStat, .5f}, {SpeedStat, -1.5f}}}},
    {"parry", "Parierdolch", "Zwillingsklinge", ShieldGear, 1, 2, {{{DamageStat, .6f}, {PaceStat, .7f}, {ArmourStat, -.7f}}}},
    // Kopf
    {"cap", "Lederkappe", "Jägerkappe", HeadGear, 1, 1, {{{HealthStat, .8f}, {PaceStat, .3f}, {}}}},
    {"helm", "Topfhelm", "Ritterhelm", HeadGear, 2, 2, {{{HealthStat, 1.f}, {ArmourStat, 1.f}, {PaceStat, -1.f}}}},
    {"wings", "Flügelhelm", "Walkürenhelm", HeadGear, 2, 2, {{{HealthStat, .5f}, {SpeedStat, .7f}, {RageStat, .4f}}}},
    // Brust
    {"mail", "Kettenhemd", "Runenhemd", ArmourGear, 2, 2, {{{HealthStat, 1.2f}, {ArmourStat, 1.f}, {}}}},
    {"plate", "Harnisch", "Ritterharnisch", ArmourGear, 2, 3, {{{HealthStat, 1.8f}, {ArmourStat, 1.8f}, {SpeedStat, -2.f}}}},
    {"fur", "Wolfspelz", "Wolfsmantel", ArmourGear, 2, 2, {{{HealthStat, 1.2f}, {RestStat, 1.f}, {SpeedStat, .4f}}}},
    // Hände
    {"gloves", "Lederhandschuhe", "Fechthandschuhe", HandGear, 1, 1, {{{PaceStat, 1.f}, {}, {}}}},
    {"gauntlets", "Panzerfäuste", "Eisenfäuste", HandGear, 2, 2, {{{DamageStat, .5f}, {ArmourStat, .8f}, {PaceStat, -.8f}}}},
    {"thief", "Diebesfinger", "Elsternkrallen", HandGear, 1, 1, {{{LootStat, .6f}, {PaceStat, .4f}, {}}}},
    // Füße
    {"boots", "Botenstiefel", "Windstiefel", FootGear, 1, 2, {{{SpeedStat, 1.f}, {}, {}}}},
    {"greaves", "Eisenschuhe", "Beinschienen", FootGear, 2, 2, {{{ArmourStat, 1.f}, {HealthStat, .5f}, {SpeedStat, -1.2f}}}},
    // Amulett
    {"rune", "Runenstein", "Weltenrune", AmuletGear, 1, 1, {{{ReadyStat, 1.f}, {}, {}}}},
    {"amber", "Bernstein", "Sonnenbernstein", AmuletGear, 1, 1, {{{HealthStat, .8f}, {RestStat, .7f}, {}}}},
    {"fang", "Wolfszahn", "Fenriszahn", AmuletGear, 1, 1, {{{LeechStat, 1.f}, {DamageStat, .3f}, {HealthStat, -1.f}}}},
    {"eye", "Zornauge", "Drachenauge", AmuletGear, 1, 1, {{{RageStat, 1.f}, {}, {}}}},
    // Tasche
    {"pouch", "Lederbeutel", "Händlertasche", BagGear, 1, 1, {{{LootStat, 1.f}, {}, {}}}},
    {"flask", "Trankgürtel", "Alchemistengürtel", BagGear, 2, 1, {{{RestStat, 1.f}, {LootStat, .3f}, {HealthStat, .4f}}}}}};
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
struct UniqueKind { const char *name, *kind; GearPower power; std::array<Share, 3> stats; const char* story; };
inline constexpr std::array<UniqueKind, 12> uniqueKinds{{
    {"Henkerstahl", "axe", WhirlPower, {{{HealthStat, .5f}, {RageStat, .6f}, {LeechStat, .5f}}}, "Sie hat in Plauen mehr Köpfe gezählt als der Pfarrer."},
    {"Natternzahn", "dagger", SparkPower, {{{LeechStat, .9f}, {DamageStat, .6f}, {SpeedStat, .4f}}}, "Wer ihn nachts unters Kissen legt, wacht nicht allein auf."},
    {"Löwenzorn", "sword", FlamePower, {{{HealthStat, .6f}, {ArmourStat, .4f}, {RageStat, .5f}}}, "Das erste Schwert der Vögte, warm wie am Tag, als es geschmiedet wurde."},
    {"Walkürenschild", "round-shield", RisePower, {{{HealthStat, .8f}, {RestStat, .5f}, {SpeedStat, .4f}}}, "Er weiß noch, wen er nach Hause getragen hat."},
    {"Rabenhelm", "wings", StormPower, {{{ReadyStat, .8f}, {DamageStat, .4f}, {PaceStat, .4f}}}, "Zwei Raben sitzen darauf. Manchmal nicken sie."},
    {"Bärenkleid", "fur", BerserkPower, {{{DamageStat, .7f}, {ArmourStat, .5f}, {LeechStat, .4f}}}, "Der Bär gab es freiwillig her. Sagt Wilma."},
    {"Schmiedefäuste", "gauntlets", FlamePower, {{{HealthStat, .8f}, {DamageStat, .5f}, {RageStat, .4f}}}, "Der Schmied von Elsterberg vermisst sie seit dreißig Jahren."},
    {"Siebenmeilenstiefel", "boots", HarvestPower, {{{SpeedStat, .8f}, {RestStat, .6f}, {HealthStat, .5f}}}, "Gemessen wurden sechs und eine halbe."},
    {"Auge des Moosmanns", "rune", SparkPower, {{{RestStat, .9f}, {ReadyStat, .6f}, {HealthStat, .5f}}}, "Es blinzelt, wenn man den Wald belügt."},
    {"Zwergensack", "pouch", DwarfPower, {{{LootStat, .6f}, {HealthStat, .5f}, {SpeedStat, .3f}}}, "Innen größer als außen. Der Zwerg sitzt noch drin."},
    {"Glockenhammer", "hammer", StormPower, {{{HealthStat, .7f}, {ReadyStat, .6f}, {RageStat, .5f}}}, "Schlägt er zu, hört man in Syrau die Glocken."},
    {"Krähenschreck", "thief", DwarfPower, {{{LootStat, .6f}, {PaceStat, .6f}, {DamageStat, .4f}}}, "Aus Stroh, Draht und einem sehr schlechten Gewissen."}}};

/// Ortsset: Teile gibt es nur in diesem Ort und seiner Unterwelt. Zwei tragen: `two`, alle vier: `four` und die Wirkung.
struct GearSet { const char *place, *name; std::array<const char*, 4> kinds; std::array<const char*, 4> pieces; Share two, four; GearPower power; };
inline constexpr std::array<GearSet, 5> gearSets{{
    {"adorf", "Grabwächter", {"axe", "helm", "greaves", "rune"}, {"Grabaxt", "Totenhelm", "Gruftschuhe", "Sargstein"}, {ArmourStat, 1.f}, {LeechStat, 1.5f}, HarvestPower},
    {"syrau", "Drachenhaut", {"mail", "gauntlets", "tower-shield", "eye"}, {"Drachenhemd", "Drachenklauen", "Schuppenschild", "Drachenträne"}, {HealthStat, 1.5f}, {ArmourStat, 1.2f}, FlamePower},
    {"osterburg", "Rittertracht", {"sword", "plate", "round-shield", "helm"}, {"Weidaer Schwert", "Weidaer Harnisch", "Weidaer Schild", "Weidaer Helm"}, {HealthStat, 1.5f}, {DamageStat, 1.2f}, RisePower},
    {"elsterberg", "Baumeister", {"hammer", "thief", "flask", "cap"}, {"Zimmermannshammer", "Maurerhände", "Werkzeuggürtel", "Bauherrnkappe"}, {LootStat, 1.f}, {PaceStat, 1.5f}, DwarfPower},
    {"markneukirchen", "Spielmann", {"dagger", "wings", "boots", "fang"}, {"Fiedelbogen", "Federhut", "Tanzstiefel", "Stimmgabel"}, {RageStat, 1.2f}, {PaceStat, 1.5f}, StormPower}}};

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
    if (!piece) return "nichts";
    if (piece.unique >= 0) return uniqueKinds[std::size_t(piece.unique)].name;
    const auto& kind = piece.type();
    if (piece.set >= 0) {
        const auto& set = gearSets[std::size_t(piece.set)];
        for (std::size_t i = 0; i < 4; ++i) if (kindAt(set.kinds[i]) == piece.kind) return set.pieces[i];
    }
    std::string name = piece.rarity >= Epic ? kind.fine : kind.name;
    if (piece.rarity == Common) return name;
    int best = -1; // die stärkste Eigenschaft, die nicht vom Grundtyp kommt
    float most = 0.f;
    for (int stat = 0; stat < gearStats; ++stat) {
        if (std::any_of(kind.stats.begin(), kind.stats.end(), [&](const Share& main) { return main.stat == stat; })) continue;
        const float worth = piece.stats[std::size_t(stat)] / std::max(1e-4f, gearValues[std::size_t(stat)][Common]);
        if (worth > most) most = worth, best = stat;
    }
    return best < 0 ? name : name + " " + statEpithets[std::size_t(best)];
}
inline std::string gearSort(const GearItem& piece) { ///< "Seltene Waffe" ohne Beugung: "Waffe, selten"
    return std::string(slotNames[std::size_t(piece.slot)]) + ", " + (piece.set >= 0 ? "Set " + std::string(gearSets[std::size_t(piece.set)].name) : std::string(rarityNames[std::size_t(piece.rarity)]));
}
inline std::string statText(int stat, float value) {
    const std::string sign = value < 0.f ? "-" : "+";
    value = std::abs(value);
    if (stat == HealthStat) return sign + std::to_string(int(std::lround(value)));
    if (stat == LeechStat) { const int tenth = int(std::lround(value * 10.f)); return sign + std::to_string(tenth / 10) + "," + std::to_string(tenth % 10); }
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
