// Gegnertypen und ihre Mischung je Nacht. Tempo und Größe stehen in prefabs/enemies/,
// die Modelle bauen undead.hpp, nachtvolk.hpp, horde.hpp, band.hpp und siege.hpp.
#pragma once

#include "texts.hpp"

#include <fuhgame/runtime/wear.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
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
    float auraRadius = 0.f, auraSpeed = 1.f, auraStrength = 1.f, auraArmour = 0.f; ///< spielt auf: so viel schneller, stärker und zäher werden andere ringsum
    float raiseSeconds = 0.f; int raiseCount = 0, raiseMost = 0; ///< gräbt alle paar Sekunden so viele Zombies aus, insgesamt höchstens
    float fireSeconds = 0.f; ///< fällt er, brennt der Boden so lange: Zombies ringsum und Öl fangen Feuer
    int helpers = 0; const EnemyType* helper = nullptr; ///< Anführer: ruft so viele bei zwei und bei einem Drittel seines Lebens
    float ragePace = 1.f, rageStrength = 0.f;           ///< und wird danach schnell und stark
    float burstRadius = 0.f, burstDamage = 0.f; ///< platzt, wenn er fällt: trifft Zombies, Mauern und Türme ringsum
};

// Zahlen und Mischung je Nacht lädt loadBalance() aus balance.json.
inline EnemyType zombieType{"zombie"}, runnerType{"runner"}, tankType{"tank"},
    throwerType{"thrower"}, // bleibt stehen und bewirft Türme
    crawlerType{"crawler"}, plagueType{"plague"}, knightType{"knight"},
    siegeType{"siege"},     // Zombie-Katapult: beschießt Mauern und Türme von weit draußen
    fiddlerType{"fiddler"}, drummerType{"drummer"}, // Totenkapelle (band.hpp): treiben die anderen an
    tubistType{"tubist"},   // bleibt stehen und bläst auf Türme und Mauern
    maestroType{"maestro"}, // Kapellmeister: wirkt weiter und auf alles
    houndType{"hound"},     // schnell, kommt im Rudel
    torchType{"torchbearer"}, // legt Feuer an Mauern und geht in Flammen auf
    diggerType{"digger"},   // Totengräber: holt immer neue Zombies aus der Erde
    ramType{"ram"},         // Rammbock mit vier Trägern: bricht Tore
    kingType{"king"},       // Anführer, höchstens einer je Nacht
    hunterType{"hunter"},   // Gestalten aus Sagen des Vogtlands (sagen.hpp), jede nur an ihrem Ort: der Wilde Jäger bei Schöneck
    giantType{"giant"},     // der Riese vom Schneckenstein, wirft Felsen
    princeType{"prince"};   // der verfluchte Fürst vom Hohen Stein
inline const std::array<EnemyType*, 20> enemyTypes{&zombieType, &runnerType, &tankType, &throwerType, &crawlerType, &plagueType, &knightType, &siegeType, &fiddlerType, &drummerType, &tubistType, &maestroType, &houndType, &torchType, &diggerType, &ramType, &kingType, &hunterType, &giantType, &princeType};
inline bool isLeader(const EnemyType& type) { return &type == &kingType || &type == &hunterType || &type == &giantType || &type == &princeType; }
inline Word leaderName(const EnemyType& type) { return &type == &hunterType ? "leader.hunter" : &type == &giantType ? "leader.giant" : &type == &princeType ? "leader.prince" : "leader.king"; }
inline bool throwsAt(const EnemyType& type) { return &type == &throwerType || &type == &siegeType || &type == &tubistType || &type == &giantType; }
inline bool playsMusic(const EnemyType& type) { return &type == &fiddlerType || &type == &drummerType || &type == &maestroType; }

// Der einfache Zombie trägt fünf verschiedene Kleider; Werte und Tempo sind gleich.
inline const std::array<const char*, 5> zombieLooks{"zombie-farmer", "zombie-monk", "zombie-maid", "zombie-guard", "zombie"};
inline std::string modelOf(const EnemyType& type, int number) {
    return &type == &zombieType ? zombieLooks[std::size_t(number * 2 + number / 5) % zombieLooks.size()] : type.id;
}

