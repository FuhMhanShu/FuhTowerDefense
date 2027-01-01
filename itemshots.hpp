// Bilder der Tasche aus den echten Modellen (worn.hpp): Was im Fach liegt, sieht aus wie an Wilma.
// Einmal beim Start gerechnet. Gibt es kein Modell, bleibt das gemalte Bild aus itemart.hpp.
#pragma once

#include "itemart.hpp"
#include "items.hpp"
#include "worn.hpp"

#include <fuhgame/hud/mesh_picture.hpp>

namespace towerdefense::hudart {

inline fuhgame::hud::HudShot itemShot(const GearKind& kind) {
    fuhgame::hud::HudShot shot;
    shot.from = {-.45f, .30f, 1.f}; // Wilma blickt nach +z
    if (kind.slot == WeaponGear || std::string(kind.id) == "parry") shot.from = {-1.f, .30f, .12f}, shot.roll = -45.f; // flach und schräg durchs Fach, Spitze oben
    else if (kind.slot == ShieldGear) shot.from = {1.f, .18f, .42f};
    else if (kind.slot == FootGear || kind.slot == BagGear) shot.from = {-.9f, .35f, .8f};
    return shot;
}

/// Handschuhe und Stiefel rücken zusammen, sonst bliebe die Mitte des Bildes leer.
inline void pairUp(fuhgl::render::MeshData& mesh, float gap) {
    constexpr int floats = fuhgl::render::MeshData::kFloatsPerVertex;
    float inner = 1e9f;
    for (std::size_t i = 0; i < mesh.vertices.size(); i += floats) inner = std::min(inner, std::abs(mesh.vertices[i]));
    for (std::size_t i = 0; i < mesh.vertices.size(); i += floats) mesh.vertices[i] -= std::copysign(inner - gap, mesh.vertices[i]);
}

/// Nur die Dreiecke behalten, deren Mitte `keep` gefällt: Ketten und Riemen machen das Stück selbst sonst winzig.
template <class Keep> void cutMesh(fuhgl::render::MeshData& mesh, const Keep& keep) {
    constexpr int floats = fuhgl::render::MeshData::kFloatsPerVertex;
    fuhgl::render::MeshData cut;
    for (std::size_t t = 0; t + 2 < mesh.indices.size(); t += 3) {
        Vec3 middle{};
        for (std::size_t k = 0; k < 3; ++k) { const float* v = &mesh.vertices[mesh.indices[t + k] * floats]; middle = middle + Vec3{v[0], v[1], v[2]} * (1.f / 3.f); }
        if (!keep(middle)) continue;
        for (std::size_t k = 0; k < 3; ++k) {
            const auto from = mesh.vertices.begin() + std::ptrdiff_t(mesh.indices[t + k] * floats);
            cut.indices.push_back(unsigned(cut.vertexCount()));
            cut.vertices.insert(cut.vertices.end(), from, from + floats);
        }
    }
    mesh = std::move(cut);
}

inline void itemShots(std::vector<fuhgame::hud::HudPicture>& all) {
    for (const auto& kind : gearKinds) {
        if (std::string(kind.id) == "boots") continue; // am Körper sind es nur Beschläge auf Wilmas eigenen Stiefeln
        auto model = worn::part(kind.id);
        if (model.mesh.indices.empty()) continue;
        if (kind.slot == HandGear || kind.slot == FootGear) pairUp(model.mesh, .02f);
        else if (kind.slot == AmuletGear) cutMesh(model.mesh, [](const Vec3& at) { return at.z > .125f && std::abs(at.x) < .065f; });
        else if (kind.slot == BagGear) cutMesh(model.mesh, [](const Vec3& at) { return at.y < .985f && at.x < 0.f; });
        auto shot = fuhgame::hud::meshPicture(model.mesh, std::string("item-") + kind.id, 128, itemShot(kind));
        for (auto& picture : all) if (picture.name == shot.name) { picture = std::move(shot); break; }
    }
}

} // namespace towerdefense::hudart
