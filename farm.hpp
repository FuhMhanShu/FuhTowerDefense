// Mittelalterliche Landwirtschaft als Kulisse: Höfe, Ställe, Vieh, Geräte. Die Level nennen sie in
// world.landscape.scenery, verteilt von tools/farmland.py. Alles steht mit der Vorderseite nach +Z.
#pragma once

#include "lighten.hpp"

#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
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

/// Wassermühle, alt und krumm: Bretterhaus auf einem Sockel aus Wackersteinen, durchhängendes Strohdach, hinten (-Z) das Rad im
/// Fluss (eigenes Modell „mill-wheel“ am selben Platz). Die Tür zeigt vom Wasser weg.
constexpr float wheelRadius = 2.7f, wheelHeight = 1.25f, wheelSide = -4.75f; ///< Achse über dem Boden, Mitte des Rads hinter dem Haus
const Vec3 plank{.52f, .36f, .22f}, timber{.33f, .19f, .10f}, cobble{.50f, .48f, .44f}, moss{.36f, .46f, .20f};

/// Immer gleiche Zufallszahl 0..1 zu einer Nummer.
inline float chance(int n) { const float v = std::sin(float(n) * 12.9898f + 4.1414f) * 43758.5453f; return v - std::floor(v); }

/// Ein Wackerstein an der Wand: rundlich, 18 Dreiecke. `side` und `up` spannen die Wand auf, `out` zeigt heraus.
inline void wackerstein(Builder& to, const Vec3& at, const Vec3& side, const Vec3& up, const Vec3& out, float wide, float high, float deep, int seed, const Vec3& colour) {
    Vec3 outer[6], inner[6];
    const float roll = chance(seed) * 1.0472f;
    for (int i = 0; i < 6; ++i) {
        const float a = roll + 1.0471976f * float(i), r = .95f + .12f * chance(seed * 7 + i);
        const Vec3 flat = side * (std::cos(a) * wide * r) + up * (std::sin(a) * high * r);
        outer[i] = at + flat;
        inner[i] = at + flat * .68f + out * (deep * (.92f + .12f * chance(seed * 5 + i)));
    }
    const Vec3 top = at + out * deep * 1.12f, inside = at - out;
    for (int i = 0; i < 6; ++i) {
        const int n = (i + 1) % 6;
        to.quadOut(outer[i], outer[n], inner[n], inner[i], colour * (.86f + .1f * float(i % 2)), inside);
        to.quadOut(inner[i], inner[n], top, top, colour, inside);
    }
}

