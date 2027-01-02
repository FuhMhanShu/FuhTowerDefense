// M4: Lädt alle Spielwerte aus balance.json, einmal beim Start. Streng: Fehlt ein Wert, ist einer unbekannt oder
// unsinnig, startet das Spiel nicht und nennt die Stelle, z. B. "towers.archer.levels[1].damage".
#pragma once

#include "rage.hpp"
#include "enemies.hpp"
#include "held.hpp"
#include "journey.hpp"
#include "story.hpp"
#include "gear.hpp"
#include "lairs.hpp"
#include "sky.hpp"
#include "skillkinds.hpp"
#include "texts.hpp"
#include "towers.hpp"
#include "trapkinds.hpp"
#include "works.hpp"

#include <fuhglgraphics/io/json.hpp>

#include <cmath>
#include <filesystem>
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

    /// Gold und Baustoffe.
    void goods(const Json& parent, const std::string& path, const std::string& key, int& gold, Materials& stock) {
        const std::string here = join(path, key);
        const Json& json = object(parent, path, key, {"gold", "wood", "stone", "iron"});
        for (const auto& [name, value] : {std::pair<const char*, int*>{"gold", &gold}, {"wood", &stock.wood}, {"stone", &stock.stone}, {"iron", &stock.iron}})
            number(json, here, name, *value, 0, 99999);
    }
    /// Ein Text, der auf die Anzeige passt.
    std::string line(const Json& parent, const std::string& path, const std::string& key, std::size_t most) {
        const Json& json = parent.at(key);
        if (!json.isString() || json.str.empty()) { fail(join(path, key), "fehlt oder ist kein Text"); return {}; }
        if (json.str.size() > most) fail(join(path, key), "ist länger als " + std::to_string(most) + " Zeichen");
        return json.str;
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
    in.object(root, "balance.json", "", {"formatVersion", "time", "towers", "skills", "enemies", "nights", "placeNights", "sides", "build", "tutorialNight", "walls", "traps", "free", "fire", "rage", "bonus", "story", "chest", "hero", "lairs", "crypt", "cave", "growth", "gear", "journey", "ways", "endless"});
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
        std::set<std::string> parts{"minRange", "speed", "arc", "muzzle", "push", "levels"};
        if (type.splits()) for (const auto& way : type.paths) parts.insert(way.id);
        const auto& json = in.object(towers, "towers", type.id, parts);
        in.number(json, path, "minRange", type.minRange, 0, 100);
        in.number(json, path, "speed", type.speed, 1, 200);
        in.number(json, path, "arc", type.arc, 0, 2);
        in.number(json, path, "muzzle", type.muzzle, 0, 10);
        in.number(json, path, "push", type.push, 0, 20);
        const auto read = [&](const Json& from, const std::string& here, TowerLevel& level, const std::string& special, bool high) {
            std::set<std::string> keys{"cost", "damage", "interval", "range", "splash", "slow", "slowSeconds"};
            if (magic) keys.insert("mana");
            if (high) keys.insert("iron");
            if (!special.empty()) keys.insert(special);
            const auto& row = in.object(from, here, "", keys);
            if (magic) in.number(row, here, "mana", level.mana, 0, 1e5);
            if (level.mana > manaMax) in.fail(here + ".mana", "ist größer als manaMax, der Turm könnte nie schießen");
            in.number(row, here, "cost", level.cost, 0, 99999);
            if (high) in.number(row, here, "iron", level.iron, 0, 999);
            in.number(row, here, "damage", level.damage, 0, 1e5);
            in.number(row, here, "interval", level.interval, .05, 60);
            in.number(row, here, "range", level.range, 1, 200);
            in.number(row, here, "splash", level.splash, 0, 50);
            in.number(row, here, "slow", level.slow, 0, .8);
            in.number(row, here, "slowSeconds", level.slowSeconds, 0, 60);
            if (special == "crew") in.number(row, here, "crew", level.crew, 1, 5);
            if (special == "pierce") in.number(row, here, "pierce", level.pierce, 0, 50);
            if (special == "pieces") in.number(row, here, "pieces", level.pieces, 0, 12);
            if (special == "fireSeconds") in.number(row, here, "fireSeconds", level.fireSeconds, 0, 30);
            if (level.range <= type.minRange) in.fail(here + ".range", "muss größer als minRange sein");
        };
        const bool archer = &type == &towerTypes[0];
        const auto& levels = in.list(json, path, "levels", type.levels.size());
        for (std::size_t i = 0; in.ok() && i < type.levels.size(); ++i) read(levels[i], path + ".levels[" + std::to_string(i) + "]", type.levels[i], archer ? "crew" : "", false);
        for (auto& way : type.paths) {
            if (!way.id) continue;
            const std::string id = way.id;
            const auto& list = in.list(json, path, way.id, way.levels.size());
            for (std::size_t i = 0; in.ok() && i < way.levels.size(); ++i)
                read(list[i], path + "." + id + "[" + std::to_string(i) + "]", way.levels[i], id == "volley" ? "crew" : id == "sniper" ? "pierce" : id == "hail" ? "pieces" : "fireSeconds", true);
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

    const auto& enemies = in.object(root, "", "enemies", {"zombie", "runner", "tank", "thrower", "crawler", "plague", "knight", "siege", "fiddler", "drummer", "tubist", "maestro", "hound", "torchbearer", "digger", "ram", "king", "hunter", "giant", "prince"});
    for (auto* type : enemyTypes) {
        const std::string path = std::string("enemies.") + type->id;
        std::set<std::string> keys{"health", "lives", "gold", "points", "arriveDistance", "strength"};
        const bool throws = throwsAt(*type);
        const bool drives = playsMusic(*type) || type == &princeType;
        if (drives) keys.insert("aura");
        if (type == &giantType) keys.insert("rounds");
        if (type == &siegeType) keys.insert({"rounds", "cargoEvery"});
        if (throws) keys.insert({"throwRange", "throwDamage", "throwInterval"});
        if (type == &plagueType || type == &torchType) keys.insert({"burstRadius", "burstDamage"});
        if (type == &torchType) keys.insert("fireSeconds");
        if (type == &diggerType) keys.insert("raise");
        if (isLeader(*type)) keys.insert({"helper", "helpers", "ragePace", "rageStrength"});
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
        if (type == &giantType) in.number(json, path, "rounds", type->rounds, 1, 1000);
        if (drives) {
            const auto& aura = in.object(json, path, "aura", {"radius", "speed", "strength", "armour"});
            in.number(aura, path + ".aura", "radius", type->auraRadius, .5, 60);
            in.number(aura, path + ".aura", "speed", type->auraSpeed, 1, 4);
            in.number(aura, path + ".aura", "strength", type->auraStrength, 1, 20);
            in.number(aura, path + ".aura", "armour", type->auraArmour, 0, .9);
        }
        if (type == &torchType) in.number(json, path, "fireSeconds", type->fireSeconds, 0, 60);
        if (type == &diggerType) {
            const auto& raise = in.object(json, path, "raise", {"seconds", "count", "most"});
            in.number(raise, path + ".raise", "seconds", type->raiseSeconds, 1, 600);
            in.number(raise, path + ".raise", "count", type->raiseCount, 1, 20);
            in.number(raise, path + ".raise", "most", type->raiseMost, 0, 100);
        }
        if (type == &plagueType || type == &torchType) {
            in.number(json, path, "burstRadius", type->burstRadius, 0, 20);
            in.number(json, path, "burstDamage", type->burstDamage, 0, 1e5);
        }
        if (isLeader(*type)) {
            type->helper = nullptr;
            for (const auto* other : enemyTypes)
                if (!isLeader(*other) && json.at("helper").asString() == other->id) type->helper = other;
            if (in.ok() && !type->helper) in.fail(path + ".helper", "unbekannter Gegner \"" + json.at("helper").asString() + "\"");
            in.number(json, path, "helpers", type->helpers, 0, 60);
            in.number(json, path, "ragePace", type->ragePace, .1, 5);
            in.number(json, path, "rageStrength", type->rageStrength, .01, 1e5);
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
                kings += isLeader(*type) ? count : 0;
                for (int k = 0; k < count; ++k) order.emplace_back(isLeader(*type) ? 2.0 : (double(k) + .5) / double(count), type); // der Anführer kommt zuletzt
            }
            if (in.ok() && order.empty()) in.fail(path, "braucht mindestens einen Gegner");
            std::stable_sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            for (std::size_t k = 0; k < order.size(); ++k) night.push_back({order[k].second, at + spawnSeconds * double(k)});
        }
        std::stable_sort(night.begin(), night.end(), [](const Arrival& a, const Arrival& b) { return a.at < b.at; });
        if (in.ok() && night.size() > 4000) in.fail(here, "hat mehr als 4000 Gegner");
        if (in.ok() && kings > 1) in.fail(here, "höchstens ein Anführer je Nacht");
    };
    const auto readNights = [&](const Json& list, const std::string& path, Nights& all) { // die Zahl der Nächte steht in der Datei
        if (!list.isArray() || list.arr.empty() || list.arr.size() > 14) { in.fail(path, "braucht 1 bis 14 Nächte"); return; }
        all.assign(list.arr.size(), {});
        for (std::size_t day = 0; in.ok() && day < all.size(); ++day) readNight(list[day], path + "[" + std::to_string(day) + "]", all[day]);
    };
    readNights(root.at("nights"), "nights", nights);
    // Orte mit eigenen Nächten, zum Beispiel mit der Totenkapelle.
    placeNights.clear();
    if (!root.at("placeNights").isObject()) in.fail("placeNights", "fehlt oder ist kein Objekt");
    else
        for (const auto& [place, own] : root.at("placeNights").obj) readNights(own, "placeNights." + place, placeNights[place]);
    const auto& build = in.object(root, "", "build", {"crews", "help", "archer", "catapult", "frost", "magic", "wall", "ditch", "trap", "repair", "kitsPerLair", "kitChest"});
    in.number(build, "build", "crews", buildCrews, 1, 8);
    in.number(build, "build", "help", buildHelp, 1, 10);
    in.number(build, "build", "trap", trapSeconds, 0, 600);
    in.number(build, "build", "repair", repairSeconds, 0, 600);
    in.number(build, "build", "kitsPerLair", lairKits, 0, 9);
    in.number(build, "build", "kitChest", landKitEvery, 1, 99);
    for (const auto& [key, list] : {std::pair{"archer", &towerSeconds[0]}, {"catapult", &towerSeconds[1]}, {"frost", &towerSeconds[2]}, {"magic", &towerSeconds[3]}, {"wall", &wallSeconds}, {"ditch", &ditchBuildSeconds}}) {
        list->clear();
        if (!in.ok()) break;
        if (!build.at(key).isArray() || build.at(key).arr.empty()) { in.fail(std::string("build.") + key, "braucht je Stufe eine Dauer"); break; }
        for (const auto& value : build.at(key).arr) {
            if (!value.isNumber() || value.number < 0.0 || value.number > 600.0) { in.fail(std::string("build.") + key, "0 bis 600 Sekunden"); break; }
            list->push_back(float(value.number));
        }
    }
    sides.clear();
    if (!root.at("sides").isObject()) in.fail("sides", "fehlt oder ist kein Objekt");
    else
        for (const auto& [place, own] : root.at("sides").obj) {
            const std::string path = "sides." + place;
            const auto& json = in.object(root.at("sides"), "sides", place.c_str(), {"from", "share"});
            if (!in.ok()) break;
            Side side{json.at("from").asString(), {}};
            if (side.from.empty() || !json.at("share").isArray() || json.at("share").arr.size() != nightsOf(place).size()) { in.fail(path, "braucht from und je Nacht einen Anteil in share"); break; }
            for (const auto& share : json.at("share").arr) {
                if (!share.isNumber() || share.number < 0.0 || share.number > .6) { in.fail(path, "share: 0 bis 0,6"); break; }
                side.share.push_back(float(share.number));
            }
            sides[place] = std::move(side);
        }
    if (in.ok()) readNight(root.at("tutorialNight"), "tutorialNight", tutorialNight);

    const auto materials = [&](const fuhglgraphics::io::Json& json, const std::string& path, Materials& cost) {
        in.number(json, path, "wood", cost.wood, 0, 999);
        in.number(json, path, "stone", cost.stone, 0, 999);
        in.number(json, path, "iron", cost.iron, 0, 999);
    };
    const auto& walls = in.object(root, "", "walls", {"acceptedDetour", "ditchFill", "fence", "palisade", "stone-wall", "gate", "iron-gate", "ditch", "oil-ditch"});
    in.number(walls, "walls", "acceptedDetour", acceptedDetour, 1, 1000);
    in.number(walls, "walls", "ditchFill", ditchFill, 1, 1e6);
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
    for (std::size_t i = 1; i < ditchStages.size(); ++i) stage(ditchStages[i], false);

    const auto& fire = in.object(root, "", "fire", {"damage", "seconds", "spread", "chain", "ditchSeconds", "ditchReach", "puddleSeconds", "puddleRadius", "inRain"});
    in.number(fire, "fire", "damage", burnDamage, 0, 1000);
    in.number(fire, "fire", "seconds", burnSeconds, .1, 60);
    in.number(fire, "fire", "spread", burnSpread, 0, 10);
    in.number(fire, "fire", "chain", burnChain, 0, 20);
    in.number(fire, "fire", "ditchSeconds", ditchSeconds, 1, 120);
    in.number(fire, "fire", "ditchReach", ditchReach, 0, 6);
    in.number(fire, "fire", "puddleSeconds", puddleSeconds, .5, 60);
    in.number(fire, "fire", "puddleRadius", barrelPuddle, .5, 15);
    in.number(fire, "fire", "inRain", fireInRain, .1, 1);

    const auto& rage = in.object(root, "", "rage", {"need", "seriesSeconds", "seriesStep", "seriesBonus", "seriesMost", "arrows", "roller", "valkyries"});
    in.number(rage, "rage", "need", rageNeed, 1, 10000);
    in.number(rage, "rage", "seriesSeconds", seriesSeconds, .1, 60);
    in.number(rage, "rage", "seriesStep", seriesStep, 1, 1000);
    in.number(rage, "rage", "seriesBonus", seriesBonus, 0, 10);
    in.number(rage, "rage", "seriesMost", seriesMost, 0, 100);
    for (int i = 0; i < powerCount; ++i) {
        const std::string id = powerKinds[std::size_t(i)].id, path = "rage." + id;
        auto& values = powerValues[std::size_t(i)];
        std::set<std::string> keys{"seconds", "damage", "radius", "push"};
        keys.insert(i == FireRoller ? "speed" : "beat");
        if (i == ValkyrieStorm) keys.insert("heal");
        const auto& json = in.object(rage, "rage", id, keys);
        in.number(json, path, "seconds", values.seconds, .1, 60);
        in.number(json, path, "damage", values.damage, 0, 1e5);
        in.number(json, path, "radius", values.radius, .1, 20);
        in.number(json, path, "push", values.push, 0, 20);
        if (i == FireRoller) in.number(json, path, "speed", values.speed, 1, 60);
        else in.number(json, path, "beat", values.beat, .02, 10);
        if (i == ValkyrieStorm) in.number(json, path, "heal", values.heal, 0, 1);
    }
    const auto& prize = in.object(root, "", "bonus", {"every", "seconds", "gold", "doubleSeconds", "doubleFactor", "frostSeconds", "frostSlow"});
    in.number(prize, "bonus", "every", bonusEvery, 2, 100000);
    in.number(prize, "bonus", "seconds", bonusSeconds, 3, 300);
    in.number(prize, "bonus", "gold", bonusGold, 0, 99999);
    in.number(prize, "bonus", "doubleSeconds", doubleSeconds, 0, 300);
    in.number(prize, "bonus", "doubleFactor", doubleFactor, 1, 20);
    in.number(prize, "bonus", "frostSeconds", frostSeconds, 0, 300);
    in.number(prize, "bonus", "frostSlow", frostSlow, 0, .95);

    const auto& tale = in.object(root, "", "story", {"kingHealth", "bellDamage", "bellPush", "bellStrokes", "bellBeat", "vineRadius", "vineSlow", "vineEvery", "vineSeconds"});
    in.number(tale, "story", "kingHealth", finalKingHealth, 1, 100);
    in.number(tale, "story", "bellDamage", bellDamage, 0, 1e5);
    in.number(tale, "story", "bellPush", bellPush, 0, 20);
    in.number(tale, "story", "bellStrokes", bellStrokes, 1, 12);
    in.number(tale, "story", "bellBeat", bellBeat, .2, 10);
    in.number(tale, "story", "vineRadius", vineRadius, 1, 40);
    in.number(tale, "story", "vineSlow", vineSlow, 0, .95);
    in.number(tale, "story", "vineEvery", vineEvery, 1, 600);
    in.number(tale, "story", "vineSeconds", vineSeconds, 0, 60);
    if (in.ok() && !placeNights.count(bellNight)) in.fail(std::string("placeNights.") + bellNight, "fehlt: die Nacht, in der die Glocke gegossen wird");
    if (in.ok() && placeNights.at(bellNight).size() != 1) in.fail(std::string("placeNights.") + bellNight, "braucht genau eine Nacht");

    const auto& endless = in.object(root, "", "endless", {"first", "perNight", "most", "bossEvery", "toughPerNight", "packSeconds", "gold", "lives", "share", "tough"});
    in.number(endless, "endless", "first", sturmFirst, 1, 500);
    in.number(endless, "endless", "perNight", sturmMore, 0, 200);
    in.number(endless, "endless", "most", sturmMost, 1, 480);
    in.number(endless, "endless", "bossEvery", sturmFeast, 2, 50);
    in.number(endless, "endless", "toughPerNight", sturmTough, 0, 5);
    in.number(endless, "endless", "packSeconds", sturmPack, 1, 120);
    in.number(endless, "endless", "lives", sturmLives, 0, 1000);
    std::array<float, 3> gold{}, share{}, tough{};
    in.numbers(endless, "endless", "gold", gold.data(), 3, 0, 1e5);
    in.numbers(endless, "endless", "share", share.data(), 3, .1, 5);
    in.numbers(endless, "endless", "tough", tough.data(), 3, 0, 10);
    sturmGold = int(gold[0]), sturmGoldMore = int(gold[1]), sturmGoldMost = int(gold[2]);
    for (std::size_t i = 0; i < 3; ++i) sturmGrades[i].share = share[i], sturmGrades[i].tough = tough[i];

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

    const auto& more = in.object(root, "", "free", {"towers", "traps", "sections", "rise"});
    in.number(more, "free", "towers", moreTowers, 0, 20);
    in.number(more, "free", "traps", moreTraps, 0, 40);
    in.number(more, "free", "sections", moreSections, 0, 80);
    in.number(more, "free", "rise", priceRise, 0, 10);

    const auto& chest = in.object(root, "", "chest", {"gold", "wood", "stone", "iron"});
    in.number(chest, "chest", "gold", chestGold, 0, 99999);
    materials(chest, "chest", chestMaterials);

    const auto& hero = in.object(root, "", "hero", {"health", "damage", "interval", "speed", "restPerSecond", "guard", "notice", "criticalChance", "criticalMultiplier"});
    in.number(hero, "hero", "health", heroHealth, 1, 1e5);
    in.number(hero, "hero", "damage", heroDamage, 0, 1e5);
    in.number(hero, "hero", "interval", heroInterval, .1, 60);
    in.number(hero, "hero", "speed", heroSpeed, .5, 20);
    in.number(hero, "hero", "restPerSecond", heroRest, 0, 1e4);
    in.number(hero, "hero", "guard", heroGuard, 0, 50);
    in.number(hero, "hero", "notice", heroNotice, 3, 40);
    in.number(hero, "hero", "criticalChance", heroCriticalChance, 0, 1);
    in.number(hero, "hero", "criticalMultiplier", heroCriticalMultiplier, 1, 3);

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
                    if (name.asString() == type->id && !isLeader(*type)) found = type;
                if (!found) { in.fail(here + ".guards", "unbekannter Gegner \"" + name.asString() + "\""); break; }
                kind.guards.push_back(found);
            }
        }
    };
    finds("lairs", lairKinds);
    finds("crypt", cryptKinds);
    finds("cave", caveKinds);
    finds("ways", wayKinds);

    const auto& growth = in.object(root, "", "growth", {"levels", "xpPerGold", "chestXp", "findXp", "blade", "storm", "guard", "scout", "brew", "ambush", "betterPerRank", "abilities"});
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
    const auto& brew = aspect("brew", {"potency", "flasks"});
    steps(brew, "brew", "potency", skillBrew, 2);
    in.number(brew, "growth.brew", "flasks", masterFlasks, 1, 9);
    const auto& ambush = aspect("ambush", {"critical", "sharper"});
    steps(ambush, "ambush", "critical", skillCritical, .9);
    in.number(ambush, "growth.ambush", "sharper", sharper, 0, 5);
    in.number(growth, "growth", "betterPerRank", betterPerRank, 0, 2);
    // Jede Fähigkeit nennt genau die Werte, die sie braucht.
    static const std::array<std::set<std::string>, heroAbilities> needs{{{"wait", "damage", "radius", "push"}, {"wait", "seconds", "beat", "damage", "radius", "push"}, {"wait", "damage", "reach", "targets"},
        {"wait", "seconds", "beat", "damage", "radius", "reach", "targets"}, {"wait", "seconds", "pace", "armour"}, {"wait", "share"}, {"wait", "seconds", "pace", "armour"}, {"wait", "seconds", "share"},
        {"wait", "seconds", "damage", "radius", "reach", "share", "targets"}, {"wait", "seconds", "beat", "damage", "radius", "share"}, {"wait", "seconds", "pace"}, {"wait", "seconds", "damage", "radius", "share"}}};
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

    const auto& gear = in.object(root, "", "gear", {"chance", "drop", "perLevel", "extra", "set", "mostArmour", "mostReady", "damage", "health", "armour", "speed", "loot", "pace", "ready", "rest", "leech", "rage", "powers"});
    in.numbers(gear, "gear", "chance", findChance.data(), findChance.size(), 0, 1);
    in.number(gear, "gear", "drop", dropChance, 0, 1);
    in.number(gear, "gear", "perLevel", gearPerLevel, 0, 1);
    in.number(gear, "gear", "extra", extraShare, .1, 2);
    in.number(gear, "gear", "set", setChance, 0, 1);
    in.number(gear, "gear", "mostArmour", mostArmour, 0, .95);
    in.number(gear, "gear", "mostReady", mostReady, 0, .9);
    for (int stat = 0; stat < gearStats; ++stat) in.numbers(gear, "gear", statKeys[std::size_t(stat)], gearValues[std::size_t(stat)].data(), rarities, .001, stat == HealthStat ? 1e4 : 10);
    const auto& special = in.object(gear, "gear", "powers", {"whirlEvery", "flameEvery", "spark", "rise", "stormSeconds", "berserkBelow", "berserk", "harvest", "dwarfGold"});
    in.number(special, "gear.powers", "whirlEvery", gearPowerValues.whirlEvery, 2, 99);
    in.number(special, "gear.powers", "flameEvery", gearPowerValues.flameEvery, 2, 99);
    in.number(special, "gear.powers", "spark", gearPowerValues.spark, 0, 5);
    in.number(special, "gear.powers", "rise", gearPowerValues.rise, 0, 1);
    in.number(special, "gear.powers", "stormSeconds", gearPowerValues.stormSeconds, 1, 99);
    in.number(special, "gear.powers", "berserkBelow", gearPowerValues.berserkBelow, 0, 1);
    in.number(special, "gear.powers", "berserk", gearPowerValues.berserk, 1, 9);
    in.number(special, "gear.powers", "harvest", gearPowerValues.harvest, 0, 99);
    in.number(special, "gear.powers", "dwarfGold", gearPowerValues.dwarfGold, 0, 999);

    const auto& journey = in.object(root, "", "journey", {"lives", "toughPerPlace", "toughPerLevel", "toughPerNight", "toughNights", "toughPlaces", "arrival"});
    in.number(journey, "journey", "lives", placeLives, 1, 999);
    in.number(journey, "journey", "toughPerPlace", toughPerPlace, 0, 5);
    in.number(journey, "journey", "toughPerLevel", toughPerLevel, 0, 2);
    in.number(journey, "journey", "toughPerNight", toughPerNight, 0, 2);
    toughNights.clear();
    if (!journey.at("toughNights").isObject()) in.fail("journey.toughNights", "fehlt oder ist kein Objekt");
    else for (const auto& [place, value] : journey.at("toughNights").obj) {
        if (!value.isNumber() || value.number < 0.0 || value.number > 2.0) { in.fail("journey.toughNights." + place, "0 bis 2"); break; }
        toughNights[place] = float(value.number);
    }
    in.number(journey, "journey", "toughPlaces", toughPlaces, 0, 99);
    in.goods(journey, "journey", "arrival", arrivalGold, arrivalStock);

    error = in.error;
    return in.ok();
}

