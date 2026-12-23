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
                const auto keep = tower::mesh();
                const auto castle = props::baseParts();
                for (auto model : {runtime::Model{"zombie", zombie::walkFrames(16, .016f), 1.1f},
                                   runtime::Model{"zombie-death", zombie::dieFrames(10, .016f), 0.f},
                                   runtime::Model{"zombie-attack", zombie::attackFrames(12, .016f), 0.f},
                                   runtime::Model{"tower", {keep.rest}, 0.f, keep.surface, "stone"},
                                   runtime::Model{"archer", tower::shootFrames(12), 0.f},
                                   runtime::Model{"chest", props::chestFrames(), 0.f},
                                   runtime::Model{"base", props::baseFrames(castle.rest), 0.f, castle.surface, "stone"},
                                   runtime::Model{"lantern", props::lanternFrames(), 0.f},
                                   runtime::Model{"build-site", {props::buildSite()}, 0.f},
                                   runtime::Model{"graves", {props::graves()}, 0.f}}) {
                    const auto entity = registry.create();
                    registry.emplace<runtime::Model>(entity, std::move(model));
                }
            }};
}

// Kulisse an den Platzierungen des Levels; Fahne und Laternen bewegen sich (Bilder je Sekunde).
inline fuhgame::project::NativeSystem decoSystem() {
    using namespace fuhgame;
    struct Loop { double time = 0.0; int frames = 1; double rate = 0.0; };
    return {{"tower-defense.deco", entity::Phase::Fixed, -2, {entity::ComponentAccess::write<runtime::Prop>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                bool found = false;
                registry.each<Loop>([&](entity::Entity entity, Loop& loop) {
                    found = true;
                    loop.time += step.seconds;
                    registry.get<runtime::Prop>(entity)->frame = std::size_t(loop.time * loop.rate) % std::size_t(loop.frames);
                });
                if (found) return;
                const auto add = [&](const char* at, const char* model, int frames, double rate, double start) {
                    const auto entity = registry.create();
                    registry.emplace<Loop>(entity, Loop{start, frames, rate});
                    registry.emplace<runtime::Prop>(entity, runtime::Prop{at, model});
                };
                add("base", "base", props::flagSteps, 10.0, 0.0);
                int n = 0; // versetzt, damit die Laternen nicht im Takt flackern
                for (const char* at : {"waypoint-1", "waypoint-2", "waypoint-3", "waypoint-4"})
                    add(at, "lantern", props::lanternSteps, 8.0, .2 * ++n);
                for (const char* at : {"tower-slot-1", "tower-slot-2", "tower-slot-3"}) add(at, "build-site", 1, 0.0, 0.0);
                add("zombie-spawn", "graves", 1, 0.0, 0.0);
            }};
}

} // namespace towerdefense
