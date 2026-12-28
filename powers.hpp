// Wut, Superkräfte und Boni im Spiel (Werte und Regeln: rage.hpp). Was der Schwarm gerade tut, sagt die Engine (runtime::Lookout);
// Pfeile und Walküren sind gewöhnliche Geschosse, die Feuerwalze setzt brennende Stellen, Boni sind runtime::Pickup.
#pragma once

#include "held.hpp"
#include "rage.hpp"
#include "texts.hpp"
#include "waves.hpp"

#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/game_sounds.hpp>
#include <fuhgame/runtime/pickup.hpp>

#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

/// Wer von der Walze schon erfasst ist und wo es frisch brennt.
struct RollerTrack { std::set<std::string> done; std::vector<std::pair<fuhgl::math::Vec3, float>> fires; };

/// Vor dem Wellen-System, das die Besiegten wegräumt, und nach dem Helden.
inline fuhgame::project::NativeSystem powerSystem() {
    using namespace fuhgame;
    using fuhgl::math::Vec3;
    return {{"tower-defense.powers", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Rage>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Rage>([&](entity::Entity entity, Rage&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Rage>(state, kept<Rage>(registry, "rage"));
                    registry.emplace<RollerTrack>(state, RollerTrack{});
                    runtime::Lookout lookout;
                    lookout.at = "base";
                    registry.emplace<runtime::Lookout>(state, std::move(lookout));
                    return;
                }
                Rage rage = *registry.get<Rage>(state);
                RollerTrack track = *registry.get<RollerTrack>(state);
                const auto lookout = *registry.get<runtime::Lookout>(state);
                const Clock clock = currentClock(registry);
                const float seconds = float(step.seconds);
                float tough = 1.f;
                registry.each<Waves>([&](entity::Entity, const Waves& waves) { tough = waves.tough; });
                rage.on = !onTutorial(registry); // dort lernt man erst das Bauen
                const Vec3 base = lookout.point.value_or(Vec3{});
                std::vector<runtime::Lookout::Seen> foes; // Wächter an den Gräbern lässt sie in Ruhe
                for (const auto& foe : lookout.seen) if (foe.id.rfind("wave-", 0) == 0) foes.push_back(foe);
                const auto away = [&](Vec3 at) { return std::hypot(at.x - base.x, at.z - base.z); };
                const auto sound = [&](std::string name) { registry.emplace<runtime::PlaySound>(registry.create(), runtime::PlaySound{std::move(name), {}, {}}); };
                const auto blast = [&](Vec3 at, float radius, float damage, const char* impact) -> runtime::Blast {
                    runtime::Blast blow;
                    blow.point = at;
                    blow.radius = radius;
                    blow.damage = damage;
                    blow.impact = impact;
                    return blow;
                };
                const auto send = [&](runtime::Blast blow) { registry.emplace<runtime::Blast>(registry.create(), std::move(blow)); };

                // Besiegte füllen die Wut; hin und wieder bleibt ein Bonus liegen.
                std::vector<Vec3> fallen;
                registry.each<runtime::Defeated>([&](entity::Entity, const runtime::Defeated& event) { if (event.id.rfind("wave-", 0) == 0) fallen.push_back(event.at); });
                rage.rest(seconds);
                const float wrath = currentStats(currentGrowth(registry)).rage; // Ausrüstung: mehr Wut je Besiegtem
                if (rage.on)
                    for (const Vec3 at : fallen) {
                        rage.defeat(wrath);
                        ++rage.since;
                        if (rage.since < bonusEvery / 2 || (rage.since < 2 * bonusEvery && roll(rage.seed) > 1.5f / float(bonusEvery))) continue;
                        rage.since = 0;
                        const int kind = std::min(int(roll(rage.seed) * float(bonusCount)), int(bonusCount) - 1);
                        runtime::Pickup pickup;
                        pickup.id = pickup.model = bonusKinds[std::size_t(kind)].id;
                        pickup.point = at;
                        pickup.reach = 1.8f;
                        pickup.seconds = bonusSeconds;
                        pickup.height = 1.1f;
                        pickup.effect = kind == GoldBag ? "hero-gold" : "bonus-glanz";
                        registry.emplace<runtime::Pickup>(registry.create(), std::move(pickup));
                        ++rage.dropped;
                        rage.message = tr("bonus.dropped", {{"bonus", bonusKinds[std::size_t(kind)].name}});
                        sound("bonus.drops");
                    }
                if (rage.full() && !rage.ready) sound("rage.full");
                rage.ready = rage.full();

                // Knopf der Anzeige: Wilma holt den Bonus, der am längsten liegt.
                if (clock.pushed("fetch")) {
                    const runtime::Pickup* oldest = nullptr;
                    registry.each<runtime::Pickup>([&](entity::Entity, runtime::Pickup& pickup) { if (!oldest || pickup.age > oldest->age) oldest = &pickup; });
                    if (oldest) {
                        const Vec3 at = oldest->point;
                        registry.each<HeroOrders>([&](entity::Entity entity, HeroOrders& orders) {
                            auto* hero = registry.get<runtime::Hero>(entity);
                            if (!hero || hero->health <= 0.f) return;
                            orders.chests.clear();
                            orders.door.clear();
                            orders.message.clear();
                            runtime::sendTo(*hero, at);
                        });
                    }
                }
                std::vector<entity::Entity> done;
                std::vector<runtime::Taken> taken;
                registry.each<runtime::Taken>([&](entity::Entity entity, const runtime::Taken& event) { done.push_back(entity); taken.push_back(event); });
                for (const auto entity : done) registry.destroy(entity);
                rage.doubled = std::max(0.f, rage.doubled - seconds);
                rage.frost = std::max(0.f, rage.frost - seconds);
                for (const auto& event : taken) {
                    ++rage.taken;
                    sound("bonus.taken");
                    if (event.id == bonusKinds[DoubleDamage].id) {
                        rage.doubled = doubleSeconds;
                        rage.message = tr("bonus.double.got");
                    } else if (event.id == bonusKinds[FrostForAll].id) {
                        rage.frost = frostSeconds;
                        rage.message = tr("bonus.frost.got");
                        auto cold = blast(event.at, 1000.f, 0.f, "frost-wave");
                        cold.slow = frostSlow;
                        cold.slowSeconds = frostSeconds;
                        send(std::move(cold));
                        for (std::size_t i = 0; i < foes.size() && i < 60; i += 1 + foes.size() / 8) send(blast(foes[i].feet, .1f, 0.f, "frost-hit"));
                    } else {
                        rage.message = tr("bonus.gold.got", {{"gold", bonusGold}});
                        registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{"game.gold", double(bonusGold)});
                    }
                }

                // Superkraft wählen und auslösen.
                int wanted = clock.pushed("power") ? rage.chosen : -1;
                for (int i = 0; i < powerCount; ++i) if (clock.pushed(std::string("power-") + powerKinds[std::size_t(i)].id)) wanted = i;
                if (wanted >= 0 && rage.on && rage.power < 0) {
                    if (!rage.full()) rage.message = tr("rage.not-yet");
                    else if (foes.empty()) rage.message = tr("hero.no-undead");
                    else {
                        const auto& values = powerValues[std::size_t(wanted)];
                        rage.value = 0.f;
                        rage.ready = false;
                        rage.power = rage.chosen = wanted;
                        rage.left = values.seconds;
                        rage.beat = 0.f;
                        ++rage.powers;
                        rage.message = std::string(powerKinds[std::size_t(wanted)].name) + "!";
                        sound(std::string("power.") + powerKinds[std::size_t(wanted)].id);
                        track = {};
                        float near = 1e9f;
                        rage.far = 0.f;
                        for (const auto& foe : foes) near = std::min(near, away(foe.feet)), rage.far = std::max(rage.far, away(foe.feet));
                        rage.front = std::max(0.f, near - 3.f);
                        if (wanted == ValkyrieStorm)
                            registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& hero) {
                                if (!hero.placed) return;
                                if (hero.health <= 0.f) hero.time = 0.f; // sie helfen ihr auf
                                hero.health = std::min(currentHealth(currentGrowth(registry)), std::max(0.f, hero.health) + values.heal * currentHealth(currentGrowth(registry)));
                                send(blast(hero.feet, .1f, 0.f, "hero-circle"));
                            });
                    }
                }
                const auto dive = [&](Vec3 to, Vec3 from, float time, const char* model, const char* impact, const PowerValues& values) {
                    runtime::Projectile flying;
                    flying.by.projectile = model;
                    flying.by.impact = impact;
                    flying.by.damage = values.damage * tough;
                    flying.by.splash = values.radius;
                    flying.by.push = values.push;
                    flying.from = from;
                    flying.to = to;
                    flying.duration = time;
                    registry.emplace<runtime::Projectile>(registry.create(), std::move(flying));
                };
                if (rage.power >= 0) {
                    const auto& values = powerValues[std::size_t(rage.power)];
                    rage.left -= seconds;
                    rage.beat -= seconds;
                    if (rage.power == ArrowHail) {
                        for (; rage.beat <= 0.f && !foes.empty(); rage.beat += values.beat) {
                            const auto& foe = foes[std::min(foes.size() - 1, std::size_t(roll(rage.seed) * float(foes.size())))];
                            const float a = 6.2831853f * roll(rage.seed), off = 1.4f * roll(rage.seed);
                            const Vec3 at = foe.feet + Vec3{off * std::cos(a), 0.f, off * std::sin(a)};
                            dive(at, at + Vec3{-6.f, 24.f, 5.f}, .55f, "hail-arrow", "hail-hit", values);
                            for (int more = 0; more < 3; ++more) { // drei gehen daneben, erst dann ist es ein Hagel
                                const float b = 6.2831853f * roll(rage.seed), wide = 1.f + 4.f * roll(rage.seed);
                                PowerValues harmless;
                                harmless.damage = 0.f;
                                harmless.radius = .01f;
                                const Vec3 beside = foe.feet + Vec3{wide * std::cos(b), 0.f, wide * std::sin(b)};
                                dive(beside, beside + Vec3{-6.f, 24.f, 5.f}, .45f + .2f * roll(rage.seed), "hail-arrow", "hail-hit", harmless);
                            }
                        }
                    } else if (rage.power == ValkyrieStorm) {
                        for (; rage.beat <= 0.f && !foes.empty(); rage.beat += values.beat) { // die Zähesten zuerst, jede stürzt sich auf jemand anderen
                            const runtime::Lookout::Seen* goal = nullptr;
                            for (const auto& foe : foes) if (!track.done.count(foe.id) && (!goal || foe.health > goal->health)) goal = &foe;
                            if (!goal) { track.done.clear(); continue; }
                            track.done.insert(goal->id);
                            const float a = 6.2831853f * roll(rage.seed);
                            dive(goal->feet + Vec3{0.f, .6f, 0.f}, goal->feet + Vec3{24.f * std::cos(a), 13.f, 24.f * std::sin(a)}, 1.f, "valkyrie", "valkyrie-hit", values);
                        }
                    } else {
                        rage.front += values.speed * seconds;
                        for (auto fire = track.fires.begin(); fire != track.fires.end();) fire = (fire->second -= seconds) <= 0.f ? track.fires.erase(fire) : fire + 1;
                        for (const auto& foe : foes) {
                            if (away(foe.feet) > rage.front || !track.done.insert(foe.id).second) continue;
                            auto blow = blast(foe.feet, values.radius, values.damage * tough, "roller-hit");
                            blow.push = values.push;
                            blow.flames = {burnSeconds, burnDamage * tough, burnSpread, 1, "flames"};
                            const bool close = std::any_of(track.fires.begin(), track.fires.end(), [&](const auto& fire) { return std::hypot(fire.first.x - foe.feet.x, fire.first.z - foe.feet.z) < 2.6f; });
                            if (close) blow.impact = "flames"; // dicht daneben brennt es schon
                            else if (track.fires.size() < 12) {
                                runtime::Fire fire;
                                fire.point = foe.feet;
                                fire.radius = values.radius;
                                fire.seconds = 2.2f;
                                fire.flames = blow.flames;
                                fire.model = "roller-fire";
                                registry.emplace<runtime::Fire>(registry.create(), std::move(fire));
                                track.fires.emplace_back(foe.feet, 2.2f);
                            }
                            send(std::move(blow));
                        }
                    }
                    if (rage.left <= 0.f || foes.empty() || (rage.power == FireRoller && rage.front > rage.far + 6.f)) rage.power = -1;
                }
                *registry.get<Rage>(state) = std::move(rage);
                *registry.get<RollerTrack>(state) = std::move(track);
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Für Protokoll und Tests.
inline std::string rageText(const fuhgame::entity::Registry& registry) {
    const Rage rage = currentRage(registry);
    if (!rage.on || (rage.value <= 0.f && rage.powers + rage.dropped == 0)) return {};
    return "Wut " + std::to_string(int(rage.value)) + "/" + std::to_string(int(rageNeed)) + ", Serie " + std::to_string(rage.series) + " (beste " + std::to_string(rage.best) + "), Superkräfte " +
           std::to_string(rage.powers) + (rage.power >= 0 ? " (" + powerKinds[std::size_t(rage.power)].name.str() + ")" : "") + ", Boni " + std::to_string(rage.taken) + "/" + std::to_string(rage.dropped);
}

} // namespace towerdefense
