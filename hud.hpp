// Gezeichnete Anzeige (hud::GameHud) mit zwei Betriebsarten: Bauen (Türme, Mauern, Fallen, Skills) und Held.
// Umschalten: Reiter unten links, Tasten B und H, oder von selbst durch einen Klick auf Bauplatz, Kiste, Grab. Die Bilder malt hudart.hpp.
#pragma once

#include "aspects.hpp"
#include "daycycle.hpp"
#include "fire.hpp"
#include "hudart.hpp"
#include "held.hpp"
#include "journeymap.hpp"
#include "lairs.hpp"
#include "loot.hpp"
#include "placing.hpp"
#include "powers.hpp"
#include "skills.hpp"
#include "slots.hpp"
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

inline std::string shortNumber(float value) { // "2,5", "3"
    const int tenths = int(std::lround(value * 10.f));
    return std::to_string(tenths / 10) + (tenths % 10 ? "," + std::to_string(tenths % 10) : "");
}
inline std::string towerValues(int type, int level, int path, const Skills& skills) {
    const auto values = withSkills(type, levelOf(type, level, path), skills);
    std::string text = (values.crew > 1 ? std::to_string(values.crew) + " Schützen, je " : std::string()) + (values.crew > 1 ? "" : "Schaden ") + shortNumber(values.damage) + " alle " + shortNumber(values.interval) + " s, Reichweite " + shortNumber(values.range) + " m";
    if (values.slow > 0.f) text += ", bremst";
    if (values.splash > 0.f) text += ", trifft Gruppen";
    if (values.pierce > 0) text += ", durchschlägt " + std::to_string(values.pierce);
    if (values.pieces > 0) text += ", " + std::to_string(values.pieces) + " Brocken";
    if (values.fireSeconds > 0.f) text += ", Boden brennt " + shortNumber(values.fireSeconds) + " s";
    if (values.mana > 0.f) text += ", " + shortNumber(values.mana) + " Mana";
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
    return style;
}

