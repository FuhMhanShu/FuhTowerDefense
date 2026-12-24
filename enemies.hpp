// Gegnertypen und ihre Mischung je Nacht. Tempo und Größe stehen in prefabs/enemies/,
// die Modelle von Runner und Tank in project.json unter "meshes" (Editor: Reiter „Meshes“).
#pragma once

#include <string>

namespace towerdefense {

struct EnemyType {
    const char* id;       ///< Prefab und Modell, dazu die Modelle "<id>-death" und "<id>-attack"
    float health;
    int lives;            ///< so viele Leben kostet ein Durchbruch
    double gold;          ///< Belohnung fürs Besiegen
    float arriveDistance; ///< so weit vor der Basis schlägt er zu (Meter)
    float strength;       ///< Schaden je Sekunde an Mauern
    float throwRange = 0.f, throwDamage = 0.f, throwInterval = 0.f; ///< wirft auf Türme (Meter, Schaden, Sekunden)
    int points = 0;       ///< Skillpunkte fürs Besiegen
};

constexpr EnemyType zombieType{"zombie", 6.f, 1, 10.0, 2.9f, 1.f};
constexpr EnemyType runnerType{"runner", 3.f, 1, 8.0, 2.9f, .7f};  // schnell, wenig Leben
constexpr EnemyType tankType{"tank", 24.f, 3, 30.0, 3.2f, 8.f, 0.f, 0.f, 0.f, 1};    // langsam, viel Leben

constexpr EnemyType throwerType{"thrower", 8.f, 1, 15.0, 2.9f, .7f, 13.f, 5.f, 2.4f, 1}; // bleibt stehen und bewirft Türme
constexpr EnemyType kingType{"king", 90.f, 10, 150.0, 3.8f, 20.f, 0.f, 0.f, 0.f, 2}; // Boss, kommt als Letzter

// Der König ruft bei zwei und bei einem Drittel seines Lebens Zombies; danach wird er schnell und stark.
constexpr int kingHelpers = 3;
constexpr float kingRagePace = 1.6f, kingRageStrength = 35.f;
constexpr int kingPhase(float health) {
    return health <= kingType.health / 3.f ? 2 : health <= kingType.health * 2.f / 3.f ? 1 : 0;
}

constexpr int waveSize(int day) { return 8 + 4 * (day - 1); }

// Der `index`-te Gegner (ab 0) der Nacht `day`. Nacht 1: nur Zombies. Ab Nacht 2 ist jeder dritte
// ein Runner, ab Nacht 3 kommt an jeder fünften Stelle ein Tank. Ab Nacht 2
// sind zwei Werfer dabei, in Nacht 3 schließt der König ab.
constexpr const EnemyType& enemyAt(int day, int index) {
    if (day >= 3 && index == waveSize(day) - 1) return kingType;
    if (day >= 2 && index % 6 == 4) return throwerType;
    if (day >= 3 && index % 5 == 1) return tankType;
    if (day >= 2 && index % 3 == 2) return runnerType;
    return zombieType;
}

inline std::string enemyName(const EnemyType& type, int number) {
    return std::string("wave-") + type.id + "-" + std::to_string(number);
}

// Typ zum Namen aus enemyName(); die Engine meldet Treffer und Ankunft nur mit dem Namen.
inline const EnemyType& enemyByName(const std::string& name) {
    for (const EnemyType* type : {&runnerType, &tankType, &throwerType, &kingType})
        if (name.rfind(std::string("wave-") + type->id + "-", 0) == 0) return *type;
    return zombieType;
}

} // namespace towerdefense
