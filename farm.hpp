// Mittelalterliche Landwirtschaft als Kulisse: Höfe, Ställe, Vieh, Geräte. Die Level nennen sie in
// world.landscape.scenery, verteilt von tools/farmland.py. Alles steht mit der Vorderseite nach +Z.
#pragma once

#include "lighten.hpp"
#include "npcdetail.hpp"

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
    static constexpr float over = .75f, rx = hx + .85f, thick = .36f;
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

/// Weich schattiertes Netz aus Ringen (gleich viele Punkte je Ring; `open`: Bögen, die nicht zusammenlaufen); Normalen aus den Nachbarn.
inline void rings(Builder& b, const std::vector<std::vector<Vec3>>& ring, const std::vector<Vec3>& colour, bool open = false) {
    const int rows = int(ring.size()), sides = int(ring[0].size());
    const unsigned first = unsigned(b.data.vertexCount());
    for (int r = 0; r < rows; ++r)
        for (int i = 0; i < sides; ++i) {
            const Vec3 along = ring[std::size_t(std::min(r + 1, rows - 1))][std::size_t(i)] - ring[std::size_t(std::max(r - 1, 0))][std::size_t(i)];
            const Vec3 round = ring[std::size_t(r)][std::size_t(open ? std::min(i + 1, sides - 1) : (i + 1) % sides)] - ring[std::size_t(r)][std::size_t(open ? std::max(i - 1, 0) : (i + sides - 1) % sides)];
            const Vec3 n = cross(along, round);
            b.vertex(ring[std::size_t(r)][std::size_t(i)], n * (1.f / std::max(1e-5f, length(n))), colour[std::size_t(r)] * (.93f + .14f * chance(r * 31 + i)), 0, 0);
        }
    for (int r = 0; r + 1 < rows; ++r)
        for (int i = 0; i < sides - (open ? 1 : 0); ++i) {
            const unsigned a = first + unsigned(r * sides + i), c = first + unsigned(r * sides + (i + 1) % sides), up = unsigned(sides);
            for (const unsigned k : {a, a + up, c, c, a + up, c + up}) b.data.indices.push_back(k);
        }
}

/// Drehkörper mit Beulen, unten nach oben: Höhe und Radius je Ring; `lean` neigt ihn.
inline void lathe(Builder& b, const Vec3& foot, const std::vector<std::array<float, 2>>& profile, int sides, float bump, int seed, const std::vector<Vec3>& colour, const Vec3& lean = {0, 0, 0}) {
    std::vector<std::vector<Vec3>> all;
    for (std::size_t r = 0; r < profile.size(); ++r) {
        all.emplace_back();
        for (int i = 0; i < sides; ++i) {
            const float a = 6.2831853f * float(i) / float(sides), w = profile[r][1] * (1.f + bump * (chance(seed + int(r) * 17 + i * 3) - .5f));
            all.back().push_back(foot + lean * profile[r][0] + Vec3{w * std::cos(a), profile[r][0] + profile[r][1] * bump * .3f * (chance(seed + int(r) * 5 + i * 11) - .5f), w * std::sin(a)});
        }
    }
    rings(b, all, colour);
}

/// Ein Blatt, von beiden Seiten sichtbar, vier Dreiecke. `light` ist die Richtung, aus der es sein Licht nimmt.
inline void blade(Builder& b, const Vec3& foot, const Vec3& along, const Vec3& across, const Vec3& light, const Vec3& colour) {
    const unsigned v = unsigned(b.data.vertexCount());
    const Vec3 n = light * (1.f / std::max(1e-5f, length(light)));
    b.vertex(foot, n, colour * .72f, 0, 0);
    b.vertex(foot + along * .5f + across, n, colour, 0, 0);
    b.vertex(foot + along, n, colour * 1.12f, 0, 0);
    b.vertex(foot + along * .5f - across, n, colour, 0, 0);
    for (const unsigned k : {0u, 1u, 2u, 0u, 2u, 3u, 0u, 2u, 1u, 0u, 3u, 2u}) b.data.indices.push_back(v + k);
}

/// Laub auf einer Krone aus Kugeln: Blätter stehen aus der Oberfläche und brechen den glatten Umriss.
inline void foliage(Builder& b, const std::vector<std::array<Vec3, 2>>& balls, int count, float size, int seed, const Vec3& colour, const Vec3& second, float share) {
    for (int i = 0, tries = 0; i < count && tries < count * 4; ++tries) {
        const auto& [centre, radii] = balls[std::size_t(chance(seed + tries * 7) * .999f * float(balls.size()))];
        const float a = 6.2831853f * chance(seed + tries * 13), up = 1.9f * chance(seed + tries * 17) - .9f, w = std::sqrt(1.f - up * up);
        const Vec3 out{w * std::cos(a), up, w * std::sin(a)}, at = centre + Vec3{out.x * radii.x, out.y * radii.y, out.z * radii.z} * .97f;
        if (std::any_of(balls.begin(), balls.end(), [&](const auto& other) { // steckt in einer anderen Kugel
                const Vec3 d = at - other[0];
                return d.x * d.x / (other[1].x * other[1].x) + d.y * d.y / (other[1].y * other[1].y) + d.z * d.z / (other[1].z * other[1].z) < .8f; })) continue;
        const float turn = 6.2831853f * chance(seed + tries * 23), long_ = size * (.75f + .6f * chance(seed + tries * 29));
        const Vec3 side{-out.z, 0, out.x}, high = cross(out, side), dir = side * std::cos(turn) + high * std::sin(turn);
        const Vec3 along = out * .62f + dir * .8f, across = cross(out, dir);
        blade(b, at, along * long_, across * (long_ * .36f), out + Vec3{0, .35f, 0}, chance(seed + tries * 31) < share ? second : colour * (.8f + .45f * chance(seed + tries * 37)));
        ++i;
    }
}

/// Halme, die aus Heu oder Stroh stehen.
inline void wisp(Builder& b, const Vec3& at, const Vec3& out, float size, int seed, const Vec3& colour = hay) {
    const Vec3 tip = at + out * size + Vec3{size * .5f * (chance(seed) - .5f), -size * .5f * chance(seed + 3), size * .5f * (chance(seed + 5) - .5f)};
    b.cylinder(at - out * .08f, tip, size * .2f, .008f, 3, colour * (.78f + .4f * chance(seed + 9)));
}

