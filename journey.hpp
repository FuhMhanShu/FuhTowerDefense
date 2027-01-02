// M5.6: Die Reise durchs Vogtland. Jeder Ort ruft um Hilfe, drei Nächte Verteidigung machen ihn zum Stützpunkt.
// Wilma, Vorräte und Skills reisen mit; Türme, Mauern, Leben, Tag und Kisten bleiben im Ort und warten dort (keepPlaces).
// Bild und Bedienung der Karte: journeymap.hpp.
#pragma once

#include "kept.hpp"
#include "sections.hpp"
#include "texts.hpp"

#include <fuhgame/runtime/save_game.hpp>

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

struct Supply { int gold = 0; Materials stock; };
/// Orte und Dungeons am Weg stehen in assets/reise.json (balance.hpp: readJourney). Ein Ort ist spielbar, sobald es levels/<id>.json gibt.
struct Place {
    std::string id, name;
    Told about;                       ///< zweite Zeile auf der Karte
    std::string level;                ///< Level-ID, leer: angekündigt, noch nicht spielbar
    std::string picture;              ///< auf der Karte
    Told call, thanks;                ///< Hilferuf und Dank
    std::string music;                ///< eigenes Stück für die Nacht (audio.json), leer: wie überall
    float x = 0.f, y = 0.f;           ///< auf assets/hud/reisekarte.png, 0..1
    int needs = 0;                    ///< so viele gehaltene Orte, bis der Hilferuf kommt
    bool left = false;                ///< Beschriftung links
    bool finale = false;              ///< wer diesen Ort hält, hat gewonnen; gibt es keinen, zählt jeder spielbare Ort
    Supply supply;                    ///< schickt der gehaltene Ort jeden Morgen
};
/// Kleiner Dungeon an einer Straße: einmal zu erkunden, die Uhr steht so lange. Gebaut von tools/make_ways.py.
struct Way {
    std::string level;
    Told name, about, text;
    Told keeper;                      ///< wer ganz hinten wartet
    std::array<int, 2> road{};        ///< liegt zwischen diesen Orten
    float x = 0.f, y = 0.f;
    bool left = false;
};
/// Unterwelt unter einem Ort: Der Eingang heißt oben immer „gruft“, unten führt „treppe“ zurück. Die Uhr läuft weiter.
struct Cellar {
    const char *owner, *level;        ///< Ort oben, Level unten
    Word name;
    const char* part;                 ///< Fach im Spielstand und in balance.json
    Word room, keeper, find;          ///< Fundorte 1 und 2, der Boss am dritten, sein Schatz
    Word shut;                        ///< Antwort bei Nacht
};
inline constexpr std::array<Cellar, 2> cellars{{{"adorf", "gruft", "cellar.crypt", "crypt", "cellar.crypt.room", "cellar.crypt.keeper", "cellar.crypt.find", "cellar.crypt.shut"},
                                                {"syrau", "drachenhoehle", "cellar.cave", "cave", "cellar.cave.room", "cellar.cave.keeper", "cellar.cave.find", "cellar.cave.shut"}}};
inline int cellarOf(const std::string& level) { ///< Nummer der Unterwelt, oben wie unten; sonst -1
    for (std::size_t i = 0; i < cellars.size(); ++i) if (level == cellars[i].owner || level == cellars[i].level) return int(i);
    return -1;
}
inline std::vector<Place> places;     ///< der erste ist der Anfang der Reise
inline std::vector<Way> ways;
inline std::vector<std::array<int, 2>> roads;

