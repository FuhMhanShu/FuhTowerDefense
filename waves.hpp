// Testwelle für M1: erzeugt Zombies am Zombie-Spawn und entfernt sie nach einer Weile.
#pragma once

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>

#include <vector>
#include <string>
#include <utility>

namespace towerdefense {

struct Waves {
    double time = 0.0, nextSpawn = 0.25;
    int number = 0;
    std::vector<std::pair<std::string, double>> alive; // Name, Zeit des Entfernens
};

inline fuhgame::project::NativeSystem waveSystem(double interval, double lifetime) {
    using namespace fuhgame;
    return {{"tower-defense.waves", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Waves>()}},
            [interval, lifetime](entity::Registry& registry, const entity::SystemStep& step) {
                // Der Zustand liegt in der Registry, ein Neustart beginnt also leer.
                entity::Entity state{};
                bool found = false;
                registry.each<Waves>([&](entity::Entity entity, Waves&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Waves>(state, Waves{});
                }
                Waves waves = *registry.get<Waves>(state);
                waves.time += step.seconds;
                while (!waves.alive.empty() && waves.alive.front().second <= waves.time) {
                    const auto request = registry.create();
                    registry.emplace<runtime::DespawnRequest>(request, runtime::DespawnRequest{waves.alive.front().first});
                    waves.alive.erase(waves.alive.begin());
                }
                if (waves.time >= waves.nextSpawn) {
                    const std::string name = "wave-zombie-" + std::to_string(++waves.number);
                    const auto request = registry.create();
                    registry.emplace<runtime::SpawnRequest>(request, runtime::SpawnRequest{name, "zombie", "zombie-spawn"});
                    waves.alive.emplace_back(name, waves.time + lifetime);
                    waves.nextSpawn += interval;
                }
                *registry.get<Waves>(state) = std::move(waves);
            }};
}

} // namespace towerdefense
