// M4: Turmarten und ihre Stufen. Geprüft in tests/towers_test.cpp.
#pragma once

#include <array>
#include <string>

namespace towerdefense {

constexpr int towerSlots = 5, towerLevels = 3;

struct TowerLevel {
    int cost = 0;   ///< Gold: Bau bzw. Ausbau von der Stufe davor
    float damage = 0.f, interval = 1.f, range = 0.f;
    float splash = 0.f; ///< Umkreis des Treffers in Metern, 0 = nur das Ziel
    float slow = 0.f, slowSeconds = 0.f; ///< so viel langsamer (0..1), so lange
};

struct TowerType {
    const char* id;    ///< Modelle "<id>" (obendrauf), "<id>-shot" (Geschoss) und "<id>-hit" (Einschlag)
    const char* name;
    float minRange = 0.f, speed = 0.f, arc = 0.f, muzzle = 0.f; ///< kleinster Abstand, Geschoss: m/s, Bogenhöhe, Abschusshöhe
    std::array<TowerLevel, towerLevels> levels{};
};

// Armbrust: Einzelziele. Katapult: Gruppen, aber nichts vor den eigenen Füßen. Frost: kaum Schaden, hält auf.
// Hier stehen nur Namen, die Zahlen lädt loadBalance() aus balance.json.
inline std::array<TowerType, 3> towerTypes{{{"archer", "Armbrust"}, {"catapult", "Katapult"}, {"frost", "Frost"}}};

/// Leben je Stufe; nur Werfer treffen Türme. Am Morgen ist alles wieder heil, Zerstörtes ist weg.
inline std::array<float, towerLevels> towerHealth{};

inline std::string levelText(int level) { return " Stufe " + std::to_string(level + 1); }

/// Schaden je Sekunde an einem einzelnen Ziel.
constexpr float damagePerSecond(const TowerLevel& level) { return level.damage / level.interval; }

} // namespace towerdefense
