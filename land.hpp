// Die offene Welt: das Vogtland zu Fuß. Ein Raster aus Abschnitten (Level „land-SSZZ“, gebaut von tools/make_land.py), die an den
// Rändern dasselbe zeigen. Verlässt Wilma einen, steht sie im nächsten an derselben Stelle; dessen Welt ist dann schon vorbereitet.
// Hier: Übergänge, Tore zu den Orten, Dorfleute mit kleinen Aufträgen (assets/auftraege.json), Rudel, Truhen, Karte und Anzeige.
// Unterwegs steht die Uhr, gebaut wird nicht: Für die übrigen Systeme gilt das Land als Dungeon (currentLevel in kept.hpp).
#pragma once

#include "growth.hpp"
#include "held.hpp"
#include "journey.hpp"
#include "loot.hpp"
#include "texts.hpp"
#include "waves.hpp"
#include "works.hpp"

#include <fuhgame/hud/game_hud.hpp>
#include <fuhgame/runtime/game_sounds.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

struct LandStop {
    std::string id, name;
    std::string place, way;             ///< führt in diesen Ort oder Dungeon; beide leer: Dorf oder Mühle
    bool mill = false;
    float x = 0.f, y = 0.f, z = 0.f;    ///< in Metern des ganzen Landes; y am Tor oder beim Menschen
    fuhgl::math::Vec2 roadEnd{}; ///< im Ort: das Ende der Straße, auf der auch die Horde kommt; dort geht es zu Fuß hinaus
    float gateX = 0.f, gateZ = 0.f, wheelX = 0.f, wheelZ = 0.f;
};
struct LandSpot { std::string id; float x = 0.f, z = 0.f; }; ///< „rudel-N“ oder „truhe-N“
struct Errand {
    enum Kind { Hunt, Fetch, Bring };
    std::string id, stop, target, near;
    Told who, title, thing, ask, thanks;
    Kind kind = Hunt;
    bool woman = false;
    int number = 1, gold = 0, xp = 0, gear = 0;
    std::string stand() const { return number > 1 ? stop + "-" + std::to_string(number) : stop; } ///< Platzierung, an der dieser Mensch steht
};
/// Shared inverse terrain projection and the exact geographic bounds of the painted travel map.
struct LandProjection {
    double lonOrigin = 0, lonPerMeter = 0, mercatorOrigin = 0, mercatorPerMeter = 0;
    double west = 0, east = 0, south = 0, north = 0;
    bool valid() const {
        return lonPerMeter > 0 && mercatorPerMeter < 0 && west < east && south < north;
    }
    fuhgl::math::Vec2 fromGeographic(double lon, double lat) const {
        constexpr double radians = 3.14159265358979323846 / 180.0;
        return {float((lon - lonOrigin) / lonPerMeter),
                float((std::asinh(std::tan(lat * radians)) - mercatorOrigin) / mercatorPerMeter)};
    }
    fuhgl::math::Vec2 onMap(fuhgl::math::Vec2 world) const {
        constexpr double degrees = 180.0 / 3.14159265358979323846;
        const double lon = lonOrigin + world.x * lonPerMeter;
        const double lat = std::atan(std::sinh(mercatorOrigin + world.y * mercatorPerMeter)) * degrees;
        return {float((lon - west) / (east - west)), float((north - lat) / (north - south))};
    }
};

struct LandMap {
    LandProjection projection;
    std::vector<fuhgl::math::Vec2> border; ///< BKG boundary in continuous world metres.
    /// The country polygon intersects the rectangle of authored terrain. The
    /// overlapping terrain rim is visible scenery, never additional game area.
    bool allows(fuhgl::math::Vec2 at) const {
        if (at.x < 0 || at.y < 0 || at.x >= columns * size || at.y >= rows * size || border.size() < 3) return false;
        bool inside = false;
        for (std::size_t i = 0, j = border.size() - 1; i < border.size(); j = i++) {
            const auto& a = border[i];
            const auto& b = border[j];
            if ((a.y > at.y) != (b.y > at.y) && at.x < a.x + (b.x - a.x) * (at.y - a.y) / (b.y - a.y)) inside = !inside;
        }
        return inside;
    }
    fuhgl::math::Vec2 mapPin(fuhgl::math::Vec2 at) const {
        const auto pin = projection.onMap(at);
        return {std::clamp(pin.x, .02f, .98f), std::clamp(pin.y, .03f, .97f)};
    }

    float size = 640.f;
    int columns = 0, rows = 0;
    std::map<std::string, float> low;   ///< Höhe des Nullpunkts je Abschnitt
    std::vector<LandStop> stops;
    std::vector<LandSpot> spots;
    std::vector<std::pair<float, float>> wagons; ///< Pferde vor den Wagen am Weg
    std::vector<Errand> errands;

    const LandStop* stop(const std::string& id) const {
        for (const auto& one : stops) if (one.id == id) return &one;
        return nullptr;
    }
    const LandStop* gateOf(const std::string& place) const {
        for (const auto& one : stops) if (!place.empty() && one.place == place) return &one;
        return nullptr;
    }
    const Errand* errand(const std::string& id) const {
        for (const auto& one : errands) if (one.id == id) return &one;
        return nullptr;
    }
    std::string section(float x, float z) const { ///< leer außerhalb des Landes
        const int c = int(std::floor(x / size)), r = int(std::floor(z / size));
        if (c < 0 || r < 0 || c >= columns || r >= rows) return {};
        const std::string id = std::string("land-") + char('0' + c / 10) + char('0' + c % 10) + char('0' + r / 10) + char('0' + r % 10);
        return low.count(id) ? id : std::string();
    }
    static bool parse(const std::string& level, int& c, int& r) {
        if (level.size() != 9 || level.rfind("land-", 0) != 0) return false;
        for (std::size_t i = 5; i < 9; ++i) if (level[i] < '0' || level[i] > '9') return false;
        c = (level[5] - '0') * 10 + level[6] - '0';
        r = (level[7] - '0') * 10 + level[8] - '0';
        return true;
    }
    fuhgl::math::Vec2 middle(const std::string& level) const {
        int c = 0, r = 0;
        parse(level, c, r);
        return {(float(c) + .5f) * size, (float(r) + .5f) * size};
    }
    /// Wo ein Ziel liegt: Dorf, Tor oder Fundort.
    std::optional<fuhgl::math::Vec2> where(const std::string& id) const {
        if (const auto* one = stop(id)) return fuhgl::math::Vec2{one->x, one->z};
        for (const auto& one : spots) if (one.id == id) return fuhgl::math::Vec2{one.x, one.z};
        return std::nullopt;
    }
};
inline LandMap land;

