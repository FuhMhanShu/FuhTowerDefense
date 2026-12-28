// Offene Welt (land.hpp): Daten passen zusammen, und man kommt zu Fuß überall hin. Mit „alle“ über das ganze Land (rund zwei Minuten),
// sonst nur entlang der Strecke Adorf–Greiz.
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
    check(wayText({0, 0}, {300, -300}) == "420 m nach Nordosten" && wayText({0, 0}, {0, 1240}) == "1,2 km nach Süden", "Himmelsrichtung");
    Land before, after;
    before.errands = {{land.errands.front().id, Land::Ready}};
    before.cleared = {{"rudel-3", 12.5}};
    before.opened = {"truhe-1"};
    before.tracked = land.errands.front().id;
    readKept(writeKept(before), after);
    check(after.errands == before.errands && after.cleared == before.cleared && after.opened == before.opened && after.tracked == before.tracked, "Spielstand");

    // Wege: je Abschnitt die zusammenhängenden Flächen, an den Grenzen verbunden
    project::Manifest manifest;
    if (!project::loadManifest(".", manifest, error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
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
                for (int d = 0; d < 4; ++d)
                    if (grid.linked(a, b, d * 2) && at(a + dx[d], b + dz[d]) < 0) at(a + dx[d], b + dz[d]) = id, next.push({a + dx[d], b + dz[d]});
            }
            return id;
        };
        const auto areaAt = [&](float x, float z, int rings) {
            int a, b;
            return grid.nearestWalkable({x - middle.x, world.heightAt(x - middle.x, z - middle.y), z - middle.y}, rings, a, b) ? fill(a, b) : -1;
        };
        const float half = land.size * .5f;
        for (int side = 0; side < 4; ++side)
            for (int i = 0; i < int(land.size) / 4; ++i) {
                const float along = -half + 2.f + 4.f * float(i), edge = side % 2 ? half : -half;
                const float x = middle.x + (side < 2 ? edge : along), z = middle.y + (side < 2 ? along : edge);
                int a, b;
                if (!grid.cellAt({x - middle.x, 0.f, z - middle.y}, a, b) || !grid.walkable(a, b)) continue;
                const int here = fill(a, b);
                const auto [known, fresh] = seams.try_emplace({int(x), int(z)}, here);
                if (!fresh) parent[std::size_t(root(here))] = root(known->second);
            }
        const auto mark = [&](const std::string& id, float x, float z, int rings) {
            if (std::abs(x - middle.x) > half || std::abs(z - middle.y) > half) return;
            const int found = areaAt(x, z, rings);
            check(found >= 0, level + ": " + id + " steht nicht auf festem Boden");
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
