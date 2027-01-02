// Minikarte: Türme, Mauern, Wilma und die Basis, dazu alle Untoten, die gerade jemand sieht. Was angegriffen wird, zieht Kreise.
// Zeichnen, Sichtweiten und Ausschnitt macht die Engine (hud::HudMap), hier steht nur, was auf die Karte gehört.
#pragma once

#include "bau.hpp"
#include "enemies.hpp"
#include "growth.hpp"
#include "horde.hpp"
#include "sections.hpp"
#include "slots.hpp"
#include "texts.hpp"
#include "walls.hpp"
#include "waves.hpp"

#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/hero.hpp>

#include <map>
#include <string>

namespace towerdefense {

struct MiniMap {
    static constexpr float alarmSeconds = 5.f;             ///< so lange zieht ein Treffer Kreise
    static constexpr float baseSight = 32.f, heroSight = 30.f, folkSight = 1.15f; ///< Meter; Türme sehen etwas weiter, als sie schießen (Anteil)
    int size = 1;                        ///< 0 aus, 1 klein, 2 groß
    std::map<std::string, float> health; ///< Kraft im letzten Schritt
    std::map<std::string, float> alarm;  ///< Platzierung → noch so viele Sekunden
    int lives = -1;
    /// Merkt sich, wer gerade Kraft verliert. Bauen und Reparieren zählt nicht.
    void look(const std::string& at, float now) {
        const auto before = health.find(at);
        if (before != health.end() && now < before->second - .01f) alarm[at] = alarmSeconds;
        health[at] = now;
    }
    void step(float seconds) {
        for (auto one = alarm.begin(); one != alarm.end();) (one->second -= seconds) <= 0.f ? one = alarm.erase(one) : ++one;
    }
};
inline Json writeKept(const MiniMap& map) { Json out = jsonObject(); out.obj["size"] = json(map.size); return out; }
inline void readKept(const Json& from, MiniMap& map) { readNumber(from, "size", map.size); map.size = std::clamp(map.size, 0, 2); }

inline fuhgame::project::NativeSystem miniMapSystem() {
    using namespace fuhgame;
    return {{"tower-defense.minimap", entity::Phase::Fixed, 3, {entity::ComponentAccess::write<MiniMap>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                MiniMap* map = nullptr;
                registry.each<MiniMap>([&](entity::Entity, MiniMap& value) { map = &value; });
                if (!map) { registry.emplace<MiniMap>(registry.create(), kept<MiniMap>(registry, "minimap")); return; }
                const Clock clock = currentClock(registry);
                if (clock.pushed("minimap")) map->size = (map->size + 1) % 3;
                map->step(float(step.seconds));
                std::set<std::string> standing;
                registry.each<runtime::Obstacle>([&](entity::Entity, const runtime::Obstacle& one) { if (!one.shielded) standing.insert(one.at), map->look(one.at, one.health); });
                for (auto one = map->health.begin(); one != map->health.end();) {
                    if (standing.count(one->first)) { ++one; continue; }
                    if (clock.phase != Phase::Day) map->alarm[one->first] = 2.f * MiniMap::alarmSeconds; // zerstört
                    one = map->health.erase(one);
                }
                registry.each<Waves>([&](entity::Entity, const Waves& waves) {
                    if (map->lives >= 0 && waves.lives < map->lives) map->alarm["base"] = MiniMap::alarmSeconds;
                    map->lives = waves.lives;
                });
                if (clock.phase == Phase::Day) map->alarm.clear();
            }};
}

} // namespace towerdefense