/// Am Straßenende kommt an, wer zu Fuß kommt. Ist der Tag dort fast vorbei, steht sie gleich an der Basis statt allein vor der Horde.
inline std::string arrivalOnFoot(const Journey& journey, const std::string& place, const Clock& here) {
    Clock clock = here;
    if (place != journey.here) {
        clock = {};
        if (const auto kept = journey.stored.find(place); kept != journey.stored.end() && kept->second.contains("clock")) readKept(kept->second.at("clock"), clock);
    }
    return clock.phase == Phase::Day && daySeconds - clock.time > 60.0 ? "zombie-spawn" : "held";
}

/// Liest assets/land.json und assets/auftraege.json. Fehlen sie, gibt es keine offene Welt, der Rest des Spiels läuft.
inline bool loadLand(const std::filesystem::path& folder, std::string& error) {
    const auto read = [&](const char* name, Json& root) {
        std::ifstream file(folder / "assets" / name, std::ios::binary);
        const std::string text{std::istreambuf_iterator<char>(file), {}};
        if (!fuhglgraphics::io::parseJson(text, root, &error) || !root.isObject()) { error = std::string(name) + ": " + (error.empty() ? "fehlt oder ist nicht lesbar" : error); return false; }
        return true;
    };
    Json map, tasks, journeyMap, boundary;
    if (!read("land.json", map) || !read("auftraege.json", tasks) || !read("reise.json", journeyMap) || !read("land-grenze.json", boundary)) return false;
    try {
        LandMap out;
        const auto text = [](const Json& from, const char* key) { return from.contains(key) ? from.at(key).asString() : std::string(); };
        readNumber(map, "size", out.size);
        readNumber(map, "columns", out.columns);
        readNumber(map, "rows", out.rows);
        const auto& projection = map.at("projection");
        readNumber(projection, "lonOrigin", out.projection.lonOrigin);
        readNumber(projection, "lonPerMeter", out.projection.lonPerMeter);
        readNumber(projection, "mercatorOrigin", out.projection.mercatorOrigin);
        readNumber(projection, "mercatorPerMeter", out.projection.mercatorPerMeter);
        const auto& bounds = journeyMap.at("map");
        readNumber(bounds, "west", out.projection.west);
        readNumber(bounds, "east", out.projection.east);
        readNumber(bounds, "south", out.projection.south);
        readNumber(bounds, "north", out.projection.north);
        if (!out.projection.valid()) { error = "land.json: Kartenprojektion ungültig"; return false; }
        for (const auto& point : boundary.at("polygon").arr)
            out.border.push_back(out.projection.fromGeographic(point.arr.at(0).number, point.arr.at(1).number));
        if (out.border.size() < 3) { error = "land-grenze.json: Grenzpolygon fehlt"; return false; }
        for (const auto& [id, low] : map.at("low").obj) out.low[id] = float(low.number);
        for (const auto& from : map.at("stops").arr) {
            LandStop one;
            one.id = text(from, "id"), one.name = text(from, "name"), one.place = text(from, "place"), one.way = text(from, "way");
            one.mill = from.contains("mill");
            readNumber(from, "x", one.x), readNumber(from, "y", one.y), readNumber(from, "z", one.z);
            if (from.contains("gate")) one.gateX = float(from.at("gate").arr.at(0).number), one.gateZ = float(from.at("gate").arr.at(1).number);
            if (!one.place.empty()) { // nur die Stelle, an der die Straße den Ort verlässt
                std::ifstream file(folder / "levels" / (one.place + ".json"), std::ios::binary);
                const std::string source{std::istreambuf_iterator<char>(file), {}};
                Json level;
                if (fuhglgraphics::io::parseJson(source, level, &error) && level.at("authored").isArray())
                    for (const auto& piece : level.at("authored").arr)
                        if (piece.at("id").asString() == "zombie-spawn") {
                            const auto& at = piece.at("transform").at("translation").arr;
                            one.roadEnd = {float(at.at(0).number), float(at.at(2).number)};
                        }
            }
            if (from.contains("wheel")) one.wheelX = float(from.at("wheel").arr.at(0).number), one.wheelZ = float(from.at("wheel").arr.at(1).number);
            out.stops.push_back(std::move(one));
        }
        if (map.contains("wagons")) for (const auto& at : map.at("wagons").arr) out.wagons.emplace_back(float(at.arr.at(0).number), float(at.arr.at(1).number));
        for (const auto& from : map.at("spots").arr) {
            LandSpot one;
            one.id = text(from, "id");
            readNumber(from, "x", one.x), readNumber(from, "z", one.z);
            out.spots.push_back(std::move(one));
        }
        std::map<std::string, int> count;
        for (const auto& from : tasks.at("tasks").arr) {
            Errand one;
            one.id = text(from, "id"), one.stop = text(from, "stop"), one.who = text(from, "who"), one.title = text(from, "title"), one.target = text(from, "target");
            one.near = text(from, "near"), one.thing = text(from, "thing"), one.ask = text(from, "ask"), one.thanks = text(from, "thanks");
            const auto kind = text(from, "kind");
            one.kind = kind == "suche" ? Errand::Fetch : kind == "gang" ? Errand::Bring : Errand::Hunt;
            one.woman = from.at("woman").boolean;
            readNumber(from, "gold", one.gold), readNumber(from, "xp", one.xp), readNumber(from, "gear", one.gear);
            one.number = ++count[one.stop];
            if (!out.stop(one.stop) || !out.where(one.target)) { error = "auftraege.json: " + one.id + " kennt Ort oder Ziel nicht (tools/make_tasks.py neu aufrufen)"; return false; }
            out.errands.push_back(std::move(one));
        }
        land = std::move(out);
    } catch (const std::exception& problem) { error = std::string("land.json oder auftraege.json: ") + problem.what(); return false; }
    return true;
}

constexpr float landEdgeInset = 0.5f; ///< the overlapping terrain rim is not part of the outer world
constexpr float landOver = 12.f;       ///< so weit hinter der Grenze wechselt der Abschnitt: kein Hin und Her auf der Linie
constexpr float landAhead = 170.f;     ///< ab hier (vom Mittelpunkt) wird der nächste Abschnitt vorbereitet, eine halbe Minute vorher
constexpr float packWakes = 40.f, packSleeps = 95.f; ///< Meter bis zu einem Rudel
constexpr double packReturns = 1500.0; ///< Sekunden unterwegs, bis an einem geräumten Platz neue stehen
constexpr float talkRange = 2.6f;

