// Offene Welt (land.hpp): Daten passen zusammen, und man kommt zu Fuß überall hin. Mit „alle“ über das ganze Land (rund zwei Minuten),
// sonst nur entlang der Strecke Adorf–Greiz; mit „orte“ nur die Straßenenden aller Orte.
#include "../balance.hpp"
#include "../land.hpp"

#include <fuhgame/project/level_world.hpp>
#include <fuhgame/runtime/npc_agents.hpp>
#include <fuhglgraphics/procedural/worldgen.hpp>

#include <functional>
#include <iostream>
#include <queue>

int main(int argc, char** argv) {
    using namespace towerdefense;
    using namespace fuhgame;
    std::string error;
    if (!fuhgame::runtime::loadTexts(".", error) || !loadBalance("balance.json", error) || !loadLand(".", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
    int failures = 0;
    const auto check = [&](bool ok, const std::string& what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };

    // Daten
    check(land.columns * land.rows == int(land.low.size()), "jeder Abschnitt hat einen Nullpunkt");
    for (const auto& place : places) if (!place.level.empty()) check(land.gateOf(place.level) != nullptr, "Tor nach " + place.id);
    for (const auto& way : ways) check(std::any_of(land.stops.begin(), land.stops.end(), [&](const LandStop& stop) { return stop.way == way.level; }), "Eingang zu " + way.level);
    std::set<std::string> asked;
    for (const auto& one : land.errands) {
        asked.insert(one.stop);
        check(one.gold > 0 && one.xp > 0 && !one.ask.empty() && !one.thanks.empty(), one.id + ": Text und Lohn");
        check(one.kind == Errand::Bring ? land.stop(one.target) != nullptr : one.target.rfind("rudel-", 0) == 0, one.id + ": Ziel");
    }
    for (const auto& stop : land.stops) check(!stop.way.empty() || asked.count(stop.id) > 0, "Auftrag in " + stop.name);
    check(land.section(-5.f, 5.f).empty() && land.section(5.f, 5.f) == "land-0000", "Abschnitte");
    // Map center positions must use the same calibration as world markers across both axes.
    check(land.projection.valid(), "Terrainprojektion");
    for (const auto& place : places) {
        const auto* stop = land.gateOf(place.id);
        if (!stop) continue;
        const auto pin = land.projection.onMap({stop->gateX, stop->gateZ});
        check(land.allows({stop->gateX, stop->gateZ}), "Tor innerhalb der Grenze " + place.id);
        if (place.id != "erlbach") check(std::hypot(pin.x - place.x, pin.y - place.y) < .04f, "Kartenposition " + place.id);
    }
    {
        runtime::Hero hero;
        hero.feet = {-325.f, 0.f, 0.f};
        runtime::sendTo(hero, fuhgl::math::Vec3{-390.f, 0.f, 0.f});
        check(limitLandEdge(land, land.middle("land-0000"), hero) &&
              hero.feet.x == -320.f + landEdgeInset && hero.done, "Außenrand sperrt Geländeüberhang");
        hero.feet = {310.f, 0.f, 0.f};
        runtime::sendTo(hero, fuhgl::math::Vec3{350.f, 0.f, 0.f});
        check(!limitLandEdge(land, land.middle("land-0000"), hero) &&
              hero.point.x == 350.f, "Innere Abschnittsgrenze bleibt offen");
    }
    for (const auto& stop : land.stops) check(land.allows({stop.x, stop.z}), "Ort innerhalb der Grenze " + stop.id);
    for (const auto& spot : land.spots) check(land.allows({spot.x, spot.z}), "Fundort innerhalb der Grenze " + spot.id);
    {
        LandMap simple;
        simple.columns = simple.rows = 1;
        simple.border = {{0, 0}, {400, 0}, {400, 640}, {0, 640}};
        runtime::Hero hero;
        const fuhgl::math::Vec2 middle{320, 320};
        hero.feet = {70, 0, 0};
        std::optional<fuhgl::math::Vec3> safe;
        runtime::sendTo(hero, fuhgl::math::Vec3{200, 0, 0});
        check(limitLandBorder(simple, middle, hero, safe) && hero.point.x < 80.f && hero.point.x > 79.f, "Auftrag endet vor Landesgrenze");
        hero.feet = {85, 0, 0};
        check(limitLandBorder(simple, middle, hero, safe) && hero.feet.x == 70.f && hero.done, "NPC-Kampf oder Weg überschreitet Grenze nicht");
    }
    {
        runtime::Hero hero;
        hero.feet = {200, 0, 100};
        hero.path = {{300, 0, 190}, {350, 0, 240}};
        const auto crossing = landCrossing(hero, 320.f);
        check(crossing && std::abs(crossing->x - 332.f) < .01f &&
              std::abs(crossing->z - 222.f) < .01f, "Vorladen anhand des tatsächlichen Weges");
    }
    {
        // The destination saves an identical global position and walking goal,
        // merely translated into the new tile's origin and elevation datum.
        entity::Registry registry;
        const auto* stop = land.gateOf("adorf");
        const fuhgl::math::Vec3 global{stop->gateX, stop->y, stop->gateZ};
        const fuhgl::math::Vec3 goal{global.x+8.f, global.y, global.z+8.f};
        check(goLand(registry, global, .5f, goal), "Reise an eine gültige Koordinate");
        const auto section = land.section(global.x, global.z);
        const auto middle = land.middle(section);
        bool found = false;
        registry.each<LandGo>([&](entity::Entity, const LandGo& go) {
            found = true;
            check(std::abs(go.feet.x + middle.x - global.x) < .001f &&
                  std::abs(go.feet.z + middle.y - global.z) < .001f &&
                  std::abs(go.feet.y + land.low.at(section) - global.y) < .001f &&
                  go.goal && std::abs(go.goal->x + middle.x - goal.x) < .001f &&
                  std::abs(go.goal->z + middle.y - goal.z) < .001f && go.yaw == .5f,
                  "Abschnittswechsel erhält Position, Richtung und Gehziel");
        });
        check(found, "Reiseanfrage speichert Füße");
    }
    check(wayText({0, 0}, {300, -300}) == "420 m nach Nordosten" && wayText({0, 0}, {0, 1240}) == "1,2 km nach Süden", "Himmelsrichtung");
    Land before, after;
    before.errands = {{land.errands.front().id, Land::Ready}};
    before.cleared = {{"rudel-3", 12.5}};
    before.opened = {"truhe-1"};
    before.tracked = land.errands.front().id;
    readKept(writeKept(before), after);
    check(after.errands == before.errands && after.cleared == before.cleared && after.opened == before.opened && after.tracked == before.tracked, "Spielstand");

    // Ohne Knopf hinein und hinaus
    Threshold gate;
    check(!gate.crossed(1.f) && !gate.crossed(8.f) && !gate.crossed(2.f), "wer gerade ankam, bleibt");
    check(!gate.crossed(11.f) && !gate.crossed(5.f) && gate.crossed(3.f) && !gate.crossed(3.f), "wer zurückkommt, geht einmal hindurch");
    Journey trip;
    trip.here = "adorf";
    Clock clock;
    check(arrivalOnFoot(trip, "adorf", clock) == "zombie-spawn" && arrivalOnFoot(trip, "syrau", clock) == "zombie-spawn", "morgens am Straßenende");
    clock.time = daySeconds - 20.0;
    check(arrivalOnFoot(trip, "adorf", clock) == "held" && arrivalOnFoot(trip, "syrau", clock) == "zombie-spawn", "kurz vor der Nacht gleich an der Basis, jeder Ort hat seine eigene Uhr");
    trip.stored["syrau"] = jsonObject();
    trip.stored["syrau"].obj["clock"] = writeKept(clock);
    check(arrivalOnFoot(trip, "syrau", {}) == "held", "die Uhr des anderen Ortes zählt");

    // Wege: je Abschnitt die zusammenhängenden Flächen, an den Grenzen verbunden
    project::Manifest manifest;
    if (!project::loadManifest(".", manifest, error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
    // Das Straßenende jedes Ortes ist begehbar, und der Wegweiser daneben steht frei (ohne „orte“ nur Adorf)
    const bool towns = argc > 1 && std::string(argv[1]) == "orte";
    for (const auto& stop : land.stops) {
        if (stop.place.empty()) continue;
        check(stop.roadEnd.x != 0.f || stop.roadEnd.y != 0.f, stop.place + ": Straßenende fehlt");
        if (!towns && stop.place != "adorf") continue;
        project::LevelDocument document;
        fuhglgraphics::procedural::GeneratedWorld world;
        if (!project::loadLevel(".", "levels/" + stop.place + ".json", manifest, document, error)) { check(false, stop.place + ": " + error); continue; }
        document.world->landscape->trees = document.world->landscape->bushes = 0;
        if (!project::generateLevelWorld(".", manifest, *document.world, world, error)) { check(false, stop.place + ": " + error); continue; }
        physics::CollisionWorld collision(world);
        runtime::NpcAgents npcs;
        if (!npcs.build({}, collision, error, {}, false, true)) { check(false, stop.place + ": " + error); continue; }
        for (const float side : {0.f, 2.6f}) {
            int a, b;
            const float x = stop.roadEnd.x + side, z = stop.roadEnd.y;
            // In Adorf stehen Fässer um die Stelle: zwei Schritte daneben reichen, `Threshold::inside` ist größer.
            check(npcs.grid().nearestWalkable({x, world.heightAt(x, z), z}, 2, a, b), stop.place + (side > 0.f ? ": Wegweiser steht nicht frei" : ": Straßenende nicht begehbar"));
        }
        std::cout << stop.place << ": Höhe am Wegweiser " << world.heightAt(stop.roadEnd.x + 2.6f, stop.roadEnd.y) - world.heightAt(stop.roadEnd.x, stop.roadEnd.y) << '\n';
    }
    if (towns) return failures ? 1 : 0;
    const bool all = argc > 1 && std::string(argv[1]) == "alle";
    const auto *start = land.gateOf("adorf"), *goal = land.gateOf("greiz");
    std::vector<int> parent;
    const std::function<int(int)> root = [&](int i) { return parent[std::size_t(i)] == i ? i : parent[std::size_t(i)] = root(parent[std::size_t(i)]); };
    std::map<std::pair<int, int>, int> seams; // Punkt auf einer Grenze (alle 4 m) -> Fläche
    std::map<std::string, int> area;          // Dorf, Tor oder Fundort -> Fläche
    int sections = 0;
    for (const auto& [level, low] : land.low) {
        const auto middle = land.middle(level);
        if (!all && (middle.x < std::min(start->x, goal->x) - 700.f || middle.x > std::max(start->x, goal->x) + 400.f || middle.y < goal->z - 400.f || middle.y > start->z + 400.f)) continue;
        ++sections;
        project::LevelDocument document;
        fuhglgraphics::procedural::GeneratedWorld world;
        if (!project::loadLevel(".", "levels/" + level + ".json", manifest, document, error)) { check(false, level + ": " + error); continue; }
        document.world->landscape->trees = document.world->landscape->bushes = 0; // stehen niemandem im Weg
        if (!project::generateLevelWorld(".", manifest, *document.world, world, error)) { check(false, level + ": " + error); continue; }
        check(world.heightmap.size() > 0 && std::abs(world.sizeX - 800.f) < .5f, level + ": Größe");
        physics::CollisionWorld collision(world);
        runtime::NpcAgents npcs;
        if (!npcs.build({}, collision, error, {}, false, true)) { check(false, level + ": " + error); continue; }
        const auto& grid = npcs.grid();
        std::vector<int> part(std::size_t(grid.width()) * std::size_t(grid.depth()), -1);
        std::vector<bool> permitted(part.size(), false);
        // Precompute the polygon's intersections once per grid row. The
        // flood-fill below then tests only a bit, not every border segment.
        for (int z = 0; z < grid.depth(); ++z) {
            const float worldZ = grid.center(0,z).z + middle.y;
            std::vector<float> crossings;
            for (std::size_t i = 0, j = land.border.size()-1; i < land.border.size(); j = i++) {
                const auto a = land.border[i], b = land.border[j];
                if ((a.y > worldZ) != (b.y > worldZ))
                    crossings.push_back(a.x + (b.x-a.x)*(worldZ-a.y)/(b.y-a.y));
            }
            std::sort(crossings.begin(), crossings.end());
            for (int x = 0; x < grid.width(); ++x) {
                const float worldX = grid.center(x,z).x + middle.x;
                permitted[std::size_t(z)*grid.width()+x] = worldX >= 0 && worldX < land.size*land.columns &&
                    worldZ >= 0 && worldZ < land.size*land.rows &&
                    (std::distance(std::upper_bound(crossings.begin(), crossings.end(), worldX), crossings.end()) % 2 != 0);
            }
        }
        const auto legal = [&](int x, int z) { return permitted[std::size_t(z)*grid.width()+x]; };
        const auto fill = [&](int x, int z) {
            const auto at = [&](int a, int b) -> int& { return part[std::size_t(b) * std::size_t(grid.width()) + std::size_t(a)]; };
            if (at(x, z) >= 0) return at(x, z);
            const int id = int(parent.size());
            parent.push_back(id);
            std::queue<std::pair<int, int>> next;
            next.push({x, z});
            at(x, z) = id;
            constexpr int dx[4] = {1, 0, -1, 0}, dz[4] = {0, 1, 0, -1};
            while (!next.empty()) {
                const auto [a, b] = next.front();
                next.pop();
                for (int d = 0; d < 4; ++d) {
                    if (!grid.linked(a, b, d * 2) || at(a + dx[d], b + dz[d]) >= 0) continue;
                    if (!legal(a + dx[d], b + dz[d])) continue;
                    at(a + dx[d], b + dz[d]) = id;
                    next.push({a + dx[d], b + dz[d]});
                }
            }
            return id;
        };
        const auto areaAt = [&](float x, float z, int rings) {
            int a, b;
            if (!grid.nearestWalkable({x - middle.x, world.heightAt(x - middle.x, z - middle.y), z - middle.y}, rings, a, b)) return -1;
            return legal(a,b) ? fill(a, b) : -1;
        };
        const float half = land.size * .5f;
        for (int side = 0; side < 4; ++side)
            for (int i = 0; i < int(land.size) / 4; ++i) {
                const float along = -half + 2.f + 4.f * float(i), edge = side % 2 ? half : -half;
                const float x = middle.x + (side < 2 ? edge : along), z = middle.y + (side < 2 ? along : edge);
                int a, b;
                if (!land.allows({x, z}) || !grid.cellAt({x - middle.x, 0.f, z - middle.y}, a, b) || !grid.walkable(a, b)) continue;
                if (!legal(a,b)) continue;
                const int here = fill(a, b);
                const auto [known, fresh] = seams.try_emplace({int(x), int(z)}, here);
                if (!fresh) parent[std::size_t(root(here))] = root(known->second);
            }
        const auto mark = [&](const std::string& id, float x, float z, int rings) {
            if (std::abs(x - middle.x) > half || std::abs(z - middle.y) > half) return;
            const int found = areaAt(x, z, rings);
            check(found >= 0, level + ": " + id + " steht nicht auf festem Boden");
            if (found < 0) {
                int a, b;
                if (grid.nearestWalkable({x-middle.x, world.heightAt(x-middle.x, z-middle.y), z-middle.y}, 24, a, b)) {
                    const auto cell = grid.center(a,b);
                    std::cerr << "  Nächster begehbarer Punkt: " << cell.x + middle.x << "/" << cell.z + middle.y << '\n';
                }
            }
            if (found >= 0) area[id] = found;
        };
        for (const auto& stop : land.stops) {
            mark(stop.id, stop.x, stop.z, 3);
            if (!stop.place.empty()) mark(stop.id + "-bogen", stop.gateX, stop.gateZ, 3);
        }
        for (const auto& spot : land.spots) mark(spot.id, spot.x, spot.z, 4);
    }
    check(area.count("tor-adorf-bogen") && area.count("tor-greiz-bogen") && root(area["tor-adorf-bogen"]) == root(area["tor-greiz-bogen"]), "von Adorf zu Fuß bis Greiz");
    int cut = 0;
    if (area.count("tor-adorf-bogen"))
        for (const auto& [id, found] : area) if (all && root(found) != root(area["tor-adorf-bogen"])) { std::cerr << "  abgeschnitten: " << id << '\n'; ++cut; }
    check(cut == 0, std::to_string(cut) + " Ziele nicht erreichbar");
    std::cout << sections << " Abschnitte, " << area.size() << " Ziele, " << (failures ? "Fehler" : "alles erreichbar") << '\n';
    return failures ? 1 : 0;
}
