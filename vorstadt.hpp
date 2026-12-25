// Straßenrand und Gärten einer Siedlung von heute (Level „Am Milmesgrund“): Laternen, Zäune, Autos, Bäume, Gartenmöbel.
// Alles steht mit der Vorderseite nach +Z, Zäune laufen 2,5 m entlang X. Struktur kommt aus materials.hpp.
#pragma once

#include "lighten.hpp"

#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <cmath>
#include <vector>

namespace towerdefense::vorstadt {

using fuhgl::math::Vec3;
using Builder = fuhglgraphics::procedural::MeshBuilder;
using Mesh = fuhgl::render::MeshData;
using Frames = std::vector<Mesh>;
namespace sc = fuhgl::render::sculpt;

const Vec3 white{.95f, .95f, .93f}, zinc{.62f, .65f, .70f}, iron{.24f, .25f, .28f}, wood{.66f, .45f, .27f}, woodDark{.36f, .21f, .09f}, leaf{.36f, .62f, .16f}, leafDark{.22f, .40f, .12f},
    needle{.13f, .27f, .13f}, bark{.33f, .21f, .11f}, stone{.64f, .61f, .56f}, soil{.25f, .17f, .10f}, black{.05f, .05f, .06f}, pane{.13f, .19f, .25f}, lampLight{1.f, .78f, .15f},
    water{.16f, .62f, .80f}, sand{.86f, .74f, .50f}, red{.82f, .16f, .10f}, blue{.18f, .40f, .72f};

inline float noise(int i, float k = 12.9898f) { const float v = std::sin(float(i) * k + 4.1f) * 43758.547f; return v - std::floor(v); }

/// Straßenlaterne, 5,2 m, Ausleger zur Straße.
inline Mesh lantern() {
    Builder b;
    b.cylinder({0, -.4f, 0}, {0, .9f, 0}, .085f, .08f, 8, zinc * .8f);
    b.cylinder({0, .9f, 0}, {0, 5.05f, 0}, .06f, .045f, 8, zinc * .8f, false);
    b.cylinder({0, 5.f, 0}, {0, 5.2f, .7f}, .04f, .035f, 6, zinc * .8f);
    const Vec3 head[8] = {{-.13f, 5.16f, .55f}, {.13f, 5.16f, .55f}, {.11f, 5.16f, 1.25f}, {-.11f, 5.16f, 1.25f}, {-.1f, 5.28f, .55f}, {.1f, 5.28f, .55f}, {.07f, 5.23f, 1.25f}, {-.07f, 5.23f, 1.25f}};
    b.hexa(head, zinc * .7f);
    b.box({0, 5.15f, .92f}, {.09f, .015f, .28f}, lampLight);
    return b.data;
}

/// Gartenzaun: 0 = weiße Latten, 1 = Metall auf Sockel, 2 = niedrige Mauer mit Abdeckung.
inline Mesh fence(int kind) {
    Builder b;
    if (kind == 0) {
        for (const float x : {-1.2f, 0.f}) b.post(x, -.05f, -.5f, 1.08f, .05f, .05f, woodDark);
        for (const float y : {.3f, .82f}) b.box({0, y, -.02f}, {1.25f, .04f, .02f}, wood);
        for (int i = 0; i < 17; ++i) {
            const float x = -1.18f + .1475f * float(i), h = 1.02f + .02f * noise(i);
            b.post(x, .02f, .08f, h, .045f, .012f, white);
            const Vec3 tip[8] = {{x - .045f, h, .008f}, {x + .045f, h, .008f}, {x + .045f, h, .032f}, {x - .045f, h, .032f}, {x - .008f, h + .07f, .008f}, {x + .008f, h + .07f, .008f}, {x + .008f, h + .07f, .032f}, {x - .008f, h + .07f, .032f}};
            b.hexa(tip, white);
        }
    } else if (kind == 1) {
        b.post(0, 0, -.6f, .34f, 1.25f, .11f, stone * .9f);
        b.post(0, 0, .34f, .40f, 1.27f, .15f, stone * 1.15f);
        for (const float x : {-1.22f, 1.22f}) b.post(x, 0, .4f, 1.18f, .035f, .035f, iron);
        for (const float y : {.52f, 1.08f}) b.box({0, y, 0}, {1.22f, .018f, .018f}, iron);
        for (int i = 1; i < 20; ++i) b.post(-1.22f + .122f * float(i), 0, .5f, 1.14f, .009f, .009f, iron);
    } else {
        b.post(0, 0, -.6f, .62f, 1.25f, .12f, {.88f, .84f, .74f});
        b.post(0, 0, .62f, .69f, 1.27f, .17f, stone);
    }
    return b.data;
}

/// Geschnittene Hecke, 2,5 m.
inline Mesh hedge() {
    sc::Sculpt m;
    for (int i = 0; i < 6; ++i) {
        const float x = -1.12f + .45f * float(i);
        m.add(sc::ball({x, .62f + .03f * noise(i), .04f * (noise(i, 7.1f) - .5f)}, {.42f, .82f, .42f}), leaf * (.62f + .14f * noise(i, 3.3f)), 0, .14f);
    }
    return lighten(m.build(.1f), .004f).mesh;
}

/// Nadelbaum, 11 m: Schichten hängender Zweige aus vielen schmalen Flächen.
inline Mesh spruce() {
    Builder b;
    b.cylinder({0, -.5f, 0}, {0, 10.4f, 0}, .2f, .03f, 7, bark, false);
    const int layers = 13;
    for (int i = 0; i < layers; ++i) {
        const float t = float(i) / float(layers - 1), y = 1.1f + 9.2f * t, r = 2.5f * std::pow(1.f - t, .85f) + .22f;
        const int boughs = 7 + int((1.f - t) * 5.f);
        for (int k = 0; k < boughs; ++k) {
            const float a = 6.2831853f * (float(k) + .5f * float(i % 2) + .3f * noise(i * 17 + k)) / float(boughs), len = r * (.82f + .3f * noise(i * 31 + k, 5.7f)), w = len * .36f + .1f;
            const Vec3 out{std::cos(a), 0, std::sin(a)}, side{-out.z, 0, out.x};
            const Vec3 root{0, y + .5f, 0}, mid = out * (len * .55f) + Vec3{0, y + .22f, 0}, tip = out * len + Vec3{0, y - .28f * len * .5f, 0};
            const Vec3 tone = needle * (.8f + .5f * noise(i * 13 + k, 9.3f) + .25f * t);
            for (const float s : {-1.f, 1.f}) { // Zweig als flaches Dach
                const Vec3 edge = mid + side * (s * w) - Vec3{0, .3f * w + .05f, 0};
                const unsigned f = b.vertexCount();
                const Vec3 n = fuhgl::math::normalize(Vec3{out.x * .45f + side.x * s * .3f, .9f, out.z * .45f + side.z * s * .3f});
                b.vertex(root, n, tone * .65f, 0, 0); b.vertex(edge, n, tone, w, len * .5f); b.vertex(tip, n, tone * 1.35f, 0, len); b.vertex(mid, n, tone * 1.05f, 0, len * .5f);
                if (s > 0) b.data.indices.insert(b.data.indices.end(), {f, f + 1, f + 3, f + 3, f + 1, f + 2, f, f + 3, f + 1, f + 3, f + 2, f + 1});
                else b.data.indices.insert(b.data.indices.end(), {f, f + 3, f + 1, f + 3, f + 2, f + 1, f, f + 1, f + 3, f + 3, f + 1, f + 2});
            }
        }
    }
    return b.data;
}

/// Laubbaum, 10 m, mit lockerer Krone.
inline Mesh broadleaf() {
    sc::Sculpt m;
    m.add(sc::capsule({0, -.5f, 0}, {.1f, 4.2f, 0}, .32f, .2f), bark);
    for (int i = 0; i < 5; ++i) {
        const float a = 1.2566f * float(i) + .4f;
        m.add(sc::capsule({.08f, 3.2f + .25f * float(i), 0}, {1.7f * std::cos(a), 5.6f + .3f * float(i % 3), 1.7f * std::sin(a)}, .15f, .07f), bark);
    }
    for (int i = 0; i < 24; ++i) {
        const float up = -1.f + 2.f * (float(i) + .5f) / 24.f, a = 2.39996f * float(i), w = std::sqrt(1.f - up * up);
        const float size = 1.05f + .45f * noise(i);
        m.add(sc::ball({2.2f * w * std::cos(a), 6.5f + 2.5f * up, 2.2f * w * std::sin(a)}, {size, size * .82f, size}), leaf * (.55f + .28f * (up + 1.f) * .5f + .22f * noise(i, 3.9f)), 0, .1f);
    }
    return lighten(m.build(.17f), .006f).mesh;
}

/// Auto aus Querschnitten von hinten nach vorn. kind: 0 Kleinwagen, 1 Kombi, 2 Limousine, 3 Transporter.
inline Mesh car(int kind, const Vec3& paint) {
    struct Cut { float z, half, belt, roof, roofHalf; };
    const std::vector<Cut> cuts = kind == 0
        ? std::vector<Cut>{{-1.95f, .70f, .72f, .74f, .60f}, {-1.86f, .82f, .92f, .98f, .66f}, {-1.55f, .85f, .95f, 1.40f, .60f}, {-1.0f, .86f, .94f, 1.49f, .62f}, {-.1f, .87f, .93f, 1.50f, .63f}, {.45f, .87f, .92f, 1.40f, .61f}, {1.05f, .86f, .91f, .95f, .68f}, {1.6f, .82f, .80f, .84f, .62f}, {1.92f, .72f, .62f, .64f, .55f}}
        : kind == 1
        ? std::vector<Cut>{{-2.35f, .74f, .74f, .76f, .62f}, {-2.25f, .86f, .94f, 1.02f, .68f}, {-1.95f, .89f, .96f, 1.40f, .62f}, {-1.2f, .9f, .95f, 1.48f, .64f}, {-.1f, .9f, .93f, 1.48f, .64f}, {.4f, .9f, .92f, 1.40f, .62f}, {1.1f, .89f, .90f, .93f, .70f}, {1.9f, .85f, .78f, .82f, .64f}, {2.3f, .74f, .60f, .62f, .56f}}
        : std::vector<Cut>{{-2.3f, .74f, .78f, .80f, .62f}, {-2.15f, .87f, .96f, .98f, .70f}, {-1.55f, .9f, .97f, 1.02f, .70f}, {-1.0f, .9f, .95f, 1.42f, .62f}, {-.2f, .9f, .93f, 1.45f, .64f}, {.35f, .9f, .92f, 1.38f, .62f}, {1.05f, .89f, .90f, .93f, .70f}, {1.9f, .85f, .78f, .82f, .64f}, {2.28f, .74f, .60f, .62f, .56f}};
    Builder b;
    const auto ring = [](const Cut& c) {
        std::vector<Vec3> p;
        for (const float s : {1.f, -1.f}) {
            std::vector<Vec3> half{{s * (c.half - .08f), .24f, c.z}, {s * c.half, .42f, c.z}, {s * (c.half + .01f), (c.belt + .42f) * .5f, c.z}, {s * (c.half - .04f), c.belt, c.z}, {s * (c.roofHalf + .02f), c.roof - .05f, c.z}, {s * (c.roofHalf - .14f), c.roof, c.z}};
            if (s < 0) std::reverse(half.begin(), half.end());
            p.insert(p.end(), half.begin(), half.end());
        }
        return p;
    };
    const float length = cuts.back().z - cuts.front().z;
    for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
        const auto p = ring(cuts[i]), q = ring(cuts[i + 1]);
        const bool cabin = std::max(cuts[i].roof - cuts[i].belt, cuts[i + 1].roof - cuts[i + 1].belt) > .2f, both = std::min(cuts[i].roof - cuts[i].belt, cuts[i + 1].roof - cuts[i + 1].belt) > .2f;
        for (std::size_t k = 0; k < p.size(); ++k) {
            const std::size_t n = (k + 1) % p.size();
            const bool side = k == 3 || k == 7, top = k == 5 || k == 4 || k == 6;
            const Vec3 tone = k == 11 ? black : side && cabin ? pane : top && cabin && !both ? pane : paint;
            b.quadOut(p[k], p[n], q[n], q[k], tone, {0, .7f, (cuts[i].z + cuts[i + 1].z) * .5f});
        }
    }
    for (const auto* c : {&cuts.front(), &cuts.back()}) {
        const auto p = ring(*c);
        for (std::size_t k = 0; k < 5; ++k) b.quadOut(p[k], p[k + 1], p[10 - k], p[11 - k], k == 0 ? black : paint, {0, .6f, 0});
    }
    const float front = cuts.back().z, back = cuts.front().z;
    for (const float s : {-1.f, 1.f}) {
        for (const float z : {front - length * .19f, back + length * .19f}) {
            const float x = s * (cuts[4].half - .1f);
            b.cylinder({x - s * .1f, .31f, z}, {x + s * .125f, .31f, z}, .37f, .37f, 14, black); // Radhaus
            b.cylinder({x - s * .08f, .31f, z}, {x + s * .135f, .31f, z}, .31f, .31f, 14, black * 1.6f);
            b.cylinder({x + s * .1f, .31f, z}, {x + s * .145f, .31f, z}, .2f, .17f, 10, zinc);
        }
        b.box({s * .56f, .60f, front - .06f}, {.15f, .065f, .1f}, white);
        b.box({s * .6f, .74f, back + .05f}, {.1f, .09f, .08f}, {.62f, .05f, .04f});
        b.box({s * (cuts[4].half + .1f), .98f, .62f}, {.09f, .06f, .05f}, paint * .9f); // Spiegel
        for (const float z : {-.15f, -.95f}) b.box({s * (cuts[4].half + .012f), .82f, z}, {.012f, .015f, .08f}, zinc);
        b.box({s * (cuts[4].half - .16f), 1.18f, -.38f}, {.055f, .26f, .035f}, paint * .8f); // B-Säule
    }
    b.box({0, .46f, front + .005f}, {.42f, .07f, .03f}, black);
    b.box({0, .40f, front + .03f}, {.26f, .055f, .01f}, white); // Kennzeichen bleiben leer
    b.box({0, .58f, back - .02f}, {.26f, .055f, .01f}, white);
    return b.data;
}

