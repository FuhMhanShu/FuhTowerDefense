// Gezeichnete Anzeige (hud::GameHud) mit zwei Betriebsarten: Bauen (Türme, Mauern, Fallen, Skills) und Held.
// Umschalten: Reiter unten links, Tasten B und H, oder von selbst durch einen Klick auf Bauplatz, Kiste, Grab. Die Bilder malt hudart.hpp.
#pragma once

#include <fuhgame/hud/comfort.hpp>

#include "aspects.hpp"
#include "daycycle.hpp"
#include "fire.hpp"
#include "hudart.hpp"
#include "bau.hpp"
#include "minimap.hpp"
#include "itemart.hpp"
#include "held.hpp"
#include "inventory.hpp"
#include "journeymap.hpp"
#include "lairs.hpp"
#include "loot.hpp"
#include "placing.hpp"
#include "powers.hpp"
#include "quests.hpp"
#include "skills.hpp"
#include "storyline.hpp"
#include "slots.hpp"
#include "texts.hpp"
#include "traps.hpp"
#include "tutorial.hpp"
#include "walls.hpp"
#include "waves.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

using fuhgame::hud::GameHud;
using fuhgame::hud::HudButton;
using fuhgame::hud::HudCost;
using fuhgame::hud::HudStock;

template <class T> T hudState(const fuhgame::entity::Registry& registry) {
    T state{};
    registry.each<T>([&](fuhgame::entity::Entity, const T& value) { state = value; });
    return state;
}

inline std::vector<HudCost> hudCost(const Materials& cost) {
    std::vector<HudCost> all;
    if (cost.wood > 0) all.push_back({"game.wood", "wood-1", double(cost.wood)});
    if (cost.stone > 0) all.push_back({"game.stone", "stone-1", double(cost.stone)});
    if (cost.iron > 0) all.push_back({"game.iron", "iron-1", double(cost.iron)});
    return all;
}
inline std::vector<HudCost> goldCost(int gold) { return {{"game.gold", "gold-1", double(gold)}}; }

inline std::string shortNumber(float value) { return decimal(value, false); } // "2,5", "3"
inline std::string towerValues(int type, int level, int path, const Skills& skills) {
    const auto values = withSkills(type, levelOf(type, level, path), skills);
    std::string text = tr(values.crew > 1 ? "tower.values.crew" : "tower.values", {{"crew", values.crew}, {"damage", shortNumber(values.damage)}, {"seconds", shortNumber(values.interval)}, {"range", shortNumber(values.range)}});
    if (values.slow > 0.f) text += tr("tower.values.slow");
    if (values.splash > 0.f) text += tr("tower.values.splash");
    if (values.pierce > 0) text += tr("tower.values.pierce", {{"count", values.pierce}});
    if (values.pieces > 0) text += tr("tower.values.pieces", {{"count", values.pieces}});
    if (values.fireSeconds > 0.f) text += tr("tower.values.fire", {{"seconds", shortNumber(values.fireSeconds)}});
    if (values.mana > 0.f) text += tr("tower.values.mana", {{"mana", shortNumber(values.mana)}});
    return text;
}

/// Papier, Tusche, Druckpunkte: das Aussehen gehört dem Spiel, die Engine kennt nur Farben und Maße (Stilblatt: docs/concepts/stil.md).
inline fuhgame::hud::HudStyle comicStyle() {
    fuhgame::hud::HudStyle style;
    style.panel = {.99f, .94f, .82f, 1.f};
    style.text = style.edge = style.outline = {.11f, .08f, .09f, 1.f};
    style.disabled = {.72f, .69f, .64f, 1.f};
    style.disabledText = {.45f, .42f, .40f, 1.f};
    style.highlight = {1.f, .80f, .24f, 1.f};
    style.danger = {.86f, .18f, .13f, 1.f};
    style.good = {.36f, .70f, .25f, 1.f};
    style.bubble = style.key = {1.f, 1.f, 1.f, 1.f};
    style.title = {1.f, .88f, .36f, 1.f};
    style.edgeWidth = 1.5f;
    style.corners = 1.f;
    style.opacity = .94f;
    style.shadow = .28f;
    style.dots = true;
    style.talkBelow = true;
    style.compact = true;
    return style;
}

/// „24 s“ am Bild der Karte: Wie lange ein Bau dauert, entscheidet mit.
inline std::string buildBadge(int type, int level) {
    const float seconds = buildSeconds("tower-slot-1", level, false, type);
    return seconds > 0.f ? std::to_string(int(std::lround(seconds))) + " s" : std::string();
}

