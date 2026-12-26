// M5.6: Die Reise durchs Vogtland. Jeder Ort ruft um Hilfe, drei Nächte Verteidigung machen ihn zum Stützpunkt.
// Wilma, Vorräte und Skills reisen mit; Türme, Mauern, Leben, Tag und Kisten bleiben im Ort und warten dort (keepPlaces).
// Bild und Bedienung der Karte: journeymap.hpp.
#pragma once

#include "kept.hpp"
#include "sections.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

struct Place {
    const char *level, *name, *about; ///< Level-ID (leer: noch nicht spielbar), Name, zweite Zeile auf der Karte
    float x, y;                       ///< auf assets/hud/reisekarte.png, 0..1; Ausgabe von tools/make_map.py
    int needs;                        ///< so viele gehaltene Orte, bis der Hilferuf kommt
    bool left;                        ///< Beschriftung links
    const char *call, *thanks;        ///< Hilferuf und Dank
};
inline const std::array<Place, 5> places{{
    {"adorf", "Adorf", "Marktstadt", .639f, .895f, 0, false,
     "Die Toten steigen aus der Gruft unter dem Markt! Haltet unser Tor drei Nächte lang, dann öffnen wir euch unsere Speicher.",
     "Der Markt lebt wieder. Jeden Morgen schicken die Händler Gold, wohin ihr auch zieht."},
    {"elsterberg", "Elsterberg", "Burgruine", .514f, .391f, 1, false,
     "In unserer Ruine brennt wieder Licht, und das lockt sie an. Die Mauern haben Lücken, wir haben Holz. Helft uns drei Nächte!",
     "Aus der Ruine wird wieder eine Burg. Die Holzfäller schicken jeden Morgen Stämme."},
    {"osterburg", "Osterburg", "Weida", .361f, .105f, 1, true,
     "Der Vogt ruft alle Schwerter nach Weida. Der Bergfried steht, doch der Hang wimmelt von Untoten. Haltet ihn drei Nächte!",
     "Die Wiege des Vogtlands ist sicher. Steinmetz und Schmied arbeiten jetzt für euch."},
    {"", "Syrau", "Drachenhöhle", .389f, .509f, 99, true, "Aus der Tiefe grollt es. Der Weg hinab ist noch verschüttet.", ""},
    {"", "Plauen", "Finale", .472f, .588f, 99, false, "Über der Stadt steht der Riss. Noch bist du nicht stark genug.", ""}}};
inline int placeOf(const std::string& level) {
    for (std::size_t i = 0; i < places.size(); ++i) if (!level.empty() && level == places[i].level) return int(i);
    return -1;
}
/// Kleine Dungeons zwischen den Orten: einmal zu erkunden, die Uhr steht so lange. Gebaut von tools/make_ways.py.
struct Way {
    const char *level, *name, *about;
    float x, y;
    float at;            ///< liegt auf dem Weg zwischen den Orten mit diesen Nummern: 0,5 = zwischen Ort 0 und Ort 1
    const char* text;
    const char* keeper;  ///< wer ganz hinten wartet
};
inline const std::array<Way, 3> ways{{
    {"raubritterkeller", "Raubritterkeller", "am Weg", .555f, .735f, .35f, "Unter einer Ruine am Weg haben Raubritter ihre Beute versteckt. Sie bewachen sie noch immer.", "Raubritter"},
    {"versunkene-kapelle", "Versunkene Kapelle", "am Weg", .625f, .515f, .70f, "Der Boden hat eine Kapelle verschluckt. Wer nachts vorbeikommt, hört sie unten beten.", "Abt ohne Namen"},
    {"alter-stollen", "Alter Stollen", "am Weg", .475f, .245f, 1.5f, "Die Bergleute sind gegangen, das Klopfen ist geblieben.", "Obersteiger"}}};
inline int wayOf(const std::string& level) {
    for (std::size_t i = 0; i < ways.size(); ++i) if (level == ways[i].level) return int(i);
    return -1;
}
constexpr int playablePlaces = 3; // die Regel "win" in den Leveln zählt genauso weit

