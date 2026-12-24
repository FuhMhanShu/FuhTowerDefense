// Weniger Dreiecke für CSG-Modelle: reduceMesh in der Ruhepose, Gelenke und Gewichte bleiben erhalten.
#pragma once

#include <fuhgl/render/sculpt.hpp>
#include <fuhgl/render/simplify.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>

namespace towerdefense {

// Einmal vor dem Posieren, nicht je Bild: So haben alle Animationsbilder dieselben Dreiecke und
// nichts flimmert. reduceMesh behält nur vorhandene Eckpunkte, darüber finden wir ihre Gelenke wieder.
// Nicht für Flächen, die sich erst später wellen (Fahne): Flaches wird grob.
inline fuhgl::render::sculpt::Model lighten(const fuhgl::render::sculpt::Model& model, float tolerance = .0005f, bool exact = false) {
    using fuhgl::render::MeshData;
    using Vertex = std::array<float, MeshData::kFloatsPerVertex>;
    const auto vertex = [](const MeshData& mesh, std::size_t v) {
        Vertex out;
        std::copy_n(mesh.vertices.begin() + std::ptrdiff_t(v * out.size()), out.size(), out.begin());
        return out;
    };
    fuhgl::render::ReduceOptions options;
    options.tolerance = exact ? tolerance : std::max(tolerance, .002f) * 1.5f; // Maserung, Fugen und Dellen kommen aus Texturen, siehe materials.hpp
    fuhgl::render::sculpt::Model result;
    result.mesh = fuhgl::render::reduceMesh(model.mesh, options);
    std::map<Vertex, std::size_t> source;
    for (std::size_t v = 0; v < model.mesh.vertexCount(); ++v) source.emplace(vertex(model.mesh, v), v);
    for (std::size_t v = 0; v < result.mesh.vertexCount(); ++v) {
        const auto found = source.find(vertex(result.mesh, v));
        if (found == source.end()) return model; // lieber schwer als falsch bewegt
        for (std::size_t k = found->second * 4; k < found->second * 4 + 4; ++k) {
            result.joints.push_back(model.joints[k]);
            result.weights.push_back(model.weights[k]);
        }
    }
    return result;
}

// Ein Modell aus zwei Teilen: `surface` bekommt in der Engine eine Mauertextur mit Relief
// (Parallax Mapping), `rest` behält seine Eckpunktfarben.
struct Masonry {
    fuhgl::render::MeshData rest, surface;
};

// Trennt alle Dreiecke in der Farbe `stone` ab und gibt ihnen Texturkoordinaten in Metern.
// `radius` > 0: Mauer läuft rund um die y-Achse, sonst ebene Wände.
inline Masonry splitMasonry(const fuhgl::render::MeshData& mesh, const fuhgl::math::Vec3& stone, float radius = 0.f) {
    constexpr std::size_t stride = fuhgl::render::MeshData::kFloatsPerVertex;
    constexpr float turn = 6.2831853f;
    Masonry out;
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const float* corner[3];
        bool masonry = true;
        for (int k = 0; k < 3; ++k) {
            corner[k] = &mesh.vertices[mesh.indices[i + std::size_t(k)] * stride];
            masonry = masonry && std::abs(corner[k][6] - stone.x) + std::abs(corner[k][7] - stone.y) + std::abs(corner[k][8] - stone.z) < .02f;
        }
        const fuhgl::math::Vec3 a{corner[0][0], corner[0][1], corner[0][2]}, b{corner[1][0], corner[1][1], corner[1][2]},
            c{corner[2][0], corner[2][1], corner[2][2]};
        const auto n = fuhgl::math::cross(b - a, c - a);
        const bool flat = std::abs(n.y) > .75f * fuhgl::math::length(n);
        auto& part = masonry ? out.surface : out.rest;
        const float first = std::atan2(a.z, a.x);
        for (const float* v : corner) {
            part.indices.push_back(unsigned(part.vertexCount()));
            part.vertices.insert(part.vertices.end(), v, v + stride);
            if (!masonry) continue;
            float* uv = &part.vertices[part.vertices.size() - 2];
            float angle = std::atan2(v[2], v[0]);
            angle -= turn * std::round((angle - first) / turn); // keine Naht quer durch ein Dreieck
            uv[0] = flat ? v[0] : radius > 0.f ? angle * radius : std::abs(n.x) > std::abs(n.z) ? v[2] : v[0];
            uv[1] = flat ? v[2] : v[1];
        }
    }
    return out;
}

} // namespace towerdefense