/// Wohnmobil mit Markise, Tisch und Lichterkette: die Basis im Tutorial. Seitentür nach +Z.
inline Mesh camper() {
    Builder b;
    const Vec3 body{.95f, .93f, .86f}, band{.18f, .40f, .72f};
    const Vec3 shell[8] = {{-2.9f, .55f, -1.1f}, {1.7f, .55f, -1.1f}, {1.7f, .55f, 1.1f}, {-2.9f, .55f, 1.1f}, {-2.75f, 2.85f, -1.02f}, {1.7f, 2.85f, -1.02f}, {1.7f, 2.85f, 1.02f}, {-2.75f, 2.85f, 1.02f}};
    b.hexa(shell, body);
    const Vec3 nose[8] = {{1.6f, 2.f, -1.05f}, {2.75f, 2.2f, -.95f}, {2.75f, 2.2f, .95f}, {1.6f, 2.f, 1.05f}, {1.6f, 2.84f, -1.f}, {2.5f, 2.65f, -.85f}, {2.5f, 2.65f, .85f}, {1.6f, 2.84f, 1.f}};
    b.hexa(nose, body);
    const Vec3 cab[8] = {{1.7f, .45f, -1.f}, {3.5f, .45f, -.92f}, {3.5f, .45f, .92f}, {1.7f, .45f, 1.f}, {1.7f, 1.25f, -1.f}, {3.35f, 1.12f, -.9f}, {3.35f, 1.12f, .9f}, {1.7f, 1.25f, 1.f}};
    b.hexa(cab, body);
    const Vec3 screen[8] = {{1.7f, 1.24f, -.98f}, {2.95f, 1.16f, -.9f}, {2.95f, 1.16f, .9f}, {1.7f, 1.24f, .98f}, {1.7f, 2.06f, -.94f}, {2.3f, 2.1f, -.86f}, {2.3f, 2.1f, .86f}, {1.7f, 2.06f, .94f}};
    b.hexa(screen, pane);
    for (const float s : {-1.f, 1.f}) {
        b.box({-.6f, 1.3f, s * 1.085f}, {2.26f, .09f, .02f}, band);
        b.box({-.6f, 1.12f, s * 1.095f}, {2.26f, .04f, .02f}, red);
        for (const float x : {-1.9f, 2.55f}) {
            b.cylinder({x, .36f, s * .78f}, {x, .36f, s * 1.04f}, .36f, .36f, 14, black * 1.6f);
            b.cylinder({x, .36f, s * 1.02f}, {x, .36f, s * 1.06f}, .2f, .18f, 10, zinc);
        }
        b.box({3.45f, .78f, s * .64f}, {.07f, .11f, .16f}, white);
        for (const float x : {-1.9f, s < 0 ? -.1f : .95f}) {
            b.box({x, 1.95f, s * 1.06f}, {.52f, .33f, .025f}, zinc);
            b.box({x, 1.95f, s * 1.07f}, {.46f, .27f, .025f}, lampLight * .9f);
        }
    }
    b.box({3.42f, .62f, 0}, {.1f, .1f, .9f}, zinc * .7f);
    b.box({-.4f, 1.5f, 1.09f}, {.36f, .92f, .025f}, zinc); // Tür
    b.box({-.4f, 1.5f, 1.1f}, {.32f, .88f, .025f}, body * .92f);
    b.box({-.4f, 1.95f, 1.115f}, {.2f, .26f, .02f}, pane);
    b.box({-.4f, .3f, 1.3f}, {.4f, .05f, .2f}, iron);
    for (int i = 0; i < 9; ++i) { // Markise, gestreift
        const float x = -2.4f + .45f * float(i);
        b.quadOut({x, 2.72f, 1.04f}, {x + .45f, 2.72f, 1.04f}, {x + .45f, 2.3f, 3.3f}, {x, 2.3f, 3.3f}, i % 2 ? white : red, {0, 0, 0});
        b.quadOut({x, 2.70f, 1.04f}, {x + .45f, 2.70f, 1.04f}, {x + .45f, 2.28f, 3.3f}, {x, 2.28f, 3.3f}, i % 2 ? white * .8f : red * .8f, {0, 9.f, 0});
        b.box({x + .22f, 2.2f, 3.3f}, {.2f, .1f, .015f}, i % 2 ? red : white);
        b.cylinder({x + .22f, 2.02f, 3.32f}, {x + .22f, 2.1f, 3.32f}, .045f, .03f, 6, lampLight);
    }
    for (const float x : {-2.35f, 1.6f}) b.cylinder({x, -.3f, 3.28f}, {x, 2.3f, 3.28f}, .03f, .03f, 6, zinc);
    b.cylinder({-1.4f, .68f, 2.4f}, {-1.4f, .72f, 2.4f}, .5f, .5f, 14, wood);
    b.cylinder({-1.4f, 0, 2.4f}, {-1.4f, .7f, 2.4f}, .04f, .04f, 6, iron);
    b.cylinder({-1.5f, .72f, 2.35f}, {-1.5f, .86f, 2.35f}, .05f, .05f, 7, red);
    for (const float x : {-2.25f, -.5f}) { // Klappstühle
        b.box({x, .42f, 2.4f}, {.24f, .025f, .24f}, blue);
        b.box({x + (x < -1.f ? -.25f : .25f), .74f, 2.4f}, {.02f, .3f, .24f}, blue);
        for (const float u : {-.2f, .2f}) for (const float v : {-.2f, .2f}) b.cylinder({x + u, -.1f, 2.4f + v}, {x + u, .42f, 2.4f + v}, .018f, .018f, 4, zinc);
    }
    for (int i = 0; i < 4; ++i) b.box({.9f + .32f * float(i % 2), .2f + .32f * float(i / 2), 1.6f}, {.15f, .15f, .15f}, i % 2 ? wood : red); // Kisten
    b.box({-1.4f, 2.95f, 0}, {.8f, .09f, .55f}, iron); // Solarplatte
    b.box({.5f, 2.97f, 0}, {.3f, .12f, .3f}, zinc);
    return b.data;
}

