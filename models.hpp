// Eigene Modelle aus CSG (M2, GE-03): Zombie, Turm und Schütze. Ursprung am Boden, Blick nach -Z.
#pragma once

#include "props.hpp"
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
                                   runtime::Model{"zombie-death", zombie::dieFrames(10, .016f), 0.f},
                                   runtime::Model{"zombie-attack", zombie::attackFrames(12, .016f), 0.f},
                                   runtime::Model{"tower", {tower::mesh()}, 0.f},
                                   runtime::Model{"archer", tower::shootFrames(12), 0.f},
                                   runtime::Model{"chest", props::chestFrames(), 0.f},
                                   runtime::Model{"base", props::baseFrames(), 0.f}}) {
                    const auto entity = registry.create();
                    registry.emplace<runtime::Model>(entity, std::move(model));
                }
            }};
}

// Die Fahne der Basis weht (12 Bilder, gut eine Sekunde je Schleife).
inline fuhgame::project::NativeSystem flagSystem() {
    using namespace fuhgame;
    struct Flag { double time = 0.0; };
    return {{"tower-defense.flag", entity::Phase::Fixed, -2, {entity::ComponentAccess::write<runtime::Prop>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                bool found = false;
                registry.each<Flag>([&](entity::Entity entity, Flag& flag) {
                    found = true;
                    flag.time += step.seconds;
                    registry.get<runtime::Prop>(entity)->frame = std::size_t(flag.time * 10.0) % props::flagSteps;
                });
                if (found) return;
                const auto entity = registry.create();
                registry.emplace<Flag>(entity, Flag{});
                registry.emplace<runtime::Prop>(entity, runtime::Prop{"base", "base"});
            }};
}

} // namespace towerdefense
