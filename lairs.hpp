// M5.2: Gräber und Höhlen. Am Tag erheben sich dort Untote, sobald der Held näher kommt. Sind alle besiegt, gehört ihm die Beute.
// Je weiter draußen, desto stärker die Wächter und desto besser der Fund. Jeden Morgen beginnt es von vorn.
#pragma once

#include "enemies.hpp"
#include "held.hpp"
#include "sections.hpp"
#include "waves.hpp"

#include <array>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

constexpr int lairCount = 3;
struct LairKind {
    std::vector<const EnemyType*> guards;
    int gold = 0, points = 0;
    Materials loot;
};
inline std::array<LairKind, lairCount> lairKinds; ///< aus balance.json, von nah nach fern

inline std::string lairName(int number) { return number == lairCount ? "Höhle" : "Grab " + std::to_string(number); }

struct Lairs {
    struct State { bool awake = false, looted = false; std::vector<std::string> alive; };
    int day = 1, defeated = 0;
    std::array<State, lairCount> places;
    std::string message;
};

inline fuhgame::project::NativeSystem lairSystem() {
    using namespace fuhgame;
    return {{"tower-defense.lairs", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Lairs>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                entity::Entity state{};
                bool found = false;
                registry.each<Lairs>([&](entity::Entity entity, Lairs&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Lairs>(state, Lairs{});
                    for (int i = 1; i <= lairCount; ++i) {
                        const auto place = registry.create();
                        const std::string at = "lair-" + std::to_string(i);
                        registry.emplace<runtime::PickTarget>(place, runtime::PickTarget{at, 2.2f, false});
                        registry.emplace<runtime::Prop>(place, runtime::Prop{at, i == lairCount ? "lair-treasure" : "lair-grave"});
                    }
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
                    for (auto& place : lairs.places) {
                        const auto at = std::find(place.alive.begin(), place.alive.end(), name);
                        if (at != place.alive.end()) place.alive.erase(at);
                    }
                }

                std::vector<std::string> nearby;
                registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& hero) { nearby = hero.nearby; });
                if (clock.day != lairs.day || !day) { // zur Dämmerung kriechen die Wächter zurück, am Morgen ist alles wie neu
                    for (auto& place : lairs.places) {
                        for (const auto& name : place.alive) registry.emplace<runtime::DespawnRequest>(registry.create(), runtime::DespawnRequest{name});
                        place.alive.clear();
                        if (clock.day != lairs.day) place = {};
                    }
                    lairs.day = clock.day;
                    lairs.message.clear();
                }
                for (int i = 0; day && i < lairCount; ++i) {
                    auto& place = lairs.places[std::size_t(i)];
                    const auto& kind = lairKinds[std::size_t(i)];
                    const std::string at = "lair-" + std::to_string(i + 1);
                    if (place.looted || std::find(nearby.begin(), nearby.end(), at) == nearby.end()) continue;
                    if (!place.awake) {
                        place.awake = true;
                        int number = 0;
                        for (const auto* type : kind.guards) {
                            auto guard = spawnOf(*type, clock.day * 10 + i * 3 + ++number);
                            guard.id = at + "-" + std::to_string(clock.day) + "-" + std::to_string(number);
                            guard.route.clear();
                            guard.arriveDistance = 0.f;
                            guard.at = at;
                            if (number > 1) guard.near = place.alive.front(); // rings um den ersten
                            guard.ranged = {};
                            guard.hunt = heroNotice;
                            guard.reportHurt = false;
                            place.alive.push_back(guard.id);
                            registry.emplace<runtime::SpawnRequest>(registry.create(), std::move(guard));
                        }
                    } else if (place.alive.empty()) {
                        place.looted = true;
                        lairs.message = lairName(i + 1) + ": +" + std::to_string(kind.gold) + " Gold, " + costText(kind.loot) +
                                        (kind.points > 0 ? ", " + std::to_string(kind.points) + " Skillpunkt" : "");
                        pay("game.gold", kind.gold);
                        pay("game.wood", kind.loot.wood);
                        pay("game.stone", kind.loot.stone);
                        pay("game.iron", kind.loot.iron);
                        pay("game.skillpoints", kind.points);
                    }
                }
                registry.each<runtime::Prop>([&](entity::Entity, runtime::Prop& prop) {
                    if (prop.at == "lair-rock") prop.frame = lairs.places.back().looted ? 1 : 0;
                    else if (prop.model == "lair-grave" || prop.model == "lair-treasure") prop.frame = lairs.places[std::size_t(prop.at.back() - '1')].looted ? 1 : 0;
                });
                *registry.get<Lairs>(state) = std::move(lairs);
            }};
}

/// Meldung, solange es eine gibt, sonst wie viele Fundorte noch unberührt sind.
inline std::string lairText(const fuhgame::entity::Registry& registry) {
    Lairs lairs;
    registry.each<Lairs>([&](fuhgame::entity::Entity, const Lairs& value) { lairs = value; });
    int open = 0;
    for (const auto& place : lairs.places) open += !place.looted;
    std::string fight; // nur dort, wo er gerade ist
    registry.each<fuhgame::runtime::Hero>([&](fuhgame::entity::Entity, const fuhgame::runtime::Hero& hero) {
        for (const auto& at : hero.nearby)
            for (int i = 1; i <= lairCount; ++i)
                if (const auto& alive = lairs.places[std::size_t(i - 1)].alive; !alive.empty() && at == "lair-" + std::to_string(i))
                    fight = lairName(i) + ": noch " + std::to_string(alive.size()) + " Wächter";
    });
    if (!fight.empty()) return fight;
    return (lairs.message.empty() ? "" : lairs.message + ", ") + "Gräber und Höhlen offen: " + std::to_string(open);
}

} // namespace towerdefense
