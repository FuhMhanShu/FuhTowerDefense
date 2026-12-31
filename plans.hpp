// Baupläne: schalten Stufe 4 und 5 der Türme frei, für alle Orte und für immer. Jeder liegt an einem festen Fundort beim
// stärksten Wächter, kein Fund braucht Glück. Erklärt in docs/concepts/beute-ausbau.md.
#pragma once

#include "journey.hpp"
#include "kept.hpp"
#include "texts.hpp"
#include "towers.hpp"

#include <array>
#include <set>
#include <string>

namespace towerdefense {

struct PlanKind {
    const char* id;    ///< TowerPath::id
    const char* level; ///< Level, in dem er liegt, immer am hintersten Fundort (lair-3)
    Word where;        ///< für den Spieler
};
constexpr std::array<PlanKind, 8> planKinds{{{"volley", "adorf", "plan.volley"}, {"firebomb", "gruft", "plan.firebomb"},
                                             {"sniper", "raubritterkeller", "plan.sniper"}, {"hail", "alter-stollen", "plan.hail"},
                                             {"freeze", "drachenhoehle", "plan.freeze"}, {"shatter", "versunkene-kapelle", "plan.shatter"},
                                             {"chain", "voigtsberg", "plan.chain"}, {"hex", "plauen", "plan.hex"}}};

struct Plans {
    std::set<std::string> found;
    std::string message;
    bool has(const std::string& id) const { return found.count(id) > 0; }
};
inline Json writeKept(const Plans& plans) { return json(plans.found); }
inline void readKept(const Json& from, Plans& plans) {
    if (from.isObject()) for (const auto& entry : from.obj) plans.found.insert(entry.first);
}
inline Plans currentPlans(const fuhgame::entity::Registry& registry) {
    Plans plans;
    registry.each<Plans>([&](fuhgame::entity::Entity, const Plans& value) { plans = value; });
    return plans;
}
inline std::string planPlace(const std::string& id) {
    for (const auto& kind : planKinds) if (id == kind.id) return kind.where;
    return "";
}
inline std::string planName(const std::string& id) {
    for (const auto& type : towerTypes)
        for (const auto& path : type.paths) if (path.id && id == path.id) return type.name.str() + ", " + path.name.str();
    return id;
}

} // namespace towerdefense