inline fuhgl::render::MeshData waterMillBody() {
    Builder b;
    constexpr float hx = 4.7f, hz = 3.4f, floor = 2.35f, eave = 5.3f, ridge = 9.3f;
    int n = 1;
    // Sockel: dunkler Mörtelkern, davor Steine in unruhigen Lagen, unten die dicksten
    b.post(0, 0, -3.4f, floor, hx, hz, cobble * .62f);
    for (int wall = 0; wall < 4; ++wall) {
        const bool along = wall < 2;
        const float s = wall % 2 ? -1.f : 1.f, length = along ? hx : hz;
        const Vec3 out = along ? Vec3{0, 0, s} : Vec3{s, 0, 0}, side = along ? Vec3{1, 0, 0} : Vec3{0, 0, 1}, foot = along ? Vec3{0, 0, s * hz} : Vec3{s * hx, 0, 0};
        float y = -1.9f;
        for (int row = 0; y < floor - .2f; ++row) {
            const float high = row < 3 ? .50f : .39f;
            for (float x = -length - .1f + .5f * chance(n); x < length + .15f; ++n) {
                const float wide = high * (1.05f + .55f * chance(n * 3));
                const Vec3 tone = chance(n * 11) < .16f ? moss : cobble * (.80f + .42f * chance(n * 13));
                wackerstein(b, foot + side * std::min(x + wide * .9f, length) + Vec3{0, y + high + .08f * (chance(n * 17) - .5f), 0}, side, {0, 1, 0}, out, wide * 1.06f, high * 1.06f, .17f + .09f * chance(n * 19), n, tone);
                x += wide * 1.86f;
            }
            y += high * 1.72f;
        }
    }
    for (int i = 0; i < 9; ++i) // Findlinge am Fuß
        wackerstein(b, {-hx + 1.1f * float(i) + .5f * chance(i), .08f, hz + .42f + .3f * chance(i * 3)}, {1, 0, 0}, {0, 0, 1}, {0, 1, 0}, .3f + .22f * chance(i * 5), .26f, .26f, 900 + i, cobble * (.9f + .2f * chance(i * 7)));

    // Obergeschoss: ein Balkenrahmen, dahinter Dunkel, davor einzelne Bretter, keins wie das andere
    b.box({0, floor + .08f, 0}, {hx + .42f, .16f, hz + .42f}, timber);
    b.post(0, 0, floor + .2f, eave - .25f, hx + .1f, hz + .1f, dark);
    b.gable({0, 0, 0}, hx - .35f, hz + .1f, eave, ridge - .35f, dark);
    const auto board_ = [&](Vec3 foot, const Vec3& side, const Vec3& out, float wide, float high, float slant, int seed) {
        const Vec3 tone = plank * (.72f + .5f * chance(seed)), up{0, 1, 0}, lean = side * slant;
        const float thick = .06f + .05f * chance(seed * 3);
        const Vec3 a = foot - side * wide, c = foot + side * wide, top = up * high + lean;
        const Vec3 slab[8] = {a, c, c + top, a + top, a + out * thick, c + out * thick, c + top + out * thick, a + top + out * thick};
        b.hexa(slab, tone);
    };
    for (int wall = 0; wall < 4; ++wall) {
        const bool along = wall < 2;
        const float s = wall % 2 ? -1.f : 1.f, length = along ? hx + .1f : hz + .1f;
        const Vec3 out = along ? Vec3{0, 0, s} : Vec3{s, 0, 0}, side = along ? Vec3{1, 0, 0} : Vec3{0, 0, 1}, foot = along ? Vec3{0, 0, s * (hz + .1f)} : Vec3{s * (hx + .1f), 0, 0};
        for (float x = -length; x < length - .1f; ++n) {
            const float wide = .17f + .10f * chance(n * 3), middle = std::min(x + wide, length - .12f);
            // An den Giebeln reichen die Bretter bis unters Dach
            const float reach = along ? eave - floor - .30f : eave - floor - .2f + (ridge - eave - .5f) * std::max(0.f, 1.f - std::abs(middle) / hz);
            board_(foot + side * middle + Vec3{0, floor + .14f - .16f * chance(n * 7), 0}, side, out, wide - .012f, reach + .12f * chance(n * 5), .10f * (chance(n * 11) - .5f), n);
            x += 2.f * wide + .015f;
        }
        for (const float e : {-1.f, 0.f, 1.f}) { // Ständer und eine schräge Strebe, von Hand behauen
            const Vec3 at = foot + side * (e * (length - .05f)) + out * .09f;
            b.cylinder(at + Vec3{0, floor, 0}, at + Vec3{0, along || e != 0.f ? eave - .6f : eave + .1f, 0} + side * (.14f * (chance(n + int(e * 3.f)) - .5f)), .17f, .14f, 5, timber);
        }
        const float e = wall % 2 ? -1.f : 1.f;
        b.cylinder(foot + side * (e * (length - .2f)) + out * .13f + Vec3{0, floor + .25f, 0}, foot + side * (e * (length - 2.1f)) + out * .13f + Vec3{0, eave - .7f, 0}, .11f, .09f, 5, timber);
        b.cylinder(foot - side * (length + .25f) + out * .12f + Vec3{0, eave - .62f, 0}, foot + side * (length + .3f) + out * .12f + Vec3{0, eave - .55f, 0}, .13f, .15f, 5, timber);
    }

    // Dach: Stroh in Streifen, First und Traufe hängen durch, der Rand ist ausgefranst
    constexpr int strips = 14;
    constexpr float over = .75f, rx = hx + .85f, thick = .36f;
    const auto sag = [](float x) { return .55f * std::cos(1.5f * x / rx) - .12f * std::sin(2.6f * x + .6f); };
    for (const float s : {-1.f, 1.f})
        for (int i = 0; i < strips; ++i) {
            const float x0 = -rx + 2.f * rx * float(i) / strips, x1 = -rx + 2.f * rx * float(i + 1) / strips, slope = (ridge - eave) / hz;
            const auto low = [&](float x, int k) { const float more = over + .22f * chance(k * 3 + (s > 0 ? 50 : 0)); return Vec3{x, eave - slope * more * .8f - .35f * sag(x), s * (hz + more)}; };
            const auto mid = [&](float x) { return Vec3{x, eave + slope * hz * .5f - .8f * sag(x) + .1f, s * hz * .5f}; };
            const auto top = [&](float x) { return Vec3{std::clamp(x, -rx + .5f, rx - .5f), ridge - sag(x), 0}; };
            const Vec3 up{0, thick, 0}, tone = thatch * (.84f + .26f * chance(i * 5 + (s > 0 ? 7 : 0)));
            const Vec3 below{0, 0, 0};
            b.quadOut(low(x0, i) + up, low(x1, i + 1) + up, mid(x1) + up, mid(x0) + up, tone, below);
            b.quadOut(mid(x0) + up, mid(x1) + up, top(x1) + up, top(x0) + up, tone * 1.05f, below);
            b.quadOut(low(x0, i), low(x1, i + 1), low(x1, i + 1) + up, low(x0, i) + up, thatchDark * (.9f + .2f * chance(i)), below);
            b.quadOut(low(x0, i), low(x1, i + 1), top(x1), top(x0), timber * .7f, {0, 100.f, 0});
            if (i == 0 || i == strips - 1) { // Ortgang mit Windbrett
                const float x = i == 0 ? x0 : x1;
                const int k = i == 0 ? i : i + 1;
                b.quadOut(low(x, k), mid(x), mid(x) + up, low(x, k) + up, thatchDark, below);
                b.quadOut(mid(x), top(x), top(x) + up, mid(x) + up, thatchDark, below);
                b.cylinder(low(x, k) + Vec3{0, .05f, 0}, top(x) + Vec3{i == 0 ? -.3f : .3f, .05f, 0}, .1f, .1f, 4, timber);
            }
            if (i % 2 == 0) b.cylinder(top(x0) + up * 1.1f, top(x0 + 2.f * (x1 - x0)) + up * 1.1f, .25f, .23f, 6, thatchDark);
            if (i % 2 && s > 0) { // gekreuzte Reiter auf dem First
                const Vec3 r = top(x0) + up;
                for (const float e : {-1.f, 1.f}) b.cylinder(r + Vec3{.05f * e, -.35f, -.55f * e}, r + Vec3{0, .55f, .22f * e}, .055f, .045f, 4, timber);
            }
        }
    for (const auto& [x, z, turn] : {std::array{-2.3f, 2.2f, .08f}, {1.5f, 1.4f, -.13f}, {2.7f, -2.1f, .1f}}) // Flicken aus Brettern und Moos
        for (int k = 0; k < 3; ++k) {
            const float slope = (ridge - eave) / hz, zz = z + .34f * float(k) * (z > 0 ? 1.f : -1.f), y = ridge - slope * std::abs(zz) - .8f * sag(x) + thick + .16f, s = z > 0 ? 1.f : -1.f;
            const Vec3 along{1.f, turn, 0}, down{0, -slope * .16f, .16f * s}, at{x, y, zz}, lift{0, .07f, 0};
            const Vec3 slab[8] = {at - along * .65f - down, at + along * .65f - down, at + along * .65f + down, at - along * .65f + down,
                                  at - along * .65f - down + lift, at + along * .65f - down + lift, at + along * .65f + down + lift, at - along * .65f + down + lift};
            b.hexa(slab, x > 2.f ? moss * 1.1f : plank * (.8f + .15f * float(k)));
        }

    // Schornstein aus Feldsteinen, schief, mit Brett obendrauf
    for (int i = 0; i < 7; ++i)
        b.cylinder({-2.6f + .05f * float(i), 6.3f + .55f * float(i), -.9f}, {-2.57f + .05f * float(i), 6.86f + .55f * float(i), -.9f}, .52f - .02f * float(i) + .06f * chance(i), .5f - .02f * float(i), 7, cobble * (.8f + .3f * chance(i * 3)));
    b.box({-2.22f, 10.45f, -.9f}, {.5f, .05f, .5f}, timber);
    for (const float x : {-2.6f, -1.86f}) b.box({x, 10.3f, -.9f}, {.06f, .2f, .06f}, cobble);

    // Vorderseite: Bohlentür im Sockel, Fenster, Laterne, Schild
    const float front = hz + .3f;
    b.box({-1.f, 1.02f, front - .1f}, {.86f, 1.15f, .12f}, dark);
    for (int i = 0; i < 5; ++i) b.box({-1.62f + .31f * float(i), 1.f, front + .03f}, {.145f, 1.02f - .04f * chance(i), .05f}, plank * (.75f + .3f * chance(i * 9)));
    for (const float y : {.45f, 1.5f}) b.box({-1.f, y, front + .1f}, {.7f, .09f, .03f}, iron);
    for (const float x : {-1.95f, -.05f}) b.cylinder({x, -.2f, front}, {x + .05f, 2.2f, front + .02f}, .15f, .13f, 5, timber);
    b.cylinder({-2.2f, 2.2f, front + .04f}, {.2f, 2.3f, front + .04f}, .17f, .15f, 5, timber);
    wackerstein(b, {-1.f, -.06f, front + .55f}, {1, 0, 0}, {0, 0, 1}, {0, 1, 0}, 1.05f, .5f, .2f, 777, cobble * 1.1f);
    const auto lookout = [&](float x, float y, float z, float hang, bool lit) { // Fenster mit Läden, einer hängt nur noch an einer Angel
        const float s = z > 0 ? 1.f : -1.f;
        b.box({x, y, z}, {.46f, .5f, .07f}, timber);
        b.box({x, y, z + .03f * s}, {.36f, .40f, .07f}, lit ? Vec3{1.f, .78f, .15f} * .9f : glass);
        b.box({x, y, z + .05f * s}, {.03f, .40f, .07f}, timber);
        b.box({x, y, z + .05f * s}, {.36f, .03f, .07f}, timber);
        for (const float e : {-1.f, 1.f}) {
            const float drop = e > 0 ? hang : 0.f;
            const Vec3 at{x + .74f * e, y - .3f * drop, z + .06f * s}, side{.24f, -.3f * drop, 0}, up{.3f * drop * .6f, .48f, 0}, out{0, 0, .05f * s};
            const Vec3 slab[8] = {at - side - up, at + side - up, at + side + up, at - side + up, at - side - up + out, at + side - up + out, at + side + up + out, at - side + up + out};
            b.hexa(slab, green * .8f);
        }
    };
    lookout(2.6f, 3.95f, hz + .24f, .9f, true);
    lookout(-3.f, 3.9f, hz + .24f, 0.f, false);
    lookout(-2.7f, 4.1f, -hz - .24f, .6f, false);
    b.box({2.2f, 1.25f, front - .05f}, {.4f, .32f, .1f}, dark);
    for (const float x : {2.05f, 2.35f}) b.box({x, 1.25f, front + .06f}, {.035f, .34f, .035f}, iron);
    b.cylinder({-.1f, 2.75f, hz + .2f}, {-.1f, 2.95f, hz + 1.25f}, .06f, .05f, 5, timber); // Schild mit Rad
    b.cylinder({-.1f, 2.28f, hz + .98f}, {.0f, 2.28f, hz + .98f}, .42f, .42f, 10, plank * 1.15f);
    b.cylinder({-.13f, 2.28f, hz + .98f}, {.03f, 2.28f, hz + .98f}, .12f, .12f, 6, timber);
    for (const float z : {.75f, 1.2f}) b.cylinder({-.05f, 2.6f, hz + z}, {-.05f, 2.88f, hz + z}, .02f, .02f, 3, iron);

    // Ladeluke im Dachraum mit Kranbalken, Seil und schaukelndem Sack
    b.box({.9f, 6.35f, hz + .12f}, {.72f, .85f, .55f}, timber);
    b.box({.9f, 6.25f, hz + .66f}, {.54f, .66f, .05f}, dark);
    b.box({.36f, 6.2f, hz + .95f}, {.05f, .66f, .28f}, plank);
    for (const float s : {-1.f, 1.f}) b.quadOut({.9f + s * 1.02f, 7.02f, hz - .9f}, {.9f + s * 1.02f, 6.96f, hz + 1.f}, {.9f, 7.72f, hz + 1.05f}, {.9f, 7.72f, hz - 1.4f}, thatch * .92f, {.9f, 6.f, hz});
    b.quadOut({-.1f, 7.f, hz + .68f}, {1.9f, 7.f, hz + .68f}, {.9f, 7.66f, hz + .68f}, {.9f, 7.66f, hz + .68f}, plank, {.9f, 7.f, hz});
    b.cylinder({.9f, 7.32f, hz - .2f}, {.95f, 7.5f, hz + 2.1f}, .12f, .09f, 5, timber);
    b.cylinder({.95f, 7.42f, hz + 1.95f}, {1.02f, 4.3f, hz + 1.95f}, .025f, .025f, 4, hay * .8f);
    b.cylinder({1.02f, 3.5f, hz + 1.95f}, {1.02f, 4.1f, hz + 1.95f}, .26f, .32f, 7, white * .9f);
    b.cylinder({1.02f, 4.1f, hz + 1.95f}, {1.02f, 4.34f, hz + 1.95f}, .32f, .06f, 7, white * .9f);

    // Anbau mit Brennholz auf der Seite, Treppe zum Obergeschoss auf der anderen
    const Vec3 shed[8] = {{hx, 3.05f, -2.7f}, {hx, 2.85f, 2.3f}, {hx + 2.7f, 1.75f, 2.45f}, {hx + 2.6f, 2.1f, -2.8f}, {hx, 3.27f, -2.7f}, {hx, 3.08f, 2.3f}, {hx + 2.7f, 1.95f, 2.45f}, {hx + 2.6f, 2.3f, -2.8f}};
    b.hexa(shed, thatch * .82f);
    for (int i = 0; i < 3; ++i) b.cylinder({hx + 2.45f, -1.f, -2.5f + 2.3f * float(i)}, {hx + 2.38f + .1f * chance(i), 2.12f - .12f * float(i), -2.5f + 2.3f * float(i)}, .13f, .11f, 5, timber);
    for (int row = 0; row < 4; ++row)
        for (int i = 0; i < 6 - row % 2; ++i)
            b.cylinder({hx + .35f, .2f + .30f * float(row), -2.2f + .38f * float(i) + .19f * float(row % 2)}, {hx + 1.45f + .2f * chance(row * 9 + i), .2f + .30f * float(row), -2.2f + .38f * float(i) + .19f * float(row % 2)}, .17f, .16f, 6, (i + row) % 3 ? plank * .9f : timber * 1.2f);
    b.cylinder({hx + 1.2f, 0, 1.3f}, {hx + 1.2f, .55f, 1.3f}, .34f, .32f, 7, timber * 1.2f); // Hackklotz mit Axt
    b.cylinder({hx + 1.15f, .5f, 1.25f}, {hx + 1.75f, 1.15f, 1.5f}, .035f, .03f, 4, plank);
    b.box({hx + 1.16f, .6f, 1.27f}, {.05f, .14f, .1f}, iron);
    for (int i = 0; i < 8; ++i) b.box({-hx - .75f, .22f + .3f * float(i), 2.9f - .42f * float(i)}, {.55f + .06f * chance(i * 3), .05f, .22f}, plank * (.8f + .3f * chance(i * 7)));
    for (const float x : {-hx - 1.3f, -hx - .25f}) b.cylinder({x, -.3f, 3.2f}, {x, 2.5f, -.55f}, .1f, .1f, 4, timber);
    b.box({-hx - .8f, 2.55f, -1.2f}, {.72f, .07f, .85f}, plank * .9f);
    for (const float z : {-1.95f, -.45f}) b.cylinder({-hx - 1.4f, -1.4f, z}, {-hx - 1.42f, 3.6f, z + .06f}, .1f, .08f, 5, timber);
    b.cylinder({-hx - 1.42f, 3.5f, -2.f}, {-hx - 1.42f, 3.42f, -.35f}, .06f, .06f, 4, timber);
    b.cylinder({-hx - 1.42f, 3.42f, -.4f}, {-hx - 1.36f, 1.2f, 3.1f}, .055f, .055f, 4, timber);
    b.box({-hx - .28f, 3.55f, -1.2f}, {.05f, .95f, .5f}, timber);
    b.box({-hx - .33f, 3.52f, -1.2f}, {.05f, .85f, .4f}, plank * 1.15f);

    // Mehlsäcke, Mühlstein, Fass und Handkarrenrad vor der Wand
    for (int i = 0; i < 6; ++i) {
        const float x = .75f + .62f * float(i % 3) + (i > 2 ? .3f : 0.f), y = i > 2 ? .58f : 0.f, z = front + .5f + .12f * float(i % 2);
        if (i == 5) break;
        b.cylinder({x, y, z}, {x + .04f, y + .5f, z}, .30f, .33f, 7, white * (.84f + .1f * chance(i)));
        b.cylinder({x + .04f, y + .5f, z}, {x + .08f, y + .74f, z}, .33f, .07f, 7, white * .88f);
    }
    b.cylinder({3.75f, .66f, front + .05f}, {3.8f, .76f, front + .32f}, .76f, .76f, 14, cobble * 1.25f);
    b.cylinder({3.77f, .68f, front + .08f}, {3.83f, .79f, front + .37f}, .14f, .14f, 6, dark);
    for (int i = 0; i < 6; ++i) { const float a = 1.0472f * float(i); b.box({3.81f + .42f * std::cos(a), .74f + .42f * std::sin(a), front + .34f}, {.05f + .16f * std::abs(std::cos(a)), .05f + .16f * std::abs(std::sin(a)), .015f}, cobble * .7f); }
    b.cylinder({-3.4f, 0, front + .45f}, {-3.4f, .5f, front + .45f}, .34f, .42f, 9, plank * .9f);
    b.cylinder({-3.4f, .5f, front + .45f}, {-3.4f, 1.f, front + .45f}, .42f, .34f, 9, plank * .9f);
    for (const float y : {.22f, .76f}) b.cylinder({-3.4f, y, front + .45f}, {-3.4f, y + .07f, front + .45f}, .42f, .42f, 9, iron);

    // Wasserseite: Wellenbaum, Bock, Steg mit Geländer und Schütz
    b.cylinder({0, wheelHeight, -hz + .1f}, {.06f, wheelHeight - .05f, wheelSide - 1.3f}, .23f, .19f, 8, timber);
    b.box({0, wheelHeight, -hz - .28f}, {.46f, .46f, .16f}, timber);
    for (const float x : {-1.f, 1.f}) b.cylinder({x * 1.3f, -3.f, wheelSide - 1.15f}, {x * .1f, wheelHeight + .2f, wheelSide - 1.15f}, .16f, .13f, 6, timber);
    b.cylinder({-.75f, wheelHeight - .42f, wheelSide - 1.15f}, {.8f, wheelHeight - .32f, wheelSide - 1.15f}, .12f, .12f, 5, timber);
    for (int i = 0; i < 7; ++i) b.box({3.f + .06f * chance(i), .52f, -hz - .5f - .34f * float(i)}, {.62f + .08f * chance(i * 3), .05f, .15f}, plank * (.75f + .3f * chance(i * 5)));
    for (const float z : {-hz - .5f, -hz - 2.6f}) for (const float x : {2.5f, 3.55f}) b.cylinder({x, -3.f, z}, {x + .04f, x > 3.f ? 1.55f : .55f, z}, .09f, .08f, 5, timber);
    b.cylinder({3.58f, 1.5f, -hz - .4f}, {3.6f, 1.38f, -hz - 2.7f}, .055f, .055f, 4, timber);
    for (const float e : {-1.f, 1.f}) b.cylinder({-3.9f, -3.f, wheelSide + 1.f * e}, {-3.86f, 1.25f, wheelSide + 1.f * e}, .13f, .11f, 5, timber);
    b.cylinder({-3.88f, 1.1f, wheelSide - 1.2f}, {-3.88f, 1.2f, wheelSide + 1.2f}, .11f, .11f, 5, timber);
    for (int i = 0; i < 4; ++i) b.box({-3.9f, -.05f, wheelSide - .66f + .44f * float(i)}, {.05f, .58f, .2f}, plank * (.55f + .2f * chance(i)));
    b.cylinder({-3.9f, .5f, wheelSide}, {-3.87f, 1.75f, wheelSide}, .06f, .05f, 4, timber);

    // Und nun das Alter: Alles über dem Sockel lehnt sich zum Wasser hin, verdreht sich etwas und wölbt sich
    auto& v = b.data.vertices;
    for (std::size_t i = 0; i < v.size(); i += fuhgl::render::MeshData::kFloatsPerVertex) {
        const float up = std::max(0.f, v[i + 1] - floor), x = v[i], z = v[i + 2];
        if (up <= 0.f) continue;
        const float turn = .012f * up;
        v[i] = x + z * turn + .055f * up + .05f * std::sin(1.3f * v[i + 1]);
        v[i + 2] = z - x * turn - .035f * up + .06f * std::sin(.9f * x + v[i + 1]);
        v[i + 1] += .05f * std::sin(.8f * x + .4f) + .025f * x * std::min(1.f, up); // eine Ecke hat sich gesetzt
    }
    return std::move(b.data);
}

