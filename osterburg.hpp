// Die Osterburg in Weida: Bergfried, Schlösser, Ringmauer und Mauertürme als Kulisse des Levels.
// Große, kantige Bauten aus dem MeshBuilder von FuhGlGraphics statt CSG: scharfe Kanten, wenige Dreiecke.
// Ursprung jedes Teils: Mitte am Boden; alles reicht 4 m in den Hang, damit nirgends Luft bleibt.
#pragma once

#include "lighten.hpp"

#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <cmath>

namespace towerdefense::osterburg {

using fuhgl::math::Vec3;
using Builder = fuhglgraphics::procedural::MeshBuilder;

constexpr float foot = -4.f;             // Fundament unter dem Boden
constexpr float wallPiece = 14.f;        // Länge eines Stücks Ringmauer
constexpr int wallPieces = 14, wallTowers = 6; // Platzierungen ringmauer-1 ..., mauerturm-1 ...
constexpr float bergfriedHeight = 54.f;  // belegt; Durchmesser und Stufen sind geschätzt
constexpr float bergfriedRadius = 7.f;

const Vec3 stone{.84f, .80f, .74f}, plaster{.86f, .80f, .66f}, trim{.62f, .56f, .47f}, slate{.17f, .19f, .24f}, tile{.44f, .15f, .09f},
    timber{.24f, .14f, .07f}, glass{.09f, .11f, .15f}, black{.04f, .04f, .05f}, brass{.80f, .60f, .18f}, cloth{.55f, .10f, .08f};

struct Parts { Builder wall, rest; };
inline Masonry done(Parts& parts) { return {std::move(parts.rest.data), std::move(parts.wall.data)}; }

inline Vec3 around(float angle, float radius, float y) { return {radius * std::cos(angle), y, radius * std::sin(angle)}; }

/// Ein Kranz aus Zinnen: Klötze auf dem Rand eines runden Turms.
inline void crown(Builder& to, float radius, float y, int count, float height = 1.2f) {
    for (int i = 0; i < count; ++i) {
        const float mid = 6.2831853f * float(i) / float(count), half = 3.1415927f / float(count) * .58f;
        Vec3 c[8];
        for (int k = 0; k < 8; ++k) {
            const float side = (k % 4 == 0 || k % 4 == 3) ? -half : half, r = (k % 4 < 2) ? radius - .5f : radius;
            c[k] = around(mid + side, r, y + (k > 3 ? height : 0.f));
        }
        to.hexa(c, stone);
    }
}

/// Schmaler dunkler Schlitz oder Fenster an einem runden Turm.
inline void slit(Builder& to, float angle, float radius, float y, float width, float height, const Vec3& colour) {
    const Vec3 out{std::cos(angle), 0.f, std::sin(angle)}, side{-out.z, 0.f, out.x};
    Vec3 c[8];
    for (int k = 0; k < 8; ++k) {
        const float s = (k % 4 == 0 || k % 4 == 3) ? -.5f : .5f, r = (k % 4 < 2) ? radius - .3f : radius + .06f;
        c[k] = out * r + side * (s * width) + Vec3{0.f, y + (k > 3 ? height : 0.f), 0.f};
    }
    to.hexa(c, colour);
}

/// Der Bergfried: drei Zinnenkränze, achteckiger Aufsatz mit Türmerstube, spitzer Helm. Eingang nach Westen (-X).
inline Masonry bergfried() {
    Parts p;
    constexpr float r = bergfriedRadius;
    p.wall.cylinder({0, foot, 0}, {0, 1.2f, 0}, r + .5f, r + .35f, 40, stone);
    p.wall.cylinder({0, 1.2f, 0}, {0, 29.f, 0}, r, r - .35f, 40, stone);
    p.wall.cylinder({0, 28.2f, 0}, {0, 29.4f, 0}, r - .35f, r + .25f, 40, stone); // Auskragung
    p.wall.cylinder({0, 29.4f, 0}, {0, 30.4f, 0}, r + .25f, r + .25f, 40, stone);
    crown(p.wall, r + .25f, 30.4f, 16);
    p.wall.cylinder({0, 30.f, 0}, {0, 36.6f, 0}, 5.4f, 5.2f, 32, stone);
    p.wall.cylinder({0, 36.f, 0}, {0, 37.f, 0}, 5.2f, 5.7f, 32, stone);
    p.wall.cylinder({0, 37.f, 0}, {0, 37.8f, 0}, 5.7f, 5.7f, 32, stone);
    crown(p.wall, 5.7f, 37.8f, 14, 1.1f);
    p.wall.cylinder({0, 37.f, 0}, {0, 42.6f, 0}, 4.2f, 4.2f, 8, stone); // Achteck mit Türmerstube
    p.wall.cylinder({0, 42.4f, 0}, {0, 43.2f, 0}, 4.6f, 4.6f, 8, stone);
    crown(p.wall, 4.6f, 43.2f, 8, .9f);
    p.rest.cylinder({0, 43.1f, 0}, {0, 53.2f, 0}, 3.9f, .12f, 8, slate);
    p.rest.cylinder({0, 53.1f, 0}, {0, bergfriedHeight, 0}, .07f, .05f, 6, brass);
    p.rest.box({0, 53.4f, 0}, {.22f, .22f, .22f}, brass);
    for (int i = 0; i < 8; ++i) slit(p.rest, .7853982f * (float(i) + .5f), 4.2f * .924f, 39.4f, 1.f, 1.7f, glass);
    for (int i = 0; i < 4; ++i)
        for (int k = 0; k < 3; ++k) slit(p.rest, 1.5707963f * float(i) + .35f * float(k) + .5f, r - .12f - .1f * float(k), 8.f + 7.f * float(k), .35f, 1.5f, black);
    for (int i = 0; i < 6; ++i) slit(p.rest, 1.0471976f * float(i), 5.3f, 32.5f, .5f, 1.4f, black);
    // Tor und Banner zum Hof
    slit(p.rest, 3.1415927f, r + .32f, 0.f, 3.f, 3.7f, trim);
    slit(p.rest, 3.1415927f, r + .4f, 0.f, 2.2f, 3.2f, timber);
    for (const float a : {-.34f, .34f}) {
        slit(p.rest, 3.1415927f + a, r + .1f, 6.f, 1.3f, 6.5f, cloth);
        slit(p.rest, 3.1415927f + a, r + .16f, 8.6f, .7f, 1.6f, brass);
    }
    return done(p);
}

/// Ein Stück Ringmauer entlang x, Außenseite nach -Z: Zinnen außen, Wehrgang innen.
inline Masonry ringWall() {
    Parts p;
    const float half = .5f * wallPiece;
    p.wall.post(0, 0, foot, .5f, half, 1.05f, stone);
    p.wall.post(0, 0, .5f, 5.4f, half, .85f, stone);
    p.wall.post(0, -.6f, 5.4f, 6.3f, half, .25f, stone);
    for (int i = 0; i < 7; ++i) p.wall.post(-half + 1.f + 2.f * float(i), -.6f, 6.3f, 7.2f, .6f, .25f, stone);
    p.rest.box({0, 5.45f, .5f}, {half, .07f, .85f}, timber); // Bohlen
    for (int i = 0; i < 5; ++i) {
        const float x = -half + 1.4f + 2.8f * float(i);
        p.rest.post(x, 1.25f, 4.4f, 6.4f, .07f, .07f, timber);
    }
    p.rest.box({0, 6.35f, 1.25f}, {half, .06f, .06f}, timber); // Geländer
    for (int i = 0; i < 3; ++i) {
        const float x = -half + 2.f + 5.f * float(i);
        p.rest.box({x, 3.2f, -.86f}, {.14f, .65f, .04f}, black);
    }
    return done(p);
}

/// Runder Mauerturm mit Kegeldach.
inline Masonry wallTower() {
    Parts p;
    p.wall.cylinder({0, foot, 0}, {0, .8f, 0}, 2.75f, 2.55f, 24, stone);
    p.wall.cylinder({0, .8f, 0}, {0, 8.6f, 0}, 2.4f, 2.35f, 24, stone);
    p.wall.cylinder({0, 8.3f, 0}, {0, 9.4f, 0}, 2.35f, 2.7f, 24, stone);
    p.rest.cylinder({0, 9.4f, 0}, {0, 14.2f, 0}, 3.05f, .06f, 24, slate);
    p.rest.cylinder({0, 14.f, 0}, {0, 15.2f, 0}, .05f, .04f, 6, brass);
    for (int i = 0; i < 6; ++i) slit(p.rest, 1.0471976f * float(i) + .3f, 2.4f, 6.2f, .3f, 1.3f, black);
    return done(p);
}

/// Langer Schlossbau mit Steildach, Hof nach +Z. `gables` Zwerchgiebel auf jeder Seite.
inline Masonry palace(float length, float depth, float eave, float ridge, int storeys, int gables, const Vec3& roof) {
    Parts p;
    const float hx = .5f * length, hz = .5f * depth, storey = (eave - .8f) / float(storeys);
    p.wall.post(0, 0, foot, eave, hx, hz, plaster);
    p.rest.post(0, 0, foot, .9f, hx + .12f, hz + .12f, trim);
    p.rest.box({0, eave, 0}, {hx + .25f, .16f, hz + .25f}, trim);
    p.wall.gable({0, 0, 0}, hx, hz, eave, ridge, plaster); // Giebelwände
    { // Dachflächen, etwas über der Wand
        const float over = .45f, lift = .14f, fall = (ridge - eave) / hz * over;
        for (const float s : {-1.f, 1.f}) {
            const Vec3 a{-hx - .3f, eave - fall + lift, s * (hz + over)}, b{hx + .3f, eave - fall + lift, s * (hz + over)}, c{hx + .3f, ridge + lift, 0}, d{-hx - .3f, ridge + lift, 0};
            p.rest.quadOut(a, b, c, d, roof, {0, 0, 0});
            p.rest.quadOut(a - Vec3{0, .1f, 0}, b - Vec3{0, .1f, 0}, c - Vec3{0, .1f, 0}, d - Vec3{0, .1f, 0}, timber, {0, 100.f, 0});
        }
        p.rest.box({0, ridge + lift + .05f, 0}, {hx + .3f, .12f, .16f}, roof * .8f);
    }
    const int bays = int(length / 3.f);
    for (const float s : {-1.f, 1.f}) {
        for (int level = 0; level < storeys; ++level)
            for (int i = 0; i < bays; ++i) {
                const float x = -hx + length * (float(i) + .5f) / float(bays), y = 1.f + storey * (float(level) + .45f);
                if (s > 0.f && level == 0 && i == bays / 2) { // Portal zum Hof
                    p.rest.box({x, 1.7f, s * hz}, {1.35f, 1.8f, .22f}, trim);
                    p.rest.box({x, 1.5f, s * hz}, {.95f, 1.5f, .3f}, timber);
                    continue;
                }
                p.rest.box({x, y, s * hz}, {.72f, 1.02f, .1f}, trim);
                for (const float w : {-1.f, 1.f}) p.rest.box({x + w * .3f, y, s * hz}, {.25f, .84f, .15f}, glass);
            }
        for (int g = 0; g < gables; ++g) { // Zwerchgiebel der Renaissance, gestuft
            const float x = -hx + length * (float(g) + .5f) / float(gables), z = s * (hz - .3f);
            for (int step = 0; step < 3; ++step) p.wall.box({x, eave + .9f + 1.5f * float(step), z}, {2.3f - .75f * float(step), .9f, .32f}, plaster);
            p.rest.box({x, eave + 4.95f, z}, {.3f, .3f, .3f}, trim);
            p.rest.box({x, eave + 1.3f, z}, {.5f, .75f, .42f}, trim);
            p.rest.box({x, eave + 1.3f, z}, {.34f, .6f, .47f}, glass);
        }
    }
    for (const float x : {-.3f * length, .28f * length}) {
        p.rest.post(x, .8f, eave, ridge + 1.9f, .5f, .5f, tile);
        p.rest.post(x, .8f, ridge + 1.9f, ridge + 2.15f, .62f, .62f, trim);
    }
    return done(p);
}

inline Masonry oldPalace() { return palace(36.f, 12.f, 11.5f, 19.5f, 3, 3, slate); }  // Altes Schloss, Kern ist der Palas
inline Masonry newPalace() { return palace(22.f, 11.f, 9.f, 16.f, 2, 2, tile); }      // Neues Schloss

} // namespace towerdefense::osterburg