/// Mülltonnen in vier Farben.
inline Mesh bins() {
    Builder b;
    const Vec3 lid[3] = {{.12f, .13f, .14f}, {.16f, .30f, .58f}, {.62f, .52f, .10f}};
    for (int i = 0; i < 3; ++i) {
        const float x = -.66f + .66f * float(i);
        const Vec3 body[8] = {{x - .23f, .08f, -.27f}, {x + .23f, .08f, -.27f}, {x + .23f, .08f, .22f}, {x - .23f, .08f, .22f}, {x - .28f, .98f, -.32f}, {x + .28f, .98f, -.32f}, {x + .28f, .98f, .32f}, {x - .28f, .98f, .32f}};
        b.hexa(body, {.15f, .16f, .17f});
        const Vec3 top[8] = {{x - .3f, .98f, -.36f}, {x + .3f, .98f, -.36f}, {x + .3f, .98f, .36f}, {x - .3f, .98f, .36f}, {x - .27f, 1.08f, -.3f}, {x + .27f, 1.08f, -.3f}, {x + .27f, 1.02f, .33f}, {x - .27f, 1.02f, .33f}};
        b.hexa(top, lid[i]);
        for (const float s : {-1.f, 1.f}) b.cylinder({x + s * .2f, .1f, -.3f}, {x + s * .27f, .1f, -.3f}, .1f, .1f, 8, black);
    }
    return b.data;
}