/// Was unterwegs geschah. Reist mit und steht im Spielstand („land“).
struct Land {
    enum Step { Taken = 1, Ready = 2, Done = 3 };
    std::map<std::string, int> errands;
    std::map<std::string, double> cleared; ///< Rudel und wann
    std::set<std::string> opened, seen;    ///< Truhen, besuchte Dörfer
    std::string tracked;                   ///< diesen Auftrag zeigt die Anzeige
    double time = 0.0;
    // Nur im Abschnitt:
    std::map<std::string, std::vector<std::string>> alive;
    std::string who, face, text, message;
    float talking = 0.f, noting = 0.f, milling = 0.f, snort = 4.f;
    bool aheadX = false, aheadZ = false; ///< in welche Richtung der Nachbar vorbereitet wird
    std::string chosen, around;
    fuhgl::math::Vec2 at{};
    bool leaving = false;
    Threshold gate; ///< das nächste Tor
    std::optional<fuhgl::math::Vec3> lastLegalFeet; ///< local, only during this section
    int step(const std::string& id) const { const auto found = errands.find(id); return found == errands.end() ? 0 : found->second; }
};
inline Json writeKept(const Land& now) {
    Json out = jsonObject(), errands = jsonObject(), cleared = jsonObject();
    for (const auto& [id, step] : now.errands) errands.obj[id] = json(double(step));
    for (const auto& [id, when] : now.cleared) cleared.obj[id] = json(when);
    out.obj["errands"] = std::move(errands);
    out.obj["cleared"] = std::move(cleared);
    out.obj["opened"] = json(now.opened);
    out.obj["seen"] = json(now.seen);
    out.obj["tracked"] = json(now.tracked);
    out.obj["time"] = json(now.time);
    return out;
}
inline void readKept(const Json& from, Land& now) {
    if (from.contains("errands")) for (const auto& [id, step] : from.at("errands").obj) if (land.errand(id)) now.errands[id] = int(step.number);
    if (from.contains("cleared")) for (const auto& [id, when] : from.at("cleared").obj) now.cleared[id] = when.number;
    readNames(from, "opened", now.opened);
    readNames(from, "seen", now.seen);
    if (from.contains("tracked")) now.tracked = from.at("tracked").asString();
    readNumber(from, "time", now.time);
}

/// Wo Wilma nach dem Wechsel steht. nativeState() schreibt es statt ihres jetzigen Platzes.
struct LandGo { fuhgl::math::Vec3 feet{}; float yaw = 0.f; std::optional<fuhgl::math::Vec3> goal; bool rested = false; };

/// Limit orders and old saves to the actual land grid, never to its decorative terrain rim.
inline bool limitLandEdge(const LandMap& map, fuhgl::math::Vec2 middle, fuhgame::runtime::Hero& hero) {
    using fuhgl::math::Vec3;
    const auto clamp = [&](Vec3 at) {
        at.x = std::clamp(at.x, landEdgeInset - middle.x, map.columns * map.size - landEdgeInset - middle.x);
        at.z = std::clamp(at.z, landEdgeInset - middle.y, map.rows * map.size - landEdgeInset - middle.y);
        return at;
    };
    const Vec3 feet = clamp(hero.feet);
    const bool outside = feet.x != hero.feet.x || feet.z != hero.feet.z;
    if (outside) {
        hero.feet = hero.post = feet;
        hero.order = fuhgame::runtime::Hero::Order::Stay;
        hero.done = true;
        hero.walking = false;
        hero.path.clear();
    }
    if (hero.order == fuhgame::runtime::Hero::Order::Ground && !hero.done) {
        const auto goal = clamp(hero.point);
        if (goal.x != hero.point.x || goal.z != hero.point.z) {
            fuhgame::runtime::sendTo(hero, goal);
            return true;
        }
    }
    return outside;
}

/// Stop a ground order at the first geographic border crossing. The previous
/// legal feet also protect against AI pursuit and paths which curve outside.
inline bool limitLandBorder(const LandMap& map, fuhgl::math::Vec2 middle, fuhgame::runtime::Hero& hero,
                            std::optional<fuhgl::math::Vec3>& lastLegalFeet) {
    using fuhgl::math::Vec3;
    const auto allowed = [&](Vec3 at) { return map.allows({at.x + middle.x, at.z + middle.y}); };
    if (!allowed(hero.feet)) {
        if (!lastLegalFeet || !allowed(*lastLegalFeet)) return false; // old save: caller must recover at a legal stop
        hero.feet = hero.post = *lastLegalFeet;
        hero.order = fuhgame::runtime::Hero::Order::Stay;
        hero.done = true;
        hero.walking = false;
        hero.path.clear();
        return true;
    }
    lastLegalFeet = hero.feet;
    if (hero.order != fuhgame::runtime::Hero::Order::Ground || hero.done || allowed(hero.point)) return false;
    // Ground orders beyond the border end on its near side. AI paths are also
    // checked at each fixed tick, so no concavity or detour permits trespass.
    Vec3 good = hero.feet, bad = hero.point;
    for (int i = 0; i < 20; ++i) {
        const Vec3 between = good + (bad - good) * .5f;
        if (allowed(between)) good = between;
        else bad = between;
    }
    // Leave half a metre on the safe side so the nav grid cannot round outside.
    const float distance = std::hypot(good.x - hero.feet.x, good.z - hero.feet.z);
    const float share = distance > landEdgeInset ? (distance - landEdgeInset) / distance : 0.f;
    fuhgame::runtime::sendTo(hero, hero.feet + (good - hero.feet) * share);
    return true;
}

/// Predict the actual seam crossing from the navigation path, not the
/// hero's current parallel offset. A diagonal path may enter a diagonal tile.
inline std::optional<fuhgl::math::Vec3> landCrossing(const fuhgame::runtime::Hero& hero, float half) {
    using fuhgl::math::Vec3;
    const float limit = half + landOver;
    Vec3 from = hero.feet;
    for (std::size_t i = hero.next; i < hero.path.size(); ++i) {
        const auto to = hero.path[i];
        float share = 2.f;
        const auto axis = [&](float a, float b) {
            if (std::abs(a) < limit && std::abs(b) >= limit && b != a)
                share = std::min(share, (std::copysign(limit, b) - a) / (b - a));
        };
        axis(from.x, to.x);
        axis(from.z, to.z);
        if (share <= 1.f) return from + (to - from) * share;
        from = to;
    }
    return std::nullopt;
}

