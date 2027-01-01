// M5.2: Gräber und Höhlen. Am Tag erheben sich dort Untote, sobald der Held näher kommt. Sind alle besiegt, gehört ihm die Beute.
// Je weiter draußen, desto stärker die Wächter und desto besser der Fund. Jeden Morgen beginnt es von vorn.
#pragma once

#include "enemies.hpp"
#include "held.hpp"
#include "loot.hpp"
#include "plans.hpp"
#include "sections.hpp"
#include "texts.hpp"
#include "waves.hpp"
#include "works.hpp"

#include <array>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

constexpr int lairCount = 3;
struct LairKind {
    std::vector<const EnemyType*> guards;
    float boss = 1.f; ///< so vielfach sind Leben und Größe des ersten Wächters, über 1 heißt er Gruftherr
    int gold = 0, points = 0;
    Materials loot;
};
inline std::array<LairKind, lairCount> lairKinds, cryptKinds, caveKinds, wayKinds; ///< aus balance.json, von nah nach fern; in der Gruft; in der Drachenhöhle; in den Dungeons am Weg

/// `cellar`: Nummer in `cellars`, -1 = oben.
inline std::string lairName(int number, int cellar, int way = -1) {
    if (way >= 0) return number == lairCount ? ways[std::size_t(way)].keeper.str() : tr("lair.chamber", {{"number", number}});
    if (cellar >= 0) return number == lairCount ? cellars[std::size_t(cellar)].keeper.str() : cellars[std::size_t(cellar)].room.str() + " " + std::to_string(number);
    return number == lairCount ? tr("lair.cave") : tr("lair.grave", {{"number", number}});
}
inline std::string lairPart(const fuhgame::entity::Registry& registry) {
    const auto level = currentLevel(registry);
    return wayOf(level.id) >= 0 ? "way-" + level.id : level.dungeon ? cellars[std::size_t(std::max(0, cellarOf(level.id)))].part : "lairs";
}

constexpr float dragonBite = 1.8f; ///< so vielfach beißt und speit der Drache gegenüber dem Ritter

struct Lairs {
    struct State { bool awake = false, looted = false; std::vector<std::string> alive; };
    int day = 1, defeated = 0;
    std::array<State, lairCount> places;
    std::string message;
};

inline Json writeKept(const Lairs& lairs) {
    Json out = jsonObject();
    out.obj["day"] = json(lairs.day);
    out.obj["defeated"] = json(lairs.defeated);
    std::set<std::string> looted; // wer schon wach war, legt sich wieder hin
    for (std::size_t i = 0; i < lairs.places.size(); ++i)
        if (lairs.places[i].looted) looted.insert(std::to_string(i));
    out.obj["looted"] = json(looted);
    return out;
}
inline void readKept(const Json& from, Lairs& lairs) {
    readNumber(from, "day", lairs.day);
    readNumber(from, "defeated", lairs.defeated);
    std::set<std::string> looted;
    readNames(from, "looted", looted);
    for (std::size_t i = 0; i < lairs.places.size(); ++i) lairs.places[i].awake = lairs.places[i].looted = looted.count(std::to_string(i)) > 0;
}

