// M3.1: Bauabschnitte tagsüber ausbauen: Zaun, Palisade, Steinmauer. Kostet Material aus den Kisten.
#pragma once

#include "daycycle.hpp"
#include "sections.hpp"
#include "waves.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <map>
#include <string>
#include <vector>

namespace towerdefense {

struct Walls {
    std::map<std::string, int> stage; // je Abschnitt, Index in wallStages
    std::string selected, pending;    // gewählt; Abschnitt, für den gerade bezahlt wird
    std::string message;
};

inline bool isWall(const std::string& id) { return id.rfind("wall-", 0) == 0; }

inline fuhgame::project::NativeSystem wallSystem() {
    using namespace fuhgame;
    // Vor dem Bauplatz-System: Das entfernt Klicks und Zahlungen, hier werden sie nur gelesen.
    return {{"tower-defense.walls", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Walls>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                entity::Entity state{};
                bool found = false;
                registry.each<Walls>([&](entity::Entity entity, Walls&) { state = entity; found = true; });
                if (!found) {
                    Walls walls;
                    for (int i = 1; i <= wallCount; ++i) {
                        const std::string id = "wall-" + std::to_string(i);
                        walls.stage[id] = 0;
                        const auto target = registry.create();
                        registry.emplace<runtime::PickTarget>(target, runtime::PickTarget{id, 2.2f, false});
                        registry.emplace<runtime::Prop>(target, runtime::Prop{id, wallStages[0].model});
                    }
                    state = registry.create();
                    registry.emplace<Walls>(state, std::move(walls));
                }
                Walls walls = *registry.get<Walls>(state);
                std::vector<std::string> clicks;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked.id); });
                registry.each<runtime::Spent>([&](entity::Entity, runtime::Spent& spent) {
                    if (!isWall(spent.id)) return;
                    walls.pending.clear();
                    if (!spent.paid) { walls.message = "Zu wenig Material"; return; }
                    const auto next = std::size_t(++walls.stage[spent.id] + 1);
                    walls.message = "gebaut";
                    if (next < wallStages.size()) // der nächste Klick baut weiter, also gleich den Preis zeigen
                        walls.message += std::string(", nochmal klicken: ") + wallStages[next].name + " (" + costText(wallStages[next].cost) + ")";
                });

                // Erster Klick wählt, zweiter Klick auf denselben Abschnitt baut die nächste Stufe.
                const bool day = currentClock(registry).phase == Phase::Day;
                for (const auto& id : clicks) {
                    const bool again = isWall(id) && id == walls.selected;
                    walls.selected = isWall(id) ? id : std::string();
                    walls.message.clear();
                    if (!isWall(id)) continue;
                    const auto next = std::size_t(walls.stage[id] + 1);
                    if (next >= wallStages.size()) walls.message = "fertig ausgebaut";
                    else if (lastGap(std::stoi(id.substr(5)), [&](int n) { return walls.stage["wall-" + std::to_string(n)]; }))
                        walls.message = "letzte Lücke der Reihe, muss offen bleiben";
                    else if (!day) walls.message = "Bauen geht nur am Tag";
                    else if (!again) walls.message = std::string("nochmal klicken: ") + wallStages[next].name + " (" + costText(wallStages[next].cost) + ")";
                    else if (walls.pending.empty()) {
                        walls.pending = id;
                        const auto& cost = wallStages[next].cost;
                        const auto request = registry.create();
                        registry.emplace<runtime::SpendRequest>(request, runtime::SpendRequest{id, "game.wood", double(cost.wood),
                            {{"game.stone", double(cost.stone)}, {"game.iron", double(cost.iron)}}});
                    }
                }
                std::vector<std::pair<entity::Entity, std::string>> closing; // keine Strukturänderung während each()
                registry.each<runtime::Prop>([&](entity::Entity entity, runtime::Prop& prop) {
                    const auto section = walls.stage.find(prop.at);
                    if (section == walls.stage.end()) return;
                    prop.model = wallStages[std::size_t(section->second)].model;
                    if (section->second > 0 && !registry.get<runtime::Obstacle>(entity)) closing.emplace_back(entity, prop.at);
                });
                for (const auto& [entity, at] : closing) registry.emplace<runtime::Obstacle>(entity, runtime::Obstacle{at, 3.5f, .5f});
                // Tagsüber zeigen Pfeile am Boden, wo die Horde nachts langläuft.
                const bool preview = registry.get<runtime::RoutePreview>(state) != nullptr;
                if (day && !preview) registry.emplace<runtime::RoutePreview>(state, runtime::RoutePreview{horde::start, horde::route()});
                else if (!day && preview) registry.remove<runtime::RoutePreview>(state);
                *registry.get<Walls>(state) = std::move(walls);
            }};
}

inline std::string wallText(const fuhgame::entity::Registry& registry) {
    Walls walls;
    registry.each<Walls>([&](fuhgame::entity::Entity, const Walls& value) { walls = value; });
    if (walls.selected.empty()) {
        int built = 0;
        for (const auto& [id, stage] : walls.stage) built += stage > 0;
        return "Abschnitte gebaut: " + std::to_string(built) + " von " + std::to_string(wallCount);
    }
    return "Abschnitt " + walls.selected.substr(5) + ": " + wallStages[std::size_t(walls.stage[walls.selected])].name +
           (walls.message.empty() ? "" : ", " + walls.message);
}

} // namespace towerdefense
