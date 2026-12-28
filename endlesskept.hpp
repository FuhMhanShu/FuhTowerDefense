// Endlosmodus: der Zustand, den auch Uhr und Anzeige brauchen (endless.hpp hat den Ablauf).
#pragma once

#include "kept.hpp"
#include "enemies.hpp"

#include <array>
#include <cstdint>

namespace towerdefense {

constexpr const char* endlessMode = "hordensturm"; ///< in game.json unter "modes"

struct Endless {
    std::uint32_t seed = 1;
    int grade = -1;                 ///< Nummer in sturmGrades, -1: noch nicht gewählt
    int nights = 0;                 ///< schon belohnte Nächte
    int reward = 0;                 ///< > 0: Belohnung für diese Nacht steht noch aus
    // Nur für den Augenblick:
    bool over = false, record = false;
    double time = 0.0;              ///< Sekunden seit dem Morgen
    std::array<int, 3> best{};      ///< Rekord je Schwierigkeit, als der Lauf begann
};
inline bool endlessGame(const fuhgame::entity::Registry& registry) { return currentLevel(registry).mode == endlessMode; }
inline Endless currentEndless(const fuhgame::entity::Registry& registry) {
    Endless now;
    registry.each<Endless>([&](fuhgame::entity::Entity, const Endless& value) { now = value; });
    return now;
}
/// Eine Tafel ist offen: Die Zeit steht.
inline bool endlessOpen(const fuhgame::entity::Registry& registry) {
    const Endless now = currentEndless(registry);
    return endlessGame(registry) && (now.grade < 0 || now.over || now.reward > 0);
}

} // namespace towerdefense
