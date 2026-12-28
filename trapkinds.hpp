// M4: Fallenarten. Geprüft in tests/sections_test.cpp.
#pragma once

#include "sections.hpp"
#include "texts.hpp"
#include "towers.hpp"

#include <array>
#include <string>
#include <vector>

namespace towerdefense {

struct TrapKind {
    const char* id;     ///< Anfang der Platzierungen, z. B. "boulder-1"
    Word name;
    int places;
    Materials cost{};
    float push = 0.f; ///< so weit fliegen die Getroffenen, Meter
    float damage = 0.f, radius = 1.f; ///< Stein: Radius der Kugel; Fass: Umkreis der Explosion; Balken: Länge
};

inline std::array<TrapKind, 3> trapKinds{{{"boulder", "trap.boulder", 2}, {"barrel", "trap.barrel", 4}, {"beam", "trap.beam", 2}}}; // Zahlen: balance.json
inline float fuseSeconds = 0.f;  // so lange zischt ein Fass, das von etwas anderem gezündet wird
inline float boulderSpeed = 0.f; // Meter je Sekunde beim Loslassen
inline float beamSpeed = 0.f;    // Radiant je Sekunde
inline float beamTurns = 0.f;    // Umdrehungen je Auslösung
inline float beamBrake = 0.f;    // Anteil Schwung, den jeder Treffer kostet
inline float beamReload = 0.f;   // Sekunden bis zur nächsten Auslösung in derselben Nacht
// Feuer (fire.hpp), aus balance.json ("fire")
inline float burnDamage = 0.f, burnSeconds = 0.f; // je Sekunde; so lange brennt ein Untoter weiter
inline float burnSpread = 0.f;                    // so nah springen die Flammen über, Meter
inline int burnChain = 0;                         // so oft hintereinander
inline float ditchSeconds = 0.f, ditchReach = 0.f;    // Ölgraben: Dauer, Hitze über den Rand hinaus
inline float puddleSeconds = 0.f, barrelPuddle = 0.f; // brennende Pfütze eines Fasses: Dauer, Radius
inline float fireInRain = 1.f;                    // Anteil der Dauer bei vollem Regen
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

inline int usualTraps() { int all = 0; for (const auto& kind : trapKinds) all += kind.places; return all; }
inline int mostTraps() { return usualTraps() + moreTraps; }
/// Preis der nächsten Falle, wenn schon `armed` scharf sind.
inline Materials trapPrice(const TrapKind& kind, int armed) {
    const float factor = priceFactor(armed, usualTraps());
    const auto part = [&](int amount) { return int(std::lround(float(amount) * factor)); };
    Materials cost = kind.cost;
    cost.wood = part(cost.wood), cost.stone = part(cost.stone), cost.iron = part(cost.iron);
    return cost;
}

} // namespace towerdefense