// Aus balance.json ("journey")
inline int placeLives = 50;                    ///< Leben jedes Ortes
inline float toughPerPlace = 0.f, toughPerLevel = 0.f; ///< so viel zäher werden Untote je gehaltenem Ort und je Stufe Wilmas
inline int arrivalGold = 0;                    ///< gibt der Ort, wenn Wilma dort zum ersten Mal ankommt
inline Materials arrivalStock;
struct Supply { int gold = 0; Materials stock; };
inline std::map<std::string, Supply> supplies; ///< jeden Morgen, je gehaltenem Ort

struct Journey {
    enum Status { Waiting, Called, Held, Lost };
    std::string here;                   ///< Level-ID des Ortes, zu dem alles Gebaute gehört
    std::map<std::string, Json> stored; ///< was in den anderen Orten steht
    std::set<std::string> held, lost, visited;
    std::set<std::string> explored;     ///< Dungeons am Weg, in denen nichts mehr zu holen ist
    std::string next;                   ///< dorthin führt die Treppe eines Dungeons am Weg
    // Nur für die Anzeige:
    bool open = false, forced = false;  ///< Karte; `forced`: Der Ort ist gefallen, es bleibt nur die Reise
    bool leaving = false;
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
        return at >= 0 && (level == here || visited.count(level) || int(held.size()) >= places[std::size_t(at)].needs) ? Called : Waiting;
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
}

inline Journey currentJourney(const fuhgame::entity::Registry& registry) {
    Journey journey;
    bool found = false;
    registry.each<Journey>([&](fuhgame::entity::Entity, const Journey& value) { journey = value; found = true; });
    return found ? journey : kept<Journey>(registry, "journey"); // in der Gruft und im allerersten Schritt
}
/// Hier ist Ruhe eingekehrt: Die Uhr steht, es kommt keine Nacht mehr.
inline bool heldHere(const fuhgame::entity::Registry& registry) {
    const auto level = currentLevel(registry);
    bool held = false;
    registry.each<Journey>([&](fuhgame::entity::Entity, const Journey& journey) { held = journey.held.count(level.id) > 0; });
    return held && !level.dungeon;
}

/// Die Uhr gehört zu einem Ort; unterwegs steht sie.
inline bool onTheWay(const fuhgame::entity::Registry& registry) { return wayOf(currentLevel(registry).id) >= 0; }
/// Unerkundete Dungeons zwischen zwei Orten.
inline std::vector<int> waysBetween(const Journey& journey, const std::string& from, const std::string& to) {
    const float a = float(placeOf(from)), b = float(placeOf(to));
    std::vector<int> found;
    for (std::size_t i = 0; i < ways.size(); ++i)
        if (ways[i].at > std::min(a, b) && ways[i].at < std::max(a, b) && journey.canExplore(int(i))) found.push_back(int(i));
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
constexpr std::array<const char*, 8> placeParts{"clock", "waves", "loot", "lairs", "crypt", "walls", "traps", "towers"};

/// Vor dem ersten Schritt eines Levels: legt den verlassenen Ort ab und holt den neuen hervor. Ein Dungeon gehört zum Ort darüber.
inline Json keepPlaces(Json all, const fuhgame::runtime::CurrentLevel& level) {
    if (level.dungeon || placeOf(level.id) < 0) return all;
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
        const std::string part = std::string("way-") + way.level;
        if (!all.contains(part) || !all.at(part).contains("looted") || all.at(part).at("looted").obj.size() < 3) continue;
        journey.explored.insert(way.level);
        all.obj.erase(part);
    }
    if (!journey.next.empty()) { // aus einem Dungeon am Weg: Wer dort fiel, kommt am Ziel wieder zu sich
        journey.next.clear();
        if (all.contains("hero") && all.at("hero").at("health").number <= 0.0) all.obj.erase("hero");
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