inline Mesh mailbox() {
    Builder b;
    b.post(0, 0, -.4f, 1.f, .04f, .04f, iron);
    b.box({0, 1.18f, 0}, {.2f, .2f, .09f}, zinc);
    b.box({0, 1.3f, .095f}, {.15f, .015f, .01f}, black);
    b.box({0, .92f, .02f}, {.18f, .06f, .09f}, zinc * .8f);
    return b.data;
}

inline Mesh pool() {
    Builder b;
    b.cylinder({0, -.4f, 0}, {0, 1.05f, 0}, 2.2f, 2.2f, 24, blue, false);
    b.cylinder({0, 1.05f, 0}, {0, 1.13f, 0}, 2.28f, 2.28f, 24, white);
    b.disc({0, 1.14f, 0}, {0, 1, 0}, {0, 0, 1}, 2.1f, 24, water);
    for (const float x : {-.25f, .25f}) for (const float z : {2.2f, 2.75f}) b.cylinder({x, -.2f, z}, {x, 1.7f, 2.4f}, .03f, .03f, 5, white);
    for (int i = 0; i < 4; ++i) b.box({0, .3f + .3f * float(i), 2.68f - .07f * float(i)}, {.25f, .02f, .06f}, white);
    b.cylinder({.7f, 1.2f, -.4f}, {.7f, 1.32f, -.4f}, .45f, .45f, 12, red);
    return b.data;
}

