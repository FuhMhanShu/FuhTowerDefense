// M4: Skillpunkte ausgeben. K blättert durch die Zweige, L lernt die gezeigte Stufe.
#pragma once

#include "daycycle.hpp"
#include "skillkinds.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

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
                    registry.emplace<SkillTree>(state, SkillTree{});
                }
                SkillTree tree = *registry.get<SkillTree>(state);
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked&) { tree.shown = -1; }); // ein Klick schließt
                registry.each<runtime::Spent>([&](entity::Entity, runtime::Spent& spent) {
                    if (spent.id != "skill") return;
                    tree.pending = false;
                    if (spent.paid) ++tree.learned[std::size_t(tree.ordered)];
                    tree.message = spent.paid ? "Gelernt. " : "Zu wenig Punkte. ";
                });
                const Clock clock = currentClock(registry);
                if (clock.skillOrders != tree.browse) {
                    tree.shown = (tree.shown + clock.skillOrders - tree.browse) % skillBranches;
                    tree.message.clear();
                }
                tree.browse = clock.skillOrders;
                if (clock.learnOrders != tree.learn && tree.shown >= 0 && !tree.pending) {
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

/// Leer, solange der Skillbaum zu ist.
inline std::string skillText(const fuhgame::entity::Registry& registry) {
    SkillTree tree;
    registry.each<SkillTree>([&](fuhgame::entity::Entity, const SkillTree& value) { tree = value; });
    return tree.shown < 0 ? std::string() : skillLine(tree.learned, tree.shown, tree.message);
}

} // namespace towerdefense
