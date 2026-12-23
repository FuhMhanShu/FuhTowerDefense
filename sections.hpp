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
// Zwei Reihen quer über den Markt, je fünf Abschnitte von Nord nach Süd: wall-1 bis wall-5 vor dem
// Markt, wall-6 bis wall-10 vor der Basis.
constexpr int rowLength = 5, wallCount = 2 * rowLength;

/// Solange Zombies Mauern noch nicht angreifen (M3.3), muss in jeder Reihe eine Lücke bleiben.
/// `stage(n)`: Stufe von Abschnitt n (ab 1).
template <class Stage> bool lastGap(int number, const Stage& stage) {
    if (stage(number) > 0) return false;
    const int first = (number - 1) / rowLength * rowLength + 1;
    for (int n = first; n < first + rowLength; ++n)
        if (n != number && stage(n) == 0) return false;
    return true;
}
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
