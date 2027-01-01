// Freies Bauen. Mauern, Tore und Gräben: Anfang anklicken, die Vorschau wächst zur Maus, der zweite Klick baut.
// Türme und Fallen: Karte wählen, die Vorschau folgt der Maus, ein Klick auf den Boden stellt den Turm oder die Falle hin.
// Die vorbereiteten Plätze der Orte bleiben, freie bekommen die nächsten Nummern. Regeln: docs/concepts/freies-bauen.md.
#pragma once

#include "slots.hpp"
#include "texts.hpp"
#include "traps.hpp"
#include "walls.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/siting.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

struct Spot { float x = 0.f, y = 0.f, z = 0.f, turn = 0.f; };

/// Was sich ziehen lässt; gebaut wird immer die erste Stufe.
struct LineKind { const char* id; Word name; const char* prefix; bool one; };
constexpr LineKind lineKinds[]{{"wall", "section.fence", "wall-", false}, {"gate", "section.gate", "gate-", true}, {"ditch", "section.ditch", "ditch-", false}};
inline const WallStage& firstStage(const LineKind& kind) { return stageOf(std::string(kind.prefix) + std::to_string(wallCount + 1), 1); }

struct FreePlaces {
    std::map<std::string, Spot> spots; // Nummer hinter den vorbereiteten Plätzen, z. B. "tower-slot-6"
    int tower = -1;                    // Turmart, die gerade gesetzt wird
    int trap = -1;                     // oder Fallenart
    int line = -1;                     // oder Mauer, Tor, Graben (lineKinds)
    bool started = false;              // der Anfang der Mauer steht
    fuhgl::math::Vec3 from{};
    int shown = 0;                     // Stücke der Vorschau, die passen
    int group = 0;                     // Karten: 0 Türme, 1 Fallen, 2 Mauern
    float turn = 0.f;                  // Grad, für den Turm egal
    std::map<std::string, Spot> pending; // Plätze, für die bezahlt wird
    std::map<std::string, std::string> instead; // neues Tor -> Mauerstück, das es ersetzt
    std::string message;
    bool active() const { return tower >= 0 || trap >= 0 || line >= 0; }
    void stop() { tower = trap = line = -1; started = false; }
};

inline Json writeKept(const FreePlaces& places) {
    Json out = jsonObject();
    for (const auto& [id, spot] : places.spots) {
        Json one = jsonObject();
        one.obj["x"] = json(spot.x);
        one.obj["y"] = json(spot.y);
        one.obj["z"] = json(spot.z);
        one.obj["turn"] = json(spot.turn);
        out.obj[id] = std::move(one);
    }
    return out;
}
inline void readKept(const Json& from, FreePlaces& places) {
    if (!from.isObject()) return;
    for (const auto& [id, json] : from.obj) {
        if (!isTowerPlace(id) && !trapKind(id) && !isSection(id)) continue;
        Spot spot;
        readNumber(json, "x", spot.x);
        readNumber(json, "y", spot.y);
        readNumber(json, "z", spot.z);
        readNumber(json, "turn", spot.turn);
        places.spots[id] = spot;
    }
}

/// Die nächste freie Nummer hinter den vorbereiteten Plätzen.
inline std::string nextPlace(const FreePlaces& places, const std::string& prefix, int prepared) {
    int number = prepared + 1;
    while (places.spots.count(prefix + std::to_string(number)) || places.pending.count(prefix + std::to_string(number))) ++number;
    return prefix + std::to_string(number);
}

constexpr float placeTurn = 45.f; // Grad je Druck auf R

/// Abschnitte, die aneinanderstoßen und gleich weit gebaut sind: die ganze Reihe auf einmal ausbauen.
inline std::vector<std::string> rowOf(const FreePlaces& places, const Walls& walls, const std::string& id) {
    const auto alike = [&](const std::string& other) {
        const auto stage = walls.stage.find(other);
        return stage != walls.stage.end() && stage->second == walls.stage.at(id) && isGate(other) == isGate(id) && isDitch(other) == isDitch(id);
    };
    std::vector<std::string> row{id};
    if (!isFreeSection(id)) {
        for (const auto& other : sectionIds())
            if (other != id && alike(other) && (numberOf(other) - 1) / rowLength == (numberOf(id) - 1) / rowLength) row.push_back(other);
        return row;
    }
    const auto ends = [&](const Spot& spot) {
        const float turn = spot.turn * .01745329f, x = std::cos(turn) * sectionLength * .5f, z = -std::sin(turn) * sectionLength * .5f;
        return std::array<std::array<float, 2>, 2>{{{spot.x + x, spot.z + z}, {spot.x - x, spot.z - z}}};
    };
    for (std::size_t i = 0; i < row.size(); ++i) {
        const auto at = places.spots.find(row[i]);
        if (at == places.spots.end()) continue;
        const auto mine = ends(at->second);
        for (const auto& [other, spot] : places.spots) {
            if (!alike(other) || std::find(row.begin(), row.end(), other) != row.end()) continue;
            bool touches = std::hypot(spot.x - at->second.x, spot.z - at->second.z) < sectionLength; // überlappen sich ein wenig
            for (const auto& a : mine) for (const auto& b : ends(spot)) touches = touches || std::hypot(a[0] - b[0], a[1] - b[1]) < 1.2f;
            if (touches) row.push_back(other);
        }
    }
    return row;
}