inline Mesh trampoline() {
    Builder b;
    b.cylinder({0, .74f, 0}, {0, .78f, 0}, 1.75f, 1.75f, 20, black * 2.f);
    b.cylinder({0, .72f, 0}, {0, .86f, 0}, 1.95f, 1.95f, 20, {.20f, .55f, .30f}, false);
    for (int i = 0; i < 8; ++i) {
        const float a = .7853982f * float(i), c = 1.95f * std::cos(a), s = 1.95f * std::sin(a), a1 = a + .7853982f;
        b.cylinder({c, -.3f, s}, {c, 2.5f, s}, .03f, .03f, 5, zinc);
        for (const float y : {1.6f, 2.48f}) b.cylinder({c, y, s}, {1.95f * std::cos(a1), y, 1.95f * std::sin(a1)}, .015f, .015f, 4, black * 2.f);
    }
    return b.data;
}

inline Mesh greenhouse() {
    Builder b;
    const Vec3 glass{.55f, .70f, .72f};
    b.post(0, 0, -.5f, .18f, 1.25f, 1.55f, stone);
    b.post(0, 0, .18f, 1.55f, 1.18f, 1.48f, glass);
    for (const float s : {-1.f, 1.f}) b.quadOut({s * 1.22f, 1.52f, -1.52f}, {s * 1.22f, 1.52f, 1.52f}, {0, 2.25f, 1.52f}, {0, 2.25f, -1.52f}, glass * 1.1f, {0, 1.f, 0});
    for (const float z : {-1.49f, 1.49f}) b.quadOut({-1.2f, 1.53f, z}, {1.2f, 1.53f, z}, {0, 2.24f, z}, {0, 2.24f, z}, glass, {0, 1.6f, 0});
    for (int i = 0; i < 5; ++i) {
        const float z = -1.5f + .75f * float(i);
        for (const float s : {-1.f, 1.f}) {
            b.post(s * 1.2f, z, .15f, 1.55f, .025f, .025f, white);
            b.cylinder({s * 1.22f, 1.54f, z}, {0, 2.27f, z}, .022f, .022f, 4, white);
        }
    }
    b.box({0, 2.27f, 0}, {.03f, .03f, 1.54f}, white);
    b.box({0, .95f, 1.52f}, {.4f, .82f, .02f}, white);
    b.box({0, .95f, 1.53f}, {.35f, .76f, .02f}, glass * .8f);
    for (int i = 0; i < 3; ++i) b.box({-.9f + .9f * float(i), .5f, -1.51f}, {.3f, .3f, .02f}, leaf);
    return b.data;
}

