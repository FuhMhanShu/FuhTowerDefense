// M3.1/M3.4: Feste Bauabschnitte (Mauern, Tore, Gräben) und ihre Ausbaustufen. Geprüft in tests/sections_test.cpp.
#pragma once

#include "texts.hpp"

#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

struct Materials { int wood = 0, stone = 0, iron = 0; };

struct WallStage {
    Word name;
    const char* model;
    Materials cost{}; // für den Ausbau von der Stufe davor
    float health = 0.f; // 0: nicht einzuschlagen; ein Zombie schlägt 1 je Sekunde ab, ein Tank 8 (enemies.hpp)
};

/// Stufe 0 ist der abgesteckte, noch leere Abschnitt. Kosten und Leben lädt loadBalance() aus balance.json.
inline std::array<WallStage, 4> wallStages{{{"section.empty", "wall-site"}, {"section.fence", "fence"}, {"section.palisade", "palisade"}, {"section.stone-wall", "stone-wall"}}};
/// In der Mitte jeder Reihe: nachts (oder tags) mit T auf und zu.
inline std::array<WallStage, 3> gateStages{{{"section.empty", "wall-site"}, {"section.gate", "gate"}, {"section.iron-gate", "iron-gate"}}};
/// Vor den Mauern: Kein Zombie kommt hinüber, aber vor dem Tor bleibt immer der Weg frei.
inline std::array<WallStage, 3> ditchStages{{{"section.empty", "ditch-site"}, {"section.ditch", "ditch"}, {"section.oil-ditch", "oil-ditch"}}};

// Zwei Reihen quer über den Markt, je fünf Abschnitte von Nord nach Süd: wall-1 bis wall-5 vor dem
// Markt, wall-6 bis wall-10 vor der Basis. wall-3 und wall-8 sind Tore; vor allen anderen liegt ein
// Graben gleicher Nummer (ditch-1, ditch-2, ditch-4 ...).
constexpr int rowLength = 5, wallCount = 2 * rowLength;
constexpr bool isGate(int number) { return number <= wallCount && number % rowLength == 3; }
// Frei gezogene Abschnitte (placing.hpp) zählen weiter: wall-11, ditch-11 und eigene Tore gate-11.
constexpr float sectionLength = 7.f, wallHalf = .5f, ditchHalf = 1.4f; // Meter: Länge und halbe Dicken
constexpr float gateGap = 1.9f; // halbe Durchfahrt des offenen Tors in Metern

inline bool isFreeGate(const std::string& id) { return id.rfind("gate-", 0) == 0; }
inline bool isWall(const std::string& id) { return id.rfind("wall-", 0) == 0 || isFreeGate(id); }
inline bool isDitch(const std::string& id) { return id.rfind("ditch-", 0) == 0; }
inline bool isSection(const std::string& id) { return isWall(id) || isDitch(id); }
inline int numberOf(const std::string& id) { return std::stoi(id.substr(id.find('-') + 1)); }
inline bool isGate(const std::string& id) { return isFreeGate(id) || (isWall(id) && isGate(numberOf(id))); }
inline bool isFreeSection(const std::string& id) { return isSection(id) && numberOf(id) > wallCount; }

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
inline float acceptedDetour = 0.f;

/// Bleibt kein anderer Weg, füllen die Untoten einen Graben auf. So viele Schläge braucht es, und so viele Meter Umweg gehen sie lieber.
inline float ditchFill = 0.f;
constexpr float ditchDetour = 400.f;

/// Darunter zeigt der Abschnitt sein beschädigtes Modell.
constexpr float damagedShare = 0.6f;

inline Materials chestMaterials{}; // der Anfangsbestand steht in game.json
inline int chestGold = 0;

inline std::string costText(const Materials& cost) {
    std::string text;
    const auto add = [&](int amount, const char* name) {
        if (amount > 0) text += (text.empty() ? "" : ", ") + tr(name, {{"count", amount}});
    };
    add(cost.wood, "goods.wood");
    add(cost.stone, "goods.stone");
    add(cost.iron, "goods.iron");
    return text;
}

} // namespace towerdefense
