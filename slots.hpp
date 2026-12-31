// M1.3/M1.6/M4: Strategiekamera, Bauplätze wählen, Türme bauen und ausbauen.
#pragma once

#include "rage.hpp"
#include "daycycle.hpp"
#include "plans.hpp"
#include "skills.hpp"
#include "texts.hpp"
#include "tower.hpp"
#include "towers.hpp"
#include "trapkinds.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace towerdefense {

struct Tower { int type = 0, level = 0; float health = 0.f; float before = 0.f; /* siehe ManaUser */ int path = -1; /* Richtung ab Stufe 4 */ };

struct BuildSelection {
    std::string slot;                   // leer: nichts gewählt
    std::map<std::string, Tower> built; // Bauplätze mit Turm
    int type = 0;                       // Turmart für den nächsten Bau, B schaltet weiter
    int orders = 0;                     // schon ausgeführte Tastendrücke auf B
    Skills skills{};                    // womit die Türme gerade rechnen
    float mana = manaMax;               // gemeinsam für alle Magie-Türme
    std::string pending;                // Bauplatz, für den bezahlt wird
    Tower ordered;                      // was dafür entsteht
    std::string message;
    std::string attacked;               // zuletzt beworfener Turm, bis zum Morgen
    float attackedHealth = 0.f;         // Anteil 0..1, 0 = zerstört
};

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Was der nächste Klick auf den Platz täte.
inline std::string towerOffer(const BuildSelection& selection, const std::string& slot) {
    const auto price = [](int gold) { return " (" + std::to_string(gold) + " Gold)"; };
    const auto found = selection.built.find(slot);
    if (found == selection.built.end()) {
        const auto& type = towerTypes[std::size_t(selection.type)];
        return "Nochmal klicken: " + type.name.str() + price(towerPrice(selection.type, int(selection.built.size()))) + ", B: andere Art";
    }
    const auto& type = towerTypes[std::size_t(found->second.type)];
    const int level = found->second.level;
    if (level + 1 >= topLevel(found->second.type)) return type.name.str() + " fertig ausgebaut";
    if (level + 1 == towerLevels) return type.name.str() + levelText(level) + ", wähle eine Richtung";
    return type.name.str() + levelText(level) + ", nochmal klicken: Stufe " + std::to_string(level + 2) + price(levelOf(found->second.type, level + 1, found->second.path).cost);
}

/// Wo die Schützen auf der Plattform stehen.
inline std::vector<fuhgl::math::Vec3> crewPlaces(int crew) {
    std::vector<fuhgl::math::Vec3> places;
    const float r = crew == 2 ? .75f : crew == 3 ? .9f : 1.1f;
    for (int i = 0; crew > 1 && i < crew; ++i) {
        const float a = 6.2831853f * float(i) / float(crew) + .4f;
        places.push_back({r * std::cos(a), 0.f, r * std::sin(a)});
    }
    return places;
}

