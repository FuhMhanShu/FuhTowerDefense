// M3.1: Bauabschnitte tagsüber ausbauen: Zaun, Palisade, Steinmauer. Kostet Material aus den Kisten.
// M3.3: Ohne freien Weg schlagen Zombies den schwächsten Abschnitt ein; am Tag wird repariert.
// M3.4: Tore gehen mit T auf und zu, Gräben sind unüberwindbar.
#pragma once

#include "daycycle.hpp"
#include "sections.hpp"
#include "texts.hpp"
#include "waves.hpp"
#include "works.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

struct Walls {
    std::map<std::string, int> stage;    // je Abschnitt, Index in wallStages
    std::map<std::string, float> health; // 0 bei Stufe 0
    std::string selected;                // gewählt
    std::map<std::string, bool> pending; // Abschnitte, für die gerade bezahlt wird; true: Reparatur
    std::string attacked;                // zuletzt angegriffen
    std::string message;
    std::set<std::string> open; // offene Tore
    int gateOrders = 0;         // schon ausgeführte Befehle der Taste T
};

inline int percent(const Walls& walls, const std::string& id) {
    const float full = stageOf(id, walls.stage.at(id)).health;
    return full > 0.f ? std::max(1, int(std::ceil(100.f * walls.health.at(id) / full))) : 0;
}

/// Protokoll: was der nächste Klick auf den Abschnitt täte.
inline std::string offer(const Walls& walls, const std::string& id) {
    const int stage = walls.stage.at(id);
    if (stage > 0 && walls.health.at(id) < stageOf(id, stage).health)
        return "nochmal klicken: reparieren (" + costText(repairCost(stageOf(id, stage), walls.health.at(id))) + ")";
    if (stage + 1 >= stageCount(id)) return isDitch(id) ? "voll Öl: nachts anklicken zündet ihn an" : "fertig ausgebaut";
    const auto& next = stageOf(id, stage + 1);
    return "nochmal klicken: " + next.name.str() + " (" + costText(next.cost) + ")";
}

inline Json writeKept(const Walls& walls) {
    Json out = jsonObject();
    out.obj["open"] = json(walls.open);
    Json stages = jsonObject(), health = jsonObject();
    for (const auto& [id, stage] : walls.stage)
        if (stage > 0) stages.obj[id] = json(stage), health.obj[id] = json(walls.health.at(id));
    out.obj["stage"] = std::move(stages);
    out.obj["health"] = std::move(health);
    return out;
}
inline void readKept(const Json& from, Walls& walls) {
    readNames(from, "open", walls.open);
    if (!from.contains("stage") || !from.at("stage").isObject()) return;
    for (const auto& [id, saved] : from.at("stage").obj) {
        const auto dash = id.find('-'); // auch frei gezogene, deren Nummer das Spiel nicht vorher kennt
        if (!isSection(id) || dash + 1 >= id.size() || id.size() > dash + 5 || id.find_first_not_of("0123456789", dash + 1) != std::string::npos) continue;
        if (isDitch(id) && isGate(numberOf(id))) continue;
        int stage = 0;
        readNumber(from.at("stage"), id.c_str(), stage);
        walls.stage[id] = std::clamp(stage, 0, int(stageCount(id)) - 1);
        walls.health[id] = stageOf(id, walls.stage[id]).health;
        float health = walls.health[id];
        if (from.contains("health")) readNumber(from.at("health"), id.c_str(), health);
        walls.health[id] = std::min(health, walls.health[id]);
    }
}

inline fuhgame::runtime::SpendRequest sectionPayment(const std::string& id, const Materials& cost) {
    return {id, "game.wood", double(cost.wood), {{"game.stone", double(cost.stone)}, {"game.iron", double(cost.iron)}}};
}

struct SidePreview {}; ///< die Pfeile der zweiten Angriffsseite