inline void buildHud(const fuhgame::entity::Registry& registry, GameHud& hud) {
    const Clock clock = currentClock(registry);
    const bool day = clock.phase == Phase::Day;
    const auto towers = hudState<BuildSelection>(registry);
    const auto walls = hudState<Walls>(registry);
    const auto traps = hudState<Traps>(registry);
    const auto tree = hudState<SkillTree>(registry);
    const std::string onlyByDay = tr("build.only-day");
    fuhgame::hud::HudInfo info{"hammer", tr("build.title"), tr("build.hint"), -1.f, ""};

    const auto places = hudState<FreePlaces>(registry);
    const auto towerCards = [&](bool placeChosen) {
        for (int type = 0; type < int(towerTypes.size()); ++type) {
            HudButton card{"tower-" + std::to_string(type), towerTypes[std::size_t(type)].id, towerTypes[std::size_t(type)].name};
            card.cost = goldCost(towerPrice(type, int(towers.built.size())));
            card.enabled = int(towers.built.size()) < mostTowers();
            card.badge = buildBadge(type, 0);
            card.chosen = !placeChosen && type == places.tower;
            hud.actions.push_back(std::move(card));
        }
    };
    if (tree.shown >= 0) {
        info = {"star", tr("skill.title"), tree.message + tr("skill.for-all") + " " + skillNames[std::size_t(tree.shown)].str() + ": " +
                    (tree.learned[std::size_t(tree.shown)] < skillLevels ? skillEffect(tree.shown, tree.learned[std::size_t(tree.shown)] + 1) : tr("skill.complete")), -1.f, ""};
        for (int branch = 0; branch < skillBranches; ++branch) {
            const int level = tree.learned[std::size_t(branch)];
            HudButton card{"skill-" + std::to_string(branch), "skill-" + std::to_string(branch), skillNames[std::size_t(branch)]};
            card.badge = std::to_string(level) + "/" + std::to_string(skillLevels);
            card.chosen = branch == tree.shown;
            if (level < skillLevels) card.cost = {{"game.skillpoints", "star", double(skillCost[std::size_t(level)])}};
            hud.actions.push_back(std::move(card));
        }
        hud.actions.push_back({"skills", "close", tr("common.close")});
    } else if (!towers.slot.empty()) {
        const std::string number = towerNumber(towers.slot);
        const auto found = towers.built.find(towers.slot);
        if (found == towers.built.end()) {
            info = {"plot", tr("build.site", {{"number", number}}), tr("build.site-hint"), -1.f, ""};
            towerCards(true);
        } else {
            const auto& type = towerTypes[std::size_t(found->second.type)];
            const int level = found->second.level, way = found->second.path;
            const float full = towerHealth[std::size_t(level)];
            info = {type.id, std::string(way >= 0 && level >= towerLevels ? type.paths[std::size_t(way)].name : type.name) + ", Stufe " + std::to_string(level + 1),
                    towerValues(found->second.type, level, way, towers.skills), found->second.health / full,
                    std::to_string(int(std::ceil(found->second.health))) + "/" + std::to_string(int(full))};
            const auto price = [&](const TowerLevel& next) {
                auto cost = goldCost(next.cost);
                if (next.iron > 0) cost.push_back({"game.iron", "iron-1", double(next.iron)});
                return cost;
            };
            if (level + 1 == towerLevels && type.splits()) { // zwei Richtungen, je mit Bauplan
                const Plans plans = currentPlans(registry);
                for (int i = 0; i < 2; ++i) {
                    const auto& path = type.paths[std::size_t(i)];
                    HudButton card{"upgrade-" + std::to_string(i), std::string("path-") + path.id, path.name};
                    card.enabled = plans.has(path.id);
                    if (card.enabled) card.cost = price(path.levels[0]), card.badge = buildBadge(found->second.type, level + 1);
                    hud.actions.push_back(std::move(card));
                    hud.details.push_back(path.name.str() + ": " + path.text.str());
                    hud.details.push_back(plans.has(path.id) ? "   " + towerValues(found->second.type, level + 1, i, towers.skills) : "   " + tr("build.plan-at", {{"place", planPlace(path.id)}}));
                }
            } else {
                const bool more = level + 1 < topLevel(found->second.type);
                HudButton card{"upgrade", "up", tr(more ? "build.stage" : "build.complete", {{"level", level + 2}})};
                card.enabled = more;
                if (more) card.cost = price(levelOf(found->second.type, level + 1, way)), card.badge = buildBadge(found->second.type, level + 1);
                hud.actions.push_back(std::move(card));
            }
            hud.actions.push_back({"remove", "close", tr("build.remove")});
            hud.actions.back().enabled = day;
        }
    } else if (!walls.selected.empty()) {
        const auto& id = walls.selected;
        const int stage = walls.stage.at(id);
        const auto& now = stageOf(id, stage);
        const auto picture = [&](int at) { return at == 0 ? std::string("plot") : std::string(stageOf(id, at).model); };
        info = {walls.open.count(id) ? "gate-open" : picture(stage), tr(isDitch(id) ? "section.ditch-n" : isGate(id) ? "section.gate-n" : "section.wall-n", {{"number", numberOf(id)}}),
                stage == 0 ? tr("section.nothing") : stage + 1 >= stageCount(id) ? tr("section.complete", {{"section", now.name}}) : now.name.str(), -1.f, ""};
        if (now.health > 0.f) info.bar = walls.health.at(id) / now.health, info.barText = std::to_string(percent(walls, id)) + " %";
        if (!day) info.text = onlyByDay;
        if (std::string(now.model) == oilDitch) {
            Fires fires;
            registry.each<Fires>([&](fuhgame::entity::Entity, const Fires& value) { fires = value; });
            const bool burnt = fires.burnt.count(id) > 0;
            info.text = tr(burnt ? "oil.burnt" : day ? "oil.day" : "oil.night");
            HudButton card{"section", "fire", tr("oil.light")};
            card.enabled = !day && !burnt;
            hud.actions.push_back(std::move(card));
        }
        if (stage > 0 && walls.health.at(id) < now.health) {
            HudButton card{"section", "hammer", tr("build.repair")};
            card.cost = hudCost(repairCost(now, walls.health.at(id)));
            card.enabled = day;
            hud.actions.push_back(std::move(card));
        } else if (stage + 1 < stageCount(id)) {
            HudButton card{"section", picture(stage + 1), stageOf(id, stage + 1).name};
            card.cost = hudCost(stageOf(id, stage + 1).cost);
            card.enabled = day;
            hud.actions.push_back(std::move(card));
        }
        if (const auto row = rowOf(places, walls, id); day && row.size() > 1 && stage + 1 < stageCount(id)) {
            const auto& cost = stageOf(id, stage + 1).cost;
            const int many = int(row.size());
            HudButton card{"row", picture(stage + 1), tr("build.row")};
            card.badge = std::to_string(many);
            card.cost = hudCost({cost.wood * many, cost.stone * many, cost.iron * many});
            hud.actions.push_back(std::move(card));
        }
        if (stage > 0) {
            HudButton card{"remove", "close", tr("build.remove")};
            card.enabled = day;
            hud.actions.push_back(std::move(card));
        }
        if (isGate(id) && stage > 0) hud.actions.push_back({"gates", walls.open.count(id) ? "gate" : "gate-open", walls.open.count(id) ? tr("common.close") : tr("gate.open"), "T"});
    } else if (!traps.selected.empty()) {
        const auto& kind = *trapKind(traps.selected);
        const bool armed = traps.armed.count(traps.selected) > 0;
        const auto winding = traps.winding.find(traps.selected);
        info = {kind.id, trapName(traps.selected), armed ? tr("trap.armed") : day ? tr("trap.none") : onlyByDay, -1.f, ""};
        if (winding != traps.winding.end()) info.text = tr("trap.winding", {{"seconds", int(std::ceil(winding->second))}});
        HudButton card{"trap", armed ? "fire" : kind.id, tr(armed ? "trap.release" : "trap.set")};
        card.enabled = armed ? winding == traps.winding.end() : day;
        if (!armed) card.cost = hudCost(trapPrice(kind, int(traps.armed.size())));
        hud.actions.push_back(std::move(card));
    } else {
        if (places.group == 0) towerCards(false);
        if (places.group == 1)
            for (int i = 0; i < int(trapKinds.size()); ++i) {
                const auto& kind = trapKinds[std::size_t(i)];
                HudButton card{std::string("place-") + kind.id, kind.id, kind.name};
                card.cost = hudCost(trapPrice(kind, int(traps.armed.size())));
                card.enabled = day && int(traps.armed.size()) < mostTraps();
                card.chosen = i == places.trap;
                hud.actions.push_back(std::move(card));
            }
        if (places.group == 2)
            for (int i = 0; i < int(std::size(lineKinds)); ++i) {
                const auto& stage = firstStage(lineKinds[i]);
                HudButton card{std::string("place-") + lineKinds[i].id, stage.model, lineKinds[i].name};
                card.cost = hudCost(stage.cost);
                card.enabled = day;
                card.chosen = i == places.line;
                hud.actions.push_back(std::move(card));
            }
        if (!onTutorial(registry)) {
            const Word names[3] = {"build.towers", "build.traps", "build.walls"};
            const char* pictures[3] = {"tower", "boulder", "stone-wall"};
            for (int group = 0; group < 3; ++group)
                if (group != places.group) hud.actions.push_back({"group-" + std::to_string(group), pictures[group], names[group]});
        }
        if (places.line >= 0) {
            const auto& kind = lineKinds[places.line];
            const auto& cost = firstStage(kind).cost;
            info = {firstStage(kind).model, tr("place.drawing", {{"what", kind.name}}), "", -1.f, ""};
            if (!places.started) info.text = tr(kind.one ? "place.how-gate" : "place.how-line");
            else info.text = places.shown == 0 ? tr("place.nothing-fits") : trn("place.pieces", places.shown, {{"cost",
                             costText({cost.wood * places.shown, cost.stone * places.shown, cost.iron * places.shown})}});
            if (places.started) hud.actions.push_back({"place-turn", "turn", tr("place.flip"), "R"});
            hud.actions.push_back({"place-stop", "close", tr("place.finish")});
        } else if (places.active()) {
            const bool turns = places.trap >= 0 && std::string(trapKinds[std::size_t(places.trap)].id) != "barrel";
            info = places.tower >= 0 ? fuhgame::hud::HudInfo{towerTypes[std::size_t(places.tower)].id, tr("place.placing", {{"what", towerTypes[std::size_t(places.tower)].name}}), "", -1.f, ""}
                                     : fuhgame::hud::HudInfo{trapKinds[std::size_t(places.trap)].id, tr("place.placing", {{"what", trapKinds[std::size_t(places.trap)].name}}), "", -1.f, ""};
            info.text = tr(fuhgame::hud::comfort().clearColours ? "place.how-clear" : "place.how") + (turns ? " " + tr("place.how-turn") : "");
            if (turns) hud.actions.push_back({"place-turn", "turn", tr("place.turn"), "R"});
            hud.actions.push_back({"place-stop", "close", tr("place.cancel")});
        } else if (std::any_of(walls.stage.begin(), walls.stage.end(), [](const auto& wall) { return isGate(wall.first) && wall.second > 0; }))
            hud.actions.push_back({"gates", walls.open.empty() ? "gate-open" : "gate", tr(walls.open.empty() ? "gate.all-open" : "gate.all-close"), "T"});
    }
    hud.info = std::move(info);
    HudStock tower{"", double(towers.built.size()), {{0, "tower"}}, "/" + std::to_string(mostTowers())};
    int built = 0;
    for (const auto& [id, stage] : walls.stage) built += stage > 0;
    HudStock wall{"", double(built), {{0, "stone-wall"}}, "/" + std::to_string(sectionIds().size() + std::size_t(moreSections))};
    hud.counters = {std::move(tower), std::move(wall)};
    if (const auto& said = places.message; places.active() && (says(said, "place.no-room") || says(said, "place.most-walls") || says(said, "place.most-towers") || says(said, "place.most-traps"))) hud.notes.push_back(places.message + "!");
    if (says(towers.message, "build.no-gold")) hud.notes.push_back(tr("build.not-enough"));
    if (says(towers.message, "build.no-plan")) hud.notes.push_back(towers.message);
    if (says(walls.message, "build.no-goods") || says(traps.message, "build.no-goods")) hud.notes.push_back(tr("build.no-goods") + "!");
}

