// Baukasten mit denselben Aufrufen wie fuhgl::render::sculpt, aber aus einfachen Körpern statt aus einem Voxelnetz:
// ein Kasten hat 12 Dreiecke, eine Stange 4 bis 9 Seiten. Für alles ohne Ausschnitte, Übergänge und Gelenke.
// Die Oberfläche kommt aus den Relieftexturen (materials.hpp).
#pragma once

#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <algorithm>
#include <cmath>

namespace towerdefense {

namespace kit {
using fuhgl::math::Vec3;
struct Shape { enum Kind { Box, Rod, Ball } kind; Vec3 a, b; float r0 = 0.f, r1 = 0.f; };
/// Mitte und volle Kantenlängen; die Rundung macht die Normal Map.
inline Shape box(Vec3 middle, Vec3 size, float = 0.f) { return {Shape::Box, middle, size * .5f}; }
inline Shape capsule(Vec3 a, Vec3 b, float r0, float r1) { return {Shape::Rod, a, b, r0, r1}; }
inline Shape ball(Vec3 middle, Vec3 radius) { return {Shape::Ball, middle, radius}; }
inline Shape ball(Vec3 middle, float radius) { return ball(middle, {radius, radius, radius}); }
struct Built { fuhgl::render::MeshData mesh; };
} // namespace kit

class Kit {
public:
    void add(const kit::Shape& s, const fuhgl::math::Vec3& colour, int = 0, float = 0.f) {
        using fuhgl::math::Vec3;
        const auto sides = [](float r) { return r < .045f ? 4 : r < .1f ? 6 : r < .2f ? 7 : r < .6f ? 12 : 18; };
        if (s.kind == kit::Shape::Box) to_.box(s.a, s.b, colour);
        else if (s.kind == kit::Shape::Rod) {
            const float r0 = std::max(.004f, s.r0), r1 = std::max(.004f, s.r1);
            const Vec3 way = fuhgl::math::normalize(s.b - s.a);
            const int n = sides(std::max(r0, r1));
            // Die Enden einer Kapsel sind rund: je ein kurzer Kegelstumpf mit Deckel.
            if (std::max(r0, r1) >= .16f) {
                to_.cylinder(s.a, s.b, r0, r1, n, colour, false);
                to_.cylinder(s.a - way * (r0 * .7f), s.a, r0 * .5f, r0, n, colour, true);
                to_.cylinder(s.b, s.b + way * (r1 * .7f), r1, r1 * .5f, n, colour, true);
            } else to_.cylinder(s.a - way * (r0 * .6f), s.b + way * (r1 * .6f), r0, r1, n, colour, true);
        } else {
            const float most = std::max({s.b.x, s.b.y, s.b.z});
            const int around = most < .06f ? 5 : most < .2f ? 7 : most < .7f ? 9 : 14, rings = most < .06f ? 2 : most < .2f ? 3 : most < .7f ? 4 : 7;
            for (int i = 0; i < rings; ++i)
                for (int k = 0; k < around; ++k) {
                    const auto at = [&](int ring, int side) {
                        const float up = 3.1415927f * float(ring) / float(rings), turn = 6.2831853f * float(side) / float(around);
                        return Vec3{std::sin(up) * std::cos(turn), std::cos(up), std::sin(up) * std::sin(turn)};
                    };
                    const unsigned first = unsigned(to_.data.vertexCount());
                    for (const auto& [ring, side] : {std::pair{i, k}, {i, k + 1}, {i + 1, k + 1}, {i + 1, k}}) {
                        const Vec3 d = at(ring, side); // ohne UV bliebe die Normal Map ohne Richtung und die Fläche schwarz
                        to_.vertex(s.a + Vec3{d.x * s.b.x, d.y * s.b.y, d.z * s.b.z}, fuhgl::math::normalize(Vec3{d.x / s.b.x, d.y / s.b.y, d.z / s.b.z}), colour,
                                   -6.2831853f * most * float(side) / float(around), 3.1415927f * s.b.y * float(ring) / float(rings));
                    }
                    if (i > 0) to_.data.indices.insert(to_.data.indices.end(), {first, first + 1, first + 2});
                    if (i + 1 < rings) to_.data.indices.insert(to_.data.indices.end(), {first, first + 2, first + 3});
                }
        }
    }
    /// Die Voxelgröße der Bildhauerei ist hier ohne Bedeutung.
    kit::Built build(float = 0.f) const { return {to_.data}; }

private:
    fuhglgraphics::procedural::MeshBuilder to_;
};

inline kit::Built lighten(kit::Built built, float = 0.f) { return built; }

} // namespace towerdefense
