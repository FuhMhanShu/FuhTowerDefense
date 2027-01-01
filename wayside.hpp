// Was in der offenen Welt am Weg steht: Tor vor den großen Orten, Zeichen über Leuten mit Auftrag, Verlorenes. Verwendet von land.hpp.
#pragma once

#include "farm.hpp"

namespace towerdefense::wayside {

using farm::Builder;
using farm::Frames;
using towerdefense::Masonry;
using farm::Parts;
using fuhgl::math::Vec3;

/// Stadttor über der Straße, Durchfahrt entlang z: zwei Türme, dazwischen ein Fachwerkstock mit Walmdach und Wappen.
inline Masonry gate() {
    Parts p;
    const Vec3 stone = farm::rock * 1.1f, roof{.56f, .25f, .15f};
    for (const float s : {-1.f, 1.f}) {
        const float x = s * 4.6f;
        p.wall.post(x, 0, -1.8f, 5.6f, 1.35f, 1.35f, stone);
        p.rest.post(x, 0, 5.6f, 5.95f, 1.55f, 1.55f, stone * .8f);
        const Vec3 top{x, 9.f, 0};
        const Vec3 c[4] = {{x - 1.75f, 5.9f, -1.75f}, {x + 1.75f, 5.9f, -1.75f}, {x + 1.75f, 5.9f, 1.75f}, {x - 1.75f, 5.9f, 1.75f}};
        for (int i = 0; i < 4; ++i) p.rest.quadOut(c[i], c[(i + 1) % 4], top, top, roof * (i % 2 ? .92f : 1.f), {x, 6.5f, 0});
        p.rest.quadOut(c[0], c[1], c[2], c[3], farm::beam, {x, 20.f, 0});
        for (const float z : {-1.37f, 1.37f}) p.rest.box({x, 3.6f, z}, {.14f, .5f, .04f}, farm::dark);
        p.rest.cylinder({x - s * 1.4f, .2f, -1.f}, {x - s * 1.4f, 3.6f, -1.f}, .13f, .13f, 5, farm::beam); // Torflügel, weit offen
        p.rest.box({x - s * 1.42f, 1.8f, .1f}, {.07f, 1.7f, 1.05f}, farm::board * .8f);
    }
    p.rest.box({0, 3.95f, 0}, {3.4f, .18f, 1.1f}, farm::beam);
    p.rest.box({0, 4.75f, 0}, {3.3f, .7f, 1.f}, farm::lime);
    for (const float z : {-1.02f, 1.02f}) {
        for (int i = 0; i < 6; ++i) p.rest.box({-3.1f + 1.24f * float(i), 4.75f, z}, {.09f, .7f, .05f}, farm::beam);
        p.rest.box({0, 5.45f, z}, {3.3f, .09f, .06f}, farm::beam);
        const float s = z > 0 ? 1.f : -1.f; // Wappen mit goldenem Turm
        p.rest.box({0, 4.72f, z + .07f * s}, {.52f, .62f, .05f}, farm::blue);
        p.rest.box({0, 4.65f, z + .13f * s}, {.2f, .34f, .03f}, farm::hay);
        for (const float x : {-.17f, 0.f, .17f}) p.rest.box({x, 5.05f, z + .13f * s}, {.055f, .09f, .03f}, farm::hay);
    }
    for (const float s : {-1.f, 1.f}) { // Dach zwischen den Türmen, First entlang x
        const Vec3 a{-3.5f, 5.4f, s * 1.5f}, b{3.5f, 5.4f, s * 1.5f}, c{3.5f, 7.1f, 0}, d{-3.5f, 7.1f, 0};
        p.rest.quadOut(a, b, c, d, roof, {0, 5.4f, 0});
        p.rest.quadOut({s * 3.4f, 5.4f, -1.4f}, {s * 3.4f, 5.4f, 1.4f}, {s * 3.4f, 7.f, 0}, {s * 3.4f, 7.f, 0}, farm::board, {0, 5.4f, 0});
    }
    return farm::done(p);
}

/// Wegweiser neben der Straße (2,6 m rechts der Mitte): Pfosten, zwei Bretter mit Spitze und ein kleines Dach.
inline fuhgl::render::MeshData signpost() {
    Builder b;
    const float x = 2.6f;
    const Vec3 wood = farm::board, dark = farm::beam;
    b.cylinder({x, -1.f, 0}, {x, 2.9f, 0}, .11f, .09f, 8, dark); // tief im Boden, falls er abfällt
    for (const float s : {-1.f, 1.f}) b.cylinder({x + s * .22f, -.5f, .1f}, {x + s * .14f, .28f, .02f}, .17f, .10f, 7, farm::rock * (s > 0 ? 1.f : .85f));
    for (const auto& [y, s] : {std::pair{2.35f, 1.f}, {1.85f, -1.f}}) {
        b.box({x + s * .38f, y, .11f}, {.52f, .15f, .03f}, wood);
        for (const float z : {.08f, .14f}) b.quadOut({x + s * .9f, y - .15f, z}, {x + s * .9f, y + .15f, z}, {x + s * 1.15f, y, z}, {x + s * 1.15f, y, z}, wood, {x, y, .11f});
        for (const float up : {-.05f, .05f}) b.box({x + s * .36f, y + up, .145f}, {.34f, .016f, .006f}, dark);
    }
    for (const float s : {-1.f, 1.f}) b.quadOut({x - .3f, 2.82f, s * .3f}, {x + .3f, 2.82f, s * .3f}, {x + .3f, 3.1f, 0}, {x - .3f, 3.1f, 0}, farm::board * .7f, {x, 2.6f, 0});
    return std::move(b.data);
}

/// Leuchtendes „!“ oder „?“ über dem Kopf, dreht sich und wippt; 16 Bilder.
inline Frames sign(bool deliver) {
    const Vec3 gold{1.f, .78f, .14f}, rim{.34f, .16f, .04f};
    Frames frames;
    for (int k = 0; k < 16; ++k) {
        const float turn = 6.2831853f * float(k) / 16.f, y = 2.55f + .07f * std::sin(2.f * turn), c = std::cos(turn), s = std::sin(turn);
        const auto at = [&](float x, float up, float z) { return Vec3{c * x + s * z, y + up, c * z - s * x}; };
        Builder b;
        const auto bar = [&](Vec3 from, Vec3 to, float r0, float r1, const Vec3& colour, float more) {
            b.cylinder(at(from.x, from.y, from.z), at(to.x, to.y, to.z), r0 + more, r1 + more, 6, colour);
        };
        for (const bool edge : {true, false}) {
            const float more = edge ? .035f : 0.f;
            const Vec3 colour = edge ? rim : gold;
            const float shift = edge ? -.03f : .03f; // der Rand schaut ringsum hervor
            bar({0, .02f, shift}, {0, .13f, shift}, .075f, .075f, colour, more);
            if (!deliver) bar({0, .22f, shift}, {0, .72f, shift}, .055f, .11f, colour, more);
            else {
                const Vec3 bow[6] = {{0, .22f, shift}, {0, .36f, shift}, {.17f, .49f, shift}, {.15f, .67f, shift}, {-.02f, .74f, shift}, {-.17f, .63f, shift}};
                for (int i = 0; i < 5; ++i) bar(bow[i], bow[i + 1], .065f, .065f, colour, more);
            }
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

/// Ein Bündel am Boden, über dem Funken kreisen: hier liegt, was jemand vermisst.
inline Frames lostThing() {
    const Vec3 cloth{.70f, .22f, .16f}, band{.92f, .76f, .36f}, spark{1.f, .92f, .55f};
    Frames frames;
    for (int k = 0; k < 16; ++k) {
        Builder b;
        b.cylinder({1.5f, 0, .9f}, {1.5f, .22f, .9f}, .34f, .42f, 8, cloth);
        b.cylinder({1.5f, .22f, .9f}, {1.5f, .46f, .9f}, .42f, .12f, 8, cloth * 1.12f);
        b.cylinder({1.5f, .44f, .9f}, {1.5f, .52f, .9f}, .15f, .15f, 6, band);
        b.cylinder({1.5f, .52f, .9f}, {1.42f, .74f, .95f}, .08f, .17f, 6, cloth);
        for (int i = 0; i < 5; ++i) {
            const float a = 6.2831853f * (float(k) / 16.f + float(i) / 5.f), r = .62f, y = .35f + .9f * std::fmod(float(i) / 5.f + float(k) / 16.f, 1.f);
            b.box({1.5f + r * std::cos(a), y, .9f + r * std::sin(a)}, {.035f, .035f, .035f}, spark);
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

} // namespace towerdefense::wayside
