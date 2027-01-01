// M4: Physik-Fallen. Am Tag bauen, jederzeit mit einem Klick auslösen: Der Stein rollt über die echte
// Kollision durch die Straße, Fässer zünden sich gegenseitig, der Balken
// fegt im Kreis. Stein und Fass wirken einmal, der Balken eine ganze Nacht lang mit Pausen zum Aufziehen.
#pragma once

#include "daycycle.hpp"
#include "texts.hpp"
#include "trapkinds.hpp"
#include "works.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/module_bodies.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <cmath>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

struct Traps {
    std::set<std::string> armed;
    std::map<std::string, float> fuses; // gezündete Fässer, Sekunden bis zum Knall
    std::map<std::string, float> winding; // ausgelöste Balken, Sekunden bis zur nächsten Runde
    std::set<std::string> worn;           // Balken, die schon geschlagen haben: am Morgen verbraucht
    std::string selected, pending, message;
    int fired = 0;
};

inline Json writeKept(const Traps& traps) {
    Json out = jsonObject();
    out.obj["armed"] = json(traps.armed);
    out.obj["worn"] = json(traps.worn);
    return out;
}
inline void readKept(const Json& from, Traps& traps) {
    readNames(from, "armed", traps.armed);
    readNames(from, "worn", traps.worn);
}

inline std::string trapName(const std::string& id) { return trapKind(id)->name.str() + " " + id.substr(id.find('-') + 1); }

inline fuhgame::runtime::SpendRequest trapPayment(const std::string& id, const Materials& cost) {
    return {id, "game.wood", double(cost.wood), {{"game.stone", double(cost.stone)}, {"game.iron", double(cost.iron)}}};
}

