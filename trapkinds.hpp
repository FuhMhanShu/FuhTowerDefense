// M4: Fallenarten. Ohne Engine, geprüft in tests/sections_test.cpp.
#pragma once

#include "sections.hpp"

#include <array>
#include <string>
#include <vector>

namespace towerdefense {

struct TrapKind {
    const char* id;     ///< Anfang der Platzierungen, z. B. "boulder-1"
    const char* name;
    int places;
    Materials cost;
    float damage, radius; ///< Stein: Radius der Kugel; Fass: Umkreis der Explosion
};

constexpr std::array<TrapKind, 2> trapKinds{{{"boulder", "Rollstein", 2, {4, 8, 0}, 20.f, 1.1f},
                                             {"barrel", "Pulverfass", 4, {3, 0, 1}, 12.f, 4.5f}}};
constexpr float fuseSeconds = .35f;  // so lange zischt ein Fass, das von etwas anderem gezündet wird
constexpr float boulderSpeed = 11.f; // Meter je Sekunde beim Loslassen

inline const TrapKind* trapKind(const std::string& id) {
    for (const auto& kind : trapKinds)
        if (id.rfind(std::string(kind.id) + "-", 0) == 0) return &kind;
    return nullptr;
}

inline std::vector<std::string> trapIds() {
    std::vector<std::string> ids;
    for (const auto& kind : trapKinds)
        for (int i = 1; i <= kind.places; ++i) ids.push_back(std::string(kind.id) + "-" + std::to_string(i));
    return ids;
}

} // namespace towerdefense