/// Schickt Wilma an diese Stelle des Landes (Meter des ganzen Landes, y wie LandStop::y).
inline bool goLand(fuhgame::entity::Registry& registry, fuhgl::math::Vec3 at, float yaw, std::optional<fuhgl::math::Vec3> goal = std::nullopt, bool rested = false) {
    const auto section = land.section(at.x, at.z);
    if (section.empty() || !land.allows({at.x, at.z})) return false;
    const auto middle = land.middle(section);
    const float low = land.low.at(section);
    LandGo go{{at.x - middle.x, at.y - low, at.z - middle.y}, yaw, std::nullopt, rested};
    if (goal) go.goal = fuhgl::math::Vec3{goal->x - middle.x, goal->y - low, goal->z - middle.y};
    fuhgame::runtime::TravelRequest travel{section, ""};
    travel.near = go.feet;
    registry.emplace<LandGo>(registry.create(), go);
    registry.emplace<fuhgame::runtime::TravelRequest>(registry.create(), std::move(travel));
    return true;
}
/// Vor das Tor eines Ortes oder neben den Eingang eines Dungeons.
inline bool goLand(fuhgame::entity::Registry& registry, const LandStop& stop, bool rested = false) {
    return goLand(registry, stop.place.empty() ? fuhgl::math::Vec3{stop.x + 3.f, stop.y, stop.z + 3.f} : fuhgl::math::Vec3{stop.gateX, stop.y, stop.gateZ}, 0.f, std::nullopt, rested);
}

inline Land currentLand(const fuhgame::entity::Registry& registry) {
    Land now;
    registry.each<Land>([&](fuhgame::entity::Entity, const Land& value) { now = value; });
    return now;
}

/// „240 m nach Nordosten“
inline std::string wayText(fuhgl::math::Vec2 from, fuhgl::math::Vec2 to) {
    const float x = to.x - from.x, z = to.y - from.y, metres = std::hypot(x, z);
    if (metres < 12.f) return tr("land.here");
    static constexpr const char* names[8] = {"land.n", "land.ne", "land.e", "land.se", "land.s", "land.sw", "land.w", "land.nw"};
    const int turn = int(std::lround(std::atan2(x, -z) / .7853982f) + 8) % 8;
    std::string far;
    if (metres < 950.f) far = std::to_string(int(std::lround(metres / 10.f)) * 10) + " m";
    else far = decimal(metres / 1000.f) + " km";
    return tr(names[turn], {{"far", far}});
}
/// Setzt die Dörfer in einen Satz aus auftraege.json ein.
inline std::string errandWords(const Told& words, const Errand& errand) {
    const auto* home = land.stop(errand.stop);
    return tr(words.words, {{"ziel", errand.near}, {"ort", home ? home->name : ""}});
}
/// Wohin es jetzt geht: zum Ziel oder zurück zum Auftraggeber.
inline fuhgl::math::Vec2 errandGoal(const Errand& errand, int step) {
    return land.where(step == Land::Ready ? errand.stop : errand.target).value_or(fuhgl::math::Vec2{});
}
inline std::string errandTask(const Errand& errand, int step) {
    const auto* home = land.stop(errand.stop);
    if (step == Land::Ready) return tr("errand.back", {{"who", errand.who.str()}}) + (home ? ", " + home->name : "");
    return tr(errand.kind == Errand::Hunt ? "errand.hunt" : errand.kind == Errand::Fetch ? "errand.fetch" : "errand.bring", {{"near", errand.near}, {"thing", errand.thing.str()}});
}