inline int placeOf(const std::string& level) {
    for (std::size_t i = 0; i < places.size(); ++i) if (!level.empty() && level == places[i].level) return int(i);
    return -1;
}
inline int wayOf(const std::string& level) {
    for (std::size_t i = 0; i < ways.size(); ++i) if (level == ways[i].level) return int(i);
    return -1;
}
/// Kürzester Weg über die Straßen, mit Anfang und Ende; leer ohne Verbindung.
inline std::vector<int> routeBetween(int from, int to) {
    std::vector<int> before(places.size(), -1), next{to};
    if (from < 0 || to < 0) return {};
    before[std::size_t(to)] = to;
    for (std::size_t i = 0; i < next.size(); ++i) // vom Ziel aus suchen, dann stimmt die Richtung
        for (const auto& road : roads)
            for (const int side : {0, 1})
                if (const int other = road[std::size_t(1 - side)]; road[std::size_t(side)] == next[i] && before[std::size_t(other)] < 0) {
                    before[std::size_t(other)] = next[i];
                    next.push_back(other);
                }
    if (before[std::size_t(from)] < 0) return {};
    std::vector<int> route{from};
    while (route.back() != to) route.push_back(before[std::size_t(route.back())]);
    return route;
}

// Aus balance.json ("journey")
inline int placeLives = 50;                    ///< Leben jedes Ortes
inline float toughPerPlace = 0.f, toughPerLevel = 0.f, toughPerNight = 0.f; ///< so viel zäher werden Untote je gehaltenem Ort, je Stufe Wilmas und je Nacht
inline std::map<std::string, float> toughNights; ///< Orte mit eigenem Wert statt `toughPerNight`
inline float toughNight(const std::string& place) { const auto own = toughNights.find(place); return own == toughNights.end() ? toughPerNight : own->second; }
inline int toughPlaces = 1;                    ///< mehr Orte zählen dafür nicht
inline int arrivalGold = 0;                    ///< gibt der Ort, wenn Wilma dort zum ersten Mal ankommt
inline Materials arrivalStock;

/// Eine Schwelle, über die Wilma einfach hinwegläuft. Erst wer weit genug weg war, löst sie aus: Sonst führte die Ankunft gleich zurück.
struct Threshold {
    static constexpr float inside = 3.3f, outside = 10.f; ///< Meter
    bool armed = false;
    bool crossed(float distance) {
        if (distance > outside) armed = true;
        if (!armed || distance > inside) return false;
        armed = false;
        return true;
    }
};

struct Journey {
    enum Status { Waiting, Called, Held, Lost };
    std::string here;                   ///< Level-ID des Ortes, zu dem alles Gebaute gehört
    std::map<std::string, Json> stored; ///< was in den anderen Orten steht
    std::set<std::string> held, lost, visited;
    std::set<std::string> explored;     ///< Dungeons am Weg, in denen nichts mehr zu holen ist
    std::string next;                   ///< dorthin führt die Treppe eines Dungeons am Weg
    bool bell = false;                  ///< die geweihte Glocke ist gegossen; vorher ruft der letzte Ort nicht
    // Nur für die Anzeige:
    bool calling = false;               ///< die Nacht der Glocke läuft: Der gehaltene Ort wird noch einmal angegriffen
    bool open = false, forced = false;  ///< Karte; `forced`: Der Ort ist gefallen, es bleibt nur die Reise
    bool leaving = false;
    Threshold road;                     ///< das Straßenende, an dem es hinausgeht
    float exit = 1e9f;                  ///< Meter bis dorthin
    bool gift = false;                  ///< Ankunft in einem neuen Ort: Die Leute legen zusammen
    int nights = -1;                    ///< hier schon gezählte Nächte
    std::string chosen, message;
    float health = 0.f;
    double time = 0.0;                  ///< Sekunden seit der Ankunft

    /// Erst wenn der erste Ort sicher ist, wagt sich Wilma an die Dungeons am Weg.
    bool canExplore(int way) const { return !held.empty() && !explored.count(ways[std::size_t(way)].level); }
    Status status(const std::string& level) const {
        if (held.count(level)) return Held;
        if (lost.count(level)) return Lost;
        const int at = placeOf(level);
        if (at < 0) return Waiting;
        if (level == here || visited.count(level)) return Called;
        const auto& place = places[std::size_t(at)];
        return int(held.size()) >= place.needs && (bell || !place.finale) ? Called : Waiting;
    }
};