inline Mesh swing() {
    Builder b;
    for (const float x : {-1.5f, 1.5f}) for (const float s : {-1.f, 1.f}) b.cylinder({x, -.3f, s * .9f}, {x, 2.2f, 0}, .06f, .05f, 6, wood);
    b.cylinder({-1.7f, 2.2f, 0}, {1.7f, 2.2f, 0}, .06f, .06f, 6, wood);
    for (const auto& [x, lean] : {std::pair{-.65f, .0f}, {.65f, .32f}}) {
        for (const float s : {-.2f, .2f}) b.cylinder({x + s, 2.2f, 0}, {x + s, .55f + lean * .2f, lean}, .012f, .012f, 4, iron);
        b.box({x, .54f + lean * .2f, lean}, {.24f, .025f, .1f}, x < 0 ? red : blue);
    }
    return b.data;
}

/// Gemüsebeet mit Reihen: Salat, Tomaten, Blumen.
inline Mesh bed() {
    Builder b;
    b.box({0, .02f, 0}, {1.6f, .14f, 1.05f}, soil);
    for (const float s : {-1.f, 1.f}) { b.box({0, .06f, s * 1.08f}, {1.66f, .16f, .04f}, wood); b.box({s * 1.63f, .06f, 0}, {.04f, .16f, 1.08f}, wood); }
    for (int r = 0; r < 4; ++r)
        for (int i = 0; i < 7; ++i) {
            const float x = -1.35f + .45f * float(i), z = -.75f + .5f * float(r), h = r == 0 ? .95f : .16f + .08f * noise(i + r * 9);
            if (r == 0) { b.cylinder({x, .1f, z}, {x, 1.15f, z}, .012f, .012f, 4, wood); b.cylinder({x, .2f, z}, {x, h, z}, .17f, .08f, 6, leaf * .7f); b.box({x + .1f, .55f, z + .13f}, {.045f, .045f, .045f}, red); }
            else if (r == 3) { b.cylinder({x, .12f, z}, {x, .14f + h, z}, .1f, .06f, 5, leafDark); b.box({x, .2f + h, z}, {.07f, .05f, .07f}, i % 3 == 0 ? red : i % 3 == 1 ? lampLight * .95f : Vec3{.70f, .35f, .75f}); }
            else b.cylinder({x, .13f, z}, {x, .14f + h, z}, .16f, .07f, 6, leaf * (r == 1 ? 1.1f : .8f));
        }
    return b.data;
}

