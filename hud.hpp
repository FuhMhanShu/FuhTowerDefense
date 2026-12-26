// Gezeichnete Anzeige (hud::GameHud) mit zwei Betriebsarten: Bauen (Türme, Mauern, Fallen, Skills) und Held.
// Umschalten: Reiter unten links, Tasten B und H, oder von selbst durch einen Klick auf Bauplatz, Kiste, Grab. Die Bilder malt hudart.hpp.
#pragma once

#include "daycycle.hpp"
#include "hudart.hpp"
#include "held.hpp"
#include "lairs.hpp"
#include "loot.hpp"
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
inline std::string towerValues(int type, int level, const Skills& skills) {
    const auto values = withSkills(type, towerTypes[std::size_t(type)].levels[std::size_t(level)], skills);
    std::string text = "Schaden " + shortNumber(values.damage) + " alle " + shortNumber(values.interval) + " s, Reichweite " + shortNumber(values.range) + " m";
    if (values.slow > 0.f) text += ", bremst";
    if (values.splash > 0.f) text += ", trifft Gruppen";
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
    fuhgame::hud::HudInfo info{"hammer", "Baumeister", "Klicke auf einen Bauplatz, eine Mauer oder eine Falle.", -1.f, ""};

    const auto towerCards = [&](bool placeChosen) {
        for (int type = 0; type < int(towerTypes.size()); ++type) {
            HudButton card{"tower-" + std::to_string(type), towerTypes[std::size_t(type)].id, towerTypes[std::size_t(type)].name};
            card.cost = goldCost(towerTypes[std::size_t(type)].levels[0].cost);
            card.chosen = !placeChosen && type == towers.type;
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
        const std::string number = towers.slot.substr(towers.slot.size() - 1);
        const auto found = towers.built.find(towers.slot);
        if (found == towers.built.end()) {
            info = {"plot", "Bauplatz " + number, "Wähle einen Turm, er wird sofort gebaut.", -1.f, ""};
            towerCards(true);
        } else {
            const auto& type = towerTypes[std::size_t(found->second.type)];
            const int level = found->second.level;
            const float full = towerHealth[std::size_t(level)];
            info = {type.id, std::string(type.name) + ", Stufe " + std::to_string(level + 1), towerValues(found->second.type, level, towers.skills), found->second.health / full,
                    std::to_string(int(std::ceil(found->second.health))) + "/" + std::to_string(int(full))};
            HudButton card{"upgrade", "up", level + 1 < towerLevels ? "Stufe " + std::to_string(level + 2) : "Voll ausgebaut"};
            card.enabled = level + 1 < towerLevels;
            if (card.enabled) card.cost = goldCost(type.levels[std::size_t(level + 1)].cost);
            hud.actions.push_back(std::move(card));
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
        if (isGate(id) && stage > 0) hud.actions.push_back({"gates", walls.open.count(id) ? "gate" : "gate-open", walls.open.count(id) ? "Schließen" : "Öffnen", "T"});
    } else if (!traps.selected.empty()) {
        const auto& kind = *trapKind(traps.selected);
        const bool armed = traps.armed.count(traps.selected) > 0;
        const auto winding = traps.winding.find(traps.selected);
        info = {kind.id, trapName(traps.selected), armed ? "Scharf. Auslösen, wenn die Horde davor steht." : day ? "Noch leer." : onlyByDay, -1.f, ""};
        if (winding != traps.winding.end()) info.text = "Wird aufgezogen, noch " + std::to_string(int(std::ceil(winding->second))) + " s";
        HudButton card{"trap", armed ? "fire" : kind.id, armed ? "Auslösen!" : "Aufstellen"};
        card.enabled = armed ? winding == traps.winding.end() : day;
        if (!armed) card.cost = hudCost(kind.cost);
        hud.actions.push_back(std::move(card));
    } else {
        towerCards(false);
        if (std::any_of(walls.stage.begin(), walls.stage.end(), [](const auto& wall) { return isGate(wall.first) && wall.second > 0; }))
            hud.actions.push_back({"gates", walls.open.empty() ? "gate-open" : "gate", walls.open.empty() ? "Tore auf" : "Tore zu", "T"});
    }
    hud.info = std::move(info);
    HudStock tower{"", double(towers.built.size()), {{0, "tower"}}, "/" + std::to_string(towerSlots)};
    int built = 0;
    for (const auto& [id, stage] : walls.stage) built += stage > 0;
    HudStock wall{"", double(built), {{0, "stone-wall"}}, "/" + std::to_string(walls.stage.size())};
    hud.counters = {std::move(tower), std::move(wall)};
    if (towers.message == "Zu wenig Gold") hud.notes.push_back("Zu wenig Gold!");
    if (walls.message == "Zu wenig Material" || traps.message == "Zu wenig Material") hud.notes.push_back("Zu wenig Material!");
}

/// Farbe je Seltenheit: grau, blau, violett, gold.
inline fuhgl::math::Vec3 rarityColour(int rarity) {
    constexpr float colours[rarities][3] = {{.62f, .60f, .56f}, {.24f, .50f, .88f}, {.66f, .36f, .90f}, {.98f, .66f, .10f}};
    const auto& c = colours[std::size_t(rarity)];
    return {c[0], c[1], c[2]};
}
inline std::string gearPicture(const GearItem& piece) { return "gear-" + std::to_string(piece.slot); }
inline std::string heroSkillEffect(int branch, int level) {
    const auto at = std::size_t(level);
    if (branch == FighterSkill) return "+" + percent(skillDamage[at]) + " Schaden, +" + std::to_string(int(skillHealth[at])) + " Leben";
    if (branch == ScoutSkill) return "+" + percent(skillSpeed[at]) + " Tempo, +" + percent(skillRest[at]) + " Erholung";
    return "+" + percent(skillLoot[at]) + " Beute aus Kisten und Gräbern";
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
    hud.info = fuhgame::hud::HudInfo{alive ? "hero" : "fallen", "Wilma, Stufe " + std::to_string(growth.level()), doing, std::clamp(hero.health / stats.health, 0.f, 1.f),
                                     std::to_string(int(std::ceil(std::max(0.f, hero.health)))) + "/" + std::to_string(int(stats.health)), growth.progress()};
    if (growth.view == Growth::SkillView) {
        hud.info->picture = "star";
        hud.info->title = points > 0 ? std::to_string(points) + (points > 1 ? " Punkte frei" : " Punkt frei") : "Können";
        hud.info->text.clear();
        for (int branch = 0; branch < heroBranches; ++branch) {
            const int level = growth.learned[std::size_t(branch)];
            HudButton card{"learn-" + std::to_string(branch), "learn-" + std::to_string(branch), heroBranchNames[std::size_t(branch)]};
            card.badge = std::to_string(level) + "/" + std::to_string(heroSkillLevels);
            card.enabled = points > 0 && level < heroSkillLevels;
            hud.actions.push_back(std::move(card));
        }
        hud.info->bar = -1.f;
        for (int branch = 0; branch < heroBranches; ++branch) {
            const int level = growth.learned[std::size_t(branch)];
            hud.details.push_back(std::string(heroBranchNames[std::size_t(branch)]) + ": " + (level < heroSkillLevels ? heroSkillEffect(branch, level + 1) : "fertig gelernt"));
        }
        hud.info->text = points > 0 ? "Wähle einen Zweig." : "Jede Stufe bringt einen Punkt.";
        hud.actions.push_back({"hero-skills", "close", "Schließen", "K"});
    } else if (growth.view == Growth::GearView) {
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
        const auto ability = [&](const char* id, const char* name, const char* key, int from, float left, float wait) {
            const bool known = growth.level() >= from;
            HudButton card{id, id, known ? name : "Ab Stufe " + std::to_string(from), key};
            card.enabled = known && alive;
            if (known && left > 0.f) card.wait = left / wait, card.badge = std::to_string(int(std::ceil(left)));
            hud.actions.push_back(std::move(card));
        };
        if (!dungeon) {
            HudButton chests{"chests", "chest", "Plündern"};
            chests.badge = std::to_string(full);
            chests.enabled = alive && day && full > 0;
            hud.actions.push_back(std::move(chests));
            hud.actions.push_back({"home", "home", "Zur Basis", "", {}, "", alive});
        }
        hud.actions.push_back({"halt", "halt", "Halt!", "", {}, "", alive});
        ability("whirl", "Rundumschlag", "F", whirlLevel, growth.whirlLeft, whirlWait);
        ability("cry", growth.cryActive > 0.f ? "Kampfrausch!" : "Kriegsruf", "G", cryLevel, growth.cryLeft, cryWait);
        if (growth.cryActive > 0.f) hud.actions.back().chosen = true;
        hud.actions.push_back({"engine.follow", "follow", "Kamera folgt", "Tab"});
    }
    hud.corner.push_back({"hero-skills", "star", points > 0 ? "Können +" + std::to_string(points) : "Können", "K"});
    hud.corner.back().chosen = points > 0;
    hud.corner.push_back({"gear", "gear-2", "Ausrüstung", "I"});
    const auto lairs = hudState<Lairs>(registry);
    const int open = int(std::count_if(lairs.places.begin(), lairs.places.end(), [](const auto& place) { return !place.looted; }));
    if (!dungeon) hud.counters.push_back({"", double(full), {{0, "chest"}}, ""});
    hud.counters.push_back({"", double(open), {{0, "grave"}}, ""});
    if (!growth.message.empty()) hud.notes.push_back(growth.message);
}

inline GameHud gameHud(const fuhgame::entity::Registry& registry) {
    GameHud hud;
    hud.style = comicStyle();
    hud.damageNumbers = true;
    const Clock clock = currentClock(registry);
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
    hud.counters.push_back({"game.lives", 0, {{0, "heart"}}, ""});

    // Uhr: am Tag die Zeit bis zur Dämmerung, nachts die besiegten Gegner.
    const auto waves = hudState<Waves>(registry);
    const char* skies[weatherCount] = {"sun", "cloudy", "overcast", "rain", "storm"};
    const auto weather = currentWeather(clock);
    const int horde = waveSize(clock.day);
    fuhgame::hud::HudClock face;
    face.picture = clock.phase == Phase::Night && weather == WeatherKind::Sunny ? "moon" : skies[int(weather)];
    face.title = (clock.phase == Phase::Night ? "Nacht " : "Tag ") + std::to_string(clock.day);
    if (clock.phase == Phase::Day) {
        face.text = std::to_string(int(clock.hour) % 24) + " Uhr" + (dungeon ? ", Gruft" : "");
        face.progress = float(std::clamp(1.0 - clock.time / daySeconds, 0.0, 1.0));
    } else if (clock.phase == Phase::Dusk) {
        face.text = "Sie kommen!";
        face.progress = 0.f;
    } else {
        const int left = std::max(0, waves.alive()); // auch herbeigerufene und herübergeworfene
        face.text = "noch " + std::to_string(left) + (left == 1 ? " Untoter" : " Untote");
        face.progress = horde > 0 ? 1.f - float(std::min(left, horde)) / float(horde) : 0.f;
    }
    hud.clock = std::move(face);
    if (!dungeon) {
        if (building) hud.corner.push_back({"skills", "star", "Skills", "K"});
        if (clock.phase == Phase::Day) hud.corner.push_back({"night", "moon", "Nacht starten", "N"});
        // Mauer, König und Turm: was nachts am dringendsten ist.
        const auto walls = hudState<Walls>(registry);
        if (waves.king >= 0.f) hud.warning = "König: " + std::to_string(int(std::ceil(100.f * waves.king / kingType.health))) + " %";
        else if (waves.sieges > 0 && clock.phase == Phase::Night && std::fmod(waves.time, 8.0) < 4.0) hud.warning = "Zombie-Katapult! Schick Wilma hinaus"; // im Wechsel mit dem Angriff
        else if (!walls.attacked.empty())
            hud.warning = walls.stage.at(walls.attacked) > 0 ? "Angriff auf " + std::string(isGate(walls.attacked) ? "Tor " : "Mauer ") + std::to_string(numberOf(walls.attacked)) + "!" : "Durchbruch!";
        else if (!towers.attacked.empty()) hud.warning = "Turm " + towers.attacked.substr(towers.attacked.size() - 1) + (towers.attackedHealth > 0.f ? " wird beworfen!" : " zerstört!");
    }
    if (onTutorial(registry)) { // nur zeigen, was es hier gibt
        const int step = hudState<Tutorial>(registry).step;
        const auto& text = tutorialText(step);
        hud.guide = fuhgame::hud::HudGuide{text.picture, text.title, text.text, step, int(Tutorial::Count) - 1};
        hud.counters.assign(1, {"game.lives", 0, {{0, "heart"}}, ""});
        hud.corner.insert(hud.corner.begin(), {"tutorial-skip", "follow", "Überspringen"});
        if (step != Tutorial::Night) hud.corner.erase(std::remove_if(hud.corner.begin(), hud.corner.end(), [](const HudButton& button) { return button.id == "night"; }), hud.corner.end());
    }
    const auto lairs = hudState<Lairs>(registry);
    if (const auto near = lairText(registry); near.find("noch ") != std::string::npos) hud.warning = near;
    for (const auto& note : {hudState<Loot>(registry).message, lairs.message})
        if (!note.empty() && !(dungeon && note == hudState<Loot>(registry).message)) hud.notes.push_back(note);
    return hud;
}

} // namespace towerdefense