inline Json writeKept(const Journey& journey) {
    Json out = jsonObject();
    out.obj["here"] = json(journey.here);
    out.obj["stored"] = jsonObject();
    for (const auto& [level, state] : journey.stored) out.obj["stored"].obj[level] = state;
    out.obj["held"] = json(journey.held);
    out.obj["lost"] = json(journey.lost);
    out.obj["visited"] = json(journey.visited);
    out.obj["explored"] = json(journey.explored);
    out.obj["next"] = json(journey.next);
    out.obj["gift"] = json(journey.gift ? 1.0 : 0.0);
    out.obj["bell"] = json(journey.bell ? 1.0 : 0.0);
    return out;
}
inline void readKept(const Json& from, Journey& journey) {
    if (from.contains("here")) journey.here = from.at("here").asString();
    if (from.contains("next")) journey.next = from.at("next").asString();
    if (from.contains("stored") && from.at("stored").isObject())
        for (const auto& [level, state] : from.at("stored").obj) if (placeOf(level) >= 0) journey.stored[level] = state;
    readNames(from, "held", journey.held);
    readNames(from, "lost", journey.lost);
    readNames(from, "visited", journey.visited);
    readNames(from, "explored", journey.explored);
    int gift = 0;
    readNumber(from, "gift", gift);
    journey.gift = gift != 0;
    int bell = 0;
    readNumber(from, "bell", bell);
    journey.bell = bell != 0;
}

inline Journey currentJourney(const fuhgame::entity::Registry& registry) {
    Journey journey;
    bool found = false;
    registry.each<Journey>([&](fuhgame::entity::Entity, const Journey& value) { journey = value; found = true; });
    return found ? journey : kept<Journey>(registry, "journey"); // in der Gruft und im allerersten Schritt
}
/// Ist die Reise geschafft? Das Finale entscheidet, ohne Finale jeder spielbare Ort.
inline bool allHeld(const Journey& journey) {
    for (const auto& place : places) if (place.finale && !place.level.empty()) return journey.held.count(place.level) > 0;
    for (const auto& place : places) if (!place.level.empty() && !journey.held.count(place.level)) return false;
    return true;
}
/// In der Kampagne befreite Orte, auch aus früheren Durchgängen: Nur sie bietet der Endlosmodus an.
inline std::filesystem::path freedFile() { return fuhgame::runtime::saveGameDirectory("fuh-tower-defense") / "befreit.json"; }
inline std::set<std::string> freedIn(const std::string& noted, const std::string& saved) { ///< Merkzettel und Spielstand der Kampagne
    std::set<std::string> all;
    Json root;
    if (fuhglgraphics::io::parseJson(noted, root) && root.isObject()) readNames(root, "held", all);
    if (fuhglgraphics::io::parseJson(saved, root) && root.isObject()) {
        const Json* at = &root;
        for (const char* key : {"game", "modules", "native.tower-defense", "journey"}) at = at && at->isObject() && at->contains(key) ? &at->at(key) : nullptr;
        if (at) readNames(*at, "held", all);
    }
    for (auto it = all.begin(); it != all.end();) it = placeOf(*it) < 0 ? all.erase(it) : std::next(it);
    return all;
}
inline std::set<std::string> freedPlaces() {
    const auto read = [](const std::filesystem::path& path) { std::ifstream in(path); return std::string{std::istreambuf_iterator<char>(in), {}}; };
    return freedIn(read(freedFile()), read(freedFile().parent_path() / "quick.json"));
}
inline void noteFreed(const std::set<std::string>& held) {
    auto all = freedPlaces();
    all.insert(held.begin(), held.end());
    Json root = jsonObject();
    root.obj["held"] = json(all);
    std::error_code ignored;
    std::filesystem::create_directories(freedFile().parent_path(), ignored);
    std::ofstream(freedFile()) << fuhglgraphics::io::writeJson(root) << '\n';
}
/// Im letzten Ort der Reise.
inline bool finaleHere(const fuhgame::entity::Registry& registry) {
    const int at = placeOf(currentLevel(registry).id);
    return at >= 0 && places[std::size_t(at)].finale;
}
/// Hier ist Ruhe eingekehrt: Die Uhr steht, es kommt keine Nacht mehr.
inline bool heldHere(const fuhgame::entity::Registry& registry) {
    const auto level = currentLevel(registry);
    bool held = false;
    registry.each<Journey>([&](fuhgame::entity::Entity, const Journey& journey) { held = journey.held.count(level.id) > 0 && !journey.calling; });
    return held && !level.dungeon;
}