constexpr float refund = .5f; // Anteil, den Abreißen zurückgibt
inline Materials sectionWorth(const std::string& id, int stage, float health) {
    Materials worth;
    const float share = stageOf(id, stage).health > 0.f ? refund * health / stageOf(id, stage).health : refund;
    for (int i = 1; i <= stage; ++i) worth.wood += stageOf(id, i).cost.wood, worth.stone += stageOf(id, i).cost.stone, worth.iron += stageOf(id, i).cost.iron;
    worth.wood = int(float(worth.wood) * share), worth.stone = int(float(worth.stone) * share), worth.iron = int(float(worth.iron) * share);
    return worth;
}
inline int towerWorth(const Tower& tower) {
    int paid = 0;
    for (int i = 0; i <= tower.level; ++i) paid += levelOf(tower.type, i, tower.path).cost;
    return int(float(paid) * refund);
}

/// Legt den freien Platz an: Boden, Klickfläche und, bei Fallen, das Modell; den Turm stellt slots.hpp auf.
inline void openPlace(fuhgame::entity::Registry& registry, const std::string& id, const Spot& spot) {
    using namespace fuhgame;
    const auto entity = registry.create();
    registry.emplace<runtime::Site>(entity, runtime::Site{id, {spot.x, spot.y, spot.z}, spot.turn});
    const auto* kind = trapKind(id);
    registry.emplace<runtime::PickTarget>(entity, runtime::PickTarget{id, kind ? 1.8f : isSection(id) ? 2.2f : 2.f, false});
    registry.emplace<runtime::Prop>(entity, runtime::Prop{id, kind ? std::string(kind->id) + "-site" : std::string(isSection(id) ? stageOf(id, 1).model : "tower-footing")});
}