inline void heroHud(const fuhgame::entity::Registry& registry, GameHud& hud) {
    const Clock clock = currentClock(registry);
    const bool day = clock.phase == Phase::Day, dungeon = currentLevel(registry).dungeon;
    const auto hero = hudState<fuhgame::runtime::Hero>(registry);
    const auto orders = hudState<HeroOrders>(registry);
    const auto loot = hudState<Loot>(registry);
    const Growth growth = currentGrowth(registry);
    const HeroStats stats = currentStats(growth);
    const bool alive = hero.health > 0.f;
    const int full = 3 - int(loot.empty.size()), points = growth.points();
    std::string doing = heroDoing(hero, orders);
    if (!doing.empty() && doing[0] >= 'a' && doing[0] <= 'z') doing[0] = char(doing[0] - 'a' + 'A');
    hud.info = fuhgame::hud::HudInfo{alive ? "hero" : "fallen", tr("hero.level", {{"level", growth.level()}}), doing, std::clamp(hero.health / stats.health, 0.f, 1.f),
                                     std::to_string(int(std::ceil(std::max(0.f, hero.health)))) + "/" + std::to_string(int(stats.health)), growth.progress()};
    {
        if (!dungeon) {
            HudButton chests{"chests", "chest", tr("loot.go")};
            chests.badge = std::to_string(full);
            chests.enabled = alive && day && full > 0;
            hud.actions.push_back(std::move(chests));
        }
        for (int place = 0; place < abilityPlaces; ++place) { // die Leiste, wie der Spieler sie belegt hat
            const int i = growth.places[std::size_t(place)];
            if (i < 0 || !growth.knows(HeroAbility(i))) continue;
            const auto& kind = abilityKinds[std::size_t(i)];
            const auto which = HeroAbility(i);
            const float left = growth.left[std::size_t(i)], active = growth.active[std::size_t(i)];
            HudButton card{kind.id, kind.id, kind.name, std::to_string(place + 1)};
            card.enabled = alive;
            card.chosen = active > 0.f;
            if (left > 0.f) card.wait = left / growth.wait(which), card.badge = std::to_string(int(std::ceil(active > 0.f ? active : left)));
            hud.actions.push_back(std::move(card));
        }
        // Können geht vor: Wer viel gelernt hat, geht mit einem Klick auf den Boden zurück.
        if (!dungeon && hud.actions.size() < fuhgame::hud::HudStyle::mostCards) hud.actions.push_back({"home", "home", tr("hero.home"), "", {}, "", alive});
        if (hud.actions.size() < fuhgame::hud::HudStyle::mostCards) hud.actions.push_back({"halt", "halt", tr("hero.halt"), "", {}, "", alive});
    }
    hud.corner.push_back({"hero-skills", "star", tr("aspect.button") + (points > 0 ? " +" + std::to_string(points) : ""), "K"});
    hud.corner.back().chosen = points > 0;
    const auto fresh = std::count_if(growth.bag.begin(), growth.bag.end(), [](const GearItem& piece) { return piece.fresh; }) + std::count_if(growth.worn.begin(), growth.worn.end(), [](const GearItem& piece) { return piece && piece.fresh; });
    hud.corner.push_back({"gear", "item-pouch", tr("gear.title") + (fresh > 0 ? " +" + std::to_string(fresh) : ""), "I"});
    hud.corner.back().chosen = fresh > 0;
    const auto lairs = hudState<Lairs>(registry);
    const int open = int(std::count_if(lairs.places.begin(), lairs.places.end(), [](const auto& place) { return !place.looted; }));
    if (!dungeon) hud.counters.push_back({"", double(full), {{0, "chest"}}, ""});
    hud.counters.push_back({"", double(open), {{0, "grave"}}, ""});
    if (!growth.message.empty()) hud.notes.push_back(growth.message);
}