/// Werte des Turms für die Engine; beim Ausbau bleibt die Wartezeit bis zum nächsten Schuss.
inline fuhgame::runtime::Attacker attackerOf(const std::string& slot, const Tower& tower, float cooldown, const Skills& skills) {
    const auto& type = towerTypes[std::size_t(tower.type)];
    const auto level = withSkills(tower.type, levelOf(tower.type, tower.level, tower.path), skills);
    fuhgame::runtime::Attacker attacker;
    attacker.at = slot;
    attacker.range = level.range;
    attacker.damage = level.damage;
    attacker.interval = level.interval;
    attacker.cooldown = cooldown;
    attacker.model = tower.level == 0 ? "tower" : "tower-" + std::to_string(tower.level + 1);
    attacker.turret = type.id;
    attacker.turretHeight = tower::platform;
    attacker.minRange = type.minRange;
    attacker.speed = type.speed;
    attacker.arc = type.arc;
    attacker.muzzle = type.muzzle;
    attacker.splash = level.splash;
    attacker.push = type.push;
    attacker.slow = level.slow;
    attacker.slowSeconds = level.slowSeconds;
    attacker.strongest = tower.type == magicTower;
    attacker.projectile = std::string(type.id) + "-shot";
    attacker.impact = std::string(type.id) + "-hit";
    attacker.crew = crewPlaces(level.crew);
    attacker.pierce = level.pierce;
    if (level.pierce > 0) attacker.turret = "sniper", attacker.projectile = "sniper-shot", attacker.speed = 1.5f * type.speed, attacker.pierceReach = 9.f;
    if (level.pieces > 0) attacker.pieces = level.pieces, attacker.pieceReach = .9f * level.splash, attacker.pieceSplash = 1.6f, attacker.pieceShare = .5f, attacker.piece = "hail-piece", attacker.pieceImpact = "stone-hit";
    if (level.fireSeconds > 0.f) {
        attacker.turret = "catapult-fire", attacker.projectile = "fire-shot", attacker.impact = "fire-hit";
        attacker.flames = {burnSeconds, burnDamage, burnSpread, burnChain, "flames"};
        attacker.fireSeconds = level.fireSeconds;
        attacker.fireModel = "oil-fire";
    }
    if (tower.type == 2 && tower.path == 0 && tower.level >= towerLevels) attacker.turret = "frost-freeze", attacker.projectile = "frost-freeze-shot", attacker.impact = "frost-freeze-hit";
    if (tower.type == 2 && tower.path == 1 && tower.level >= towerLevels) attacker.turret = "frost-shatter", attacker.projectile = "frost-shatter-shot", attacker.impact = "frost-shatter-hit";
    if (tower.type == magicTower && tower.path == 0 && tower.level >= towerLevels) attacker.turret = "magic-chain", attacker.projectile = "magic-chain-shot", attacker.impact = "magic-chain-hit";
    if (tower.type == magicTower && tower.path == 1 && tower.level >= towerLevels) attacker.turret = "magic-hex", attacker.projectile = "magic-hex-shot", attacker.impact = "magic-hex-hit";
    return attacker;
}

inline Json writeKept(const BuildSelection& selection) {
    Json out = jsonObject();
    out.obj["mana"] = json(selection.mana);
    out.obj["type"] = json(selection.type);
    Json built = jsonObject();
    for (const auto& [slot, tower] : selection.built) {
        Json one = jsonObject();
        one.obj["type"] = json(tower.type);
        one.obj["level"] = json(tower.level);
        if (tower.path >= 0) one.obj["path"] = json(tower.path);
        built.obj[slot] = std::move(one);
    }
    out.obj["built"] = std::move(built);
    return out;
}
inline void readKept(const Json& from, BuildSelection& selection) {
    readNumber(from, "mana", selection.mana);
    readNumber(from, "type", selection.type);
    selection.type = std::clamp(selection.type, 0, int(towerTypes.size()) - 1);
    if (!from.contains("built") || !from.at("built").isObject()) return;
    for (const auto& [slot, json] : from.at("built").obj) {
        Tower tower;
        readNumber(json, "type", tower.type);
        readNumber(json, "level", tower.level);
        tower.type = std::clamp(tower.type, 0, int(towerTypes.size()) - 1);
        readNumber(json, "path", tower.path);
        tower.path = std::clamp(tower.path, -1, 1);
        tower.level = std::clamp(tower.level, 0, tower.path < 0 ? towerLevels - 1 : topLevel(tower.type) - 1);
        tower.health = towerHealth[std::size_t(tower.level)]; // am Tag sind alle heil
        selection.built[slot] = tower;
    }
}

