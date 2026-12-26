// M4: Lädt alle Spielwerte aus balance.json, einmal beim Start. Streng: Fehlt ein Wert, ist einer unbekannt oder
// unsinnig, startet das Spiel nicht und nennt die Stelle, z. B. "towers.archer.levels[1].damage".
#pragma once

#include "enemies.hpp"
#include "held.hpp"
#include "journey.hpp"
#include "gear.hpp"
#include "lairs.hpp"
#include "sky.hpp"
#include "skillkinds.hpp"
#include "towers.hpp"
#include "trapkinds.hpp"

#include <fuhglgraphics/io/json.hpp>

#include <cmath>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <set>
#include <sstream>
#include <string>

namespace towerdefense {

class BalanceReader {
public:
    using Json = fuhglgraphics::io::Json;

    bool ok() const { return error.empty(); }
    void fail(const std::string& where, const std::string& what) {
        if (ok()) error = where + ": " + what;
    }

    /// Ein Objekt mit genau diesen Schlüsseln.
    const Json& object(const Json& parent, const std::string& path, const std::string& key, const std::set<std::string>& keys) {
        const std::string here = path.empty() ? key : key.empty() ? path : path + "." + key;
        const Json& json = key.empty() ? parent : parent.at(key);
        if (!json.isObject()) { fail(here, "fehlt oder ist kein Objekt"); return json; }
        for (const auto& [name, value] : json.obj)
            if (!keys.count(name)) fail(here + "." + name, "unbekannt (Tippfehler?)");
        return json;
    }
    const Json& list(const Json& parent, const std::string& path, const std::string& key, std::size_t count) {
        const Json& json = parent.at(key);
        if (!json.isArray() || json.arr.size() != count) fail(join(path, key), "braucht genau " + std::to_string(count) + " Einträge");
        return json;
    }
    template <class T>
    void number(const Json& parent, const std::string& path, const std::string& key, T& value, double min, double max) {
        value = T(check(parent.at(key), join(path, key), min, max, std::is_integral_v<T>, double(value)));
    }
    template <class T>
    void numbers(const Json& parent, const std::string& path, const std::string& key, T* values, std::size_t count, double min, double max) {
        const Json& json = list(parent, path, key, count);
        for (std::size_t i = 0; ok() && i < count; ++i)
            values[i] = T(check(json[i], join(path, key) + "[" + std::to_string(i) + "]", min, max, std::is_integral_v<T>, double(values[i])));
    }

