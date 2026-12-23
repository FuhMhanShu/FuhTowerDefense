// Modelle: vorhanden, animiert und innerhalb des Dreiecksbudgets.
#include "../models.hpp"

#include <iostream>

namespace {
bool check(const char* name, const std::vector<fuhgl::render::MeshData>& frames, std::size_t budget) {
    const auto triangles = frames[0].indices.size() / 3;
    std::cout << name << ": " << triangles << " Dreiecke, " << frames.size() << " Bilder\n";
    const bool moving = frames.size() == 1 || frames[0].vertices != frames[1].vertices;
    return triangles > 1000 && triangles <= budget && moving;
}
} // namespace

int main() {
    bool ok = check("zombie", towerdefense::zombie::walkFrames(4, .016f), 40000);
    ok &= check("turm", {towerdefense::tower::mesh()}, 60000);
    ok &= check("schuetze", towerdefense::tower::shootFrames(4), 40000);
    ok &= check("kiste", towerdefense::props::chestFrames(), 30000);
    ok &= check("basis", towerdefense::props::baseFrames(3), 60000);
    ok &= check("sterben", towerdefense::zombie::dieFrames(3, .016f), 40000);
    ok &= check("angriff", towerdefense::zombie::attackFrames(3, .016f), 40000);
    ok &= check("laterne", towerdefense::props::lanternFrames(3), 30000);
    ok &= check("bauplatz", {towerdefense::props::buildSite()}, 30000);
    ok &= check("graeber", {towerdefense::props::graves()}, 40000);
    return ok ? 0 : 1;
}