/// Stellt den Turm in die Welt: schießt, und Zombies gehen herum, Werfer zielen darauf.
inline void raiseTower(fuhgame::entity::Registry& registry, const std::string& slot, const Tower& tower, const Skills& skills) {
    using namespace fuhgame;
    const auto entity = registry.create();
    registry.emplace<runtime::Attacker>(entity, attackerOf(slot, tower, 0.f, skills));
    runtime::Obstacle obstacle{slot, 1.4f, 1.4f, towerHealth[std::size_t(tower.level)]};
    obstacle.target = true;
    obstacle.top = 7.f; // Schaden steht über der Plattform
    registry.emplace<runtime::Obstacle>(entity, std::move(obstacle));
}

inline fuhgame::project::NativeSystem slotSystem() {
    using namespace fuhgame;
    return {{"tower-defense.slots", entity::Phase::Fixed, 1, {entity::ComponentAccess::write<BuildSelection>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<BuildSelection>([&](entity::Entity entity, BuildSelection&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<BuildSelection>(state, kept<BuildSelection>(registry, "towers"));
                    const auto standing = registry.get<BuildSelection>(state)->built;
                    for (const auto& [slot, tower] : standing) raiseTower(registry, slot, tower, {});
                    registry.emplace<runtime::StrategyView>(state, onTutorial(registry) ? runtime::StrategyView{"kamera", 62.f, 17.f, 0.f, 60.f} : runtime::StrategyView{"kamera", 90.f, 18.f, 0.f, 60.f});
                    for (int i = 1; i <= towerSlots; ++i) {
                        const std::string slot = "tower-slot-" + std::to_string(i);
                        const auto target = registry.create();
                        registry.emplace<runtime::PickTarget>(target, runtime::PickTarget{slot, 3.f});
                    }
                }
                BuildSelection selection = *registry.get<BuildSelection>(state);
                std::vector<entity::Entity> done; // keine Strukturänderung während each()
                std::vector<std::string> clicks, paid, refused;
                registry.each<runtime::Picked>([&](entity::Entity entity, runtime::Picked& picked) {
                    clicks.push_back(picked.id.rfind("tower-slot-", 0) == 0 ? picked.id : std::string());
                    done.push_back(entity);
                });
                registry.each<runtime::Spent>([&](entity::Entity entity, runtime::Spent& spent) {
                    if (spent.id.rfind("tower-slot-", 0) == 0) (spent.paid ? paid : refused).push_back(spent.id);
                    done.push_back(entity);
                });
                for (const auto entity : done) registry.destroy(entity);

                // Würfe der Zombies: Stand der Türme, zerstörte verschwinden samt Ausbau.
                const bool day = currentClock(registry).phase == Phase::Day;
                if (day) selection.attacked.clear();
                registry.each<runtime::Obstacle>([&](entity::Entity, runtime::Obstacle& obstacle) {
                    const auto built = selection.built.find(obstacle.at);
                    if (built == selection.built.end()) return;
                    const float full = towerHealth[std::size_t(built->second.level)];
                    if (day) obstacle.health = full;
                    else if (obstacle.health < full && (selection.attacked != obstacle.at ? obstacle.health < built->second.health : true)) {
                        selection.attacked = obstacle.at;
                        selection.attackedHealth = obstacle.health / full;
                    }
                    built->second.health = obstacle.health;
                });
                std::vector<entity::Entity> ruins;
                registry.each<runtime::Broken>([&](entity::Entity entity, runtime::Broken& broken) {
                    if (broken.at.rfind("tower-slot-", 0) != 0) return;
                    ruins.push_back(entity);
                    registry.each<runtime::Attacker>([&](entity::Entity tower, runtime::Attacker& attacker) {
                        if (attacker.at == broken.at) ruins.push_back(tower);
                    });
                    selection.built.erase(broken.at);
                    selection.message.clear();
                    selection.attacked = broken.at;
                    selection.attackedHealth = 0.f;
                });
                for (const auto entity : ruins) registry.destroy(entity);

                // Magie: Schüsse der letzten Runde bezahlen und Türme ohne Mana warten lassen.
                std::vector<ManaUser> users;
                std::vector<std::pair<runtime::Attacker*, Tower*>> mages;
                registry.each<runtime::Attacker>([&](entity::Entity, runtime::Attacker& attacker) {
                    const auto built = selection.built.find(attacker.at);
                    if (built == selection.built.end() || built->second.type != magicTower) return;
                    const auto& level = levelOf(magicTower, built->second.level, built->second.path);
                    users.push_back({attacker.cooldown, built->second.before, withSkills(magicTower, level, selection.skills).mana});
                    mages.emplace_back(&attacker, &built->second);
                });
                stepMana(selection.mana, users, float(step.seconds));
                for (std::size_t i = 0; i < users.size(); ++i) mages[i].first->cooldown = users[i].cooldown, mages[i].second->before = users[i].before;

                // Neuer Skill: gilt sofort für alle Türme.
                if (const auto skills = currentSkills(registry); skills != selection.skills) {
                    selection.skills = skills;
                    registry.each<runtime::Attacker>([&](entity::Entity, runtime::Attacker& attacker) {
                        const auto built = selection.built.find(attacker.at);
                        if (built != selection.built.end()) attacker = attackerOf(attacker.at, built->second, attacker.cooldown, skills);
                    });
                }

                // Bonus „Doppelter Schaden“ (powers.hpp)
                const float boost = currentRage(registry).boost();
                float rain = 0.f;
                registry.each<runtime::Daylight>([&](entity::Entity, runtime::Daylight& sky) { rain = sky.rain; });
                registry.each<runtime::Attacker>([&](entity::Entity, runtime::Attacker& attacker) {
                    const auto built = selection.built.find(attacker.at);
                    if (built == selection.built.end()) return;
                    const auto level = levelOf(built->second.type, built->second.level, built->second.path);
                    attacker.damage = withSkills(built->second.type, level, selection.skills).damage * boost;
                    attacker.fireSeconds = level.fireSeconds * (1.f - (1.f - fireInRain) * std::min(1.f, 1.4f * rain)); // wie Ölgräben
                });

                for (const auto& slot : paid) {
                    const bool fresh = !selection.built.count(slot);
                    selection.ordered.before = fresh ? 0.f : selection.built[slot].before;
                    selection.built[slot] = selection.ordered;
                    const float full = towerHealth[std::size_t(selection.ordered.level)]; // Ausbau macht auch heil
                    selection.built[slot].health = full;
                    if (fresh) raiseTower(registry, slot, selection.ordered, selection.skills);
                    else registry.each<runtime::Attacker>([&](entity::Entity entity, runtime::Attacker& attacker) {
                        if (attacker.at != slot) return;
                        attacker = attackerOf(slot, selection.ordered, attacker.cooldown, selection.skills);
                        registry.get<runtime::Obstacle>(entity)->health = full;
                    });
                    selection.pending.clear();
                    selection.message = (fresh ? "Gebaut. " : "Ausgebaut. ") + towerOffer(selection, slot); // Protokoll
                }
                if (!refused.empty()) {
                    selection.pending.clear();
                    selection.message = tr("build.no-gold"); // oder Eisen, die Karte zeigt es rot
                }
                // B: nächste Turmart, solange der gewählte Platz leer ist.
                const int orders = currentClock(registry).towerOrders;
                if (orders != selection.orders && (selection.slot.empty() || !selection.built.count(selection.slot))) {
                    selection.type = (selection.type + orders - selection.orders) % int(towerTypes.size());
                    if (selection.slot.empty()) selection.message = "Nächster Turm: " + towerTypes[std::size_t(selection.type)].name.str(); // Protokoll
                    else selection.message = towerOffer(selection, selection.slot);
                }
                selection.orders = orders;
                // Karten der Anzeige: Turmart wählen; ist ein leerer Platz gewählt, gleich bauen.
                const Clock clock = currentClock(registry);
                for (int type = 0; type < int(towerTypes.size()); ++type) {
                    if (!clock.pushed("tower-" + std::to_string(type))) continue;
                    selection.type = type;
                    if (selection.slot.empty()) selection.message = "Nächster Turm: " + towerTypes[std::size_t(type)].name.str(); // Protokoll
                    else if (!selection.built.count(selection.slot)) clicks.push_back(selection.slot);
                }
                if (clock.pushed("upgrade") && selection.built.count(selection.slot)) clicks.push_back(selection.slot);
                // Stufe 4: eine von zwei Richtungen, wenn der Bauplan da ist.
                int path = -1;
                for (int i = 0; i < 2; ++i)
                    if (const auto tower = selection.built.find(selection.slot); clock.pushed("upgrade-" + std::to_string(i)) && tower != selection.built.end() &&
                        towerTypes[std::size_t(tower->second.type)].splits() && tower->second.level == towerLevels - 1) {
                        const auto& way = towerTypes[std::size_t(tower->second.type)].paths[std::size_t(i)];
                        if (currentPlans(registry).has(way.id)) path = i, clicks.push_back(selection.slot);
                        else selection.message = tr("build.no-plan", {{"place", planPlace(way.id)}});
                    }
                // Erster Klick wählt, zweiter Klick auf denselben Platz baut oder baut aus.
                for (const auto& slot : clicks) {
                    const bool again = !slot.empty() && slot == selection.slot;
                    selection.slot = slot;
                    if (!again) selection.message = slot.empty() ? "" : towerOffer(selection, slot);
                    else if (selection.pending.empty()) {
                        const auto found = selection.built.find(slot);
                        Tower next;
                        next.type = selection.type;
                        if (found != selection.built.end()) next.type = found->second.type, next.level = found->second.level + 1, next.path = path >= 0 ? path : found->second.path;
                        if (next.level >= topLevel(next.type) || (next.level >= towerLevels && next.path < 0)) continue;
                        const int standing = int(selection.built.size());
                        if (found == selection.built.end() && standing >= mostTowers()) { selection.message = tr("place.most-towers"); continue; }
                        selection.pending = slot;
                        selection.ordered = next;
                        const auto request = registry.create();
                        const auto& level = levelOf(next.type, next.level, next.path);
                        runtime::SpendRequest payment{slot, "game.gold", double(next.level == 0 ? towerPrice(next.type, standing) : level.cost), {}};
                        if (level.iron > 0) payment.more.push_back({"game.iron", double(level.iron)});
                        registry.emplace<runtime::SpendRequest>(request, std::move(payment));
                    }
                }
                *registry.get<BuildSelection>(state) = std::move(selection);
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
inline std::vector<std::string> selectionText(const fuhgame::entity::Registry& registry) {
    BuildSelection state;
    registry.each<BuildSelection>([&](fuhgame::entity::Entity, const BuildSelection& value) { state = value; });
    std::vector<std::string> lines{state.slot.empty() ? "Bauplatz: keiner (Linksklick)"
                                                      : "Bauplatz " + towerNumber(state.slot) + " gewählt"};
    if (!state.message.empty()) lines.push_back(state.message);
    std::string towers = "Türme: " + std::to_string(state.built.size());
    if (!state.attacked.empty())
        towers += (state.attackedHealth > 0.f ? ", beworfen: Turm " : ", ZERSTÖRT: Turm ") + towerNumber(state.attacked) +
                  (state.attackedHealth > 0.f ? " " + std::to_string(int(std::ceil(100.f * state.attackedHealth))) + " %" : "");
    if (std::any_of(state.built.begin(), state.built.end(), [](const auto& slot) { return slot.second.type == magicTower; }))
        towers += ", Mana " + std::to_string(int(state.mana)) + "/" + std::to_string(int(manaMax));
    lines.push_back(towers);
    return lines;
}

} // namespace towerdefense