inline fuhgame::project::NativeSystem trapSystem() {
    using namespace fuhgame;
    // Vor dem Bauplatz-System: Das entfernt Klicks und Zahlungen, hier werden sie nur gelesen.
    return {{"tower-defense.traps", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Traps>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Traps>([&](entity::Entity entity, Traps&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Traps>(state, kept<Traps>(registry, "traps"));
                    for (const auto& id : trapIds()) {
                        const auto target = registry.create();
                        registry.emplace<runtime::PickTarget>(target, runtime::PickTarget{id, 1.8f, false});
                        registry.emplace<runtime::Prop>(target, runtime::Prop{id, std::string(trapKind(id)->id) + "-site"});
                    }
                }
                Traps traps = *registry.get<Traps>(state);
                const bool day = currentClock(registry).phase == Phase::Day;
                std::vector<std::string> clicks, release;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked.id); });
                registry.each<runtime::Spent>([&](entity::Entity, runtime::Spent& spent) {
                    if (!trapKind(spent.id)) return;
                    traps.pending.clear();
                    if (spent.paid) traps.armed.insert(spent.id);
                    traps.message = spent.paid ? std::string("scharf, nachts anklicken löst aus") : tr("build.no-goods"); // Protokoll
                });
                if (!traps.selected.empty() && currentClock(registry).pushed("trap")) clicks.push_back(traps.selected); // Karte der Anzeige
                for (const auto& id : clicks) {
                    const auto* kind = trapKind(id);
                    const bool again = kind && id == traps.selected;
                    traps.selected = kind ? id : std::string();
                    traps.message.clear();
                    if (!kind) continue;
                    if (traps.fuses.count(id)) continue;
                    if (underWork(registry, id)) { traps.message = tr("build.busy"); continue; }
                    if (traps.winding.count(id)) continue; // wird noch aufgezogen, steht in der Anzeige
                    if (traps.armed.count(id)) { // nachts sofort, am Tag erst beim zweiten Klick
                        if (!day || again) release.push_back(id);
                        else traps.message = "scharf, nochmal klicken löst aus"; // Protokoll
                    } else if (!day) traps.message = tr("build.only-day");
                    else if (int(traps.armed.size()) >= mostTraps()) traps.message = tr("place.most-traps");
                    else if (!again) traps.message = "nochmal klicken: bauen (" + costText(trapPrice(*kind, int(traps.armed.size()))) + ")"; // Protokoll
                    else if (traps.pending.empty()) {
                        traps.pending = id;
                        registry.emplace<runtime::SpendRequest>(registry.create(), trapPayment(id, trapPrice(*kind, int(traps.armed.size()))));
                    }
                }
                // Fässer, die ein Stein oder eine andere Explosion erreicht hat.
                std::vector<entity::Entity> spent;
                registry.each<runtime::Sensor>([&](entity::Entity entity, runtime::Sensor& sensor) {
                    if (!sensor.fire && !traps.armed.count(sensor.at)) { spent.push_back(entity); return; } // die anderen gehören fire.hpp
                    if (!traps.armed.count(sensor.at)) return;
                    if (sensor.hit && !underWork(registry, sensor.at)) traps.fuses.emplace(sensor.at, fuseSeconds);
                });
                for (const auto& id : release) {
                    traps.message = "ausgelöst"; // Protokoll
                    if (std::string(trapKind(id)->id) == "barrel") { traps.fuses[id] = 0.f; continue; }
                    const auto& kind = *trapKind(id);
                    if (std::string(kind.id) == "beam") {
                        runtime::Swing beam;
                        beam.at = id;
                        beam.offset = {0.f, beamHub, 0.f};
                        beam.length = kind.radius;
                        beam.speed = beamSpeed;
                        beam.turns = beamTurns;
                        beam.brake = beamBrake;
                        beam.push = kind.push;
                        beam.damage = kind.damage;
                        beam.model = "beam-log";
                        beam.impact = "archer-hit";
                        registry.emplace<runtime::Swing>(registry.create(), std::move(beam));
                        traps.winding[id] = beamReload;
                        traps.worn.insert(id);
                        ++traps.fired;
                        continue; // bleibt scharf
                    }
                    runtime::Body stone;
                    stone.at = id;
                    stone.offset = {0.f, kind.radius + .55f, 0.f}; // liegt oben auf der Rampe
                    stone.velocity = {0.f, 0.f, -boulderSpeed};
                    stone.settings.shape = physics::BodyShape::Ball;
                    stone.settings.halfExtents = {kind.radius, kind.radius, kind.radius};
                    stone.settings.mass = 900.f;
                    stone.settings.bounce = .25f;
                    stone.settings.friction = 1.f;
                    stone.damage = kind.damage;
                    stone.push = kind.push;
                    stone.model = "boulder-stone";
                    stone.impact = "catapult-hit";
                    registry.emplace<runtime::Body>(registry.create(), std::move(stone));
                    traps.armed.erase(id);
                    ++traps.fired;
                }
                for (auto fuse = traps.fuses.begin(); fuse != traps.fuses.end();) {
                    fuse->second -= float(step.seconds);
                    if (fuse->second > 0.f) { ++fuse; continue; }
                    const auto& kind = *trapKind(fuse->first);
                    registry.emplace<runtime::Blast>(registry.create(), runtime::Blast{fuse->first, kind.radius, kind.damage, "barrel-blast", {}, kind.push, {burnSeconds, burnDamage, burnSpread, burnChain, "flames"}});
                    traps.armed.erase(fuse->first);
                    ++traps.fired;
                    fuse = traps.fuses.erase(fuse);
                }
                registry.each<runtime::Body>([&](entity::Entity entity, runtime::Body& body) { if (body.done) spent.push_back(entity); });
                std::set<std::string> turning; // Pfosten ohne Balken zeigen, solange er kreist
                registry.each<runtime::Swing>([&](entity::Entity entity, runtime::Swing& swing) {
                    if (swing.done) spent.push_back(entity);
                    else turning.insert(swing.at);
                });
                for (auto beam = traps.winding.begin(); beam != traps.winding.end();) {
                    beam->second -= float(step.seconds);
                    beam = beam->second <= 0.f ? traps.winding.erase(beam) : std::next(beam);
                }
                for (auto id = traps.worn.begin(); day && id != traps.worn.end();) {
                    if (turning.count(*id)) { ++id; continue; } // erst ausschwingen lassen
                    if (*id == traps.selected) traps.message.clear();
                    traps.winding.erase(*id);
                    traps.armed.erase(*id);
                    id = traps.worn.erase(id);
                }
                for (const auto entity : spent) registry.destroy(entity);
                std::set<std::string> watched;
                registry.each<runtime::Sensor>([&](entity::Entity, runtime::Sensor& sensor) { if (!sensor.fire) watched.insert(sensor.at); });
                for (const auto& id : traps.armed)
                    if (std::string(trapKind(id)->id) == "barrel" && !watched.count(id))
                        registry.emplace<runtime::Sensor>(registry.create(), runtime::Sensor{id, .6f});
                registry.each<runtime::Prop>([&](entity::Entity, runtime::Prop& prop) {
                    if (const auto* kind = trapKind(prop.at)) prop.model = std::string(kind->id) + (turning.count(prop.at) ? "-post" : traps.armed.count(prop.at) && !underWork(registry, prop.at) ? "-armed" : "-site");
                });
                *registry.get<Traps>(state) = std::move(traps);
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Leer, solange keine Falle gewählt ist.
inline std::string trapText(const fuhgame::entity::Registry& registry) {
    Traps traps;
    registry.each<Traps>([&](fuhgame::entity::Entity, const Traps& value) { traps = value; });
    if (traps.selected.empty()) return {};
    if (const auto beam = traps.winding.find(traps.selected); beam != traps.winding.end())
        traps.message = "wird aufgezogen, noch " + std::to_string(int(std::ceil(beam->second))) + " s";
    return trapName(traps.selected) + ": " + (traps.message.empty() ? "leer" : traps.message) + ", Fallen scharf: " + std::to_string(traps.armed.size());
}

} // namespace towerdefense
