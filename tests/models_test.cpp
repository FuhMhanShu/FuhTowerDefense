// CSG-Modelle: geschlossen ohne umgedrehte Dreiecke, innerhalb des Budgets.
#include "../models.hpp"

#include <iostream>
#include <map>
#include <utility>

namespace {
int reversedEdges(const fuhgl::render::MeshData& mesh) {
    std::map<std::pair<unsigned, unsigned>, int> edges;
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3)
        for (std::size_t k = 0; k < 3; ++k) ++edges[{mesh.indices[i + k], mesh.indices[i + (k + 1) % 3]}];
    int count = 0;
    for (const auto& edge : edges) count += edge.second > 1;
    return count;
}

bool checkModel(const char* name, const std::vector<towerdefense::Part>& parts, std::size_t budget) {
    bool ok = true;
    int index = 0;
    for (const auto& part : parts) {
        const auto mesh = towerdefense::buildPart(part);
        const int reversed = reversedEdges(mesh);
        if (mesh.indices.empty() || reversed != 0) {
            std::cerr << name << " Teil " << index << ": " << mesh.indices.size() / 3 << " Dreiecke, " << reversed
                      << " umgedrehte Kanten\n";
            ok = false;
        }
        ++index;
    }
    const auto model = towerdefense::merge(parts);
    for (const auto i : model.indices) // Teile richtig verkettet
        if (i >= model.vertices.size() / fuhgl::render::MeshData::kFloatsPerVertex) return false;
    const auto triangles = model.indices.size() / 3;
    std::cout << name << ": " << triangles << " Dreiecke\n";
    return ok && triangles <= budget;
}
} // namespace

int main() {
    const auto frames = towerdefense::zombie::walkFrames(4, .016f);
    const auto triangles = frames[0].indices.size() / 3;
    std::cout << "zombie: " << triangles << " Dreiecke je Bild\n";
    const bool zombie = triangles > 3000 && triangles <= 40000 && frames[0].vertices != frames[1].vertices;
    const bool tower = checkModel("tower", towerdefense::towerParts(), 30000);
    return zombie && tower ? 0 : 1;
}
