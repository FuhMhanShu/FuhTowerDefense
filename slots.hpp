// M1.3/M1.6/M4: Strategiekamera, Bauplätze wählen, Türme bauen und ausbauen.
#pragma once

#include "daycycle.hpp"
#include "tower.hpp"
#include "towers.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <map>
#include <string>
#include <vector>

namespace towerdefense {

struct Tower { int type = 0, level = 0; };

struct BuildSelection {
    std::string slot;                   // leer: nichts gewählt
    std::map<std::string, Tower> built; // Bauplätze mit Turm
    int type = 0;                       // Turmart für den nächsten Bau, B schaltet weiter
    int orders = 0;                     // schon ausgeführte Tastendrücke auf B
    std::string pending;                // Bauplatz, für den bezahlt wird
    Tower ordered;                      // was dafür entsteht
    std::string message;
};

/// Was der nächste Klick auf den Platz täte.
inline std::string towerOffer(const BuildSelection& selection, const std::string& slot) {
    const auto price = [](const TowerType& type, int level) { return " (" + std::to_string(type.levels[std::size_t(level)].cost) + " Gold)"; };
    const auto found = selection.built.find(slot);
    if (found == selection.built.end()) {
        const auto& type = towerTypes[std::size_t(selection.type)];
        return std::string("Nochmal klicken: ") + type.name + price(type, 0) + ", B: andere Art";
    }
    const auto& type = towerTypes[std::size_t(found->second.type)];
    const int level = found->second.level;
    if (level + 1 >= towerLevels) return std::string(type.name) + " fertig ausgebaut";
    return std::string(type.name) + levelText(level) + ", nochmal klicken: Stufe " + std::to_string(level + 2) + price(type, level + 1);
}

/// Werte des Turms für die Engine; beim Ausbau bleibt die Wartezeit bis zum nächsten Schuss.
inline fuhgame::runtime::Attacker attackerOf(const std::string& slot, const Tower& tower, float cooldown) {
    const auto& type = towerTypes[std::size_t(tower.type)];
    const auto& level = type.levels[std::size_t(tower.level)];
    fuhgame::runtime::Attacker attacker;
    attacker.at = slot;
    attacker.range = level.range;
    attacker.damage = level.damage;
    attacker.interval = level.interval;
    attacker.cooldown = cooldown;
    attacker.model = tower.level == 0 ? "tower" : "tower-" + std::to_string(tower.level + 1);
    attacker.turret = type.id;
    attacker.turretHeight = tower::platform;
    attacker.minRange = type.minRange;
    attacker.speed = type.speed;
    attacker.arc = type.arc;
    attacker.muzzle = type.muzzle;
    attacker.splash = level.splash;
    attacker.slow = level.slow;
    attacker.slowSeconds = level.slowSeconds;
    attacker.projectile = std::string(type.id) + "-shot";
    attacker.impact = std::string(type.id) + "-hit";
    return attacker;
}

inline fuhgame::project::NativeSystem slotSystem() {
    using namespace fuhgame;
    return {{"tower-defense.slots", entity::Phase::Fixed, 1, {entity::ComponentAccess::write<BuildSelection>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                entity::Entity state{};
                bool found = false;
                registry.each<BuildSelection>([&](entity::Entity entity, BuildSelection&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<BuildSelection>(state, BuildSelection{});
                    registry.emplace<runtime::StrategyView>(state, runtime::StrategyView{"waypoint-3", 90.f, 18.f, 95.f, 60.f});
                    for (int i = 1; i <= towerSlots; ++i) {
                        const std::string slot = "tower-slot-" + std::to_string(i);
                        const auto target = registry.create();
                        registry.emplace<runtime::PickTarget>(target, runtime::PickTarget{slot, 3.f});
                    }
                }
                BuildSelection selection = *registry.get<BuildSelection>(state);
                std::vector<entity::Entity> done; // keine Strukturänderung während each()
                std::vector<std::string> clicks, paid, refused;
                registry.each<runtime::Picked>([&](entity::Entity entity, runtime::Picked& picked) {
                    clicks.push_back(picked.id.rfind("tower-slot-", 0) == 0 ? picked.id : std::string());
                    done.push_back(entity);
                });
                registry.each<runtime::Spent>([&](entity::Entity entity, runtime::Spent& spent) {
                    if (spent.id.rfind("tower-slot-", 0) == 0) (spent.paid ? paid : refused).push_back(spent.id);
                    done.push_back(entity);
                });
                for (const auto entity : done) registry.destroy(entity);

                for (const auto& slot : paid) {
                    const bool fresh = !selection.built.count(slot);
                    selection.built[slot] = selection.ordered;
                    entity::Entity tower{};
                    float cooldown = 0.f;
                    if (fresh) tower = registry.create();
                    else registry.each<runtime::Attacker>([&](entity::Entity entity, runtime::Attacker& attacker) {
                        if (attacker.at == slot) tower = entity, cooldown = attacker.cooldown;
                    });
                    auto attacker = attackerOf(slot, selection.ordered, cooldown);
                    if (fresh) {
                        registry.emplace<runtime::Attacker>(tower, std::move(attacker));
                        registry.emplace<runtime::Obstacle>(tower, runtime::Obstacle{slot, 1.4f, 1.4f}); // Zombies gehen um den Turm herum
                    }
                    else *registry.get<runtime::Attacker>(tower) = std::move(attacker);
                    selection.pending.clear();
                    selection.message = (fresh ? "Gebaut. " : "Ausgebaut. ") + towerOffer(selection, slot);
                }
                if (!refused.empty()) {
                    selection.pending.clear();
                    selection.message = "Zu wenig Gold";
                }
                // B: nächste Turmart, solange der gewählte Platz leer ist.
                const int orders = currentClock(registry).towerOrders;
                if (orders != selection.orders && (selection.slot.empty() || !selection.built.count(selection.slot))) {
                    selection.type = (selection.type + orders - selection.orders) % int(towerTypes.size());
                    if (selection.slot.empty()) selection.message = std::string("Nächster Turm: ") + towerTypes[std::size_t(selection.type)].name;
                    else selection.message = towerOffer(selection, selection.slot);
                }
                selection.orders = orders;
                // Erster Klick wählt, zweiter Klick auf denselben Platz baut oder baut aus.
                for (const auto& slot : clicks) {
                    const bool again = !slot.empty() && slot == selection.slot;
                    selection.slot = slot;
                    if (!again) selection.message = slot.empty() ? "" : towerOffer(selection, slot);
                    else if (selection.pending.empty()) {
                        const auto found = selection.built.find(slot);
                        const Tower next = found == selection.built.end() ? Tower{selection.type, 0} : Tower{found->second.type, found->second.level + 1};
                        if (next.level >= towerLevels) continue;
                        selection.pending = slot;
                        selection.ordered = next;
                        const auto request = registry.create();
                        registry.emplace<runtime::SpendRequest>(request, runtime::SpendRequest{slot, "game.gold",
                            double(towerTypes[std::size_t(next.type)].levels[std::size_t(next.level)].cost)});
                    }
                }
                *registry.get<BuildSelection>(state) = std::move(selection);
            }};
}

inline std::vector<std::string> selectionText(const fuhgame::entity::Registry& registry) {
    BuildSelection state;
    registry.each<BuildSelection>([&](fuhgame::entity::Entity, const BuildSelection& value) { state = value; });
    std::vector<std::string> lines{state.slot.empty() ? "Bauplatz: keiner (Linksklick)"
                                                      : "Bauplatz " + state.slot.substr(state.slot.size() - 1) + " gewählt"};
    if (!state.message.empty()) lines.push_back(state.message);
    lines.push_back("Türme: " + std::to_string(state.built.size()));
    return lines;
}

} // namespace towerdefense
