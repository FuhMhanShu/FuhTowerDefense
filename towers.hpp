// M4: Turmarten und ihre Stufen. Geprüft in tests/towers_test.cpp.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

constexpr int towerSlots = 5, towerLevels = 3;

struct TowerLevel {
    int cost = 0;   ///< Gold: Bau bzw. Ausbau von der Stufe davor
    float damage = 0.f, interval = 1.f, range = 0.f;
    float splash = 0.f; ///< Umkreis des Treffers in Metern, 0 = nur das Ziel
    float mana = 0.f;   ///< je Schuss, nur Magie
    float slow = 0.f, slowSeconds = 0.f; ///< so viel langsamer (0..1), so lange
};

struct TowerType {
    const char* id;    ///< Modelle "<id>" (obendrauf), "<id>-shot" (Geschoss) und "<id>-hit" (Einschlag)
    const char* name;
    float minRange = 0.f, speed = 0.f, arc = 0.f, muzzle = 0.f; ///< kleinster Abstand, Geschoss: m/s, Bogenhöhe, Abschusshöhe
    std::array<TowerLevel, towerLevels> levels{};
    float push = 0.f; ///< so weit schleudert der Einschlag die Getroffenen weg, Meter
};

// Armbrust: Einzelziele. Katapult: Gruppen, aber nichts vor den eigenen Füßen. Frost: kaum Schaden, hält auf.
// Magie: viel Schaden am stärksten Gegner, solange das gemeinsame Mana reicht.
// Hier stehen nur Namen, die Zahlen lädt loadBalance() aus balance.json.
inline std::array<TowerType, 4> towerTypes{{{"archer", "Armbrust"}, {"catapult", "Katapult"}, {"frost", "Frost"}, {"magic", "Magie"}}};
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

/// Leben je Stufe; nur Werfer treffen Türme. Am Morgen ist alles wieder heil, Zerstörtes ist weg.
inline std::array<float, towerLevels> towerHealth{};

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

inline std::string levelText(int level) { return " Stufe " + std::to_string(level + 1); }

/// Schaden je Sekunde an einem einzelnen Ziel.
constexpr float damagePerSecond(const TowerLevel& level) { return level.damage / level.interval; }

} // namespace towerdefense