/// Links oben, in beiden Betriebsarten: Wut mit den drei Superkräften, laufende und liegende Boni.
inline void rageHud(const fuhgame::entity::Registry& registry, GameHud& hud) {
    const Rage rage = hudState<Rage>(registry);
    if (!rage.on) return;
    const auto whole = [](float seconds) { return std::to_string(int(std::ceil(seconds))) + " s"; };
    if (rage.value > 0.f || rage.power >= 0 || currentClock(registry).phase != Phase::Day) {
        fuhgame::hud::HudMeter meter;
        meter.picture = rage.power >= 0 ? std::string("power-") + powerKinds[std::size_t(rage.power)].id : "rage";
        meter.tint = fuhgl::math::Vec3{.92f, .30f, .14f};
        if (rage.power >= 0) {
            meter.title = powerKinds[std::size_t(rage.power)].name;
            meter.value = std::clamp(rage.left / powerValues[std::size_t(rage.power)].seconds, 0.f, .99f);
        } else {
            meter.title = tr(rage.full() ? "rage.full" : rage.series >= seriesStep ? "rage.series" : "stat.rage", {{"count", rage.series}});
            meter.value = rage.share();
            meter.text = std::to_string(int(rage.value)) + "/" + std::to_string(int(rageNeed));
            if (rage.full())
                for (int i = 0; i < powerCount; ++i) {
                    const auto& kind = powerKinds[std::size_t(i)];
                    HudButton button{std::string("power-") + kind.id, std::string("power-") + kind.id, kind.name, i == rage.chosen ? "Y" : ""};
                    button.chosen = i == rage.chosen;
                    meter.buttons.push_back(std::move(button));
                }
        }
        hud.meters.push_back(std::move(meter));
    }
    sitesHud(registry, hud);
    if (rage.doubled > 0.f) hud.meters.push_back({"bonus-double", bonusKinds[DoubleDamage].name, whole(rage.doubled), std::min(.99f, rage.doubled / doubleSeconds), fuhgl::math::Vec3{.98f, .62f, .12f}, {}});
    if (rage.frost > 0.f) hud.meters.push_back({"bonus-frost", bonusKinds[FrostForAll].name, whole(rage.frost), std::min(.99f, rage.frost / frostSeconds), fuhgl::math::Vec3{.36f, .70f, .98f}, {}});
    const fuhgame::runtime::Pickup* oldest = nullptr;
    registry.each<fuhgame::runtime::Pickup>([&](fuhgame::entity::Entity, const fuhgame::runtime::Pickup& pickup) { if (!oldest || pickup.age > oldest->age) oldest = &pickup; });
    if (oldest) {
        std::string name = tr("bonus.any");
        for (const auto& kind : bonusKinds) if (oldest->id == kind.id) name = kind.name;
        const float left = oldest->seconds - oldest->age;
        fuhgame::hud::HudMeter meter{oldest->model, name, tr("bonus.left", {{"time", whole(left)}}), std::clamp(left / oldest->seconds, 0.f, .99f), fuhgl::math::Vec3{.46f, .74f, .34f}, {}};
        meter.buttons.push_back({"fetch", "hero", tr("bonus.fetch"), "", {}, "", hudState<fuhgame::runtime::Hero>(registry).health > 0.f});
        hud.meters.push_back(std::move(meter));
    }
    if (!rage.message.empty()) hud.notes.push_back(rage.message);
}

