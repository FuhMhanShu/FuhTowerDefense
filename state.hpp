// M5.3 (GE-01): sammelt den Zustand aller Systeme für Levelwechsel und Spielstand ein (Helfer in kept.hpp).
#pragma once

#include "endless.hpp"
#include "held.hpp"
#include "journey.hpp"
#include "lairs.hpp"
#include "loot.hpp"
#include "placing.hpp"
#include "plans.hpp"
#include "rage.hpp"
#include "skills.hpp"
#include "slots.hpp"
#include "story.hpp"
#include "traps.hpp"
#include "walls.hpp"
#include "waves.hpp"

namespace towerdefense {

inline fuhgame::project::NativeState nativeState() {
    using namespace fuhgame;
    return {[](const entity::Registry& registry, bool leaving, Json& out, std::string& reason) {
                if (!leaving) {
                    if (currentClock(registry).phase != Phase::Day) { reason = "Speichern geht nur am Tag"; return false; }
                    bool paying = false; // erst abwarten, was das Geld bringt
                    registry.each<runtime::Spent>([&](entity::Entity, const runtime::Spent&) { paying = true; });
                    registry.each<BuildSelection>([&](entity::Entity, const BuildSelection& value) { paying = paying || !value.pending.empty(); });
                    registry.each<Walls>([&](entity::Entity, const Walls& value) { paying = paying || !value.pending.empty(); });
                    registry.each<Traps>([&](entity::Entity, const Traps& value) { paying = paying || !value.pending.empty(); });
                    registry.each<SkillTree>([&](entity::Entity, const SkillTree& value) { paying = paying || value.pending; });
                    if (paying) return false;
                }
                if (leaving && onTutorial(registry)) { // nach dem Tutorial zählt nur die Erfahrung
                    out = jsonObject();
                    registry.each<Growth>([&](entity::Entity, const Growth& value) { out.obj["growth"] = writeKept(value); });
                    return true;
                }
                registry.each<Kept>([&](entity::Entity, const Kept& from) { out = from.all; });
                registry.each<Journey>([&](entity::Entity, const Journey& value) { out.obj["journey"] = writeKept(value); });
                registry.each<Clock>([&](entity::Entity, const Clock& value) { out.obj["clock"] = writeKept(value); });
                registry.each<runtime::Hero>([&](entity::Entity, const runtime::Hero& value) { out.obj["hero"] = writeKept(value); });
                registry.each<Growth>([&](entity::Entity, const Growth& value) { out.obj["growth"] = writeKept(value); });
                registry.each<Rage>([&](entity::Entity, const Rage& value) { out.obj["rage"] = writeKept(value); });
                registry.each<Endless>([&](entity::Entity, const Endless& value) { out.obj["endless"] = writeKept(value); });
                registry.each<Story>([&](entity::Entity, const Story& value) { out.obj["story"] = writeKept(value); });
                registry.each<Plans>([&](entity::Entity, const Plans& value) { out.obj["plans"] = writeKept(value); });
                registry.each<Waves>([&](entity::Entity, const Waves& value) { out.obj["waves"] = writeKept(value); });
                registry.each<Loot>([&](entity::Entity, const Loot& value) { out.obj["loot"] = writeKept(value); });
                registry.each<Lairs>([&](entity::Entity, const Lairs& value) { out.obj[lairPart(registry)] = writeKept(value); });
                registry.each<Walls>([&](entity::Entity, const Walls& value) { out.obj["walls"] = writeKept(value); });
                registry.each<FreePlaces>([&](entity::Entity, const FreePlaces& value) { out.obj["free"] = writeKept(value); });
                registry.each<Traps>([&](entity::Entity, const Traps& value) { out.obj["traps"] = writeKept(value); });
                registry.each<SkillTree>([&](entity::Entity, const SkillTree& value) { out.obj["skills"] = writeKept(value); });
                registry.each<BuildSelection>([&](entity::Entity, const BuildSelection& value) { out.obj["towers"] = writeKept(value); });
                return true;
            },
            [](entity::Registry& registry, const Json& all) { registry.emplace<Kept>(registry.create(), Kept{keepPlaces(all, currentLevel(registry))}); }};
}

} // namespace towerdefense
