// M4: Turmarten und ihre Stufen. Geprüft in tests/towers_test.cpp.
#pragma once

#include "texts.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

constexpr int towerSlots = 5, towerLevels = 3, pathLevels = 2; ///< Stufe 4 und 5 gehören zu einer von zwei Richtungen

struct TowerLevel {
    int cost = 0;   ///< Gold: Bau bzw. Ausbau von der Stufe davor
    int iron = 0;   ///< dazu Eisen, nur Stufe 4 und 5
    float damage = 0.f, interval = 1.f, range = 0.f;
    float splash = 0.f; ///< Umkreis des Treffers in Metern, 0 = nur das Ziel
    float mana = 0.f;   ///< je Schuss, nur Magie
    float slow = 0.f, slowSeconds = 0.f; ///< so viel langsamer (0..1), so lange
    int crew = 1;       ///< so viele Schützen, jeder mit `damage` und `interval`
    int pierce = 0;     ///< so viele trifft der Bolzen noch dahinter
    int pieces = 0;     ///< in so viele Brocken zerspringt der Stein
    float fireSeconds = 0.f; ///< so lange brennt der Boden
};

/// Eine Richtung für die Stufen 4 und 5. Den Bauplan dafür muss Wilma finden (plans.hpp).
struct TowerPath {
    const char* id = nullptr;
    Word name, text;
    std::array<TowerLevel, pathLevels> levels{};
};

struct TowerType {
    const char* id;    ///< Modelle "<id>" (obendrauf), "<id>-shot" (Geschoss) und "<id>-hit" (Einschlag)
    Word name;
    float minRange = 0.f, speed = 0.f, arc = 0.f, muzzle = 0.f; ///< kleinster Abstand, Geschoss: m/s, Bogenhöhe, Abschusshöhe
    std::array<TowerLevel, towerLevels> levels{};
    float push = 0.f; ///< so weit schleudert der Einschlag die Getroffenen weg, Meter
    std::array<TowerPath, 2> paths{};
    bool splits() const { return paths[0].id != nullptr; }
};

// Armbrust: Einzelziele. Katapult: Gruppen, aber nichts vor den eigenen Füßen. Frost: kaum Schaden, hält auf.
// Magie: viel Schaden am stärksten Gegner, solange das gemeinsame Mana reicht.
// Hier stehen nur Namen, die Zahlen lädt loadBalance() aus balance.json.
inline std::array<TowerType, 4> towerTypes{{
    {"archer", "tower.archer", 0.f, 0.f, 0.f, 0.f, {}, 0.f, {{{"volley", "tower.volley", "tower.volley.text", {}}, {"sniper", "tower.sniper", "tower.sniper.text", {}}}}},
    {"catapult", "tower.catapult", 0.f, 0.f, 0.f, 0.f, {}, 0.f, {{{"firebomb", "tower.firebomb", "tower.firebomb.text", {}}, {"hail", "tower.hail", "tower.hail.text", {}}}}},
    {"frost", "tower.frost", 0.f, 0.f, 0.f, 0.f, {}, 0.f, {{{"freeze", "tower.freeze", "tower.freeze.text", {}}, {"shatter", "tower.shatter", "tower.shatter.text", {}}}}},
    {"magic", "tower.magic", 0.f, 0.f, 0.f, 0.f, {}, 0.f, {{{"chain", "tower.chain", "tower.chain.text", {}}, {"hex", "tower.hex", "tower.hex.text", {}}}}}}};
constexpr int magicTower = 3;

/// Freies Bauen, aus balance.json ("free"): so viele mehr als vorbereitete Plätze, und so viel teurer wird jeder davon.
inline int moreTowers = 0, moreTraps = 0, moreSections = 0;
inline float priceRise = 0.f;
inline float priceFactor(int standing, int usual) { return 1.f + priceRise * float(std::max(0, standing + 1 - usual)); }
inline int mostTowers() { return towerSlots + moreTowers; }
/// Preis des nächsten Turms, wenn schon `standing` stehen; der Ausbau kostet immer gleich viel.
inline int towerPrice(int type, int standing) { return int(std::lround(float(towerTypes[std::size_t(type)].levels[0].cost) * priceFactor(standing, towerSlots))); }
inline std::string towerNumber(const std::string& id) { return id.substr(id.rfind('-') + 1); } // freie Plätze gehen über neun hinaus
inline bool isTowerPlace(const std::string& id) { return id.rfind("tower-slot-", 0) == 0; }

inline int topLevel(int type) { return towerLevels + (towerTypes[std::size_t(type)].splits() ? pathLevels : 0); }
/// Werte einer Stufe, ab 0 gezählt; ab der vierten zählt die Richtung.
inline const TowerLevel& levelOf(int type, int level, int path) {
    const auto& kind = towerTypes[std::size_t(type)];
    return level < towerLevels ? kind.levels[std::size_t(level)] : kind.paths[std::size_t(std::clamp(path, 0, 1))].levels[std::size_t(std::min(level - towerLevels, pathLevels - 1))];
}

/// Leben je Stufe; nur Werfer treffen Türme. Am Morgen ist alles wieder heil, Zerstörtes ist weg.
inline std::array<float, towerLevels + pathLevels> towerHealth{};

/// Mana aller Magie-Türme zusammen; lädt sich von selbst wieder auf.
inline float manaMax = 0.f, manaPerSecond = 0.f;

struct ManaUser {
    float cooldown; ///< Wartezeit des Turms; wird angehoben, solange das Mana nicht reicht
    float before;   ///< dieselbe nach dem letzten Schritt: Ist sie jetzt größer, hat er geschossen
    float cost;
};

/// Ein Schritt: Schüsse bezahlen, nachladen, und nur so viele Türme schießen lassen, wie das Mana trägt.
inline void stepMana(float& mana, std::vector<ManaUser>& users, float seconds) {
    for (const auto& user : users)
        if (user.cooldown > user.before) mana = std::max(0.f, mana - user.cost);
    mana = std::min(manaMax, mana + manaPerSecond * seconds);
    float left = mana;
    for (auto& user : users) {
        if (user.cooldown <= 1.5f * seconds) { // schießt gleich
            if (left >= user.cost) left -= user.cost;
            else user.cooldown = 4.f * seconds;
        }
        user.before = user.cooldown;
    }
}

inline std::string levelText(int level) { return " " + tr("tower.level", {{"level", level + 1}}); }

/// Schaden je Sekunde aller Schützen zusammen.
constexpr float damagePerSecond(const TowerLevel& level) { return float(level.crew) * level.damage / level.interval; }

} // namespace towerdefense
