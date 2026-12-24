// Kisten (öffnen sich beim Plündern) und Basis (Fahne weht) aus fuhgl::render::sculpt.
#pragma once

#include "lighten.hpp"

#include <fuhgame/project/model_mesh.hpp>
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
    pole{.24f, .14f, .07f}, masonry{.84f, .80f, .74f};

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
    const auto body = lighten(chestBody().build(.035f));
    const auto lid = lighten(chestLid().build(.035f));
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
    m.add(sc::box({0, .3f, 0}, {4.6f, .6f, 4.6f}, .15f), masonry);
    m.add(sc::box({0, 1.7f, 0}, {3.2f, 2.6f, 3.2f}, .12f), masonry);
    for (const float x : {-1.6f, 1.6f})
        for (const float z : {-1.6f, 1.6f}) {
            m.add(sc::capsule({x, .4f, z}, {x, 3.5f, z}, .55f, .48f), masonry);
            m.add(sc::capsule({x, 3.7f, z}, {x, 4.7f, z}, .66f, .05f), red, 0, .02f);
        }
    for (const float a : {-.9f, 0.f, .9f}) {
        m.add(sc::box({a, 3.15f, -1.45f}, {.5f, .45f, .3f}, .05f), masonry);
        m.add(sc::box({a, 3.15f, 1.45f}, {.5f, .45f, .3f}, .05f), masonry);
    }
    m.cut(sc::box({0, 1.05f, -1.6f}, {1.f, 1.5f, .5f}, .2f), dark);
    m.add(sc::box({0, 1.f, -1.38f}, {.9f, 1.4f, .1f}, .03f), oak);
    m.add(sc::capsule({0, 2.9f, 0}, {0, 7.2f, 0}, .09f, .07f), pole);
    m.add(sc::ball({0, 7.3f, 0}, .16f), brass);
    return m;
}

// Burg ohne Fahne, Mauerwerk getrennt für die Relieftextur.
inline Masonry baseParts() {
    return splitMasonry(lighten(keep().build(.09f, [](const Vec3& p, const Vec3& c) {
        if (c.x != masonry.x) return c;
        const float n = std::sin(5.3f * p.x + 2.1f * p.y) * std::sin(4.7f * p.z - 3.9f * p.y);
        return p.y < 1.f && n > .25f ? moss : c;
    })).mesh, masonry);
}

// Die Fahne weht in einer Schleife.
inline std::vector<fuhgl::render::MeshData> baseFrames(const fuhgl::render::MeshData& rest, int count = flagSteps) {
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
        auto frame = rest;
        sc::append(frame, wave);
        frames.push_back(std::move(frame));
    }
    return frames;
}

constexpr int lanternSteps = 6;

// Wegpunkt: Laterne neben dem Weg (1,6 m versetzt), die Flamme flackert.
inline std::vector<fuhgl::render::MeshData> lanternFrames(int count = lanternSteps) {
    sc::Sculpt m;
    m.add(sc::ball({1.6f, .08f, 0}, {.3f, .14f, .3f}), stone);
    m.add(sc::capsule({1.6f, 0, 0}, {1.6f, 2.1f, 0}, .09f, .07f), pole);
    m.add(sc::capsule({1.6f, 2.05f, 0}, {1.15f, 2.15f, 0}, .05f, .05f), pole, 0, .03f);
    for (const float x : {1.f, 1.3f})
        for (const float z : {-.15f, .15f}) m.add(sc::capsule({x, 1.55f, z}, {x, 2.f, z}, .03f, .03f), iron);
    m.add(sc::box({1.15f, 1.52f, 0}, {.42f, .08f, .42f}, .02f), iron);
    m.add(sc::capsule({1.15f, 2.02f, 0}, {1.15f, 2.2f, 0}, .28f, .03f), iron);
    const auto post = lighten(m.build(.035f));
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        const float ph = 6.2831853f * float(k) / count;
        sc::Sculpt fire;
        fire.add(sc::capsule({1.15f, 1.64f, 0}, {1.15f + .03f * std::sin(ph), 1.82f + .05f * std::sin(2 * ph), 0}, .09f, .02f), gold);
        auto frame = post.mesh;
        sc::append(frame, fire.build(.02f).mesh);
        frames.push_back(std::move(frame));
    }
    return frames;
}

