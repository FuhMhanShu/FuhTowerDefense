// Kisten (öffnen sich beim Plündern) und Basis (Fahne weht) aus fuhgl::render::sculpt.
#pragma once

#include <fuhgl/render/sculpt.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace towerdefense::props {

using fuhgl::math::Vec3;
namespace sc = fuhgl::render::sculpt;

constexpr int chestSteps = 6, flagSteps = 12;

const Vec3 oak{.36f, .21f, .09f}, iron{.24f, .25f, .28f}, brass{.75f, .58f, .18f}, gold{1.f, .78f, .15f},
    dark{.07f, .04f, .02f}, stone{.46f, .44f, .41f}, moss{.24f, .30f, .16f}, red{.62f, .07f, .06f},
    pole{.24f, .14f, .07f};

inline sc::Sculpt chestBody() {
    sc::Sculpt m;
    m.add(sc::box({0, .35f, 0}, {1.3f, .7f, .85f}, .05f), oak);
    m.cut(sc::box({0, .55f, 0}, {1.14f, .6f, .69f}, .02f), dark);
    for (const float x : {-.5f, 0.f, .5f}) m.add(sc::box({x, .34f, 0}, {.1f, .68f, .89f}, .02f), iron);
    m.add(sc::box({0, .55f, -.45f}, {.2f, .24f, .06f}, .03f), brass);
    for (const float x : {-.36f, -.12f, .14f, .38f})
        for (const float z : {-.18f, .12f}) m.add(sc::ball({x, .48f + .05f * std::sin(9 * x + 7 * z), z}, {.17f, .11f, .17f}), gold);
    return m;
}

inline sc::Sculpt chestLid() {
    sc::Sculpt m;
    m.add(sc::capsule({-.55f, .7f, 0}, {.55f, .7f, 0}, .42f, .42f), oak);
    for (const float x : {-.5f, 0.f, .5f}) m.add(sc::ball({x, .7f, 0}, {.07f, .455f, .455f}), iron);
    m.cut(sc::box({0, .2f, 0}, {2.4f, 1.f, 1.4f}, .01f), oak);
    for (const float x : {-1.15f, 1.15f}) m.cut(sc::box({x, .9f, 0}, {1.f, 1.f, 1.4f}, .01f), iron);
    return m;
}

// Bild 0 ist zu, das letzte offen. Vorderseite nach -Z.
inline std::vector<fuhgl::render::MeshData> chestFrames(int count = chestSteps) {
    const auto body = chestBody().build(.035f);
    const auto lid = chestLid().build(.035f);
    const std::vector<sc::Bone> hinge{{-1, {0, .7f, .42f}}};
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        const float open = count > 1 ? float(k) / (count - 1) : 0.f;
        auto frame = body.mesh;
        sc::append(frame, sc::pose(lid, hinge, {{fuhgl::math::fromAxisAngle(1.9f * open, {1, 0, 0}), {}}}));
        frames.push_back(std::move(frame));
    }
    return frames;
}

inline sc::Sculpt keep() {
    sc::Sculpt m;
    m.add(sc::box({0, .3f, 0}, {4.6f, .6f, 4.6f}, .15f), stone);
    m.add(sc::box({0, 1.7f, 0}, {3.2f, 2.6f, 3.2f}, .12f), stone);
    for (const float x : {-1.6f, 1.6f})
        for (const float z : {-1.6f, 1.6f}) {
            m.add(sc::capsule({x, .4f, z}, {x, 3.5f, z}, .55f, .48f), stone);
            m.add(sc::capsule({x, 3.7f, z}, {x, 4.7f, z}, .66f, .05f), red, 0, .02f);
        }
    for (const float a : {-.9f, 0.f, .9f}) {
        m.add(sc::box({a, 3.15f, -1.45f}, {.5f, .45f, .3f}, .05f), stone);
        m.add(sc::box({a, 3.15f, 1.45f}, {.5f, .45f, .3f}, .05f), stone);
    }
    m.cut(sc::box({0, 1.05f, -1.6f}, {1.f, 1.5f, .5f}, .2f), dark);
    m.add(sc::box({0, 1.f, -1.38f}, {.9f, 1.4f, .1f}, .03f), oak);
    m.add(sc::capsule({0, 2.9f, 0}, {0, 7.2f, 0}, .09f, .07f), pole);
    m.add(sc::ball({0, 7.3f, 0}, .16f), brass);
    return m;
}

// Die Fahne weht in einer Schleife.
inline std::vector<fuhgl::render::MeshData> baseFrames(int count = flagSteps) {
    const auto model = keep().build(.09f, [](const Vec3& p, const Vec3& c) {
        if (c.x != stone.x) return c;
        const float n = std::sin(5.3f * p.x + 2.1f * p.y) * std::sin(4.7f * p.z - 3.9f * p.y);
        return p.y < 1.f && n > .25f ? moss : c * (std::fmod(std::abs(p.y), .5f) < .09f ? .7f : 1.f);
    });
    sc::Sculpt cloth;
    for (int i = 0; i < 10; ++i)
        cloth.add(sc::box({.14f + i * .19f, 6.55f, 0}, {.24f, 1.05f - i * .04f, .1f}, .03f), i == 4 || i == 5 ? gold : red);
    const auto flag = cloth.build(.035f);
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        auto wave = flag.mesh;
        const float phase = 6.2831853f * float(k) / count;
        for (std::size_t v = 0; v < wave.vertexCount(); ++v) {
            float* f = &wave.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex];
            f[2] += .28f * std::min(f[0], 1.f) * std::sin(f[0] * 3.2f - phase);
        }
        auto frame = model.mesh;
        sc::append(frame, wave);
        frames.push_back(std::move(frame));
    }
    return frames;
}

} // namespace towerdefense::props
