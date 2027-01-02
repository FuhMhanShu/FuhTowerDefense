// Wilmas Können als Tafel (hud::HudBoard): Klinge, Hüterin und die zwei Wege ihrer Klasse, je fünf Ränge. Rang 1 und 3 bringen eine Fähigkeit,
// Rang 5 die Meisterschaft, jeder Rang bessere Werte. Regeln: gear.hpp, Wirkung im Spiel: growth.hpp.
#pragma once

#include "growth.hpp"
#include "held.hpp"
#include "slots.hpp"
#include "texts.hpp"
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
    if (branch == BladeAspect) return {tr("aspect.effect.damage", {{"share", aspectPercent(skillDamage[at])}})};
    if (branch == StormAspect) return {trn("aspect.effect.spark", 1 + rank / 3, {{"share", aspectPercent(skillSpark[at])}})};
    if (branch == GuardAspect) return {tr("aspect.effect.health", {{"points", int(skillHealth[at])}}), tr("aspect.effect.armour", {{"share", aspectPercent(skillArmour[at])}})};
    if (branch == BrewAspect) return {tr("aspect.effect.brew", {{"share", aspectPercent(skillBrew[at])}})};
    if (branch == AmbushAspect) return {tr("aspect.effect.critical", {{"share", aspectPercent(skillCritical[at])}})};
    return {tr("aspect.effect.speed", {{"speed", aspectPercent(skillSpeed[at])}, {"rest", aspectPercent(skillRest[at])}}), tr("aspect.effect.loot", {{"share", aspectPercent(skillLoot[at])}})};
}