inline void buildHud(const fuhgame::entity::Registry& registry, GameHud& hud) {
    const Clock clock = currentClock(registry);
    const bool day = clock.phase == Phase::Day;
    const auto towers = hudState<BuildSelection>(registry);
    const auto walls = hudState<Walls>(registry);
    const auto traps = hudState<Traps>(registry);
    const auto tree = hudState<SkillTree>(registry);
    const std::string onlyByDay = "Bauen geht nur am Tag";
    fuhgame::hud::HudInfo info{"hammer", "Baumeister", "Karte wählen, dann auf den Boden klicken.", -1.f, ""};

    const auto places = hudState<FreePlaces>(registry);
    const auto towerCards = [&](bool placeChosen) {
        for (int type = 0; type < int(towerTypes.size()); ++type) {
            HudButton card{"tower-" + std::to_string(type), towerTypes[std::size_t(type)].id, towerTypes[std::size_t(type)].name};
            card.cost = goldCost(towerPrice(type, int(towers.built.size())));
            card.enabled = int(towers.built.size()) < mostTowers();
            card.chosen = !placeChosen && type == places.tower;
            hud.actions.push_back(std::move(card));
        }
    };
    if (tree.shown >= 0) {
        info = {"star", "Skillbaum", tree.message + "Gilt für alle Türme. " + std::string(skillNames[std::size_t(tree.shown)]) + ": " +
                    (tree.learned[std::size_t(tree.shown)] < skillLevels ? skillEffect(tree.shown, tree.learned[std::size_t(tree.shown)] + 1) : "fertig gelernt"), -1.f, ""};
        for (int branch = 0; branch < skillBranches; ++branch) {
            const int level = tree.learned[std::size_t(branch)];
            HudButton card{"skill-" + std::to_string(branch), "skill-" + std::to_string(branch), skillNames[std::size_t(branch)]};
            card.badge = std::to_string(level) + "/" + std::to_string(skillLevels);
            card.chosen = branch == tree.shown;
            if (level < skillLevels) card.cost = {{"game.skillpoints", "star", double(skillCost[std::size_t(level)])}};
            hud.actions.push_back(std::move(card));
        }
        hud.actions.push_back({"skills", "close", "Schließen"});
    } else if (!towers.slot.empty()) {
        const std::string number = towerNumber(towers.slot);
        const auto found = towers.built.find(towers.slot);
        if (found == towers.built.end()) {
            info = {"plot", "Bauplatz " + number, "Wähle einen Turm, er wird sofort gebaut.", -1.f, ""};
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
                    if (card.enabled) card.cost = price(path.levels[0]);
                    hud.actions.push_back(std::move(card));
                    hud.details.push_back(std::string(path.name) + ": " + path.text);
                    hud.details.push_back(plans.has(path.id) ? "   " + towerValues(found->second.type, level + 1, i, towers.skills) : std::string("   Bauplan fehlt, er liegt hier: ") + planPlace(path.id));
                }
            } else {
                const bool more = level + 1 < topLevel(found->second.type);
                HudButton card{"upgrade", "up", more ? "Stufe " + std::to_string(level + 2) : "Voll ausgebaut"};
                card.enabled = more;
                if (more) card.cost = price(levelOf(found->second.type, level + 1, way));
                hud.actions.push_back(std::move(card));
            }
            hud.actions.push_back({"remove", "close", "Abreißen"});
            hud.actions.back().enabled = day;
        }
    } else if (!walls.selected.empty()) {
        const auto& id = walls.selected;
        const int stage = walls.stage.at(id);
        const auto& now = stageOf(id, stage);
        const auto picture = [&](int at) { return at == 0 ? std::string("plot") : std::string(stageOf(id, at).model); };
        info = {walls.open.count(id) ? "gate-open" : picture(stage), (isDitch(id) ? "Graben " : isGate(id) ? "Tor " : "Mauer ") + std::to_string(numberOf(id)),
                stage == 0 ? "Noch nichts gebaut." : std::string(now.name) + (stage + 1 >= stageCount(id) ? ", fertig ausgebaut" : ""), -1.f, ""};
        if (now.health > 0.f) info.bar = walls.health.at(id) / now.health, info.barText = std::to_string(percent(walls, id)) + " %";
        if (!day) info.text = onlyByDay;
        if (std::string(now.model) == oilDitch) {
            Fires fires;
            registry.each<Fires>([&](fuhgame::entity::Entity, const Fires& value) { fires = value; });
            const bool burnt = fires.burnt.count(id) > 0;
            info.text = burnt ? "Ausgebrannt. Über Tag wird Öl nachgefüllt." : day ? "Voll Öl. Zünde ihn nachts an, wenn die Horde daneben steht." : "Voll Öl. Zünde an, wenn die Horde daneben steht!";
            HudButton card{"section", "fire", "Anzünden!"};
            card.enabled = !day && !burnt;
            hud.actions.push_back(std::move(card));
        }
        if (stage > 0 && walls.health.at(id) < now.health) {
            HudButton card{"section", "hammer", "Reparieren"};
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
            HudButton card{"row", picture(stage + 1), "Ganze Reihe"};
            card.badge = std::to_string(many);
            card.cost = hudCost({cost.wood * many, cost.stone * many, cost.iron * many});
            hud.actions.push_back(std::move(card));
        }
        if (stage > 0) {
            HudButton card{"remove", "close", "Abreißen"};
            card.enabled = day;
            hud.actions.push_back(std::move(card));
        }
        if (isGate(id) && stage > 0) hud.actions.push_back({"gates", walls.open.count(id) ? "gate" : "gate-open", walls.open.count(id) ? "Schließen" : "Öffnen", "T"});
    } else if (!traps.selected.empty()) {
        const auto& kind = *trapKind(traps.selected);
        const bool armed = traps.armed.count(traps.selected) > 0;
        const auto winding = traps.winding.find(traps.selected);
        info = {kind.id, trapName(traps.selected), armed ? "Scharf. Auslösen, wenn die Horde davor steht." : day ? "Noch leer." : onlyByDay, -1.f, ""};
        if (winding != traps.winding.end()) info.text = "Wird aufgezogen, noch " + std::to_string(int(std::ceil(winding->second))) + " s";
        HudButton card{"trap", armed ? "fire" : kind.id, armed ? "Auslösen!" : "Aufstellen"};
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
            const char* names[3] = {"Türme", "Fallen", "Mauern"};
            const char* pictures[3] = {"tower", "boulder", "stone-wall"};
            for (int group = 0; group < 3; ++group)
                if (group != places.group) hud.actions.push_back({"group-" + std::to_string(group), pictures[group], names[group]});
        }
        if (places.line >= 0) {
            const auto& kind = lineKinds[places.line];
            const auto& cost = firstStage(kind).cost;
            info = {firstStage(kind).model, std::string(kind.name) + " ziehen", "", -1.f, ""};
            if (!places.started) info.text = kind.one ? "Klicke auf Anfang und Richtung, oder auf ein gezogenes Mauerstück." : "Klicke auf den Anfang, dann auf das Ende.";
            else info.text = places.shown == 0 ? "Hier passt nichts." : std::to_string(places.shown) + (places.shown == 1 ? " Stück: " : " Stücke: ") +
                             costText({cost.wood * places.shown, cost.stone * places.shown, cost.iron * places.shown}) + ". Nächster Klick baut.";
            if (places.started) hud.actions.push_back({"place-turn", "turn", "Wenden", "R"});
            hud.actions.push_back({"place-stop", "close", "Fertig"});
        } else if (places.active()) {
            const bool turns = places.trap >= 0 && std::string(trapKinds[std::size_t(places.trap)].id) != "barrel";
            info = places.tower >= 0 ? fuhgame::hud::HudInfo{towerTypes[std::size_t(places.tower)].id, std::string(towerTypes[std::size_t(places.tower)].name) + " setzen", "", -1.f, ""}
                                     : fuhgame::hud::HudInfo{trapKinds[std::size_t(places.trap)].id, std::string(trapKinds[std::size_t(places.trap)].name) + " setzen", "", -1.f, ""};
            info.text = std::string("Klicke auf den Boden. Grün passt, Rot nicht.") + (turns ? " R dreht." : "");
            if (turns) hud.actions.push_back({"place-turn", "turn", "Drehen", "R"});
            hud.actions.push_back({"place-stop", "close", "Abbrechen"});
        } else if (std::any_of(walls.stage.begin(), walls.stage.end(), [](const auto& wall) { return isGate(wall.first) && wall.second > 0; }))
            hud.actions.push_back({"gates", walls.open.empty() ? "gate-open" : "gate", walls.open.empty() ? "Tore auf" : "Tore zu", "T"});
    }
    hud.info = std::move(info);
    HudStock tower{"", double(towers.built.size()), {{0, "tower"}}, "/" + std::to_string(mostTowers())};
    int built = 0;
    for (const auto& [id, stage] : walls.stage) built += stage > 0;
    HudStock wall{"", double(built), {{0, "stone-wall"}}, "/" + std::to_string(sectionIds().size() + std::size_t(moreSections))};
    hud.counters = {std::move(tower), std::move(wall)};
    if (places.active() && !places.message.empty() && startsWith(places.message, {"Hier", "Mehr"})) hud.notes.push_back(places.message + "!");
    if (towers.message == "Zu wenig Gold") hud.notes.push_back("Das reicht noch nicht!");
    if (startsWith(towers.message, {"Bauplan fehlt"})) hud.notes.push_back(towers.message);
    if (walls.message == "Zu wenig Material" || traps.message == "Zu wenig Material") hud.notes.push_back("Zu wenig Material!");
}