inline fuhgame::project::NativeSystem landSystem() {
    using namespace fuhgame;
    using fuhgl::math::Vec2;
    using fuhgl::math::Vec3;
    struct Sign { std::string errand; };   ///< das Zeichen über einem Menschen
    struct Find { std::string errand; };   ///< Verlorenes, das am Ziel liegt
    return {{"tower-defense.land", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Land>(), entity::ComponentAccess::write<Journey>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                if (!onLand(registry)) return;
                const std::string level = currentLevel(registry).id;
                const Vec2 middle = land.middle(level);
                const float half = land.size * .5f;
                const auto here = [&](float x, float z) { return std::abs(x - middle.x) <= half && std::abs(z - middle.y) <= half; };
                entity::Entity state{};
                bool found = false;
                registry.each<Land>([&](entity::Entity entity, Land&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Land>(state, kept<Land>(registry, "land"));
                    Journey journey = kept<Journey>(registry, "journey");
                    journey.open = journey.leaving = false;
                    registry.emplace<Journey>(state, std::move(journey));
                    registry.emplace<runtime::StrategyView>(state, runtime::StrategyView{"kamera", 34.f, 50.f, 0.f, 45.f, true});
                    const auto target = [&](const std::string& id, float radius) { registry.emplace<runtime::PickTarget>(registry.create(), runtime::PickTarget{id, radius, false}); };
                    const auto prop = [&](const std::string& at, const char* model) { const auto entity = registry.create(); registry.emplace<runtime::Prop>(entity, runtime::Prop{at, model}); return entity; };
                    for (const auto& errand : land.errands) {
                        const auto* stop = land.stop(errand.stop);
                        if (!stop || !here(stop->x, stop->z)) continue;
                        prop(errand.stand(), errand.woman ? "villager-woman" : "villager");
                        target(errand.stand(), 1.6f);
                        registry.emplace<Sign>(prop(errand.stand() + "#zeichen", ""), Sign{errand.id});
                    }
                    for (const auto& stop : land.stops) {
                        if (!stop.place.empty() && here(stop.gateX, stop.gateZ)) {
                            const std::string arch = stop.id + "-bogen";
                            prop(arch, "land-gate");
                            target(arch, 3.4f);
                            registry.emplace<runtime::Lamp>(registry.create(), runtime::Lamp{arch, 3.6f, {1.f, .70f, .34f}, 7.f, 15.f, false, true});
                        }
                        if (!stop.way.empty() && here(stop.x, stop.z)) {
                            prop(stop.id, "cave-door");
                            target(stop.id, 3.f);
                            registry.emplace<runtime::LastingEffect>(registry.create(), runtime::LastingEffect{stop.id, "hoehlen-schein", {}, false});
                            registry.emplace<runtime::Lamp>(registry.create(), runtime::Lamp{stop.id, 1.6f, {1.f, .50f, .16f}, 5.f, 13.f, false, true});
                        }
                    }
                    for (const auto& spot : land.spots) {
                        if (!here(spot.x, spot.z)) continue;
                        const bool chest = spot.id.rfind("truhe-", 0) == 0;
                        prop(spot.id, chest ? "chest" : "lair-grave");
                        if (chest) target(spot.id, 1.8f);
                    }
                    return;
                }

                Land& now = *registry.get<Land>(state); // nichts hier legt weitere Land- oder Journey-Einträge an
                Journey& journey = *registry.get<Journey>(state);
                const float seconds = float(step.seconds);
                const Clock clock = currentClock(registry);
                const auto sound = [&](const char* name, const std::string& at = {}) { registry.emplace<runtime::PlaySound>(registry.create(), runtime::PlaySound{name, at, {}}); };
                const auto pay = [&](const char* variable, int amount) { if (amount > 0) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{variable, double(amount)}); };
                const auto note = [&](std::string text) { now.message = std::move(text), now.noting = 6.f; };
                const auto say = [&](const Errand& one, bool there, std::string text) {
                    now.who = there ? tr("errand.in", {{"place", one.near}}) : one.who.str();
                    now.face = one.woman != there ? "villager-woman" : "villager";
                    now.text = std::move(text);
                    now.talking = 5.f + .045f * float(now.text.size());
                };
                now.time += step.seconds;
                now.talking = std::max(0.f, now.talking - seconds);
                now.noting = std::max(0.f, now.noting - seconds);
                if (now.noting <= 0.f) now.message.clear();

                std::vector<entity::Entity> done;
                std::string door;
                registry.each<HeroAtDoor>([&](entity::Entity entity, HeroAtDoor& at) { door = at.door; done.push_back(entity); });
                registry.each<runtime::Picked>([&](entity::Entity entity, runtime::Picked&) { done.push_back(entity); });
                std::vector<std::string> fallen;
                registry.each<runtime::Defeated>([&](entity::Entity entity, runtime::Defeated& event) { if (event.id.rfind("rudel-", 0) == 0) fallen.push_back(event.id), done.push_back(entity); });
                for (const auto entity : done) registry.destroy(entity);
                Vec3 feet{};
                bool standing = false;
                registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& hero) {
                    if (hero.placed && hero.health > 0.f) {
                        const bool edge = limitLandEdge(land, middle, hero);
                        const bool boundary = limitLandBorder(land, middle, hero, now.lastLegalFeet);
                        if ((edge || boundary) && now.message.empty()) note(tr("land.end"));
                        if (!land.allows({hero.feet.x + middle.x, hero.feet.z + middle.y}) && !now.leaving) {
                            // Existing saves made in the formerly accessible Czech region:
                            // keep experience, equipment and quests, return to a legal village.
                            const LandStop* nearest = nullptr;
                            float best = 1e30f;
                            for (const auto& stop : land.stops) {
                                if (!stop.way.empty()) continue;
                                const auto at = stop.place.empty() ? Vec2{stop.x + 3.f, stop.z + 3.f} : Vec2{stop.gateX, stop.gateZ};
                                if (!land.allows(at)) continue;
                                const float distance = std::hypot(at.x - hero.feet.x - middle.x, at.y - hero.feet.z - middle.y);
                                if (distance < best) nearest = &stop, best = distance;
                            }
                            if (nearest) now.leaving = goLand(registry, *nearest);
                            if (now.leaving) {
                                hero.order = runtime::Hero::Order::Stay;
                                hero.done = true;
                                hero.path.clear();
                            }
                        }
                    }
                    feet = hero.feet;
                    standing = hero.placed && hero.health > 0.f;
                });
                now.at = {feet.x + middle.x, feet.z + middle.y};
                const auto away = [&](float x, float z) { return std::hypot(x - now.at.x, z - now.at.y); };
                const float tough = toughness(registry, 1), more = currentStats(currentGrowth(registry)).loot;

                // Lohn: Gold, Erfahrung, bei den besseren Aufträgen ein Ausrüstungsstück
                const auto reward = [&](const Errand& one) {
                    now.errands[one.id] = Land::Done;
                    if (now.tracked == one.id) now.tracked.clear();
                    pay("game.gold", one.gold);
                    giveExperience(registry, float(one.xp));
                    if (one.gear > 0) registry.emplace<GearFind>(registry.create(), GearFind{2, int(Rare)});
                    note(tr("errand.done", {{"title", one.title.str()}, {"gold", one.gold}}));
                    sound("errand.done");
                };
                const auto ready = [&](const std::string& spot) {
                    for (const auto& one : land.errands)
                        if (one.target == spot && one.kind != Errand::Bring && now.step(one.id) == Land::Taken) {
                            now.errands[one.id] = Land::Ready;
                            note(tr(one.kind == Errand::Fetch ? "errand.found" : "errand.hunted", {{"thing", one.thing.str()}, {"who", one.who.str()}}));
                            sound("gear.found");
                        }
                };

                // Besiegte; ein geräumter Platz bringt Beute und erfüllt Aufträge
                for (const auto& name : fallen) { // „rudel-<Platz>-<Nummer>“
                    registry.emplace<runtime::DespawnRequest>(registry.create(), runtime::DespawnRequest{name});
                    const std::string spot = name.substr(0, name.rfind('-'));
                    if (struckByHero(registry, name)) giveExperience(registry, xpPerGold * 3.f);
                    auto& pack = now.alive[spot];
                    pack.erase(std::remove(pack.begin(), pack.end(), name), pack.end());
                    if (!pack.empty()) continue;
                    now.alive.erase(spot);
                    now.cleared[spot] = now.time;
                    const int gold = withLoot(14 + 3 * int(journey.held.size()), more);
                    pay("game.gold", gold);
                    note(tr("land.free", {{"gold", gold}}));
                    ready(spot);
                }
                for (const auto& spot : land.spots) {
                    if (spot.id.rfind("rudel-", 0) != 0 || !here(spot.x, spot.z)) continue;
                    const float distance = away(spot.x, spot.z);
                    const auto pack = now.alive.find(spot.id);
                    if (pack != now.alive.end()) {
                        if (distance > packSleeps) { // vergessen: Sie legen sich wieder hin
                            for (const auto& name : pack->second) registry.emplace<runtime::DespawnRequest>(registry.create(), runtime::DespawnRequest{name});
                            now.alive.erase(pack);
                        }
                        continue;
                    }
                    if (!standing || distance > packWakes) continue;
                    if (const auto before = now.cleared.find(spot.id); before != now.cleared.end()) {
                        bool wanted = false; // wer dorthin geschickt wird, trifft auch jemanden an
                        for (const auto& one : land.errands) wanted = wanted || (one.target == spot.id && one.kind != Errand::Bring && now.step(one.id) == Land::Taken);
                        if (!wanted && now.time - before->second < packReturns) continue;
                    }
                    const int kind = int(std::uint32_t(std::stoi(spot.id.substr(6))) * 2654435761u >> 8) & 0xffff, strong = int(journey.held.size());
                    std::vector<const EnemyType*> guards{&zombieType, &zombieType, kind % 3 ? &crawlerType : &runnerType};
                    if (kind % 4 == 0) guards.push_back(&plagueType);
                    if (kind % 5 < 2) guards.push_back(&runnerType), guards.push_back(&runnerType);
                    if (strong >= 3) guards.push_back(kind % 2 ? &zombieType : &crawlerType);
                    if (strong >= 5 && kind % 3 == 0) guards.push_back(&knightType);
                    int number = 0;
                    auto& names = now.alive[spot.id];
                    for (const auto* type : guards) {
                        auto guard = spawnOf(*type, kind + ++number, tough);
                        guard.id = spot.id + "-" + std::to_string(number);
                        guard.route.clear();
                        guard.arriveDistance = 0.f;
                        guard.at = spot.id;
                        if (number > 1) guard.near = names.front();
                        guard.ranged = {};
                        guard.hunt = 19.f;
                        guard.reportHurt = false;
                        names.push_back(guard.id);
                        registry.emplace<runtime::SpawnRequest>(registry.create(), std::move(guard));
                    }
                    sound("lair.wake", spot.id);
                }

                // Dörfer: wer nah genug ist, hat sie gesehen
                now.around.clear();
                float nearest = 62.f;
                for (const auto& stop : land.stops) {
                    const float distance = away(stop.x, stop.z);
                    if (distance >= nearest) continue;
                    nearest = distance;
                    now.around = stop.name;
                    if (now.seen.insert(stop.id).second && !stop.mill && stop.way.empty()) note(tr("land.discovered", {{"village", stop.name}})), giveExperience(registry, 5.f);
                }

                // Durchs Tor geht sie ohne Klick
                if (standing && !now.leaving && !journey.open) {
                    const LandStop* gate = nullptr;
                    float best = 1e30f;
                    for (const auto& stop : land.stops)
                        if (!stop.place.empty())
                            if (const float distance = away(stop.gateX, stop.gateZ); distance < best) best = distance, gate = &stop;
                    if (!door.empty()) now.gate.armed = false; // angeklickt: nicht gleich noch einmal
                    else if (gate && now.gate.crossed(best)) door = gate->id + "-bogen";
                }

                // Jemand spricht mit ihr, eine Truhe geht auf, ein Tor führt in den Ort
                if (!door.empty()) {
                    if (door.rfind("truhe-", 0) == 0) {
                        if (now.opened.insert(door).second) {
                            const Materials goods = withLoot({10, 8, 3}, more);
                            const int gold = withLoot(28, more);
                            pay("game.gold", gold), pay("game.wood", goods.wood), pay("game.stone", goods.stone), pay("game.iron", goods.iron);
                            const bool kit = std::stoi(door.substr(6)) % landKitEvery == 0;
                            if (kit) pay(kitVariable, 1);
                            if (std::stoi(door.substr(6)) % 3 == 0) registry.emplace<GearFind>(registry.create(), GearFind{1, int(Common)});
                            note(tr("land.chest", {{"gold", gold}, {"goods", costText(goods) + (kit ? ", " + trn("goods.kits", 1) : std::string())}}));
                            sound("chest.open", door);
                        } else note(tr("land.chest-empty"));
                    } else if (const auto end = door.rfind("-bogen"); end != std::string::npos && door.rfind("tor-", 0) == 0) {
                        const auto* stop = land.stop(door.substr(0, end));
                        const auto status = stop ? journey.status(stop->place) : Journey::Waiting;
                        if (status == Journey::Waiting && stop) {
                            const auto& place = places[std::size_t(placeOf(stop->place))];
                            note(place.finale && int(journey.held.size()) >= place.needs ? tr("land.gate-bell") : place.needs == 1 ? tr("land.gate-first", {{"place", places.front().name}}) : tr("land.gate", {{"count", place.needs}}));
                            sound("ui.denied");
                        } else if (stop && !now.leaving) {
                            now.leaving = true;
                            registry.emplace<runtime::TravelRequest>(registry.create(), runtime::TravelRequest{stop->place, arrivalOnFoot(journey, stop->place, clock)});
                        }
                    } else if (door.rfind("weg-", 0) == 0) {
                        const auto* stop = land.stop(door);
                        const int way = stop ? wayOf(stop->way) : -1;
                        if (way >= 0 && journey.canExplore(way) && !now.leaving) {
                            now.leaving = true;
                            journey.next = "land:" + stop->id;
                            registry.emplace<runtime::TravelRequest>(registry.create(), runtime::TravelRequest{stop->way, "ankunft"});
                        } else if (way >= 0) note(journey.explored.count(stop->way) ? tr("land.way-empty") : tr("land.way-first", {{"place", places.front().name}}));
                    } else {
                        bool spoken = false;
                        const auto stopOf = [&](const Errand& one) { return door == one.stand(); };
                        const auto own = std::find_if(land.errands.begin(), land.errands.end(), stopOf);
                        const std::string village = own == land.errands.end() ? std::string() : own->stop;
                        for (const auto& one : land.errands) // etwas für dieses Dorf dabei?
                            if (!spoken && one.kind == Errand::Bring && one.target == village && now.step(one.id) == Land::Taken) {
                                say(one, true, errandWords(one.thanks, one));
                                now.who = own->who;
                                now.face = own->woman ? "villager-woman" : "villager";
                                reward(one);
                                spoken = true;
                            }
                        if (!spoken && own != land.errands.end()) {
                            const int state_ = now.step(own->id);
                            if (state_ == 0) {
                                say(*own, false, errandWords(own->ask, *own));
                                now.errands[own->id] = Land::Taken;
                                now.tracked = own->id;
                                sound("errand.taken");
                            } else if (state_ == Land::Ready) say(*own, false, errandWords(own->thanks, *own)), reward(*own);
                            else if (state_ == Land::Taken) say(*own, false, tr("errand.where", {{"task", errandTask(*own, state_)}, {"way", wayText(now.at, errandGoal(*own, state_))}})), now.tracked = own->id;
                            else say(*own, false, tr("errand.nothing"));
                        }
                    }
                }

                // Zeichen über den Köpfen: „!“ neuer Auftrag, „?“ hier abgeben
                const std::size_t frame = std::size_t(now.time * 8.0) % 16;
                registry.each<Sign>([&](entity::Entity entity, const Sign& sign) {
                    auto& prop = *registry.get<runtime::Prop>(entity);
                    const auto* one = land.errand(sign.errand);
                    const int at = now.step(sign.errand);
                    bool parcel = false;
                    if (one) for (const auto& other : land.errands) parcel = parcel || (other.kind == Errand::Bring && other.target == one->stop && one->number == 1 && now.step(other.id) == Land::Taken);
                    prop.model = parcel || at == Land::Ready ? "sign-deliver" : at == 0 ? "sign-errand" : "";
                    prop.frame = frame;
                });
                // Verlorenes liegt am Ziel, solange es gesucht wird
                std::set<std::string> lying;
                std::vector<entity::Entity> gone;
                registry.each<Find>([&](entity::Entity entity, const Find& find) { if (now.step(find.errand) == Land::Taken) lying.insert(find.errand); else gone.push_back(entity); });
                for (const auto entity : gone) registry.destroy(entity);
                for (const auto& [id, at] : now.errands) {
                    const auto* one = land.errand(id);
                    if (at != Land::Taken || !one || one->kind != Errand::Fetch || lying.count(id)) continue;
                    if (const auto spot = land.where(one->target); spot && here(spot->x, spot->y)) {
                        const auto entity = registry.create();
                        registry.emplace<runtime::Prop>(entity, runtime::Prop{one->target + "#fund", "lost-thing"});
                        registry.emplace<Find>(entity, Find{id});
                    }
                }
                registry.each<runtime::Prop>([&](entity::Entity, runtime::Prop& prop) {
                    if (prop.model == "lost-thing") prop.frame = frame;
                    else if (prop.model == "lair-grave") prop.frame = now.cleared.count(prop.at) ? 1 : 0;
                    else if (prop.model == "chest") prop.frame = now.opened.count(prop.at) ? 1 : 0;
                });

                // Das Mühlrad knarrt und plätschert
                now.milling -= seconds;
                for (const auto& stop : land.stops)
                    if (stop.mill && now.milling <= 0.f && here(stop.wheelX, stop.wheelZ) && away(stop.wheelX, stop.wheelZ) < 60.f) {
                        sound("mill.turns", stop.id);
                        now.milling = 2.9f;
                    }
                // Vor den Wagen am Weg schnauben die Pferde, alle paar Sekunden
                now.snort -= seconds;
                if (now.snort <= 0.f)
                    for (const auto& [x, z] : land.wagons)
                        if (here(x, z) && away(x, z) < 26.f) {
                            sound("horse.snort", "held");
                            now.snort = 8.5f + 3.5f * std::sin(x + 13.7f * now.snort);
                        }

                // Gefallen: Im nächsten Dorf kommt sie wieder zu sich
                registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& hero) {
                    if (hero.health > 0.f || hero.time < 4.f || now.leaving) return;
                    const LandStop* home = nullptr;
                    float best = 1e30f;
                    for (const auto& stop : land.stops)
                        if (stop.way.empty() && now.seen.count(stop.id))
                            if (const float distance = away(stop.x, stop.z); distance < best) best = distance, home = &stop;
                    if (!home) for (const auto& stop : land.stops) if (stop.way.empty() && away(stop.x, stop.z) < best) best = away(stop.x, stop.z), home = &stop;
                    now.alive.clear();
                    now.leaving = home && goLand(registry, *home, true);
                });

                // Karte
                if (clock.pushed("map")) journey.open = !journey.open, now.chosen.clear();
                if (journey.open) {
                    for (const auto& place : places) if (clock.pushed("place-" + place.id)) now.chosen = place.id;
                    for (const auto& [id, at] : now.errands) if (at < Land::Done && clock.pushed("errand-" + id)) now.chosen = "errand-" + id, now.tracked = id;
                    if (clock.pushed("travel") && placeOf(now.chosen) >= 0 && journey.visited.count(now.chosen) && !now.leaving) {
                        now.leaving = true;
                        registry.emplace<runtime::TravelRequest>(registry.create(), runtime::TravelRequest{now.chosen, "held"});
                    }
                }

                // Über die Grenze: im Nachbarabschnitt steht dasselbe, dort geht es weiter
                if (now.leaving || !standing) return;
                const float x = std::abs(feet.x), z = std::abs(feet.z);
                if (std::max(x, z) > landAhead) {
                    if (std::abs(x - z) > 20.f || now.aheadX == now.aheadZ) now.aheadX = x > z, now.aheadZ = !now.aheadX; // in der Ecke nicht hin und her
                    // Predict where the current path actually intersects the seam.
                    // The old estimate used the current sideways offset, which could
                    // miss the prefetched chunks by hundreds of metres on diagonal walks.
                    std::optional<Vec3> crossing;
                    registry.each<runtime::Hero>([&](entity::Entity, const runtime::Hero& hero) { crossing = landCrossing(hero, half); });
                    const Vec3 predicted = crossing.value_or(now.aheadX
                        ? Vec3{std::copysign(half + landOver, feet.x), feet.y, feet.z}
                        : Vec3{feet.x, feet.y, std::copysign(half + landOver, feet.z)});
                    const auto next = land.section(predicted.x + middle.x, predicted.z + middle.y);
                    if (!next.empty() && next != level && land.allows({predicted.x + middle.x, predicted.z + middle.y})) {
                        const auto nextMiddle = land.middle(next);
                        const Vec3 there{predicted.x + middle.x - nextMiddle.x,
                            predicted.y + land.low.at(level) - land.low.at(next),
                            predicted.z + middle.y - nextMiddle.y};
                        registry.emplace<runtime::PrepareLevel>(registry.create(), runtime::PrepareLevel{next, there});
                    }
                    else if (std::max(x, z) > half - 8.f && now.message.empty()) note(tr("land.end"));
                }
                if (std::max(x, z) < half + landOver) return;
                const float low = land.low.at(level);
                std::optional<Vec3> goal;
                float yaw = 0.f;
                registry.each<runtime::Hero>([&](entity::Entity, const runtime::Hero& hero) {
                    yaw = hero.yaw;
                    if (hero.order == runtime::Hero::Order::Ground && !hero.done) goal = Vec3{hero.point.x + middle.x, hero.point.y + low, hero.point.z + middle.y};
                });
                now.leaving = goLand(registry, {now.at.x, feet.y + low, now.at.y}, yaw, goal);
                // The host processes TravelRequest on the next fixed tick. Freeze now,
                // after recording the order, so the hero and camera use the same feet.
                if (now.leaving) registry.each<runtime::Hero>([](entity::Entity, runtime::Hero& hero) {
                    hero.order = runtime::Hero::Order::Stay;
                    hero.done = true;
                    hero.walking = false;
                    hero.guard = 0.f; // no automatic pursuit during the final fixed tick
                    hero.post = hero.feet;
                    hero.path.clear();
                });
            }};
}