/// Kleine Karte unten rechts: nur was jemand sieht, und was gerade angegriffen wird (minimap.hpp).
inline void miniMapHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    using namespace fuhgame;
    using Shape = hud::HudMap::Shape;
    const auto state = hudState<MiniMap>(registry);
    if (state.size == 0) { hud.corner.insert(hud.corner.begin(), {"minimap", "map", tr("hud.minimap")}); return; }
    hud::HudMap map;
    map.side = state.size == 2 ? 220.f : 128.f;
    map.button = {"minimap", "map", tr("hud.minimap")};
    map.fit = {"base", horde::start};
    if (const auto* side = sideHere()) map.fit.push_back(side->from);
    const auto alarm = [&](const std::string& at) { return state.alarm.count(at) > 0; };
    const fuhgl::math::Vec3 danger{.98f, .30f, .16f}, own{.30f, .62f, .95f};
    const auto walls = hudState<Walls>(registry);
    for (const auto& [id, stage] : walls.stage)
        if ((stage > 0 && !isDitch(id)) || alarm(id)) map.marks.push_back({id, {}, alarm(id) ? danger : fuhgl::math::Vec3{.48f, .40f, .34f}, 4.f, Shape::Square, 0.f, 0.f, false, alarm(id)});
    // Untote: nur, wen ein Turm, die Basis oder Wilma sieht. Anführer und Belagerer fallen auf.
    registry.each<runtime::Lookout>([&](entity::Entity, const runtime::Lookout& lookout) {
        for (const auto& foe : lookout.seen) {
            if (foe.id.rfind("wave-", 0) != 0) continue;
            const auto& type = enemyByName(foe.id);
            const bool leader = isLeader(type), heavy = &type == &siegeType || &type == &ramType || &type == &tankType;
            map.marks.push_back({"", foe.feet, leader ? fuhgl::math::Vec3{.70f, .26f, .86f} : heavy ? fuhgl::math::Vec3{.95f, .52f, .12f} : fuhgl::math::Vec3{.84f, .16f, .12f},
                                 leader ? 9.f : heavy ? 6.f : 3.6f, Shape::Dot, 0.f, 0.f, true, false});
        }
    });
    const auto towers = hudState<BuildSelection>(registry);
    for (const auto& [id, tower] : towers.built) {
        const bool building = underWork(registry, id);
        map.marks.push_back({id, {}, alarm(id) ? danger : building ? fuhgl::math::Vec3{.80f, .70f, .50f} : own, 6.5f, Shape::Square, 0.f, building ? 12.f : MiniMap::folkSight * levelOf(tower.type, tower.level, tower.path).range, false, alarm(id)});
    }
    map.marks.push_back({"base", {}, alarm("base") ? danger : fuhgl::math::Vec3{.98f, .80f, .26f}, 9.f, Shape::Square, 0.f, MiniMap::baseSight, false, alarm("base")});
    const auto hero = hudState<runtime::Hero>(registry);
    if (hero.placed) {
        const bool lying = hero.health <= 0.f, weak = !lying && hero.health < .35f * currentStats(currentGrowth(registry)).health && currentClock(registry).phase != Phase::Day;
        map.marks.push_back({"", hero.feet, lying ? fuhgl::math::Vec3{.55f, .55f, .55f} : weak ? danger : fuhgl::math::Vec3{.36f, .84f, .38f}, 7.5f, lying ? Shape::Dot : Shape::Arrow, hero.yaw, lying ? 0.f : MiniMap::heroSight, false, weak});
    }
    hud.map = std::move(map);
}

