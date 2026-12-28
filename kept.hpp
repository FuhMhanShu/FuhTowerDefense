// M5.3 (GE-01): Was über Levelwechsel und Spielstand hinaus bleibt. Jeder Teil steht als eigener Eintrag in einem JSON-Objekt;
// was das aktuelle Level nicht kennt (in der Gruft etwa die Mauern), reicht `Kept` unverändert weiter.
#pragma once

#include <fuhgame/entity/registry.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhglgraphics/io/json.hpp>

#include <map>
#include <set>
#include <string>
#include <utility>

namespace towerdefense {

using Json = fuhglgraphics::io::Json;

struct Kept { Json all; };

inline Json json(double number) { Json out; out.type = Json::Type::Number; out.number = number; return out; }
inline Json json(const std::string& text) { Json out; out.type = Json::Type::String; out.str = text; return out; }
inline Json jsonObject() { Json out; out.type = Json::Type::Object; return out; }
inline Json json(const std::set<std::string>& names) {
    Json out = jsonObject();
    for (const auto& name : names) out.obj[name] = json(1.0);
    return out;
}
template <class T> void readNumber(const Json& from, const char* key, T& to) {
    if (from.contains(key) && from.at(key).isNumber()) to = T(from.at(key).number);
}
inline void readNames(const Json& from, const char* key, std::set<std::string>& to) {
    if (from.contains(key) && from.at(key).isObject())
        for (const auto& entry : from.at(key).obj) to.insert(entry.first);
}

/// Zustand eines Systems beim Start des Levels: der mitgebrachte, sonst ein frischer. Dazu gehört je Typ `readKept`.
template <class T> T kept(const fuhgame::entity::Registry& registry, const char* part) {
    T value{};
    registry.each<Kept>([&](fuhgame::entity::Entity, const Kept& from) {
        if (from.all.contains(part)) readKept(from.all.at(part), value);
    });
    return value;
}

inline bool isLand(const std::string& level) { return level.rfind("land-", 0) == 0; }

inline fuhgame::runtime::CurrentLevel currentLevel(const fuhgame::entity::Registry& registry) {
    fuhgame::runtime::CurrentLevel level;
    registry.each<fuhgame::runtime::CurrentLevel>([&](fuhgame::entity::Entity, const fuhgame::runtime::CurrentLevel& value) { level = value; });
    level.dungeon = level.dungeon || isLand(level.id); // unterwegs wird nicht gebaut und keine Horde kommt, wie unter der Erde
    return level;
}
/// Zu Fuß zwischen den Orten (land.hpp).
inline bool onLand(const fuhgame::entity::Registry& registry) { return isLand(currentLevel(registry).id); }

/// Das Tutorial (tutorial.hpp): eigene Nacht, die Uhr wartet, danach beginnt das Spiel frisch.
constexpr const char* tutorialLevel = "milmesgrund";
inline bool onTutorial(const fuhgame::entity::Registry& registry) { return currentLevel(registry).id == tutorialLevel; }

} // namespace towerdefense
