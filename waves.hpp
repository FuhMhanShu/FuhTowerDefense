// Wellen: Gegner laufen vom Zombie-Spawn zur Basis, jede Ankunft kostet Leben (enemies.hpp).
#pragma once

#include "daycycle.hpp"
#include "enemies.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/spawn.hpp>

#include <string>
#include <vector>

namespace towerdefense {

constexpr int lastDay = 3;

// Bis zum Platz fester Weg, danach suchen sich die Zombies selbst die Lücke zur Basis (M3.2).
namespace horde {
constexpr const char* start = "zombie-spawn";
inline std::vector<std::string> route() { return {"waypoint-1", "waypoint-2", "base"}; }
} // namespace horde

struct Waves {
    double time = 0.0, nextSpawn = 0.25;
    int number = 0, arrived = 0, defeated = 0;
    int day = 0, left = 0; // Tag der laufenden Welle, noch nicht erschienene Gegner
};

inline fuhgame::project::NativeSystem waveSystem(double interval) {
    using namespace fuhgame;
    return {{"tower-defense.waves", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Waves>(), entity::ComponentAccess::write<Clock>()}},
            [interval](entity::Registry& registry, const entity::SystemStep& step) {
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

                // Angekommene Gegner: entfernen und Leben abziehen.
                std::vector<std::pair<entity::Entity, std::string>> arrivals;
                registry.each<runtime::Arrived>([&](entity::Entity entity, runtime::Arrived& arrived) {
                    arrivals.emplace_back(entity, arrived.id);
                });
                for (const auto& [entity, name] : arrivals) {
                    registry.destroy(entity);
                    const auto despawn = registry.create();
                    registry.emplace<runtime::DespawnRequest>(despawn, runtime::DespawnRequest{name});
                    const auto life = registry.create();
                    registry.emplace<runtime::VariableRequest>(life, runtime::VariableRequest{"game.lives", -double(enemyByName(name).lives)});
                    ++waves.arrived;
                }

                // Besiegte Gegner: entfernen und Gold geben.
                std::vector<std::pair<entity::Entity, std::string>> defeated;
                registry.each<runtime::Defeated>([&](entity::Entity entity, runtime::Defeated& event) {
                    defeated.emplace_back(entity, event.id);
                });
                for (const auto& [entity, name] : defeated) {
                    registry.destroy(entity);
                    const auto despawn = registry.create();
                    registry.emplace<runtime::DespawnRequest>(despawn, runtime::DespawnRequest{name});
                    const auto reward = registry.create();
                    registry.emplace<runtime::VariableRequest>(reward, runtime::VariableRequest{"game.gold", enemyByName(name).gold});
                    ++waves.defeated;
                }

                // Eine Welle je Tag, ab der Dämmerung.
                const Clock clock = currentClock(registry);
                if (clock.phase != Phase::Day && waves.day != clock.day) {
                    waves.day = clock.day;
                    waves.left = waveSize(clock.day);
                    waves.nextSpawn = waves.time;
                    const auto count = registry.create();
                    registry.emplace<runtime::VariableRequest>(count, runtime::VariableRequest{"game.wave", 1.0});
                }
                // Alle Gegner weg: nächster Tag.
                if (clock.phase == Phase::Night && waves.day == clock.day && waves.left == 0 &&
                    waves.number == waves.arrived + waves.defeated) {
                    // Nach der letzten Nacht bleibt der Tag stehen; die Regel "win" beendet das Spiel.
                    const int day = std::min(clock.day + 1, lastDay);
                    registry.each<Clock>([&](entity::Entity, Clock& value) { value = {day, Phase::Day, 0.0, -1, 7.f, value.gateOrders, value.towerOrders}; });
                    const auto survived = registry.create();
                    registry.emplace<runtime::VariableRequest>(survived, runtime::VariableRequest{"game.nights", 1.0});
                    if (day != clock.day) {
                        const auto next = registry.create();
                        registry.emplace<runtime::VariableRequest>(next, runtime::VariableRequest{"game.day", 1.0});
                    }
                }
                if (waves.left > 0 && waves.time >= waves.nextSpawn) {
                    const EnemyType& type = enemyAt(waves.day, waveSize(waves.day) - waves.left);
                    const std::string id = type.id, name = enemyName(type, ++waves.number);
                    --waves.left;
                    const auto request = registry.create();
                    registry.emplace<runtime::SpawnRequest>(request, runtime::SpawnRequest{name, id, horde::start,
                        horde::route(), type.health, id, id + "-death",
                        id + "-attack", type.arriveDistance, type.strength}); // greift vor der Burgmauer an
                    waves.nextSpawn = waves.time + interval;
                }
                *registry.get<Waves>(state) = waves;
            }};
}

inline std::string arrivedText(const fuhgame::entity::Registry& registry) {
    int arrived = 0;
    registry.each<Waves>([&](fuhgame::entity::Entity, const Waves& waves) { arrived = waves.arrived; });
    return "durchgebrochen: " + std::to_string(arrived);
}

inline std::string defeatedText(const fuhgame::entity::Registry& registry) {
    int defeated = 0;
    registry.each<Waves>([&](fuhgame::entity::Entity, const Waves& waves) { defeated = waves.defeated; });
    return "Besiegt: " + std::to_string(defeated);
}

} // namespace towerdefense
