// M4: Skillpunkte ausgeben. K blättert durch die Zweige, L lernt die gezeigte Stufe.
#pragma once

#include "daycycle.hpp"
#include "skillkinds.hpp"
#include "texts.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <algorithm>
#include <string>

namespace towerdefense {

struct SkillTree {
    Skills learned{};
    int shown = -1;       // Zweig in der Anzeige, -1: zu
    bool pending = false; // Zahlung läuft
    int ordered = 0;      // Zweig, für den bezahlt wird
    int browse = 0, learn = 0; // schon ausgeführte Tastendrücke auf K und L
    std::string message;
};

inline Json writeKept(const SkillTree& tree) {
    Json out = jsonObject();
    for (std::size_t i = 0; i < tree.learned.size(); ++i) out.obj[std::to_string(i)] = json(tree.learned[i]);
    return out;
}
inline void readKept(const Json& from, SkillTree& tree) {
    for (std::size_t i = 0; i < tree.learned.size(); ++i) {
        readNumber(from, std::to_string(i).c_str(), tree.learned[i]);
        tree.learned[i] = std::clamp(tree.learned[i], 0, int(skillLevels));
    }
}

inline Skills currentSkills(const fuhgame::entity::Registry& registry) {
    Skills skills{};
    registry.each<SkillTree>([&](fuhgame::entity::Entity, const SkillTree& tree) { skills = tree.learned; });
    return skills;
}

inline fuhgame::project::NativeSystem skillSystem() {
    using namespace fuhgame;
    // Vor dem Bauplatz-System: Das entfernt Klicks und Zahlungen, hier werden sie nur gelesen.
    return {{"tower-defense.skills", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<SkillTree>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                entity::Entity state{};
                bool found = false;
                registry.each<SkillTree>([&](entity::Entity entity, SkillTree&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<SkillTree>(state, kept<SkillTree>(registry, "skills"));
                }
                SkillTree tree = *registry.get<SkillTree>(state);
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked&) { tree.shown = -1; }); // ein Klick schließt
                registry.each<runtime::Spent>([&](entity::Entity, runtime::Spent& spent) {
                    if (spent.id != "skill") return;
                    tree.pending = false;
                    if (spent.paid) ++tree.learned[std::size_t(tree.ordered)];
                    tree.message = tr(spent.paid ? "skill.learned" : "skill.no-points") + " ";
                });
                const Clock clock = currentClock(registry);
                bool learn = false; // Karten der Anzeige: ein Klick auf einen Zweig lernt seine nächste Stufe
                if (clock.pushed("skills")) tree.shown = tree.shown < 0 ? 0 : -1, tree.message.clear();
                for (int branch = 0; branch < skillBranches; ++branch)
                    if (clock.pushed("skill-" + std::to_string(branch))) tree.shown = branch, tree.message.clear(), learn = true;
                if (clock.skillOrders != tree.browse) {
                    tree.shown = (tree.shown + clock.skillOrders - tree.browse) % skillBranches;
                    tree.message.clear();
                }
                tree.browse = clock.skillOrders;
                if ((learn || clock.learnOrders != tree.learn) && tree.shown >= 0 && !tree.pending) {
                    const int next = tree.learned[std::size_t(tree.shown)];
                    if (next < skillLevels) {
                        tree.pending = true;
                        tree.ordered = tree.shown;
                        registry.emplace<runtime::SpendRequest>(registry.create(),
                            runtime::SpendRequest{"skill", "game.skillpoints", double(skillCost[std::size_t(next)])});
                    }
                }
                tree.learn = clock.learnOrders;
                *registry.get<SkillTree>(state) = std::move(tree);
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Leer, solange der Skillbaum zu ist.
inline std::string skillText(const fuhgame::entity::Registry& registry) {
    SkillTree tree;
    registry.each<SkillTree>([&](fuhgame::entity::Entity, const SkillTree& value) { tree = value; });
    return tree.shown < 0 ? std::string() : skillLine(tree.learned, tree.shown, tree.message);
}

} // namespace towerdefense