/// Was ein Wächter von seinem Hort anlegt: Beute, die man schon sieht. Stücke aus items.hpp, an jeder Figur mit Haltepunkten.
inline std::vector<fuhgame::runtime::Wear> guardWears(int number) {
    static const std::vector<std::vector<fuhgame::runtime::Wear>> sets{{{"gear-helm"}, {"gear-axe"}}, {{"gear-round-shield"}, {"gear-cap"}}, {{"gear-mail"}, {"gear-hammer"}}, {{"gear-helm"}, {"gear-tower-shield"}}, {{"gear-wings"}, {"gear-sword"}}};
    return sets[std::size_t(number) % sets.size()];
}

// Ein Anführer ruft bei zwei und bei einem Drittel seines Lebens Helfer; danach wird er schnell und stark.
inline int leaderPhase(const EnemyType& type, float health) {
    return health <= type.health / 3.f ? 2 : health <= type.health * 2.f / 3.f ? 1 : 0;
}

/// Ein Gegner einer Nacht und wann er kommt, in Sekunden ab der Dämmerung.
struct Arrival {
    const EnemyType* type = nullptr;
    double at = 0.0;
};
using Night = std::vector<Arrival>;
using Nights = std::vector<Night>;        // so viele, wie balance.json nennt; danach ist der Ort gehalten
inline Nights nights;                     // in der Reihenfolge, in der sie kommen
inline std::map<std::string, Nights> placeNights; // Orte mit eigenen Nächten, Level-ID als Schlüssel
inline std::string nightPlace;            // hier wird gespielt; setzt daycycle.hpp in jedem Schritt
inline double spawnSeconds = 1.0;         // Abstand zwischen zweien im selben Pulk

inline Night tutorialNight;               // die eine Nacht im Tutorial
inline bool tutorialNights = false;                               // setzt daycycle.hpp in jedem Schritt
// Endlosmodus: setzt daycycle.hpp in jedem Schritt, Regeln in sturm.hpp.
inline bool sturmNights = false;
inline std::uint32_t sturmSeed = 1;
inline float sturmShare = 1.f, sturmGradeTough = 0.f;
const Night& sturmNightNow(int day);
inline const Nights& nightsOf(const std::string& place) {
    const auto own = placeNights.find(place);
    return own == placeNights.end() ? nights : own->second;
}
inline int nightCount(const std::string& place) { return int(nightsOf(place).size()); } // so viele hat dieser Ort
inline int lastDay() { return sturmNights ? 1000000 : nightCount(nightPlace); } // im Tutorial egal, dort endet es mit dem Riss
inline const Night& nightOf(int day) {
    if (tutorialNights) return tutorialNight;
    if (sturmNights) return sturmNightNow(day);
    const auto& all = nightsOf(nightPlace);
    return all[std::size_t(std::clamp(day, 1, int(all.size())) - 1)];
}

/// Eine zweite Seite, von der die Horde kommt: ab welcher Nacht welcher Teil (balance.json, "sides").
struct Side { std::string from; std::vector<float> share; };
inline std::map<std::string, Side> sides; // Level-ID als Schlüssel
inline const Side* sideHere() {
    const auto found = tutorialNights || sturmNights ? sides.end() : sides.find(nightPlace);
    return found == sides.end() ? nullptr : &found->second;
}
inline float sideShare(int day) {
    const auto* side = sideHere();
    return !side || side->share.empty() ? 0.f : side->share[std::size_t(std::clamp(day, 1, int(side->share.size())) - 1)];
}
/// Gleichmäßig verteilt und immer gleich. Anführer und Katapulte kommen auf der Hauptstraße.
inline bool fromSide(int day, int index, const EnemyType& type) {
    const float share = sideShare(day);
    return share > 0.f && !isLeader(type) && &type != &siegeType && int(float(index + 1) * share) > int(float(index) * share);
}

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

#include "sturm.hpp"
