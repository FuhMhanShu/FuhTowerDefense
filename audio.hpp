// Klänge und Musik: hört dem Spiel zu und nennt der Engine den passenden Namen aus audio.json.
// Schüsse, Treffer, Tode, Schritte und Klicks erkennt die Engine selbst (docs/concepts/audio.md).
#pragma once

#include "growth.hpp"
#include "lairs.hpp"
#include "loot.hpp"
#include "traps.hpp"
#include "walls.hpp"
#include "waves.hpp"

#include <fuhgame/runtime/game_sounds.hpp>

#include <string>

namespace towerdefense {

/// Der letzte Stand; ein Klang entsteht aus dem Unterschied.
struct Heard {
    Clock clock;
    Growth growth;
    Lairs lairs;
    std::set<std::string> chests, gates;
    int arrived = 0, defeated = 0, kingPhase = 0, sieges = 0;
    bool king = false, map = false;
    const EnemyType* leader = &kingType;
    std::size_t held = 0, lost = 0; ///< Orte
    std::size_t plans = 0;
};

inline Heard listen(const fuhgame::entity::Registry& registry) {
    using fuhgame::entity::Entity;
    Heard now;
    now.clock = currentClock(registry);
    now.growth = currentGrowth(registry);
    registry.each<Lairs>([&](Entity, const Lairs& lairs) { now.lairs = lairs; });
    registry.each<Loot>([&](Entity, const Loot& loot) { now.chests = loot.empty; });
    registry.each<Walls>([&](Entity, const Walls& walls) { now.gates = walls.open; });
    registry.each<Waves>([&](Entity, const Waves& waves) {
        now.arrived = waves.arrived;
        now.defeated = waves.defeated;
        now.king = waves.king >= 0.f;
        now.leader = waves.leader;
        now.kingPhase = waves.kingPhase;
        now.sieges = waves.sieges;
    });
    registry.each<Plans>([&](Entity, const Plans& plans) { now.plans = plans.found.size(); });
    registry.each<Journey>([&](Entity, const Journey& journey) { now.map = journey.open; now.held = journey.held.size(); now.lost = journey.lost.size(); });
    return now;
}

inline std::string trackOf(const fuhgame::entity::Registry& registry, const Heard& now) {
    if (onLand(registry)) return "tag";
    if (currentLevel(registry).dungeon) return "gruft";
    if (now.king) return "koenig";
    if (const int at = placeOf(currentLevel(registry).id); now.clock.phase == Phase::Night && at >= 0 && !places[std::size_t(at)].music.empty()) return places[std::size_t(at)].music;
    return now.clock.phase == Phase::Day ? "tag" : now.clock.phase == Phase::Dusk ? "daemmerung" : "nacht";
}

/// Nach Mauern, Fallen und Kisten, vor dem Bauplatz-System: Das räumt die Zahlungen weg.
inline fuhgame::project::NativeSystem soundSystem() {
    using namespace fuhgame;
    return {{"tower-defense.sounds", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Heard>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                entity::Entity state{};
                bool found = false;
                registry.each<Heard>([&](entity::Entity entity, Heard&) { state = entity; found = true; });
                const Heard now = listen(registry);
                if (!found) { // was beim Laden schon so war, macht kein Geräusch
                    state = registry.create();
                    registry.emplace<Heard>(state, now);
                    registry.emplace<runtime::Music>(state, runtime::Music{trackOf(registry, now)});
                    return;
                }
                const Heard before = *registry.get<Heard>(state);
                std::vector<runtime::PlaySound> sounds;
                const auto play = [&](std::string name, std::string at = {}) { sounds.push_back({std::move(name), std::move(at), {}}); };

                // Zahlungen: gebaut, gespannt, gelernt oder abgelehnt.
                registry.each<runtime::Spent>([&](entity::Entity, const runtime::Spent& spent) {
                    if (!spent.paid) play("ui.denied");
                    else if (isSection(spent.id))
                        registry.each<Walls>([&](entity::Entity, const Walls& walls) { play(std::string("build.") + stageOf(spent.id, walls.stage.at(spent.id)).model, spent.id); });
                    else if (trapKind(spent.id)) play("build.trap", spent.id);
                    else if (spent.id == "skill") play("hero.learned");
                });
                for (const auto& chest : now.chests) if (!before.chests.count(chest)) play("chest.open", chest);
                for (const auto& gate : now.gates) if (!before.gates.count(gate)) play("gate.open", gate);
                for (const auto& gate : before.gates) if (!now.gates.count(gate)) play("gate.close", gate);
                for (std::size_t i = 0; i < now.lairs.places.size(); ++i) {
                    const std::string at = "lair-" + std::to_string(i + 1);
                    if (now.lairs.places[i].awake && !before.lairs.places[i].awake) play("lair.wake", at);
                    if (now.lairs.places[i].looted && !before.lairs.places[i].looted) play("chest.open", at);
                }

                // Der Held
                const auto& grown = now.growth;
                if (grown.level() > before.growth.level()) play("hero.level");
                else if (grown.message != before.growth.message && grown.message.rfind("Gefunden", 0) == 0) play("gear.found");
                if (grown.learned != before.growth.learned) play("hero.learned");
                if (now.plans > before.plans) play("gear.found"), play("hero.learned");
                const auto worn = [](const Growth& growth) { std::string all; for (const auto& piece : growth.worn) all += gearName(piece) + std::to_string(gearWorth(piece)) + ' '; return all; };
                if (worn(grown) != worn(before.growth)) play("gear.worn");

                // Uhr, Horde, Betriebsart
                if (now.clock.phase != before.clock.phase && now.clock.phase != Phase::Night) play(now.clock.phase == Phase::Dusk ? "time.dusk" : "time.morning");
                const bool foggy = !currentLevel(registry).dungeon && currentWeather(now.clock) == WeatherKind::Fog;
                if (foggy && currentWeather(before.clock) != WeatherKind::Fog) play("weather.fog");
                if (now.clock.build != before.clock.build) play("ui.mode");
                if (now.held > before.held) play("journey.held");
                if (now.lost > before.lost) play("journey.lost");
                else if (now.map && !before.map) play("journey.map");
                if (now.arrived > before.arrived) play("base.hit", "base");
                if (now.defeated > before.defeated) play("coins");
                if (now.sieges > before.sieges) play("siege.comes", "zombie-spawn");
                if (now.king && !before.king) play(std::string(now.leader->id) + ".comes");
                else if (now.king && now.kingPhase > before.kingPhase) play(std::string(now.leader->id) + ".rage");

                for (auto& sound : sounds) registry.emplace<runtime::PlaySound>(registry.create(), std::move(sound));
                registry.get<runtime::Music>(state)->track = trackOf(registry, now);
                *registry.get<Heard>(state) = now;
            }};
}

} // namespace towerdefense
