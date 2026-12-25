// M5.1: Der Held ist die Figur des Spielers. Er läuft auf Klick, kämpft und plündert; laufen, zuschlagen und Schaden nehmen
// erledigt die Engine (runtime::Hero), hier stehen Befehle, Rundgang zu den Kisten und Rückkehr am Morgen.
#pragma once

#include "daycycle.hpp"

#include <fuhgame/runtime/hero.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

// Aus balance.json
inline float heroHealth = 40.f, heroDamage = 3.f, heroInterval = .7f, heroSpeed = 5.5f, heroRest = 2.f, heroGuard = 6.f, heroNotice = 14.f; ///< heroRest: Leben je Sekunde am Tag

struct HeroOrders {
    int day = 1;
    std::vector<std::string> chests; ///< der Reihe nach, die erste ist sein Ziel
    std::string message;
    std::string door; ///< Tür, durch die er gehen soll
};
/// Er steht vor dieser Kiste. lootSystem leert sie und entfernt das Ereignis.
struct HeroAtChest { std::string chest; };

/// Er steht an der Tür, zu der er geschickt wurde (crypt.hpp).
struct HeroAtDoor { std::string door; };

inline Json writeKept(const fuhgame::runtime::Hero& hero) {
    Json out = jsonObject();
    out.obj["health"] = json(hero.health);
    out.obj["x"] = json(hero.feet.x);
    out.obj["y"] = json(hero.feet.y);
    out.obj["z"] = json(hero.feet.z);
    out.obj["yaw"] = json(hero.yaw);
    return out;
}

/// In der Gruft liegen die Räume dicht beieinander: Er soll niemanden durch die Wand wecken.
constexpr float cryptNotice = 7.f;

inline fuhgame::runtime::Hero newHero(const fuhgame::entity::Registry& registry) {
    fuhgame::runtime::Hero hero;
    const auto level = currentLevel(registry);
    hero.at = !level.at.empty() ? level.at : level.dungeon ? "ankunft" : "held"; // nach einem Levelwechsel an der Tür, durch die er kam
    hero.model = "hero";
    hero.idleModel = "hero-idle";
    hero.attackModel = "hero-attack";
    hero.deathModel = "hero-death";
    hero.health = heroHealth;
    hero.damage = heroDamage;
    hero.interval = heroInterval;
    hero.speed = heroSpeed;
    hero.guard = heroGuard;
    hero.notice = level.dungeon ? cryptNotice : heroNotice;
    registry.each<Kept>([&](fuhgame::entity::Entity, const Kept& from) {
        if (!from.all.contains("hero")) return;
        const auto& before = from.all.at("hero");
        readNumber(before, "health", hero.health);
        hero.health = std::clamp(hero.health, 0.f, heroHealth);
        if (!level.at.empty()) return;
        readNumber(before, "x", hero.feet.x); // geladener Spielstand: genau dort, wo er stand
        readNumber(before, "y", hero.feet.y);
        readNumber(before, "z", hero.feet.z);
        readNumber(before, "yaw", hero.yaw);
        hero.post = hero.feet;
        hero.placed = true;
    });
    return hero;
}

