// Wilmas vier Aspekte als Tafel (hud::HudBoard): je Aspekt ein Pfad mit fünf Rängen. Rang 1 und 3 bringen eine Fähigkeit,
// Rang 5 die Meisterschaft, jeder Rang bessere Werte. Regeln: gear.hpp, Wirkung im Spiel: growth.hpp.
#pragma once

#include "growth.hpp"
#include "held.hpp"
#include "slots.hpp"
#include "walls.hpp"

#include <fuhgame/hud/game_hud.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace towerdefense {

inline std::string aspectPercent(float share) { return std::to_string(int(std::lround(100.f * share))) + " %"; }
/// Was ein Aspekt auf diesem Rang dauerhaft bringt.
inline std::vector<std::string> aspectEffects(int branch, int rank) {
    const auto at = std::size_t(rank);
    if (branch == BladeAspect) return {"+" + aspectPercent(skillDamage[at]) + " Schaden"};
    if (branch == StormAspect) return {"Hiebe funken: " + aspectPercent(skillSpark[at]) + " auf " + std::to_string(1 + rank / 3) + (rank >= 3 ? " Nachbarn" : " Nachbar")};
    if (branch == GuardAspect) return {"+" + std::to_string(int(skillHealth[at])) + " Leben", "+" + aspectPercent(skillArmour[at]) + " Schutz"};
    return {"+" + aspectPercent(skillSpeed[at]) + " Tempo, +" + aspectPercent(skillRest[at]) + " Erholung", "+" + aspectPercent(skillLoot[at]) + " Beute"};
}

inline void aspectHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    const Growth growth = currentGrowth(registry);
    if (growth.view != Growth::SkillView) return;
    using fuhgl::math::Vec3;
    constexpr Vec3 colours[heroBranches] = {{.93f, .40f, .26f}, {.38f, .66f, .98f}, {.98f, .76f, .24f}, {.46f, .78f, .36f}};
    constexpr const char* emblems[heroBranches] = {"learn-0", "bolt", "halt", "learn-1"};
    const auto idOf = [](int branch, int rank) { return "aspect-" + std::to_string(branch) + "-" + std::to_string(rank); };
    const auto abilityAt = [](int branch, int rank) -> const AbilityKind* {
        for (const auto& kind : abilityKinds) if (kind.branch == branch && kind.rank == rank) return &kind;
        return nullptr;
    };
    const int branch = std::clamp(growth.branch, 0, heroBranches - 1), rank = growth.rank > 0 ? std::min(growth.rank, int(heroSkillLevels)) : std::min(growth.learned[std::size_t(branch)] + 1, int(heroSkillLevels));
    const int points = growth.points();

    fuhgame::hud::HudBoard board;
    board.title = "Wilmas Aspekte, Stufe " + std::to_string(growth.level()) + ": " + (points == 1 ? "1 Punkt frei" : std::to_string(points) + " Punkte frei");
    board.picture = "aspekte";
    for (int b = 0; b < heroBranches; ++b)
        for (int r = 1; r <= heroSkillLevels; ++r) {
            const int learned = growth.learned[std::size_t(b)];
            const auto* ability = abilityAt(b, r);
            fuhgame::hud::HudBoard::Mark mark;
            mark.button.id = idOf(b, r);
            mark.button.picture = ability ? ability->id : r == heroSkillLevels ? "star" : emblems[b];
            mark.button.title = ability ? ability->name : r == heroSkillLevels ? masteryNames[std::size_t(b)] : "Rang " + std::to_string(r);
            mark.button.tint = r <= learned ? colours[b] : Vec3{.62f, .60f, .58f};
            mark.button.chosen = b == branch && r == rank;
            if (r == learned + 1 && points > 0) mark.button.badge = "+";
            mark.x = .047f + .25f * float(b);
            mark.y = .90f - .165f * float(r - 1); // von unten nach oben
            if (ability) mark.text = std::string("Taste ") + ability->key;
            else if (r == heroSkillLevels) mark.text = "Meisterschaft";
            board.marks.push_back(std::move(mark));
            if (r > 1) board.links.push_back({idOf(b, r - 1), idOf(b, r), r <= learned});
        }

    for (int b = 0; b < heroBranches; ++b) board.labels.push_back({heroBranchNames[std::size_t(b)], .121f + .25f * float(b), .115f, 21.f});

    const int learned = growth.learned[std::size_t(branch)];
    const auto* ability = abilityAt(branch, rank);
    std::string text = ability ? ability->text : rank == heroSkillLevels ? masteryTexts[std::size_t(branch)] : "Alles, was dieser Aspekt schon kann, wird stärker.";
    board.info = fuhgame::hud::HudInfo{ability ? ability->id : rank == heroSkillLevels ? "star" : emblems[branch],
                                       ability ? ability->name : rank == heroSkillLevels ? masteryNames[std::size_t(branch)] : std::string(heroBranchNames[std::size_t(branch)]) + ", Rang " + std::to_string(rank),
                                       text, float(learned) / float(heroSkillLevels), std::string(heroBranchNames[std::size_t(branch)]) + " " + std::to_string(learned) + "/" + std::to_string(heroSkillLevels)};
    board.details.push_back("Mit Rang " + std::to_string(rank) + " insgesamt:");
    for (auto& line : aspectEffects(branch, rank)) board.details.push_back("  " + line);
    if (ability) board.details.push_back("Wieder bereit nach " + std::to_string(int(std::lround(growth.wait(HeroAbility(ability - abilityKinds.data()))))) + " s");
    if (rank <= learned) board.details.push_back("Gelernt.");
    else if (rank > learned + 1) board.details.push_back("Zuerst Rang " + std::to_string(learned + 1) + ".");
    if (learned < heroSkillLevels) {
        fuhgame::hud::HudButton learn{"learn-" + std::to_string(branch), "up", std::string(heroBranchNames[std::size_t(branch)]) + " auf Rang " + std::to_string(learned + 1)};
        learn.enabled = points > 0;
        learn.chosen = points > 0;
        board.buttons.push_back(std::move(learn));
    }
    board.buttons.push_back({"hero-skills", "close", "Schließen", "K"});
    hud.board = std::move(board);
}

