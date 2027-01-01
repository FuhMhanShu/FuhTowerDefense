// Wellen: Gegner laufen vom Zombie-Spawn zur Basis, jede Ankunft kostet Leben (enemies.hpp).
#pragma once

#include "abgang.hpp"
#include "daycycle.hpp"
#include "growth.hpp"
#include "enemies.hpp"
#include "npc_transition_profile.hpp"
#include "skillkinds.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/spawn.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace towerdefense {

// Bis zum Platz fester Weg, danach suchen sich die Zombies selbst die Lücke zur Basis (M3.2).
namespace horde {
constexpr const char* start = "zombie-spawn";
inline std::vector<std::string> route() { return {"waypoint-1", "waypoint-2", "base"}; }
} // namespace horde

struct Digging { double next = 0.0; int left = 0; }; ///< ein Totengräber: wann er wieder gräbt, wie viele er noch holt

/// Was eine Nacht gebracht hat. Nur für die Anzeige am Morgen, wird nicht gespeichert.
struct NightResult { int day = 0, defeated = 0, lives = 0; double gold = 0.0, ended = 0.0; };

struct Waves {
    double time = 0.0, begun = 0.0; // Sekunden im Level, Beginn der laufenden Welle
    int number = 0, arrived = 0, defeated = 0;
    float king = -1.f; // Leben des Anführers, negativ: nicht da
    const EnemyType* leader = &kingType; // wer es ist
    int kingPhase = 0, kingNumber = 0;
    int day = 0, left = 0; // Tag der laufenden Welle, noch nicht erschienene Gegner
    int extra = 0;         // zusätzliche Zombies für diese oder die nächste Nacht, von Quests (quests.hpp)
    double extraAt = 0.0;  // wann der nächste davon kommt
    int sieges = 0;        // Zombie-Katapulte im Feld
    int lives = placeLives, nights = 0; // Leben des Ortes, überstandene Nächte
    float tough = 1.f;     // so viel zäher sind die Untoten dieser Nacht
    float crown = 1.f;     // und der König noch einmal, im Finale
    float kingShare() const { return king / (tough * crown * leader->health); }
    int kingStep(float health) const { return leaderPhase(*leader, health / (tough * crown)); }
    bool fallen = false;   // keine Leben mehr: Der Ort ist verloren
    NightResult night, last; ///< die laufende Nacht (Stand zu Beginn: defeated, lives) und die letzte
    std::map<std::string, Digging> diggers; ///< nach dem Namen; nur in der Nacht, also nie gespeichert
    int alive() const { return left + extra + number - arrived - defeated; }
};

/// Gespeichert wird nur am Tag, also zwischen zwei Wellen.
inline Json writeKept(const Waves& waves) {
    Json out = jsonObject();
    out.obj["number"] = json(waves.number);
    out.obj["arrived"] = json(waves.arrived);
    out.obj["defeated"] = json(waves.defeated);
    out.obj["day"] = json(waves.day);
    out.obj["lives"] = json(waves.lives);
    out.obj["extra"] = json(waves.extra);
    out.obj["nights"] = json(waves.nights);
    return out;
}
inline void readKept(const Json& from, Waves& waves) {
    readNumber(from, "number", waves.number);
    readNumber(from, "arrived", waves.arrived);
    readNumber(from, "defeated", waves.defeated);
    readNumber(from, "day", waves.day);
    readNumber(from, "lives", waves.lives);
    readNumber(from, "extra", waves.extra);
    readNumber(from, "nights", waves.nights);
}

/// Die Untoten wachsen mit: je gehaltenem Ort, je Stufe Wilmas und von Nacht zu Nacht. Im Tutorial nicht.
inline float toughness(const fuhgame::entity::Registry& registry, int day) {
    if (onTutorial(registry)) return 1.f;
    if (sturmNights) return 1.f + sturmGradeTough + toughPerLevel * float(currentGrowth(registry).level() - 1) + sturmTough * float(day - 1);
    return 1.f + toughPerPlace * float(std::min(heldPlaces(registry), toughPlaces)) + toughPerLevel * float(currentGrowth(registry).level() - 1) +
           (currentLevel(registry).id == places.front().id ? toughFirst : toughPerNight) * float(day - 1);
}

