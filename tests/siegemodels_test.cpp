// Kleine Geometrieprüfung ohne Fenster und ohne Spielzustand.
#include "../siegemodels.hpp"
#include "../materials.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <set>
#include <string>

int main() {
    using namespace towerdefense::siegemodels;
    using fuhgl::render::MeshData;
    bool ok = true;
    const auto check = [&](bool pass, const std::string& message) {
        if (!pass) { std::cerr << "FEHLER: " << message << '\n'; ok = false; }
    };
    const auto catalog = models();
    check(catalog.size() == 24, "12 Ruhemodelle und 12 Aktionen");
    std::set<std::string> names;
    std::size_t totalBytes = 0;
    for (const auto& model : catalog) {
        check(names.insert(model.name).second, "eindeutige ID " + model.name);
        const auto palette = towerdefense::materials(model.name);
        for (const auto& frame : model.frames) {
            check(!frame.vertices.empty() && frame.vertices.size() % MeshData::kFloatsPerVertex == 0 &&
                  !frame.indices.empty() && frame.indices.size() % 3 == 0 &&
                  frame.indices.size() / 3 <= triangleBudget, "Meshbudget " + model.name);
            check(std::all_of(frame.indices.begin(), frame.indices.end(), [&](unsigned i) { return i < frame.vertexCount(); }),
                  "Indexgrenzen " + model.name);
            check(std::all_of(frame.vertices.begin(), frame.vertices.end(), [](float v) { return std::isfinite(v); }),
                  "endliche Vertexwerte " + model.name);
            float minY = std::numeric_limits<float>::max();
            for (std::size_t v = 0; v < frame.vertices.size(); v += MeshData::kFloatsPerVertex) {
                minY = std::min(minY, frame.vertices[v + 1]);
                check(std::any_of(palette.begin(), palette.end(), [&](const auto& material) {
                    return material.color[0] == frame.vertices[v + 6] && material.color[1] == frame.vertices[v + 7] &&
                           material.color[2] == frame.vertices[v + 8] && material.material != "plain";
                }), "Reliefmaterial " + model.name);
            }
            check(minY >= -.02f && minY <= .16f, "Bodenkontakt " + model.name);
            totalBytes += frame.vertices.size() * sizeof(float) + frame.indices.size() * sizeof(unsigned);
        }
        check(model.stride == 0.f && model.solid == fuhgame::project::ModelSolid::No, "nur visuelles Modell");
        std::cout << model.name << ": " << model.frames.front().indices.size() / 3 << " Dreiecke, "
                  << model.frames.size() << " Bilder\n";
    }
    check(actionPose(0) == 0.f && actionPose(actionFrames - 1) == 0.f,
          "exakte numerische Clipgrenzen");
    for (std::size_t i = 0; i + 1 < catalog.size(); i += 2) {
        const auto& rest = catalog[i];
        const auto& action = catalog[i + 1];
        check(rest.frames.size() == 1 && action.frames.size() == actionFrames, "Clipanzahl");
        check(action.name == rest.name + "-aktion", "Clip-ID");
        check(rest.frames[0].vertices == action.frames.front().vertices &&
              rest.frames[0].vertices == action.frames.back().vertices &&
              rest.frames[0].indices == action.frames.front().indices &&
              rest.frames[0].indices == action.frames.back().indices, "nahtlose Ruhepose " + rest.name);
        for (const auto& frame : action.frames)
            check(frame.indices.size() == rest.frames[0].indices.size(), "konstante Topologie " + rest.name);
        check(action.frames[actionFrames / 2].vertices != rest.frames[0].vertices, "sichtbare Bewegung " + rest.name);
        if (i % 6 != 0)
            check(rest.frames[0].indices.size() > catalog[i - 2].frames[0].indices.size(), "zusätzliche Stufendetails " + rest.name);
    }
    check(totalBytes < 20 * 1024 * 1024, "CPU-Rohdaten unter 20 MiB");
    std::cout << "Rohdaten: " << totalBytes << " Bytes\n";
    return ok ? 0 : 1;
}