inline void aspectHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    const Growth growth = currentGrowth(registry);
    if (growth.view != Growth::SkillView) return;
    using fuhgl::math::Vec3;
    constexpr Vec3 colours[heroBranches] = {{.93f, .40f, .26f}, {.38f, .66f, .98f}, {.98f, .76f, .24f}, {.46f, .78f, .36f}, {.72f, .42f, .86f}, {.62f, .66f, .74f}};
    constexpr const char* emblems[heroBranches] = {"learn-0", "bolt", "halt", "learn-1", "flask", "ambush"};
    const auto idOf = [](int branch, int rank) { return "aspect-" + std::to_string(branch) + "-" + std::to_string(rank); };
    const auto abilityAt = [](int branch, int rank) -> const AbilityKind* {
        for (const auto& kind : abilityKinds) if (kind.branch == branch && kind.rank == rank) return &kind;
        return nullptr;
    };
    const int branch = growth.branch >= 0 && growth.branch < heroBranches && growth.open(growth.branch) ? growth.branch : int(BladeAspect), rank = growth.rank > 0 ? std::min(growth.rank, int(heroSkillLevels)) : std::min(growth.learned[std::size_t(branch)] + 1, int(heroSkillLevels));
    const int points = growth.points();

    fuhgame::hud::HudBoard board;
    board.title = trn("aspect.title", points, {{"level", growth.level()}});
    board.picture = "aspekte";
    const int calling = growth.calling;
    const int look = growth.look;
    std::array<int, 4> columns{BladeAspect, GuardAspect, -1, -1}; // -1: gehört zu einer Klasse, die sie noch nicht hat
    if (calling >= 0) columns[2] = callingKinds[std::size_t(calling)].ways[0], columns[3] = callingKinds[std::size_t(calling)].ways[1];
    const bool day = currentClock(registry).phase == Phase::Day, classes = look >= 0 || calling < 0;
    if (classes) columns[2] = columns[3] = -1;
    for (std::size_t c = 0; c < columns.size(); ++c) {
        const int b = columns[c];
        if (b < 0) continue;
        for (int r = 1; r <= heroSkillLevels; ++r) {
            const int learned = growth.learned[std::size_t(b)];
            const auto* ability = abilityAt(b, r);
            fuhgame::hud::HudBoard::Mark mark;
            mark.button.id = idOf(b, r);
            mark.button.picture = ability ? ability->id : r == heroSkillLevels ? "star" : emblems[b];
            mark.button.title = ability ? ability->name.str() : r == heroSkillLevels ? masteryNames[std::size_t(b)].str() : tr("aspect.rank", {{"rank", r}});
            mark.button.tint = r <= learned ? colours[b] : Vec3{.62f, .60f, .58f};
            mark.button.chosen = b == branch && r == rank;
            if (r == learned + 1 && points > 0) mark.button.badge = "+";
            mark.x = .047f + .25f * float(c);
            mark.y = .90f - .165f * float(r - 1); // von unten nach oben
            if (const int place = ability ? growth.placeOf(HeroAbility(ability - abilityKinds.data())) : -1; ability)
                mark.text = tr("aspect.key", {{"key", place >= 0 ? std::to_string(place + 1) : shownKey(ability->key)}});
            else if (r == heroSkillLevels) mark.text = tr("aspect.mastery");
            board.marks.push_back(std::move(mark));
            if (r > 1) board.links.push_back({idOf(b, r - 1), idOf(b, r), r <= learned});
        }
        board.labels.push_back({heroBranchNames[std::size_t(b)], .121f + .25f * float(c), .115f, 21.f});
    }
    board.buttons.clear();
    if (calling >= 0) board.labels.push_back({tr("class.title", {{"class", callingKinds[std::size_t(calling)].name}}), .745f, .055f, 21.f});
    if (classes) { // rechts stehen die Klassen zur Wahl
        for (int i = 0; i < heroCallings; ++i) {
            const auto& kind = callingKinds[std::size_t(i)];
            const bool met = growth.taught >> i & 1u;
            fuhgame::hud::HudBoard::Mark mark;
            mark.button.id = std::string("class-") + kind.id;
            mark.button.picture = met ? mark.button.id : "lock";
            mark.button.title = met ? kind.name.str() : tr("class.unknown");
            mark.button.chosen = met && look == i;
            mark.button.enabled = met;
            mark.x = .547f + .25f * float(i % 2);
            mark.y = .30f + .33f * float(i / 2);
            board.marks.push_back(std::move(mark));
        }
        board.info = fuhgame::hud::HudInfo{"star", tr("class.none"), growth.known() < callingsToChoose ? tr("class.none.text", {{"count", growth.known()}}) : tr("class.ready.text"), -1.f, ""};
        if (look >= 0 && (growth.taught >> look & 1u)) {
            const auto& kind = callingKinds[std::size_t(look)];
            board.info = fuhgame::hud::HudInfo{std::string("class-") + kind.id, kind.name, kind.text, -1.f, ""};
            board.details = {tr("class.learned-from", {{"teacher", kind.teacher}}), tr("class.ways", {{"one", heroBranchNames[std::size_t(kind.ways[0])]}, {"two", heroBranchNames[std::size_t(kind.ways[1])]}})};
            for (const auto& ability : abilityKinds) if (ability.branch == kind.ways[0] || ability.branch == kind.ways[1]) board.details.push_back("  " + ability.name.str());
            if (look == calling) board.details.push_back(tr("class.now"));
            else if (growth.known() < callingsToChoose) board.details.push_back(tr("class.none.text", {{"count", growth.known()}}));
            else if (!day) board.details.push_back(tr("class.night"));
            else if (calling >= 0 && !growth.mayChoose(look, currentClock(registry).day)) board.details.push_back(tr("class.today"));
            else board.details.push_back(tr("class.refund"));
            if (look != calling) {
                fuhgame::hud::HudButton choose{std::string("choose-") + kind.id, "up", tr("class.choose", {{"class", kind.name}})};
                choose.enabled = choose.chosen = day && growth.mayChoose(look, currentClock(registry).day);
                board.buttons.push_back(std::move(choose));
            }
        }
        if (look >= 0) {
            board.buttons.push_back({"class-change", "turn", tr("class.back")});
            board.buttons.push_back({"hero-skills", "close", tr("common.close"), "K"});
            hud.board = std::move(board);
            return;
        }
    }
    if (classes && growth.rank <= 0) { // solange nichts gewählt ist, erklärt die Tafel die Klassen
        board.buttons.push_back({"hero-skills", "close", tr("common.close"), "K"});
        hud.board = std::move(board);
        return;
    }
    board.details.clear();

    const int learned = growth.learned[std::size_t(branch)];
    const auto* ability = abilityAt(branch, rank);
    std::string text = ability ? ability->text.str() : rank == heroSkillLevels ? masteryTexts[std::size_t(branch)].str() : tr("aspect.stronger");
    board.info = fuhgame::hud::HudInfo{ability ? ability->id : rank == heroSkillLevels ? "star" : emblems[branch],
                                       ability ? ability->name.str() : rank == heroSkillLevels ? masteryNames[std::size_t(branch)].str() : tr("aspect.branch-rank", {{"aspect", heroBranchNames[std::size_t(branch)]}, {"rank", rank}}),
                                       text, float(learned) / float(heroSkillLevels), std::string(heroBranchNames[std::size_t(branch)]) + " " + std::to_string(learned) + "/" + std::to_string(heroSkillLevels)};
    board.details.push_back(tr("aspect.total", {{"rank", rank}}));
    for (auto& line : aspectEffects(branch, rank)) board.details.push_back("  " + line);
    if (ability) board.details.push_back(tr("aspect.wait", {{"seconds", int(std::lround(growth.wait(HeroAbility(ability - abilityKinds.data()))))}}));
    if (rank <= learned) board.details.push_back(tr("aspect.learned"));
    else if (rank > learned + 1) board.details.push_back(tr("aspect.first", {{"rank", learned + 1}}));
    if (learned < heroSkillLevels) {
        fuhgame::hud::HudButton learn{"learn-" + std::to_string(branch), "up", tr("aspect.learn", {{"aspect", heroBranchNames[std::size_t(branch)]}, {"rank", learned + 1}})};
        learn.enabled = points > 0;
        learn.chosen = points > 0;
        board.buttons.push_back(std::move(learn));
    }
    if (ability && rank <= learned) {
        const int place = growth.placeOf(HeroAbility(ability - abilityKinds.data()));
        board.buttons.push_back({std::string("place-") + ability->id, "turn", place >= 0 ? tr("aspect.place", {{"key", place + 1}}) : tr("aspect.no-place")});
    }
    if (calling >= 0 && growth.known() >= callingsToChoose && board.buttons.size() < 3) board.buttons.push_back({"class-change", "turn", tr("class.change")});
    board.buttons.push_back({"hero-skills", "close", tr("common.close"), "K"});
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