inline fuhgame::runtime::SpawnRequest spawnOf(const EnemyType& type, int number, float tough, const std::string& side = {}) { // `side`: Side::from
    const std::string id = type.id;
    const std::string model = modelOf(type, number);
    fuhgame::runtime::SpawnRequest request{enemyName(type, number), id, side.empty() ? horde::start : side, side.empty() ? horde::route() : std::vector<std::string>{"base"}, type.health * tough, model, model + "-death",
                                           model + "-attack", type.arriveDistance, type.strength * (.5f + .5f * tough)}; // greift vor der Burgmauer an
#if TD_HAS_NPC_MOTION
    // Pilot: der einfache Zombie. Andere Kostüme und Gegner behalten ihre
    // bisherigen Clips, bis die passenden S6.3-Posen wieder verfügbar sind.
    if (model == "zombie") request.motion = npc_transitions::zombieProfile();
#endif
    request.leave = leaveOf(type, number);
    request.ranged.range = type.throwRange;
    request.ranged.damage = type.throwDamage;
    request.ranged.interval = type.throwInterval;
    request.ranged.projectile = "catapult-shot";
    request.ranged.impact = "stone-hit";
    if (&type == &siegeType) { // weit und hoch, auch auf Mauern; dazwischen fliegt ein Zombie hinüber
        request.ranged.walls = true;
        request.ranged.rounds = type.rounds;
        request.ranged.speed = 15.f;
        request.ranged.arc = .3f;
        request.ranged.muzzle = 3.2f;
        request.ranged.cargoEvery = type.cargoEvery;
        request.ranged.cargoPast = 6.f;
        request.ranged.cargo = "siege-zombie";
    }
    if (&type == &giantType) { // wirft Felsen auf Türme und Mauern, bis keiner mehr da liegt
        request.ranged.walls = true;
        request.ranged.rounds = type.rounds;
        request.ranged.speed = 17.f;
        request.ranged.arc = .22f;
        request.ranged.muzzle = 5.2f;
        request.ranged.projectile = "giant-rock";
        request.ranged.impact = "catapult-hit";
    }
    if (&type == &tubistType) { // der Ton fliegt gerade und trifft auch Mauern
        request.ranged.walls = true;
        request.ranged.speed = 13.f;
        request.ranged.arc = .06f;
        request.ranged.muzzle = 2.2f;
        request.ranged.projectile = "sound-shot";
        request.ranged.impact = "sound-hit";
    }
    request.aura = {type.auraRadius, type.auraSpeed, type.auraStrength, type.auraArmour};
    request.reportHurt = isLeader(type);
    request.burst = {type.burstRadius, type.burstDamage, type.burstRadius > 0.f ? &type == &torchType ? "fire-hit" : "plague-hit" : ""};
    request.space = isLeader(type) || &type == &siegeType || &type == &ramType ? 3.f : &type == &tankType || &type == &maestroType ? 1.8f : 1.f; // Schwarm: nebeneinander statt ineinander
    return request;
}