/// Der Runenkreis flickt Türme und Mauern in der Nähe. Läuft vor deren Systemen; die lesen den neuen Stand.
inline fuhgame::project::NativeSystem mendSystem() {
    using namespace fuhgame;
    return {{"tower-defense.mend", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<runtime::Obstacle>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                std::vector<entity::Entity> done;
                std::vector<Mending> all;
                registry.each<Mending>([&](entity::Entity entity, Mending& mending) { done.push_back(entity); all.push_back(mending); });
                for (const auto entity : done) registry.destroy(entity);
                if (all.empty()) return;
                Walls walls;
                BuildSelection towers;
                registry.each<Walls>([&](entity::Entity, const Walls& value) { walls = value; });
                registry.each<BuildSelection>([&](entity::Entity, const BuildSelection& value) { towers = value; });
                for (const auto& mending : all)
                    registry.each<runtime::Obstacle>([&](entity::Entity, runtime::Obstacle& obstacle) {
                        if (std::find(mending.places.begin(), mending.places.end(), obstacle.at) == mending.places.end()) return;
                        float full = 0.f;
                        if (const auto wall = walls.stage.find(obstacle.at); wall != walls.stage.end()) full = stageOf(obstacle.at, wall->second).health;
                        else if (const auto tower = towers.built.find(obstacle.at); tower != towers.built.end()) full = towerHealth[std::size_t(tower->second.level)];
                        if (full > 0.f && obstacle.health > 0.f) obstacle.health = std::min(full, obstacle.health + mending.share * full);
                    });
            }};
}

} // namespace towerdefense
