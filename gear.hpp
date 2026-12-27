// M5.4: Regeln für Stufen, Können und Ausrüstung des Helden. Reine Rechnung ohne Engine, geprüft in tests/growth_test.cpp.
// Alle Zahlen kommen aus balance.json ("growth").
#pragma once

#include "items.hpp"

namespace towerdefense {

constexpr int heroSkillLevels = 5, heroTopLevel = 20;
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

// Aus balance.json
inline std::array<float, heroTopLevel - 1> levelXp{};        ///< Erfahrung insgesamt für Stufe 2, 3, ...
using HeroSteps = std::array<float, heroSkillLevels + 1>;     ///< [0] = ungelernt
inline HeroSteps skillDamage{}, skillHealth{}, skillArmour{}, skillSpeed{}, skillRest{}, skillLoot{};
inline HeroSteps skillSpark{};                                ///< Sturm: Anteil des Schadens, der vom Getroffenen weiterspringt
inline float leech = 0.f, quicker = 0.f, riseHealth = 0.f;    ///< höchster Rang: Leben je Treffer, Anteil der Wartezeit, Anteil der Leben
inline float betterPerRank = 0.f;                             ///< Fähigkeiten wirken stärker mit jedem Rang darüber
struct AbilityValues { float wait = 1.f, seconds = 0.f, beat = 0.f, damage = 0.f, radius = 0.f, push = 0.f, reach = 0.f, share = 0.f, pace = 1.f, armour = 0.f; int targets = 0; };
inline std::array<AbilityValues, heroAbilities> abilityValues{};
inline float xpPerGold = 0.f, chestXp = 0.f, findXp = 0.f;

struct HeroStats { float health = 1.f, damage = 1.f, interval = 1.f, speed = 1.f, rest = 0.f, armour = 0.f, loot = 1.f, wait = 1.f, leech = 0.f, rage = 1.f; }; ///< wait: Anteil der Wartezeit, leech: Leben je Hieb, rage: Wut je Besiegtem

struct Growth {
    float xp = 0.f;
    std::array<int, heroBranches> learned{};
    std::array<GearItem, gearSlots> worn{};
    std::vector<GearItem> bag;
    std::uint32_t seed = 2463534242u;
    std::array<float, heroAbilities> left{}, active{}, beat{}; ///< Sekunden: bis sie wieder bereit ist, wie lange sie noch wirkt, bis zum nächsten Schlag
    int hits = 0;                 ///< Hiebe, für Wirkungen wie „jeder achte“
    float storm = 0.f;            ///< Sekunden bis zum nächsten Blitz des Rabengewitters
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
    float wait(HeroAbility ability) const { return abilityValues[std::size_t(ability)].wait * (mastered(StormAspect) ? 1.f - quicker : 1.f) * (1.f - std::clamp(gear(ReadyStat), -.5f, mostReady)); }
    int wornOf(int set) const { return int(std::count_if(worn.begin(), worn.end(), [&](const GearItem& piece) { return piece && piece.set == set; })); }
    bool has(GearPower power) const {
        for (const auto& piece : worn) if (piece && piece.power() == power) return true;
        for (std::size_t i = 0; i < gearSets.size(); ++i) if (gearSets[i].power == power && wornOf(int(i)) >= 4) return true;
        return false;
    }
    float gear(GearStat stat) const {
        float sum = 0.f;
        for (const auto& piece : worn) if (piece) sum += piece.stats[std::size_t(stat)];
        for (std::size_t i = 0; i < gearSets.size(); ++i) {
            const auto& set = gearSets[i];
            const int count = wornOf(int(i));
            if (count >= 2 && set.two.stat == stat) sum += gearValues[std::size_t(stat)][Epic] * set.two.share;
            if (count >= 4 && set.four.stat == stat) sum += gearValues[std::size_t(stat)][Epic] * set.four.share;
        }
        return sum;
    }
};

inline HeroStats heroStats(const HeroStats& base, const Growth& growth) {
    const auto skill = [&](const HeroSteps& steps, HeroBranch branch) { return steps[std::size_t(growth.learned[std::size_t(branch)])]; };
    HeroStats out = base;
    out.health = base.health + skill(skillHealth, GuardAspect) + growth.gear(HealthStat);
    out.health = std::max(std::min(10.f, base.health), out.health); // kein Fluch macht sie wehrlos
    out.damage = base.damage * std::max(.3f, 1.f + skill(skillDamage, BladeAspect) + growth.gear(DamageStat));
    out.interval = base.interval / std::max(.5f, 1.f + growth.gear(PaceStat));
    out.speed = base.speed * std::max(.6f, 1.f + skill(skillSpeed, ScoutAspect) + growth.gear(SpeedStat));
    out.rest = base.rest * (1.f + skill(skillRest, ScoutAspect) + growth.gear(RestStat));
    out.loot = base.loot + skill(skillLoot, ScoutAspect) + growth.gear(LootStat);
    out.leech = (growth.mastered(BladeAspect) ? leech : 0.f) + std::max(0.f, growth.gear(LeechStat));
    out.rage = std::max(.3f, 1.f + growth.gear(RageStat));
    out.wait = growth.wait(Whirl) / std::max(1e-3f, abilityValues[Whirl].wait);
    out.armour = growth.gear(ArmourStat) + skill(skillArmour, GuardAspect);
    if (growth.active[Cry] > 0.f) out.interval /= abilityValues[Cry].pace, out.armour += abilityValues[Cry].armour;
    if (growth.active[Dash] > 0.f) out.speed *= abilityValues[Dash].pace, out.armour += abilityValues[Dash].armour;
    out.armour = std::clamp(out.armour, 0.f, mostArmour);
    return out;
}

/// Meist etwas für einen noch leeren Platz, damit er bald alles beisammen hat; -1: egal.
inline int missingSlot(Growth& growth) {
    if (roll(growth.seed) > .65f) return -1;
    const int first = std::min(int(roll(growth.seed) * float(gearSlots)), int(gearSlots) - 1);
    for (int i = 0; i < gearSlots; ++i)
        if (const int slot = (first + i) % gearSlots; !growth.worn[std::size_t(slot)]) return slot;
    return -1;
}

/// Legt etwas in die Tasche. Ist kein Fach frei, wird erst geordnet und dann das Wertloseste verkauft; Rückgabe: Gold dafür.
inline int stowGear(Growth& growth, GearItem piece) {
    auto& bag = growth.bag;
    if (bagPlace(bag, piece)) { bag.push_back(piece); return 0; }
    bag.push_back(piece);
    int gold = 0;
    for (;;) {
        bagTidy(bag);
        if (std::none_of(bag.begin(), bag.end(), [](const GearItem& held) { return held.x < 0; })) return gold;
        const auto least = std::min_element(bag.begin(), bag.end(), [](const GearItem& a, const GearItem& b) { return gearWorth(a) < gearWorth(b); });
        gold += gearWorth(*least);
        bag.erase(least);
    }
}
/// Nimmt den Fund: an einen leeren Platz, sonst in die Tasche. Rückgabe: Gold für Verkauftes.
inline int takeGear(Growth& growth, GearItem piece) {
    piece.fresh = true;
    auto& place = growth.worn[std::size_t(piece.slot)];
    if (!place) { piece.x = piece.y = -1; place = piece; return 0; }
    return stowGear(growth, piece);
}
/// Tauscht ein Stück der Tasche gegen das getragene. Rückgabe wie oben.
inline int wearGear(Growth& growth, std::size_t index) {
    if (index >= growth.bag.size()) return 0;
    GearItem piece = growth.bag[index];
    growth.bag.erase(growth.bag.begin() + std::ptrdiff_t(index));
    auto& place = growth.worn[std::size_t(piece.slot)];
    GearItem old = place;
    const int x = piece.x, y = piece.y;
    piece.x = piece.y = -1;
    place = piece;
    if (!old) return 0;
    if (bagFits(growth.bag, old, x, y)) { old.x = x; old.y = y; growth.bag.push_back(old); return 0; } // möglichst ins selbe Fach
    return stowGear(growth, old);
}
inline int dropGear(Growth& growth, int slot) { ///< ablegen, in die Tasche
    auto& place = growth.worn[std::size_t(slot)];
    if (!place) return 0;
    const GearItem old = place;
    place = {};
    return stowGear(growth, old);
}
inline int sellGear(Growth& growth, std::size_t index) {
    if (index >= growth.bag.size()) return 0;
    const int gold = gearWorth(growth.bag[index]);
    growth.bag.erase(growth.bag.begin() + std::ptrdiff_t(index));
    return gold;
}

// ---- Vergleich -----------------------------------------------------------------------------------------------------------
/// Eine Zeile „vorher, nachher“. Verglichen wird, was Wilma damit wirklich kann, samt Können, Sets und Grenzen.
struct GearChange { std::string label, before, after, by; int verdict = 0; float from = 0.f, to = 0.f; };
struct GearVerdict { std::vector<GearChange> changes; float better = 0.f; int pros = 0, cons = 0; }; ///< better: Anteil, um den sie insgesamt stärker wird

/// Was sie im Ganzen taugt: austeilen und einstecken zählen voll, der Rest anteilig.
inline float heroPower(const HeroStats& s, const Growth& growth) {
    float sum = std::log(s.damage / s.interval) + std::log(s.health / (1.f - s.armour)) + .5f * std::log(s.speed) + .15f * std::log(s.rest) + .3f * std::log(s.loot) - .4f * std::log(s.wait) + .25f * std::log(s.rage) +
                std::log(1.f + .12f * s.leech);
    for (int power = NoPower + 1; power < gearPowers; ++power) sum += growth.has(GearPower(power)) ? .12f : 0.f;
    return sum;
}
inline Growth wearing(Growth growth, const GearItem& piece, int slot) { growth.worn[std::size_t(slot)] = piece; return growth; }

inline GearVerdict compareGear(const HeroStats& base, Growth now, const GearItem& piece, int slot) {
    now.active = {}; // Kriegsruf und Windschritt gehen vorbei
    const Growth then = wearing(now, piece, slot);
    const HeroStats a = heroStats(base, now), b = heroStats(base, then);
    GearVerdict out;
    out.better = std::exp(.5f * (heroPower(b, then) - heroPower(a, now))) - 1.f;
    const auto number = [](float value, int digits) {
        const int whole = int(std::lround(value * (digits ? 10.f : 1.f)));
        return digits ? std::to_string(whole / 10) + "," + std::to_string(std::abs(whole % 10)) : std::to_string(whole);
    };
    const auto row = [&](const char* label, float before, float after, float scale, int digits, const char* unit, bool lessIsBetter = false) {
        const std::string x = number(before * scale, digits), y = number(after * scale, digits);
        if (x == y) return;
        const float by = std::abs(after - before) * scale, top = std::max(before, after) * 1.2f;
        const bool more = after > before;
        out.changes.push_back({label, x + unit, y + unit, (more ? "+" : "-") + number(by, digits) + unit, more != lessIsBetter ? 1 : -1, before / top, after / top});
    };
    row("Schaden je Sekunde", a.damage / a.interval, b.damage / b.interval, 1.f, 1, "");
    row("Leben", a.health, b.health, 1.f, 0, "");
    row("Schutz", a.armour, b.armour, 100.f, 0, " %");
    row("Lauftempo", a.speed, b.speed, 1.f, 1, "");
    row("Leben je Treffer", a.leech, b.leech, 1.f, 1, "");
    row("Wartezeit", a.wait, b.wait, 100.f, 0, " %", true);
    row("Erholung am Tag", a.rest, b.rest, 1.f, 1, "");
    row("Beute", a.loot, b.loot, 100.f, 0, " %");
    row("Wut", a.rage, b.rage, 100.f, 0, " %");
    for (std::size_t i = 0; i < gearSets.size(); ++i)
        if (const int x = now.wornOf(int(i)), y = then.wornOf(int(i)); x != y)
            out.changes.push_back({std::string("Set ") + gearSets[i].name, std::to_string(x) + "/4", std::to_string(y) + "/4", (y > x ? "+" : "-") + std::to_string(std::abs(y - x)), y > x ? 1 : -1, float(x) / 4.f, float(y) / 4.f});
    for (int power = NoPower + 1; power < gearPowers; ++power)
        if (const bool x = now.has(GearPower(power)), y = then.has(GearPower(power)); x != y)
            out.changes.push_back({powerKindsOfGear[std::size_t(power)].name, "", "", y ? "neu" : "verloren", y ? 1 : -1, 0.f, 0.f});
    std::stable_sort(out.changes.begin(), out.changes.end(), [](const GearChange& x, const GearChange& y) { return x.verdict > y.verdict; }); // erst alle Vorteile
    for (const auto& change : out.changes) (change.verdict > 0 ? out.pros : out.cons)++;
    return out;
}

} // namespace towerdefense
