// Öl und Feuer: Der Ölgraben brennt einmal je Nacht, ein Klick, ein Ölfass, ein Blitz oder ein brennender Untoter zündet ihn an.
// Am Morgen ist er wieder voll. Wer brennt, steckt die Nachbarn an (Engine: runtime::Fire). Zahlen: balance.json ("fire").
#pragma once

#include "traps.hpp"
#include "walls.hpp"

#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/game_sounds.hpp>

#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

struct Fires {
    std::set<std::string> burnt;          ///< Gräben, die diese Nacht schon gebrannt haben
    std::map<std::string, float> burning; ///< Gräben und Pfützen, Sekunden bis zum Verlöschen
    float crackle = 0.f;                  ///< bis zum nächsten Knistern
    int lit = 0, day = 0;
    float time = 0.f;
};
struct FireGlow { std::string at; }; ///< an der Lampe eines Feuers

constexpr const char* oilDitch = "oil-ditch";
inline bool hasOil(const Walls& walls, const std::string& id) {
    const auto found = walls.stage.find(id);
    return found != walls.stage.end() && std::string(stageOf(id, found->second).model) == oilDitch;
}

/// Nach Mauern und Fallen, vor dem Bauplatz-System: Das räumt die Klicks weg.
inline fuhgame::project::NativeSystem fireSystem() {
    using namespace fuhgame;
    return {{"tower-defense.fire", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Fires>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Fires>([&](entity::Entity entity, Fires&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Fires>(state); // gespeichert wird nur am Tag, da ist jeder Graben voll
                }
                Fires fires = *registry.get<Fires>(state);
                fires.time += float(step.seconds);
                Walls walls;
                registry.each<Walls>([&](entity::Entity, const Walls& value) { walls = value; });
                Traps traps;
                registry.each<Traps>([&](entity::Entity, const Traps& value) { traps = value; });
                const Clock clock = currentClock(registry);
                const bool day = clock.phase == Phase::Day;
                if (day || clock.day != fires.day) fires.burnt.clear(); // über Tag wird nachgefüllt, auch wenn der Spieler ihn überspringt
                fires.day = clock.day;
                float rain = 0.f;
                registry.each<runtime::Daylight>([&](entity::Entity, const runtime::Daylight& sky) { rain = sky.rain; });

                std::vector<std::string> light;
                std::vector<entity::Entity> spent;
                std::set<std::string> watched;
                registry.each<runtime::Sensor>([&](entity::Entity entity, runtime::Sensor& sensor) {
                    if (!sensor.fire) return;
                    const bool barrel = trapKind(sensor.at) != nullptr;
                    if (barrel ? !traps.armed.count(sensor.at) : !hasOil(walls, sensor.at) || fires.burnt.count(sensor.at) || day) spent.push_back(entity);
                    else {
                        watched.insert(sensor.at);
                        if (sensor.hit && !barrel) light.push_back(sensor.at); // Fässer zündet traps.hpp
                    }
                });
                if (!day) {
                    registry.each<runtime::Picked>([&](entity::Entity, const runtime::Picked& picked) { light.push_back(picked.id); });
                    if (clock.pushed("section")) light.push_back(walls.selected); // Karte der Anzeige
                }
                const auto burn = [&](const std::string& id, float seconds, bool ditch) {
                    seconds *= 1.f - (1.f - fireInRain) * std::min(1.f, 1.4f * rain);
                    runtime::Fire fire;
                    fire.at = id;
                    fire.radius = barrelPuddle;
                    if (ditch) fire.halfX = 3.5f + ditchReach, fire.halfZ = 1.4f + ditchReach;
                    fire.seconds = seconds;
                    fire.flames = {burnSeconds, burnDamage, burnSpread, burnChain, "flames"};
                    fire.model = "oil-fire";
                    registry.emplace<runtime::Fire>(registry.create(), std::move(fire));
                    const auto lamp = registry.create();
                    runtime::Lamp glow;
                    glow.at = id;
                    glow.color[0] = 1.f, glow.color[1] = .46f, glow.color[2] = .12f;
                    glow.intensity = 9.f;
                    glow.radius = 19.f;
                    glow.nightOnly = false;
                    registry.emplace<runtime::Lamp>(lamp, glow);
                    registry.emplace<FireGlow>(lamp, FireGlow{id});
                    registry.emplace<runtime::PlaySound>(registry.create(), runtime::PlaySound{"fire.light", id, {}});
                    fires.burning[id] = seconds;
                    ++fires.lit;
                };
                for (const auto& id : light) {
                    if (!hasOil(walls, id) || !fires.burnt.insert(id).second) continue;
                    burn(id, ditchSeconds, true);
                }
                // Ein Fass hinterlässt eine brennende Pfütze.
                std::vector<std::string> blown;
                registry.each<runtime::Blast>([&](entity::Entity, runtime::Blast& blast) {
                    if (const auto* kind = trapKind(blast.at); kind && std::string(kind->id) == "barrel" && !fires.burning.count(blast.at)) blown.push_back(blast.at);
                });
                for (const auto& id : blown) burn(id, puddleSeconds, false);

                for (auto fire = fires.burning.begin(); fire != fires.burning.end();) {
                    fire->second -= float(step.seconds);
                    if (fire->second > 0.f) { ++fire; continue; }
                    registry.each<FireGlow>([&](entity::Entity entity, const FireGlow& glow) { if (glow.at == fire->first) spent.push_back(entity); });
                    fire = fires.burning.erase(fire);
                }
                fires.crackle -= float(step.seconds);
                if (!fires.burning.empty() && fires.crackle <= 0.f) {
                    fires.crackle = 1.1f;
                    for (const auto& [id, left] : fires.burning) registry.emplace<runtime::PlaySound>(registry.create(), runtime::PlaySound{"fire.burn", id, {}});
                }
                for (const auto entity : spent) registry.destroy(entity);
                const auto watch = [&](const std::string& id, float reach) {
                    if (!watched.count(id)) registry.emplace<runtime::Sensor>(registry.create(), runtime::Sensor{id, reach, false, true});
                };
                if (!day)
                    for (const auto& [id, stage] : walls.stage)
                        if (hasOil(walls, id) && !fires.burnt.count(id)) watch(id, 3.f);
                for (const auto& id : traps.armed)
                    if (std::string(trapKind(id)->id) == "barrel") watch(id, 1.f);
                registry.each<runtime::Prop>([&](entity::Entity, runtime::Prop& prop) {
                    const bool burning = fires.burning.count(prop.at) > 0;
                    if (fires.burnt.count(prop.at) && prop.model == oilDitch) prop.model = "oil-ditch-burnt"; // die Flammen kommen aus effects/oil-fire.vfx.json
                    else if (burning && trapKind(prop.at)) prop.model = "oil-puddle-fire";
                    if (burning && trapKind(prop.at)) prop.frame = std::size_t(fires.time * 14.f) % 10;
                    else if (hasOil(walls, prop.at) || trapKind(prop.at)) prop.frame = 0;
                });
                *registry.get<Fires>(state) = std::move(fires);
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Für Protokoll und Tests: wie viele Stellen brennen und wie oft gezündet wurde.
inline std::string fireText(const fuhgame::entity::Registry& registry) {
    Fires fires;
    registry.each<Fires>([&](fuhgame::entity::Entity, const Fires& value) { fires = value; });
    return fires.lit == 0 ? std::string() : "Feuer: " + std::to_string(fires.burning.size()) + " brennen, " + std::to_string(fires.lit) + " gezündet";
}

} // namespace towerdefense
