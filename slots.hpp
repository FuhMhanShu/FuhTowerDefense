// M1.3/M1.6: Strategiekamera, Bauplätze wählen und Türme bauen.
#pragma once

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <set>
#include <string>
#include <vector>

namespace towerdefense {

constexpr int towerCost = 100;
constexpr float towerRange = 18.f; // Meter; reicht vom Bauplatz bis vor die nächste Mauerreihe

struct BuildSelection {
    std::string slot;            // leer: nichts gewählt
    std::set<std::string> built; // Bauplätze mit Turm
    std::string pending;         // Bauplatz, für den bezahlt wird
    std::string message;
};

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
                    for (const char* slot : {"tower-slot-1", "tower-slot-2", "tower-slot-3"}) {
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
                    const auto tower = registry.create();
                    registry.emplace<runtime::Attacker>(tower, runtime::Attacker{slot, towerRange, 1.f, 1.f, 0.f, "tower", "archer", tower::platform});
                    selection.built.insert(slot);
                    selection.pending.clear();
                    selection.message = "Turm gebaut";
                }
                if (!refused.empty()) {
                    selection.pending.clear();
                    selection.message = "Zu wenig Gold";
                }
                // Erster Klick wählt, zweiter Klick auf denselben Platz baut.
                for (const auto& slot : clicks) {
                    const bool again = !slot.empty() && slot == selection.slot;
                    selection.slot = slot;
                    if (!again) {
                        selection.message = slot.empty() ? "" : selection.built.count(slot)
                            ? "Hier steht ein Turm" : "Nochmal klicken: Turm (" + std::to_string(towerCost) + " Gold)";
                    } else if (!selection.built.count(slot) && selection.pending.empty()) {
                        selection.pending = slot;
                        const auto request = registry.create();
                        registry.emplace<runtime::SpendRequest>(request,
                            runtime::SpendRequest{slot, "game.gold", double(towerCost)});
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