inline GameHud gameHud(const fuhgame::entity::Registry& registry) {
    GameHud hud;
    hud.style = comicStyle();
    hud.damageNumbers = true;
    const Clock clock = currentClock(registry);
    const auto waves = hudState<Waves>(registry);
    const bool dungeon = currentLevel(registry).dungeon, building = clock.build && !dungeon;
    if (building) buildHud(registry, hud);
    else heroHud(registry, hud);
    hud.accent = building ? fuhgl::math::Vec3{1.f, .68f, .22f} : fuhgl::math::Vec3{.42f, .70f, .98f};
    if (!dungeon) {
        hud.modes = {{"mode-build", "hammer", tr("hud.build"), "B"}, {"mode-hero", "sword", "Wilma", "H"}};
        hud.modes[0].chosen = building;
        hud.modes[1].chosen = !building;
    }
    hud.stocks = {{"game.gold", 0, {{0, "gold-1"}, {50, "gold-2"}, {200, "gold-3"}}, ""}, {"game.wood", 0, {{0, "wood-1"}, {10, "wood-2"}, {30, "wood-3"}}, ""},
                  {"game.stone", 0, {{0, "stone-1"}, {10, "stone-2"}, {30, "stone-3"}}, ""}, {"game.iron", 0, {{0, "iron-1"}, {5, "iron-2"}, {15, "iron-3"}}, ""}};
    const auto towers = hudState<BuildSelection>(registry);
    if (building && clock.phase != Phase::Day && std::any_of(towers.built.begin(), towers.built.end(), [](const auto& slot) { return slot.second.type == magicTower; }))
        hud.counters.back() = {"", std::floor(double(towers.mana)), {{0, "mana"}}, ""}; // nachts wichtiger als die Zahl der Mauern
    if (building) hud.counters.push_back({"game.skillpoints", 0, {{0, "star"}}, ""}), hud.counters.push_back({kitVariable, 0, {{0, "kit"}}, ""});
    if (!dungeon) hud.counters.push_back({"", double(waves.lives), {{0, "heart"}}, ""});

    // Uhr: am Tag die Zeit bis zur Dämmerung, nachts die besiegten Gegner.
    const char* skies[weatherCount] = {"sun", "cloudy", "overcast", "rain", "storm", "fog"};
    const auto weather = currentWeather(clock);
    const int horde = waveSize(clock.day);
    fuhgame::hud::HudClock face;
    face.picture = clock.phase == Phase::Night && weather == WeatherKind::Sunny ? "moon" : skies[int(weather)];
    face.title = tr(clock.phase == Phase::Night ? "clock.night" : "clock.day", {{"day", clock.day}});
    if (clock.phase == Phase::Day) {
        face.text = tr("clock.hour", {{"hour", int(clock.hour) % 24}}) + (dungeon && !onTheWay(registry) ? ", " + cellars[std::size_t(std::max(0, cellarOf(currentLevel(registry).id)))].name.str() : std::string());
        face.progress = float(std::clamp(1.0 - clock.time / daySeconds, 0.0, 1.0));
    } else if (clock.phase == Phase::Dusk) {
        face.text = tr("tutorial.fight");
        face.progress = 0.f;
    } else {
        const int left = std::max(0, waves.alive()); // auch herbeigerufene und herübergeworfene
        face.text = trn("clock.undead", left);
        face.progress = horde > 0 ? 1.f - float(std::min(left, horde)) / float(horde) : 0.f;
    }
    const bool resting = heldHere(registry);
    if (const int way = wayOf(currentLevel(registry).id); way >= 0) face.picture = "cave", face.title = ways[std::size_t(way)].name, face.text = tr("clock.stands"), face.progress = -1.f;
    if (resting) face.title = places[std::size_t(placeOf(currentLevel(registry).id))].name, face.text = tr("clock.held"), face.progress = 1.f;
    hud.clock = std::move(face);
    if (!dungeon) {
        if (building) hud.corner.push_back({"skills", "star", tr("hud.skills"), "K"});
        if (clock.phase == Phase::Day) hud.corner.push_back({"map", "map", tr("hud.map"), "M"});
        if (clock.phase == Phase::Day && !resting) hud.corner.push_back({"night", "moon", tr("hud.night"), "N"});
        if (clock.phase == Phase::Day && clock.time < 20.0 && !resting && sideShare(clock.day) > 0.f) hud.notes.push_back(tr("side.tonight"));
        // Mauer, König und Turm: was nachts am dringendsten ist.
        const auto walls = hudState<Walls>(registry);
        if (waves.king >= 0.f) hud.warning = leaderName(*waves.leader).str() + ": " + std::to_string(int(std::ceil(100.f * waves.kingShare()))) + " %";
        else if (sideShare(clock.day) > 0.f && (clock.phase == Phase::Dusk || (clock.phase == Phase::Night && clock.time < 6.0))) hud.warning = tr("warn.side");
        else if (waves.sieges > 0 && clock.phase == Phase::Night && std::fmod(waves.time, 8.0) < 4.0) hud.warning = tr("warn.siege"); // im Wechsel mit dem Angriff
        else if (!walls.attacked.empty())
            hud.warning = tr(walls.stage.at(walls.attacked) <= 0 ? "warn.breach" : isGate(walls.attacked) ? "warn.gate" : "warn.wall", {{"number", numberOf(walls.attacked)}});
        else if (!towers.attacked.empty()) hud.warning = tr(towers.attackedHealth > 0.f ? "warn.tower" : "warn.tower-lost", {{"number", towerNumber(towers.attacked)}});
    }
    if (onTutorial(registry)) { // nur zeigen, was es hier gibt
        const int step = hudState<Tutorial>(registry).step;
        const auto& text = tutorialText(step);
        hud.guide = fuhgame::hud::HudGuide{text.picture, text.title, text.text, step, int(Tutorial::Count) - 1};
        hud.counters.assign(1, {"", double(waves.lives), {{0, "heart"}}, ""});
        hud.corner.insert(hud.corner.begin(), {"tutorial-skip", "follow", tr("story.skip")});
        if (step != Tutorial::Night) hud.corner.erase(std::remove_if(hud.corner.begin(), hud.corner.end(), [](const HudButton& button) { return button.id == "night"; }), hud.corner.end());
        hud.corner.erase(std::remove_if(hud.corner.begin(), hud.corner.end(), [](const HudButton& button) { return button.id == "map"; }), hud.corner.end());
    }
    if (!dungeon) rageHud(registry, hud);
    if (!dungeon && !onTutorial(registry)) miniMapHud(registry, hud);
    if (onLand(registry)) landHud(registry, hud);
    if (!dungeon) journeyHud(registry, hud);
    storyHud(registry, hud);
    endlessHud(registry, hud);
    questHud(registry, hud);
    if (!building && !hud.board) aspectHud(registry, hud), inventoryHud(registry, hud);
    const auto lairs = hudState<Lairs>(registry);
    if (const auto near = lairFight(registry); !near.empty()) hud.warning = near;
    if (const auto plans = hudState<Plans>(registry); !plans.message.empty()) hud.notes.push_back(plans.message + "!");
    for (const auto& note : {hudState<Loot>(registry).message, lairs.message})
        if (!note.empty() && !(dungeon && note == hudState<Loot>(registry).message)) hud.notes.push_back(note);
    return hud;
}

} // namespace towerdefense
