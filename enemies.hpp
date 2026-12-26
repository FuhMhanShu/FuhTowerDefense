// Gegnertypen und ihre Mischung je Nacht. Tempo und Größe stehen in prefabs/enemies/,
// die Modelle von Runner und Tank in project.json unter "meshes" (Editor: Reiter „Meshes“).
#pragma once

#include <array>
#include <string>
#include <vector>

namespace towerdefense {

struct EnemyType {
    const char* id;       ///< Prefab und Modell, dazu die Modelle "<id>-death" und "<id>-attack"
    float health = 1.f;
    int lives = 1;        ///< so viele Leben kostet ein Durchbruch
    double gold = 0.0;    ///< Belohnung fürs Besiegen
    float arriveDistance = 0.f; ///< so weit vor der Basis schlägt er zu (Meter)
    float strength = 0.f; ///< Schaden je Sekunde an Mauern
    float throwRange = 0.f, throwDamage = 0.f, throwInterval = 0.f; ///< wirft auf Türme (Meter, Schaden, Sekunden)
    int points = 0;       ///< Skillpunkte fürs Besiegen
    int rounds = 0;       ///< so viele Würfe, dann geht er weiter; 0 = kein Ende
    int cargoEvery = 0;   ///< jeder wievielte Wurf ein Zombie ist, der hinter dem Ziel landet
    float burstRadius = 0.f, burstDamage = 0.f; ///< platzt, wenn er fällt: trifft Zombies, Mauern und Türme ringsum
};

// Zahlen und Mischung je Nacht lädt loadBalance() aus balance.json.
inline EnemyType zombieType{"zombie"}, runnerType{"runner"}, tankType{"tank"},
    throwerType{"thrower"}, // bleibt stehen und bewirft Türme
    crawlerType{"crawler"}, plagueType{"plague"}, knightType{"knight"},
    siegeType{"siege"},     // Zombie-Katapult: beschießt Mauern und Türme von weit draußen
    kingType{"king"};       // Boss, höchstens einer je Nacht
inline const std::array<EnemyType*, 9> enemyTypes{&zombieType, &runnerType, &tankType, &throwerType, &crawlerType, &plagueType, &knightType, &siegeType, &kingType};

// Der einfache Zombie trägt fünf verschiedene Kleider; Werte und Tempo sind gleich.
inline const std::array<const char*, 5> zombieLooks{"zombie-farmer", "zombie-monk", "zombie-maid", "zombie-guard", "zombie"};
inline std::string modelOf(const EnemyType& type, int number) {
    return &type == &zombieType ? zombieLooks[std::size_t(number * 2 + number / 5) % zombieLooks.size()] : type.id;
}

// Der König ruft bei zwei und bei einem Drittel seines Lebens Zombies; danach wird er schnell und stark.
inline int kingHelpers = 0;
inline float kingRagePace = 1.f, kingRageStrength = 0.f;
inline int kingPhase(float health) {
    return health <= kingType.health / 3.f ? 2 : health <= kingType.health * 2.f / 3.f ? 1 : 0;
}

constexpr int lastDay = 3; // die Regel "win" in game.json zählt genauso weit
/// Ein Gegner einer Nacht und wann er kommt, in Sekunden ab der Dämmerung.
struct Arrival {
    const EnemyType* type = nullptr;
    double at = 0.0;
};
using Night = std::vector<Arrival>;
inline std::array<Night, lastDay> nights; // in der Reihenfolge, in der sie kommen
inline double spawnSeconds = 1.0;         // Abstand zwischen zweien im selben Pulk

inline Night tutorialNight;               // die eine Nacht im Tutorial
inline bool tutorialNights = false;                               // setzt daycycle.hpp in jedem Schritt
inline const Night& nightOf(int day) { return tutorialNights ? tutorialNight : nights[std::size_t(day - 1)]; }

inline int waveSize(int day) { return int(nightOf(day).size()); }

// Der `index`-te Gegner (ab 0) der Nacht `day`.
inline const EnemyType& enemyAt(int day, int index) { return *nightOf(day)[std::size_t(index)].type; }
inline double arrivalAt(int day, int index) { return nightOf(day)[std::size_t(index)].at; }

inline std::string enemyName(const EnemyType& type, int number) {
    return std::string("wave-") + type.id + "-" + std::to_string(number);
}

// Typ zum Namen aus enemyName(); die Engine meldet Treffer und Ankunft nur mit dem Namen.
inline const EnemyType& enemyByName(const std::string& name) {
    for (const EnemyType* type : enemyTypes)
        if (name.rfind(std::string("wave-") + type->id + "-", 0) == 0) return *type;
    return zombieType;
}

} // namespace towerdefense
