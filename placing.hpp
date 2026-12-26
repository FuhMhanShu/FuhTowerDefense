// Freies Bauen: Karte wählen, die Vorschau folgt der Maus, ein Klick auf den Boden stellt den Turm oder die Falle hin.
// Die vorbereiteten Plätze der Orte bleiben, freie bekommen die nächsten Nummern. Regeln: docs/concepts/freies-bauen.md.
#pragma once

#include "slots.hpp"
#include "traps.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/siting.hpp>

#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

struct Spot { float x = 0.f, y = 0.f, z = 0.f, turn = 0.f; };

struct FreePlaces {
    std::map<std::string, Spot> spots; // Nummer hinter den vorbereiteten Plätzen, z. B. "tower-slot-6"
    int tower = -1;                    // Turmart, die gerade gesetzt wird
    int trap = -1;                     // oder Fallenart
    float turn = 0.f;                  // Grad, für den Turm egal
    std::string pending;               // Platz, für den bezahlt wird
    Spot wanted;
    std::string message;
    bool active() const { return tower >= 0 || trap >= 0; }
    void stop() { tower = trap = -1; }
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
        if (!isTowerPlace(id) && !trapKind(id)) continue;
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
    while (places.spots.count(prefix + std::to_string(number))) ++number;
    return prefix + std::to_string(number);
}

constexpr float placeTurn = 45.f; // Grad je Druck auf R

/// Legt den freien Platz an: Boden, Klickfläche und, bei Fallen, das Modell; den Turm stellt slots.hpp auf.
inline void openPlace(fuhgame::entity::Registry& registry, const std::string& id, const Spot& spot) {
    using namespace fuhgame;
    const auto entity = registry.create();
    registry.emplace<runtime::Site>(entity, runtime::Site{id, {spot.x, spot.y, spot.z}, spot.turn});
    const auto* kind = trapKind(id);
    registry.emplace<runtime::PickTarget>(entity, runtime::PickTarget{id, kind ? 1.8f : 2.f, false});
    registry.emplace<runtime::Prop>(entity, runtime::Prop{id, kind ? std::string(kind->id) + "-site" : std::string("tower-footing")});
}

