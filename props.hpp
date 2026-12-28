// Kisten (öffnen sich beim Plündern) und Basis (Fahne weht) aus fuhgl::render::sculpt.
#pragma once

#include "kit.hpp"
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

inline fuhgl::render::MeshData chestBody() {
    fuhglgraphics::procedural::MeshBuilder m;
    m.box({0, .04f, 0}, {.65f, .04f, .425f}, oak);
    for (const float s : {-1.f, 1.f}) {
        m.box({s * .61f, .35f, 0}, {.04f, .35f, .425f}, oak);
        m.box({0, .35f, s * .385f}, {.65f, .35f, .04f}, oak);
        for (const float x : {-.5f, 0.f, .5f}) m.box({x, .34f, s * .425f}, {.05f, .34f, .02f}, iron);
    }
    m.box({0, .3f, 0}, {.57f, .12f, .345f}, dark);
    m.box({0, .55f, -.45f}, {.1f, .12f, .03f}, brass);
    Kit coins;
    for (const float x : {-.36f, -.12f, .14f, .38f})
        for (const float z : {-.18f, .12f}) coins.add(kit::ball({x, .44f + .05f * std::sin(9 * x + 7 * z), z}, {.19f, .13f, .19f}), gold);
    m.append(coins.build().mesh);
    return m.data;
}

/// Halbe Tonne auf Höhe 0,7; das Scharnier sitzt hinten.
inline fuhgl::render::MeshData chestLid() {
    fuhglgraphics::procedural::MeshBuilder m;
    static constexpr int steps = 7;
    const auto rim = [](int i, float r, float x) { const float a = 3.1415927f * float(i) / steps; return Vec3{x, .7f + r * std::sin(a), -r * std::cos(a)}; };
    const auto arch = [&](float x0, float x1, float r, const Vec3& colour) {
        for (int i = 0; i < steps; ++i) {
            m.quadOut(rim(i, r, x0), rim(i, r, x1), rim(i + 1, r, x1), rim(i + 1, r, x0), colour, {0, .7f, 0});
            for (const float x : {x0, x1}) m.quadOut(rim(i, r, x), rim(i + 1, r, x), {x, .7f, 0}, {x, .7f, 0}, colour, {.5f * (x0 + x1), .8f, 0});
        }
        m.quadOut({x0, .7f, -r}, {x1, .7f, -r}, {x1, .7f, r}, {x0, .7f, r}, colour * .4f, {0, 5.f, 0});
    };
    arch(-.65f, .65f, .43f, oak);
    for (const float x : {-.5f, 0.f, .5f}) arch(x - .05f, x + .05f, .455f, iron);
    return m.data;
}

// Bild 0 ist zu, das letzte offen. Vorderseite nach -Z.
inline std::vector<fuhgl::render::MeshData> chestFrames(int count = chestSteps) {
    const auto body = chestBody(), lid = chestLid();
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        const float a = 1.9f * (count > 1 ? float(k) / float(count - 1) : 0.f), c = std::cos(a), sn = std::sin(a);
        auto frame = body, top = lid;
        for (std::size_t v = 0; v + 10 < top.vertices.size(); v += 11) { // um das Scharnier hinten oben
            float* p = &top.vertices[v];
            const float y = p[1] - .7f, z = p[2] - .42f, ny = p[4], nz = p[5];
            p[1] = .7f + c * y - sn * z; p[2] = .42f + sn * y + c * z;
            p[4] = c * ny - sn * nz; p[5] = sn * ny + c * nz;
        }
        sc::append(frame, top);
        frames.push_back(std::move(frame));
    }
    return frames;
}


