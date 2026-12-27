// M5.3: Gruft unter Adorf. Der Held steigt am Tag durch den Eingang hinab; Uhr, Vorräte und alles Gebaute bleiben (state.hpp).
// Die Sarkophage sind Fundorte wie die Gräber oben (lairs.hpp). Zur Dämmerung ruft ihn die Glocke hinaus.
#pragma once

#include "held.hpp"
#include "lairs.hpp"

#include <string>
#include <vector>

namespace towerdefense {

constexpr const char *cryptLevel = "gruft", *cryptOwner = "adorf"; ///< Level unten und oben
constexpr const char *cryptDoor = "gruft", *cryptStairs = "treppe", *cryptArrival = "ankunft"; ///< Eingang oben, Treppe unten, davor

struct Crypt { bool going = false; };

/// Oben (nur Adorf) der Eingang, unten Kamera, Treppe und Rückruf.
inline fuhgame::project::NativeSystem cryptSystem() {
    using namespace fuhgame;
    return {{"tower-defense.crypt", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Crypt>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                const auto level = currentLevel(registry);
                if (!level.dungeon && level.id != cryptOwner) return;
                const std::string door = level.dungeon ? cryptStairs : cryptDoor;
                entity::Entity state{};
                bool found = false;
                registry.each<Crypt>([&](entity::Entity entity, Crypt&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Crypt>(state, Crypt{});
                    registry.emplace<runtime::PickTarget>(state, runtime::PickTarget{door, 2.2f, false});
                    if (!level.dungeon) registry.emplace<runtime::Prop>(state, runtime::Prop{door, "crypt-door"}); // die Treppe unten baut der Generator
                    if (!level.dungeon) { // von weitem zu sehen: grünes Licht aus dem Tor, Nebel und eine Säule aus Funken
                        registry.emplace<runtime::Prop>(registry.create(), runtime::Prop{door + "#licht", "crypt-light"});
                        registry.emplace<runtime::LastingEffect>(registry.create(), runtime::LastingEffect{door, "gruft-schein", {}, false});
                        for (const float height : {1.4f, 4.2f}) // im Tor und über dem Dach, damit auch der Boden ringsum grün wird
                            registry.emplace<runtime::Lamp>(registry.create(), runtime::Lamp{door, height, {.38f, 1.f, .24f}, height < 2.f ? 3.f : 4.f, height < 2.f ? 7.f : 16.f, false, true});
                    }
                    else registry.emplace<runtime::StrategyView>(state, runtime::StrategyView{"kamera", 34.f, 58.f, 0.f, 45.f});
                    return;
                }
                auto& crypt = *registry.get<Crypt>(state);
                if (crypt.going) return;
                const bool day = currentClock(registry).phase == Phase::Day;
                bool go = level.dungeon && !day;
                std::vector<entity::Entity> done;
                registry.each<HeroAtDoor>([&](entity::Entity entity, HeroAtDoor& at) { go = go || (at.door == door && day); done.push_back(entity); });
                registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& hero) {
                    go = go || (level.dungeon && hero.health <= 0.f && hero.time > 2.5f); // gefallen: Er liegt am Morgen wieder an der Basis
                });
                if (level.dungeon) // oben räumt das Bauplatz-System auf
                    registry.each<runtime::Picked>([&](entity::Entity entity, runtime::Picked&) { done.push_back(entity); });
                for (const auto entity : done) registry.destroy(entity);
                if (!go) return;
                crypt.going = true;
                if (wayOf(level.id) >= 0) { // ein Dungeon am Weg führt ans Ziel der Reise
                    const auto next = currentJourney(registry).next;
                    registry.emplace<runtime::TravelRequest>(registry.create(), runtime::TravelRequest{placeOf(next) >= 0 ? next : cryptOwner, "held"});
                } else registry.emplace<runtime::TravelRequest>(registry.create(), level.dungeon ? runtime::TravelRequest{cryptOwner, cryptDoor}
                                                                                         : runtime::TravelRequest{cryptLevel, cryptArrival});
            }};
}

} // namespace towerdefense
