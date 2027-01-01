// M5.6: Die Reisekarte als Tafel der Engine (hud::HudBoard) und das System, das Orte halten, verlieren und bereisen lässt.
// Taste M oder der Knopf „Karte“ öffnet sie am Tag; fällt ein Ort, öffnet sie sich von selbst.
#pragma once

#include "daycycle.hpp"
#include "journey.hpp"
#include "land.hpp"
#include "plans.hpp"
#include "slots.hpp"
#include "texts.hpp"
#include "walls.hpp"
#include "waves.hpp"

#include <fuhgame/hud/game_hud.hpp>

#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

inline std::string goodsText(int gold, const Materials& stock) {
    std::string text;
    for (const auto& [amount, name] : {std::pair{gold, "goods.gold"}, {stock.wood, "goods.wood"}, {stock.stone, "goods.stone"}, {stock.iron, "goods.iron"}})
        if (amount > 0) text += (text.empty() ? "+" : ", +") + tr(name, {{"count", amount}});
    return text;
}

inline fuhgame::project::NativeSystem journeySystem() {
    using namespace fuhgame;
    return {{"tower-defense.journey", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Journey>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                const std::string level = currentLevel(registry).id;
                if (onTutorial(registry) || endlessGame(registry) || placeOf(level) < 0) return;
                entity::Entity state{};
                bool found = false;
                registry.each<Journey>([&](entity::Entity entity, Journey&) { state = entity; found = true; });
                const auto pay = [&](int gold, const Materials& stock) {
                    for (const auto& [variable, amount] : {std::pair{"game.gold", gold}, {"game.wood", stock.wood}, {"game.stone", stock.stone}, {"game.iron", stock.iron}})
                        if (amount > 0) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{variable, double(amount)});
                };
                if (!found) {
                    Journey begin = kept<Journey>(registry, "journey");
                    begin.here = level;
                    begin.visited.insert(level);
                    if (begin.gift) {
                        begin.gift = false;
                        pay(arrivalGold, arrivalStock);
                        begin.message = tr("journey.pool", {{"place", places[std::size_t(placeOf(level))].name}, {"goods", goodsText(arrivalGold, arrivalStock)}});
                    }
                    state = registry.create();
                    if (land.gateOf(level)) registry.emplace<runtime::Prop>(registry.create(), runtime::Prop{"zombie-spawn#tafel", "way-out"}); // Wegweiser am Straßenende
                    registry.emplace<Journey>(state, std::move(begin));
                    return;
                }
                Journey& now = *registry.get<Journey>(state); // nichts hier legt weitere Reisen an, der Verweis bleibt gültig
                const Clock clock = currentClock(registry);
                Waves waves;
                registry.each<Waves>([&](entity::Entity, const Waves& value) { waves = value; });
                float health = 0.f;
                fuhgl::math::Vec3 feet{};
                registry.each<runtime::Hero>([&](entity::Entity, const runtime::Hero& hero) { health = hero.placed ? hero.health : 0.f, feet = hero.feet; });
                now.time += step.seconds;
                const Place& place = places[std::size_t(placeOf(level))];

                if (now.nights < 0) now.nights = waves.nights;
                if (waves.nights > now.nights && !now.calling) { // ein neuer Morgen
                    now.nights = waves.nights;
                    Supply all;
                    for (const auto& other : now.held) {
                        const int from = placeOf(other);
                        if (from < 0) continue;
                        const auto& sent = places[std::size_t(from)].supply;
                        all.gold += sent.gold;
                        all.stock.wood += sent.stock.wood;
                        all.stock.stone += sent.stock.stone;
                        all.stock.iron += sent.stock.iron;
                    }
                    if (!now.held.empty()) {
                        pay(all.gold, all.stock);
                        now.message = tr("journey.supply", {{"goods", goodsText(all.gold, all.stock)}});
                    }
                    if (waves.nights >= lastDay() && now.held.insert(level).second) {
                        noteFreed(now.held);
                        now.message = tr("place.held-now", {{"place", place.name}});
                        now.chosen.clear();
                        now.time = 0.0;
                    }
                }
                const bool held = now.held.count(level) > 0;
                if (held && !now.open && !storyOpen(registry) && !finaleHere(registry) && now.nights >= 0 && now.time >= 5.0 && now.time - step.seconds < 5.0 && !now.message.empty()) now.open = true; // wohin jetzt?
                if (waves.fallen && now.lost.insert(level).second) {
                    now.message = tr("place.fallen", {{"place", place.name}});
                    now.open = now.forced = true;
                    now.chosen = level;
                }

                const bool day = clock.phase == Phase::Day;
                if (now.open && !now.forced && (!day || health < now.health - .01f)) now.open = false; // Wilma wird angegriffen
                now.health = health;
                if (clock.pushed("map") && !now.forced) {
                    now.open = !now.open && day;
                    now.chosen.clear();
                    if (!day) now.message = tr("journey.only-day");
                }
                if (clock.pushed("walk") && day && health > 0.f && !now.forced && !now.leaving) // durchs Tor hinaus
                    if (const auto* gate = land.gateOf(level); gate && goLand(registry, *gate)) now.leaving = true;
                if (const auto* gate = land.gateOf(level); gate && day && health > 0.f && !now.forced && !now.leaving) { // oder einfach die Straße hinaus
                    now.exit = std::hypot(feet.x - gate->roadEnd.x, feet.z - gate->roadEnd.y);
                    if (now.road.crossed(now.exit) && goLand(registry, *gate)) now.leaving = true;
                } else now.exit = 1e9f;
                if (!now.open || now.leaving) return;
                if (now.chosen.empty()) { // der nächste Hilferuf, sonst hier
                    now.chosen = level;
                    if (held)
                        for (const auto& other : places)
                            if (const auto status = now.status(other.level); !other.level.empty() && (status == Journey::Called || status == Journey::Lost)) { now.chosen = other.level; break; }
                }
                for (const auto& other : places) if (clock.pushed("place-" + other.id)) now.chosen = other.id;
                for (std::size_t i = 0; i < ways.size(); ++i) {
                    const std::string& id = ways[i].level;
                    if (clock.pushed("way-" + id)) now.chosen = id;
                    // Von der Karte aus: hin und zurück; auf der Reise: Die Treppe führt ans Ziel.
                    if (clock.pushed("explore-" + id) && now.canExplore(int(i))) {
                        now.next = placeOf(now.chosen) >= 0 && now.status(now.chosen) != Journey::Waiting ? now.chosen : now.forced ? std::string() : level;
                        if (now.next.empty()) continue;
                        now.leaving = true;
                        registry.emplace<runtime::TravelRequest>(registry.create(), runtime::TravelRequest{id, "ankunft"});
                    }
                }
                if (now.leaving) return;
                if (clock.pushed("travel") && placeOf(now.chosen) >= 0 && now.status(now.chosen) != Journey::Waiting && (now.chosen != level || now.forced)) {
                    now.leaving = true;
                    registry.emplace<runtime::TravelRequest>(registry.create(), runtime::TravelRequest{now.chosen, "held"});
                }
            }};
}