inline fuhgame::project::NativeSystem lairSystem() {
    using namespace fuhgame;
    return {{"tower-defense.lairs", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Lairs>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                if (onLand(registry)) return;
                const bool crypt = currentLevel(registry).dungeon;
                const int way = wayOf(currentLevel(registry).id);
                const int cellar = crypt && way < 0 ? std::max(0, cellarOf(currentLevel(registry).id)) : -1;
                const bool cave = cellar == 1;
                const auto& kinds = way >= 0 ? wayKinds : cave ? caveKinds : crypt ? cryptKinds : lairKinds;
                entity::Entity state{};
                bool found = false;
                registry.each<Lairs>([&](entity::Entity entity, Lairs&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Lairs>(state, kept<Lairs>(registry, lairPart(registry).c_str()));
                    Plans plans = kept<Plans>(registry, "plans");
                    for (const auto& kind : planKinds) if (currentJourney(registry).explored.count(kind.level)) plans.found.insert(kind.id);
                    registry.emplace<Plans>(state, std::move(plans));
                    for (int i = 1; i <= lairCount; ++i) {
                        const auto place = registry.create();
                        const std::string at = "lair-" + std::to_string(i);
                        registry.emplace<runtime::PickTarget>(place, runtime::PickTarget{at, 2.2f, false});
                        registry.emplace<runtime::Prop>(place, runtime::Prop{at, cave ? (i == lairCount ? "dragon-hoard" : "dragon-bones") : crypt ? (i == lairCount ? "crypt-altar" : "crypt-coffin") : i == lairCount ? "lair-treasure" : "lair-grave"});
                    }
                    if (cave) registry.emplace<runtime::Prop>(registry.create(), runtime::Prop{"schlafplatz", "dragon-sleep"}); // bis Wilma ihn weckt
                    if (crypt) return;
                    const auto rock = registry.create(); // der Fels der Höhle steht hinter ihrem Eingang
                    registry.emplace<runtime::Prop>(rock, runtime::Prop{"lair-rock", "lair-cave"});
                    registry.emplace<runtime::Obstacle>(rock, runtime::Obstacle{"lair-rock", 3.8f, 2.6f});
                    return;
                }
                Lairs lairs = *registry.get<Lairs>(state);
                const Clock clock = currentClock(registry);
                const bool day = clock.phase == Phase::Day;
                const auto pay = [&](const char* variable, int amount) {
                    if (amount > 0) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{variable, double(amount)});
                };

                // Besiegte Wächter; die der Horde zählt waves.hpp.
                std::vector<std::pair<entity::Entity, std::string>> fallen;
                registry.each<runtime::Defeated>([&](entity::Entity entity, runtime::Defeated& event) {
                    if (event.id.rfind("lair-", 0) == 0) fallen.emplace_back(entity, event.id);
                });
                for (const auto& [entity, name] : fallen) {
                    registry.destroy(entity);
                    registry.emplace<runtime::DespawnRequest>(registry.create(), runtime::DespawnRequest{name});
                    ++lairs.defeated;
                    if (struckByHero(registry, name)) { // "lair-<Ort>-<Tag>-<Nummer>"
                        const std::size_t at = std::size_t(name[5] - '1'), number = std::size_t(std::stoi(name.substr(name.rfind('-') + 1)) - 1);
                        if (at < kinds.size() && number < kinds[at].guards.size())
                            giveExperience(registry, xpPerGold * float(kinds[at].guards[number]->gold) * (number == 0 ? kinds[at].boss : 1.f));
                    }
                    for (auto& place : lairs.places) {
                        const auto at = std::find(place.alive.begin(), place.alive.end(), name);
                        if (at != place.alive.end()) place.alive.erase(at);
                    }
                }

                std::vector<std::string> nearby;
                const float tough = toughness(registry, 1);
                registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& hero) { nearby = hero.nearby; });
                if (way >= 0) lairs.day = clock.day; // dort kommt nichts wieder
                if (clock.day != lairs.day || !day) { // zur Dämmerung kriechen die Wächter zurück, am Morgen ist alles wie neu
                    for (auto& place : lairs.places) {
                        for (const auto& name : place.alive) registry.emplace<runtime::DespawnRequest>(registry.create(), runtime::DespawnRequest{name});
                        place.alive.clear();
                        const bool final = crypt && &place == &lairs.places.back(); // den Gruftherrn gibt es nur einmal
                        if (clock.day != lairs.day && !(final && place.looted)) place = {};
                    }
                    lairs.day = clock.day;
                    lairs.message.clear();
                }
                for (int i = 0; day && i < lairCount; ++i) {
                    auto& place = lairs.places[std::size_t(i)];
                    const auto& kind = kinds[std::size_t(i)];
                    const std::string at = "lair-" + std::to_string(i + 1);
                    if (place.looted || std::find(nearby.begin(), nearby.end(), at) == nearby.end()) continue;
                    if (!place.awake) {
                        place.awake = true;
                        int number = 0;
                        for (const auto* type : kind.guards) {
                            auto guard = spawnOf(*type, clock.day * 10 + i * 3 + ++number, tough);
                            guard.id = at + "-" + std::to_string(clock.day) + "-" + std::to_string(number);
                            guard.route.clear();
                            guard.arriveDistance = 0.f;
                            guard.at = at;
                            if (type == &zombieType) guard.wears = guardWears(clock.day + i * 2 + number);
                            if (number > 1) guard.near = place.alive.front(); // rings um den ersten
                            guard.ranged = {};
                            guard.hunt = crypt ? cryptNotice + 3.f : heroNotice;
                            if (number == 1 && kind.boss > 1.f) {
                                guard.health *= kind.boss;
                                guard.model = cave ? "dragon" : "crypt-lord";
                                guard.deathModel = guard.model + "-death";
                                guard.leave = leaveOf(kingType, number);
                                guard.arriveModel = guard.model + "-attack";
                                if (cave) guard.leave = {}, guard.space = 4.f, guard.strength *= dragonBite;
                            }
                            guard.reportHurt = false;
                            place.alive.push_back(guard.id);
                            registry.emplace<runtime::SpawnRequest>(registry.create(), std::move(guard));
                        }
                    } else if (place.alive.empty()) {
                        place.looted = true;
                        const float more = currentStats(currentGrowth(registry)).loot;
                        const int gold = withLoot(kind.gold, more);
                        const Materials found = withLoot(kind.loot, more);
                        giveExperience(registry, findXp);
                        std::uint32_t chance = std::uint32_t(clock.day * 7919 + i * 104729 + (crypt ? 15485863 : 0)) * 2654435761u;
                        roll(chance);
                        if (crypt || roll(chance) < findChance[std::size_t(i)])
                            registry.emplace<GearFind>(registry.create(), GearFind{crypt ? i + 3 : i, kind.boss > 1.f ? int(Epic) : crypt || i == lairCount - 1 ? int(Rare) : int(Common)});
                        lairs.message = lairName(i + 1, cellar, way) + ": +" + tr("goods.gold", {{"count", gold}}) + ", " + costText(found) +
                                        (kind.points > 0 ? ", " + trn("goods.points", kind.points) : "") + (kind.boss > 1.f && way < 0 ? ", " + cellars[std::size_t(std::max(0, cellar))].find.str() : std::string());
                        pay("game.gold", gold);
                        pay("game.wood", found.wood);
                        pay("game.stone", found.stone);
                        pay("game.iron", found.iron);
                        pay("game.skillpoints", kind.points);
                        if (lairKits > 0) {
                            const int kits = lairKits + (i == lairCount - 1); // ganz hinten liegt einer mehr
                            pay(kitVariable, kits);
                            lairs.message += ", " + trn("goods.kits", kits);
                        }
                    }
                }
                // Der Bauplan liegt beim stärksten Wächter; auch in alten Spielständen, in denen der Ort schon leer ist.
                registry.each<Plans>([&](entity::Entity, Plans& plans) {
                    if (!onTutorial(registry) && lairs.places.back().looted)
                        for (const auto& kind : planKinds)
                            if (currentLevel(registry).id == kind.level && plans.found.insert(kind.id).second) plans.message = tr("plan.found", {{"plan", planName(kind.id)}});
                });
                registry.each<runtime::Prop>([&](entity::Entity, runtime::Prop& prop) {
                    if (prop.at == "schlafplatz") prop.frame = lairs.places.back().awake ? 1 : 0;
                    else if (prop.at == "lair-rock") prop.frame = lairs.places.back().looted ? 1 : 0;
                    else if (prop.at.rfind("lair-", 0) == 0) prop.frame = lairs.places[std::size_t(prop.at.back() - '1')].looted ? 1 : 0;
                });
                *registry.get<Lairs>(state) = std::move(lairs);
            }};
}

