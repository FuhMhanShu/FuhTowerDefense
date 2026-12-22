// Testwelle für M1: Zombies laufen vom Zombie-Spawn zur Basis, jede Ankunft kostet ein Leben.
#pragma once

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/spawn.hpp>

#include <string>
#include <vector>

namespace towerdefense {

struct Waves {
    double time = 0.0, nextSpawn = 0.25;
    int number = 0, arrived = 0, defeated = 0;
};

inline fuhgame::project::NativeSystem waveSystem(double interval) {
    using namespace fuhgame;
    return {{"tower-defense.waves", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Waves>()}},
            [interval](entity::Registry& registry, const entity::SystemStep& step) {
                // Der Zustand liegt in der Registry, ein Neustart beginnt also leer.
                entity::Entity state{};
                bool found = false;
                registry.each<Waves>([&](entity::Entity entity, Waves&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Waves>(state, Waves{});
                    // Startturm auf Bauplatz 2, bis man in M1.6 selbst baut.
                    const auto tower = registry.create();
                    registry.emplace<runtime::Attacker>(tower, runtime::Attacker{"tower-slot-2", 14.f, 1.f, 1.f, 0.f});
                }
                Waves waves = *registry.get<Waves>(state);
                waves.time += step.seconds;

                // Angekommene Zombies: entfernen und ein Leben abziehen.
                std::vector<std::pair<entity::Entity, std::string>> arrivals;
                registry.each<runtime::Arrived>([&](entity::Entity entity, runtime::Arrived& arrived) {
                    arrivals.emplace_back(entity, arrived.id);
                });
                for (const auto& [entity, name] : arrivals) {
                    registry.destroy(entity);
                    const auto despawn = registry.create();
                    registry.emplace<runtime::DespawnRequest>(despawn, runtime::DespawnRequest{name});
                    const auto life = registry.create();
                    registry.emplace<runtime::VariableRequest>(life, runtime::VariableRequest{"game.lives", -1.0});
                    ++waves.arrived;
                }

                // Besiegte Zombies entfernen.
                std::vector<std::pair<entity::Entity, std::string>> defeated;
                registry.each<runtime::Defeated>([&](entity::Entity entity, runtime::Defeated& event) {
                    defeated.emplace_back(entity, event.id);
                });
                for (const auto& [entity, name] : defeated) {
                    registry.destroy(entity);
                    const auto despawn = registry.create();
                    registry.emplace<runtime::DespawnRequest>(despawn, runtime::DespawnRequest{name});
                    ++waves.defeated;
                }

                if (waves.time >= waves.nextSpawn) {
                    const std::string name = "wave-zombie-" + std::to_string(++waves.number);
                    const auto request = registry.create();
                    registry.emplace<runtime::SpawnRequest>(request, runtime::SpawnRequest{name, "zombie", "zombie-spawn",
                        {"waypoint-1", "waypoint-2", "waypoint-3", "waypoint-4", "base"}, 6.f}); // 6 Leben
                    waves.nextSpawn += interval;
                }
                *registry.get<Waves>(state) = waves;
            }};
}

inline std::string arrivedText(const fuhgame::entity::Registry& registry) {
    int arrived = 0;
    registry.each<Waves>([&](fuhgame::entity::Entity, const Waves& waves) { arrived = waves.arrived; });
    return "Durchgebrochen: " + std::to_string(arrived);
}

inline std::string defeatedText(const fuhgame::entity::Registry& registry) {
    int defeated = 0;
    registry.each<Waves>([&](fuhgame::entity::Entity, const Waves& waves) { defeated = waves.defeated; });
    return "Besiegt: " + std::to_string(defeated);
}

} // namespace towerdefense