/// Farbe je Seltenheit: grau, blau, violett, gold.
inline fuhgl::math::Vec3 rarityColour(int rarity) {
    constexpr float colours[rarities][3] = {{.62f, .60f, .56f}, {.24f, .50f, .88f}, {.66f, .36f, .90f}, {.98f, .66f, .10f}};
    const auto& c = colours[std::size_t(rarity)];
    return {c[0], c[1], c[2]};
}
inline std::string gearPicture(const GearItem& piece) { return "gear-" + std::to_string(piece.slot); }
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
    hud.info = fuhgame::hud::HudInfo{alive ? "hero" : "fallen", "Wilma, Stufe " + std::to_string(growth.level()), doing, std::clamp(hero.health / stats.health, 0.f, 1.f),
                                     std::to_string(int(std::ceil(std::max(0.f, hero.health)))) + "/" + std::to_string(int(stats.health)), growth.progress()};
    if (growth.view == Growth::GearView) {
        hud.info->picture = growth.worn[WeaponGear] ? "gear-0" : "hero";
        hud.info->title = "Ausrüstung";
        hud.info->text = growth.bag.empty() ? "Die Tasche ist leer. Gräber, Höhle und Gruft bergen mehr." : "Karte anklicken: anlegen und tauschen.";
        hud.info->bar = -1.f;
        constexpr const char* places[gearSlots] = {"Waffe", "Rüstung", "Tasche"};
        for (int slot = 0; slot < gearSlots; ++slot) {
            const auto& piece = growth.worn[std::size_t(slot)];
            hud.details.push_back(std::string(places[slot]) + ": " + (piece ? std::string(piece.name()) + ", " + gearText(piece) : "nichts"));
        }
        for (std::size_t i = 0; i < growth.bag.size(); ++i) {
            const auto& piece = growth.bag[i];
            HudButton card{"wear-" + std::to_string(i), gearPicture(piece), piece.name()};
            card.tint = rarityColour(piece.rarity);
            const int better = gearWorth(piece) - gearWorth(growth.worn[std::size_t(piece.slot)]);
            card.badge = better > 0 ? "besser" : better < 0 ? "schwächer" : "gleich";
            hud.details.push_back(std::string("Karte ") + std::to_string(i + 1) + ": " + gearText(piece));
            hud.actions.push_back(std::move(card));
        }
        hud.actions.push_back({"gear", "close", "Schließen", "I"});
    } else {
        if (!dungeon) {
            HudButton chests{"chests", "chest", "Plündern"};
            chests.badge = std::to_string(full);
            chests.enabled = alive && day && full > 0;
            hud.actions.push_back(std::move(chests));
        }
        for (int i = 0; i < heroAbilities; ++i) { // nur, was sie kann
            const auto& kind = abilityKinds[std::size_t(i)];
            const auto which = HeroAbility(i);
            if (!growth.knows(which)) continue;
            const float left = growth.left[std::size_t(i)], active = growth.active[std::size_t(i)];
            HudButton card{kind.id, kind.id, kind.name, kind.key};
            card.enabled = alive;
            card.chosen = active > 0.f;
            if (left > 0.f) card.wait = left / growth.wait(which), card.badge = std::to_string(int(std::ceil(active > 0.f ? active : left)));
            hud.actions.push_back(std::move(card));
        }
        // Können geht vor: Wer viel gelernt hat, geht mit einem Klick auf den Boden zurück.
        if (!dungeon && hud.actions.size() < fuhgame::hud::HudStyle::mostCards) hud.actions.push_back({"home", "home", "Zur Basis", "", {}, "", alive});
        if (hud.actions.size() < fuhgame::hud::HudStyle::mostCards) hud.actions.push_back({"halt", "halt", "Halt!", "", {}, "", alive});
    }
    hud.corner.push_back({"hero-skills", "star", points > 0 ? "Aspekte +" + std::to_string(points) : "Aspekte", "K"});
    hud.corner.back().chosen = points > 0;
    hud.corner.push_back({"gear", "gear-2", "Ausrüstung", "I"});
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
            meter.title = rage.full() ? "Wähle eine Superkraft!" : rage.series >= seriesStep ? "Wut, Serie " + std::to_string(rage.series) + "!" : "Wut";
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
    if (rage.doubled > 0.f) hud.meters.push_back({"bonus-double", bonusKinds[DoubleDamage].name, whole(rage.doubled), std::min(.99f, rage.doubled / doubleSeconds), fuhgl::math::Vec3{.98f, .62f, .12f}, {}});
    if (rage.frost > 0.f) hud.meters.push_back({"bonus-frost", bonusKinds[FrostForAll].name, whole(rage.frost), std::min(.99f, rage.frost / frostSeconds), fuhgl::math::Vec3{.36f, .70f, .98f}, {}});
    const fuhgame::runtime::Pickup* oldest = nullptr;
    registry.each<fuhgame::runtime::Pickup>([&](fuhgame::entity::Entity, const fuhgame::runtime::Pickup& pickup) { if (!oldest || pickup.age > oldest->age) oldest = &pickup; });
    if (oldest) {
        std::string name = "Bonus";
        for (const auto& kind : bonusKinds) if (oldest->id == kind.id) name = kind.name;
        const float left = oldest->seconds - oldest->age;
        fuhgame::hud::HudMeter meter{oldest->model, name, "liegt noch " + whole(left), std::clamp(left / oldest->seconds, 0.f, .99f), fuhgl::math::Vec3{.46f, .74f, .34f}, {}};
        meter.buttons.push_back({"fetch", "hero", "Hol es, Wilma!", "", {}, "", hudState<fuhgame::runtime::Hero>(registry).health > 0.f});
        hud.meters.push_back(std::move(meter));
    }
    if (!rage.message.empty()) hud.notes.push_back(rage.message);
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
        hud.modes = {{"mode-build", "hammer", "Bauen", "B"}, {"mode-hero", "sword", "Wilma", "H"}};
        hud.modes[0].chosen = building;
        hud.modes[1].chosen = !building;
    }
    hud.stocks = {{"game.gold", 0, {{0, "gold-1"}, {50, "gold-2"}, {200, "gold-3"}}, ""}, {"game.wood", 0, {{0, "wood-1"}, {10, "wood-2"}, {30, "wood-3"}}, ""},
                  {"game.stone", 0, {{0, "stone-1"}, {10, "stone-2"}, {30, "stone-3"}}, ""}, {"game.iron", 0, {{0, "iron-1"}, {5, "iron-2"}, {15, "iron-3"}}, ""}};
    const auto towers = hudState<BuildSelection>(registry);
    if (building && clock.phase != Phase::Day && std::any_of(towers.built.begin(), towers.built.end(), [](const auto& slot) { return slot.second.type == magicTower; }))
        hud.counters.back() = {"", std::floor(double(towers.mana)), {{0, "mana"}}, ""}; // nachts wichtiger als die Zahl der Mauern
    if (building) hud.counters.push_back({"game.skillpoints", 0, {{0, "star"}}, ""});
    if (!dungeon) hud.counters.push_back({"", double(waves.lives), {{0, "heart"}}, ""});

    // Uhr: am Tag die Zeit bis zur Dämmerung, nachts die besiegten Gegner.
    const char* skies[weatherCount] = {"sun", "cloudy", "overcast", "rain", "storm"};
    const auto weather = currentWeather(clock);
    const int horde = waveSize(clock.day);
    fuhgame::hud::HudClock face;
    face.picture = clock.phase == Phase::Night && weather == WeatherKind::Sunny ? "moon" : skies[int(weather)];
    face.title = (clock.phase == Phase::Night ? "Nacht " : "Tag ") + std::to_string(clock.day);
    if (clock.phase == Phase::Day) {
        face.text = std::to_string(int(clock.hour) % 24) + " Uhr" + (dungeon && !onTheWay(registry) ? std::string(", ") + cellars[std::size_t(std::max(0, cellarOf(currentLevel(registry).id)))].name : std::string());
        face.progress = float(std::clamp(1.0 - clock.time / daySeconds, 0.0, 1.0));
    } else if (clock.phase == Phase::Dusk) {
        face.text = "Sie kommen!";
        face.progress = 0.f;
    } else {
        const int left = std::max(0, waves.alive()); // auch herbeigerufene und herübergeworfene
        face.text = "noch " + std::to_string(left) + (left == 1 ? " Untoter" : " Untote");
        face.progress = horde > 0 ? 1.f - float(std::min(left, horde)) / float(horde) : 0.f;
    }
    const bool resting = heldHere(registry);
    if (const int way = wayOf(currentLevel(registry).id); way >= 0) face.picture = "cave", face.title = ways[std::size_t(way)].name, face.text = "die Zeit steht", face.progress = -1.f;
    if (resting) face.title = places[std::size_t(placeOf(currentLevel(registry).id))].name, face.text = "ist gehalten", face.progress = 1.f;
    hud.clock = std::move(face);
    if (!dungeon) {
        if (building) hud.corner.push_back({"skills", "star", "Skills", "K"});
        if (clock.phase == Phase::Day) hud.corner.push_back({"map", "map", "Karte", "M"});
        if (clock.phase == Phase::Day && !resting) hud.corner.push_back({"night", "moon", "Nacht starten", "N"});
        // Mauer, König und Turm: was nachts am dringendsten ist.
        const auto walls = hudState<Walls>(registry);
        if (waves.king >= 0.f) hud.warning = "König: " + std::to_string(int(std::ceil(100.f * waves.king / (waves.tough * kingType.health)))) + " %";
        else if (waves.sieges > 0 && clock.phase == Phase::Night && std::fmod(waves.time, 8.0) < 4.0) hud.warning = "Zombie-Katapult! Schick Wilma hinaus"; // im Wechsel mit dem Angriff
        else if (!walls.attacked.empty())
            hud.warning = walls.stage.at(walls.attacked) > 0 ? "Angriff auf " + std::string(isGate(walls.attacked) ? "Tor " : "Mauer ") + std::to_string(numberOf(walls.attacked)) + "!" : "Durchbruch!";
        else if (!towers.attacked.empty()) hud.warning = "Turm " + towerNumber(towers.attacked) + (towers.attackedHealth > 0.f ? " wird beworfen!" : " zerstört!");
    }
    if (onTutorial(registry)) { // nur zeigen, was es hier gibt
        const int step = hudState<Tutorial>(registry).step;
        const auto& text = tutorialText(step);
        hud.guide = fuhgame::hud::HudGuide{text.picture, text.title, text.text, step, int(Tutorial::Count) - 1};
        hud.counters.assign(1, {"", double(waves.lives), {{0, "heart"}}, ""});
        hud.corner.insert(hud.corner.begin(), {"tutorial-skip", "follow", "Überspringen"});
        if (step != Tutorial::Night) hud.corner.erase(std::remove_if(hud.corner.begin(), hud.corner.end(), [](const HudButton& button) { return button.id == "night"; }), hud.corner.end());
        hud.corner.erase(std::remove_if(hud.corner.begin(), hud.corner.end(), [](const HudButton& button) { return button.id == "map"; }), hud.corner.end());
    }
    if (!dungeon) rageHud(registry, hud);
    if (!dungeon) journeyHud(registry, hud);
    if (!building && !hud.board) aspectHud(registry, hud);
    const auto lairs = hudState<Lairs>(registry);
    if (const auto near = lairText(registry); near.find("noch ") != std::string::npos) hud.warning = near;
    if (const auto plans = hudState<Plans>(registry); !plans.message.empty()) hud.notes.push_back(plans.message + "!");
    for (const auto& note : {hudState<Loot>(registry).message, lairs.message})
        if (!note.empty() && !(dungeon && note == hudState<Loot>(registry).message)) hud.notes.push_back(note);
    return hud;
}

} // namespace towerdefense