inline fuhgame::project::NativeSystem wallSystem() {
    using namespace fuhgame;
    // Vor dem Bauplatz-System: Das entfernt Klicks und Zahlungen, hier werden sie nur gelesen.
    return {{"tower-defense.walls", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Walls>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                entity::Entity state{};
                bool found = false;
                registry.each<Walls>([&](entity::Entity entity, Walls&) { state = entity; found = true; });
                if (!found) {
                    Walls walls = kept<Walls>(registry, "walls");
                    for (const auto& id : sectionIds()) {
                        walls.stage.emplace(id, 0);
                        walls.health.emplace(id, 0.f);
                        const auto target = registry.create();
                        registry.emplace<runtime::PickTarget>(target, runtime::PickTarget{id, 2.2f, false});
                        registry.emplace<runtime::Prop>(target, runtime::Prop{id, stageOf(id, 0).model});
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
                    if (isDitch(obstacle.at)) return; // sein Füllstand steht nur am Hindernis
                    if (obstacle.health < health->second) walls.attacked = obstacle.at;
                    health->second = obstacle.health;
                });
                registry.each<runtime::Broken>([&](entity::Entity entity, runtime::Broken& broken) {
                    if (!isSection(broken.at)) return; // Türme: slots.hpp
                    gone.push_back(entity);
                    walls.stage[broken.at] = 0;
                    walls.health[broken.at] = 0.f;
                    walls.message.clear();
                    walls.open.erase(broken.at);
                    walls.attacked = broken.at;
                });
                for (const auto entity : gone) registry.destroy(entity);
                std::vector<std::string> clicks;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked.id); });
                registry.each<runtime::Spent>([&](entity::Entity, runtime::Spent& spent) {
                    if (!isSection(spent.id)) return;
                    const auto order = walls.pending.find(spent.id);
                    const bool repair = order != walls.pending.end() && order->second;
                    if (order != walls.pending.end()) walls.pending.erase(order);
                    if (!spent.paid) { walls.message = tr("build.no-goods"); return; }
                    int& stage = walls.stage[spent.id];
                    if (!repair) stage = std::min(stage + 1, stageCount(spent.id) - 1);
                    walls.health[spent.id] = stageOf(spent.id, stage).health;
                    // Der nächste Klick baut weiter, also gleich den Preis zeigen.
                    walls.message = std::string(repair ? "repariert, " : "gebaut, ") + offer(walls, spent.id);
                });

                if (!walls.selected.empty() && currentClock(registry).pushed("section")) clicks.push_back(walls.selected); // Karte der Anzeige
                // Erster Klick wählt, zweiter Klick auf denselben Abschnitt baut die nächste Stufe.
                const bool day = currentClock(registry).phase == Phase::Day;
                for (const auto& id : clicks) {
                    const bool again = isSection(id) && id == walls.selected;
                    walls.selected = isSection(id) ? id : std::string();
                    walls.message.clear();
                    if (!isSection(id)) continue;
                    const int stage = walls.stage[id];
                    const bool repair = stage > 0 && walls.health[id] < stageOf(id, stage).health;
                    const bool finished = !repair && stage + 1 >= stageCount(id);
                    if (underWork(registry, id)) walls.message = tr("build.busy");
                    else if (!day && !finished) walls.message = tr("build.only-day");
                    else if (!again || finished) walls.message = offer(walls, id);
                    else if (walls.pending.empty()) {
                        walls.pending[id] = repair;
                        const auto cost = repair ? repairCost(stageOf(id, stage), walls.health[id]) : stageOf(id, stage + 1).cost;
                        registry.emplace<runtime::SpendRequest>(registry.create(), sectionPayment(id, cost));
                    }
                }
                // T: das gewählte Tor, sonst alle zusammen (ist eines zu, gehen alle auf).
                const int orders = currentClock(registry).gateOrders;
                if ((orders - walls.gateOrders) % 2) {
                    std::vector<std::string> gates;
                    for (const auto& [id, stage] : walls.stage)
                        if (isGate(id) && stage > 0 && (!isGate(walls.selected) || id == walls.selected)) gates.push_back(id);
                    const bool openAll = std::any_of(gates.begin(), gates.end(), [&](const auto& id) { return !walls.open.count(id); });
                    for (const auto& id : gates) {
                        if (openAll) walls.open.insert(id);
                        else walls.open.erase(id);
                    }
                    walls.message.clear();
                }
                walls.gateOrders = orders;
                std::vector<std::pair<entity::Entity, std::string>> closing, opening; // keine Strukturänderung während each()
                registry.each<runtime::Prop>([&](entity::Entity entity, runtime::Prop& prop) {
                    const auto section = walls.stage.find(prop.at);
                    if (section == walls.stage.end()) return;
                    const auto& stage = stageOf(prop.at, section->second);
                    const bool open = walls.open.count(prop.at) > 0;
                    const float health = walls.health[prop.at];
                    prop.model = stage.model;
                    if (open) prop.model += "-open";
                    else if (section->second > 0 && health < damagedShare * stage.health) prop.model += "-damaged";
                    auto* obstacle = registry.get<runtime::Obstacle>(entity);
                    if (section->second > 0 && !obstacle) closing.emplace_back(entity, prop.at);
                    else if (section->second == 0 && obstacle) opening.emplace_back(entity, prop.at);
                    else if (obstacle) {
                        if (!isDitch(prop.at)) obstacle->health = health;
                        else if (day) obstacle->health = ditchFill; // am Tag wird er wieder ausgehoben
                        obstacle->top = 3.2f;
                        obstacle->gap = open ? gateGap : 0.f;
                        obstacle->friendGap = isGate(prop.at) ? gateGap : 0.f; // der Held schlüpft auch durchs geschlossene Tor
                    }
                });
                for (const auto& [entity, at] : closing) {
                    runtime::Obstacle obstacle{at, sectionLength * .5f, isDitch(at) ? ditchHalf : wallHalf, walls.health[at], acceptedDetour};
                    if (isDitch(at)) obstacle.health = ditchFill, obstacle.detour = ditchDetour, obstacle.shielded = true;
                    registry.emplace<runtime::Obstacle>(entity, std::move(obstacle));
                }
                for (const auto& [entity, at] : opening) registry.remove<runtime::Obstacle>(entity);
                if (day) walls.attacked.clear();
                // Tagsüber zeigen Pfeile am Boden, wo die Horde nachts langläuft.
                const bool preview = registry.get<runtime::RoutePreview>(state) != nullptr;