/// Das Mühlrad allein, ein wenig windschief. Eine Schaufel weiter sieht es wieder gleich aus: acht Bilder genügen.
inline Frames millWheelFrames(int count = 8) {
    constexpr int blades = 12;
    constexpr float step = 6.2831853f / float(blades);
    const Vec3 foam{.90f, .96f, 1.f};
    Frames frames;
    for (int k = 0; k < count; ++k) {
        Builder b;
        const float turn = step * float(k) / float(count);
        const auto at = [&](float angle, float radius, float side) {
            const float y = -radius * std::cos(angle);
            return Vec3{radius * std::sin(angle), wheelHeight + y, wheelSide + side + .045f * y};
        };
        for (int i = 0; i < blades; ++i) {
            const float a = turn + step * float(i);
            for (const float side : {-.55f, .55f}) {
                const float in = wheelRadius - .54f, out = wheelRadius - .2f;
                const Vec3 rim[8] = {at(a, in, side - .07f), at(a + step, in, side - .07f), at(a + step, out, side - .07f), at(a, out, side - .07f),
                                     at(a, in, side + .07f), at(a + step, in, side + .07f), at(a + step, out, side + .07f), at(a, out, side + .07f)};
                b.hexa(rim, plank * .85f);
                const Vec3 joint[8] = {at(a - .05f, in - .05f, side - .1f), at(a + .05f, in - .05f, side - .1f), at(a + .05f, out + .03f, side - .1f), at(a - .05f, out + .03f, side - .1f),
                                       at(a - .05f, in - .05f, side + .1f), at(a + .05f, in - .05f, side + .1f), at(a + .05f, out + .03f, side + .1f), at(a - .05f, out + .03f, side + .1f)};
                b.hexa(joint, timber); // Lasche über dem Stoß
                if (i % 2 == 0) b.cylinder(at(a, .1f, side), at(a, wheelRadius - .42f, side), .10f, .08f, 5, timber);
            }
            const float w = .035f, under = std::cos(a);
            const Vec3 blade[8] = {at(a - w, wheelRadius - .66f, -.68f), at(a + w, wheelRadius - .66f, -.68f), at(a + w, wheelRadius + .04f, -.68f), at(a - w, wheelRadius + .04f, -.68f),
                                   at(a - w, wheelRadius - .66f, .68f), at(a + w, wheelRadius - .66f, .68f), at(a + w, wheelRadius + .04f, .68f), at(a - w, wheelRadius + .04f, .68f)};
            b.hexa(blade, under > .2f ? timber * .85f : plank);
            if (std::sin(a) > .1f && under > -.35f && under < .85f) // Tropfen von den nassen Schaufeln
                for (int n = 0; n < 3; ++n) b.box(at(a, wheelRadius - .1f, -.45f + .42f * float(n)) - Vec3{0, .3f + .12f * float((k + i + n) % 3), 0}, {.03f, .09f, .03f}, foam);
        }
        for (const float side : {-.72f, .72f}) b.cylinder(at(0, 0, side - .1f), at(0, 0, side + .1f), .36f, .36f, 8, iron);
        for (int n = 0; n < 11; ++n) { // Gischt hinter dem Rad, bei jedem Bild anders
            const float t = float((n * 5 + k * 3) % 8) / 8.f;
            b.box({.5f + 2.1f * t, -.62f + .34f * std::sin(3.14f * t) + .05f * float(n % 3), wheelSide - .6f + .12f * float(n)}, Vec3{.13f, .06f, .1f} * (1.1f - .6f * t), foam);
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