inline fuhgame::project::NativeSystem heroSystem() {
    using namespace fuhgame;
    return {{"tower-defense.hero", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<HeroOrders>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<HeroOrders>([&](entity::Entity entity, HeroOrders&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    HeroOrders orders;
                    orders.day = currentClock(registry).day;
                    registry.emplace<HeroOrders>(state, std::move(orders));
                    registry.emplace<runtime::Hero>(state, newHero(registry));
                    return;
                }
                HeroOrders orders = *registry.get<HeroOrders>(state);
                runtime::Hero hero = *registry.get<runtime::Hero>(state);
                const Clock clock = currentClock(registry);
                const bool day = clock.phase == Phase::Day;
                if (clock.day != orders.day) { // ein neuer Morgen: ausgeruht, und wer fiel, steht wieder am Start
                    orders.day = clock.day;
                    orders.message.clear();
                    if (hero.health <= 0.f) hero.placed = false, hero.at = "held";
                    hero.health = heroHealth;
                } else if (day && hero.health > 0.f) hero.health = std::min(heroHealth, hero.health + heroRest * float(step.seconds));

                // Klicks nur lesen; das Bauplatz-System entfernt sie danach.
                std::vector<runtime::Picked> clicks;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked); });
                for (const auto& click : clicks) {
                    const bool chest = click.id.rfind("chest-", 0) == 0, lair = click.id.rfind("lair-", 0) == 0, door = click.id == "gruft" || click.id == "treppe";
                    if (!chest && !lair && !door && (heroMode(registry) ? click.npc.empty() && !click.ground : true)) continue; // Boden und Gegner nur in der Betriebsart Held
                    if (hero.health <= 0.f) { orders.message = "ist gefallen, am Morgen steht er wieder an der Basis"; continue; }
                    orders.message = door && !day ? "Die Gruft bleibt nachts zu" : "";
                    if (!chest) {
                        orders.chests.clear();
                        orders.door = door ? click.id : std::string();
                        if (lair || door) runtime::sendTo(hero, click.id, 2.5f);
                        else if (click.ground) runtime::sendTo(hero, click.at);
                        else runtime::sendAgainst(hero, click.npc);
                    } else if (orders.door.clear(); day && std::find(orders.chests.begin(), orders.chests.end(), click.id) == orders.chests.end()) {
                        orders.chests.push_back(click.id);
                        if (orders.chests.size() == 1) runtime::sendTo(hero, click.id, 2.2f);
                    }
                }
                if (hero.health > 0.f && (clock.pushed("home") || clock.pushed("halt"))) {
                    orders.chests.clear();
                    orders.door.clear();
                    orders.message.clear();
                    if (clock.pushed("home")) runtime::sendTo(hero, "held", 1.5f);
                    else runtime::sendTo(hero, hero.feet);
                }
                if (hero.health <= 0.f || !day) { // nachts plündert er nicht; den angefangenen Weg geht er zu Ende
                    orders.chests.clear();
                } else if (!orders.chests.empty() && hero.done) {
                    if (hero.failed) orders.message = "findet keinen Weg";
                    else registry.emplace<HeroAtChest>(registry.create(), HeroAtChest{orders.chests.front()});
                    orders.chests.erase(orders.chests.begin());
                    if (!orders.chests.empty()) runtime::sendTo(hero, orders.chests.front(), 2.2f);
                } else if (hero.done && !hero.failed && !orders.door.empty()) {
                    registry.emplace<HeroAtDoor>(registry.create(), HeroAtDoor{orders.door});
                    orders.door.clear();
                } else if (hero.done && hero.failed) {
                    orders.door.clear();
                    orders.message = "findet keinen Weg";
                    hero.failed = false;
                }
                if (hero.health <= 0.f) orders.message = "ist gefallen, am Morgen steht er wieder an der Basis";
                *registry.get<runtime::Hero>(state) = std::move(hero);
                *registry.get<HeroOrders>(state) = std::move(orders);
            }};
}

inline std::string heroText(const fuhgame::entity::Registry& registry) {
    std::string text = "Held";
    bool touring = false;
    registry.each<HeroOrders>([&](fuhgame::entity::Entity, const HeroOrders& orders) { text = orders.message; touring = !orders.chests.empty(); });
    registry.each<fuhgame::runtime::Hero>([&](fuhgame::entity::Entity, const fuhgame::runtime::Hero& hero) {
        std::string doing = text;
        if (doing.empty())
            doing = !hero.striking.empty() ? "kämpft" : touring ? "geht plündern" : hero.order == fuhgame::runtime::Hero::Order::Fight ? "greift an"
                  : !hero.done || hero.walking ? "ist unterwegs" : "wartet auf Befehle";
        text = "Held " + std::to_string(int(std::ceil(hero.health))) + "/" + std::to_string(int(heroHealth)) + ": " + doing;
    });
    return text;
}

} // namespace towerdefense
