// M3.1/M3.4: Feste Bauabschnitte (Mauern, Tore, Gräben) und ihre Ausbaustufen. Ohne Engine, geprüft in tests/sections_test.cpp.
#pragma once

#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

struct Materials { int wood = 0, stone = 0, iron = 0; };

struct WallStage {
    const char* name;
    const char* model;
    Materials cost; // für den Ausbau von der Stufe davor
    float health;   // 0: nicht einzuschlagen; ein Zombie schlägt 1 je Sekunde ab, ein Tank 8 (enemies.hpp)
};

/// Stufe 0 ist der abgesteckte, noch leere Abschnitt.
constexpr std::array<WallStage, 4> wallStages{{{"leer", "wall-site", {}, 0.f},
                                               {"Zaun", "fence", {5, 0, 0}, 30.f},
                                               {"Palisade", "palisade", {12, 0, 0}, 120.f},
                                               {"Steinmauer", "stone-wall", {0, 10, 2}, 500.f}}};
/// In der Mitte jeder Reihe: nachts (oder tags) mit T auf und zu.
constexpr std::array<WallStage, 3> gateStages{{{"leer", "wall-site", {}, 0.f},
                                               {"Holztor", "gate", {6, 0, 1}, 80.f},
                                               {"Eisentor", "iron-gate", {0, 6, 3}, 350.f}}};
/// Vor den Mauern: Kein Zombie kommt hinüber, aber vor dem Tor bleibt immer der Weg frei.
constexpr std::array<WallStage, 2> ditchStages{{{"leer", "ditch-site", {}, 0.f}, {"Spießgraben", "ditch", {8, 0, 0}, 0.f}}};

// Zwei Reihen quer über den Markt, je fünf Abschnitte von Nord nach Süd: wall-1 bis wall-5 vor dem
// Markt, wall-6 bis wall-10 vor der Basis. wall-3 und wall-8 sind Tore; vor allen anderen liegt ein
// Graben gleicher Nummer (ditch-1, ditch-2, ditch-4 ...).
constexpr int rowLength = 5, wallCount = 2 * rowLength;
constexpr bool isGate(int number) { return number % rowLength == 3; }
constexpr float gateGap = 1.9f; // halbe Durchfahrt des offenen Tors in Metern

inline bool isWall(const std::string& id) { return id.rfind("wall-", 0) == 0; }
inline bool isDitch(const std::string& id) { return id.rfind("ditch-", 0) == 0; }
inline bool isSection(const std::string& id) { return isWall(id) || isDitch(id); }
inline int numberOf(const std::string& id) { return std::stoi(id.substr(id.find('-') + 1)); }
inline bool isGate(const std::string& id) { return isWall(id) && isGate(numberOf(id)); }

inline std::vector<std::string> sectionIds() {
    std::vector<std::string> ids;
    for (int i = 1; i <= wallCount; ++i) {
        ids.push_back("wall-" + std::to_string(i));
        if (!isGate(i)) ids.push_back("ditch-" + std::to_string(i));
    }
    return ids;
}

inline int stageCount(const std::string& id) {
    return int(isDitch(id) ? ditchStages.size() : isGate(id) ? gateStages.size() : wallStages.size());
}
inline const WallStage& stageOf(const std::string& id, int stage) {
    const auto at = std::size_t(stage);
    return isDitch(id) ? ditchStages[at] : isGate(id) ? gateStages[at] : wallStages[at];
}

/// Reparatur: der Anteil der Stufe, der fehlt, aufgerundet; die Stufen darunter kosten nichts extra.
inline Materials repairCost(const WallStage& full, float health) {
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