inline Mesh seats() {
    Builder b;
    b.box({0, .03f, 0}, {1.9f, .05f, 1.7f}, stone * .95f);
    b.box({0, .74f, 0}, {.8f, .03f, .5f}, wood);
    for (const float x : {-.7f, .7f}) for (const float z : {-.4f, .4f}) b.post(x, z, 0, .74f, .035f, .035f, woodDark);
    for (const float s : {-1.f, 1.f}) for (const float x : {-.4f, .4f}) {
        b.box({x, .45f, s * .95f}, {.24f, .03f, .23f}, white);
        b.box({x, .78f, s * 1.17f}, {.24f, .3f, .025f}, white);
        for (const float u : {-.2f, .2f}) for (const float v : {-.18f, .18f}) b.post(x + u, s * .95f + v, 0, .45f, .02f, .02f, white);
    }
    b.cylinder({0, 0, 0}, {0, 2.5f, 0}, .025f, .025f, 6, wood);
    for (int i = 0; i < 8; ++i) { // Sonnenschirm
        const float a = .7853982f * float(i), c = a + .7853982f;
        const Vec3 p{1.5f * std::cos(a), 2.1f, 1.5f * std::sin(a)}, q{1.5f * std::cos(c), 2.1f, 1.5f * std::sin(c)}, t{0, 2.55f, 0};
        b.quadOut(p, q, t, t, i % 2 ? white : lampLight * Vec3{.95f, .85f, 1.f}.x, {0, 0, 0});
        b.quadOut(p, q, t, t, i % 2 ? white * .75f : lampLight * .7f, {0, 9.f, 0});
    }
    return b.data;
}

