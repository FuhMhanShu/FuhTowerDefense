// M4: Skillbaum, drei Zweige mit je drei Stufen für alle Türme. Geprüft in tests/towers_test.cpp.
#pragma once

#include "texts.hpp"
#include "towers.hpp"

#include <array>
#include <string>

namespace towerdefense {

constexpr int skillLevels = 3;
enum SkillBranch { DamageSkill, RangeSkill, SpecialSkill, skillBranches };

using Skills = std::array<int, skillBranches>; // gelernte Stufen, 0 bis 3

constexpr std::array<Word, skillBranches> skillNames{"skill.damage", "skill.range", "skill.special"};
inline std::array<int, skillLevels> skillCost{}; // Skillpunkte je Stufe
inline int nightPoints = 0; // je überstandener Nacht; Gegner: EnemyType::points

// Anteil je Stufe aus balance.json; Stufe 0 ist ungelernt.
using SkillBonus = std::array<float, skillLevels + 1>;
inline SkillBonus damageBonus{}, rangeBonus{},
    reloadBonus{}, // Spezial der Armbrust: lädt schneller
    splashBonus{}, // Spezial des Katapults: größerer Einschlag
    slowBonus{},   // Spezial des Frostturms: bremst stärker (Punkte, nicht Anteil)
    manaBonus{};   // Spezial der Magie: braucht weniger Mana

/// Werte einer Turmstufe mit den gelernten Skills.
inline TowerLevel withSkills(int type, TowerLevel level, const Skills& skills) {
    level.damage *= 1.f + damageBonus[std::size_t(skills[DamageSkill])];
    level.range *= 1.f + rangeBonus[std::size_t(skills[RangeSkill])];
    const auto special = std::size_t(skills[SpecialSkill]);
    if (type == 0) level.interval *= 1.f - reloadBonus[special];
    if (type == 1) level.splash *= 1.f + splashBonus[special];
    if (type == 2) level.slow += slowBonus[special];
    if (type == magicTower) level.mana *= 1.f - manaBonus[special];
    return level;
}

inline std::string percent(float share) { return std::to_string(int(share * 100.f + .5f)) + " %"; }

/// Was eine Stufe insgesamt bringt, für die Anzeige.
inline std::string skillEffect(int branch, int level) {
    const auto at = std::size_t(level);
    if (branch == DamageSkill) return tr("aspect.effect.damage", {{"share", percent(damageBonus[at])}});
    if (branch == RangeSkill) return tr("skill.effect.range", {{"share", percent(rangeBonus[at])}});
    return tr("skill.effect.special", {{"reload", percent(reloadBonus[at])}, {"splash", percent(splashBonus[at])}, {"slow", percent(slowBonus[at])}, {"mana", percent(manaBonus[at])}});
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Anzeige des geöffneten Zweigs; die Engine erlaubt höchstens 120 Byte je Zeile.
inline std::string skillLine(const Skills& learned, int branch, const std::string& message) {
    const int level = learned[std::size_t(branch)];
    const std::string head = message + skillNames[std::size_t(branch)].str() + " " + std::to_string(level) + "/" + std::to_string(skillLevels);
    if (level >= skillLevels) return head + ": " + skillEffect(branch, level) + ", K";
    return head + ", L lernt: " + skillEffect(branch, level + 1) + " (" + std::to_string(skillCost[std::size_t(level)]) + " P), K";
}

} // namespace towerdefense