// Fackel: Eisenkorb auf einem Holzpfahl, die Flamme steht frei.
inline std::vector<fuhgl::render::MeshData> torchFrames(int count = lanternSteps) {
    sc::Sculpt m;
    m.add(sc::capsule({0, -.4f, 0}, {.05f, 1.55f, 0}, .065f, .05f), pole);
    m.add(sc::capsule({.05f, 1.5f, 0}, {.05f, 1.66f, 0}, .07f, .13f), iron);
    for (int i = 0; i < 5; ++i) {
        const float a = 6.2831853f * float(i) / 5;
        m.add(sc::capsule({.05f + .1f * std::cos(a), 1.6f, .1f * std::sin(a)}, {.05f + .16f * std::cos(a), 1.84f, .16f * std::sin(a)}, .02f, .015f), iron);
    }
    const auto post = lighten(m.build(.03f));
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        const float ph = 6.2831853f * float(k) / count;
        sc::Sculpt fire;
        fire.add(sc::capsule({.05f, 1.72f, 0}, {.05f + .06f * std::sin(ph), 2.02f + .07f * std::sin(2 * ph), .04f * std::cos(ph)}, .12f, .025f), gold);
        auto frame = post.mesh;
        sc::append(frame, fire.build(.025f).mesh);
        frames.push_back(std::move(frame));
    }
    return frames;
}

// Warmes, kleines Licht: Es soll den Weg zeigen, nicht den Tag ersetzen.
inline fuhgame::project::ModelLamp flame(float x, float y, float intensity, float radius) { return {{x, y, 0.f}, {1.f, .56f, .30f}, intensity, radius}; }

// Bauplatz: gepflastertes Fundament mit Pflöcken und Seil.
inline fuhgl::render::MeshData buildSite() {
    sc::Sculpt m;
    m.add(sc::box({0, .03f, 0}, {4.7f, .14f, 4.7f}, .06f), stone);
    for (const float x : {-2.2f, 2.2f})
        for (const float z : {-2.2f, 2.2f}) m.add(sc::capsule({x, 0, z}, {x, .75f, z}, .1f, .07f), oak);
    for (const float s : {-2.2f, 2.2f}) {
        m.add(sc::capsule({s, .6f, -2.2f}, {s, .6f, 2.2f}, .03f, .03f), brass);
        m.add(sc::capsule({-2.2f, .6f, s}, {2.2f, .6f, s}, .03f, .03f), brass);
    }
    return lighten(m.build(.05f, [](const Vec3& p, const Vec3& c) {
        if (c.x != stone.x) return c;
        const bool joint = std::fmod(std::abs(p.x), .6f) < .07f || std::fmod(std::abs(p.z), .6f) < .07f;
        return joint ? c * .6f : c;
    })).mesh;
}

// Zombie-Spawn: schiefe Grabsteine und aufgewühlte Erde im Ring.
inline fuhgl::render::MeshData graves() {
    const Vec3 earth{.2f, .13f, .08f};
    sc::Sculpt m;
    for (int i = 0; i < 6; ++i) {
        const float a = 6.2831853f * float(i) / 6, x = 2.4f * std::cos(a), z = 2.4f * std::sin(a);
        const float lean = .12f * std::sin(2.7f * i), h = .75f + .12f * std::sin(1.9f * i);
        m.add(sc::ball({x, .02f, z - .5f}, {.42f, .16f, .7f}), earth);
        // Platte mit rundem Kopf, leicht schief, eingeritztes Kreuz auf beiden Seiten.
        m.add(sc::box({x, .35f, z}, {.7f, .7f, .2f}, .04f), stone);
        m.add(sc::ball({x + lean, h, z}, {.36f, .3f, .1f}), stone, 0, .12f);
        for (const float side : {-.11f, .11f}) {
            m.cut(sc::box({x, .55f, z + side}, {.09f, .46f, .07f}), dark);
            m.cut(sc::box({x, .65f, z + side}, {.3f, .09f, .07f}), dark);
        }
    }
    return lighten(m.build(.045f)).mesh;
}

} // namespace towerdefense::props
