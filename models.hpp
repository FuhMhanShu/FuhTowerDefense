// Eigene Modelle aus CSG (M2, GE-03): Zombie und Turm. Ursprung am Boden, Blick nach -Z.
// Jedes Teil wird einzeln vernetzt, das vermeidet die bekannten CSG-Löcher bei dünnen Teilen.
#pragma once

#include "zombie.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgl/render/solid.hpp>

#include <vector>

namespace towerdefense {

struct Part {
    fuhgl::render::SolidPtr solid;
    fuhgl::math::Vec3 color;
    int resolution;
};

inline fuhgl::render::MeshData buildPart(const Part& part) {
    return part.solid->buildMeshData(part.resolution, part.color);
}

inline fuhgl::render::MeshData merge(const std::vector<Part>& parts) {
    fuhgl::render::MeshData out;
    for (const auto& part : parts) {
        const auto mesh = buildPart(part);
        const auto base = static_cast<unsigned>(out.vertices.size() / fuhgl::render::MeshData::kFloatsPerVertex);
        out.vertices.insert(out.vertices.end(), mesh.vertices.begin(), mesh.vertices.end());
        for (const auto index : mesh.indices) out.indices.push_back(base + index);
    }
    return out;
}

inline fuhgl::render::SolidPtr box(float x, float y, float z, float hx, float hy, float hz) {
    using namespace fuhgl::render;
    return translated(makeCube({hx, hy, hz}), {x, y, z});
}

inline std::vector<Part> towerParts() {
    using namespace fuhgl::render;
    const fuhgl::math::Vec3 stone{0.50f, 0.48f, 0.45f}, darkStone{0.30f, 0.29f, 0.30f}, roof{0.55f, 0.10f, 0.08f},
        wood{0.22f, 0.13f, 0.07f};
    std::vector<Part> parts{
        {translated(makeCylinder(1.6f, 0.7f), {0.f, 0.35f, 0.f}), darkStone, 12},
        {translated(makeCylinder(1.15f, 3.9f), {0.f, 2.6f, 0.f}), stone, 12},
        {translated(makeCylinder(1.65f, 0.5f), {0.f, 4.75f, 0.f}), darkStone, 12}, // Plattform
        {box(0.f, 1.35f, -1.13f, 0.34f, 0.65f, 0.10f), wood, 8},                   // Tür
    };
    // Zinnen und die vier Pfosten des Dachs.
    for (const float x : {-1.3f, 1.3f})
        for (const float z : {0.f}) parts.push_back({box(x, 5.3f, z, 0.24f, 0.32f, 0.36f), stone, 8});
    for (const float z : {-1.3f, 1.3f}) parts.push_back({box(0.f, 5.3f, z, 0.36f, 0.32f, 0.24f), stone, 8});
    for (const float x : {-0.78f, 0.78f})
        for (const float z : {-0.78f, 0.78f}) parts.push_back({box(x, 5.7f, z, 0.11f, 0.75f, 0.11f), wood, 8});
    // Stufendach aus Zylindern: makeCone liefert hier umgedrehte Dreiecke (siehe csg-meshes.md).
    for (int step = 0; step < 4; ++step)
        parts.push_back({translated(makeCylinder(1.75f - 0.42f * step, 0.45f), {0.f, 6.65f + 0.45f * step, 0.f}), roof, 12});
    return parts;
}

// Legt die Modelle einmal je Lauf in die Registry; der Player lädt sie mit Detailstufen.
inline fuhgame::project::NativeSystem modelSystem() {
    using namespace fuhgame;
    return {{"tower-defense.models", entity::Phase::Fixed, -3, {entity::ComponentAccess::write<runtime::Model>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                bool found = false;
                registry.each<runtime::Model>([&](entity::Entity, runtime::Model&) { found = true; });
                if (found) return;
                // Zombie: 16 Bilder Schlurfgang, ein Zyklus je 1,1 m Weg.
                for (auto model : {runtime::Model{"zombie", zombie::walkFrames(16, .016f), 1.1f},
                                   runtime::Model{"tower", {merge(towerParts())}, 0.f}}) {
                    const auto entity = registry.create();
                    registry.emplace<runtime::Model>(entity, std::move(model));
                }
            }};
}

} // namespace towerdefense