/// Rundholz mit leichtem Knick, wie gewachsen.
inline void stick(Builder& b, const Vec3& from, const Vec3& to, float r0, float r1, int seed, const Vec3& colour, int sides = 5) {
    const float far = .05f * length(to - from);
    const Vec3 mid = (from + to) * .5f + Vec3{far * (chance(seed) - .5f), far * (chance(seed + 1) - .5f), far * (chance(seed + 2) - .5f)};
    b.cylinder(from, mid, r0, (r0 + r1) * .5f, sides, colour);
    b.cylinder(mid, to, (r0 + r1) * .5f, r1, sides, colour * .95f);
}
const Vec3 bark{.33f, .21f, .11f};

/// Heuhaufen um eine Stange, in Schichten gesetzt und etwas verrutscht; dazu Heugabel und Bindeseil mit Steinen.
inline fuhgl::render::MeshData haystack() {
    Builder b;
    const Vec3 lean{.05f, 0, -.03f};
    lathe(b, {0, -.3f, 0}, {{0, 1.75f}, {.35f, 2.02f}, {.8f, 2.08f}, {1.25f, 1.92f}, {1.32f, 2.02f}, {1.75f, 1.82f}, {2.2f, 1.45f}, {2.27f, 1.53f}, {2.75f, 1.12f}, {3.15f, .72f}, {3.2f, .78f}, {3.6f, .36f}, {3.95f, .09f}}, 16, .13f, 40,
          {hay * .66f, hay * .84f, hay * .95f, hay * .7f, hay * .9f, hay * 1.02f, hay * .74f, hay * .94f, hay * 1.05f, hay * .78f, hay * .98f, hay * 1.08f, hay}, lean);
    stick(b, {.14f, 3.1f, -.1f}, {.26f, 4.25f, -.16f}, .06f, .045f, 3, bark);
    for (int i = 0; i < 66; ++i) { // Halme an den Kanten der Schichten und am Boden
        const float a = 2.399f * float(i), ring[4][2] = {{.02f, 2.f}, {1.f, 1.98f}, {1.95f, 1.5f}, {2.88f, .76f}};
        const auto& at = ring[i % 7 < 3 ? 0 : i % 7 < 5 ? 1 : i % 7 == 5 ? 2 : 3];
        wisp(b, {lean.x * at[0] + at[1] * std::cos(a), at[0] + .1f * chance(i), lean.z * at[0] + at[1] * std::sin(a)}, {std::cos(a), -.25f, std::sin(a)}, .28f + .26f * chance(i * 3), i * 5);
    }
    for (int i = 0; i < 4; ++i) { // Seile über dem Haufen, Steine halten sie
        const float a = .5f + 1.5708f * float(i);
        const auto on = [&](float y, float r) { return Vec3{lean.x * y + r * std::cos(a), y, lean.z * y + r * std::sin(a)}; };
        const Vec3 line[5] = {on(3.5f, .2f), on(2.88f, .84f), on(1.95f, 1.6f), on(1.f, 2.09f), on(.75f, 2.14f)};
        for (int k = 0; k < 4; ++k) b.cylinder(line[k], line[k + 1], .028f, .028f, 3, {.62f, .52f, .33f});
        wackerstein(b, on(.62f, 2.02f), {-std::sin(a), 0, std::cos(a)}, {0, 1, 0}, {std::cos(a), 0, std::sin(a)}, .17f, .15f, .2f, 60 + i, rock * .8f);
    }
    stick(b, {1.1f, .0f, 2.45f}, {.55f, 1.75f, 1.75f}, .035f, .03f, 8, board); // Heugabel
    b.cylinder({.36f, 1.72f, 1.62f}, {.72f, 1.8f, 1.72f}, .025f, .025f, 4, iron);
    for (const float x : {.38f, .54f, .7f}) b.cylinder({x, 1.76f + .2f * (x - .38f), 1.62f + .28f * (x - .36f)}, {x - .16f, 2.22f, 1.5f + .28f * (x - .36f)}, .018f, .008f, 3, iron);
    return std::move(b.data);
}

