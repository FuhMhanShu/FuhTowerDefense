// M5.4: Regeln für Stufen, Können und Ausrüstung des Helden. Reine Rechnung ohne Engine, geprüft in tests/growth_test.cpp.
// Alle Zahlen kommen aus balance.json ("growth").
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace towerdefense {

constexpr int heroSkillLevels = 5, heroTopLevel = 20, bagSize = 5;
/// Vier Aspekte mit je fünf Rängen; 19 Punkte reichen für fast alles, bis dahin prägt die Wahl das Spiel.
enum HeroBranch { BladeAspect, StormAspect, GuardAspect, ScoutAspect, heroBranches };
constexpr std::array<const char*, heroBranches> heroBranchNames{"Klinge", "Sturm", "Hüterin", "Spürnase"};

/// Fähigkeiten: Rang 1 und Rang 3 jedes Aspekts. Reihenfolge wie auf den Karten.
enum HeroAbility { Whirl, BladeStorm, Bolt, Thunder, Cry, Circle, Dash, Haul, heroAbilities };
struct AbilityKind {
    const char *id, *name, *key; ///< Knopf und Bild, Name, Taste
    HeroBranch branch;
    int rank;                    ///< ab diesem Rang
    const char* text;
};
inline const std::array<AbilityKind, heroAbilities> abilityKinds{{
    {"whirl", "Rundumschlag", "F", BladeAspect, 1, "Wilma dreht sich einmal und schleudert alle ringsum weg."},
    {"bladestorm", "Klingensturm", "X", BladeAspect, 3, "Vier Sekunden lang wirbelt die Klinge weiter, auch im Laufen."},
    {"bolt", "Blitzschlag", "Q", StormAspect, 1, "Blitze treffen die nächsten Untoten, auch auf Entfernung."},
    {"thunder", "Donnerwetter", "J", StormAspect, 3, "Sechs Sekunden Gewitter: Blitz um Blitz schlägt in den Schwarm ein."},
    {"cry", "Kriegsruf", "G", GuardAspect, 1, "Wilma schlägt schneller zu und steckt mehr weg."},
    {"circle", "Runenkreis", "P", GuardAspect, 3, "Heilt Wilma und flickt Türme und Mauern in ihrer Nähe."},
    {"dash", "Windschritt", "U", ScoutAspect, 1, "Einige Sekunden schnell wie der Wind und kaum zu treffen."},
    {"haul", "Goldrausch", "O", ScoutAspect, 3, "Wer jetzt fällt, bringt mehr Gold."}}};
/// Was der höchste Rang zusätzlich bringt.
constexpr std::array<const char*, heroBranches> masteryNames{"Blutdurst", "Gewitterherz", "Walküre", "Glückspilz"};
constexpr std::array<const char*, heroBranches> masteryTexts{"Jeder Treffer heilt Wilma.", "Fähigkeiten laden schneller nach.",
                                                             "Einmal je Nacht steht sie wieder auf.", "Jeden Tag birgt eine Kiste auch Ausrüstung."};

enum GearSlot { WeaponGear, ArmourGear, BagGear, gearSlots };
enum GearStat { DamageStat, HealthStat, ArmourStat, SpeedStat, LootStat, gearStats }; ///< Leben in Punkten, alles andere als Anteil
enum Rarity { Common, Rare, Epic, Unique, rarities };
constexpr std::array<const char*, rarities> rarityNames{"gewöhnlich", "selten", "episch", "einzigartig"};
constexpr std::array<std::array<const char*, rarities>, gearSlots> gearNames{{
    {"Altes Schwert", "Ritterschwert", "Runenklinge", "Henkerstahl"},
    {"Lederwams", "Kettenhemd", "Ritterharnisch", "Drachenhaut"},
    {"Leinenbeutel", "Lederranzen", "Händlertasche", "Zwergensack"}}};

struct GearItem {
    int slot = -1, rarity = Common; ///< slot -1: nichts
    std::array<float, gearStats> stats{};
    explicit operator bool() const { return slot >= 0; }
    const char* name() const { return gearNames[std::size_t(slot)][std::size_t(rarity)]; }
};

// Aus balance.json
inline std::array<float, heroTopLevel - 1> levelXp{};        ///< Erfahrung insgesamt für Stufe 2, 3, ...
using HeroSteps = std::array<float, heroSkillLevels + 1>;     ///< [0] = ungelernt
inline HeroSteps skillDamage{}, skillHealth{}, skillArmour{}, skillSpeed{}, skillRest{}, skillLoot{};
inline HeroSteps skillSpark{};                                ///< Sturm: Anteil des Schadens, der vom Getroffenen weiterspringt
inline float leech = 0.f, quicker = 0.f, riseHealth = 0.f;    ///< höchster Rang: Leben je Treffer, Anteil der Wartezeit, Anteil der Leben
inline float betterPerRank = 0.f;                             ///< Fähigkeiten wirken stärker mit jedem Rang darüber
struct AbilityValues { float wait = 1.f, seconds = 0.f, beat = 0.f, damage = 0.f, radius = 0.f, push = 0.f, reach = 0.f, share = 0.f, pace = 1.f, armour = 0.f; int targets = 0; };
inline std::array<AbilityValues, heroAbilities> abilityValues{};
inline std::array<std::array<float, rarities>, gearStats> gearValues{}; ///< mittlerer Wert je Seltenheit
inline std::array<float, 3> findChance{};                     ///< Grab 1, Grab 2, Höhle; in der Gruft immer
inline float xpPerGold = 0.f, chestXp = 0.f, findXp = 0.f, mostArmour = 0.f;

struct HeroStats { float health = 1.f, damage = 1.f, interval = 1.f, speed = 1.f, rest = 0.f, armour = 0.f, loot = 1.f; };

struct Growth {
    float xp = 0.f;
    std::array<int, heroBranches> learned{};
    std::array<GearItem, gearSlots> worn{};
    std::vector<GearItem> bag;
    std::uint32_t seed = 2463534242u;
    std::array<float, heroAbilities> left{}, active{}, beat{}; ///< Sekunden: bis sie wieder bereit ist, wie lange sie noch wirkt, bis zum nächsten Schlag
    int rose = 0;                 ///< Tag, an dem sie zuletzt wieder aufstand
    int branch = 0, rank = 0;     ///< auf der Tafel gewählt
    enum View { Plain, SkillView, GearView } view = Plain;
    std::string message; ///< letzter Fund oder Aufstieg

    int level() const {
        int level = 1;
        for (const float needed : levelXp) level += xp >= needed;
        return level;
    }
    /// Anteil bis zur nächsten Stufe.
    float progress() const {
        const int now = level();
        if (now >= heroTopLevel) return 1.f;
        const float from = now > 1 ? levelXp[std::size_t(now - 2)] : 0.f, to = levelXp[std::size_t(now - 1)];
        return std::clamp((xp - from) / std::max(1.f, to - from), 0.f, 1.f);
    }
    int points() const {
        int spent = 0;
        for (const int steps : learned) spent += steps;
        return level() - 1 - spent; // je Aufstieg ein Punkt
    }
    bool knows(HeroAbility ability) const {
        const auto& kind = abilityKinds[std::size_t(ability)];
        return learned[std::size_t(kind.branch)] >= kind.rank;
    }
    bool mastered(HeroBranch branch) const { return learned[std::size_t(branch)] >= heroSkillLevels; }
    /// So viel stärker wirkt sie durch weitere Ränge.
    float power(HeroAbility ability) const {
        const auto& kind = abilityKinds[std::size_t(ability)];
        return 1.f + betterPerRank * float(std::max(0, learned[std::size_t(kind.branch)] - kind.rank));
    }
    float wait(HeroAbility ability) const { return abilityValues[std::size_t(ability)].wait * (mastered(StormAspect) ? 1.f - quicker : 1.f); }
    float gear(GearStat stat) const {
        float sum = 0.f;
        for (const auto& piece : worn) if (piece) sum += piece.stats[std::size_t(stat)];
        return sum;
    }
};

inline HeroStats heroStats(const HeroStats& base, const Growth& growth) {
    const auto skill = [&](const HeroSteps& steps, HeroBranch branch) { return steps[std::size_t(growth.learned[std::size_t(branch)])]; };
    HeroStats out = base;
    out.health = base.health + skill(skillHealth, GuardAspect) + growth.gear(HealthStat);
    out.damage = base.damage * (1.f + skill(skillDamage, BladeAspect) + growth.gear(DamageStat));
    out.speed = base.speed * (1.f + skill(skillSpeed, ScoutAspect) + growth.gear(SpeedStat));
    out.rest = base.rest * (1.f + skill(skillRest, ScoutAspect));
    out.loot = base.loot + skill(skillLoot, ScoutAspect) + growth.gear(LootStat);
    out.armour = growth.gear(ArmourStat) + skill(skillArmour, GuardAspect);
    if (growth.active[Cry] > 0.f) out.interval = base.interval / abilityValues[Cry].pace, out.armour += abilityValues[Cry].armour;
    if (growth.active[Dash] > 0.f) out.speed *= abilityValues[Dash].pace, out.armour += abilityValues[Dash].armour;
    out.armour = std::min(out.armour, mostArmour);
    return out;
}

/// 0..1, xorshift: gleiche Saat, gleiche Funde. Die Saat liegt im Spielstand, neu laden ändert den Fund also nicht.
inline float roll(std::uint32_t& seed) {
    if (seed == 0) seed = 1;
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return float(seed & 0xFFFFFFu) / 16777216.f;
}

/// Ein Fund. `depth` 0 = nahes Grab .. 5 = Altar der Gruft: weiter draußen wird es seltener; `least` ist die schlechteste mögliche Seltenheit.
inline GearItem findGear(std::uint32_t& seed, int depth, int least = Common, int slot = -1) {
    GearItem piece;
    const int any = std::min(int(roll(seed) * float(gearSlots)), int(gearSlots) - 1);
    piece.slot = slot >= 0 ? slot : any;
    const float luck = 1.f - std::pow(1.f - roll(seed), 1.f / (1.f + .35f * float(depth))); // kleiner = besser
    piece.rarity = std::max(least, luck < .02f ? int(Unique) : luck < .10f ? int(Epic) : luck < .36f ? int(Rare) : int(Common));
    const auto give = [&](int stat, float share) {
        const float value = gearValues[std::size_t(stat)][std::size_t(piece.rarity)] * share * (.8f + .4f * roll(seed));
        piece.stats[std::size_t(stat)] = stat == HealthStat ? std::max(1.f, std::round(value)) : std::max(.01f, std::round(value * 100.f) / 100.f);
    };
    constexpr int main[gearSlots] = {DamageStat, HealthStat, LootStat};
    give(main[piece.slot], 1.f);
    if (piece.slot == ArmourGear) give(ArmourStat, 1.f);
    for (int extra = 0; extra < piece.rarity;) { // je Seltenheit eine weitere, kleinere Eigenschaft
        const int stat = std::min(int(roll(seed) * float(gearStats)), int(gearStats) - 1);
        if (piece.stats[std::size_t(stat)] > 0.f) { if (std::all_of(piece.stats.begin(), piece.stats.end(), [](float v) { return v > 0.f; })) break; continue; }
        give(stat, .5f);
        ++extra;
    }
    return piece;
}

/// Meist etwas für einen noch leeren Platz, damit er bald alles beisammen hat; -1: egal.
inline int missingSlot(Growth& growth) {
    if (roll(growth.seed) > .65f) return -1;
    const int first = std::min(int(roll(growth.seed) * float(gearSlots)), int(gearSlots) - 1);
    for (int i = 0; i < gearSlots; ++i)
        if (const int slot = (first + i) % gearSlots; !growth.worn[std::size_t(slot)]) return slot;
    return -1;
}

/// Vergleichswert, auch der Verkaufspreis in Gold.
inline int gearWorth(const GearItem& piece) {
    const auto& s = piece.stats;
    return piece ? int(std::lround(60.f * s[DamageStat] + .8f * s[HealthStat] + 90.f * s[ArmourStat] + 70.f * s[SpeedStat] + 45.f * s[LootStat])) : 0;
}

inline std::string gearText(const GearItem& piece) {
    constexpr const char* names[gearStats] = {"Schaden", "Leben", "Schutz", "Tempo", "Beute"};
    std::string text;
    for (int stat = 0; stat < gearStats; ++stat) {
        const float value = piece.stats[std::size_t(stat)];
        if (value <= 0.f) continue;
        text += (text.empty() ? "+" : ", +") + std::to_string(int(std::lround(stat == HealthStat ? value : value * 100.f))) + (stat == HealthStat ? " " : " % ") + names[stat];
    }
    return text;
}

/// Nimmt den Fund: an einen leeren Platz, sonst in die Tasche. Ist die voll, wird das Wertloseste verkauft; Rückgabe: Gold dafür.
inline int takeGear(Growth& growth, const GearItem& piece) {
    auto& place = growth.worn[std::size_t(piece.slot)];
    if (!place) { place = piece; return 0; }
    growth.bag.push_back(piece);
    if (int(growth.bag.size()) <= bagSize) return 0;
    const auto least = std::min_element(growth.bag.begin(), growth.bag.end(), [](const GearItem& a, const GearItem& b) { return gearWorth(a) < gearWorth(b); });
    const int gold = gearWorth(*least);
    growth.bag.erase(least);
    return gold;
}
/// Tauscht ein Stück der Tasche gegen das getragene.
inline void wearGear(Growth& growth, std::size_t index) {
    if (index >= growth.bag.size()) return;
    auto& place = growth.worn[std::size_t(growth.bag[index].slot)];
    std::swap(place, growth.bag[index]);
    if (!growth.bag[index]) growth.bag.erase(growth.bag.begin() + std::ptrdiff_t(index));
}

} // namespace towerdefense
