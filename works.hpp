// Zustand der Baustellen, getrennt von den Regeln in bau.hpp: Mauern, Fallen und Türme fragen ihn.
#pragma once

#include "kept.hpp"

#include <fuhgame/entity/registry.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

// Aus balance.json ("build")
inline int buildCrews = 2;
inline std::array<std::vector<float>, 4> towerSeconds;          ///< je Turmart und Stufe: eine Armbrust steht schnell, ein Katapult will geplant sein
inline std::vector<float> wallSeconds, ditchBuildSeconds;       ///< je Stufe, die gebaut wird
inline int lairKits = 1, landKitEvery = 2; ///< Bausätze je Lager und in jeder wievielten Truhe im Land
inline float trapSeconds = 0.f, repairSeconds = 0.f, buildHelp = 2.f;

struct Work {
    std::string id;
    float total = 0.f, done = 0.f;
    float from = 0.f;   ///< Kraft eines Mauerstücks zu Beginn
    bool fresh = false; ///< ein neuer Turm, kein Ausbau
    float share() const { return total > 0.f ? std::clamp(done / total, 0.f, 1.f) : 1.f; }
};
struct Works {
    std::vector<Work> all, fresh; ///< `fresh`: in diesem Schritt bezahlt
    bool helping = false;
    bool ordered = false; ///< ein Bausatz ist unterwegs
    float hammer = 0.f;
    const Work* at(const std::string& id) const { for (const auto& work : all) if (work.id == id) return &work; return nullptr; }
};
/// Ein Bausatz aus der Beute macht die vorderste Baustelle sofort fertig. Der Bestand ist der Spielwert „kits“ und reist mit.
inline constexpr const char* kitVariable = "game.kits";
/// Die Baustelle, die ein Bausatz fertigstellt; leer: keine.
inline std::string useKit(Works& works) {
    if (works.all.empty()) return {};
    works.all.front().done = works.all.front().total;
    return works.all.front().id;
}
struct Scaffold { std::string id; };

inline bool underWork(const fuhgame::entity::Registry& registry, const std::string& id) {
    bool found = false;
    registry.each<Works>([&](fuhgame::entity::Entity, const Works& works) {
        found = found || works.at(id) || std::any_of(works.fresh.begin(), works.fresh.end(), [&](const Work& work) { return work.id == id; });
    });
    return found;
}

inline Json writeKept(const Works& works) {
    Json out = jsonObject();
    for (const auto* list : {&works.all, &works.fresh})
        for (const auto& work : *list) {
            Json one = jsonObject();
            one.obj["total"] = json(work.total), one.obj["done"] = json(work.done), one.obj["from"] = json(std::max(0.f, work.from));
            if (work.fresh) one.obj["fresh"] = json(1);
            out.obj[work.id] = std::move(one);
        }
    return out;
}
inline void readKept(const Json& from, Works& works) {
    if (!from.isObject()) return;
    for (const auto& [id, one] : from.obj) {
        Work work;
        work.id = id;
        int fresh = 0;
        readNumber(one, "total", work.total), readNumber(one, "done", work.done), readNumber(one, "from", work.from), readNumber(one, "fresh", fresh);
        work.fresh = fresh != 0;
        if (std::isfinite(work.total) && work.total > 0.f && work.total < 3600.f && std::isfinite(work.done) && std::isfinite(work.from)) works.all.push_back(std::move(work));
    }
}

} // namespace towerdefense