/// Die Uhr gehört zu einem Ort; unterwegs steht sie.
inline bool onTheWay(const fuhgame::entity::Registry& registry) { return wayOf(currentLevel(registry).id) >= 0 || onLand(registry); }
/// Unerkundete Dungeons zwischen zwei Orten.
inline std::vector<int> waysBetween(const Journey& journey, const std::string& from, const std::string& to) {
    const auto route = routeBetween(placeOf(from), placeOf(to));
    std::vector<int> found;
    for (std::size_t step = 1; step < route.size(); ++step)
        for (std::size_t i = 0; i < ways.size(); ++i) {
            const auto& road = ways[i].road;
            const bool here = (road[0] == route[step - 1] && road[1] == route[step]) || (road[1] == route[step - 1] && road[0] == route[step]);
            if (here && journey.canExplore(int(i))) found.push_back(int(i));
        }
    return found;
}
inline bool mapOpen(const fuhgame::entity::Registry& registry) {
    bool open = false;
    registry.each<Journey>([&](fuhgame::entity::Entity, const Journey& journey) { open = journey.open; });
    return open;
}
/// Wie viele Orte gehalten sind, auch in der Gruft.
inline int heldPlaces(const fuhgame::entity::Registry& registry) { return int(currentJourney(registry).held.size()); }

/// Was im Ort bleibt; alles andere reist mit.
constexpr std::array<const char*, 10> placeParts{"clock", "waves", "loot", "lairs", "crypt", "works", "walls", "traps", "towers", "free"};

/// Vor dem ersten Schritt eines Levels: legt den verlassenen Ort ab und holt den neuen hervor. Ein Dungeon gehört zum Ort darüber.
inline Json keepPlaces(Json all, const fuhgame::runtime::CurrentLevel& level) {
    const bool outside = isLand(level.id); // der Ort dahinter bleibt, wie er ist
    if (!outside && (level.dungeon || placeOf(level.id) < 0)) return all;
    if (!all.isObject()) all = jsonObject();
    Journey journey;
    if (all.contains("journey")) readKept(all.at("journey"), journey);
    const auto take = [&] {
        Json parts = jsonObject();
        for (const char* part : placeParts) {
            if (all.contains(part)) parts.obj[part] = all.at(part);
            all.obj.erase(part);
        }
        return parts;
    };
    const bool first = journey.here.empty();
    for (const auto& way : ways) { // leer geräumt?
        const std::string part = "way-" + way.level;
        if (!all.contains(part) || !all.at(part).contains("looted") || all.at(part).at("looted").obj.size() < 3) continue;
        journey.explored.insert(way.level);
        all.obj.erase(part);
    }
    if (!journey.next.empty()) { // aus einem Dungeon am Weg: Wer dort fiel, kommt am Ziel wieder zu sich
        journey.next.clear();
        if (all.contains("hero") && all.at("hero").at("health").number <= 0.0) all.obj.erase("hero");
    }
    if (outside) {
        all.obj["journey"] = writeKept(journey);
        return all;
    }
    if (!first && (journey.here != level.id || journey.lost.count(level.id))) all.obj.erase("hero"); // unterwegs ausgeruht
    if (!first && journey.here != level.id) {
        if (!journey.lost.count(journey.here)) journey.stored[journey.here] = take();
        else take();
        if (const auto found = journey.stored.find(level.id); found != journey.stored.end()) {
            for (const auto& [part, state] : found->second.obj) all.obj[part] = state;
            journey.stored.erase(found);
        }
    }
    if (journey.lost.count(level.id)) { // zurückerobern: Dort steht nichts mehr
        take();
        journey.lost.erase(level.id);
        journey.visited.erase(level.id); // die Leute legen noch einmal zusammen
    }
    journey.here = level.id;
    if (!first && journey.visited.insert(level.id).second) journey.gift = true;
    journey.visited.insert(level.id);
    all.obj["journey"] = writeKept(journey);
    return all;
}

} // namespace towerdefense
