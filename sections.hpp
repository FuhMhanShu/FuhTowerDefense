// M3.1: Feste Bauabschnitte und ihre Ausbaustufen. Ohne Engine, geprüft in tests/sections_test.cpp.
#pragma once

#include <array>
#include <string>

namespace towerdefense {

struct Materials { int wood = 0, stone = 0, iron = 0; };

struct WallStage {
    const char* name;
    const char* model;
    Materials cost; // für den Ausbau von der Stufe davor
};

/// Stufe 0 ist der abgesteckte, noch leere Abschnitt.
constexpr std::array<WallStage, 4> wallStages{{{"leer", "wall-site", {}},
                                               {"Zaun", "fence", {5, 0, 0}},
                                               {"Palisade", "palisade", {12, 0, 0}},
                                               {"Steinmauer", "stone-wall", {0, 10, 2}}}};
constexpr int wallCount = 8; // wall-1 bis wall-4 vor dem Markt, wall-5 bis wall-8 vor der Basis
constexpr Materials startMaterials{10, 0, 0}, chestMaterials{8, 5, 1};

inline std::string costText(const Materials& cost) {
    std::string text;
    const auto add = [&](int amount, const char* name) {
        if (amount > 0) text += (text.empty() ? "" : ", ") + std::to_string(amount) + " " + name;
    };
    add(cost.wood, "Holz");
    add(cost.stone, "Stein");
    add(cost.iron, "Eisen");
    return text;
}

} // namespace towerdefense