/// Die Karte, dazu Meldungen und der Auftrag des Ortes in den ersten Sekunden eines Tages.
inline void journeyHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    const std::string level = currentLevel(registry).id;
    if (onTutorial(registry) || endlessGame(registry) || placeOf(level) < 0) return;
    const Journey now = currentJourney(registry);
    const Clock clock = currentClock(registry);
    Waves waves;
    registry.each<Waves>([&](fuhgame::entity::Entity, const Waves& value) { waves = value; });
    if (!now.message.empty()) hud.notes.push_back(now.message);
    if (now.road.armed && now.exit < 16.f) hud.notes.push_back(tr("journey.exit"));
    const Place& here = places[std::size_t(placeOf(level))];
    if (clock.phase == Phase::Day && now.time < 14.0 && waves.nights == 0 && !now.held.count(level))
        hud.guide = fuhgame::hud::HudGuide{"map", tr("journey.call", {{"place", here.name}}), here.call, waves.nights, lastDay()};
    if (clock.phase == Phase::Day && !now.forced && land.gateOf(level)) hud.corner.push_back({"walk", "learn-1", tr("journey.walk")});
    if (!now.open) return;

    using fuhgl::math::Vec3;
    const Vec3 colours[] = {{.72f, .69f, .64f}, {1.f, .72f, .20f}, {.45f, .76f, .34f}, {.88f, .26f, .20f}};
    fuhgame::hud::HudBoard board;
    board.title = tr("journey.title");
    board.picture = "reisekarte";
    std::size_t chosen = 0;
    for (std::size_t i = 0; i < places.size(); ++i) {
        const auto& place = places[i];
        const bool playable = !place.level.empty();
        const auto status = playable ? now.status(place.level) : Journey::Waiting;
        fuhgame::hud::HudBoard::Mark mark;
        mark.button.id = "place-" + place.id;
        mark.button.picture = place.picture;
        mark.button.title = place.name;
        mark.button.tint = colours[status];
        mark.button.chosen = now.chosen == place.id;
        if (mark.button.chosen) chosen = i;
        if (status == Journey::Called && place.level != level) mark.button.badge = "!";
        const auto* stop = land.gateOf(place.id);
        const auto pin = stop ? land.mapPin({stop->gateX, stop->gateZ}) : fuhgl::math::Vec2{place.x, place.y};
        mark.x = pin.x;
        mark.y = pin.y;
        mark.text = place.level == level ? tr("place.here") : status == Journey::Held ? tr("place.held") : status == Journey::Lost ? tr("place.lost") : status == Journey::Called ? tr("place.calls") : place.about.str();
        mark.left = place.left;
        board.marks.push_back(std::move(mark));
    }
    for (std::size_t i = 0; i < ways.size(); ++i) {
        const bool done = now.explored.count(ways[i].level) > 0;
        fuhgame::hud::HudBoard::Mark mark;
        mark.button.id = "way-" + ways[i].level;
        mark.button.picture = done ? "chest" : "cave";
        mark.button.title = ways[i].name;
        mark.button.tint = done ? colours[Journey::Held] : now.canExplore(int(i)) ? Vec3{.62f, .46f, .86f} : colours[Journey::Waiting];
        mark.button.chosen = now.chosen == ways[i].level;
        mark.x = ways[i].x;
        mark.y = ways[i].y;
        mark.text = done ? tr("way.done") : ways[i].about.str();
        mark.left = ways[i].left;
        board.marks.push_back(std::move(mark));
    }
    for (const auto& road : roads) board.links.push_back({"place-" + places[std::size_t(road[0])].id, "place-" + places[std::size_t(road[1])].id, false});
    const std::string at = "place-" + level, target = "place-" + places[chosen].id;
    if (at != target) board.links.push_back({at, target, true});

    if (const int way = wayOf(now.chosen); way >= 0) {
        const bool done = now.explored.count(now.chosen) > 0;
        board.links.back().to = "way-" + now.chosen;
        if (at == target) board.links.push_back({at, "way-" + now.chosen, true});
        board.info = fuhgame::hud::HudInfo{"cave", ways[std::size_t(way)].name, ways[std::size_t(way)].text, -1.f, ""};
        const bool open = now.canExplore(way);
        if (!done && !open) board.info->text += " " + tr("way.not-yet", {{"place", places.front().name}});
        board.details = {done ? tr("way.empty") : tr("way.chambers", {{"keeper", ways[std::size_t(way)].keeper.str()}}), tr("way.clock")};
        for (const auto& kind : planKinds) // was sich dort lohnt
            if (now.chosen == kind.level) board.details.push_back(tr(currentPlans(registry).has(kind.id) ? "plan.found" : "plan.there", {{"plan", planName(kind.id)}}));
        if (open && !now.forced && !now.leaving) {
            fuhgame::hud::HudButton go{"explore-" + now.chosen, "cave", tr("way.go")};
            go.chosen = true;
            board.buttons.push_back(std::move(go));
        }
        if (!now.forced) board.buttons.push_back({"map", "close", tr("common.close"), "M"});
        hud.board = std::move(board);
        return;
    }

    const auto& place = places[chosen];
    const bool playable = !place.level.empty(), isHere = playable && place.level == level;
    const auto status = playable ? now.status(place.level) : Journey::Waiting;
    // Ein Ort, in dem Wilma schon war, hat Nächte und Leben; die anderen beginnen von vorn.
    Waves there;
    if (isHere) there = waves;
    else if (const auto found = now.stored.find(place.level); found != now.stored.end() && found->second.contains("waves")) readKept(found->second.at("waves"), there);
    const std::string text = status == Journey::Held ? place.thanks.str() : status == Journey::Lost ? tr("place.lost-text")
                             : playable && status == Journey::Waiting ? place.finale && int(now.held.size()) >= place.needs ? tr("place.needs-bell") : place.needs == 1 ? tr("place.quiet-first", {{"place", places.front().name}}) : tr("place.quiet", {{"count", place.needs}}) : place.call.str();
    board.info = fuhgame::hud::HudInfo{place.picture, place.name, text, -1.f, ""};
    if (status == Journey::Called || status == Journey::Held) {
        board.info->bar = float(there.nights) / float(nightCount(place.level));
        board.info->barText = status == Journey::Held ? tr("place.held") : tr("place.nights", {{"night", there.nights}, {"all", nightCount(place.level)}});
    }
    if (playable && status != Journey::Waiting) {
        if (status == Journey::Called) board.details.push_back(tr("place.lives", {{"lives", there.lives}}));
        if (status != Journey::Held) {
            const int more = int(std::lround(100.f * (toughness(registry, 1) - 1.f)));
            board.details.push_back(tr(more > 0 ? "place.tougher" : "place.weak", {{"percent", more}}));
            if (!isHere && !now.visited.count(place.level)) board.details.push_back(tr("place.arrival", {{"goods", goodsText(arrivalGold, arrivalStock)}}));
        }
        const auto& sent = place.supply;
        board.details.push_back(tr(status == Journey::Held ? "place.sends" : "place.reward", {{"goods", goodsText(sent.gold, sent.stock)}}));
    }
    if (now.leaving) board.buttons.push_back({"wait", "map", tr("journey.leaving"), "", {}, "", false});
    else if (playable && (!isHere || now.forced)) {
        fuhgame::hud::HudButton go{"travel", status == Journey::Lost ? "sword" : "learn-1", tr(status == Journey::Lost ? "journey.retake" : "journey.go", {{"place", place.name}})};
        go.enabled = status != Journey::Waiting;
        go.chosen = go.enabled;
        board.buttons.push_back(std::move(go));
        if (status != Journey::Waiting)
            if (const auto between = waysBetween(now, level, place.level); !between.empty()) {
                const auto& way = ways[std::size_t(between.front())];
                board.buttons.push_back({"explore-" + way.level, "cave", tr("journey.via", {{"way", way.name.str()}})});
            }
    }
    if (!now.forced) board.buttons.push_back({"map", "close", tr("common.close"), "M"});
    hud.board = std::move(board);
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Für Protokoll, Tests und Editor.
inline std::string journeyText(const fuhgame::entity::Registry& registry) {
    const std::string level = currentLevel(registry).id;
    if (onTutorial(registry) || placeOf(level) < 0) return {};
    const Journey now = currentJourney(registry);
    if (!now.open) return now.message.empty() ? std::string() : "Reise: " + now.message;
    const int chosen = placeOf(now.chosen);
    return "Karte: " + (chosen < 0 ? now.chosen : std::string(places[std::size_t(chosen)].name)) + ", gehalten: " + std::to_string(now.held.size()) + (now.message.empty() ? "" : ", " + now.message);
}

} // namespace towerdefense
