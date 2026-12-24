// Burgruine Elsterberg: ausgebrochene Mauern und Türme, Palas und Kapelle ohne Dach, der Hungerturm.
// Wie osterburg.hpp aus dem MeshBuilder. Mauern stehen aus Spalten von einem Meter mit schräger Bruchkante.
#pragma once

#include "osterburg.hpp"

#include <algorithm>
#include <vector>

namespace towerdefense::elsterberg {

using namespace osterburg;

constexpr int ruinWalls = 26, ruinTowers = 4; // Platzierungen ruinenmauer-1 ..., ruinenturm-1 ...
constexpr float solidHeight = 2.3f;           // niedriger bricht nichts aus: So hoch sperren die Körper der Prefabs

const Vec3 old{.74f, .69f, .62f}, moss{.27f, .33f, .13f}, charred{.07f, .06f, .055f}, fresh{.62f, .44f, .24f}, shingle{.30f, .17f, .10f};

inline float noise(int i, float k) { const float v = std::sin(float(i) * 12.9898f + k * 78.233f) * 43758.5453f; return v - std::floor(v); }

/// Mauerspalte mit schräger Oberkante: ya links, yb rechts (entlang x oder z), obendrauf eine Schicht Moos.
inline void column(Parts& p, float x0, float x1, float z0, float z1, float y0, float ya, float yb, bool alongX, int tone, bool cap = true) {
    const auto block = [&](Builder& to, float low, float lowB, float a, float b, const Vec3& colour, float grow) {
        const float yl[4] = {low, alongX ? lowB : low, lowB, alongX ? low : lowB}, yh[4] = {a, alongX ? b : a, b, alongX ? a : b};
        const float xs[4] = {x0 - grow, x1 + grow, x1 + grow, x0 - grow}, zs[4] = {z0 - grow, z0 - grow, z1 + grow, z1 + grow};
        Vec3 c[8];
        for (int k = 0; k < 4; ++k) { c[k] = {xs[k], yl[k], zs[k]}; c[k + 4] = {xs[k], yh[k], zs[k]}; }
        to.hexa(c, colour);
    };
    block(p.wall, y0, y0, ya, yb, old * (.9f + .14f * noise(tone, 3.f)), 0.f);
    if (cap && noise(tone, 5.f) < .6f) block(p.rest, ya - .02f, yb - .02f, ya + .13f, yb + .13f, moss, .03f);
}

/// Ein Haufen Bruchsteine.
inline void rubble(Parts& p, float x, float z, float spread, int count, int seed) {
    for (int i = 0; i < count; ++i) {
        const float a = 6.2831853f * noise(seed + i, 1.f), r = spread * noise(seed + i, 2.f), s = .16f + .3f * noise(seed + i, 4.f);
        Vec3 c[8];
        for (int k = 0; k < 8; ++k) {
            const float t = 1.5707963f * float(k % 4) + 2.f * noise(seed + i, 6.f), w = s * (k > 3 ? .75f : 1.f) * (.85f + .3f * noise(seed + i * 8 + k, 7.f));
            c[k] = {x + r * std::cos(a) + 1.4f * w * std::cos(t), k > 3 ? s * 1.1f : -.3f, z + r * std::sin(a) + 1.4f * w * std::sin(t)};
        }
        p.wall.hexa(c, old * (.8f + .2f * noise(seed + i, 8.f)));
    }
}

/// Ringmauer, 14 m entlang x, Außenseite nach -Z. `low`: weit ausgebrochen, sonst fast in voller Höhe.
inline Masonry ruinWall(bool low) {
    Parts p;
    const float half = .5f * wallPiece;
    const auto top = [&](int i) { // an den Enden immer gleich hoch, damit die Stücke zusammenpassen
        const float full = 4.6f, dip = low ? 1.f - .5f * std::fabs(float(i) - 7.f) / 3.5f : 0.f;
        if (i == 0 || i == 14) return full;
        return std::max(solidHeight, full + 1.1f * (noise(i, low ? 1.3f : 2.7f) - .45f) - 2.6f * std::max(0.f, dip));
    };
    p.wall.post(0, 0, foot, .5f, half, 1.05f, old * .92f);
    for (int i = 0; i < 14; ++i) {
        const float x = -half + float(i);
        column(p, x, x + 1.f, -.85f, .85f, .5f, top(i), top(i + 1), true, i + (low ? 40 : 0));
    }
    for (const float x : {-5.f, 0.f, 5.f}) if (!low || x != 0.f) p.rest.box({x, 1.7f, -.86f}, {.13f, .5f, .04f}, black); // Schießscharten
    rubble(p, low ? .3f : -3.f, 1.9f, low ? 2.4f : 1.2f, low ? 22 : 7, 11);
    if (low) rubble(p, -.4f, -1.9f, 1.8f, 12, 77);
    return done(p);
}

/// Runder Turm mit dicker Mauer, oben offen und ausgebrochen. `scaffold`: Gerüst vom Wiederaufbau.
inline Masonry ruinTower(float height, float drop, int seed, bool scaffold = false) {
    Parts p;
    constexpr int parts = 24;
    constexpr float outer = 3.3f, inner = 1.9f;
    const auto top = [&](int i) {
        const float side = .5f + .5f * std::cos(6.2831853f * float(i % parts) / float(parts) + float(seed));
        return std::max(solidHeight + .4f, height - drop * side + .9f * (noise(i % parts, float(seed)) - .5f));
    };
    p.wall.cylinder({0, foot, 0}, {0, .7f, 0}, outer + .35f, outer + .15f, parts, old * .92f);
    for (int i = 0; i < parts; ++i) {
        const float a = 6.2831853f * float(i) / float(parts), b = 6.2831853f * float(i + 1) / float(parts), ya = top(i), yb = top(i + 1);
        const Vec3 c[8] = {around(a, inner, 0), around(a, outer, 0), around(b, outer, 0), around(b, inner, 0),
                           around(a, inner, ya), around(a, outer, ya), around(b, outer, yb), around(b, inner, yb)};
        p.wall.hexa(c, old * (.9f + .14f * noise(i, 3.f + float(seed))));
        if (noise(i, 9.f + float(seed)) < .5f) {
            const Vec3 m[8] = {around(a, inner, ya - .02f), around(a, outer + .03f, ya - .02f), around(b, outer + .03f, yb - .02f), around(b, inner, yb - .02f),
                               around(a, inner, ya + .13f), around(a, outer + .03f, ya + .13f), around(b, outer + .03f, yb + .13f), around(b, inner, yb + .13f)};
            p.rest.hexa(m, moss);
        }
    }
    p.rest.cylinder({0, .5f, 0}, {0, 1.6f, 0}, inner + .1f, inner + .1f, 16, black); // dunkles Innere
    for (int i = 0; i < 5; ++i) slit(p.rest, 1.2566f * float(i) + .4f, outer, 1.5f, .3f, 1.f, black);
    rubble(p, 3.1f * std::cos(float(seed)), 3.1f * -std::sin(float(seed)), 2.2f, 12, seed * 13);
    if (scaffold) {
        for (int i = 0; i < 8; ++i) {
            const float a = .7853982f * float(i) + .2f, b = a + .7853982f;
            const Vec3 q = around(a, outer + 1.3f, 0), w = around(b, outer + 1.3f, 0);
            p.rest.cylinder(q + Vec3{0, -1.f, 0}, q + Vec3{0, height + 1.f, 0}, .08f, .07f, 6, fresh);
            for (float y = 2.2f; y < height + .6f; y += 2.4f) {
                p.rest.cylinder(q + Vec3{0, y, 0}, w + Vec3{0, y, 0}, .05f, .05f, 5, fresh);
                const Vec3 plank[8] = {around(a, outer + .1f, y), around(a, outer + 1.35f, y), around(b, outer + 1.35f, y), around(b, outer + .1f, y),
                                       around(a, outer + .1f, y + .07f), around(a, outer + 1.35f, y + .07f), around(b, outer + 1.35f, y + .07f), around(b, outer + .1f, y + .07f)};
                if (i % 4 != 3) p.rest.hexa(plank, fresh * (.85f + .2f * noise(i, y)));
            }
        }
        const Vec3 crane = around(.6f, outer - .4f, height - 1.f); // Kranbaum mit Seil und Stein
        p.rest.cylinder(crane, crane + Vec3{0, 3.6f, 0}, .12f, .1f, 6, timber);
        p.rest.cylinder(crane + Vec3{0, 3.3f, 0}, around(.6f, outer + 2.4f, height + 3.f), .1f, .08f, 6, timber);
        p.rest.cylinder(around(.6f, outer + 2.3f, height + 2.95f), around(.6f, outer + 2.3f, height - 2.4f), .025f, .025f, 4, trim);
        p.wall.box(around(.6f, outer + 2.3f, height - 2.7f), {.4f, .3f, .3f}, old);
    }
    return done(p);
}

/// Der Hungerturm steht noch ganz, mit Schindeldach und zwei Eingängen übereinander.
inline Masonry hungerTower() {
    Parts p;
    p.wall.cylinder({0, foot, 0}, {0, .9f, 0}, 3.75f, 3.5f, 28, old * .92f);
    p.wall.cylinder({0, .9f, 0}, {0, 12.4f, 0}, 3.3f, 3.2f, 28, old);
    p.wall.cylinder({0, 12.f, 0}, {0, 13.2f, 0}, 3.2f, 3.55f, 28, old);
    p.rest.cylinder({0, 13.2f, 0}, {0, 18.4f, 0}, 4.f, .06f, 28, shingle);
    p.rest.cylinder({0, 18.2f, 0}, {0, 19.3f, 0}, .05f, .04f, 6, brass);
    for (int i = 0; i < 6; ++i) slit(p.rest, 1.0471976f * float(i) + .3f, 3.24f, 10.f, .35f, 1.2f, black);
    for (const float y : {.2f, 5.2f}) { // unten zu ebener Erde, oben nur mit der Leiter erreichbar
        slit(p.rest, 2.2f, 3.36f, y, 1.5f, 2.4f, trim);
        slit(p.rest, 2.2f, 3.44f, y, 1.f, 2.1f, timber);
    }
    return done(p);
}

struct Opening { float from, to, low, high; }; // in Metern ab der linken Ecke, ganze Zahlen für die Breite

/// Eine Hauswand ohne Dach entlang x oder z, mit Öffnungen und ausgebrochener Krone.
inline void ruinSide(Parts& p, float start, float across, int length, bool alongX, float height, float drop, int seed, const std::vector<Opening>& openings) {
    const auto top = [&](int i) {
        const float wave = .5f + .5f * std::sin(.55f * float(i) + float(seed));
        return std::max(solidHeight + .5f, height - drop * wave + 1.3f * (noise(i, float(seed)) - .5f));
    };
    const auto put = [&](float at, float low, float ya, float yb, int tone, bool cap) {
        if (alongX) column(p, at, at + 1.f, across - .5f, across + .5f, low, ya, yb, true, tone, cap);
        else column(p, across - .5f, across + .5f, at, at + 1.f, low, ya, yb, false, tone, cap);
    };
    for (int i = 0; i < length; ++i) {
        const float at = start + float(i), ya = top(i), yb = top(i + 1);
        const Opening* hole = nullptr;
        for (const auto& o : openings) if (float(i) >= o.from && float(i) < o.to) hole = &o;
        const int tone = seed * 50 + i;
        if (!hole) { put(at, foot, ya, yb, tone, true); continue; }
        put(at, foot, hole->low, hole->low, tone, false);
        if (std::min(ya, yb) > hole->high + .5f) put(at, hole->high, ya, yb, tone, true);
    }
}

/// Der Palas: hohe Mauern ohne Dach, große Nischenfenster, verkohlte Balken. Eingang verrammelt, nach +Z zum Hof.
inline Masonry palas() {
    Parts p;
    const std::vector<Opening> yard{{3, 5, 4.6f, 7.6f}, {7, 9, 4.6f, 7.6f}, {12, 14, 0.f, 3.4f}, {17, 19, 4.6f, 7.6f}, {21, 23, 4.6f, 7.6f}};
    const std::vector<Opening> outside{{3, 5, 4.2f, 8.2f}, {8, 10, 4.2f, 8.2f}, {13, 15, 4.2f, 8.2f}, {18, 20, 4.2f, 8.2f}};
    ruinSide(p, -13.f, 5.5f, 26, true, 12.5f, 3.f, 3, yard);
    ruinSide(p, -13.f, -5.5f, 26, true, 15.f, 3.6f, 5, outside);
    ruinSide(p, -5.f, -12.5f, 10, false, 17.f, 2.f, 7, {{4, 6, 5.f, 8.f}});
    ruinSide(p, -5.f, 12.5f, 10, false, 14.f, 5.f, 9, {{4, 6, 5.f, 8.f}});
    p.rest.box({0, 1.7f, 5.5f}, {1.05f, 1.75f, .46f}, timber); // Tor, mit Brettern verrammelt
    for (int i = 0; i < 4; ++i) p.rest.box({.1f * float(i % 2), .6f + .8f * float(i), 6.f}, {1.5f, .13f, .07f}, i % 2 ? fresh : shingle);
    for (const auto& o : yard) // Gewände
        if (o.low > 1.f) p.rest.box({-13.f + .5f * (o.from + o.to), o.low, 5.5f}, {1.15f, .12f, .6f}, trim);
    for (const auto& o : outside) p.rest.box({-13.f + .5f * (o.from + o.to), o.low, -5.5f}, {1.15f, .12f, .6f}, trim);
    for (int i = 0; i < 5; ++i) { // verkohlte Dachbalken, in den Saal gestürzt
        const float x = -9.f + 4.4f * float(i);
        p.rest.cylinder({x, 6.4f + noise(i, 1.f), 5.f}, {x + 1.6f * (noise(i, 2.f) - .5f), .3f + 4.f * noise(i, 3.f), -4.6f}, .17f, .15f, 6, charred);
    }
    p.rest.box({0, .1f, 0}, {12.f, .1f, 5.f}, Vec3{.17f, .15f, .12f});
    rubble(p, -5.f, -.5f, 4.f, 26, 5);
    rubble(p, 6.f, 7.6f, 2.6f, 16, 21);
    for (const float x : {-3.6f, 3.6f}) { // Banner der Verteidiger
        p.rest.box({x, 6.f, 6.08f}, {.6f, 1.9f, .04f}, cloth);
        p.rest.box({x, 6.4f, 6.13f}, {.3f, .5f, .03f}, brass);
    }
    return done(p);
}

/// Burgkapelle: kleiner Bau mit stehengebliebenem Giebel, Eingang nach +Z.
inline Masonry chapel() {
    Parts p;
    ruinSide(p, -5.f, 3.f, 10, true, 5.4f, 2.f, 13, {{4, 6, 0.f, 3.f}});
    ruinSide(p, -5.f, -3.f, 10, true, 6.f, 2.4f, 15, {{2, 3, 3.f, 5.f}, {6, 7, 3.f, 5.f}});
    ruinSide(p, -2.5f, 4.5f, 5, false, 5.f, 1.6f, 17, {});
    for (int i = 0; i < 5; ++i) { // Giebel
        const float z = -2.5f + float(i), ya = 10.f - 1.5f * std::fabs(z), yb = 10.f - 1.5f * std::fabs(z + 1.f);
        const bool window = i == 2;
        column(p, -5.f, -4.f, z, z + 1.f, foot, window ? 3.6f : ya, window ? 3.6f : yb, false, 300 + i, !window);
        if (window) column(p, -5.f, -4.f, z, z + 1.f, 6.6f, ya, yb, false, 310, true);
    }
    p.rest.box({0, 1.5f, 3.f}, {1.05f, 1.55f, .46f}, timber);
    p.rest.box({-4.5f, 10.6f, 0}, {.09f, .75f, .09f}, brass); // Kreuz
    p.rest.box({-4.5f, 10.85f, 0}, {.09f, .09f, .42f}, brass);
    rubble(p, 1.f, 0.f, 3.f, 16, 31);
    return done(p);
}

/// Der Burgbrunnen mit Haspel.
inline Masonry well() {
    Parts p;
    for (int i = 0; i < 16; ++i) {
        const float a = .3926991f * float(i), b = a + .3926991f;
        const Vec3 c[8] = {around(a, .95f, -.5f), around(a, 1.35f, -.5f), around(b, 1.35f, -.5f), around(b, .95f, -.5f),
                           around(a, .95f, .95f), around(a, 1.35f, .95f), around(b, 1.35f, .95f), around(b, .95f, .95f)};
        p.wall.hexa(c, old * (.88f + .16f * noise(i, 2.f)));
    }
    p.rest.cylinder({0, .75f, 0}, {0, .85f, 0}, .97f, .97f, 16, black);
    for (const float s : {-1.f, 1.f}) p.rest.post(1.15f * s, 0, .8f, 2.9f, .1f, .1f, timber);
    p.rest.cylinder({-1.4f, 2.2f, 0}, {1.4f, 2.2f, 0}, .13f, .13f, 8, shingle);
    p.rest.cylinder({0, 2.2f, 0}, {0, 1.3f, 0}, .03f, .03f, 4, trim);
    p.rest.cylinder({0, 1.f, 0}, {0, 1.35f, 0}, .18f, .22f, 8, timber);
    p.rest.gable({0, 0, 0}, 1.5f, 1.1f, 2.9f, 3.7f, shingle);
    return done(p);
}

} // namespace towerdefense::elsterberg
