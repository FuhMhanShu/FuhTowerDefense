// M1.8: Tag -> Dämmerung -> Nacht. Die Nacht endet, wenn die Welle vorbei ist.
#pragma once

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace towerdefense {

constexpr double daySeconds = 90.0, duskSeconds = 10.0;

enum class Phase { Day, Dusk, Night };

struct Clock {
    int day = 1;
    Phase phase = Phase::Day;
    double time = 0.0; // seit Beginn der Phase
};

inline Clock currentClock(const fuhgame::entity::Registry& registry) {
    Clock clock;
    registry.each<Clock>([&](fuhgame::entity::Entity, const Clock& value) { clock = value; });
    return clock;
}

inline fuhgame::project::NativeSystem daySystem() {
    using namespace fuhgame;
    return {{"tower-defense.day", entity::Phase::Fixed, -2, {entity::ComponentAccess::write<Clock>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Clock>([&](entity::Entity entity, Clock&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Clock>(state, Clock{});
                    registry.emplace<runtime::Daylight>(state, runtime::Daylight{});
                }
                Clock clock = *registry.get<Clock>(state);
                clock.time += step.seconds;

                // Taste N: „Nacht jetzt starten“.
                std::vector<entity::Entity> done;
                bool startNow = false;
                registry.each<runtime::Command>([&](entity::Entity entity, runtime::Command& command) {
                    startNow = startNow || command.name == "key.n";
                    done.push_back(entity);
                });
                for (const auto entity : done) registry.destroy(entity);

                if (clock.phase == Phase::Day && (startNow || clock.time >= daySeconds))
                    clock = {clock.day, Phase::Dusk, 0.0};
                else if (clock.phase == Phase::Dusk && clock.time >= duskSeconds)
                    clock = {clock.day, Phase::Night, 0.0};

                auto& light = registry.get<runtime::Daylight>(state)->level;
                const float target = clock.phase == Phase::Day ? 1.f : clock.phase == Phase::Dusk ? 0.45f : 0.f;
                const float change = float(step.seconds) / 4.f; // fließender Wechsel
                light += std::clamp(target - light, -change, change);
                // In der zweiten und dritten Nacht regnet es; der Regen setzt in der Dämmerung ein.
                auto& rain = registry.get<runtime::Daylight>(state)->rain;
                const float wet = clock.phase != Phase::Day && clock.day >= 2 ? (clock.day >= 3 ? 1.f : 0.5f) : 0.f;
                rain += std::clamp(wet - rain, -change, change);
                *registry.get<Clock>(state) = clock;
            }};
}

inline std::string clockText(const fuhgame::entity::Registry& registry) {
    const Clock clock = currentClock(registry);
    const std::string day = std::to_string(clock.day);
    if (clock.phase == Phase::Day) return "Tag " + day + " (N: Nacht jetzt starten)";
    return (clock.phase == Phase::Dusk ? "Dämmerung, Tag " : "Nacht ") + day;
}

} // namespace towerdefense