// Burg ohne Fahne, Mauerwerk getrennt für die Relieftextur.
/// Burg ohne Fahne, Mauerwerk getrennt für die Relieftextur (Koordinaten in Metern).
inline Masonry baseParts() {
    fuhglgraphics::procedural::MeshBuilder wall, rest;
    wall.box({0, .3f, 0}, {2.3f, .32f, 2.3f}, masonry);
    wall.box({0, 1.7f, 0}, {1.6f, 1.3f, 1.6f}, masonry);
    for (const float x : {-1.6f, 1.6f})
        for (const float z : {-1.6f, 1.6f}) {
            wall.cylinder({x, .3f, z}, {x, 3.55f, z}, .56f, .48f, 14, masonry);
            wall.cylinder({x, 3.45f, z}, {x, 3.75f, z}, .5f, .6f, 14, masonry);
            rest.cylinder({x, 3.72f, z}, {x, 4.85f, z}, .72f, .02f, 14, red);
            rest.cylinder({x, 4.8f, z}, {x, 5.05f, z}, .03f, .02f, 4, brass);
        }
    for (const float s : {-1.f, 1.f})
        for (const float a : {-.75f, 0.f, .75f}) { // Zinnen rundum
            wall.box({a, 3.2f, s * 1.48f}, {.22f, .24f, .13f}, masonry);
            wall.box({s * 1.48f, 3.2f, a}, {.13f, .24f, .22f}, masonry);
        }
    for (const float s : {-1.f, 1.f}) { // Torbogen
        wall.box({s * .58f, 1.2f, -1.66f}, {.12f, .85f, .12f}, masonry);
        rest.box({s * 1.62f, 2.f, 0}, {.02f, .3f, .1f}, dark);
    }
    wall.box({0, 2.02f, -1.66f}, {.7f, .14f, .14f}, masonry);
    rest.box({0, 1.2f, -1.62f}, {.47f, .72f, .04f}, oak);
    for (const float y : {.85f, 1.55f}) rest.box({0, y, -1.665f}, {.45f, .05f, .015f}, iron);
    rest.cylinder({0, 2.9f, 0}, {0, 7.2f, 0}, .09f, .07f, 7, pole);
    rest.box({0, 7.28f, 0}, {.11f, .11f, .11f}, brass);
    return {std::move(rest.data), std::move(wall.data)};
}

// Die Fahne weht in einer Schleife.
inline std::vector<fuhgl::render::MeshData> baseFrames(const fuhgl::render::MeshData& rest, int count = flagSteps) {
    fuhglgraphics::procedural::MeshBuilder flag; // zwei Lagen, zehn Streifen
    for (int i = 0; i < 10; ++i)
        for (const float z : {-.02f, .02f}) {
            const float x0 = .05f + .19f * float(i), x1 = x0 + .19f, h0 = .52f - .02f * float(i), h1 = h0 - .02f;
            flag.quadOut({x0, 6.55f - h0, z}, {x1, 6.55f - h1, z}, {x1, 6.55f + h1, z}, {x0, 6.55f + h0, z}, i == 4 || i == 5 ? gold : red, {.5f * (x0 + x1), 6.55f, 0});
        }
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        auto wave = flag.data;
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
    Kit m;
    m.add(kit::ball({1.6f, .08f, 0}, {.3f, .14f, .3f}), stone);
    m.add(kit::capsule({1.6f, 0, 0}, {1.6f, 2.1f, 0}, .09f, .07f), pole);
    m.add(kit::capsule({1.6f, 2.05f, 0}, {1.15f, 2.15f, 0}, .05f, .05f), pole, 0, .03f);
    for (const float x : {1.f, 1.3f})
        for (const float z : {-.15f, .15f}) m.add(kit::capsule({x, 1.55f, z}, {x, 2.f, z}, .03f, .03f), iron);
    m.add(kit::box({1.15f, 1.52f, 0}, {.42f, .08f, .42f}, .02f), iron);
    m.add(kit::capsule({1.15f, 2.02f, 0}, {1.15f, 2.2f, 0}, .28f, .03f), iron);
    const auto post = lighten(m.build(.035f));
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        const float ph = 6.2831853f * float(k) / count;
        Kit fire;
        fire.add(kit::capsule({1.15f, 1.64f, 0}, {1.15f + .03f * std::sin(ph), 1.82f + .05f * std::sin(2 * ph), 0}, .09f, .02f), gold);
        auto frame = post.mesh;
        sc::append(frame, fire.build(.04f).mesh);
        frames.push_back(std::move(frame));
    }
    return frames;
}

