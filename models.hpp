// Eigene Modelle aus CSG (M2, GE-03): Zombie, Turm und Schütze. Ursprung am Boden, Blick nach -Z.
#pragma once

#include "tower.hpp"
#include "zombie.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>

namespace towerdefense {

// Legt die Modelle einmal je Lauf in die Registry; der Player lädt sie mit Detailstufen.
inline fuhgame::project::NativeSystem modelSystem() {
    using namespace fuhgame;
    return {{"tower-defense.models", entity::Phase::Fixed, -3, {entity::ComponentAccess::write<runtime::Model>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                bool found = false;
                registry.each<runtime::Model>([&](entity::Entity, runtime::Model&) { found = true; });
                if (found) return;
                // Zombie: 16 Bilder Schlurfgang, ein Zyklus je 1,1 m Weg. Schütze: 12 Bilder je Schuss.
                for (auto model : {runtime::Model{"zombie", zombie::walkFrames(16, .016f), 1.1f},
                                   runtime::Model{"tower", {tower::mesh()}, 0.f},
                                   runtime::Model{"archer", tower::shootFrames(12), 0.f}}) {
                    const auto entity = registry.create();
                    registry.emplace<runtime::Model>(entity, std::move(model));
                }
            }};
}

} // namespace towerdefense