/// „Grab 2: noch 3 Wächter“, nur dort, wo Wilma gerade kämpft; sonst leer.
inline std::string lairFight(const fuhgame::entity::Registry& registry) {
    if (onLand(registry)) return {};
    const bool crypt = currentLevel(registry).dungeon;
    const int way = wayOf(currentLevel(registry).id);
    Lairs lairs;
    registry.each<Lairs>([&](fuhgame::entity::Entity, const Lairs& value) { lairs = value; });
    std::string fight; // nur dort, wo er gerade ist
    registry.each<fuhgame::runtime::Hero>([&](fuhgame::entity::Entity, const fuhgame::runtime::Hero& hero) {
        for (const auto& at : hero.nearby)
            for (int i = 1; i <= lairCount; ++i)
                if (const auto& alive = lairs.places[std::size_t(i - 1)].alive; !alive.empty() && at == "lair-" + std::to_string(i))
                    fight = trn("lair.guards", long(alive.size()), {{"lair", lairName(i, crypt && way < 0 ? std::max(0, cellarOf(currentLevel(registry).id)) : -1, way)}});
    });
    return fight;
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Meldung, solange es eine gibt, sonst wie viele Fundorte noch unberührt sind.
inline std::string lairText(const fuhgame::entity::Registry& registry) {
    if (onLand(registry)) return {};
    const bool crypt = currentLevel(registry).dungeon;
    const int way = wayOf(currentLevel(registry).id);
    Lairs lairs;
    registry.each<Lairs>([&](fuhgame::entity::Entity, const Lairs& value) { lairs = value; });
    int open = 0;
    for (const auto& place : lairs.places) open += !place.looted;
    if (const std::string fight = lairFight(registry); !fight.empty()) return fight;
    if (!lairs.message.empty()) return lairs.message + ", offen: " + std::to_string(open);
    return std::string(way >= 0 ? "Kammern offen: " : crypt ? cellarOf(currentLevel(registry).id) == 1 ? "Schätze offen: " : "Sarkophage offen: " : "Gräber und Höhlen offen: ") + std::to_string(open);
}

} // namespace towerdefense