// Fackel: Eisenkorb auf einem Holzpfahl, die Flamme steht frei.
inline std::vector<fuhgl::render::MeshData> torchFrames(int count = lanternSteps) {
    Kit m;
    m.add(kit::capsule({0, -.4f, 0}, {.05f, 1.55f, 0}, .065f, .05f), pole);
    m.add(kit::capsule({.05f, 1.5f, 0}, {.05f, 1.66f, 0}, .07f, .13f), iron);
    for (int i = 0; i < 5; ++i) {
        const float a = 6.2831853f * float(i) / 5;
        m.add(kit::capsule({.05f + .1f * std::cos(a), 1.6f, .1f * std::sin(a)}, {.05f + .16f * std::cos(a), 1.84f, .16f * std::sin(a)}, .02f, .015f), iron);
    }
    const auto post = lighten(m.build(.03f));
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        const float ph = 6.2831853f * float(k) / count;
        Kit fire;
        fire.add(kit::capsule({.05f, 1.72f, 0}, {.05f + .06f * std::sin(ph), 2.02f + .07f * std::sin(2 * ph), .04f * std::cos(ph)}, .12f, .025f), gold);
        auto frame = post.mesh;
        sc::append(frame, fire.build(.045f).mesh);
        frames.push_back(std::move(frame));
    }
    return frames;
}

// Warmes, kleines Licht: Es soll den Weg zeigen, nicht den Tag ersetzen.
inline fuhgame::project::ModelLamp flame(float x, float y, float intensity, float radius) { return {{x, y, 0.f}, {1.f, .56f, .30f}, intensity, radius}; }

// Bauplatz: gepflastertes Fundament mit Pflöcken und Seil.
inline fuhgl::render::MeshData buildSite() {
    Kit m;
    m.add(kit::box({0, .03f, 0}, {4.7f, .14f, 4.7f}), stone);
    for (const float x : {-2.2f, 2.2f})
        for (const float z : {-2.2f, 2.2f}) m.add(kit::capsule({x, 0, z}, {x, .75f, z}, .1f, .07f), oak);
    for (const float s : {-2.2f, 2.2f}) {
        m.add(kit::capsule({s, .6f, -2.2f}, {s, .6f, 2.2f}, .03f, .03f), brass);
        m.add(kit::capsule({-2.2f, .6f, s}, {2.2f, .6f, s}, .03f, .03f), brass);
    }
    return m.build().mesh;
}

// Fundament für frei gesetzte Türme: reicht am Hang bis in den Boden.
inline fuhgl::render::MeshData towerFooting() {
    Kit m;
    m.add(kit::box({0, -.75f, 0}, {3.7f, 1.7f, 3.7f}), stone);
    return m.build().mesh;
}

// Zombie-Spawn: schiefe Grabsteine und aufgewühlte Erde im Ring.
inline fuhgl::render::MeshData graves() {
    const Vec3 earth{.2f, .13f, .08f};
    Kit m;
    for (int i = 0; i < 6; ++i) {
        const float a = 6.2831853f * float(i) / 6, x = 2.4f * std::cos(a), z = 2.4f * std::sin(a);
        const float h = .75f + .12f * std::sin(1.9f * i);
        m.add(kit::ball({x, .02f, z - .5f}, {.42f, .16f, .7f}), earth);
        m.add(kit::box({x, .3f, z}, {.72f, h, .18f}), stone); // Platte mit rundem Kopf und aufgelegtem Kreuz
        m.add(kit::ball({x, h * .5f + .3f, z}, {.36f, .3f, .09f}), stone);
        for (const float side : {-.1f, .1f}) {
            m.add(kit::box({x, .55f, z + side}, {.09f, .46f, .02f}), dark);
            m.add(kit::box({x, .65f, z + side}, {.3f, .09f, .02f}), dark);
        }
    }
    return m.build().mesh;
}