/// assets/reise.json: Orte, Straßen und Dungeons am Weg. `exists` sagt, ob es ein Level schon gibt.
template <class Exists>
bool readJourney(const fuhglgraphics::io::Json& root, const Exists& exists, std::string& error) {
    using Json = fuhglgraphics::io::Json;
    BalanceReader in;
    in.object(root, "reise.json", "", {"formatVersion", "map", "places", "roads", "ways"});
    const Json& map = in.object(root, "", "map", {"west", "east", "south", "north"});
    float west = 0.f, east = 1.f, south = 0.f, north = 1.f;
    in.number(map, "map", "west", west, -180, 180);
    in.number(map, "map", "east", east, west + .01, 180);
    in.number(map, "map", "south", south, -90, 90);
    in.number(map, "map", "north", north, south + .01, 90);
    for (const char* key : {"places", "roads", "ways"}) if (!root.at(key).isArray()) in.fail(key, "fehlt oder ist keine Liste");
    if (in.ok() && root.at("places").arr.empty()) in.fail("places", "braucht mindestens einen Ort");
    if (!in.ok()) { error = in.error; return false; }

    std::vector<Place> newPlaces;
    std::vector<Way> newWays;
    std::vector<std::array<int, 2>> newRoads;
    std::set<std::string> known;
    // Kennung, Name und Lage haben Orte und Dungeons gemeinsam.
    const auto common = [&](const Json& json, const std::string& path, std::string& id, auto& spot) {
        id = in.line(json, path, "id", 40);
        if (id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos) in.fail(path + ".id", "nur Kleinbuchstaben, Ziffern und Bindestrich");
        if (!known.insert(id).second) in.fail(path + ".id", id + " gibt es schon");
        spot.name = in.line(json, path, "name", 40);
        spot.about = in.line(json, path, "about", 40);
        const std::string label = in.line(json, path, "label", 5);
        if (in.ok() && label != "left" && label != "right") in.fail(path + ".label", "left oder right");
        spot.left = label == "left";
        float lon = west, lat = south;
        in.number(json, path, "lon", lon, west, east);
        in.number(json, path, "lat", lat, south, north);
        spot.x = (lon - west) / (east - west);
        spot.y = 1.f - (lat - south) / (north - south);
    };
    const auto placeId = [&](const Json& json, const std::string& where) {
        for (std::size_t i = 0; i < newPlaces.size(); ++i) if (json.isString() && json.str == newPlaces[i].id) return int(i);
        in.fail(where, "kein Ort mit dieser id");
        return 0;
    };
    const auto road = [&](const Json& json, const std::string& where) {
        std::array<int, 2> ends{};
        if (!json.isArray() || json.arr.size() != 2) { in.fail(where, "braucht genau zwei Orte"); return ends; }
        ends = {placeId(json.arr[0], where), placeId(json.arr[1], where)};
        if (in.ok() && ends[0] == ends[1]) in.fail(where, "braucht zwei verschiedene Orte");
        return ends;
    };
    for (std::size_t i = 0; in.ok() && i < root.at("places").arr.size(); ++i) {
        const std::string path = "places[" + std::to_string(i) + "]";
        const Json& json = in.object(root.at("places").arr[i], path, "", {"id", "name", "about", "lon", "lat", "label", "picture", "needs", "call", "thanks", "supply", "music", "finale"});
        if (!in.ok()) break;
        Place place;
        common(json, path, place.id, place);
        place.picture = in.line(json, path, "picture", 40);
        place.call = in.line(json, path, "call", 240);
        place.thanks = in.line(json, path, "thanks", 240);
        if (!json.at("music").isNull()) place.music = in.line(json, path, "music", 40);
        in.number(json, path, "needs", place.needs, 0, 99);
        place.finale = json.contains("finale") && json.at("finale").boolean;
        in.goods(json, path, "supply", place.supply.gold, place.supply.stock);
        if (in.ok() && exists(place.id)) place.level = place.id;
        newPlaces.push_back(std::move(place));
    }
    if (in.ok() && (newPlaces.front().level.empty() || newPlaces.front().needs != 0)) in.fail("places[0]", "hier beginnt die Reise: braucht ein Level und needs 0");
    for (std::size_t i = 0; in.ok() && i < root.at("roads").arr.size(); ++i) newRoads.push_back(road(root.at("roads").arr[i], "roads[" + std::to_string(i) + "]"));
    for (std::size_t i = 0; in.ok() && i < root.at("ways").arr.size(); ++i) {
        const std::string path = "ways[" + std::to_string(i) + "]";
        const Json& json = in.object(root.at("ways").arr[i], path, "", {"id", "name", "about", "lon", "lat", "label", "road", "text", "keeper"});
        if (!in.ok()) break;
        Way way;
        common(json, path, way.level, way);
        way.text = in.line(json, path, "text", 240);
        way.keeper = in.line(json, path, "keeper", 40);
        way.road = road(json.at("road"), path + ".road");
        if (in.ok() && !exists(way.level)) in.fail(path + ".id", "levels/" + way.level + ".json fehlt");
        newWays.push_back(std::move(way));
    }
    // Niemand darf auf einen Ruf warten, der nie kommt.
    int playable = 0;
    for (const auto& place : newPlaces) playable += !place.level.empty();
    for (const auto& place : newPlaces) if (in.ok() && !place.level.empty() && place.needs >= playable) in.fail(place.id + ".needs", "so viele andere Orte gibt es nicht");
    error = in.error;
    if (!in.ok()) return false;
    places = std::move(newPlaces);
    ways = std::move(newWays);
    roads = std::move(newRoads);
    return true;
}

