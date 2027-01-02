// M5.1: Der Held ist die Figur des Spielers. Er läuft auf Klick, kämpft und plündert; laufen, zuschlagen und Schaden nehmen
// erledigt die Engine (runtime::Hero), hier stehen Befehle, Rundgang zu den Kisten und Rückkehr am Morgen.
#pragma once

#include "growth.hpp"
#include "hero_motion.hpp"
#include "rage.hpp"
#include "texts.hpp"

#include <fuhgame/runtime/hero.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

// Aus balance.json
inline float heroHealth = 40.f, heroDamage = 3.f, heroInterval = .7f, heroSpeed = 5.5f, heroRest = 2.f, heroGuard = 6.f, heroNotice = 14.f; ///< heroRest: Leben je Sekunde am Tag

/// Kritische Treffer nur bei Wilmas normalen Nahkampfschlägen; getrennte Zufallsfolge vom Beutesystem.
inline float heroCriticalChance = .10f, heroCriticalMultiplier = 1.5f;

inline HeroStats baseStats() { return {heroHealth, heroDamage, heroInterval, heroSpeed, heroRest, 0.f, 1.f, 1.f, 0.f, 1.f, heroCriticalChance, heroCriticalMultiplier}; }
/// Werte des Helden mit Können, Ausrüstung und Kriegsruf.
inline HeroStats currentStats(const Growth& growth) {
    return heroStats(baseStats(), growth);
}

inline bool gearJunk(const Growth& growth, const GearItem& piece) {
    return piece.rarity <= Rare && piece.set < 0 && growth.worn[std::size_t(piece.slot)] && compareGear(baseStats(), growth, piece, piece.slot).better <= 0.f;
}

inline float currentHealth(const Growth& growth) { return currentStats(growth).health; }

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
    out.obj["criticalSeed"] = json(double(hero.criticalHits.seed));
    return out;
}

/// In der Gruft liegen die Räume dicht beieinander: Er soll niemanden durch die Wand wecken.
constexpr float cryptNotice = 7.f;

/// Was man an ihr sieht: jedes getragene Stück. Ohne Waffe behält sie ihr Schwert vom Markt, ohne Helm den Reif.
/// Episches, Setteile und Einzelstücke schimmern in ihrer Farbe.
inline std::vector<fuhgame::runtime::Wear> wearsOf(const Growth& growth) {
    using fuhgl::math::Vec3;
    std::vector<fuhgame::runtime::Wear> all;
    for (int slot = 0; slot < gearSlots; ++slot) {
        const auto& piece = growth.worn[std::size_t(slot)];
        if (!piece) {
            if (slot == WeaponGear || slot == HeadGear) all.push_back({slot == WeaponGear ? "gear-sword" : "gear-circlet"});
            continue;
        }
        constexpr Vec3 sets[gearSets.size()] = {{.02f, .10f, .05f}, {.16f, .04f, .01f}, {.10f, .08f, .02f}, {.12f, .06f, .01f}, {.03f, .06f, .15f}};
        all.push_back({std::string("gear-") + piece.type().id, {}, piece.unique >= 0 ? Vec3{.16f, .10f, .02f} : piece.set >= 0 ? sets[std::size_t(piece.set)] : piece.rarity >= Epic ? Vec3{.09f, .03f, .14f} : Vec3{}});
    }
    return all;
}