/// Anzeige unterwegs: wo sie ist, was jemand sagt, der verfolgte Auftrag und die Karte.
inline void landHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    using namespace fuhgame::hud;
    const Land now = currentLand(registry);
    const Journey journey = currentJourney(registry);
    if (!now.message.empty()) hud.notes.push_back(now.message);
    if (hud.clock) hud.clock->title = now.around.empty() ? tr("land.around") : now.around, hud.clock->text = now.around.empty() ? tr("land.around-text") : "", hud.clock->progress = -1.f;
    hud.corner.insert(hud.corner.begin(), {"map", "map", tr("hud.map"), "M"});
    const auto* tracked = land.errand(now.tracked);
    if (now.talking > 0.f) hud.dialog = HudDialog{now.face, now.who, now.text, {}};
    if (tracked && now.step(tracked->id) > 0 && now.step(tracked->id) < Land::Done)
        hud.guide = HudGuide{"chronicle", tracked->title, errandTask(*tracked, now.step(tracked->id)) + " (" + wayText(now.at, errandGoal(*tracked, now.step(tracked->id))) + ")"};
    if (!journey.open) return;

    using fuhgl::math::Vec3;
    const Vec3 colours[] = {{.72f, .69f, .64f}, {1.f, .72f, .20f}, {.45f, .76f, .34f}, {.88f, .26f, .20f}};
    HudBoard board;
    board.title = tr("land.title");
    board.picture = "reisekarte";
    // Wilma, Aufträge und tatsächliche Ortsmittelpunkte teilen die Terrainprojektion.
    const auto on = [](fuhgl::math::Vec2 at) { return land.mapPin(at); };
    for (const auto& place : places) {
        const auto status = place.level.empty() ? Journey::Waiting : journey.status(place.level);
        HudBoard::Mark mark;
        mark.button.id = "place-" + place.id;
        mark.button.picture = place.picture;
        mark.button.title = place.name;
        mark.button.tint = colours[status];
        mark.button.chosen = now.chosen == place.id;
        const auto* stop = land.gateOf(place.id);
        const auto position = stop ? on({stop->gateX, stop->gateZ}) : fuhgl::math::Vec2{place.x, place.y};
        mark.x = position.x, mark.y = position.y, mark.left = place.left;
        mark.text = status == Journey::Held ? tr("place.held") : status == Journey::Called ? tr("place.calls") : status == Journey::Lost ? tr("place.lost") : place.about.str();
        board.marks.push_back(std::move(mark));
    }
    int open = 0;
    for (const auto& [id, at] : now.errands) {
        const auto* one = land.errand(id);
        if (!one || at >= Land::Done) continue;
        ++open;
        const auto goal = errandGoal(*one, at);
        if (open <= 5) {
            HudBoard::Mark mark;
            mark.button.id = "errand-" + id;
            mark.button.picture = "star";
            mark.button.tint = Vec3{1.f, .86f, .30f};
            mark.button.chosen = now.tracked == id;
            const auto spot = on(goal);
            mark.x = spot.x, mark.y = spot.y;
            board.marks.push_back(std::move(mark));
            board.details.push_back((now.tracked == id ? "> " : "- ") + one->title.str() + ", " + wayText(now.at, goal));
        }
    }
    {
        HudBoard::Mark me;
        me.button.id = "me";
        me.button.picture = "hero";
        me.button.title = "Wilma";
        me.button.tint = Vec3{.42f, .70f, .98f};
        auto world = now.at;
        const auto middle = land.middle(currentLevel(registry).id);
        registry.each<fuhgame::runtime::Hero>([&](fuhgame::entity::Entity, const fuhgame::runtime::Hero& hero) {
            if (hero.placed) world = {hero.feet.x + middle.x, hero.feet.z + middle.y};
        });
        const auto spot = on(world);
        me.x = spot.x, me.y = spot.y;
        board.marks.push_back(std::move(me));
    }
    int finished = 0, villages = 0, seen = 0;
    for (const auto& [id, at] : now.errands) finished += at == Land::Done;
    for (const auto& stop : land.stops) if (stop.way.empty() && !stop.mill) ++villages, seen += int(now.seen.count(stop.id));
    if (const int chosen = placeOf(now.chosen); chosen >= 0) {
        const auto& place = places[std::size_t(chosen)];
        const auto* gate = land.gateOf(place.level);
        const auto status = journey.status(place.level);
        board.info = HudInfo{place.picture, place.name, status == Journey::Waiting ? tr("land.gate-more") : status == Journey::Held ? place.thanks.str() : place.call.str(), -1.f, ""};
        if (gate) board.details.insert(board.details.begin(), tr("land.on-foot", {{"way", wayText(now.at, {gate->gateX, gate->gateZ})}}));
        if (journey.visited.count(place.level)) {
            HudButton go{"travel", "learn-1", tr("land.go", {{"place", place.name}})};
            go.chosen = true;
            board.buttons.push_back(std::move(go));
        }
    } else
        board.info = HudInfo{"map", now.around.empty() ? tr("land.around") : now.around, tr("land.progress", {{"seen", seen}, {"villages", villages}, {"done", finished}, {"errands", land.errands.size()}}), -1.f, ""};
    if (board.details.empty()) board.details.push_back(tr("land.hint"));
    if (board.details.size() > 8) board.details.resize(8);
    board.buttons.push_back({"map", "close", tr("common.close"), "M"});
    hud.board = std::move(board);
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Eine Zeile für Protokoll und Tests.
inline std::string landText(const fuhgame::entity::Registry& registry) {
    const Land now = currentLand(registry);
    int open = 0, done = 0;
    for (const auto& [id, at] : now.errands) (at == Land::Done ? done : open) += 1;
    return "Land " + std::to_string(int(now.at.x)) + "/" + std::to_string(int(now.at.y)) + (now.around.empty() ? "" : ", " + now.around) + ", Aufträge " + std::to_string(open) + " offen, " + std::to_string(done) + " erledigt" + (now.message.empty() ? "" : ". " + now.message);
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
inline std::string landTask(const fuhgame::entity::Registry& registry) {
    const Land now = currentLand(registry);
    const auto* one = land.errand(now.tracked);
    return one ? one->title.str() + ": " + errandTask(*one, now.step(one->id)) : std::string();
}

} // namespace towerdefense