inline Mesh washing() {
    Builder b;
    for (const float x : {-2.2f, 2.2f}) { b.cylinder({x, -.3f, 0}, {x, 2.f, 0}, .04f, .04f, 6, zinc); b.box({x, 1.95f, 0}, {.03f, .03f, .5f}, zinc); }
    const Vec3 cloth[5] = {white, blue, red, {.92f, .82f, .50f}, {.35f, .60f, .45f}};
    for (const float z : {-.4f, .4f}) {
        b.cylinder({-2.2f, 1.97f, z}, {2.2f, 1.97f, z}, .008f, .008f, 3, white);
        for (int i = 0; i < 6; ++i) {
            const int k = i + (z > 0 ? 7 : 0);
            const float x = -1.75f + .7f * float(i), h = .3f + .25f * noise(k), w = .2f + .1f * noise(k, 3.1f);
            b.box({x, 1.97f - h, z}, {w, h, .012f}, cloth[std::size_t(k) % 5]);
        }
    }
    return b.data;
}

inline Mesh sandpit() {
    Builder b;
    b.box({0, .06f, 0}, {.95f, .1f, .95f}, sand);
    for (const float s : {-1.f, 1.f}) { b.box({0, .1f, s * 1.f}, {1.08f, .16f, .08f}, wood); b.box({s * 1.f, .1f, 0}, {.08f, .16f, 1.f}, wood); }
    b.cylinder({.3f, .16f, .2f}, {.3f, .34f, .2f}, .1f, .13f, 8, red);
    b.cylinder({-.35f, .15f, -.2f}, {-.35f, .4f, -.2f}, .3f, .03f, 8, sand * .95f);
    return b.data;
}

} // namespace towerdefense::vorstadt
