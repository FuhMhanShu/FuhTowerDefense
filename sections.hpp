// M3.1: Feste Bauabschnitte und ihre Ausbaustufen. Ohne Engine, geprüft in tests/sections_test.cpp.
#pragma once

#include <array>
#include <cmath>
#include <string>

namespace towerdefense {

struct Materials { int wood = 0, stone = 0, iron = 0; };

struct WallStage {
    const char* name;
    const char* model;
    Materials cost; // für den Ausbau von der Stufe davor
    float health;   // ein Zombie schlägt 1 je Sekunde ab, ein Tank 8 (enemies.hpp)
};

/// Stufe 0 ist der abgesteckte, noch leere Abschnitt.
constexpr std::array<WallStage, 4> wallStages{{{"leer", "wall-site", {}, 0.f},
                                               {"Zaun", "fence", {5, 0, 0}, 30.f},
                                               {"Palisade", "palisade", {12, 0, 0}, 120.f},
                                               {"Steinmauer", "stone-wall", {0, 10, 2}, 500.f}}};
// Zwei Reihen quer über den Markt, je fünf Abschnitte von Nord nach Süd: wall-1 bis wall-5 vor dem
// Markt, wall-6 bis wall-10 vor der Basis.
constexpr int rowLength = 5, wallCount = 2 * rowLength;

/// Reparatur: der Anteil der Stufe, der fehlt, aufgerundet; die Stufen darunter kosten nichts extra.
inline Materials repairCost(int stage, float health) {
    const auto& full = wallStages[std::size_t(stage)];
    const float missing = full.health > 0.f ? 1.f - health / full.health : 0.f;
    const auto part = [&](int amount) { return int(std::ceil(float(amount) * missing - 1e-4f)); };
    return {part(full.cost.wood), part(full.cost.stone), part(full.cost.iron)};
}

/// Umweg in Metern, den Zombies noch laufen, statt eine Mauer einzuschlagen. Durch die Gassen rund um den
/// Markt sind es etwa 100 m, eine Lücke in der Reihe kostet nur wenige Meter.
constexpr float acceptedDetour = 60.f;

/// Darunter zeigt der Abschnitt sein beschädigtes Modell.
constexpr float damagedShare = 0.6f;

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
