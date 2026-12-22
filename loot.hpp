// M1.7: Tagsüber Kisten plündern; neu gefüllt werden sie nur, wenn ein neuer Tag beginnt.
#pragma once

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <set>
#include <string>
#include <vector>

namespace towerdefense {

constexpr int chestGold = 30;
constexpr double daySeconds = 90.0, nightSeconds = 30.0;

struct Clock {
    int day = 1;
    bool night = false;
    double time = 0.0; // seit Beginn von Tag bzw. Nacht
};

struct Loot {
    Clock clock;
    std::set<std::string> empty; // geplünderte Kisten
    std::string message;
};

inline fuhgame::project::NativeSystem lootSystem() {
    using namespace fuhgame;
    return {{"tower-defense.loot", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Loot>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Loot>([&](entity::Entity entity, Loot&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Loot>(state, Loot{});
                    for (const char* chest : {"chest-1", "chest-2", "chest-3"}) {
                        const auto target = registry.create();
                        registry.emplace<runtime::PickTarget>(target, runtime::PickTarget{chest, 2.f});
                    }
                }
                Loot loot = *registry.get<Loot>(state);
                loot.clock.time += step.seconds;
                if (loot.clock.time >= (loot.clock.night ? nightSeconds : daySeconds)) {
                    loot.clock.time = 0.0;
                    if (loot.clock.night) {
                        ++loot.clock.day;
                        loot.empty.clear();
                        loot.message = "Neuer Tag: Kisten sind wieder voll";
                    } else {
                        loot.message = "Es wird Nacht";
                    }
                    loot.clock.night = !loot.clock.night;
                }
                // Klicks nur lesen; das Bauplatz-System entfernt sie danach.
                std::vector<std::string> clicks;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked.id); });
                for (const auto& id : clicks) {
                    if (id.rfind("chest-", 0) != 0) continue;
                    if (loot.clock.night) loot.message = "Nachts ist Looten zu gefährlich";
                    else if (!loot.empty.insert(id).second) loot.message = "Die Kiste ist leer";
                    else {
                        loot.message = "Kiste: +" + std::to_string(chestGold) + " Gold";
                        const auto reward = registry.create();
                        registry.emplace<runtime::VariableRequest>(reward,
                            runtime::VariableRequest{"game.gold", double(chestGold)});
                    }
                }
                *registry.get<Loot>(state) = std::move(loot);
            }};
}

inline std::vector<std::string> lootText(const fuhgame::entity::Registry& registry) {
    Loot loot;
    registry.each<Loot>([&](fuhgame::entity::Entity, const Loot& value) { loot = value; });
    std::vector<std::string> lines{std::string(loot.clock.night ? "Nacht " : "Tag ") + std::to_string(loot.clock.day) +
                                   ", Kisten voll: " + std::to_string(3 - loot.empty.size())};
    if (!loot.message.empty()) lines.push_back(loot.message);
    return lines;
}

} // namespace towerdefense