inline fuhgame::runtime::Hero newHero(const fuhgame::entity::Registry& registry) {
    fuhgame::runtime::Hero hero;
    const auto level = currentLevel(registry);
    const bool below = level.dungeon && !isLand(level.id);
    hero.at = !level.at.empty() ? level.at : below ? "ankunft" : "held"; // nach einem Levelwechsel an der Tür, durch die er kam
    hero.model = "hero";
    hero.idleModel = "hero-idle";
    hero.attackModel = "hero-attack";
    hero.deathModel = "hero-death";
#if defined(FUHGAME_HERO_LOCOMOTION) && !defined(TD_KONZEPT)
    hero.locomotion = held::locomotion();
#endif
    const HeroStats stats = currentStats(currentGrowth(registry));
    hero.health = stats.health;
    hero.damage = stats.damage;
    hero.criticalHits.chance = stats.critical;
    hero.criticalHits.multiplier = stats.criticalTimes;
    hero.criticalCameraKick = combatFeedback::critical;
    hero.hurtCameraKick = combatFeedback::hurt;
    hero.criticalHitstopSeconds = combatFeedback::criticalHold;
    hero.interval = stats.interval;
    hero.speed = stats.speed;
    hero.armour = stats.armour;
    hero.wears = wearsOf(currentGrowth(registry));
    hero.guard = heroGuard;
    hero.notice = below ? cryptNotice : heroNotice;
    hero.hurtImpact = "hero-hurt";
    hero.sight = std::max(abilityValues[Bolt].reach, abilityValues[Thunder].reach);
    hero.lantern = below ? 9.f : 0.f; // unten ist es finster, sie trägt eine Laterne
    registry.each<Kept>([&](fuhgame::entity::Entity, const Kept& from) {
        if (!from.all.contains("hero")) return;
        const auto& before = from.all.at("hero");
        // JSON-Zahlen bewahren alle 32 Bits exakt. Alte oder ungültige Spielstände behalten die Standard-Saat.
        const auto& seed = before.at("criticalSeed");
        if (seed.isNumber() && seed.number >= 1. && seed.number <= 4294967295. &&
            seed.number == std::floor(seed.number)) hero.criticalHits.seed = static_cast<std::uint32_t>(seed.number);
        readNumber(before, "health", hero.health);
        hero.health = std::clamp(hero.health, 0.f, currentStats(currentGrowth(registry)).health);
        if (!level.at.empty()) return;
        readNumber(before, "x", hero.feet.x); // geladener Spielstand: genau dort, wo er stand
        readNumber(before, "y", hero.feet.y);
        readNumber(before, "z", hero.feet.z);
        readNumber(before, "yaw", hero.yaw);
        hero.post = hero.feet;
        hero.placed = true;
        if (before.contains("toX")) { // über die Grenze eines Abschnitts: Sie geht weiter, wohin sie wollte
            fuhgl::math::Vec3 goal{};
            readNumber(before, "toX", goal.x), readNumber(before, "toY", goal.y), readNumber(before, "toZ", goal.z);
            fuhgame::runtime::sendTo(hero, goal);
        }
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
                const Growth growth = currentGrowth(registry);
                const HeroStats stats = currentStats(growth);
                hero.damage = stats.damage * currentRage(registry).boost();
                if (hero.health < gearPowerValues.berserkBelow * stats.health && growth.has(BerserkPower)) hero.damage *= gearPowerValues.berserk;
                hero.interval = stats.interval;
                hero.speed = stats.speed;
                hero.armour = stats.armour;
                hero.criticalHits.chance = stats.critical;
                hero.criticalHits.multiplier = stats.criticalTimes;
                hero.wears = wearsOf(growth);
                hero.health = std::min(hero.health, stats.health); // etwa nach dem Ablegen einer Rüstung
                const bool day = clock.phase == Phase::Day;
                if (clock.day != orders.day) { // ein neuer Morgen: ausgeruht, und wer fiel, steht wieder am Start
                    orders.day = clock.day;
                    orders.message.clear();
                    if (hero.health <= 0.f) hero.placed = false, hero.at = "held";
                    hero.health = stats.health;
                } else if (hero.health <= 0.f && hero.time > 5.f && heldHere(registry)) { // hier kommt kein Morgen mehr: gleich wieder auf den Beinen
                    hero.placed = false;
                    hero.at = "held";
                    hero.health = stats.health;
                    orders.message.clear();
                } else if (day && hero.health > 0.f) hero.health = std::min(stats.health, hero.health + stats.rest * float(step.seconds));

                // Klicks nur lesen; das Bauplatz-System entfernt sie danach.
                std::vector<runtime::Picked> clicks;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked); });
                for (const auto& click : clicks) {
                    const bool chest = click.id.rfind("chest-", 0) == 0, lair = click.id.rfind("lair-", 0) == 0, door = click.id == "gruft" || click.id == "treppe" || click.id == "riss" || click.id == stump || startsWith(click.id, {"tor-", "dorf-", "muehle-", "weg-", "truhe-"});
                    if (!chest && !lair && !door && (heroMode(registry) ? click.npc.empty() && !click.ground : true)) continue; // Boden und Gegner nur in der Betriebsart Held
                    if (hero.health <= 0.f) { orders.message = tr("hero.fallen"); continue; }
                    orders.message = door && !day ? click.id == "riss" ? tr("hero.rift-night") : click.id == stump ? tr("hero.stump-night") : cellars[std::size_t(std::max(0, cellarOf(currentLevel(registry).id)))].shut.str() : std::string();
                    if (!chest) {
                        orders.chests.clear();
                        orders.door = door ? click.id : std::string();
                        if (lair || door) runtime::sendTo(hero, click.id, click.id.rfind("tor-", 0) == 0 && click.id.find("-bogen") != std::string::npos ? 3.4f : 2.5f);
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
                    if (hero.failed) orders.message = tr("hero.no-way");
                    else registry.emplace<HeroAtChest>(registry.create(), HeroAtChest{orders.chests.front()});
                    orders.chests.erase(orders.chests.begin());
                    if (!orders.chests.empty()) runtime::sendTo(hero, orders.chests.front(), 2.2f);
                } else if (hero.done && !hero.failed && !orders.door.empty()) {
                    registry.emplace<HeroAtDoor>(registry.create(), HeroAtDoor{orders.door});
                    orders.door.clear();
                } else if (hero.done && hero.failed) {
                    orders.door.clear();
                    orders.message = tr("hero.no-way");
                    hero.failed = false;
                }
                if (hero.health <= 0.f && onLand(registry)) orders.message = tr("hero.fallen-land");
                else if (hero.health <= 0.f) orders.message = tr("hero.fallen");
                *registry.get<runtime::Hero>(state) = std::move(hero);
                *registry.get<HeroOrders>(state) = std::move(orders);
            }};
}

/// Was er gerade tut.
inline std::string heroDoing(const fuhgame::runtime::Hero& hero, const HeroOrders& orders) {
    if (!orders.message.empty()) return orders.message;
    return tr(!hero.striking.empty() ? "hero.fights" : !orders.chests.empty() ? "hero.loots" : hero.order == fuhgame::runtime::Hero::Order::Fight ? "hero.attacks"
         : !hero.done || hero.walking ? "hero.walks" : "hero.waits");
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
inline std::string heroText(const fuhgame::entity::Registry& registry) {
    HeroOrders orders;
    registry.each<HeroOrders>([&](fuhgame::entity::Entity, const HeroOrders& value) { orders = value; });
    const Growth growth = currentGrowth(registry);
    std::string text = "Wilma";
    registry.each<fuhgame::runtime::Hero>([&](fuhgame::entity::Entity, const fuhgame::runtime::Hero& hero) {
        text = "Wilma " + std::to_string(int(std::ceil(hero.health))) + "/" + std::to_string(int(currentStats(growth).health)) + ": " + heroDoing(hero, orders) +
               (growth.level() > 1 ? ", Stufe " + std::to_string(growth.level()) : "") + (growth.message.empty() ? "" : ". " + growth.message);
    });
    return text;
}

} // namespace towerdefense