/// Speichenrad: Felgen aus einzelnen Hölzern, Eisenreif, Nabe.
inline void wheel(Builder& b, float x, float z, float r) {
    const auto at = [&](float a, float far, float side) { return Vec3{x + side, r + far * std::sin(a), z + far * std::cos(a)}; };
    constexpr int parts = 10;
    for (int i = 0; i < parts; ++i) {
        const float a = 6.2831853f * float(i) / parts, c = 6.2831853f * float(i + 1) / parts;
        const Vec3 wood[8] = {at(a, r * .82f, -.055f), at(c, r * .82f, -.055f), at(c, r * .82f, .055f), at(a, r * .82f, .055f), at(a, r * .96f, -.055f), at(c, r * .96f, -.055f), at(c, r * .96f, .055f), at(a, r * .96f, .055f)};
        b.hexa(wood, beam * (i % 2 ? 1.f : 1.25f));
        b.quadOut(at(a, r, -.05f), at(c, r, -.05f), at(c, r, .05f), at(a, r, .05f), iron, {x, r, z});
        for (const float s : {-.05f, .05f}) b.quadOut(at(a, r * .955f, s), at(c, r * .955f, s), at(c, r, s), at(a, r, s), iron * 1.2f, {x - s, r, z});
        if (i % 2 == 0) b.cylinder(at(a + .1f, .06f, 0), at(a + .1f, r * .86f, 0), .042f, .03f, 3, board * .9f);
    }
    b.cylinder({x - .15f, r, z}, {x + .15f, r, z}, .1f, .1f, 6, timber);
    for (const float s : {-.13f, .13f}) b.cylinder({x + s - .02f, r, z}, {x + s + .02f, r, z}, .115f, .115f, 6, iron);
}
/// Heuwagen mit schiefen Leitern, hoch beladen und mit einem Seil gebunden, Deichsel nach +Z.
inline fuhgl::render::MeshData cart() {
    Builder b;
    for (const float x : {-1.05f, 1.05f}) { wheel(b, x, -1.2f, .62f); wheel(b, x, 1.2f, .52f); }
    for (const float z : {-1.2f, 1.2f}) b.cylinder({-1.1f, z < 0 ? .62f : .52f, z}, {1.1f, z < 0 ? .62f : .52f, z}, .06f, .06f, 6, timber);
    for (const float z : {-1.2f, 1.2f}) b.box({0, .8f, z}, {.6f, .12f, .09f}, timber);
    for (int i = 0; i < 5; ++i) b.box({-.64f + .32f * float(i), .95f + .012f * float(i % 2), .06f * (chance(i) - .5f)}, {.148f, .03f, 2.06f + .08f * chance(i + 9)}, board * (.8f + .3f * chance(i * 3))); // Bodenbretter
    for (const float s : {-1.f, 1.f}) {
        for (int i = 0; i < 8; ++i) { const float z = -2.f + .57f * float(i); stick(b, {s * .8f, .93f, z}, {s * (1.27f + .06f * chance(i)), 2.02f + .14f * chance(i * 5), z + .1f * (chance(i * 7) - .5f)}, .042f, .032f, i + 20, board * (.85f + .25f * chance(i * 11)), 3); }
        for (const float t : {.12f, .52f, .97f}) stick(b, {s * (.81f + .46f * t), .95f + 1.05f * t, -2.2f}, {s * (.81f + .46f * t), .97f + 1.05f * t, 2.22f}, .052f, .045f, int(t * 90) + 4, timber);
    }
    const auto load = [](float z, float up) { // Umriss der Ladung: unten schmal, oben gewölbt
        const float end = 1.f - std::pow(std::fabs(z) / 2.35f, 4.f) * .55f, a = 3.1415927f * up;
        return Vec3{1.16f * end * std::cos(a) * (.72f + .28f * std::sin(a) + .1f), 1.02f + 1.95f * end * std::sin(a) * (.75f + .25f * std::sin(a)), z};
    };
    std::vector<std::vector<Vec3>> all;
    std::vector<Vec3> tones;
    for (int r = 0; r <= 9; ++r) {
        all.emplace_back();
        const float z = -2.15f + .478f * float(r), small = r == 0 || r == 9 ? .55f : 1.f;
        for (int i = 0; i <= 11; ++i) {
            const Vec3 p = load(z, float(i) / 11.f);
            const float bump = .16f;
            all.back().push_back({p.x * small + bump * (chance(r * 13 + i * 3) - .5f), 1.02f + (p.y - 1.02f) * small + (i % 11 ? bump * (chance(r * 7 + i * 5) - .5f) : 0.f), z + (small < 1.f ? 0.f : bump * (chance(r * 3 + i * 17) - .5f))});
        }
        tones.push_back(hay * (.82f + .22f * chance(r * 41)));
    }
    std::reverse(all.begin(), all.end());
    rings(b, all, tones);
    for (const float s : {-1.f, 1.f}) { // vorn und hinten zu
        auto& ring = s < 0 ? all.back() : all.front();
        const Vec3 mid{0, 1.6f, s * 2.32f};
        for (std::size_t i = 0; i + 1 < ring.size(); ++i) b.quadOut(ring[i], ring[i + 1], mid, mid, hay * (.74f + .2f * chance(int(i) * 3)), {0, 1.5f, 0});
    }
    for (int i = 0; i < 30; ++i) {
        const float z = -2.f + 4.f * chance(i * 3), up = .04f + .92f * chance(i * 7);
        const Vec3 p = load(z, up);
        const float a = 3.1415927f * up;
        wisp(b, p, {std::cos(a), .6f * std::sin(a), .3f * (chance(i) - .5f)}, .2f + .26f * chance(i * 11), i * 7 + 2);
    }
    for (const float z : {-.95f, .85f}) // Seile
        for (int i = 0; i < 8; ++i) b.cylinder(load(z, .04f + .115f * float(i)) * 1.f + Vec3{0, .05f, 0}, load(z, .155f + .115f * float(i)) + Vec3{0, .05f, 0}, .028f, .028f, 3, {.62f, .52f, .33f});
    stick(b, {.35f, 2.5f, -.2f}, {.95f, 3.95f, -.75f}, .032f, .03f, 77, board); // steckt noch in der Ladung
    stick(b, {0, .72f, 1.6f}, {.05f, .32f, 4.45f}, .08f, .055f, 5, timber, 6);
    stick(b, {-.62f, .42f, 4.1f}, {.68f, .44f, 4.12f}, .05f, .045f, 6, timber);
    for (const float x : {-.55f, .58f}) b.cylinder({x, .44f, 4.11f}, {x * .2f, .5f, 2.9f}, .018f, .018f, 3, iron);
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

/// Bauerngarten: geflochtener Weidenzaun, Hügelbeete mit Kohl, Bohnen, Kürbis und Blumen, Trittsteine, Bienenkörbe.
inline fuhgl::render::MeshData garden() {
    Builder b;
    int id = 0;
    const auto wattle = [&](Vec3 from, Vec3 to) { // Pfähle, dazwischen Ruten, abwechselnd vorn und hinten herum
        const float far = length(to - from);
        const int parts = std::max(1, int(far / .82f + .5f));
        const Vec3 way = (to - from) * (1.f / far), side{-way.z, 0, way.x};
        std::vector<Vec3> foot, top;
        for (int i = 0; i <= parts; ++i, ++id) {
            foot.push_back(from + way * (far * float(i) / float(parts)));
            top.push_back(foot.back() + Vec3{.12f * (chance(id) - .5f), .84f + .26f * chance(id * 3), .12f * (chance(id * 5) - .5f)});
            b.cylinder(foot.back() + Vec3{0, -.45f, 0}, top.back(), .055f, .04f, 5, bark * (.85f + .3f * chance(id * 7)));
        }
        for (int row = 0; row < 4; ++row)
            for (int i = 0; i < parts; ++i) {
                const float up = .12f + .18f * float(row), s = (i + row) % 2 ? .055f : -.055f;
                const auto on = [&](int k, float shift) { const float t = up / (top[std::size_t(k)].y); return foot[std::size_t(k)] * (1.f - t) + top[std::size_t(k)] * t + side * shift + Vec3{0, .035f * (chance(k * 9 + row * 5 + id) - .5f), 0}; };
                b.cylinder(on(i, s), on(i + 1, -s), .042f, .038f, 3, Vec3{.45f, .30f, .16f} * (.72f + .5f * chance(id * 3 + row * 7 + i)));
            }
    };
    wattle({-4.f, 0, -3.f}, {4.f, 0, -3.f});
    wattle({4.f, 0, -3.f}, {4.f, 0, 3.f});
    wattle({-4.f, 0, 3.f}, {-4.f, 0, -3.f});
    wattle({-4.f, 0, 3.f}, {-1.05f, 0, 3.f});
    wattle({1.05f, 0, 3.f}, {4.f, 0, 3.f});
    for (int i = 0; i < 4; ++i) b.box({-1.f - .06f * float(i), .5f - .012f * float(i), 3.16f + .27f * float(i)}, {.03f, .36f + .03f * chance(i), .11f}, board * (.75f + .3f * chance(i * 5))); // Pforte, steht offen
    for (const float y : {.3f, .68f}) b.box({-1.06f, y, 3.58f}, {.03f, .04f, .54f}, timber);
    for (int i = 0; i < 9; ++i) // Trittsteine
        wackerstein(b, {-.15f + .24f * (chance(i * 3) - .5f), .0f, 3.5f - .7f * float(i)}, {1, 0, 0}, {0, 0, -1}, {0, 1, 0}, .3f + .08f * chance(i), .22f + .05f * chance(i * 5), .05f, 200 + i, rock * (.72f + .2f * chance(i * 7)));
    const float beds[4] = {-3.05f, -1.4f, 1.2f, 2.85f};
    for (int bed = 0; bed < 4; ++bed) { // gewölbte Erde, von Knüppeln gehalten
        const float x = beds[bed], front = bed == 3 ? .7f : 1.9f;
        std::vector<std::vector<Vec3>> mound;
        std::vector<Vec3> tones;
        const int rows = 8;
        for (int r = 0; r <= rows; ++r) {
            mound.emplace_back();
            const float z = -2.55f + (front + 2.55f) * float(r) / rows, end = r == 0 || r == rows ? .5f : 1.f;
            for (int i = 0; i <= 7; ++i) {
                const float t = -1.f + 2.f * float(i) / 7.f;
                mound.back().push_back({x + .6f * t, (i % 7 ? .12f + .19f * end * (1.f - t * t) + .06f * chance(r * 9 + i * 5 + bed) : -.05f), z + (r % rows ? .08f * (chance(r * 3 + i + bed * 9) - .5f) : 0.f)});
            }
            tones.push_back(soil * (.85f + .4f * chance(r * 7 + bed)));
        }
        rings(b, mound, tones);
        for (const float s : {-1.f, 1.f}) stick(b, {x + s * .64f, .05f, -2.6f}, {x + s * .64f, .06f, front + .05f}, .06f, .055f, bed * 9 + int(s) + 3, bark * 1.1f);
        for (const float z : {-2.58f, front + .03f}) stick(b, {x - .62f, .06f, z}, {x + .62f, .05f, z}, .055f, .05f, bed * 7 + int(z) + 31, bark * 1.2f);
        const auto ground = [&](float sx) { return .16f + .19f * (1.f - sx * sx / .36f); };
        const Vec3 kohl{.40f, .60f, .34f}, rot{.46f, .24f, .44f};
        if (bed == 0) // Kohl und Rotkohl: Blattrosetten um einen Kopf
            for (int i = 0; i < 12; ++i) {
                const Vec3 at{x + (i % 2 ? .28f : -.28f), ground(.28f) - .03f, -2.25f + .36f * float(i / 2) * 2.f};
                const Vec3 tone = i / 2 % 2 ? rot : kohl;
                lathe(b, at, {{0.f, .06f}, {.07f, .13f}, {.16f, .12f}, {.215f, .02f}}, 7, .1f, i * 9, {tone * .7f, tone, tone * 1.15f, tone * 1.25f});
                for (int k = 0; k < 8; ++k) {
                    const float a = .785f * float(k) + float(i), up = k % 2 ? .16f : .08f;
                    blade(b, at + Vec3{.05f * std::cos(a), .02f, .05f * std::sin(a)}, {.25f * std::cos(a), up, .25f * std::sin(a)}, {-.1f * std::sin(a), .02f, .1f * std::cos(a)}, {.4f * std::cos(a), 1.f, .4f * std::sin(a)}, tone * (.8f + .3f * chance(k + i * 3)));
                }
            }
        else if (bed == 1) // Bohnen an Stangen
            for (int i = 0; i < 4; ++i) {
                const Vec3 at{x, .16f, -2.f + 1.12f * float(i)}, peak = at + Vec3{.05f * (chance(i) - .5f), 1.75f + .2f * chance(i * 3), 0};
                for (int k = 0; k < 3; ++k) {
                    const float a = 2.0944f * float(k) + .5f * float(i);
                    const Vec3 foot = at + Vec3{.38f * std::cos(a), -.05f, .38f * std::sin(a)}, end = peak + (peak - foot) * .12f;
                    b.cylinder(foot, end, .022f, .016f, 4, board * .85f);
                    for (int l = 0; l < 11; ++l) {
                        const float t = .06f + .078f * float(l), w = 2.4f * float(l) + float(k);
                        const Vec3 out{std::cos(w), .15f, std::sin(w)}, p = foot + (end - foot) * t;
                        blade(b, p, out * (.21f - .05f * t), {-.075f * std::sin(w), .02f, .075f * std::cos(w)}, out + Vec3{0, .9f, 0}, leaf * (.72f + .4f * chance(l * 5 + k + i * 7)));
                        if (l % 4 == 2) b.cylinder(p, p + out * .06f + Vec3{0, -.2f, 0}, .014f, .01f, 3, leaf * 1.25f);
                        if (l % 5 == 4) b.box(p + out * .1f, {.025f, .025f, .025f}, red);
                    }
                }
            }
        else if (bed == 2) { // Kürbisse zwischen großen Blättern
            for (int i = 0; i < 4; ++i) {
                const Vec3 at{x + .22f * (chance(i * 5) - .5f), ground(.1f) - .05f, -2.05f + 1.06f * float(i)}, orange{.92f, .46f, .10f};
                const float big = .8f + .5f * chance(i * 3);
                std::vector<std::vector<Vec3>> gourd;
                const float shape[5][2] = {{0, .07f}, {.05f, .19f}, {.15f, .24f}, {.25f, .17f}, {.26f, .03f}};
                for (const auto& p : shape) { gourd.emplace_back(); for (int k = 0; k < 14; ++k) { const float a = .4488f * float(k), w = p[1] * big * (k % 2 ? 1.f : .86f); gourd.back().push_back(at + Vec3{w * std::cos(a), p[0] * big, w * std::sin(a)}); } }
                rings(b, gourd, {orange * .7f, orange * .9f, orange, orange * 1.05f, orange * .8f});
                b.cylinder(at + Vec3{0, .24f * big, 0}, at + Vec3{.05f, .36f * big, .02f}, .03f, .02f, 4, leaf * .7f);
            }
            for (int i = 0; i < 26; ++i) {
                const float a = 2.4f * float(i);
                const Vec3 at{x + .9f * (chance(i * 7) - .5f), .16f, -2.3f + 3.9f * chance(i * 11)}, tip = at + Vec3{.05f * std::cos(a), .16f + .12f * chance(i), .05f * std::sin(a)};
                b.cylinder(at, tip, .012f, .01f, 3, leaf * .8f);
                blade(b, tip - Vec3{.13f * std::cos(a), 0, .13f * std::sin(a)}, {.3f * std::cos(a), .03f, .3f * std::sin(a)}, {-.13f * std::sin(a), .03f, .13f * std::cos(a)}, {0, 1, 0}, Vec3{.30f, .52f, .15f} * (.8f + .4f * chance(i * 3)));
            }
        } else // Sonnenblumen und Lavendel
            for (int i = 0; i < 13; ++i) {
                const Vec3 at{x + (i % 2 ? .27f : -.27f), .15f, -2.35f + .24f * float(i)};
                if (i % 4 == 1) {
                    const Vec3 head = at + Vec3{.1f, 1.35f + .4f * chance(i), .12f}, gold{.98f, .74f, .16f};
                    stick(b, at, head, .028f, .02f, i, leaf * .8f, 4);
                    b.cylinder(head, head + Vec3{.03f, .02f, .05f}, .1f, .085f, 8, {.22f, .12f, .06f});
                    for (int k = 0; k < 10; ++k) { const float a = .6283f * float(k); blade(b, head + Vec3{.08f * std::cos(a), .08f * std::sin(a), .02f}, {.17f * std::cos(a), .17f * std::sin(a), .04f}, {-.045f * std::sin(a), .045f * std::cos(a), 0}, {.2f, .5f, 1.f}, gold * (.9f + .15f * chance(k))); }
                    for (int k = 0; k < 5; ++k) { const float a = 2.4f * float(k); blade(b, at + (head - at) * (.2f + .13f * float(k)), {.25f * std::cos(a), .06f, .25f * std::sin(a)}, {-.08f * std::sin(a), 0, .08f * std::cos(a)}, {0, 1, 0}, leaf * .9f); }
                } else
                    for (int k = 0; k < 6; ++k) {
                        const float a = 1.05f * float(k), tall = .3f + .16f * chance(i * 5 + k);
                        const Vec3 out{.13f * std::cos(a), tall, .13f * std::sin(a)};
                        b.cylinder(at, at + out, .012f, .01f, 3, leaf * .85f);
                        b.cylinder(at + out, at + out * 1.35f, .028f, .012f, 4, i % 3 ? Vec3{.50f, .32f, .70f} : Vec3{.92f, .52f, .60f});
                    }
            }
    }
    b.box({2.85f, .55f, 2.25f}, {1.02f, .035f, .3f}, board); // Bank mit Bienenkörben aus Strohringen
    for (const float x : {2.f, 3.7f}) for (const float z : {2.05f, 2.45f}) stick(b, {x + .08f * (x < 3 ? -1.f : 1.f), -.15f, z}, {x, .54f, z}, .04f, .035f, int(x * 9 + z), timber);
    for (int i = 0; i < 3; ++i) {
        const Vec3 at{2.18f + .67f * float(i), .585f, 2.25f};
        std::vector<std::array<float, 2>> coil;
        std::vector<Vec3> tones;
        for (int k = 0; k <= 5; ++k) {
            const float t = float(k) / 5.f, r = .27f * std::sqrt(std::max(0.f, 1.f - t * t * .97f));
            coil.push_back({.5f * t, r}); tones.push_back(thatch * 1.12f);
            if (k < 5) { coil.push_back({.5f * (t + .1f), r * .88f}); tones.push_back(thatch * .62f); }
        }
        lathe(b, at, coil, 9, .03f, i * 21, tones);
        b.box(at + Vec3{0, .06f, .255f}, {.06f, .04f, .03f}, dark);
        b.cylinder(at + Vec3{0, .5f, 0}, at + Vec3{0, .6f, 0}, .03f, .02f, 5, thatchDark);
    }
    b.cylinder({.75f, 0, 2.45f}, {.75f, .3f, 2.45f}, .13f, .17f, 10, board * .8f); // Eimer und Spaten
    b.cylinder({.75f, .27f, 2.45f}, {.75f, .275f, 2.45f}, .15f, .15f, 10, {.20f, .30f, .40f});
    for (const float y : {.07f, .22f}) b.cylinder({.75f, y, 2.45f}, {.75f, y + .03f, 2.45f}, .15f + .1f * y, .155f + .1f * y, 10, iron);
    stick(b, {-3.55f, .25f, 2.6f}, {-3.72f, 1.35f, 2.9f}, .025f, .022f, 90, board);
    b.box({-3.52f, .14f, 2.55f}, {.1f, .16f, .015f}, iron);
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

/// Obstbaum: knorriger Stamm mit Wurzeln, Krone aus Blättern, dazu Äpfel oder Blüten und eine Stütze unter dem schweren Ast.
inline fuhgl::render::MeshData fruitTree(bool blossom) {
    sc::Sculpt m;
    const Vec3 wood = bark * 1.05f;
    const Vec3 line[5] = {{0, -.4f, 0}, {.1f, .5f, .06f}, {-.06f, 1.15f, .1f}, {.1f, 1.8f, 0}, {.02f, 2.6f, -.05f}};
    const float thick[5] = {.3f, .22f, .19f, .17f, .11f};
    for (int i = 0; i < 4; ++i) m.add(sc::capsule(line[i], line[i + 1], thick[i], thick[i + 1]), wood, 0, .06f);
    for (int i = 0; i < 5; ++i) { const float a = 1.2566f * float(i) + .3f; m.add(sc::capsule({.12f * std::cos(a), .12f, .12f * std::sin(a)}, {.62f * std::cos(a), -.16f, .62f * std::sin(a)}, .13f, .06f), wood * .92f, 0, .08f); }
    const Vec3 tips[5] = {{1.35f, 2.75f, .4f}, {-1.25f, 2.85f, -.35f}, {.35f, 3.1f, 1.25f}, {-.35f, 3.2f, -1.2f}, {.2f, 3.9f, .1f}};
    for (int i = 0; i < 5; ++i) m.add(sc::capsule(line[i < 2 ? 2 : 3], tips[i], .12f, .06f), wood, 0, .05f);
    std::vector<std::array<Vec3, 2>> crown;
    const Vec3 green{.36f, .60f, .17f}, petal{.96f, .78f, .84f}, tone = blossom ? petal * .9f : green * .72f;
    for (int i = 0; i < 11; ++i) {
        const float a = 2.4f * float(i) + .4f, r = i < 2 ? .25f : 1.05f + .35f * chance(i * 3), size = .74f + .3f * chance(i * 7);
        crown.push_back({Vec3{r * std::cos(a), i < 2 ? 3.55f + .55f * float(i) : 2.75f + 1.05f * chance(i * 5), r * std::sin(a)}, Vec3{size, size * .82f, size}});
        m.add(sc::ball(crown.back()[0], crown.back()[1]), tone * (.88f + .24f * chance(i * 11)), 0, .1f);
    }
    Builder b;
    b.append(lighten(m.build(.1f), .004f).mesh);
    if (blossom) foliage(b, crown, 330, .27f, 11, {.98f, .94f, .92f}, {.45f, .66f, .24f}, .22f);
    else foliage(b, crown, 250, .33f, 11, green, Vec3{.55f, .68f, .20f}, .15f);
    for (int i = 0, n = 0; i < 90 && n < (blossom ? 0 : 16); ++i) { // Äpfel hängen am Rand
        const auto& [c, r] = crown[std::size_t(i % 11)];
        const float a = 2.4f * float(i), up = .55f - 1.3f * chance(i * 3), w = std::sqrt(std::max(0.f, 1.f - up * up));
        const Vec3 at = c + Vec3{r.x * w * std::cos(a), r.y * up, r.z * w * std::sin(a)} * 1.04f;
        if (std::any_of(crown.begin(), crown.end(), [&](const auto& o) { const Vec3 d = at - o[0]; return d.x * d.x / (o[1].x * o[1].x) + d.y * d.y / (o[1].y * o[1].y) + d.z * d.z / (o[1].z * o[1].z) < .95f; })) continue;
        const Vec3 skin = n % 4 ? red : Vec3{.92f, .70f, .16f};
        lathe(b, at - Vec3{0, .16f, 0}, {{0, .03f}, {.03f, .1f}, {.1f, .13f}, {.17f, .1f}, {.17f, .02f}}, 7, 0, i, {skin * .7f, skin * .9f, skin, skin * 1.1f, skin * .6f});
        ++n;
    }
    for (int i = 0; i < (blossom ? 26 : 7); ++i) { // Fallobst, gefallene Blüten
        const float a = 2.4f * float(i), r = .8f + 1.3f * chance(i * 13);
        const Vec3 at{r * std::cos(a), .02f, r * std::sin(a)};
        if (blossom) blade(b, at, {.12f * std::cos(a), .02f, .12f * std::sin(a)}, {-.05f * std::sin(a), 0, .05f * std::cos(a)}, {0, 1, 0}, petal);
        else lathe(b, at - Vec3{0, .02f, 0}, {{0, .05f}, {.06f, .12f}, {.13f, .1f}, {.16f, .02f}}, 6, 0, i, {red * .6f, red * .85f, red, red * .7f});
    }
    if (!blossom) { stick(b, {1.75f, -.1f, .75f}, {1.2f, 2.65f, .38f}, .05f, .04f, 14, board * .8f); stick(b, {1.2f, 2.6f, .38f}, {1.3f, 2.85f, .58f}, .035f, .025f, 15, board * .8f, 4); }
    return std::move(b.data);
}

/// Feldhecke, 7 m entlang x: dichtes Laub, unten Äste und Lesesteine, dazwischen Beeren; Art 1 mit jungem Baum.
inline fuhgl::render::MeshData hedge(int kind) {
    sc::Sculpt m;
    Builder b;
    std::vector<std::array<Vec3, 2>> crown;
    const int seed = 100 + 57 * kind;
    const auto vary = [&](int i, float k) { return std::sin(float(i) * k + 1.7f * float(kind) + .6f); };
    const Vec3 green{.25f, .42f, .13f};
    for (int i = 0; i < 9; ++i) {
        const float x = -3.4f + .85f * float(i), size = .72f + .24f * vary(i, 2.3f);
        crown.push_back({Vec3{x, .18f + size * .72f, .3f * vary(i, 1.9f)}, Vec3{size * .92f, size * .95f, size * .82f}});
        crown.push_back({Vec3{x + .3f, .15f + size * 1.3f, .2f * vary(i, 4.1f)}, Vec3{1, 1, 1} * (size * .55f)});
        for (std::size_t k = crown.size() - 2; k < crown.size(); ++k) m.add(sc::ball(crown[k][0], crown[k][1]), green * (.66f + .2f * chance(seed + int(k))), 0, .1f);
        for (int k = 0; k < 2; ++k) stick(b, {x + .4f * float(k) - .2f, -.2f, .3f * vary(i, 1.9f) + .35f * float(2 * k - 1)}, {x + .2f * (chance(i * 3 + k) - .5f), .75f, .3f * vary(i, 1.9f) + .3f * float(2 * k - 1)}, .05f, .03f, seed + i * 5 + k, bark, 4);
    }
    if (kind == 1) {
        m.add(sc::capsule({1.4f, -.2f, 0}, {1.46f, 1.4f, .08f}, .13f, .1f), bark, 0, .05f);
        m.add(sc::capsule({1.46f, 1.4f, .08f}, {1.55f, 2.9f, .05f}, .1f, .06f), bark, 0, .05f);
        for (int i = 0; i < 6; ++i) {
            crown.push_back({Vec3{1.5f + .72f * std::cos(1.05f * float(i)), 3.05f + .5f * vary(i, 2.f), .72f * std::sin(1.05f * float(i))}, Vec3{.76f, .66f, .76f}});
            m.add(sc::ball(crown.back()[0], crown.back()[1]), Vec3{.31f, .50f, .16f} * .74f, 0, .1f);
        }
    }
    b.append(lighten(m.build(.11f), .004f).mesh);
    foliage(b, crown, kind == 1 ? 340 : 280, .29f, seed, green * 1.15f, {.42f, .55f, .18f}, .18f);
    for (int i = 0; i < 34; ++i) { // Hagebutten und weiße Blüten in kleinen Gruppen
        const auto& [c, r] = crown[std::size_t(i / 3 * 5 % 18)];
        const float a = 2.4f * float(i / 3) + .22f * float(i % 3), up = .1f + .25f * float(i % 3) + .2f * chance(i / 3);
        const float w = std::sqrt(std::max(0.f, 1.f - up * up));
        const Vec3 at = c + Vec3{r.x * w * std::cos(a), r.y * up, r.z * w * std::sin(a)} * 1.06f, tone = i / 3 % 3 ? white : red;
        b.cylinder(at - Vec3{0, .05f, 0}, at + Vec3{0, .04f, 0}, .055f, .035f, 5, tone);
    }
    for (int i = 0; i < 7; ++i) // Lesesteine vom Acker
        wackerstein(b, {-3.2f + 1.05f * float(i) + .4f * chance(i), .0f, (i % 2 ? .85f : -.85f)}, {1, 0, 0}, {0, 0, i % 2 ? -1.f : 1.f}, {0, 1, 0}, .16f + .14f * chance(i * 3), .14f + .1f * chance(i * 5), .15f, seed + i, rock * (.7f + .2f * chance(i * 7)));
    return std::move(b.data);
}

/// Kuh, grasend: Der Kopf geht langsam auf und ab. Mit `walking` ein Doppelschritt mit erhobenem Kopf. Blick nach +Z.
inline Frames cow(bool brown, bool walking = false) {
    Frames frames;
    const Vec3 coat = brown ? Vec3{.50f, .30f, .18f} : white, patch = brown ? Vec3{.62f, .42f, .27f} : Vec3{.13f, .10f, .09f}, horn{.90f, .84f, .68f};
    for (int k = 0; k < 10; ++k) {
        const float nod = .5f - .5f * std::cos(.6283185f * float(k)), y = walking ? 1.02f + .05f * nod : .38f + .16f * nod;
        sc::Sculpt m;
        m.add(sc::ball({0, 1.05f, -.1f}, {.44f, .46f, .92f}), coat);
        m.add(sc::ball({0, 1.12f, .62f}, {.37f, .44f, .42f}), coat, 0, .1f);
        m.add(sc::ball({0, 1.10f, -.75f}, {.38f, .39f, .33f}), coat, 0, .035f);
        for (const float s : {-1.f, 1.f}) for (const float z : {-.72f, .58f}) {
            const float step = .6283185f * float(k) + ((s > 0) == (z > 0) ? 0.f : 3.1415927f), reach = walking ? .26f * std::sin(step) : .02f, lift = walking ? .13f * std::max(0.f, std::cos(step)) : 0.f;
            // Vorder- und Hinterbein haben verschiedene Gelenkwinkel; alle Segmente folgen dem Schritt.
            const bool fore = z > 0.f;
            const Vec3 hip{.24f * s, .85f, z};
            const Vec3 knee{.26f * s, .47f + lift * .45f, z + reach * .35f + (fore ? -.04f : .16f)};
            const Vec3 hock{.26f * s, .25f + lift * .8f, z + reach * .7f - (fore ? 0.f : .12f)};
            const Vec3 hoof{.25f * s, .07f + lift, z + reach};
            m.add(sc::capsule(hip, knee, fore ? .13f : .17f, .095f), fore ? coat : patch, 0, .04f);
            m.add(sc::capsule(knee, hock, .092f, .065f), coat, 0, .025f);
            m.add(sc::capsule(hock, hoof, .067f, .061f), coat, 0, .014f);
            // Farbton der Hufe vom schwarzen Fell unterscheidbar halten (Materialatlas).
            m.add(sc::box(hoof + Vec3{0, 0, .025f}, {.155f, .13f, .19f}, .025f), {.20f, .18f, .16f});
        }
        m.add(sc::ball({.3f, 1.2f, -.35f}, {.2f, .26f, .34f}), patch);
        m.add(sc::ball({-.3f, 1.15f, .25f}, {.2f, .24f, .3f}), patch);
        m.add(sc::ball({0, .68f, -.42f}, {.17f, .13f, .19f}), Vec3{.95f, .66f, .60f});
        m.add(sc::capsule({0, 1.15f, .85f}, {0, y + .22f, 1.42f}, .22f, .15f), coat, 0, .06f);
        m.add(sc::capsule({0, y + .2f, 1.42f}, {0, y, 1.72f}, .16f, .11f), patch, 0, .04f);
        m.add(sc::ball({0, y - .05f, 1.78f}, {.16f, .105f, .095f}), Vec3{.93f, .68f, .62f});
        for (const float s : {-1.f, 1.f}) {
            m.add(sc::capsule({.12f * s, y + .34f, 1.38f}, {.3f * s, y + .52f, 1.42f}, .045f, .015f), horn);
            m.add(sc::ball({.24f * s, y + .26f, 1.34f}, {.12f, .045f, .07f}), patch);
        }
        const float tail = .16f * std::sin(1.2566371f * float(k));
        m.add(sc::capsule({0, 1.3f, -.98f}, {tail, .6f, -1.12f}, .04f, .03f), coat);
        m.add(sc::ball({tail, .52f, -1.12f}, {.07f, .13f, .07f}), patch);
        auto mesh = lighten(m.build(.07f), .0015f).mesh;
        Builder detail;
        for (const float side : {-1.f, 1.f}) {
            npcdetail::eye(detail, {.160f * side, y + .24f, 1.46f}, {0, 0, .037f}, {0, .025f, 0}, {side, 0, 0});
            const Vec3 nostril{side * .055f, y - .025f, 1.865f};
            detail.quadOut(nostril + Vec3{-.023f, 0, 0}, nostril + Vec3{0, .013f, 0}, nostril + Vec3{.023f, 0, 0},
                           nostril - Vec3{0, .013f, 0}, npcdetail::pupil, {0, y, 1.7f});
        }
        sc::append(mesh, detail.data);
        frames.push_back(std::move(mesh));
    }
    return frames;
}

/// Drei Schafe, zwei grasen, eines schaut.
inline Frames sheep() {
    Frames frames;
    const Vec3 wool{.96f, .93f, .84f}, face{.20f, .15f, .12f};
    for (int k = 0; k < 12; ++k) {
        sc::Sculpt m;
        Builder detail;
        for (int n = 0; n < 3; ++n) {
            const float a = 2.2f * float(n) + .4f, c = std::cos(a), s = std::sin(a), ph = .5235988f * float(k) + 2.f * float(n);
            const Vec3 at{1.5f * std::cos(2.1f * float(n)), 0, 1.5f * std::sin(2.1f * float(n))};
            const auto p = [&](float x, float y, float z) { return at + Vec3{c * x + s * z, y, c * z - s * x}; };
            for (int i = 0; i < 6; ++i) m.add(sc::ball(p(.13f * (i % 2 ? 1.f : -1.f), .62f + .05f * float(i % 3), -.36f + .15f * float(i)), .27f), wool * (.93f + .07f * float(i % 2)), 0, .06f);
            for (const float x : {-.14f, .14f}) for (const float z : {-.28f, .28f}) {
                m.add(sc::capsule(p(x, .43f, z), p(x, .23f, z + (z < 0.f ? .04f : -.02f)), .078f, .047f), wool, 0, .016f);
                m.add(sc::capsule(p(x, .23f, z + (z < 0.f ? .04f : -.02f)), p(x, .045f, z), .047f, .038f), face);
                m.add(sc::ball(p(x, .045f, z + .018f), {.05f, .042f, .06f}), {.13f, .10f, .08f});
            }
            const float y = n == 0 ? .92f : .32f + .07f * std::sin(ph);
            m.add(sc::capsule(p(0, .74f, .42f), p(0, y, .68f), .14f, .11f), n == 0 ? wool : face, 0, .03f);
            m.add(sc::ball(p(0, y - .02f, .74f), {.11f, .12f, .12f}), face);
            m.add(sc::capsule(p(0, y - .04f, .78f), p(0, y - .105f, .90f), .076f, .055f), face, 0, .01f);
            m.add(sc::ball(p(0, y + .07f, .71f), .09f), wool, 0, .015f);
            for (const float x : {-1.f, 1.f}) {
                m.add(sc::ball(p(.14f * x, y + .07f, .64f), {.09f, .035f, .05f}), face);
                const Vec3 eye = p(.110f * x, y + .012f, .77f);
                npcdetail::eye(detail, eye, p(0, 0, .025f) - at, {0, .016f, 0}, {c * x, 0, -s * x});
            }
        }
        auto mesh = lighten(m.build(.06f), .0015f).mesh;
        sc::append(mesh, detail.data);
        frames.push_back(std::move(mesh));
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
            // Runder Rumpf mit breiter Brust, schmaler Schwanzwurzel und getrenntem Kopf.
            b.cylinder(p(0, .27f, -.24f), p(0, .28f, -.08f), .055f * size, .135f * size, 8, coat, false);
            b.cylinder(p(0, .28f, -.08f), p(0, .29f, .11f), .135f * size, .145f * size, 8, coat, false);
            b.cylinder(p(0, .29f, .11f), p(0, .32f, .23f), .145f * size, .045f * size, 8, coat);
            b.cylinder(p(0, .28f, -.18f), p(0, .46f, -.36f), .09f * size, .03f, 5, n == 0 ? Vec3{.08f, .28f, .20f} : coat * .85f);
            b.cylinder(p(0, .3f, .1f), p(0, .48f - peck, .2f + .4f * peck), .08f * size, .055f * size, 6, coat);
            b.cylinder(p(0, .42f - peck, .23f + .4f * peck), p(0, .50f - peck, .23f + .4f * peck),
                       .061f * size, .047f * size, 7, coat);
            b.cylinder(p(0, .47f - peck, .22f + .4f * peck), p(0, .45f - peck, .32f + .4f * peck), .03f, .008f, 4, Vec3{.98f, .70f, .14f});
            for (int spike = 0; spike < 3; ++spike) {
                const float z = .17f + .026f * float(spike) + .4f * peck;
                b.cylinder(p(0, .50f - peck, z), p(0, .55f - peck + (spike == 1 ? .022f : 0.f), z),
                           .021f * size, .006f * size, 4, red);
            }
            const Vec3 foot{.98f, .70f, .14f};
            for (const float x : {-.06f, .06f}) {
                b.cylinder(p(x, .18f, 0), p(x, .018f, .02f), .013f * size, .012f * size, 4, foot);
                for (float toe : {-.023f, .023f})
                    b.cylinder(p(x, .018f, .02f), p(x + toe, .012f, .075f), .009f * size, .004f * size, 3, foot, false);
            }
            for (const float side : {-1.f, 1.f}) {
                npcdetail::eye(b, p(side * .061f, .463f - peck, .243f + .4f * peck),
                               p(0, 0, .014f) - at, {0, .012f * size, 0}, {c * side, 0, -s * side});
                // Gefaltete Flügel als zwei flache Farbfelder je Seite.
                b.quadOut(p(.143f * side, .28f, .10f), p(.135f * side, .35f, -.02f),
                          p(.100f * side, .30f, -.17f), p(.128f * side, .23f, -.09f), coat * .76f, at + Vec3{0, .27f, 0});
            }
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

} // namespace towerdefense::farm
