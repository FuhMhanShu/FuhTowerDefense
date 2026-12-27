// M1.3/M1.6/M4: Strategiekamera, Bauplätze wählen, Türme bauen und ausbauen.
#pragma once

#include "rage.hpp"
#include "daycycle.hpp"
#include "skills.hpp"
#include "tower.hpp"
#include "towers.hpp"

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

struct Tower { int type = 0, level = 0; float health = 0.f; float before = 0.f; /* siehe ManaUser */ };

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

/// Was der nächste Klick auf den Platz täte.
inline std::string towerOffer(const BuildSelection& selection, const std::string& slot) {
    const auto price = [](int gold) { return " (" + std::to_string(gold) + " Gold)"; };
    const auto found = selection.built.find(slot);
    if (found == selection.built.end()) {
        const auto& type = towerTypes[std::size_t(selection.type)];
        return std::string("Nochmal klicken: ") + type.name + price(towerPrice(selection.type, int(selection.built.size()))) + ", B: andere Art";
    }
    const auto& type = towerTypes[std::size_t(found->second.type)];
    const int level = found->second.level;
    if (level + 1 >= towerLevels) return std::string(type.name) + " fertig ausgebaut";
    return std::string(type.name) + levelText(level) + ", nochmal klicken: Stufe " + std::to_string(level + 2) + price(type.levels[std::size_t(level + 1)].cost);
}

/// Werte des Turms für die Engine; beim Ausbau bleibt die Wartezeit bis zum nächsten Schuss.
inline fuhgame::runtime::Attacker attackerOf(const std::string& slot, const Tower& tower, float cooldown, const Skills& skills) {
    const auto& type = towerTypes[std::size_t(tower.type)];
    const auto level = withSkills(tower.type, type.levels[std::size_t(tower.level)], skills);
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
        tower.level = std::clamp(tower.level, 0, towerLevels - 1);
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
                    const auto& level = towerTypes[magicTower].levels[std::size_t(built->second.level)];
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
                registry.each<runtime::Attacker>([&](entity::Entity, runtime::Attacker& attacker) {
                    if (const auto built = selection.built.find(attacker.at); built != selection.built.end())
                        attacker.damage = withSkills(built->second.type, towerTypes[std::size_t(built->second.type)].levels[std::size_t(built->second.level)], selection.skills).damage * boost;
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
                    selection.message = (fresh ? "Gebaut. " : "Ausgebaut. ") + towerOffer(selection, slot);
                }
                if (!refused.empty()) {
                    selection.pending.clear();
                    selection.message = "Zu wenig Gold";
                }
                // B: nächste Turmart, solange der gewählte Platz leer ist.
                const int orders = currentClock(registry).towerOrders;
                if (orders != selection.orders && (selection.slot.empty() || !selection.built.count(selection.slot))) {
                    selection.type = (selection.type + orders - selection.orders) % int(towerTypes.size());
                    if (selection.slot.empty()) selection.message = std::string("Nächster Turm: ") + towerTypes[std::size_t(selection.type)].name;
                    else selection.message = towerOffer(selection, selection.slot);
                }
                selection.orders = orders;
                // Karten der Anzeige: Turmart wählen; ist ein leerer Platz gewählt, gleich bauen.
                const Clock clock = currentClock(registry);
                for (int type = 0; type < int(towerTypes.size()); ++type) {
                    if (!clock.pushed("tower-" + std::to_string(type))) continue;
                    selection.type = type;
                    if (selection.slot.empty()) selection.message = std::string("Nächster Turm: ") + towerTypes[std::size_t(type)].name;
                    else if (!selection.built.count(selection.slot)) clicks.push_back(selection.slot);
                }
                if (clock.pushed("upgrade") && selection.built.count(selection.slot)) clicks.push_back(selection.slot);
                // Erster Klick wählt, zweiter Klick auf denselben Platz baut oder baut aus.
                for (const auto& slot : clicks) {
                    const bool again = !slot.empty() && slot == selection.slot;
                    selection.slot = slot;
                    if (!again) selection.message = slot.empty() ? "" : towerOffer(selection, slot);
                    else if (selection.pending.empty()) {
                        const auto found = selection.built.find(slot);
                        const Tower next = found == selection.built.end() ? Tower{selection.type, 0} : Tower{found->second.type, found->second.level + 1};
                        if (next.level >= towerLevels) continue;
                        const int standing = int(selection.built.size());
                        if (found == selection.built.end() && standing >= mostTowers()) { selection.message = "Mehr Türme gehen hier nicht"; continue; }
                        selection.pending = slot;
                        selection.ordered = next;
                        const auto request = registry.create();
                        registry.emplace<runtime::SpendRequest>(request, runtime::SpendRequest{slot, "game.gold",
                            double(next.level == 0 ? towerPrice(next.type, standing) : towerTypes[std::size_t(next.type)].levels[std::size_t(next.level)].cost)});
                    }
                }
                *registry.get<BuildSelection>(state) = std::move(selection);
            }};
}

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