/// Nach den Mauern, vor Bauplätzen und Fallen: verteilt die Klicks, solange eine Vorschau an der Maus hängt.
inline fuhgame::project::NativeSystem placingSystem() {
    using namespace fuhgame;
    return {{"tower-defense.placing", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<FreePlaces>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                entity::Entity state{};
                bool found = false;
                registry.each<FreePlaces>([&](entity::Entity entity, FreePlaces&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<FreePlaces>(state, kept<FreePlaces>(registry, "free"));
                    const auto spots = registry.get<FreePlaces>(state)->spots;
                    for (const auto& [id, spot] : spots) openPlace(registry, id, spot);
                }
                FreePlaces places = *registry.get<FreePlaces>(state);
                BuildSelection* towers = nullptr;
                Traps* traps = nullptr;
                registry.each<BuildSelection>([&](entity::Entity, BuildSelection& value) { towers = &value; });
                registry.each<Traps>([&](entity::Entity, Traps& value) { traps = &value; });
                Walls* walls = nullptr;
                registry.each<Walls>([&](entity::Entity, Walls& value) { walls = &value; });
                if (!towers || !traps || !walls) { *registry.get<FreePlaces>(state) = std::move(places); return; } // allererster Schritt
                const Clock clock = currentClock(registry);
                const bool day = clock.phase == Phase::Day;

                // Bezahlt oder abgelehnt. Turm und Falle selbst stellen ihre eigenen Systeme gleich danach auf.
                std::vector<std::string> opened;
                registry.each<runtime::Spent>([&](entity::Entity, runtime::Spent& spent) {
                    const auto order = places.pending.find(spent.id);
                    if (order == places.pending.end()) return;
                    if (spent.paid) {
                        opened.push_back(spent.id);
                        places.spots[spent.id] = order->second;
                        places.message = tr(trapKind(spent.id) ? "place.armed" : "place.built"); // die Vorschau bleibt für den nächsten
                        if (const auto old = places.instead.find(spent.id); old != places.instead.end()) walls->stage[old->second] = 0;
                    } else if (isSection(spent.id)) places.message = tr("build.no-goods");
                    places.instead.erase(spent.id);
                    places.pending.erase(order);
                });

                // Karten: dieselbe noch einmal bricht ab.
                const auto choose = [&](int& mine, int kind) {
                    const bool again = mine == kind;
                    places.stop();
                    places.message.clear();
                    if (!again) mine = kind, places.message = tr("place.click-ground");
                };
                for (int type = 0; type < int(towerTypes.size()); ++type)
                    if (clock.pushed("tower-" + std::to_string(type)) && (towers->slot.empty() || towers->built.count(towers->slot))) choose(places.tower, type), places.group = 0;
                for (int kind = 0; kind < int(trapKinds.size()); ++kind)
                    if (clock.pushed(std::string("place-") + trapKinds[std::size_t(kind)].id)) choose(places.trap, kind), places.group = 1;
                for (int kind = 0; kind < int(std::size(lineKinds)); ++kind)
                    if (clock.pushed(std::string("place-") + lineKinds[kind].id)) {
                        choose(places.line, kind);
                        places.group = 2;
                        if (places.line >= 0) places.turn = 0.f, places.message = tr("place.click-start");
                    }
                for (int group = 0; group < 3; ++group)
                    if (clock.pushed("group-" + std::to_string(group))) places.stop(), places.group = group;
                if (clock.pushed("place-turn") && places.active()) places.turn = std::fmod(places.turn + (places.started ? 180.f : placeTurn), 360.f);
                if (clock.pushed("place-stop") || !clock.build) places.stop();
                if (!clock.build) places.group = 0;
                if (places.line >= 0 && !day) places.stop(), walls->message = tr("build.only-day");
                if (places.trap >= 0 && !day) places.stop(), traps->message = tr("build.only-day");
                if (places.active()) {
                    towers->slot.clear();
                    traps->selected.clear();
                    if (places.line < 0 || places.started) walls->selected.clear();
                }
                // Gewähltes abreißen oder die ganze Reihe ausbauen.
                if (day && clock.pushed("remove")) {
                    const auto give = [&](const char* variable, int amount) {
                        if (amount > 0) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{variable, double(amount)});
                    };
                    if (const auto tower = towers->built.find(towers->slot); tower != towers->built.end() && towers->pending.empty()) {
                        give("game.gold", towerWorth(tower->second));
                        std::vector<entity::Entity> gone;
                        registry.each<runtime::Attacker>([&](entity::Entity entity, runtime::Attacker& attacker) { if (attacker.at == tower->first) gone.push_back(entity); });
                        for (const auto entity : gone) registry.destroy(entity);
                        towers->built.erase(tower);
                        towers->slot.clear();
                        towers->message = tr("place.removed");
                    } else if (const auto wall = walls->stage.find(walls->selected); wall != walls->stage.end() && wall->second > 0 && walls->pending.empty()) {
                        const auto worth = sectionWorth(wall->first, wall->second, walls->health[wall->first]);
                        give("game.wood", worth.wood), give("game.stone", worth.stone), give("game.iron", worth.iron);
                        wall->second = 0;
                        walls->health[wall->first] = 0.f;
                        walls->open.erase(wall->first);
                        walls->selected.clear();
                        walls->message.clear();
                    }
                }
                if (day && clock.pushed("row") && walls->stage.count(walls->selected) && walls->pending.empty()) {
                    const int next = walls->stage.at(walls->selected) + 1;
                    if (next < stageCount(walls->selected))
                        for (const auto& id : rowOf(places, *walls, walls->selected)) {
                            if (next > 1 && walls->health[id] < stageOf(id, next - 1).health) continue; // erst reparieren
                            walls->pending[id] = false;
                            registry.emplace<runtime::SpendRequest>(registry.create(), sectionPayment(id, stageOf(id, next).cost));
                        }
                }

                std::vector<runtime::Picked> clicks;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked); });
                for (const auto& picked : clicks) {
                    if (!places.active()) break;
                    const bool gate = places.line >= 0 && lineKinds[places.line].one;
                    if (const auto wall = walls->stage.find(picked.id); gate && isFreeSection(picked.id) && wall != walls->stage.end() && wall->second > 0 && isWall(picked.id) &&
                        !isGate(picked.id) && places.pending.empty()) { // aus einem gezogenen Mauerstück wird ein Tor
                        const std::string id = nextPlace(places, "gate-", wallCount);
                        places.pending[id] = places.spots[picked.id];
                        places.instead[id] = picked.id;
                        registry.emplace<runtime::SpendRequest>(registry.create(), sectionPayment(id, firstStage(lineKinds[places.line]).cost));
                        continue;
                    }
                    if (!picked.id.empty()) { // ein vorbereiteter, leerer Platz derselben Art baut sofort, alles andere wird gewählt
                        if (places.tower >= 0 && isTowerPlace(picked.id) && !towers->built.count(picked.id)) towers->type = places.tower, towers->slot = picked.id;
                        if (const auto* kind = trapKind(picked.id); kind && places.trap >= 0 && kind == &trapKinds[std::size_t(places.trap)]) traps->selected = picked.id;
                        places.stop();
                        break;
                    }
                    if (!picked.ground || !places.pending.empty()) continue;
                    if (places.line >= 0) {
                        const auto& kind = lineKinds[places.line];
                        if (!places.started) { places.started = true, places.from = picked.at, places.message = tr("place.click-end"); continue; }
                        int room = moreSections - int(std::count_if(places.spots.begin(), places.spots.end(), [](const auto& spot) { return isSection(spot.first); }));
                        places.message = picked.fits ? "" : tr("place.no-room");
                        int lift = 0;
                        for (const auto& piece : picked.pieces) {
                            if (!piece.fits) continue;
                            if (room-- <= 0) { places.message = tr("place.most-walls"); break; }
                            const std::string id = nextPlace(places, kind.prefix, wallCount);
                            places.pending[id] = {piece.at.x, piece.at.y + .012f * float(lift++ % 2), piece.at.z, piece.turn}; // überlappende Stücke flimmern sonst
                            registry.emplace<runtime::SpendRequest>(registry.create(), sectionPayment(id, firstStage(kind).cost));
                        }
                        if (picked.fits) places.from = picked.at, places.started = !kind.one; // die Mauer geht am Ende weiter
                        continue;
                    }
                    if (!picked.fits) { places.message = tr("place.no-room"); continue; }
                    const bool tower = places.tower >= 0;
                    const int standing = tower ? int(towers->built.size()) : int(traps->armed.size());
                    if (standing >= (tower ? mostTowers() : mostTraps())) { places.message = tower ? tr("place.most-towers") : tr("place.most-traps"); continue; }
                    const Spot spot{picked.at.x, picked.at.y, picked.at.z, tower ? 0.f : places.turn};
                    const std::string id = tower ? nextPlace(places, "tower-slot-", towerSlots) : nextPlace(places, std::string(trapKinds[std::size_t(places.trap)].id) + "-", trapKinds[std::size_t(places.trap)].places);
                    places.pending[id] = spot;
                    if (tower) {
                        towers->pending = id;
                        towers->ordered = Tower{places.tower, 0};
                        towers->type = places.tower;
                        registry.emplace<runtime::SpendRequest>(registry.create(), runtime::SpendRequest{id, "game.gold", double(towerPrice(places.tower, standing))});
                    } else {
                        const auto& kind = trapKinds[std::size_t(places.trap)];
                        traps->pending = id;
                        registry.emplace<runtime::SpendRequest>(registry.create(), trapPayment(id, trapPrice(kind, standing)));
                    }
                }

                // Abgeräumt wird am Tag: was zerstört, ausgelöst oder verbraucht ist, gibt seinen Platz frei.
                std::set<std::string> busy(opened.begin(), opened.end());
                registry.each<runtime::Swing>([&](entity::Entity, runtime::Swing& swing) { busy.insert(swing.at); });
                registry.each<runtime::Body>([&](entity::Entity, runtime::Body& body) { busy.insert(body.at); });
                registry.each<runtime::Fire>([&](entity::Entity, runtime::Fire& fire) { busy.insert(fire.at); });
                registry.each<runtime::Blast>([&](entity::Entity, runtime::Blast& blast) { busy.insert(blast.at); });
                for (const auto& [id, left] : traps->fuses) busy.insert(id);
                for (auto spot = places.spots.begin(); spot != places.spots.end();) {
                    const auto& id = spot->first;
                    if (!day || busy.count(id) || towers->built.count(id) || traps->armed.count(id) || (walls->stage.count(id) && walls->stage.at(id) > 0)) { ++spot; continue; }
                    if (towers->slot == id) towers->slot.clear();
                    if (traps->selected == id) traps->selected.clear();
                    std::vector<entity::Entity> gone;
                    registry.each<runtime::Site>([&](entity::Entity entity, runtime::Site& site) { if (site.id == id) gone.push_back(entity); });
                    for (const auto entity : gone) registry.destroy(entity);
                    spot = places.spots.erase(spot);
                }
                for (auto wall = walls->stage.begin(); wall != walls->stage.end();) { // Abschnitte ohne Platz gibt es nicht
                    if (!isFreeSection(wall->first) || places.spots.count(wall->first)) { ++wall; continue; }
                    if (walls->selected == wall->first) walls->selected.clear();
                    if (walls->attacked == wall->first) walls->attacked.clear();
                    walls->health.erase(wall->first);
                    walls->open.erase(wall->first);
                    wall = walls->stage.erase(wall);
                }
                for (const auto& id : opened) if (places.spots.count(id)) openPlace(registry, id, places.spots[id]); // zuletzt: verschiebt Zeiger auf andere Teile

                // Die Vorschau zeigt die Engine; ohne sie ist der Klick auf den Boden einer für Wilma.
                std::vector<entity::Entity> ghosts;
                places.shown = 0;
                registry.each<runtime::Siting>([&](entity::Entity entity, runtime::Siting& siting) {
                    ghosts.push_back(entity);
                    for (const auto& piece : siting.pieces) places.shown += piece.fits;
                });
                if (!places.active()) for (const auto entity : ghosts) registry.destroy(entity);
                else {
                    runtime::Siting siting;
                    siting.away = {{"base", 7.f}, {"burg", 9.f}, {"zombie-spawn", 14.f}};
                    if (const auto* side = sideHere()) siting.away.push_back({side->from, 14.f});
                    if (places.line >= 0) {
                        const auto& kind = lineKinds[places.line];
                        const bool ditch = std::string(kind.id) == "ditch";
                        siting.model = firstStage(kind).model;
                        siting.piece = sectionLength;
                        siting.halfX = sectionLength * .5f;
                        siting.halfZ = ditch ? ditchHalf : wallHalf;
                        siting.height = ditch ? 1.f : 4.f;
                        siting.steep = 2.f;
                        siting.most = kind.one ? 1 : 12;
                        siting.turn = places.turn;
                        siting.started = places.started;
                        siting.from = places.from;
                        const float half = siting.halfZ;
                        for (int i = 1; i <= towerSlots; ++i) siting.away.emplace_back("tower-slot-" + std::to_string(i), 2.f + half);
                        for (const auto& id : trapIds()) siting.away.emplace_back(id, 1.2f + half);
                        for (const char* id : {"chest-1", "chest-2", "chest-3", "lair-1", "lair-2", "lair-3"}) siting.away.emplace_back(id, 2.f + half);
                        siting.away.emplace_back("gruft", 4.f);
                    } else if (places.tower >= 0) {
                        siting.model = "tower";
                        siting.halfX = siting.halfZ = 1.9f; // so breit wie das Fundament
                        siting.height = 7.5f;             // samt Zinnen, auch unter Dachüberständen kein Platz
                        siting.range = towerTypes[std::size_t(places.tower)].levels[0].range;
                    } else {
                        const std::string kind = trapKinds[std::size_t(places.trap)].id;
                        siting.model = kind + "-armed";
                        siting.halfX = siting.halfZ = kind == "boulder" ? 1.5f : .6f;
                        siting.height = kind == "boulder" ? 3.2f : 2.f;
                        siting.apart = .2f;
                        siting.turn = places.turn;
                        if (kind != "boulder") siting.range = trapKinds[std::size_t(places.trap)].radius;
                    }
                    const auto entity = ghosts.empty() ? registry.create() : ghosts.front();
                    if (ghosts.empty()) registry.emplace<runtime::Siting>(entity, std::move(siting));
                    else *registry.get<runtime::Siting>(entity) = std::move(siting);
                }
                *registry.get<FreePlaces>(state) = std::move(places);
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Leer, solange nichts gesetzt wird.
inline std::string placingText(const fuhgame::entity::Registry& registry) {
    FreePlaces places;
    registry.each<FreePlaces>([&](fuhgame::entity::Entity, const FreePlaces& value) { places = value; });
    std::string text;
    if (places.active()) {
        text = std::string("Setzen: ") + (places.line >= 0 ? lineKinds[places.line].name.str() : places.tower >= 0 ? towerTypes[std::size_t(places.tower)].name.str() : trapKinds[std::size_t(places.trap)].name.str());
        if (!places.message.empty()) text += ", " + places.message;
    }
    if (!places.spots.empty()) text += (text.empty() ? "" : ", ") + std::string("frei gebaut: ") + std::to_string(places.spots.size());
    return text;
}

} // namespace towerdefense
