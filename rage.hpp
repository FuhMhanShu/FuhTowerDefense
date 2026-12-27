// Wut, Superkräfte und Boni: Werte und Zustand. Viele Besiegte kurz hintereinander füllen Wilmas Wut; ist sie voll, wählt der
// Spieler eine Superkraft. Manche Untote lassen einen Bonus fallen, den Wilma holen muss. Zahlen: balance.json ("rage", "bonus").
// Ablauf im Spiel: powers.hpp, erklärt in docs/concepts/horden.md.
#pragma once

#include "kept.hpp"

#include <fuhgl/math.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace towerdefense {

enum Power { ArrowHail, FireRoller, ValkyrieStorm, powerCount };
struct PowerKind { const char* id; const char* name; const char* text; };
inline constexpr std::array<PowerKind, powerCount> powerKinds{{
    {"arrows", "Pfeilhagel", "Pfeile regnen auf den ganzen Schwarm. Stark gegen viele Schwache."},
    {"roller", "Feuerwalze", "Eine Feuerfront rollt vom Ort aus die Horde entlang, wer brennt, steckt andere an."},
    {"valkyries", "Walkürensturm", "Wilmas Schwestern stürzen sich auf die Stärksten und helfen ihr auf."},
}};
/// Schaden wächst wie die Untoten (Waves::tough), damit eine Superkraft nie alt wird.
struct PowerValues {
    float seconds = 4.f;  ///< Dauer; Feuerwalze: so weit reicht sie, wenn niemand mehr vor ihr steht
    float beat = .1f;     ///< Sekunden zwischen zwei Pfeilen oder Walküren
    float damage = 5.f;
    float radius = 1.5f;  ///< Meter je Einschlag
    float push = 0.f;
    float speed = 0.f;    ///< Feuerwalze, Meter je Sekunde
    float heal = 0.f;     ///< Walkürensturm: Anteil von Wilmas Leben
};
inline std::array<PowerValues, powerCount> powerValues{};

enum Bonus { DoubleDamage, FrostForAll, GoldBag, bonusCount };
struct BonusKind { const char* id; const char* name; };
inline constexpr std::array<BonusKind, bonusCount> bonusKinds{{{"bonus-double", "Doppelter Schaden"}, {"bonus-frost", "Frost für alle"}, {"bonus-gold", "Goldbeutel"}}};

// Aus balance.json
inline float rageNeed = 45.f, seriesSeconds = 2.5f, seriesBonus = .5f;
inline int seriesStep = 10, seriesMost = 3;
inline int bonusEvery = 24, bonusGold = 40;
inline float bonusSeconds = 16.f, doubleSeconds = 10.f, doubleFactor = 2.f, frostSeconds = 6.f, frostSlow = .7f;

struct Rage {
    float value = 0.f;      ///< bis rageNeed
    int series = 0, best = 0; ///< Besiegte dicht hintereinander
    float calm = 0.f;       ///< Sekunden seit dem letzten
    int power = -1;         ///< läuft gerade
    float left = 0.f, beat = 0.f, front = 0.f, far = 0.f;
    int chosen = 0;         ///< auf Tastendruck; zuletzt gewählt
    int since = 0;          ///< Besiegte seit dem letzten Bonus
    float doubled = 0.f, frost = 0.f; ///< Sekunden, die ein Bonus noch wirkt
    int powers = 0, dropped = 0, taken = 0; ///< für Protokoll und Klänge
    bool ready = false, on = false; ///< on: hier gibt es Wut
    std::string message;
    std::uint32_t seed = 90125;

    bool full() const { return value >= rageNeed; }
    float share() const { return rageNeed > 0.f ? std::min(1.f, value / rageNeed) : 0.f; }
    float boost() const { return doubled > 0.f ? doubleFactor : 1.f; }
    /// Ein Besiegter: Je länger die Serie, desto mehr Wut bringt er.
    void defeat(float more = 1.f) {
        ++series;
        best = std::max(best, series);
        calm = 0.f;
        if (power < 0) value = std::min(rageNeed, value + gain(series) * more);
    }
    static float gain(int series) { return 1.f + seriesBonus * float(std::min(series / seriesStep, seriesMost)); }
    void rest(float seconds) { if ((calm += seconds) > seriesSeconds) series = 0; }
};

inline Json writeKept(const Rage& rage) {
    Json out = jsonObject();
    out.obj["value"] = json(double(rage.value));
    out.obj["chosen"] = json(rage.chosen);
    out.obj["best"] = json(rage.best);
    out.obj["seed"] = json(double(rage.seed));
    return out;
}
inline void readKept(const Json& from, Rage& rage) {
    readNumber(from, "value", rage.value);
    rage.value = std::clamp(rage.value, 0.f, rageNeed);
    readNumber(from, "chosen", rage.chosen);
    rage.chosen = std::clamp(rage.chosen, 0, int(powerCount) - 1);
    readNumber(from, "best", rage.best);
    readNumber(from, "seed", rage.seed);
}

inline Rage currentRage(const fuhgame::entity::Registry& registry) {
    Rage rage;
    registry.each<Rage>([&](fuhgame::entity::Entity, const Rage& value) { rage = value; });
    return rage;
}

} // namespace towerdefense
