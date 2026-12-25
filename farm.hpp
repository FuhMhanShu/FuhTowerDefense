// Mittelalterliche Landwirtschaft als Kulisse: Höfe, Ställe, Vieh, Geräte. Die Level nennen sie in
// world.landscape.scenery, verteilt von tools/farmland.py. Alles steht mit der Vorderseite nach +Z.
#pragma once

#include "lighten.hpp"

#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <cmath>
#include <vector>

namespace towerdefense::farm {

using fuhgl::math::Vec3;
using Builder = fuhglgraphics::procedural::MeshBuilder;
using Frames = std::vector<fuhgl::render::MeshData>;
namespace sc = fuhgl::render::sculpt;

const Vec3 lime{.96f, .91f, .78f}, beam{.30f, .16f, .08f}, board{.66f, .45f, .27f}, thatch{.66f, .54f, .33f}, thatchDark{.48f, .37f, .21f},
    hay{.88f, .72f, .34f}, rock{.64f, .61f, .56f}, dark{.06f, .045f, .035f}, glass{.20f, .30f, .40f}, leaf{.36f, .62f, .16f}, iron{.22f, .23f, .26f},
    red{.82f, .16f, .10f}, blue{.18f, .40f, .72f}, green{.22f, .52f, .26f}, white{.97f, .96f, .92f}, soil{.27f, .16f, .09f};

struct Parts { Builder wall, rest; };
inline Masonry done(Parts& parts) { return {std::move(parts.rest.data), std::move(parts.wall.data)}; }

/// Steildach mit dicker Strohdeckung, First entlang x; an den Giebeln ein kurzer Walm.
inline void thatchRoof(Builder& to, float hx, float hz, float eave, float ridge, const Vec3& colour = thatch) {
    constexpr float over = .6f, thick = .32f;
    const float drop = (ridge - eave) / hz * over;
    for (const float s : {-1.f, 1.f}) {
        const Vec3 a{-hx - over, eave - drop, s * (hz + over)}, b{hx + over, eave - drop, s * (hz + over)}, c{hx - .5f, ridge, 0}, d{-hx + .5f, ridge, 0}, up{0, thick, 0};
        to.quadOut(a + up, b + up, c + up, d + up, colour, {0, 0, 0});
        to.quadOut(a, b, b + up, a + up, thatchDark, {0, eave, 0});
        to.quadOut(a, b, c, d, beam, {0, 100.f, 0});
        const Vec3 e{s * (hx + over), eave - drop, -hz - over}, f{s * (hx + over), eave - drop, hz + over}, g{s * (hx - .5f), ridge, 0};
        to.quadOut(e + up, f + up, g + up, g + up, colour * .93f, {0, 0, 0});
        to.quadOut(e, f, f + up, e + up, thatchDark, {0, eave, 0});
    }
    to.cylinder({-hx + .3f, ridge + thick, 0}, {hx - .3f, ridge + thick, 0}, .24f, .24f, 6, thatchDark);
    for (float x = -hx + 1.f; x < hx - .5f; x += 1.1f) to.box({x, ridge + thick + .12f, 0}, {.05f, .16f, .34f}, beam);
}

inline void window(Builder& to, float x, float y, float z, const Vec3& shutter) {
    const float s = z > 0 ? 1.f : -1.f;
    to.box({x, y, z}, {.48f, .52f, .07f}, beam);
    to.box({x, y, z + .02f * s}, {.38f, .42f, .08f}, glass);
    to.box({x, y, z + .03f * s}, {.03f, .42f, .09f}, white);
    for (const float w : {-1.f, 1.f}) to.box({x + .78f * w, y, z + .03f * s}, {.24f, .5f, .05f}, shutter);
    to.box({x, y - .64f, z + .16f * s}, {.5f, .1f, .14f}, board); // Blumenkasten
    for (int i = 0; i < 5; ++i) to.box({x - .4f + .2f * float(i), y - .46f, z + .16f * s}, {.09f, .1f, .1f}, i % 2 ? red : i % 4 ? white : Vec3{.95f, .45f, .60f});
}

/// Kleines Bauernhaus: Fachwerk unter tiefem Strohdach, Bank vor der Tür. `kind` wechselt Farbe und Anbau.
inline Masonry farmhouse(int kind) {
    Parts p;
    const Vec3 shutter = kind == 0 ? blue : kind == 1 ? green : red, tint = kind == 1 ? Vec3{1.f, .90f, .66f} : kind == 2 ? Vec3{.98f, .84f, .74f} : lime;
    constexpr float hx = 5.4f, hz = 3.3f, eave = 2.9f, ridge = 7.f;
    p.wall.post(0, 0, .5f, eave, hx, hz, tint);
    p.wall.gable({0, 0, 0}, hx - .7f, hz, eave, ridge - .2f, tint);
    p.rest.post(0, 0, -1.5f, .55f, hx + .12f, hz + .12f, rock);
    for (const float s : {-1.f, 1.f}) {
        for (int i = 0; i <= 6; ++i) p.rest.box({-hx + .1f + 1.767f * float(i), 1.72f, s * hz}, {.1f, 1.2f, .07f}, beam);
        for (const float y : {.62f, 1.7f, 2.82f}) p.rest.box({0, y, s * hz}, {hx, .09f, .06f}, beam);
        for (const float x : {-1.f, 1.f}) p.rest.cylinder({x * (hx - .1f), .7f, s * (hz + .02f)}, {x * (hx - 1.7f), 2.75f, s * (hz + .02f)}, .09f, .09f, 4, beam);
        for (int i = 0; i < 3; ++i) p.rest.box({s * hx, 1.72f, -2.9f + 2.9f * float(i)}, {.07f, 1.2f, .1f}, beam);
        for (const float y : {.62f, 1.7f, 2.82f}) p.rest.box({s * hx, y, 0}, {.06f, .09f, hz}, beam);
    }
    window(p.rest, -3.4f, 1.85f, hz + .04f, shutter);
    window(p.rest, 3.2f, 1.85f, hz + .04f, shutter);
    window(p.rest, -2.2f, 1.85f, -hz - .04f, shutter);
    window(p.rest, 2.2f, 1.85f, -hz - .04f, shutter);
    p.rest.box({.1f, 1.5f, hz + .03f}, {.62f, 1.05f, .1f}, beam); // Tür, zweigeteilt
    p.rest.box({.1f, 1.02f, hz + .07f}, {.5f, .46f, .1f}, shutter);
    p.rest.box({.1f, 2.f, hz + .07f}, {.5f, .46f, .1f}, shutter);
    p.rest.box({.1f, .25f, hz + .55f}, {.8f, .25f, .45f}, rock);
    p.rest.box({-1.6f, .95f, hz + .45f}, {.85f, .06f, .2f}, board); // Bank
    for (const float x : {-2.3f, -.9f}) p.rest.post(x, hz + .45f, -.2f, .9f, .06f, .16f, board);
    p.rest.post(2.6f, -.6f, 4.f, ridge + 1.1f, .42f, .42f, rock);
    p.rest.post(2.6f, -.6f, ridge + 1.1f, ridge + 1.25f, .5f, .5f, beam);
    thatchRoof(p.rest, hx, hz, eave, ridge);
    if (kind != 1) { // Schleppdach für Ziegen oder Holz
        const float s = kind == 0 ? 1.f : -1.f;
        const Vec3 a{s * hx, 2.6f, -2.8f}, b{s * hx, 2.6f, 2.2f}, c{s * (hx + 2.8f), 1.75f, 2.2f}, d{s * (hx + 2.8f), 1.75f, -2.8f};
        const Vec3 slab[8] = {a, b, c, d, a + Vec3{0, .22f, 0}, b + Vec3{0, .22f, 0}, c + Vec3{0, .22f, 0}, d + Vec3{0, .22f, 0}};
        p.rest.hexa(slab, thatchDark);
        for (const float z : {-2.6f, 2.f}) p.rest.post(s * (hx + 2.6f), z, -1.f, 1.8f, .1f, .1f, beam);
        for (int i = 0; i < 12; ++i) p.rest.cylinder({s * (hx + .3f), .2f + .3f * float(i / 6), -2.3f + .34f * float(i % 6)}, {s * (hx + 1.5f), .2f + .3f * float(i / 6), -2.3f + .34f * float(i % 6)}, .15f, .15f, 6, i % 3 ? board : beam);
    }
    return done(p);
}

/// Scheune aus Brettern, das große Tor steht offen, innen liegt Heu.
inline Masonry barn() {
    Parts p;
    constexpr float hx = 7.f, hz = 4.2f, eave = 3.8f, ridge = 9.f;
    p.wall.post(0, 0, .3f, eave, hx, hz, board);
    p.wall.gable({0, 0, 0}, hx - .7f, hz, eave, ridge - .2f, board * .94f);
    p.rest.post(0, 0, -1.5f, .4f, hx + .1f, hz + .1f, rock);
    for (const float s : {-1.f, 1.f})
        for (int i = 0; i <= 7; ++i) p.rest.box({-hx + 2.f * float(i), 2.1f, s * hz}, {.13f, 1.75f, .09f}, beam);
    p.rest.box({0, 2.f, hz + .02f}, {1.75f, 1.7f, .1f}, dark);
    p.rest.box({0, .95f, hz + .06f}, {1.6f, .7f, .1f}, hay); // Heu bis an die Schwelle
    for (const float s : {-1.f, 1.f}) { // Torflügel
        p.rest.box({s * 2.75f, 2.f, hz + .45f}, {.95f, 1.65f, .07f}, board * 1.1f);
        for (const float y : {1.f, 3.f}) p.rest.box({s * 2.75f, y, hz + .53f}, {.95f, .1f, .04f}, beam);
        p.rest.cylinder({s * 1.95f, 1.f, hz + .55f}, {s * 3.55f, 3.f, hz + .55f}, .08f, .08f, 4, beam);
    }
    p.rest.box({0, 5.2f, hz + .5f}, {.75f, .75f, .5f}, beam); // Ladeluke
    p.rest.box({0, 5.2f, hz + .95f}, {.55f, .55f, .1f}, hay * .8f);
    thatchRoof(p.rest, hx, hz, eave, ridge, thatch * .94f);
    return done(p);
}

/// Viehstall: vorn offen, Pfosten, Raufe mit Heu.
inline Masonry stable() {
    Parts p;
    constexpr float hx = 6.f, hz = 2.7f;
    p.wall.box({0, 1.4f, -hz}, {hx, 1.35f, .12f}, board);
    for (const float s : {-1.f, 1.f}) p.wall.box({s * hx, 1.4f, 0}, {.12f, 1.35f, hz}, board);
    p.rest.post(0, 0, -1.2f, .08f, hx, hz, soil * 1.3f);
    for (int i = 0; i < 5; ++i) p.rest.post(-hx + 3.f * float(i), hz, -.6f, 2.75f, .13f, .13f, beam);
    for (int i = 1; i < 4; ++i) p.rest.box({-hx + 3.f * float(i), .85f, 0}, {.06f, .6f, hz - .3f}, board * .85f); // Boxen
    p.rest.box({0, 1.f, hz}, {hx, .07f, .06f}, beam);
    p.rest.box({0, .8f, -hz + .55f}, {hx - .4f, .3f, .35f}, board * .8f);
    p.rest.box({0, 1.15f, -hz + .5f}, {hx - .5f, .22f, .32f}, hay);
    thatchRoof(p.rest, hx, hz, 2.75f, 5.6f);
    return done(p);
}

/// Bockwindmühle: Das ganze Haus steht drehbar auf einem Pfosten; die Flügel drehen sich.
inline Masonry millBody() {
    Parts p;
    for (int i = 0; i < 4; ++i) {
        const float a = 1.5707963f * float(i) + .785f, c = std::cos(a), s = std::sin(a);
        p.rest.cylinder({3.1f * c, -.8f, 3.1f * s}, {.3f * c, 4.f, .3f * s}, .24f, .2f, 6, beam);
        p.rest.box({3.f * c, .15f, 3.f * s}, {.5f, .35f, .5f}, rock);
    }
    p.rest.cylinder({0, -.5f, 0}, {0, 4.6f, 0}, .42f, .38f, 8, beam);
    p.wall.post(0, 0, 3.9f, 9.6f, 2.1f, 2.6f, board * 1.08f);
    for (const float s : {-1.f, 1.f})
        for (const float z : {-2.6f, 2.6f}) p.rest.post(s * 2.1f, z, 3.8f, 9.6f, .12f, .12f, beam);
    { // Dach, First entlang z
        const float hx = 2.5f, hz = 3.f;
        for (const float s : {-1.f, 1.f}) {
            const Vec3 a{s * hx, 9.3f, -hz}, b{s * hx, 9.3f, hz}, c{0, 12.2f, hz}, d{0, 12.2f, -hz};
            p.rest.quadOut(a, b, c, d, Vec3{.52f, .24f, .14f}, {0, 0, 0});
            p.wall.quadOut({-2.1f, 9.6f, s * 2.6f}, {2.1f, 9.6f, s * 2.6f}, {0, 12.f, s * 2.6f}, {0, 12.f, s * 2.6f}, board, {0, 9, 0});
        }
    }
    p.rest.box({0, 5.3f, -2.62f}, {.55f, 1.05f, .08f}, dark);
    for (int i = 0; i < 9; ++i) p.rest.box({0, .35f + .42f * float(i), -6.4f + .42f * float(i)}, {.6f, .06f, .2f}, board); // Treppe
    for (const float s : {-.62f, .62f}) p.rest.cylinder({s, .1f, -6.6f}, {s, 4.1f, -2.6f}, .09f, .09f, 4, beam);
    p.rest.cylinder({0, 4.2f, -2.6f}, {0, .8f, -9.4f}, .15f, .12f, 6, beam); // Steert zum Drehen
    p.rest.box({0, 7.2f, 2.64f}, {.38f, .45f, .06f}, glass);
    return done(p);
}
inline Frames millFrames(const fuhgl::render::MeshData& rest, int count = 24) {
    Frames frames;
    for (int k = 0; k < count; ++k) { // eine Vierteldrehung, dann sehen die Flügel wieder gleich aus
        Builder b;
        b.data = rest;
        const float turn = 1.5707963f * float(k) / float(count);
        b.cylinder({0, 8.9f, 2.5f}, {0, 8.9f, 3.5f}, .22f, .2f, 8, beam);
        for (int i = 0; i < 4; ++i) {
            const float a = turn + 1.5707963f * float(i);
            const Vec3 out{std::cos(a), std::sin(a), 0}, side{-out.y, out.x, 0}, hub{0, 8.9f, 3.35f};
            b.cylinder(hub, hub + out * 7.2f, .13f, .08f, 5, beam);
            const auto at = [&](float along, float across, float z) { return hub + out * along + side * across + Vec3{0, 0, z}; };
            Vec3 cloth[8] = {at(1.6f, .1f, .05f), at(7.1f, .1f, .05f), at(7.1f, 1.5f, .25f), at(1.6f, 1.5f, .25f), at(1.6f, .1f, .1f), at(7.1f, .1f, .1f), at(7.1f, 1.5f, .3f), at(1.6f, 1.5f, .3f)};
            b.hexa(cloth, white);
            for (int n = 0; n < 6; ++n) b.cylinder(at(1.6f + 1.1f * float(n), -.1f, .12f), at(1.6f + 1.1f * float(n), 1.55f, .32f), .04f, .04f, 4, beam);
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

inline fuhgl::render::MeshData haystack() {
    Builder b;
    b.cylinder({0, -.3f, 0}, {0, 1.1f, 0}, 1.7f, 1.9f, 12, hay * .92f);
    b.cylinder({0, 1.1f, 0}, {0, 3.5f, 0}, 1.95f, .12f, 12, hay);
    b.cylinder({0, 3.2f, 0}, {0, 4.1f, 0}, .06f, .05f, 5, beam);
    for (int i = 0; i < 7; ++i) { const float a = .9f * float(i); b.cylinder({2.1f * std::cos(a), -.1f, 2.1f * std::sin(a)}, {1.3f * std::cos(a), .5f, 1.3f * std::sin(a)}, .3f, .1f, 6, hay * .85f); }
    return std::move(b.data);
}

inline void wheel(Builder& b, float x, float z, float r) {
    for (int i = 0; i < 12; ++i) {
        const float a = .5235988f * float(i), c = a + .5235988f;
        b.cylinder({x, r + r * std::sin(a), z + r * std::cos(a)}, {x, r + r * std::sin(c), z + r * std::cos(c)}, .07f, .07f, 4, beam);
        if (i % 2 == 0) b.cylinder({x, r, z}, {x, r + r * std::sin(a), z + r * std::cos(a)}, .045f, .04f, 4, board);
    }
    b.cylinder({x - .14f, r, z}, {x + .14f, r, z}, .13f, .13f, 8, iron);
}
/// Heuwagen mit Leitern, Deichsel nach +Z.
inline fuhgl::render::MeshData cart() {
    Builder b;
    for (const float x : {-1.05f, 1.05f}) { wheel(b, x, -1.2f, .62f); wheel(b, x, 1.2f, .52f); }
    b.box({0, .95f, 0}, {.8f, .07f, 2.1f}, board);
    for (const float s : {-1.f, 1.f}) {
        for (int i = 0; i < 8; ++i) b.cylinder({s * .8f, .95f, -2.f + .57f * float(i)}, {s * 1.25f, 2.f, -2.f + .57f * float(i)}, .04f, .04f, 4, board);
        for (const float t : {.5f, 1.f}) b.cylinder({s * (.8f + .45f * t), .95f + 1.05f * t, -2.1f}, {s * (.8f + .45f * t), .95f + 1.05f * t, 2.1f}, .05f, .05f, 4, beam);
    }
    const Vec3 load[8] = {{-.75f, 1.f, -2.f}, {.75f, 1.f, -2.f}, {.75f, 1.f, 2.f}, {-.75f, 1.f, 2.f}, {-1.05f, 2.2f, -1.8f}, {1.05f, 2.2f, -1.8f}, {1.05f, 2.2f, 1.8f}, {-1.05f, 2.2f, 1.8f}};
    b.hexa(load, hay * .92f);
    b.gable({0, 0, 0}, 1.f, 1.7f, 2.2f, 2.9f, hay);
    b.cylinder({0, .7f, 2.f}, {0, .35f, 4.4f}, .08f, .06f, 6, beam);
    return std::move(b.data);
}

/// Pflug, Egge, Sense und Körbe am Feldrand.
inline fuhgl::render::MeshData tools() {
    Builder b;
    b.cylinder({-1.2f, .5f, -1.4f}, {-1.2f, .42f, 1.5f}, .09f, .08f, 6, beam);
    for (const float s : {-.3f, .3f}) b.cylinder({-1.2f + .3f * s, .4f, -1.f}, {-1.2f + s, 1.15f, -2.1f}, .05f, .04f, 5, board);
    const Vec3 share[8] = {{-1.3f, -.1f, -.4f}, {-1.1f, -.1f, -.4f}, {-1.1f, -.1f, .5f}, {-1.3f, -.1f, .5f}, {-1.5f, .5f, -.7f}, {-1.1f, .5f, -.5f}, {-1.15f, .45f, .2f}, {-1.25f, .45f, .2f}};
    b.hexa(share, iron);
    wheel(b, -1.45f, 1.4f, .32f);
    for (int i = 0; i < 4; ++i) b.box({.9f, .18f, -.9f + .6f * float(i)}, {.9f, .06f, .06f}, board);
    for (int i = 0; i < 3; ++i) b.box({.2f + .7f * float(i), .2f, 0}, {.06f, .06f, 1.f}, board);
    for (const float x : {2.4f, 3.1f}) { b.cylinder({x, 0, .4f}, {x, .5f, .4f}, .28f, .38f, 10, thatchDark); b.cylinder({x, .44f, .4f}, {x, .52f, .4f}, .34f, .1f, 10, x < 3.f ? red : leaf); }
    b.cylinder({2.2f, 0, -1.f}, {3.4f, 1.6f, -1.2f}, .035f, .035f, 4, board);
    b.cylinder({3.4f, 1.6f, -1.2f}, {2.5f, 1.75f, -1.f}, .05f, .02f, 4, iron);
    return std::move(b.data);
}

/// Weide 14 x 11 m mit Gatter und Tränke, dazu passt Vieh.
inline fuhgl::render::MeshData paddock() {
    Builder b;
    const auto rail = [&](Vec3 from, Vec3 to, int posts) {
        for (int i = 0; i <= posts; ++i) { const Vec3 p = from + (to - from) * (float(i) / float(posts)); b.cylinder(p + Vec3{0, -.6f, 0}, p + Vec3{0, 1.2f, 0}, .08f, .07f, 5, beam); }
        for (const float y : {.45f, .95f}) b.cylinder(from + Vec3{0, y, 0}, to + Vec3{0, y + .04f, 0}, .06f, .055f, 5, board);
    };
    rail({-7, 0, -5.5f}, {7, 0, -5.5f}, 7);
    rail({-7, 0, -5.5f}, {-7, 0, 5.5f}, 5);
    rail({7, 0, -5.5f}, {7, 0, 5.5f}, 5);
    rail({-7, 0, 5.5f}, {-1.5f, 0, 5.5f}, 3);
    rail({1.5f, 0, 5.5f}, {7, 0, 5.5f}, 3);
    rail({1.5f, 0, 5.5f}, {3.f, 0, 7.8f}, 1);
    b.box({-4.5f, .35f, -4.2f}, {1.4f, .32f, .4f}, board * .85f);
    b.box({-4.5f, .62f, -4.2f}, {1.25f, .07f, .28f}, Vec3{.30f, .52f, .66f});
    return std::move(b.data);
}

/// Bauerngarten mit Flechtzaun, Beeten und Bienenkörben.
inline fuhgl::render::MeshData garden() {
    Builder b;
    for (const float s : {-1.f, 1.f}) {
        for (int i = 0; i < 9; ++i) b.cylinder({-4.f + float(i), -.4f, s * 3.f}, {-4.f + float(i), .8f, s * 3.f}, .06f, .05f, 5, beam);
        if (s < 0.f) b.box({0, .36f, s * 3.f}, {4.f, .32f, .06f}, board * .8f);
        else for (const float x : {-2.5f, 2.5f}) b.box({x, .36f, s * 3.f}, {1.5f, .32f, .06f}, board * .8f);
        b.box({s * 4.f, .36f, 0}, {.06f, .32f, 3.f}, board * .8f);
    }
    for (int row = 0; row < 4; ++row) {
        const float x = -3.f + 1.7f * float(row);
        b.box({x, .06f, -.6f}, {.62f, .12f, 1.9f}, soil);
        for (int i = 0; i < 6; ++i) for (const float s : {-.3f, .3f}) {
            const Vec3 p{x + s, .16f, -2.2f + .62f * float(i)};
            b.cylinder(p, p + Vec3{0, row == 1 ? .5f : .28f, 0}, row == 1 ? .1f : .22f, .04f, 5, row == 0 ? leaf : row == 1 ? Vec3{.98f, .74f, .16f} : row == 2 ? Vec3{.55f, .22f, .48f} : green * 1.3f);
        }
    }
    b.box({2.6f, .6f, 2.3f}, {1.1f, .06f, .35f}, board); // Bienenkörbe
    for (const float x : {1.6f, 3.6f}) b.post(x, 2.3f, -.2f, .56f, .08f, .28f, beam);
    for (int i = 0; i < 3; ++i) { const float x = 1.9f + .7f * float(i); b.cylinder({x, .66f, 2.3f}, {x, 1.f, 2.3f}, .29f, .26f, 9, thatch); b.cylinder({x, 1.f, 2.3f}, {x, 1.3f, 2.3f}, .26f, .05f, 9, thatch * .93f); b.box({x, .78f, 2.58f}, {.06f, .05f, .03f}, dark); }
    return std::move(b.data);
}

inline fuhgl::render::MeshData scarecrow() {
    Builder b;
    b.cylinder({0, -.5f, 0}, {0, 1.9f, 0}, .06f, .05f, 5, beam);
    b.cylinder({-.85f, 1.45f, 0}, {.85f, 1.5f, 0}, .05f, .05f, 5, beam);
    b.cylinder({0, .75f, 0}, {0, 1.6f, 0}, .36f, .22f, 7, blue * .9f);
    for (const float s : {-1.f, 1.f}) { b.cylinder({s * .2f, 1.47f, 0}, {s * .78f, 1.46f, 0}, .13f, .15f, 6, blue * .9f); b.cylinder({s * .78f, 1.46f, 0}, {s * 1.f, 1.42f, 0}, .09f, .15f, 5, hay); }
    b.cylinder({0, .62f, 0}, {0, .8f, 0}, .42f, .36f, 7, hay);
    b.cylinder({0, 1.68f, 0}, {0, 2.02f, 0}, .17f, .16f, 8, Vec3{.88f, .72f, .46f});
    b.cylinder({0, 1.98f, 0}, {0, 2.04f, 0}, .42f, .4f, 10, thatchDark);
    b.cylinder({0, 2.02f, 0}, {.05f, 2.42f, 0}, .2f, .08f, 8, thatchDark);
    return std::move(b.data);
}

/// Obstbaum: rund und satt, mit Äpfeln oder Blüten.
inline fuhgl::render::MeshData fruitTree(bool blossom) {
    sc::Sculpt m;
    m.add(sc::capsule({0, -.4f, 0}, {.08f, 1.9f, 0}, .24f, .16f), beam * 1.3f);
    m.add(sc::capsule({.08f, 1.7f, 0}, {.9f, 2.9f, .3f}, .13f, .08f), beam * 1.3f);
    m.add(sc::capsule({.08f, 1.7f, 0}, {-.8f, 2.8f, -.3f}, .13f, .08f), beam * 1.3f);
    const Vec3 crown = blossom ? Vec3{.98f, .80f, .84f} : Vec3{.38f, .66f, .17f};
    for (int i = 0; i < 9; ++i) {
        const float a = 2.4f * float(i), r = i == 0 ? 0.f : 1.05f, y = 3.1f + .75f * std::sin(1.9f * float(i));
        m.add(sc::ball({r * std::cos(a), i == 0 ? 3.9f : y, r * std::sin(a)}, {1.05f, .85f, 1.05f}), crown * (.88f + .2f * std::fabs(std::sin(3.1f * float(i)))), 0, .12f);
    }
    for (int i = 0; i < 26; ++i) {
        const float a = 2.4f * float(i), up = -.7f + 1.6f * float(i) / 26.f, w = std::sqrt(std::max(.1f, 1.f - up * up * .8f));
        m.add(sc::ball({1.95f * w * std::cos(a), 3.3f + 1.3f * up, 1.95f * w * std::sin(a)}, blossom ? .2f : .16f), blossom ? white : i % 4 ? red : Vec3{.98f, .78f, .16f});
    }
    return lighten(m.build(.11f), .002f).mesh;
}

/// Feldhecke, 7 m entlang x: Büsche verschiedener Größe, dazwischen Beeren und ein junger Baum.
inline fuhgl::render::MeshData hedge(int kind) {
    sc::Sculpt m;
    const auto vary = [&](int i, float k) { return std::sin(float(i) * k + 1.7f * float(kind) + .6f); };
    for (int i = 0; i < 9; ++i) {
        const float x = -3.4f + .85f * float(i), size = .72f + .24f * vary(i, 2.3f);
        const Vec3 tone = Vec3{.25f, .42f, .13f} * (.86f + .22f * std::fabs(vary(i, 3.7f)));
        m.add(sc::ball({x, size * .62f, .3f * vary(i, 1.9f)}, {size * .95f, size, size * .85f}), tone, 0, .1f);
        m.add(sc::ball({x + .3f, size * 1.25f, .2f * vary(i, 4.1f)}, size * .55f), tone * 1.16f, 0, .1f);
    }
    if (kind == 1) {
        m.add(sc::capsule({1.4f, 0, 0}, {1.5f, 2.6f, .1f}, .12f, .08f), beam * 1.3f);
        for (int i = 0; i < 5; ++i) m.add(sc::ball({1.5f + .75f * std::cos(1.26f * float(i)), 3.1f + .4f * vary(i, 2.f), .75f * std::sin(1.26f * float(i))}, .85f), Vec3{.31f, .50f, .16f}, 0, .1f);
    }
    for (int i = 0; i < 12; ++i) m.add(sc::ball({-3.2f + .58f * float(i), .7f + .35f * std::fabs(vary(i, 5.3f)), .66f * (i % 2 ? 1.f : -1.f)}, .09f), i % 3 ? white : red);
    return lighten(m.build(.1f), .002f).mesh;
}

/// Kuh, grasend: Der Kopf geht langsam auf und ab. Mit `walking` ein Doppelschritt mit erhobenem Kopf. Blick nach +Z.
inline Frames cow(bool brown, bool walking = false) {
    Frames frames;
    const Vec3 coat = brown ? Vec3{.50f, .30f, .18f} : white, patch = brown ? Vec3{.62f, .42f, .27f} : Vec3{.13f, .10f, .09f}, horn{.90f, .84f, .68f};
    for (int k = 0; k < 10; ++k) {
        const float nod = .5f - .5f * std::cos(.6283185f * float(k)), y = walking ? 1.02f + .05f * nod : .38f + .16f * nod;
        sc::Sculpt m;
        m.add(sc::ball({0, 1.05f, -.1f}, {.44f, .46f, .92f}), coat);
        m.add(sc::ball({0, 1.12f, .62f}, {.36f, .4f, .42f}), coat, 0, .1f);
        for (const float s : {-1.f, 1.f}) for (const float z : {-.72f, .58f}) {
            const float step = .6283185f * float(k) + ((s > 0) == (z > 0) ? 0.f : 3.1415927f), reach = walking ? .26f * std::sin(step) : .02f, lift = walking ? .13f * std::max(0.f, std::cos(step)) : 0.f;
            m.add(sc::capsule({.24f * s, .8f, z}, {.25f * s, .06f + lift, z + reach}, .12f, .075f), z > 0 ? coat : patch, 0, .04f);
        }
        m.add(sc::ball({.3f, 1.2f, -.35f}, {.2f, .26f, .34f}), patch);
        m.add(sc::ball({-.3f, 1.15f, .25f}, {.2f, .24f, .3f}), patch);
        m.add(sc::ball({0, .68f, -.42f}, {.17f, .13f, .19f}), Vec3{.95f, .66f, .60f});
        m.add(sc::capsule({0, 1.15f, .85f}, {0, y + .22f, 1.42f}, .22f, .15f), coat, 0, .06f);
        m.add(sc::capsule({0, y + .2f, 1.42f}, {0, y, 1.72f}, .16f, .11f), patch, 0, .04f);
        m.add(sc::ball({0, y - .05f, 1.78f}, {.12f, .1f, .09f}), Vec3{.93f, .68f, .62f});
        for (const float s : {-1.f, 1.f}) {
            m.add(sc::capsule({.12f * s, y + .34f, 1.38f}, {.3f * s, y + .52f, 1.42f}, .045f, .015f), horn);
            m.add(sc::ball({.24f * s, y + .26f, 1.34f}, {.12f, .045f, .07f}), patch);
        }
        const float tail = .16f * std::sin(1.2566371f * float(k));
        m.add(sc::capsule({0, 1.3f, -.98f}, {tail, .6f, -1.12f}, .04f, .03f), coat);
        m.add(sc::ball({tail, .52f, -1.12f}, {.07f, .13f, .07f}), patch);
        frames.push_back(lighten(m.build(.07f), .0015f).mesh);
    }
    return frames;
}

/// Drei Schafe, zwei grasen, eines schaut.
inline Frames sheep() {
    Frames frames;
    const Vec3 wool{.96f, .93f, .84f}, face{.20f, .15f, .12f};
    for (int k = 0; k < 12; ++k) {
        sc::Sculpt m;
        for (int n = 0; n < 3; ++n) {
            const float a = 2.2f * float(n) + .4f, c = std::cos(a), s = std::sin(a), ph = .5235988f * float(k) + 2.f * float(n);
            const Vec3 at{1.5f * std::cos(2.1f * float(n)), 0, 1.5f * std::sin(2.1f * float(n))};
            const auto p = [&](float x, float y, float z) { return at + Vec3{c * x + s * z, y, c * z - s * x}; };
            for (int i = 0; i < 6; ++i) m.add(sc::ball(p(.13f * (i % 2 ? 1.f : -1.f), .62f + .05f * float(i % 3), -.36f + .15f * float(i)), .27f), wool * (.93f + .07f * float(i % 2)), 0, .06f);
            for (const float x : {-.14f, .14f}) for (const float z : {-.28f, .28f}) m.add(sc::capsule(p(x, .4f, z), p(x, .03f, z), .06f, .045f), face);
            const float y = n == 0 ? .92f : .32f + .07f * std::sin(ph);
            m.add(sc::capsule(p(0, .74f, .42f), p(0, y, .68f), .14f, .11f), n == 0 ? wool : face, 0, .03f);
            m.add(sc::ball(p(0, y - .02f, .74f), {.11f, .12f, .12f}), face);
            for (const float x : {-1.f, 1.f}) m.add(sc::ball(p(.14f * x, y + .07f, .64f), {.09f, .035f, .05f}), face);
        }
        frames.push_back(lighten(m.build(.06f), .0015f).mesh);
    }
    return frames;
}

/// Hühner und ein Hahn beim Picken.
inline Frames chickens() {
    Frames frames;
    for (int k = 0; k < 8; ++k) {
        Builder b;
        for (int n = 0; n < 6; ++n) {
            const float a = 1.7f * float(n), c = std::cos(a * 1.3f), s = std::sin(a * 1.3f), r = .5f + .28f * float(n), size = n == 0 ? 1.35f : 1.f;
            const Vec3 at{r * std::cos(a), 0, r * std::sin(a)}, coat = n == 0 ? Vec3{.72f, .24f, .08f} : n % 3 == 1 ? white : n % 3 == 2 ? Vec3{.62f, .38f, .18f} : Vec3{.30f, .20f, .15f};
            const auto p = [&](float x, float y, float z) { return at + Vec3{c * x + s * z, y, c * z - s * x} * size; };
            const float peck = std::max(0.f, std::sin(.7853982f * float(k) + 1.9f * float(n))) * .2f;
            b.cylinder(p(0, .26f, -.2f), p(0, .28f, .14f), .09f * size, .13f * size, 7, coat);
            b.cylinder(p(0, .28f, -.18f), p(0, .46f, -.36f), .09f * size, .03f, 5, n == 0 ? Vec3{.08f, .28f, .20f} : coat * .85f);
            b.cylinder(p(0, .3f, .1f), p(0, .48f - peck, .2f + .4f * peck), .08f * size, .055f * size, 6, coat);
            b.cylinder(p(0, .47f - peck, .22f + .4f * peck), p(0, .45f - peck, .32f + .4f * peck), .03f, .008f, 4, Vec3{.98f, .70f, .14f});
            b.box(p(0, .56f - peck, .19f + .4f * peck), {.025f, .05f * size, .045f}, red);
            for (const float x : {-.06f, .06f}) b.cylinder(p(x, .18f, 0), p(x, 0, .02f), .012f, .012f, 3, Vec3{.98f, .70f, .14f});
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

} // namespace towerdefense::farm
