// M3.1: Bauabschnitte tagsüber ausbauen: Zaun, Palisade, Steinmauer. Kostet Material aus den Kisten.
// M3.3: Ohne freien Weg schlagen Zombies den schwächsten Abschnitt ein; am Tag wird repariert.
#pragma once

#include "daycycle.hpp"
#include "sections.hpp"
#include "waves.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace towerdefense {

struct Walls {
    std::map<std::string, int> stage;    // je Abschnitt, Index in wallStages
    std::map<std::string, float> health; // 0 bei Stufe 0
    std::string selected, pending;       // gewählt; Abschnitt, für den gerade bezahlt wird
    bool repairing = false;              // die Zahlung ist eine Reparatur
    std::string attacked;                // zuletzt angegriffen
    std::string message;
};

inline bool isWall(const std::string& id) { return id.rfind("wall-", 0) == 0; }

inline int percent(const Walls& walls, const std::string& id) {
    const float full = wallStages[std::size_t(walls.stage.at(id))].health;
    return full > 0.f ? std::max(1, int(std::ceil(100.f * walls.health.at(id) / full))) : 0;
}

/// Was der nächste Klick auf den Abschnitt täte.
inline std::string offer(const Walls& walls, const std::string& id) {
    const int stage = walls.stage.at(id);
    if (stage > 0 && walls.health.at(id) < wallStages[std::size_t(stage)].health)
        return "nochmal klicken: reparieren (" + costText(repairCost(stage, walls.health.at(id))) + ")";
    const auto next = std::size_t(stage + 1);
    if (next >= wallStages.size()) return "fertig ausgebaut";
    return std::string("nochmal klicken: ") + wallStages[next].name + " (" + costText(wallStages[next].cost) + ")";
}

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
                        walls.health[id] = 0.f;
                        const auto target = registry.create();
                        registry.emplace<runtime::PickTarget>(target, runtime::PickTarget{id, 2.2f, false});
                        registry.emplace<runtime::Prop>(target, runtime::Prop{id, wallStages[0].model});
                    }
                    state = registry.create();
                    registry.emplace<Walls>(state, std::move(walls));
                }
                Walls walls = *registry.get<Walls>(state);
                // Stand der Mauern: Die Engine zieht Schaden ab und meldet Durchbrüche.
                std::vector<entity::Entity> gone;
                registry.each<runtime::Obstacle>([&](entity::Entity, runtime::Obstacle& obstacle) {
                    const auto health = walls.health.find(obstacle.at);
                    if (health == walls.health.end()) return;
                    if (obstacle.health < health->second) walls.attacked = obstacle.at;
                    health->second = obstacle.health;
                });
                registry.each<runtime::Broken>([&](entity::Entity entity, runtime::Broken& broken) {
                    gone.push_back(entity);
                    if (!isWall(broken.at)) return;
                    walls.stage[broken.at] = 0;
                    walls.health[broken.at] = 0.f;
                    walls.message.clear();
                });
                for (const auto entity : gone) registry.destroy(entity);
                std::vector<std::string> clicks;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked.id); });
                registry.each<runtime::Spent>([&](entity::Entity, runtime::Spent& spent) {
                    if (!isWall(spent.id)) return;
                    walls.pending.clear();
                    if (!spent.paid) { walls.message = "Zu wenig Material"; return; }
                    int& stage = walls.stage[spent.id];
                    if (!walls.repairing) ++stage;
                    walls.health[spent.id] = wallStages[std::size_t(stage)].health;
                    // Der nächste Klick baut weiter, also gleich den Preis zeigen.
                    walls.message = std::string(walls.repairing ? "repariert, " : "gebaut, ") + offer(walls, spent.id);
                });

                // Erster Klick wählt, zweiter Klick auf denselben Abschnitt baut die nächste Stufe.
                const bool day = currentClock(registry).phase == Phase::Day;
                for (const auto& id : clicks) {
                    const bool again = isWall(id) && id == walls.selected;
                    walls.selected = isWall(id) ? id : std::string();
                    walls.message.clear();
                    if (!isWall(id)) continue;
                    const int stage = walls.stage[id];
                    const bool repair = stage > 0 && walls.health[id] < wallStages[std::size_t(stage)].health;
                    const bool finished = !repair && std::size_t(stage + 1) >= wallStages.size();
                    if (!day && !finished) walls.message = "Bauen geht nur am Tag";
                    else if (!again || finished) walls.message = offer(walls, id);
                    else if (walls.pending.empty()) {
                        walls.pending = id;
                        walls.repairing = repair;
                        const auto cost = repair ? repairCost(stage, walls.health[id]) : wallStages[std::size_t(stage + 1)].cost;
                        const auto request = registry.create();
                        registry.emplace<runtime::SpendRequest>(request, runtime::SpendRequest{id, "game.wood", double(cost.wood),
                            {{"game.stone", double(cost.stone)}, {"game.iron", double(cost.iron)}}});
                    }
                }
                std::vector<std::pair<entity::Entity, std::string>> closing, opening; // keine Strukturänderung während each()
                registry.each<runtime::Prop>([&](entity::Entity entity, runtime::Prop& prop) {
                    const auto section = walls.stage.find(prop.at);
                    if (section == walls.stage.end()) return;
                    const auto& stage = wallStages[std::size_t(section->second)];
                    const float health = walls.health[prop.at];
                    prop.model = stage.model;
                    if (section->second > 0 && health < damagedShare * stage.health) prop.model += "-damaged";
                    auto* obstacle = registry.get<runtime::Obstacle>(entity);
                    if (section->second > 0 && !obstacle) closing.emplace_back(entity, prop.at);
                    else if (section->second == 0 && obstacle) opening.emplace_back(entity, prop.at);
                    else if (obstacle) obstacle->health = health;
                });
                for (const auto& [entity, at] : closing)
                    registry.emplace<runtime::Obstacle>(entity, runtime::Obstacle{at, 3.5f, .5f, walls.health[at], acceptedDetour});
                for (const auto& [entity, at] : opening) registry.remove<runtime::Obstacle>(entity);
                if (day) walls.attacked.clear();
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
    const auto state = [&](const std::string& id) {
        const int stage = walls.stage.at(id);
        return "Abschnitt " + id.substr(5) + ": " + wallStages[std::size_t(stage)].name +
               (stage > 0 && percent(walls, id) < 100 ? " " + std::to_string(percent(walls, id)) + " %" : "");
    };
    if (!walls.attacked.empty()) // nachts wichtiger als die Auswahl
        return walls.stage.at(walls.attacked) > 0 ? "ANGRIFF auf " + state(walls.attacked) : "DURCHBRUCH bei Abschnitt " + walls.attacked.substr(5);
    if (walls.selected.empty()) {
        int built = 0;
        for (const auto& [id, stage] : walls.stage) built += stage > 0;
        return "Abschnitte gebaut: " + std::to_string(built) + " von " + std::to_string(wallCount);
    }
    return state(walls.selected) + (walls.message.empty() ? "" : ", " + walls.message);
}

} // namespace towerdefense
