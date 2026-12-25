// M4: Fallenarten. Geprüft in tests/sections_test.cpp.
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
    Materials cost{};
    float push = 0.f; ///< so weit fliegen die Getroffenen, Meter
    float damage = 0.f, radius = 1.f; ///< Stein: Radius der Kugel; Fass: Umkreis der Explosion; Balken: Länge
};

inline std::array<TrapKind, 3> trapKinds{{{"boulder", "Rollstein", 2}, {"barrel", "Pulverfass", 4}, {"beam", "Balkenfalle", 2}}}; // Zahlen: balance.json
inline float fuseSeconds = 0.f;  // so lange zischt ein Fass, das von etwas anderem gezündet wird
inline float boulderSpeed = 0.f; // Meter je Sekunde beim Loslassen
inline float beamSpeed = 0.f;    // Radiant je Sekunde
inline float beamTurns = 0.f;    // Umdrehungen je Auslösung
inline float beamBrake = 0.f;    // Anteil Schwung, den jeder Treffer kostet
inline float beamReload = 0.f;   // Sekunden bis zur nächsten Auslösung in derselben Nacht
constexpr float beamHub = 1.15f; // Höhe des Balkens über dem Boden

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