/// Vor Bauplätzen und Fallen: verteilt die Klicks, solange eine Vorschau an der Maus hängt.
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
                if (!towers || !traps) { *registry.get<FreePlaces>(state) = std::move(places); return; } // allererster Schritt
                const Clock clock = currentClock(registry);
                const bool day = clock.phase == Phase::Day;

                // Bezahlt oder abgelehnt. Turm und Falle selbst stellen ihre eigenen Systeme gleich danach auf.
                std::string opened;
                registry.each<runtime::Spent>([&](entity::Entity, runtime::Spent& spent) {
                    if (spent.id != places.pending) return;
                    if (spent.paid) opened = spent.id;
                    places.pending.clear();
                });
                if (!opened.empty()) {
                    places.spots[opened] = places.wanted;
                    places.message = isTowerPlace(opened) ? "Gebaut" : "Scharf"; // die Vorschau bleibt für den nächsten
                }

                // Karten: dieselbe noch einmal bricht ab.
                const auto choose = [&](int& mine, int kind, int& other) {
                    const bool again = mine == kind;
                    places.stop();
                    other = -1;
                    places.message.clear();
                    if (!again) mine = kind, places.message = "Klick auf den Boden baut";
                };
                for (int type = 0; type < int(towerTypes.size()); ++type)
                    if (clock.pushed("tower-" + std::to_string(type)) && (towers->slot.empty() || towers->built.count(towers->slot))) choose(places.tower, type, places.trap);
                for (int kind = 0; kind < int(trapKinds.size()); ++kind)
                    if (clock.pushed(std::string("place-") + trapKinds[std::size_t(kind)].id)) choose(places.trap, kind, places.tower);
                if (clock.pushed("place-turn") && places.active()) places.turn = std::fmod(places.turn + placeTurn, 360.f);
                if (clock.pushed("place-stop") || !clock.build) places.stop();
                if (places.trap >= 0 && !day) places.stop(), traps->message = "Bauen geht nur am Tag";
                if (places.active()) {
                    towers->slot.clear();
                    traps->selected.clear();
                }

                std::vector<runtime::Picked> clicks;
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) { clicks.push_back(picked); });
                for (const auto& picked : clicks) {
                    if (!places.active()) break;
                    if (!picked.id.empty()) { // ein vorbereiteter, leerer Platz derselben Art baut sofort, alles andere wird gewählt
                        if (places.tower >= 0 && isTowerPlace(picked.id) && !towers->built.count(picked.id)) towers->type = places.tower, towers->slot = picked.id;
                        if (const auto* kind = trapKind(picked.id); kind && places.trap >= 0 && kind == &trapKinds[std::size_t(places.trap)]) traps->selected = picked.id;
                        places.stop();
                        break;
                    }
                    if (!picked.ground || !places.pending.empty()) continue;
                    if (!picked.fits) { places.message = "Hier ist kein Platz"; continue; }
                    const bool tower = places.tower >= 0;
                    const int standing = tower ? int(towers->built.size()) : int(traps->armed.size());
                    if (standing >= (tower ? mostTowers() : mostTraps())) { places.message = tower ? "Mehr Türme gehen hier nicht" : "Mehr Fallen gehen hier nicht"; continue; }
                    places.wanted = {picked.at.x, picked.at.y, picked.at.z, tower ? 0.f : places.turn};
                    if (tower) {
                        places.pending = nextPlace(places, "tower-slot-", towerSlots);
                        towers->pending = places.pending;
                        towers->ordered = Tower{places.tower, 0};
                        towers->type = places.tower;
                        registry.emplace<runtime::SpendRequest>(registry.create(), runtime::SpendRequest{places.pending, "game.gold", double(towerPrice(places.tower, standing))});
                    } else {
                        const auto& kind = trapKinds[std::size_t(places.trap)];
                        places.pending = nextPlace(places, std::string(kind.id) + "-", kind.places);
                        traps->pending = places.pending;
                        registry.emplace<runtime::SpendRequest>(registry.create(), trapPayment(places.pending, trapPrice(kind, standing)));
                    }
                }

                // Abgeräumt wird am Tag: was zerstört, ausgelöst oder verbraucht ist, gibt seinen Platz frei.
                std::set<std::string> busy{opened};
                registry.each<runtime::Swing>([&](entity::Entity, runtime::Swing& swing) { busy.insert(swing.at); });
                registry.each<runtime::Body>([&](entity::Entity, runtime::Body& body) { busy.insert(body.at); });
                registry.each<runtime::Fire>([&](entity::Entity, runtime::Fire& fire) { busy.insert(fire.at); });
                registry.each<runtime::Blast>([&](entity::Entity, runtime::Blast& blast) { busy.insert(blast.at); });
                for (const auto& [id, left] : traps->fuses) busy.insert(id);
                for (auto spot = places.spots.begin(); spot != places.spots.end();) {
                    const auto& id = spot->first;
                    if (!day || busy.count(id) || towers->built.count(id) || traps->armed.count(id)) { ++spot; continue; }
                    if (towers->slot == id) towers->slot.clear();
                    if (traps->selected == id) traps->selected.clear();
                    std::vector<entity::Entity> gone;
                    registry.each<runtime::Site>([&](entity::Entity entity, runtime::Site& site) { if (site.id == id) gone.push_back(entity); });
                    for (const auto entity : gone) registry.destroy(entity);
                    spot = places.spots.erase(spot);
                }
                if (!opened.empty()) openPlace(registry, opened, places.spots[opened]); // zuletzt: verschiebt Zeiger auf andere Teile

                // Die Vorschau zeigt die Engine; ohne sie ist der Klick auf den Boden einer für Wilma.
                std::vector<entity::Entity> ghosts;
                registry.each<runtime::Siting>([&](entity::Entity entity, runtime::Siting&) { ghosts.push_back(entity); });
                if (!places.active()) for (const auto entity : ghosts) registry.destroy(entity);
                else {
                    runtime::Siting siting;
                    siting.away = {{"base", 7.f}, {"burg", 9.f}, {"zombie-spawn", 14.f}};
                    if (places.tower >= 0) {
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

/// Leer, solange nichts gesetzt wird.
inline std::string placingText(const fuhgame::entity::Registry& registry) {
    FreePlaces places;
    registry.each<FreePlaces>([&](fuhgame::entity::Entity, const FreePlaces& value) { places = value; });
    std::string text;
    if (places.active()) {
        text = std::string("Setzen: ") + (places.tower >= 0 ? towerTypes[std::size_t(places.tower)].name : trapKinds[std::size_t(places.trap)].name);
        if (!places.message.empty()) text += ", " + places.message;
    }
    if (!places.spots.empty()) text += (text.empty() ? "" : ", ") + std::string("frei gebaut: ") + std::to_string(places.spots.size());
    return text;
}

} // namespace towerdefense