// Fundorte des Helden (lairs.hpp): aufgebrochenes Grab und Höhle. Solange Beute da ist, liegt sie golden davor.
const Vec3 lairEarth{.25f, .17f, .10f}, lairRock{.46f, .44f, .41f}, lairGold{.88f, .68f, .20f}, lairGlow{.50f, 1.f, .20f}, lairBlack{.02f, .02f, .025f};
inline void treasure(Kit& m, float x, float z) {
    m.add(kit::box({x, .28f, z}, {.9f, .56f, .6f}), {.36f, .21f, .09f});
    m.add(kit::ball({x, .56f, z}, {.42f, .2f, .27f}), lairGold);
    for (const float s : {-.36f, .36f}) m.add(kit::box({x + s, .29f, z}, {.08f, .6f, .64f}), {.24f, .25f, .28f});
}
inline fuhgl::render::MeshData lairGrave(bool looted) {
    Kit m;
    m.add(kit::box({0, .05f, 0}, {1.3f, .1f, 2.4f}), lairBlack); // die offene Grube
    for (const float s : {-1.f, 1.f}) {
        m.add(kit::capsule({s * .95f, .08f, -1.2f}, {s * 1.05f, .1f, 1.2f}, .38f, .32f), lairEarth);
        m.add(kit::capsule({s * .7f, .06f, s * 1.45f}, {s * -.6f, .1f, s * 1.5f}, .3f, .26f), lairEarth);
    }
    m.add(kit::box({-1.5f, .16f, .5f}, {.9f, .14f, 2.1f}), stone); // weggeschobene Platte
    m.add(kit::box({0, .85f, 1.75f}, {1.0f, 1.5f, .24f}), stone);
    m.add(kit::ball({0, 1.6f, 1.75f}, {.5f, .4f, .12f}), stone);
    for (const float s : {-.14f, .14f}) {
        m.add(kit::box({0, 1.15f, 1.75f + s}, {.12f, .8f, .03f}), dark);
        m.add(kit::box({0, 1.3f, 1.75f + s}, {.48f, .12f, .03f}), dark);
    }
    for (const float x : {-2.6f, 2.5f}) { // zwei schiefe Kreuze
        m.add(kit::capsule({x, 0, 1.2f}, {x + .12f, 1.3f, 1.25f}, .06f, .06f), {.36f, .21f, .09f});
        m.add(kit::capsule({x - .3f, .92f, 1.22f}, {x + .45f, .86f, 1.24f}, .05f, .05f), {.36f, .21f, .09f});
    }
    if (looted) return m.build().mesh;
    for (int i = 0; i < 5; ++i) m.add(kit::ball({-.4f + .2f * float(i), .13f, -.8f + .4f * float((i * 2) % 5)}, .09f), lairGlow);
    treasure(m, 1.9f, -1.2f);
    return m.build().mesh;
}
inline fuhgl::render::MeshData lairTreasure(bool looted) {
    Kit m;
    for (int i = 0; i < 6; ++i) { // Knochen vor dem Eingang
        const float x = std::sin(2.4f * float(i)) * 1.9f, z = std::cos(2.4f * float(i)) * 1.3f;
        m.add(kit::capsule({x, .05f, z}, {x + .35f, .06f, z + .18f}, .045f, .045f), {.96f, .91f, .78f});
    }
    if (!looted) treasure(m, 2.4f, .3f);
    return m.build().mesh;
}
inline fuhgl::render::MeshData lairCave(bool looted) {
    Kit m;
    const float lumps[][6] = {{-2.1f, .9f, .6f, 1.5f, 1.7f, 1.5f}, {2.2f, .8f, .5f, 1.5f, 1.6f, 1.4f}, {0, 2.6f, 1.0f, 2.1f, 1.1f, 1.6f}, {-1.4f, 1.7f, 2.0f, 2.0f, 1.9f, 1.7f},
                              {1.5f, 1.6f, 2.2f, 2.0f, 1.8f, 1.7f}, {0, 1.4f, 3.2f, 2.6f, 1.8f, 1.6f}, {-3.3f, .3f, -.3f, .8f, .7f, .8f}, {3.4f, .3f, -.5f, .7f, .6f, .7f}};
    for (const auto& l : lumps) m.add(kit::ball({l[0], l[1], l[2] - 1.2f}, {l[3], l[4], l[5]}), lairRock);
    m.add(kit::ball({0, .75f, -.95f}, {1.05f, 1.25f, .75f}), lairBlack); // der Eingang
    for (const float x : {-.75f, -.3f, .25f, .7f}) m.add(kit::capsule({x, 1.95f, -1.55f}, {x * .95f, 1.45f - .2f * std::fabs(x), -1.6f}, .12f, .015f), lairRock);
    if (looted) return m.build().mesh;
    for (const float x : {-.35f, .35f}) m.add(kit::ball({x, 1.05f, -1.72f}, .08f), lairGlow); // Augen im Dunkeln
    return m.build().mesh;
}

