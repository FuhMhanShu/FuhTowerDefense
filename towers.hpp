// M4: Turmarten und ihre Stufen. Ohne Engine, geprüft in tests/towers_test.cpp.
#pragma once

#include <array>
#include <string>

namespace towerdefense {

constexpr int towerSlots = 5, towerLevels = 3;

struct TowerLevel {
    int cost;       ///< Gold: Bau bzw. Ausbau von der Stufe davor
    float damage, interval, range;
    float splash;   ///< Umkreis des Treffers in Metern, 0 = nur das Ziel
    float slow, slowSeconds; ///< so viel langsamer (0..1), so lange
};

struct TowerType {
    const char* id;    ///< Modelle "<id>" (obendrauf), "<id>-shot" (Geschoss) und "<id>-hit" (Einschlag)
    const char* name;
    float minRange, speed, arc, muzzle; ///< kleinster Abstand, Geschoss: m/s, Bogenhöhe, Abschusshöhe
    std::array<TowerLevel, towerLevels> levels;
};

// Armbrust: Einzelziele. Katapult: Gruppen, aber nichts vor den eigenen Füßen. Frost: kaum Schaden, hält auf.
constexpr std::array<TowerType, 3> towerTypes{{
    {"archer", "Armbrust", 0.f, 45.f, 0.f, 1.5f,
     {{{100, 1.f, 1.f, 18.f, 0.f, 0.f, 0.f}, {80, 1.5f, .85f, 19.f, 0.f, 0.f, 0.f}, {120, 2.2f, .7f, 21.f, 0.f, 0.f, 0.f}}}},
    {"catapult", "Katapult", 7.f, 16.f, .28f, 1.9f,
     {{{140, 3.f, 3.5f, 26.f, 2.6f, 0.f, 0.f}, {110, 5.f, 3.3f, 28.f, 2.9f, 0.f, 0.f}, {160, 8.f, 3.f, 30.f, 3.3f, 0.f, 0.f}}}},
    {"frost", "Frost", 0.f, 26.f, 0.f, 1.3f,
     {{{90, .4f, 1.6f, 15.f, 1.8f, .4f, 2.5f}, {80, .7f, 1.5f, 16.f, 2.2f, .5f, 2.8f}, {120, 1.2f, 1.4f, 18.f, 2.7f, .6f, 3.2f}}}}}};

/// Leben je Stufe; nur Werfer treffen Türme. Am Morgen ist alles wieder heil, Zerstörtes ist weg.
constexpr std::array<float, towerLevels> towerHealth{40.f, 65.f, 100.f};

inline std::string levelText(int level) { return " Stufe " + std::to_string(level + 1); }

/// Schaden je Sekunde an einem einzelnen Ziel.
constexpr float damagePerSecond(const TowerLevel& level) { return level.damage / level.interval; }

} // namespace towerdefense
