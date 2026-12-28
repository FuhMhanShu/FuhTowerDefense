// M1.7, M5.1: Tagsüber plündert der Held Kisten (held.hpp); neu gefüllt werden sie nur, wenn ein neuer Tag beginnt.
#pragma once

#include "daycycle.hpp"
#include "held.hpp"
#include "props.hpp"
#include "sections.hpp"
#include "texts.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <set>
#include <string>
#include <vector>

namespace towerdefense {

/// Der Zweig „Beute“ bringt mehr heim.
inline int withLoot(int amount, float more) { return int(std::lround(float(amount) * more)); }
inline Materials withLoot(const Materials& all, float more) { return {withLoot(all.wood, more), withLoot(all.stone, more), withLoot(all.iron, more)}; }

struct Loot {
    int day = 1;                 // Tag der letzten Füllung
    std::set<std::string> empty; // geplünderte Kisten
    std::string message;
};

inline Json writeKept(const Loot& loot) {
    Json out = jsonObject();
    out.obj["day"] = json(loot.day);
    out.obj["empty"] = json(loot.empty);
    return out;
}
inline void readKept(const Json& from, Loot& loot) {
    readNumber(from, "day", loot.day);
    readNames(from, "empty", loot.empty);
}

inline fuhgame::project::NativeSystem lootSystem() {
    using namespace fuhgame;
    return {{"tower-defense.loot", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Loot>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Loot>([&](entity::Entity entity, Loot&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Loot>(state, kept<Loot>(registry, "loot"));
                    for (const char* chest : {"chest-1", "chest-2", "chest-3"}) {
                        const auto target = registry.create();
                        registry.emplace<runtime::PickTarget>(target, runtime::PickTarget{chest, 2.f});
                        registry.emplace<runtime::Prop>(target, runtime::Prop{chest, "chest"});
                    }
                }
                Loot loot = *registry.get<Loot>(state);
                const Clock clock = currentClock(registry);
                if (clock.day != loot.day) {
                    loot.day = clock.day;
                    loot.empty.clear();
                    loot.message = tr("loot.new-day");
                }
                // Klicks nur lesen; das Bauplatz-System entfernt sie danach.
                std::vector<std::string> clicks;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked.id); });
                for (const auto& id : clicks) {
                    if (id.rfind("chest-", 0) != 0) continue;
                    if (clock.phase != Phase::Day) loot.message = tr("loot.only-day");
                    else loot.message.clear(); // der Held geht hin
                }
                if (clock.pushed("chests") && clock.phase == Phase::Day) // der Held holt alle vollen Kisten nacheinander
                    registry.each<HeroOrders>([&](entity::Entity entity, HeroOrders& orders) {
                        auto* hero = registry.get<runtime::Hero>(entity);
                        if (!hero || hero->health <= 0.f) return;
                        orders.chests.clear();
                        orders.door.clear();
                        for (const char* chest : {"chest-1", "chest-2", "chest-3"}) if (!loot.empty.count(chest)) orders.chests.push_back(chest);
                        if (!orders.chests.empty()) runtime::sendTo(*hero, orders.chests.front(), 2.2f);
                    });
                std::vector<entity::Entity> reached;
                std::vector<std::string> chests;
                registry.each<HeroAtChest>([&](entity::Entity entity, HeroAtChest& at) { reached.push_back(entity); chests.push_back(at.chest); });
                for (const auto entity : reached) registry.destroy(entity);
                for (const auto& id : chests) {
                    if (!loot.empty.insert(id).second) loot.message = tr("loot.empty");
                    else {
                        const float more = currentStats(currentGrowth(registry)).loot;
                        const int gold = withLoot(chestGold, more);
                        const Materials found = withLoot(chestMaterials, more);
                        giveExperience(registry, chestXp);
                        if (currentGrowth(registry).mastered(ScoutAspect) && loot.empty.size() == 1) registry.emplace<GearFind>(registry.create(), GearFind{3, int(Rare)});
                        loot.message = tr("loot.chest", {{"gold", gold}, {"goods", costText(found)}});
                        for (const auto& [variable, amount] : {std::pair{"game.gold", gold}, {"game.wood", found.wood}, {"game.stone", found.stone}, {"game.iron", found.iron}}) {
                            const auto reward = registry.create();
                            registry.emplace<runtime::VariableRequest>(reward, runtime::VariableRequest{variable, double(amount)});
                        }
                    }
                }
                // Geplünderte Kisten klappen auf, volle zu.
                registry.each<runtime::Prop>([&](entity::Entity, runtime::Prop& prop) {
                    if (prop.model != "chest") return;
                    if (loot.empty.count(prop.at)) prop.frame = std::min<std::size_t>(prop.frame + 1, props::chestSteps - 1);
                    else prop.frame = 0;
                });
                *registry.get<Loot>(state) = std::move(loot);
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
inline std::vector<std::string> lootText(const fuhgame::entity::Registry& registry) {
    Loot loot;
    registry.each<Loot>([&](fuhgame::entity::Entity, const Loot& value) { loot = value; });
    std::vector<std::string> lines{"Kisten voll: " + std::to_string(3 - loot.empty.size())};
    if (!loot.message.empty()) lines.push_back(loot.message);
    return lines;
}

} // namespace towerdefense