// Gruft unter Adorf (crypt.hpp): Eingang, Sarkophage und der Altar des Gruftherrn. Vorne ist -z.
inline fuhgl::render::MeshData cryptDoor() {
    Kit m;
    for (const float s : {-1.f, 1.f}) {
        m.add(kit::box({s * 1.55f, 1.35f, 1.2f}, {.7f, 2.7f, 3.2f}), stone);
        m.add(kit::box({s * 1.55f, 2.8f, 1.2f}, {.86f, .22f, 3.4f}), stone);
        m.add(kit::ball({s * 1.55f, 3.15f, -.1f}, {.26f, .3f, .26f}), stone);
    }
    m.add(kit::box({0, 2.95f, 1.2f}, {2.5f, .5f, 3.2f}), stone); // Sturz und Dach
    m.add(kit::box({0, 3.35f, 1.4f}, {1.7f, .34f, 2.6f}), stone);
    m.add(kit::box({0, 1.3f, 2.6f}, {2.5f, 2.6f, .3f}), lairBlack);
    for (int i = 0; i < 4; ++i) m.add(kit::box({0, .17f - .05f * float(i), -.4f + .75f * float(i)}, {2.4f, .06f, .7f}), i % 2 ? dark : stone); // hinab ins Dunkle
    m.add(kit::box({0, 3.05f, -.43f}, {.14f, .5f, .06f}), dark);
    m.add(kit::box({0, 3.12f, -.43f}, {.38f, .13f, .06f}), dark);
    for (const float s : {-.4f, .4f}) m.add(kit::ball({s, 1.25f, 2.42f}, .07f), lairGlow);
    return m.build().mesh;
}
/// Was am Eingang der Gruft leuchtet: das Tor von innen, Runen an den Pfeilern, Flammen in den Schalen darauf.
inline fuhgl::render::MeshData cryptLight() {
    Kit m;
    const Vec3 bright{.72f, 1.f, .45f}, green{.35f, .95f, .22f};
    for (int i = 0; i < 4; ++i) m.add(kit::box({0, 1.25f, 2.3f - .32f * float(i)}, {2.36f - .34f * float(i), 2.4f - .5f * float(i), .04f}), i > 1 ? bright : green);
    for (int i = 1; i < 4; ++i) m.add(kit::box({0, .215f - .05f * float(i), -.76f + .75f * float(i)}, {2.3f, .03f, .06f}), green); // Kanten der Stufen
    for (const float s : {-1.f, 1.f}) {
        m.add(kit::ball({s * 1.55f, 3.36f, -.1f}, {.24f, .3f, .24f}), green);
        m.add(kit::ball({s * 1.55f, 3.62f, -.1f}, {.13f, .34f, .13f}), bright);
        for (int rune = 0; rune < 3; ++rune) {
            const float y = .75f + .62f * float(rune), x = s * 1.55f;
            m.add(kit::box({x, y, -.42f}, {.05f, .36f, .03f}), green);
            m.add(kit::box({x + .08f * (rune % 2 ? 1.f : -1.f), y + .08f, -.42f}, {.18f, .05f, .03f}), green);
            if (rune != 1) m.add(kit::box({x, y - .12f, -.42f}, {.2f, .05f, .03f}), green);
        }
    }
    return m.build().mesh;
}
/// Kantiger Fels: eine Kugel aus wenigen Flächen, jede Ecke springt anders weit vor, unten steht sie auf.
inline void crag(fuhgl::render::MeshData& to, Vec3 middle, Vec3 radius, std::uint32_t seed, const Vec3& colour) {
    constexpr int around = 9, rings = 6;
    const auto corner = [&](int ring, int side) {
        const bool pole = ring == 0 || ring == rings;
        std::uint32_t h = seed * 2654435761u + std::uint32_t(ring) * 374761393u + std::uint32_t(pole ? 0 : side % around) * 668265263u;
        h = (h ^ (h >> 13)) * 1274126177u;
        h ^= h >> 16;
        const float up = 3.1415927f * float(ring) / rings, turn = 6.2831853f * (float(side % around) + .35f * float(ring % 2) + .4f * float((h >> 8) & 255u) / 255.f) / around, out = .74f + .42f * float(h & 255u) / 255.f;
        return Vec3{middle.x + radius.x * out * std::sin(up) * std::cos(turn), std::max(-.3f, middle.y + radius.y * out * std::cos(up)), middle.z + radius.z * out * std::sin(up) * std::sin(turn)};
    };
    for (int i = 0; i < rings; ++i)
        for (int k = 0; k < around; ++k)
            for (int half = 0; half < 2; ++half) {
                const Vec3 a = corner(i, k), b = half ? corner(i + 1, k + 1) : corner(i, k + 1), c = half ? corner(i + 1, k) : corner(i + 1, k + 1);
                const Vec3 across = fuhgl::math::cross(b - a, c - a);
                if (fuhgl::math::length(across) < 1e-4f) continue;
                Vec3 n = fuhgl::math::normalize(across);
                const bool turned = n.x * (a.x - middle.x) + n.y * (a.y - middle.y) + n.z * (a.z - middle.z) < 0.f;
                if (turned) n = n * -1.f;
                const auto first = std::uint32_t(to.vertexCount());
                const Vec3 shade = colour * (.86f + .28f * float((i * 7 + k * 5 + half * 3) % 5) / 4.f);
                for (const Vec3& p : {a, turned ? c : b, turned ? b : c}) // Textur von der Seite, die am meisten zeigt
                    to.vertices.insert(to.vertices.end(), {p.x, p.y, p.z, n.x, n.y, n.z, shade.x, shade.y, shade.z, std::fabs(n.x) > .6f ? p.z : p.x, std::fabs(n.y) > .7f ? p.z : p.y});
                to.indices.insert(to.indices.end(), {first, first + 1, first + 2});
            }
}
/// Eingang zur Drachenhöhle unter Syrau: Felsmaul mit Stufen, Krallenspuren und Zähnen aus Tropfstein. Vorne ist -z.
inline fuhgl::render::MeshData caveDoor() {
    Kit m;
    const float lumps[][6] = {{-2.3f, 1.0f, .9f, 1.35f, 1.7f, 1.7f}, {2.4f, 1.1f, 1.0f, 1.45f, 1.9f, 1.7f}, {0, 3.0f, 1.5f, 2.3f, 1.0f, 1.6f}, {-1.5f, 2.6f, 1.2f, 1.2f, 1.2f, 1.4f}, {1.6f, 2.7f, 1.3f, 1.3f, 1.2f, 1.4f},
                              {0, 1.6f, 3.6f, 2.6f, 2.1f, 1.5f}, {-3.3f, .4f, .2f, .9f, .7f, .9f}, {3.4f, .4f, .0f, .8f, .7f, .8f}, {.5f, 3.9f, 1.8f, 1.1f, .6f, .9f}};
    fuhgl::render::MeshData rock;
    for (std::size_t i = 0; i < std::size(lumps); ++i) crag(rock, {lumps[i][0], lumps[i][1], lumps[i][2]}, {lumps[i][3] * 1.12f, lumps[i][4] * 1.12f, lumps[i][5] * 1.12f}, std::uint32_t(i + 3), lairRock);
    m.add(kit::ball({0, 1.05f, 1.35f}, {1.35f, 1.45f, 1.1f}), lairBlack);
    for (int i = 0; i < 7; ++i) {
        const float x = -1.05f + .35f * float(i);
        m.add(kit::capsule({x, 2.5f - .25f * std::fabs(x), .30f}, {x * .96f, 1.75f - .3f * float(i % 2), .22f}, .15f, .015f), lairRock);
    }
    for (const float x : {-1.15f, -.75f, 1.2f}) m.add(kit::capsule({x, .02f, .35f}, {x * .97f, .75f, .32f}, .17f, .02f), lairRock);
    for (int i = 0; i < 3; ++i) m.add(kit::box({0, .14f - .05f * float(i), -.2f + .5f * float(i)}, {2.0f, .08f, .48f}), lairRock);
    for (int i = 0; i < 3; ++i) m.add(kit::capsule({2.05f + .22f * float(i), 2.0f, -.45f}, {1.80f + .22f * float(i), 1.1f, -.62f}, .035f, .02f), lairBlack); // Kratzer
    fuhgl::render::sculpt::append(rock, m.build().mesh);
    return rock;
}
inline fuhgl::render::MeshData caveLight() {
    Kit m;
    const Vec3 ember{1.f, .45f, .10f}, bright{1.f, .84f, .30f};
    for (int i = 0; i < 3; ++i) m.add(kit::ball({0, .85f, .75f - .14f * float(i)}, {1.0f - .28f * float(i), 1.0f - .28f * float(i), .25f}), i > 1 ? bright : ember);
    return m.build().mesh;
}
inline fuhgl::render::MeshData cryptCoffin(bool looted) {
    Kit m;
    m.add(kit::box({0, .12f, 0}, {1.7f, .24f, 2.9f}), stone);
    for (const float s : {-1.f, 1.f}) m.add(kit::box({s * .6f, .62f, 0}, {.18f, .8f, 2.5f}), stone);
    for (const float s : {-1.f, 1.f}) m.add(kit::box({0, .62f, s * 1.17f}, {1.2f, .8f, .18f}), stone);
    m.add(kit::box({0, .5f, 0}, {1.05f, .3f, 2.2f}), lairBlack);
    if (!looted) {
        m.add(kit::box({0, 1.1f, 0}, {1.5f, .18f, 2.7f}), stone);
        m.add(kit::box({0, 1.22f, 0}, {.16f, .07f, 1.7f}), lairGold);
        m.add(kit::box({0, 1.22f, .35f}, {.75f, .07f, .16f}), lairGold);
        for (const float s : {-.45f, .45f}) m.add(kit::ball({s, .75f, -1.27f}, .07f), lairGlow);
    } else m.add(kit::capsule({1.25f, .15f, -.9f}, {1.35f, .15f, 1.1f}, .1f, .1f), stone), m.add(kit::box({1.35f, .1f, .1f}, {1.1f, .18f, 2.7f}), stone);
    return m.build().mesh;
}
inline fuhgl::render::MeshData cryptAltar(bool looted) {
    Kit m;
    m.add(kit::box({0, .15f, .6f}, {3.4f, .3f, 1.9f}), stone);
    m.add(kit::box({0, .7f, .7f}, {2.2f, .8f, 1.0f}), stone);
    m.add(kit::box({0, 1.16f, .7f}, {2.5f, .14f, 1.25f}), stone);
    for (const float s : {-1.45f, 1.45f}) {
        m.add(kit::capsule({s, .3f, .7f}, {s, 1.5f, .7f}, .07f, .05f), dark);
        m.add(kit::ball({s, 1.66f, .7f}, {.1f, .17f, .1f}), {1.f, .78f, .15f});
    }
    if (looted) return m.build().mesh;
    m.add(kit::capsule({-.45f, 1.42f, .7f}, {.35f, 1.42f, .7f}, .07f, .07f), lairGold); // Klöppel der geweihten Glocke
    m.add(kit::ball({.55f, 1.45f, .7f}, {.24f, .22f, .22f}), lairGold);
    treasure(m, 1.5f, -.9f);
    return m.build().mesh;
}

} // namespace towerdefense::props