/// assets/geschichte.json: Personen, Szenen und Abspann.
inline bool readStory(const fuhglgraphics::io::Json& root, std::string& error) {
    using Json = fuhglgraphics::io::Json;
    BalanceReader in;
    in.object(root, "geschichte.json", "", {"formatVersion", "people", "scenes", "credits"});
    for (const char* key : {"people", "scenes", "credits"}) if (!root.at(key).isArray()) in.fail(key, "fehlt oder ist keine Liste");
    if (!in.ok()) { error = in.error; return false; }
    std::vector<Person> newPeople;
    std::vector<Scene> newScenes;
    std::vector<Told> newCredits;
    std::set<std::string> known;
    const auto allowed = [&](const Json& json, const std::string& path, const std::set<std::string>& keys) {
        if (!json.isObject()) { in.fail(path, "ist kein Objekt"); return; }
        for (const auto& [name, value] : json.obj) if (!keys.count(name)) in.fail(path + "." + name, "unbekannt (Tippfehler?)");
    };
    for (std::size_t i = 0; in.ok() && i < root.at("people").arr.size(); ++i) {
        const Json& json = root.at("people").arr[i];
        const std::string path = "people[" + std::to_string(i) + "]";
        allowed(json, path, {"id", "name", "picture"});
        newPeople.push_back({in.line(json, path, "id", 40), in.line(json, path, "name", 40), in.line(json, path, "picture", 40)});
        if (!known.insert(newPeople.back().id).second) in.fail(path + ".id", "gibt es schon");
    }
    known.clear();
    std::set<std::string> found;
    for (std::size_t i = 0; in.ok() && i < root.at("scenes").arr.size(); ++i) {
        const Json& json = root.at("scenes").arr[i];
        const std::string path = "scenes[" + std::to_string(i) + "]";
        allowed(json, path, {"id", "when", "place", "title", "picture", "part", "choice", "lines", "film", "teaches"});
        Scene scene;
        scene.id = in.line(json, path, "id", 40);
        scene.when = in.line(json, path, "when", 40);
        if (!known.insert(scene.id).second) in.fail(path + ".id", scene.id + " gibt es schon");
        if (in.ok() && std::find(sceneTriggers.begin(), sceneTriggers.end(), scene.when) == sceneTriggers.end()) in.fail(path + ".when", "kein bekannter Auslöser");
        if (json.isObject() && json.contains("place")) scene.place = in.line(json, path, "place", 40);
        if (in.ok() && json.contains("picture")) scene.picture = in.line(json, path, "picture", 40), scene.title = in.line(json, path, "title", 60);
        if (in.ok() && json.contains("part")) {
            scene.part = in.line(json, path, "part", 40);
            if (std::none_of(bellParts.begin(), bellParts.end(), [&](const BellPart& part) { return scene.part == part.id; })) in.fail(path + ".part", "kein Teil der Glocke");
            found.insert(scene.part);
        }
        if (in.ok() && json.contains("teaches")) {
            scene.teaches = in.line(json, path, "teaches", 40);
            if (callingOf(scene.teaches) < 0) in.fail(path + ".teaches", "keine Klasse");
        }
        scene.choice = in.ok() && json.contains("choice") && json.at("choice").boolean;
        if (in.ok() && json.contains("film")) { // die Worte stehen in der Zwischenszene
            scene.film = in.line(json, path, "film", 40);
            if (json.contains("lines") || json.contains("picture")) in.fail(path + ".film", "verträgt sich nicht mit lines und picture");
        } else if (in.ok() && (!json.at("lines").isArray() || json.at("lines").arr.empty())) in.fail(path + ".lines", "braucht mindestens eine Zeile oder film");
        if (in.ok() && scene.when == "last-night" && scene.film.empty()) in.fail(path + ".film", "nachts unterbricht der Kampf jedes Gespräch, nur ein Film hält die Zeit an");
        if (in.ok() && scene.film.empty())
            for (std::size_t k = 0; in.ok() && k < json.at("lines").arr.size(); ++k) {
                const Json& line = json.at("lines").arr[k];
                const std::string here = path + ".lines[" + std::to_string(k) + "]";
                if (!line.isArray() || line.arr.size() != 2 || !line.arr[0].isString() || !line.arr[1].isString() || line.arr[1].str.empty()) { in.fail(here, "braucht Person und Text"); break; }
                StoryLine text{-1, line.arr[1].str};
                for (std::size_t p = 0; p < newPeople.size(); ++p) if (newPeople[p].id == line.arr[0].str) text.who = int(p);
                if (text.who < 0 && !line.arr[0].str.empty()) in.fail(here, line.arr[0].str + " steht nicht in people");
                if (text.text.words.size() > 260) in.fail(here, "ist länger als 260 Zeichen");
                scene.lines.push_back(std::move(text));
            }
        newScenes.push_back(std::move(scene));
    }
    for (const auto& part : bellParts) if (in.ok() && !found.count(part.id)) in.fail("scenes", std::string("keine Szene bringt das Teil ") + part.id);
    for (std::size_t i = 0; in.ok() && i < root.at("credits").arr.size(); ++i) {
        if (!root.at("credits").arr[i].isString()) in.fail("credits[" + std::to_string(i) + "]", "ist kein Text");
        else newCredits.push_back(root.at("credits").arr[i].str);
    }
    if (!in.ok()) { error = in.error; return false; }
    people = std::move(newPeople);
    scenes = std::move(newScenes);
    storyCredits = std::move(newCredits);
    return true;
}

