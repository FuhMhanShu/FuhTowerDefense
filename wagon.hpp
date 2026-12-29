// Fuhrwerke des Mittelalters für die offene Welt: Planwagen der Händler, Kobelwagen (Reisekutsche mit Tonnendach) und
// die Pferde davor. Alles schaut nach +Z. Wo sie stehen, bestimmt tools/make_land.py.
#pragma once

#include "farm.hpp"

namespace towerdefense::wagon {

using farm::Builder;
using farm::Frames;
using farm::chance;
using fuhgl::math::Vec3;
namespace sc = fuhgl::render::sculpt;

const Vec3 linen{.86f, .80f, .66f}, leather{.36f, .21f, .12f}, scarlet{.62f, .13f, .10f}, gold{.86f, .64f, .20f}, velvet{.20f, .30f, .52f}, lamp{1.f, .78f, .15f};

/// Tonnendach über Bügeln: außen und innen, dazwischen eine dicke Kante. `sag` lässt die Plane zwischen den Bügeln durchhängen.
inline void cover(Builder& b, float from, float to, int hoops, float half, float foot, float high, float sag, const Vec3& colour, int seed) {
    const int rows = (hoops - 1) * 3, points = 14;
    const auto at = [&](int r, int i, float in) {
        const float t = float(r) / float(rows), a = 3.1415927f * float(i) / float(points - 1), hang = 1.f - sag * std::fabs(std::sin(3.1415927f * t * float(hoops - 1)));
        const float w = std::pow(std::fabs(std::cos(a)), .7f) * (a < 1.5707963f ? 1.f : -1.f), h = std::pow(std::max(0.f, std::sin(a)), .8f), crease = sag * .4f * (chance(seed + r * 13 + i * 5) - .5f);
        return Vec3{(half * hang + crease - in) * w, foot + (high * hang + crease - in) * h, from + (to - from) * t + (r == 0 || r == rows ? .05f * std::sin(float(i) * 1.9f) : 0.f)};
    };
    std::vector<std::vector<Vec3>> outer, inner;
    std::vector<Vec3> bright, dim;
    for (int r = 0; r <= rows; ++r) {
        outer.emplace_back(); inner.emplace_back();
        for (int i = 0; i < points; ++i) { outer.back().push_back(at(rows - r, i, 0)); inner.back().push_back(at(r, i, .04f)); }
        bright.push_back(colour * ((rows - r) % 3 ? .94f : 1.04f)); dim.push_back(colour * .42f);
    }
    farm::rings(b, outer, bright, true);
    farm::rings(b, inner, dim, true);
    for (const int r : {0, rows})
        for (int i = 0; i + 1 < points; ++i) b.quadOut(at(r, i, 0), at(r, i + 1, 0), at(r, i + 1, .07f), at(r, i, .07f), colour * .8f, {0, foot, .5f * (from + to)});
}

/// Fahrgestell: vier Räder, Achsen, Langbaum, Deichsel mit Zugscheit und Ketten zu den Pferden.
inline void chassis(Builder& b, float x, float back, float front, float rBack, float rFront, float end, const Vec3& wood) {
    for (const float s : {-x, x}) { farm::wheel(b, s, back, rBack); farm::wheel(b, s, front, rFront); }
    b.cylinder({-x - .1f, rBack, back}, {x + .1f, rBack, back}, .07f, .07f, 6, wood);
    b.cylinder({-x - .1f, rFront, front}, {x + .1f, rFront, front}, .07f, .07f, 6, wood);
    farm::stick(b, {0, rBack + .02f, back - .3f}, {0, rFront + .06f, front + .3f}, .07f, .06f, 3, wood, 6);
    farm::stick(b, {0, rFront + .05f, front}, {0, .78f, end}, .07f, .05f, 8, wood, 6);
    farm::stick(b, {-.85f, rFront + .1f, front + .75f}, {.85f, rFront + .11f, front + .73f}, .05f, .05f, 12, wood);
    for (const float s : {-1.f, 1.f}) for (const float t : {.22f, .82f}) b.cylinder({s * t, rFront + .11f, front + .74f}, {s * (t < .5f ? .26f : .92f), .95f, front + 1.75f}, .017f, .017f, 3, leather);
}

inline void barrel(Builder& b, const Vec3& at, float r, float high, int seed) {
    farm::lathe(b, at, {{0, r * .82f}, {high * .25f, r * .97f}, {high * .5f, r}, {high * .75f, r * .97f}, {high, r * .84f}, {high, .01f}}, 11, .015f, seed, {farm::board * .7f, farm::board * .85f, farm::board * .9f, farm::board * .85f, farm::board * .8f, farm::board * .7f});
    for (const float t : {.16f, .8f}) b.cylinder(at + Vec3{0, high * t, 0}, at + Vec3{0, high * t + .045f, 0}, r * .96f, r * .97f, 11, farm::iron);
}

inline void lantern(Builder& b, const Vec3& at) {
    b.cylinder(at + Vec3{0, .3f, 0}, at + Vec3{0, .16f, 0}, .008f, .008f, 3, farm::iron);
    b.cylinder(at + Vec3{0, .16f, 0}, at + Vec3{0, .1f, 0}, .02f, .1f, 6, farm::iron);
    b.box(at, {.05f, .09f, .05f}, lamp);
    for (const float x : {-.07f, .07f}) for (const float z : {-.07f, .07f}) b.box(at + Vec3{x, 0, z}, {.01f, .1f, .01f}, farm::iron);
    b.box(at + Vec3{0, -.11f, 0}, {.085f, .015f, .085f}, farm::iron);
}

/// Planwagen eines fahrenden Händlers: geflickte Plane über Bügeln, Kisten, Säcke, Wasserfass, Laterne.
inline fuhgl::render::MeshData covered() {
    Builder b;
    chassis(b, 1.02f, -1.35f, 1.35f, .68f, .56f, 4.9f, farm::timber);
    for (int i = 0; i < 6; ++i) b.box({-.7f + .28f * float(i), .98f + .01f * float(i % 2), 0}, {.132f, .035f, 2.15f + .06f * chance(i)}, farm::board * (.75f + .3f * chance(i * 3)));
    for (const float z : {-1.35f, 1.35f}) b.box({0, .87f, z}, {.78f, .08f, .1f}, farm::timber);
    for (const float s : {-1.f, 1.f}) {
        for (int k = 0; k < 3; ++k) { // Bordwände, schräg nach außen, jedes Brett anders
            const float y = 1.03f + .2f * float(k), x = .86f + .055f * float(k), a = .02f * (chance(k * 7 + int(s)) - .5f), c = .02f * (chance(k * 5 + 3) - .5f), e = 2.12f + .07f * chance(k * 11);
            const Vec3 board[8] = {{s * x, y + a, -e}, {s * (x + .05f), y + a, -e}, {s * (x + .05f), y + c, e}, {s * x, y + c, e}, {s * (x + .05f), y + .185f + a, -e}, {s * (x + .1f), y + .185f + a, -e}, {s * (x + .1f), y + .185f + c, e}, {s * (x + .05f), y + .185f + c, e}};
            b.hexa(board, farm::board * (.7f + .35f * chance(k * 3 + int(s) + 2)));
        }
        for (int i = 0; i < 5; ++i) farm::stick(b, {s * .93f, .8f, -2.f + float(i)}, {s * 1.11f, 1.72f, -2.f + float(i)}, .045f, .04f, i * 3 + 40, farm::timber, 4);
    }
    for (const float z : {-2.12f, 2.12f}) for (int k = 0; k < (z < 0 ? 2 : 3); ++k) b.box({0, 1.12f + .2f * float(k), z}, {.88f + .05f * float(k), .092f, .03f}, farm::board * (.75f + .25f * chance(k + int(z))));
    cover(b, -2.45f, 2.4f, 5, 1.12f, 1.6f, 1.5f, .055f, linen, 7);
    for (int h = 0; h < 5; ++h) { // Bügel, vorn und hinten sichtbar
        const float z = -2.3f + 1.15f * float(h);
        if (h && h < 4) continue;
        for (int i = 0; i < 9; ++i) { const auto on = [&](int k) { const float a = 3.1415927f * float(k) / 9.f; return Vec3{1.03f * std::pow(std::fabs(std::cos(a)), .7f) * (a < 1.57f ? 1.f : -1.f), 1.6f + 1.4f * std::pow(std::max(0.f, std::sin(a)), .8f), z}; }; b.cylinder(on(i), on(i + 1), .035f, .035f, 4, farm::board * .7f); }
    }
    for (const float s : {-1.f, 1.f}) { // Schnüre halten die Plane, dazu Flicken
        for (int i = 0; i < 9; ++i) { const float z = -2.2f + .55f * float(i); b.cylinder({s * 1.12f, 1.66f, z}, {s * 1.07f, 1.32f, z + .12f * (i % 2 ? 1.f : -1.f)}, .012f, .012f, 3, {.62f, .52f, .33f}); }
        const Vec3 tone = s > 0 ? Vec3{.55f, .36f, .24f} : Vec3{.40f, .46f, .52f};
        const Vec3 p{s * 1.085f, 2.0f, s * .55f}, q{s * .93f, 2.5f, s * .5f + .02f};
        b.quadOut(p + Vec3{s * .03f, 0, -.24f}, p + Vec3{s * .03f, .03f, .22f}, q + Vec3{s * .05f, 0, .2f}, q + Vec3{s * .05f, -.03f, -.21f}, tone, {0, 2.f, 0});
    }
    barrel(b, {.42f, 1.02f, -1.7f}, .3f, .72f, 5); // Ladung, von hinten zu sehen
    barrel(b, {-.35f, 1.02f, -1.35f}, .3f, .7f, 9);
    for (int i = 0; i < 3; ++i) farm::lathe(b, {-.5f + .45f * float(i), 1.f, 1.1f + .2f * chance(i)}, {{0, .2f}, {.16f, .29f}, {.42f, .25f}, {.56f, .09f}, {.66f, .15f}}, 9, .12f, 30 + i, {linen * .55f, linen * .7f, linen * .75f, linen * .6f, linen * .8f});
    b.box({0, 1.62f, 1.95f}, {.8f, .04f, .2f}, farm::board); // Kutschbock mit Decke
    farm::lathe(b, {.2f, 1.65f, 1.95f}, {{0, .24f}, {.07f, .26f}, {.1f, .02f}}, 9, .1f, 3, {scarlet * .8f, scarlet, scarlet * 1.1f});
    barrel(b, {1.32f, .95f, .05f}, .22f, .55f, 13); // Wasserfass außen auf einem Brett
    b.box({1.27f, .92f, .05f}, {.25f, .03f, .26f}, farm::board * .8f);
    for (const float z : {-.12f, .22f}) b.cylinder({1.0f, .7f, z}, {1.4f, .9f, z}, .03f, .03f, 4, farm::timber);
    b.cylinder({-1.2f, 1.35f, -.75f}, {-1.2f, 1.35f, .35f}, .13f, .13f, 9, velvet * .9f); // zusammengerollte Decke
    for (const float z : {-.5f, .1f}) b.cylinder({-1.2f, 1.35f, z - .02f}, {-1.2f, 1.35f, z + .02f}, .14f, .14f, 9, leather);
    b.cylinder({-.55f, .42f, -2.3f}, {-.55f, .7f, -2.3f}, .1f, .14f, 9, farm::board * .8f); // Eimer am Heck
    b.cylinder({-.55f, .7f, -2.3f}, {-.55f, 1.05f, -2.17f}, .012f, .012f, 3, farm::iron);
    for (const float s : {-1.f, 1.f}) { // Laternen an Haken: vorn links, hinten rechts
        lantern(b, {.72f * s, 2.f, 2.55f * s});
        b.cylinder({.74f * s, 2.42f, 2.3f * s}, {.72f * s, 2.3f, 2.56f * s}, .018f, .014f, 4, farm::iron);
    }
    return std::move(b.data);
}

/// Kobelwagen, die Reisekutsche um 1350: Kasten mit Tonnendach, in Lederriemen zwischen geschnitzten Pfosten, Vorhänge, Wappen.
inline fuhgl::render::MeshData coach() {
    Builder b;
    chassis(b, 1.06f, -1.55f, 1.55f, .74f, .62f, 5.1f, farm::timber);
    for (const float x : {-1.f, 1.f}) for (const float z : {-1.f, 1.f}) { // Pfosten auf den Achsen, daran hängt der Kasten
        farm::stick(b, {.72f * x, .7f, 1.62f * z}, {.8f * x, 1.85f, 1.98f * z}, .075f, .055f, int(x * 3 + z + 9), farm::timber, 6);
        farm::lathe(b, {.8f * x, 1.8f, 1.98f * z}, {{0, .05f}, {.05f, .09f}, {.11f, .075f}, {.18f, .01f}}, 7, 0, 3, {gold * .7f, gold, gold * 1.1f, gold});
        b.cylinder({.79f * x, 1.72f, 1.95f * z}, {.7f * x, 1.02f, 1.5f * z}, .035f, .035f, 4, leather);
    }
    const auto panel = [&](float s, float z0, float z1, const Vec3& colour) { // gewölbte Seitenwand mit Goldleiste
        const float low = .98f, mid = 1.3f, high = 1.66f;
        b.quadOut({s * .72f, low, z0}, {s * .72f, low, z1}, {s * .87f, mid, z1}, {s * .87f, mid, z0}, colour * .8f, {0, 1.3f, 0});
        b.quadOut({s * .87f, mid, z0}, {s * .87f, mid, z1}, {s * .9f, high, z1}, {s * .9f, high, z0}, colour, {0, 1.3f, 0});
    };
    b.box({0, .97f, 0}, {.73f, .05f, 1.6f}, farm::timber);
    for (const float s : {-1.f, 1.f}) {
        panel(s, -1.6f, -.42f, scarlet); panel(s, -.42f, .42f, velvet); panel(s, .42f, 1.6f, scarlet);
        for (const float y : {1.02f, 1.3f, 1.66f}) b.cylinder({s * (y < 1.1f ? .74f : y < 1.5f ? .885f : .92f), y, -1.63f}, {s * (y < 1.1f ? .74f : y < 1.5f ? .885f : .92f), y, 1.63f}, .03f, .03f, 5, gold);
        for (const float z : {-1.6f, -.42f, .42f, 1.6f}) { b.box({s * .91f, 1.98f, z}, {.035f, .36f, .045f}, farm::timber); b.cylinder({s * .75f, 1.02f, z}, {s * .9f, 1.3f, z}, .03f, .03f, 4, gold); b.cylinder({s * .9f, 1.3f, z}, {s * .92f, 1.66f, z}, .03f, .03f, 4, gold); }
        for (const auto& [z0, z1] : {std::pair{-1.55f, -.47f}, std::pair{.47f, 1.55f}}) { // Fenster: dunkles Innere, geraffte Vorhänge
            b.quadOut({s * .84f, 1.66f, z0}, {s * .84f, 1.66f, z1}, {s * .84f, 2.34f, z1}, {s * .84f, 2.34f, z0}, farm::dark, {0, 2.f, 0});
            for (int side = 0; side < 2; ++side) for (int k = 0; k < 4; ++k) {
                const float edge = side ? z1 : z0, in = side ? -1.f : 1.f, top = edge + in * (.05f + .125f * float(k)), low = edge + in * (.04f + .05f * float(k));
                b.cylinder({s * .885f, 2.34f, top}, {s * .89f, 1.92f, low}, .06f, .035f, 5, gold * (.85f + .15f * float(k % 2)));
                b.cylinder({s * .89f, 1.92f, low}, {s * .89f, 1.68f, edge + in * (.05f + .08f * float(k))}, .035f, .055f, 5, gold * (.8f + .15f * float(k % 2)));
            }
        }
        b.box({s * .89f, 1.98f, 0}, {.02f, .34f, .38f}, velvet); // Tür mit Wappen: goldener Turm
        b.box({s * .92f, 1.86f, 0}, {.012f, .19f, .13f}, gold);
        for (const float z : {-.11f, 0.f, .11f}) b.box({s * .92f, 2.09f, z}, {.012f, .055f, .035f}, gold);
        b.box({s * .93f, 1.6f, .3f}, {.02f, .02f, .06f}, farm::iron);
        b.box({s * .95f, .62f, 0}, {.16f, .025f, .3f}, farm::board * .8f); // Trittbrett
        for (const float z : {-.24f, .24f}) b.cylinder({s * .75f, .98f, z}, {s * .98f, .63f, z}, .02f, .02f, 4, farm::iron);
        lantern(b, {s * 1.02f, 2.f, 1.72f});
    }
    for (const float z : {-1.6f, 1.6f}) { // Stirnwände
        const float s = z > 0 ? 1.f : -1.f;
        b.quadOut({-.72f, .98f, z}, {.72f, .98f, z}, {.9f, 1.66f, z}, {-.9f, 1.66f, z}, scarlet * .9f, {0, 1.3f, 0});
        b.quadOut({-.9f, 1.66f, z}, {.9f, 1.66f, z}, {.9f, 2.34f, z}, {-.9f, 2.34f, z}, velvet * .8f, {0, 1.3f, 0});
        Vec3 last{.9f, 2.34f, z};
        for (int i = 1; i <= 8; ++i) { const float a = 3.1415927f * float(i) / 8.f; const Vec3 next{.9f * std::cos(a), 2.34f + .5f * std::sin(a), z}; b.quadOut({0, 2.34f, z}, last, next, next, scarlet, {0, 2.f, 0}); b.cylinder(last, next, .035f, .035f, 4, gold); last = next; }
        b.cylinder({0, 2.5f, z}, {0, 2.5f, z + .04f * s}, .16f, .16f, 10, gold);
        b.cylinder({0, 2.5f, z + .04f * s}, {0, 2.5f, z + .06f * s}, .1f, .1f, 10, velvet);
    }
    cover(b, -1.82f, 1.82f, 6, .99f, 2.33f, .62f, .0f, {.30f, .17f, .10f}, 21);
    for (int h = 0; h < 6; ++h) for (int i = 0; i < 10; ++i) { // goldene Rippen auf dem Dach
        const float z = -1.76f + .704f * float(h);
        const auto on = [&](int k) { const float a = 3.1415927f * float(k) / 10.f; return Vec3{1.f * std::pow(std::fabs(std::cos(a)), .7f) * (a < 1.57f ? 1.f : -1.f), 2.33f + .63f * std::pow(std::max(0.f, std::sin(a)), .8f), z}; };
        b.cylinder(on(i), on(i + 1), .028f, .028f, 4, gold * .9f);
    }
    b.cylinder({0, 2.96f, -1.9f}, {0, 2.96f, 1.9f}, .045f, .045f, 6, gold);
    for (const float z : {-1.9f, 1.9f}) farm::lathe(b, {0, 2.9f, z}, {{0, .03f}, {.06f, .1f}, {.14f, .09f}, {.27f, .01f}}, 8, 0, 5, {gold * .7f, gold, gold * 1.1f, gold * 1.1f});
    b.box({0, 1.42f, 2.05f}, {.72f, .05f, .26f}, farm::board); // Bock mit Polster, Fußbrett
    b.box({0, 1.52f, 2.03f}, {.66f, .06f, .22f}, scarlet);
    b.box({0, .98f, 2.42f}, {.6f, .03f, .18f}, farm::board * .8f);
    for (const float x : {-.6f, .6f}) farm::stick(b, {x, .75f, 1.75f}, {x, 1.4f, 2.1f}, .045f, .04f, int(x * 9 + 20), farm::timber);
    b.box({0, 1.25f, -1.93f}, {.55f, .24f, .24f}, leather * 1.2f); // Reisetruhe am Heck
    for (const float x : {-.35f, .35f}) b.box({x, 1.26f, -1.94f}, {.035f, .25f, .25f}, farm::iron);
    b.box({0, 1.33f, -2.18f}, {.06f, .07f, .02f}, gold);
    b.box({0, .98f, -1.9f}, {.62f, .03f, .3f}, farm::board * .8f);
    return std::move(b.data);
}

/// Pferd, 10 Bilder: steht und nickt oder geht (`walking`, ein Doppelschritt). `harness`: Kummet, Zaumzeug, Rückengurt.
inline Frames horse(const Vec3& coat, const Vec3& mane, bool harness, bool walking = false) {
    Frames frames;
    const Vec3 low = coat * .55f, hoof{.13f, .10f, .08f};
    for (int k = 0; k < 10; ++k) {
        const float phase = .6283185f * float(k), nod = .06f * std::sin(phase), y = nod * (walking ? .7f : 1.f), tail = .1f * std::sin(phase + 1.f);
        sc::Sculpt m;
        m.add(sc::capsule({0, 1.28f, .34f}, {0, 1.27f, -.42f}, .32f, .33f), coat);
        m.add(sc::ball({0, 1.34f, -.62f}, {.32f, .35f, .36f}), coat, 0, .08f);
        m.add(sc::ball({0, 1.26f, .52f}, {.29f, .36f, .30f}), coat, 0, .08f);
        // Etwas Bauchvolumen und höherer Widerrist geben dem Pferd eine klarere Silhouette.
        m.add(sc::ball({0, 1.14f, -.06f}, {.30f, .25f, .52f}), coat, 0, .035f);
        m.add(sc::ball({0, 1.53f, .40f}, {.21f, .18f, .33f}), coat, 0, .04f);
        m.add(sc::capsule({0, 1.42f, .58f}, {0, 1.98f + y, 1.06f}, .25f, .145f), coat, 0, .1f); // Hals
        m.add(sc::ball({0, 2.03f + y, 1.14f}, {.13f, .16f, .18f}), coat, 0, .04f);
        m.add(sc::capsule({0, 1.98f + y, 1.22f}, {0, 1.76f + y, 1.53f}, .115f, .088f), coat, 0, .04f);
        m.add(sc::ball({0, 1.73f + y, 1.58f}, {.085f, .08f, .075f}), low, 0, .03f);
        for (const float s : {-1.f, 1.f}) {
            m.add(sc::capsule({.075f * s, 2.14f + y, 1.08f}, {.115f * s, 2.32f + y, 1.07f}, .052f, .019f), coat, 0, .02f);
            // Die Augen werden unten als scharfe, kleine Flächen statt im groben Voxelraster erzeugt.
            for (const float z : {-.66f, .5f}) {
                const float step = phase + ((s > 0) == (z > 0) ? 0.f : 3.1415927f), reach = walking ? .3f * std::sin(step) : 0.f, lift = walking ? .15f * std::max(0.f, std::cos(step)) : (z < 0 && s > 0 ? .04f : 0.f);
                const Vec3 hip{.17f * s, 1.16f, z}, knee{.19f * s, .63f + lift * .5f, z + reach * .5f + (z < 0 ? -.08f : .03f) + lift * .5f}, foot{.19f * s, .13f + lift, z + reach};
                m.add(sc::capsule(hip, knee, z < 0 ? .19f : .15f, .085f), coat, 0, .07f);
                m.add(sc::capsule(knee, foot, .08f, .06f), low, 0, .03f);
                m.add(sc::ball(foot + Vec3{0, .03f, -.01f}, {.09f, .08f, .09f}), mane, 0, .02f); // Behang der Kaltblüter
                m.add(sc::capsule(foot + Vec3{0, -.03f, 0}, foot + Vec3{0, -.09f, .02f}, .075f, .088f), hoof);
            }
        }
        for (int i = 0; i < 8; ++i) { // Mähne fällt zur Seite
            const float t = float(i) / 7.f;
            const Vec3 at{0, 1.68f + (.46f + y) * t, .56f + .48f * t};
            m.add(sc::capsule(at + Vec3{.055f, .045f, -.075f},
                              at + Vec3{.22f + .03f * std::sin(2.6f * float(i) + phase), -.23f, -.10f},
                              .085f, .041f), mane, 0, .025f);
        }
        m.add(sc::capsule({0, 2.2f + y, 1.1f}, {.03f, 2.06f + y, 1.3f}, .05f, .025f), mane, 0, .02f);
        m.add(sc::capsule({0, 1.52f, -.9f}, {tail * .5f, 1.12f, -1.1f}, .075f, .1f), mane, 0, .03f);
        m.add(sc::capsule({tail * .5f, 1.12f, -1.1f}, {tail, .58f, -1.08f}, .1f, .035f), mane, 0, .03f);
        Builder b;
        for (const float side : {-1.f, 1.f}) {
            npcdetail::eye(b, {.125f * side, 2.05f + y, 1.22f}, {0, 0, .034f}, {0, .022f, 0}, {side, 0, 0});
            const Vec3 nostril{.062f * side, 1.755f + y, 1.635f};
            b.quadOut(nostril + Vec3{-.018f, 0, 0}, nostril + Vec3{0, .022f, 0}, nostril + Vec3{.018f, 0, 0},
                      nostril - Vec3{0, .022f, 0}, npcdetail::pupil, {0, 1.73f + y, 1.53f});
        }
        if (harness) {
            for (int i = 0; i < 10; ++i) { // Kummet um die Schultern
                const auto on = [&](int n) { const float a = .6283185f * float(n); return Vec3{.325f * std::cos(a), 1.36f + .42f * std::sin(a), .66f - .1f * std::sin(a)}; };
                b.cylinder(on(i), on(i + 1), .07f, .07f, 5, leather);
                b.cylinder(on(i) + Vec3{0, 0, .055f}, on(i + 1) + Vec3{0, 0, .055f}, .028f, .028f, 4, gold);
            }
            for (int i = 0; i < 10; ++i) { const auto on = [&](int n) { const float a = .6283185f * float(n); return Vec3{.345f * std::cos(a), 1.285f + .355f * std::sin(a), 0.f}; }; b.cylinder(on(i), on(i + 1), .035f, .035f, 4, leather); }
            for (const float s : {-1.f, 1.f}) {
                b.cylinder({.36f * s, 1.24f, .64f}, {.4f * s, 1.02f, -1.3f}, .025f, .025f, 4, leather);
                b.cylinder({.12f * s, 1.93f + y, 1.27f}, {.125f * s, 2.13f + y, 1.1f}, .016f, .016f, 3, leather);
                b.cylinder({.13f * s, 1.95f + y, 1.27f}, {.3f * s, 1.68f, .6f}, .013f, .013f, 3, leather);
            }
            for (const auto& [h, z, r] : {std::array<float, 3>{1.84f, 1.42f, .112f}}) for (int i = 0; i < 6; ++i) { const auto on = [&](int n) { const float a = 1.0472f * float(n); return Vec3{r * std::cos(a), h + y + .7f * r * std::sin(a), z + .5f * r * std::sin(a)}; }; b.cylinder(on(i), on(i + 1), .014f, .014f, 3, leather); }
        }
        b.append(lighten(m.build(.055f), .0015f).mesh);
        frames.push_back(std::move(b.data));
    }
    return frames;
}

} // namespace towerdefense::wagon