inline fuhgame::project::NativeSystem waveSystem() {
    using namespace fuhgame;
    return {{"tower-defense.waves", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Waves>(), entity::ComponentAccess::write<Clock>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                // Der Zustand liegt in der Registry, ein Neustart beginnt also leer.
                entity::Entity state{};
                bool found = false;
                registry.each<Waves>([&](entity::Entity entity, Waves&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Waves>(state, kept<Waves>(registry, "waves"));
                }
                Waves waves = *registry.get<Waves>(state);
                waves.time += step.seconds;

                std::vector<runtime::SpawnRequest> raised;
                std::vector<fuhgl::math::Vec3> dug;

                // Der Anführer: Leben für die Anzeige, Verstärkung und Wut.
                std::vector<entity::Entity> reports;
                float health = waves.king;
                registry.each<runtime::Hurt>([&](entity::Entity entity, runtime::Hurt& hurt) {
                    reports.push_back(entity);
                    if (isLeader(enemyByName(hurt.id))) health = std::min(health, hurt.health);
                });
                for (const auto entity : reports) registry.destroy(entity);
                if (health > 0.f && health < waves.king) {
                    const std::string king = enemyName(*waves.leader, waves.kingNumber);
                    for (int called = (waves.kingStep(health) - waves.kingPhase) * waves.leader->helpers; called > 0; --called) {
                        auto helper = spawnOf(*waves.leader->helper, ++waves.number, waves.tough);
                        helper.near = king; // geht seinen restlichen Weg mit
                        helper.route.clear();
                        registry.emplace<runtime::SpawnRequest>(registry.create(), std::move(helper));
                    }
                    if (waves.kingStep(health) == 2 && waves.kingPhase < 2)
                        registry.emplace<runtime::ChangeRequest>(registry.create(), runtime::ChangeRequest{king, waves.leader->ragePace, waves.leader->rageStrength});
                    waves.kingPhase = waves.kingStep(health);
                    waves.king = health;
                }

                // Vom Katapult herübergeworfen: Der Zombie steht auf und läuft von dort zur Basis.
                std::vector<std::pair<entity::Entity, fuhgl::math::Vec3>> landed;
                registry.each<runtime::Landed>([&](entity::Entity entity, runtime::Landed& load) { landed.emplace_back(entity, load.at); });
                for (const auto& [entity, at] : landed) {
                    registry.destroy(entity);
                    if (currentClock(registry).phase == Phase::Day) continue; // die Nacht ist schon gewonnen
                    auto flung = spawnOf(zombieType, ++waves.number, waves.tough);
                    flung.point = at;
                    flung.route = {"base"};
                    registry.emplace<runtime::SpawnRequest>(registry.create(), std::move(flung));
                }

                // Totengräber: Ringsum steigen Zombies aus der Erde, solange er steht und noch welche findet.
                if (!waves.diggers.empty() && currentClock(registry).phase != Phase::Day)
                    registry.each<runtime::Lookout>([&](entity::Entity, const runtime::Lookout& lookout) {
                        for (const auto& foe : lookout.seen) {
                            const auto found = waves.diggers.find(foe.id);
                            if (found == waves.diggers.end() || found->second.left <= 0) continue;
                            auto& digging = found->second;
                            if (digging.next == 0.0) digging.next = waves.time + .5 * double(diggerType.raiseSeconds);
                            if (waves.time < digging.next) continue;
                            digging.next = waves.time + double(diggerType.raiseSeconds);
                            for (int k = 0; k < diggerType.raiseCount && digging.left > 0; ++k, --digging.left) {
                                auto risen = spawnOf(k % 2 ? crawlerType : zombieType, ++waves.number, waves.tough);
                                risen.near = foe.id;
                                risen.route.clear();
                                raised.push_back(std::move(risen));
                            }
                            dug.push_back(foe.feet);
                        }
                    });
                for (auto& risen : raised) registry.emplace<runtime::SpawnRequest>(registry.create(), std::move(risen));
                for (const auto& at : dug) {
                    runtime::Blast earth;
                    earth.point = at;
                    earth.radius = .01f;
                    earth.damage = 0.f;
                    earth.impact = "erd-auf";
                    registry.emplace<runtime::Blast>(registry.create(), std::move(earth));
                }

                // Angekommene Gegner: entfernen und Leben abziehen.
                std::vector<std::pair<entity::Entity, std::string>> arrivals;
                registry.each<runtime::Arrived>([&](entity::Entity entity, runtime::Arrived& arrived) {
                    arrivals.emplace_back(entity, arrived.id);
                });
                for (const auto& [entity, name] : arrivals) {
                    registry.destroy(entity);
                    if (isLeader(enemyByName(name))) waves.king = -1.f;
                    const auto despawn = registry.create();
                    registry.emplace<runtime::DespawnRequest>(despawn, runtime::DespawnRequest{name});
                    if (currentClock(registry).phase != Phase::Day) waves.lives = std::max(0, waves.lives - enemyByName(name).lives);
                    waves.sieges -= &enemyByName(name) == &siegeType;
                    ++waves.arrived;
                }

                if (waves.lives == 0 && !waves.fallen) { // wie es weitergeht, sagt die Reisekarte (journeymap.hpp), im Tutorial die Regel "game-over"
                    waves.fallen = true;
                    waves.left = waves.extra = 0;
                    if (onTutorial(registry)) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{"game.fallen", 1.0});
                }

                // Besiegte Gegner: entfernen und Gold geben.
                std::vector<std::pair<entity::Entity, std::string>> defeated;
                std::vector<fuhgl::math::Vec3> ablaze;
                registry.each<runtime::Defeated>([&](entity::Entity entity, runtime::Defeated& event) {
                    if (event.id.rfind("wave-", 0) == 0) defeated.emplace_back(entity, event.id); // Wächter: lairs.hpp
                    if (event.id.rfind("wave-", 0) == 0 && &enemyByName(event.id) == &torchType) ablaze.push_back(event.at);
                });
                for (const auto& at : ablaze) { // seine Fackeln setzen Zombies und Öl in Brand
                    runtime::Blast fire;
                    fire.point = at;
                    fire.radius = torchType.burstRadius;
                    fire.damage = 0.f;
                    fire.flames.seconds = torchType.fireSeconds;
                    fire.flames.damage = 1.f;
                    registry.emplace<runtime::Blast>(registry.create(), std::move(fire));
                }
                const Growth growth = currentGrowth(registry);
                for (const auto& [entity, name] : defeated) {
                    waves.diggers.erase(name);
                    registry.destroy(entity);
                    if (isLeader(enemyByName(name))) waves.king = -1.f;
                    const auto despawn = registry.create();
                    registry.emplace<runtime::DespawnRequest>(despawn, runtime::DespawnRequest{name});
                    const bool hers = struckByHero(registry, name);
                    if (hers) giveExperience(registry, xpPerGold * float(enemyByName(name).gold));
                    std::uint32_t chance = std::uint32_t(waves.day * 7919 + waves.defeated * 104729 + 3) * 2654435761u; // geladen fällt dasselbe
                    roll(chance);
                    if (isLeader(enemyByName(name))) registry.emplace<GearFind>(registry.create(), GearFind{5, int(Epic)});
                    else if (hers && !onTutorial(registry) && roll(chance) < dropChance) registry.emplace<GearFind>(registry.create(), GearFind{std::min(waves.day, 4), int(Common)});
                    if (hers && growth.has(HarvestPower)) registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& value) { if (value.health > 0.f) value.health = std::min(currentStats(growth).health, value.health + gearPowerValues.harvest); });
                    const double lucky = hers && growth.has(DwarfPower) ? double(gearPowerValues.dwarfGold) : 0.0;
                    const auto reward = registry.create();
                    const double gold = lucky + std::round(enemyByName(name).gold * (growth.active[Haul] > 0.f ? 1.0 + double(abilityValues[Haul].share * growth.power(Haul)) : 1.0));
                    registry.emplace<runtime::VariableRequest>(reward, runtime::VariableRequest{"game.gold", gold});
                    waves.night.gold += gold;
                    if (const int points = enemyByName(name).points; points > 0)
                        registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{"game.skillpoints", double(points)});
                    waves.sieges -= &enemyByName(name) == &siegeType;
                    ++waves.defeated;
                }

                // Eine Welle je Tag, ab der Dämmerung.
                const Clock clock = currentClock(registry);
                if (clock.phase != Phase::Day && waves.day != clock.day) {
                    waves.day = clock.day;
                    waves.left = waveSize(clock.day);
                    waves.begun = waves.time;
                    waves.tough = toughness(registry, clock.day);
                    waves.night = {clock.day, waves.defeated, waves.lives};
                }
                // Alle Gegner weg: nächster Tag.
                if (!waves.fallen && clock.phase == Phase::Night && waves.day == clock.day && waves.left == 0 && waves.extra == 0 &&
                    waves.number == waves.arrived + waves.defeated) {
                    // Nach der letzten Nacht bleibt der Tag stehen; der Ort ist gehalten.
                    const int day = std::min(clock.day + 1, std::max(clock.day, lastDay()));
                    registry.each<Clock>([&](entity::Entity, Clock& value) {
                        value.day = day; // die gezählten Tastendrücke bleiben
                        value.phase = Phase::Day;
                        value.time = 0.0;
                        value.preview = -1;
                        value.hour = 7.f;
                    });
                    ++waves.nights;
                    waves.last = {waves.night.day, waves.defeated - waves.night.defeated, waves.night.lives - waves.lives, waves.night.gold, waves.time};
                    registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{"game.skillpoints", double(nightPoints)});
                }
                while (waves.left > 0) {
                    const int index = waveSize(waves.day) - waves.left;
                    if (waves.time - waves.begun < arrivalAt(waves.day, index)) break;
                    const EnemyType& type = enemyAt(waves.day, index);
                    ++waves.number;
                    --waves.left;
                    waves.sieges += &type == &siegeType;
                    if (&type == &diggerType) waves.diggers[enemyName(type, waves.number)] = {0.0, type.raiseMost};
                    auto enemy = spawnOf(type, waves.number, waves.tough, fromSide(waves.day, index, type) ? sideHere()->from : std::string());
                    if (isLeader(type)) {
                        waves.leader = &type;
                        waves.crown = finaleHere(registry) ? finalKingHealth : 1.f;
                        waves.king = type.health * waves.tough * waves.crown;
                        waves.kingPhase = 0;
                        waves.kingNumber = waves.number;
                        enemy.health = waves.king;
                        if (waves.crown > 1.f) enemy.leave = {}; // hier fliegt er nicht davon, hier fällt sein Helm
                    }
                    registry.emplace<runtime::SpawnRequest>(registry.create(), std::move(enemy));
                }
                // Was Quests dazugerufen haben, folgt der Horde einzeln.
                if (waves.extra > 0 && waves.left == 0 && !waves.fallen && clock.phase == Phase::Night && waves.day == clock.day && waves.time >= waves.extraAt) {
                    --waves.extra;
                    waves.extraAt = waves.time + .9;
                    registry.emplace<runtime::SpawnRequest>(registry.create(), spawnOf(waves.extra % 3 == 2 ? crawlerType : zombieType, ++waves.number, waves.tough));
                }
                *registry.get<Waves>(state) = waves;
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
inline std::string arrivedText(const fuhgame::entity::Registry& registry) {
    int arrived = 0, lives = 0;
    registry.each<Waves>([&](fuhgame::entity::Entity, const Waves& waves) { arrived = waves.arrived; lives = waves.lives; });
    return "durchgebrochen: " + std::to_string(arrived) + ", Leben " + std::to_string(lives);
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
inline std::string defeatedText(const fuhgame::entity::Registry& registry) {
    Waves waves;
    registry.each<Waves>([&](fuhgame::entity::Entity, const Waves& value) { waves = value; });
    const std::string king = waves.king < 0.f ? "" : (waves.leader == &kingType ? std::string("KÖNIG ") : leaderName(*waves.leader).str() + ' ') + std::to_string(int(std::ceil(100.f * waves.kingShare()))) + " %" +
                                                        (waves.kingPhase == 2 ? " (rasend)" : "") + ", ";
    return king + "Besiegt: " + std::to_string(waves.defeated);
}

} // namespace towerdefense