    std::string error;

private:
    static std::string join(const std::string& path, const std::string& key) { return path.empty() ? key : path + "." + key; }
    static std::string text(double value) {
        std::ostringstream out;
        out << value;
        return out.str();
    }
    double check(const Json& json, const std::string& where, double min, double max, bool whole, double old) {
        if (!json.isNumber()) { fail(where, "fehlt oder ist keine Zahl"); return old; }
        if (!(json.number >= min && json.number <= max)) { fail(where, text(json.number) + " liegt nicht zwischen " + text(min) + " und " + text(max)); return old; }
        if (whole && json.number != std::floor(json.number)) { fail(where, "muss eine ganze Zahl sein"); return old; }
        return json.number;
    }
};

inline bool readBalance(const fuhglgraphics::io::Json& root, std::string& error) {
    BalanceReader in;
    in.object(root, "balance.json", "", {"formatVersion", "time", "towers", "skills", "enemies", "nights", "tutorialNight", "walls", "traps", "chest", "hero", "lairs", "crypt", "growth", "gear", "journey", "ways"});
    int version = 0;
    in.number(root, "", "formatVersion", version, 1, 1);

    const auto& time = in.object(root, "", "time", {"daySeconds", "duskSeconds", "spawnSeconds"});
    in.number(time, "time", "daySeconds", daySeconds, 5, 3600);
    in.number(time, "time", "duskSeconds", duskSeconds, 1, 600);
    in.number(time, "time", "spawnSeconds", spawnSeconds, .02, 60);

    const auto& towers = in.object(root, "", "towers", {"health", "manaMax", "manaPerSecond", "archer", "catapult", "frost", "magic"});
    in.numbers(towers, "towers", "health", towerHealth.data(), towerHealth.size(), 1, 1e5);
    in.number(towers, "towers", "manaMax", manaMax, 1, 1e5);
    in.number(towers, "towers", "manaPerSecond", manaPerSecond, .01, 1e4);
    for (auto& type : towerTypes) {
        const bool magic = &type == &towerTypes[magicTower];
        const std::string path = std::string("towers.") + type.id;
        const auto& json = in.object(towers, "towers", type.id, {"minRange", "speed", "arc", "muzzle", "push", "levels"});
        in.number(json, path, "minRange", type.minRange, 0, 100);
        in.number(json, path, "speed", type.speed, 1, 200);
        in.number(json, path, "arc", type.arc, 0, 2);
        in.number(json, path, "muzzle", type.muzzle, 0, 10);
        in.number(json, path, "push", type.push, 0, 20);
        const auto& levels = in.list(json, path, "levels", type.levels.size());
        for (std::size_t i = 0; in.ok() && i < type.levels.size(); ++i) {
            auto& level = type.levels[i];
            const std::string here = path + ".levels[" + std::to_string(i) + "]";
            std::set<std::string> keys{"cost", "damage", "interval", "range", "splash", "slow", "slowSeconds"};
            if (magic) keys.insert("mana");
            const auto& row = in.object(levels[i], here, "", keys);
            if (magic) in.number(row, here, "mana", level.mana, 0, 1e5);
            if (level.mana > manaMax) in.fail(here + ".mana", "ist größer als manaMax, der Turm könnte nie schießen");
            in.number(row, here, "cost", level.cost, 0, 99999);
            in.number(row, here, "damage", level.damage, 0, 1e5);
            in.number(row, here, "interval", level.interval, .05, 60);
            in.number(row, here, "range", level.range, 1, 200);
            in.number(row, here, "splash", level.splash, 0, 50);
            in.number(row, here, "slow", level.slow, 0, .8);
            in.number(row, here, "slowSeconds", level.slowSeconds, 0, 60);
            if (level.range <= type.minRange) in.fail(here + ".range", "muss größer als minRange sein");
        }
    }

    const auto& skills = in.object(root, "", "skills", {"cost", "nightPoints", "damage", "range", "reload", "splash", "slow", "mana"});
    in.numbers(skills, "skills", "cost", skillCost.data(), skillCost.size(), 0, 99);
    in.number(skills, "skills", "nightPoints", nightPoints, 0, 99);
    const auto bonus = [&](const char* key, SkillBonus& values, double max) { in.numbers(skills, "skills", key, values.data() + 1, skillLevels, 0, max); };
    bonus("damage", damageBonus, 10);
    bonus("range", rangeBonus, 5);
    bonus("reload", reloadBonus, .9);
    bonus("splash", splashBonus, 5);
    bonus("mana", manaBonus, .9);
    bonus("slow", slowBonus, .15); // mit höchstens 0,8 je Turm bleibt niemand ganz stehen

    const auto& enemies = in.object(root, "", "enemies", {"zombie", "runner", "tank", "thrower", "crawler", "plague", "knight", "siege", "king"});
    for (auto* type : enemyTypes) {
        const std::string path = std::string("enemies.") + type->id;
        std::set<std::string> keys{"health", "lives", "gold", "points", "arriveDistance", "strength"};
        const bool throws = type == &throwerType || type == &siegeType;
        if (type == &siegeType) keys.insert({"rounds", "cargoEvery"});
        if (throws) keys.insert({"throwRange", "throwDamage", "throwInterval"});
        if (type == &plagueType) keys.insert({"burstRadius", "burstDamage"});
        if (type == &kingType) keys.insert({"helpers", "ragePace", "rageStrength"});
        const auto& json = in.object(enemies, "enemies", type->id, keys);
        in.number(json, path, "health", type->health, .1, 1e6);
        in.number(json, path, "lives", type->lives, 0, 99);
        in.number(json, path, "gold", type->gold, 0, 99999);
        in.number(json, path, "points", type->points, 0, 99);
        in.number(json, path, "arriveDistance", type->arriveDistance, .5, 20);
        in.number(json, path, "strength", type->strength, .01, 1e5); // 0 bliebe ewig vor einer Mauer stehen
        if (type == &siegeType) {
            in.number(json, path, "rounds", type->rounds, 1, 1000); // ohne Ende stünde es ewig außer Reichweite
            in.number(json, path, "cargoEvery", type->cargoEvery, 0, 100);
        }
        if (throws) {
            in.number(json, path, "throwRange", type->throwRange, 1, 100);
            in.number(json, path, "throwDamage", type->throwDamage, .1, 1e5); // 0 bliebe ewig vor einem Turm stehen
            in.number(json, path, "throwInterval", type->throwInterval, .2, 60);
        }
        if (type == &plagueType) {
            in.number(json, path, "burstRadius", type->burstRadius, 0, 20);
            in.number(json, path, "burstDamage", type->burstDamage, 0, 1e5);
        }
        if (type == &kingType) {
            in.number(json, path, "helpers", kingHelpers, 0, 60);
            in.number(json, path, "ragePace", kingRagePace, .1, 5);
            in.number(json, path, "rageStrength", kingRageStrength, .01, 1e5);
        }
    }

    // Eine Nacht ist eine Liste von Pulks: "at" in Sekunden ab der Dämmerung, dazu Gegner mit Anzahl. Im Pulk mischen sich die Arten.
    const auto readNight = [&](const Json& wave, const std::string& here, Night& night) {
        night.clear();
        if (!wave.isArray() || wave.arr.empty() || wave.arr.size() > 60) { in.fail(here, "braucht 1 bis 60 Pulks"); return; }
        int kings = 0;
        for (std::size_t g = 0; in.ok() && g < wave.arr.size(); ++g) {
            const std::string path = here + "[" + std::to_string(g) + "]";
            std::set<std::string> keys{"at"};
            for (const auto* type : enemyTypes)
                if (!wave.arr[g].at(type->id).isNull()) keys.insert(type->id);
            const auto& pack = in.object(wave.arr[g], path, "", keys);
            double at = 0.0;
            in.number(pack, path, "at", at, 0, 3600);
            std::vector<std::pair<double, const EnemyType*>> order; // gleichmäßig verteilt: jede Art über den ganzen Pulk
            for (const auto* type : enemyTypes) {
                if (!keys.count(type->id)) continue;
                int count = 0;
                in.number(pack, path, type->id, count, 1, 500);
                kings += type == &kingType ? count : 0;
                for (int k = 0; k < count; ++k) order.emplace_back(type == &kingType ? 2.0 : (double(k) + .5) / double(count), type); // der König kommt zuletzt
            }
            if (in.ok() && order.empty()) in.fail(path, "braucht mindestens einen Gegner");
            std::stable_sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            for (std::size_t k = 0; k < order.size(); ++k) night.push_back({order[k].second, at + spawnSeconds * double(k)});
        }
        std::stable_sort(night.begin(), night.end(), [](const Arrival& a, const Arrival& b) { return a.at < b.at; });
        if (in.ok() && night.size() > 500) in.fail(here, "hat mehr als 500 Gegner");
        if (in.ok() && kings > 1) in.fail(here, "höchstens ein König je Nacht");
    };
    const auto& waves = in.list(root, "", "nights", nights.size());
    for (std::size_t day = 0; in.ok() && day < nights.size(); ++day) readNight(waves[day], "nights[" + std::to_string(day) + "]", nights[day]);
    if (in.ok()) readNight(root.at("tutorialNight"), "tutorialNight", tutorialNight);

    const auto materials = [&](const fuhglgraphics::io::Json& json, const std::string& path, Materials& cost) {
        in.number(json, path, "wood", cost.wood, 0, 999);
        in.number(json, path, "stone", cost.stone, 0, 999);
        in.number(json, path, "iron", cost.iron, 0, 999);
    };
    const auto& walls = in.object(root, "", "walls", {"acceptedDetour", "fence", "palisade", "stone-wall", "gate", "iron-gate", "ditch"});
    in.number(walls, "walls", "acceptedDetour", acceptedDetour, 1, 1000);
    const auto stage = [&](WallStage& target, bool breakable) {
        const std::string path = std::string("walls.") + target.model;
        std::set<std::string> keys{"wood", "stone", "iron"};
        if (breakable) keys.insert("health");
        const auto& json = in.object(walls, "walls", target.model, keys);
        materials(json, path, target.cost);
        if (breakable) in.number(json, path, "health", target.health, 1, 1e6); // unzerstörbar ist nur der Graben
    };
    for (std::size_t i = 1; i < wallStages.size(); ++i) stage(wallStages[i], true);
    for (std::size_t i = 1; i < gateStages.size(); ++i) stage(gateStages[i], true);
    stage(ditchStages[1], false);

    const auto& traps = in.object(root, "", "traps", {"fuseSeconds", "boulderSpeed", "beamSpeed", "beamTurns", "beamReload", "beamBrake", "boulder", "barrel", "beam"});
    in.number(traps, "traps", "fuseSeconds", fuseSeconds, 0, 10);
    in.number(traps, "traps", "boulderSpeed", boulderSpeed, 1, 40);
    in.number(traps, "traps", "beamSpeed", beamSpeed, 1, 20);
    in.number(traps, "traps", "beamTurns", beamTurns, .25, 10);
    in.number(traps, "traps", "beamReload", beamReload, 1, 120);
    in.number(traps, "traps", "beamBrake", beamBrake, 0, 1);
    for (auto& kind : trapKinds) {
        const std::string path = std::string("traps.") + kind.id;
        const auto& json = in.object(traps, "traps", kind.id, {"wood", "stone", "iron", "damage", "radius", "push"});
        materials(json, path, kind.cost);
        in.number(json, path, "damage", kind.damage, 0, 1e5);
        in.number(json, path, "push", kind.push, 0, 20);
        in.number(json, path, "radius", kind.radius, .3, std::string(kind.id) == "boulder" ? 2 : 20); // der Stein muss durch die Straße passen
    }

    const auto& chest = in.object(root, "", "chest", {"gold", "wood", "stone", "iron"});
    in.number(chest, "chest", "gold", chestGold, 0, 99999);
    materials(chest, "chest", chestMaterials);

    const auto& hero = in.object(root, "", "hero", {"health", "damage", "interval", "speed", "restPerSecond", "guard", "notice"});
    in.number(hero, "hero", "health", heroHealth, 1, 1e5);
    in.number(hero, "hero", "damage", heroDamage, 0, 1e5);
    in.number(hero, "hero", "interval", heroInterval, .1, 60);
    in.number(hero, "hero", "speed", heroSpeed, .5, 20);
    in.number(hero, "hero", "restPerSecond", heroRest, 0, 1e4);
    in.number(hero, "hero", "guard", heroGuard, 0, 50);
    in.number(hero, "hero", "notice", heroNotice, 3, 40);

    const auto finds = [&](const char* name, std::array<LairKind, lairCount>& kinds) {
        const auto& list = in.list(root, "", name, kinds.size());
        for (std::size_t i = 0; in.ok() && i < kinds.size(); ++i) {
            const std::string here = std::string(name) + "[" + std::to_string(i) + "]";
            auto& kind = kinds[i];
            const auto& json = in.object(list[i], here, "", {"guards", "boss", "gold", "wood", "stone", "iron", "points"});
            in.number(json, here, "boss", kind.boss, 1, 20);
            in.number(json, here, "gold", kind.gold, 0, 99999);
            in.number(json, here, "points", kind.points, 0, 99);
            materials(json, here, kind.loot);
            kind.guards.clear();
            if (!json.at("guards").isArray() || json.at("guards").arr.empty() || json.at("guards").arr.size() > 9) { in.fail(here + ".guards", "braucht 1 bis 9 Gegner"); break; }
            for (const auto& name : json.at("guards").arr) {
                const EnemyType* found = nullptr;
                for (const auto* type : enemyTypes)
                    if (name.asString() == type->id && type != &kingType) found = type;
                if (!found) { in.fail(here + ".guards", "unbekannter Gegner \"" + name.asString() + "\""); break; }
                kind.guards.push_back(found);
            }
        }
    };
    finds("lairs", lairKinds);
    finds("crypt", cryptKinds);
    finds("ways", wayKinds);

    const auto& growth = in.object(root, "", "growth", {"levels", "xpPerGold", "chestXp", "findXp", "blade", "storm", "guard", "scout", "betterPerRank", "abilities"});
    in.numbers(growth, "growth", "levels", levelXp.data(), levelXp.size(), 1, 1e6);
    for (std::size_t i = 1; in.ok() && i < levelXp.size(); ++i)
        if (levelXp[i] <= levelXp[i - 1]) in.fail("growth.levels", "muss aufsteigen");
    in.number(growth, "growth", "xpPerGold", xpPerGold, 0, 100);
    in.number(growth, "growth", "chestXp", chestXp, 0, 1e4);
    in.number(growth, "growth", "findXp", findXp, 0, 1e4);
    const auto aspect = [&](const char* name, std::set<std::string> keys) -> const fuhglgraphics::io::Json& { return in.object(growth, "growth", name, keys); };
    const auto steps = [&](const fuhglgraphics::io::Json& json, const char* name, const char* key, HeroSteps& to, double most) {
        to[0] = 0.f;
        in.numbers(json, std::string("growth.") + name, key, to.data() + 1, heroSkillLevels, 0, most);
    };
    const auto& blade = aspect("blade", {"damage", "leech"});
    steps(blade, "blade", "damage", skillDamage, 10);
    in.number(blade, "growth.blade", "leech", leech, 0, 100);
    const auto& storm = aspect("storm", {"spark", "quicker"});
    steps(storm, "storm", "spark", skillSpark, 10);
    in.number(storm, "growth.storm", "quicker", quicker, 0, .9);
    const auto& guard = aspect("guard", {"health", "armour", "rise"});
    steps(guard, "guard", "health", skillHealth, 1e4);
    steps(guard, "guard", "armour", skillArmour, .9);
    in.number(guard, "growth.guard", "rise", riseHealth, .05, 1);
    const auto& scout = aspect("scout", {"speed", "rest", "loot"});
    steps(scout, "scout", "speed", skillSpeed, 2);
    steps(scout, "scout", "rest", skillRest, 20);
    steps(scout, "scout", "loot", skillLoot, 10);
    in.number(growth, "growth", "betterPerRank", betterPerRank, 0, 2);
    // Jede Fähigkeit nennt genau die Werte, die sie braucht.
    static const std::array<std::set<std::string>, heroAbilities> needs{{{"wait", "damage", "radius", "push"}, {"wait", "seconds", "beat", "damage", "radius", "push"}, {"wait", "damage", "reach", "targets"},
        {"wait", "seconds", "beat", "damage", "radius", "reach", "targets"}, {"wait", "seconds", "pace", "armour"}, {"wait", "share"}, {"wait", "seconds", "pace", "armour"}, {"wait", "seconds", "share"}}};
    std::set<std::string> names;
    for (const auto& kind : abilityKinds) names.insert(kind.id);
    const auto& abilities = in.object(growth, "growth", "abilities", names);
    for (std::size_t i = 0; in.ok() && i < abilityKinds.size(); ++i) {
        const std::string path = std::string("growth.abilities.") + abilityKinds[i].id;
        const auto& json = in.object(abilities, "growth.abilities", abilityKinds[i].id, needs[i]);
        auto& values = abilityValues[i] = {};
        const auto read = [&](const char* key, auto& to, double min, double max) { if (needs[i].count(key)) in.number(json, path, key, to, min, max); };
        read("wait", values.wait, .5, 600);
        read("seconds", values.seconds, .5, 120);
        read("beat", values.beat, .1, 10);
        read("damage", values.damage, 0, 100);
        read("radius", values.radius, .5, 20);
        read("push", values.push, 0, 20);
        read("reach", values.reach, 3, 40);
        read("share", values.share, .01, 10);
        read("pace", values.pace, 1, 5);
        read("armour", values.armour, 0, .9);
        read("targets", values.targets, 1, 30);
    }

    const auto& gear = in.object(root, "", "gear", {"chance", "mostArmour", "damage", "health", "armour", "speed", "loot"});
    in.numbers(gear, "gear", "chance", findChance.data(), findChance.size(), 0, 1);
    in.number(gear, "gear", "mostArmour", mostArmour, 0, .95);
    constexpr const char* values[gearStats] = {"damage", "health", "armour", "speed", "loot"};
    for (int stat = 0; stat < gearStats; ++stat) in.numbers(gear, "gear", values[stat], gearValues[std::size_t(stat)].data(), rarities, 0, stat == HealthStat ? 1e4 : 10);

    const auto& journey = in.object(root, "", "journey", {"lives", "toughPerPlace", "toughPerLevel", "arrival", "supplies"});
    in.number(journey, "journey", "lives", placeLives, 1, 999);
    in.number(journey, "journey", "toughPerPlace", toughPerPlace, 0, 5);
    in.number(journey, "journey", "toughPerLevel", toughPerLevel, 0, 2);
    const auto goods = [&](const fuhglgraphics::io::Json& parent, const std::string& path, const std::string& key, int& gold, Materials& stock) {
        const auto& json = in.object(parent, path, key, {"gold", "wood", "stone", "iron"});
        in.number(json, path + "." + key, "gold", gold, 0, 99999);
        materials(json, path + "." + key, stock);
    };
    goods(journey, "journey", "arrival", arrivalGold, arrivalStock);
    std::set<std::string> homes;
    for (const auto& place : places) if (*place.level) homes.insert(place.level);
    const auto& sent = in.object(journey, "journey", "supplies", homes);
    for (const auto& name : homes) goods(sent, "journey.supplies", name, supplies[name].gold, supplies[name].stock);

    error = in.error;
    return in.ok();
}

inline bool loadBalance(const std::string& path, std::string& error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) { error = path + " fehlt oder ist nicht lesbar"; return false; }
    const std::string text{std::istreambuf_iterator<char>(file), {}};
    fuhglgraphics::io::Json root;
    if (!fuhglgraphics::io::parseJson(text, root, &error)) { error = path + ": " + error; return false; }
    if (!readBalance(root, error)) { error = path + ": " + error; return false; }
    return true;
}

} // namespace towerdefense