#ifdef TD_KONZEPT // Konzeptgrafiken ohne Pfeile
                const bool shown = false;
#else
                bool shown = day;
                if (onTutorial(registry)) { // erst wenn der Riss offen ist
                    bool open = false;
                    registry.each<runtime::Prop>([&](entity::Entity, runtime::Prop& prop) { open = open || prop.at == "riss"; });
                    shown = shown && open;
                }
#endif
                if (shown && !preview) registry.emplace<runtime::RoutePreview>(state, runtime::RoutePreview{horde::start, horde::route()});
                else if (!shown && preview) registry.remove<runtime::RoutePreview>(state);
                // Kommt heute Nacht auch jemand von der zweiten Seite, zeigen Pfeile auch diesen Weg.
                const bool both = shown && sideShare(currentClock(registry).day) > 0.f;
                std::vector<entity::Entity> second;
                registry.each<SidePreview>([&](entity::Entity entity, SidePreview&) { second.push_back(entity); });
                if (both && second.empty()) {
                    const auto entity = registry.create();
                    registry.emplace<SidePreview>(entity);
                    registry.emplace<runtime::RoutePreview>(entity, runtime::RoutePreview{sideHere()->from, {"base"}});
                } else if (!both) for (const auto entity : second) registry.destroy(entity);
                *registry.get<Walls>(state) = std::move(walls);
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
inline std::string wallText(const fuhgame::entity::Registry& registry) {
    Walls walls;
    registry.each<Walls>([&](fuhgame::entity::Entity, const Walls& value) { walls = value; });
    const auto state = [&](const std::string& id) {
        const int stage = walls.stage.at(id);
        const std::string gate = !isGate(id) || stage == 0 ? "" : walls.open.count(id) ? " offen (T: zu)" : " zu (T: auf)";
        return (isDitch(id) ? "Graben " : "Abschnitt ") + std::to_string(numberOf(id)) + ": " + stageOf(id, stage).name.str() + gate +
               (stage > 0 && percent(walls, id) < 100 ? " " + std::to_string(percent(walls, id)) + " %" : "");
    };
    if (!walls.attacked.empty()) // nachts wichtiger als die Auswahl
        return walls.stage.at(walls.attacked) > 0 ? "ANGRIFF auf " + state(walls.attacked) : "DURCHBRUCH bei Abschnitt " + std::to_string(numberOf(walls.attacked));
    if (walls.selected.empty()) {
        int built = 0;
        for (const auto& [id, stage] : walls.stage) built += stage > 0;
        return "Abschnitte gebaut: " + std::to_string(built) + " von " + std::to_string(walls.stage.size());
    }
    return state(walls.selected) + (walls.message.empty() ? "" : ", " + walls.message);
}

} // namespace towerdefense