inline bool loadBalance(const std::string& path, std::string& error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) { error = path + " fehlt oder ist nicht lesbar"; return false; }
    const std::string text{std::istreambuf_iterator<char>(file), {}};
    fuhglgraphics::io::Json root;
    if (!fuhglgraphics::io::parseJson(text, root, &error)) { error = path + ": " + error; return false; }
    if (!readBalance(root, error)) { error = path + ": " + error; return false; }
    const auto folder = std::filesystem::path(path).parent_path();
    const auto journeyPath = folder / "assets" / "reise.json";
    std::ifstream journeyFile(journeyPath, std::ios::binary);
    if (!journeyFile) { error = journeyPath.string() + " fehlt oder ist nicht lesbar"; return false; }
    const std::string journeyText{std::istreambuf_iterator<char>(journeyFile), {}};
    fuhglgraphics::io::Json journey;
    const auto exists = [&](const std::string& id) { return std::filesystem::exists(folder / "levels" / (id + ".json")); };
    if (!fuhglgraphics::io::parseJson(journeyText, journey, &error) || !readJourney(journey, exists, error)) { error = journeyPath.string() + ": " + error; return false; }
    const auto storyPath = folder / "assets" / "geschichte.json";
    std::ifstream storyFile(storyPath, std::ios::binary);
    if (!storyFile) { error = storyPath.string() + " fehlt oder ist nicht lesbar"; return false; }
    const std::string storyText{std::istreambuf_iterator<char>(storyFile), {}};
    fuhglgraphics::io::Json story;
    if (!fuhglgraphics::io::parseJson(storyText, story, &error) || !readStory(story, error)) { error = storyPath.string() + ": " + error; return false; }
    return true;
}

} // namespace towerdefense
