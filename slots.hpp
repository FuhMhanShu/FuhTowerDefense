// M1.3: Strategiekamera und per Maus wählbare Bauplätze.
#pragma once

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <string>
#include <vector>

namespace towerdefense {

struct BuildSelection {
    std::string slot; // leer: nichts gewählt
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
                    registry.emplace<runtime::StrategyView>(state, runtime::StrategyView{"spawn", 105.f});
                    for (const char* slot : {"tower-slot-1", "tower-slot-2", "tower-slot-3"}) {
                        const auto target = registry.create();
                        registry.emplace<runtime::PickTarget>(target, runtime::PickTarget{slot, 3.f});
                    }
                }
                std::vector<entity::Entity> events; // keine Strukturänderung während each()
                registry.each<runtime::Picked>([&](entity::Entity entity, runtime::Picked& picked) {
                    registry.get<BuildSelection>(state)->slot = picked.id;
                    events.push_back(entity);
                });
                for (const auto event : events) registry.destroy(event);
            }};
}

inline std::string selectionText(const fuhgame::entity::Registry& registry) {
    std::string slot;
    registry.each<BuildSelection>([&](fuhgame::entity::Entity, const BuildSelection& selection) { slot = selection.slot; });
    return slot.empty() ? "Bauplatz: keiner (Linksklick)" : "Bauplatz " + slot.substr(slot.size() - 1) + " gewählt";
}

} // namespace towerdefense
