// Entwürfe für Konzeptgrafiken (tools/make_konzept_held.py), nicht im Spiel: Drache, Höhle, Kristalle, Feuer.
// Nur im Ziel fuh_konzept enthalten.
#pragma once

#include "../models.hpp"

namespace towerdefense::konzept {

using fuhgl::math::Vec3;
namespace sc = fuhgl::render::sculpt;
using fuhgame::runtime::Model;

const Vec3 stone{.46f, .44f, .41f}, scales{.16f, .42f, .24f}, belly{.80f, .68f, .36f}, wing{.52f, .16f, .10f}, horn{.86f, .80f, .62f}, ember{1.f, .62f, .08f},
    water{.10f, .42f, .52f}, teal{.25f, 1.f, .85f}, earth{.25f, .17f, .10f};

inline fuhgame::project::ModelMaterial mat(const Vec3& c, const char* name) { return {{c.x, c.y, c.z}, name}; }

/// Drache, etwa 9 m lang, Blick nach -Z, Kopf hoch erhoben.
inline Model dragon() {
    sc::Sculpt z;
    const auto tube = [&](std::vector<std::pair<Vec3, float>> way, const Vec3& colour, float soft = .12f) {
        for (std::size_t i = 1; i < way.size(); ++i) z.add(sc::capsule(way[i - 1].first, way[i].first, way[i - 1].second, way[i].second), colour, 0, soft);
    };
    tube({{{0, 1.9f, 1.6f}, .85f}, {{0, 2.1f, .2f}, 1.05f}, {{0, 2.3f, -.9f}, .8f}}, scales, .25f);                                                   // Rumpf
    tube({{{0, 2.4f, -1.0f}, .62f}, {{0, 3.5f, -1.7f}, .46f}, {{0, 4.6f, -1.6f}, .38f}, {{0, 5.3f, -2.1f}, .36f}}, scales, .2f);                       // Hals
    tube({{{0, 1.8f, 1.8f}, .70f}, {{.5f, 1.0f, 3.4f}, .45f}, {{1.8f, .45f, 4.6f}, .30f}, {{3.4f, .35f, 4.6f}, .18f}, {{4.4f, .5f, 3.8f}, .05f}}, scales, .2f); // Schwanz
    z.add(sc::ball({0, 5.45f, -2.35f}, {.42f, .36f, .50f}), scales, 0, .15f); // Kopf
    z.add(sc::capsule({0, 5.42f, -2.6f}, {0, 5.30f, -3.45f}, .30f, .20f), scales, 0, .12f);
    z.add(sc::capsule({0, 5.12f, -2.45f}, {0, 4.80f, -3.25f}, .22f, .13f), scales, 0, .08f); // Unterkiefer
    for (int i = 0; i < 6; ++i) z.add(sc::ball({0, 1.75f + .42f * float(i), -1.35f - .22f * float(i) + .06f * float(i * i)}, {.42f - .03f * float(i), .30f, .34f}), belly, 0, .06f);
    for (const float s : {1.f, -1.f}) {
        tube({{{s * .7f, 1.7f, 1.5f}, .62f}, {{s * 1.15f, .95f, 1.1f}, .42f}, {{s * 1.1f, .3f, 1.7f}, .26f}, {{s * 1.15f, .18f, .9f}, .22f}}, scales, .12f);
        tube({{{s * .7f, 2.0f, -.6f}, .42f}, {{s * 1.1f, 1.1f, -.5f}, .30f}, {{s * 1.05f, .25f, -1.0f}, .20f}, {{s * 1.1f, .15f, -1.5f}, .20f}}, scales, .12f);
    }
    auto body = lighten(z.build(.05f, [](const Vec3&, const Vec3& c) { return c; }), .004f, true);
    fuhglgraphics::procedural::MeshBuilder m;
    m.append(body.mesh);
    for (const float s : {1.f, -1.f}) {
        m.cylinder({s * .2f, 5.7f, -2.1f}, {s * .55f, 6.35f, -1.3f}, .13f, .02f, 6, horn, true);
        m.cylinder({s * .3f, 5.45f, -2.0f}, {s * .75f, 5.6f, -1.4f}, .09f, .02f, 5, horn, true);
        m.box({s * .30f, 5.58f, -2.68f}, {.07f, .06f, .11f}, ember);
        for (int t = 0; t < 5; ++t) {
            m.cylinder({s * (.21f - .02f * float(t)), 5.18f, -2.75f - .16f * float(t)}, {s * (.21f - .02f * float(t)), 4.98f, -2.77f - .16f * float(t)}, .04f, .005f, 4, horn, true);
            m.cylinder({s * (.15f - .015f * float(t)), 5.0f - .06f * float(t), -2.72f - .14f * float(t)}, {s * (.15f - .015f * float(t)), 5.15f - .06f * float(t), -2.72f - .14f * float(t)}, .03f, .005f, 4, horn, true);
        }
        for (const float x : {-.15f, 0.f, .15f}) {
            m.cylinder({s * 1.1f + x, .12f, -1.65f}, {s * 1.1f + 1.4f * x, .03f, -2.0f}, .07f, .01f, 5, horn, true);
            m.cylinder({s * 1.15f + x, .15f, .75f}, {s * 1.15f + 1.4f * x, .03f, .35f}, .08f, .01f, 5, horn, true);
        }
        // Flügel: Arm und vier Finger, dazwischen Haut
        const Vec3 root{s * .7f, 2.9f, -.2f}, elbow{s * 2.4f, 4.9f, .5f}, wrist{s * 3.6f, 6.4f, -.3f};
        const Vec3 tips[5]{{s * 6.9f, 7.2f, .4f}, {s * 6.6f, 4.9f, 1.4f}, {s * 5.1f, 3.3f, 2.0f}, {s * 3.0f, 2.5f, 2.2f}, {s * .8f, 2.5f, 1.4f}};
        m.cylinder(root, elbow, .22f, .15f, 7, scales, true);
        m.cylinder(elbow, wrist, .15f, .11f, 7, scales, true);
        for (int i = 0; i < 4; ++i) m.cylinder(wrist, tips[i], .08f, .02f, 5, scales, true);
        for (int i = 0; i < 4; ++i) {
            const Vec3 sag = (tips[i] + tips[i + 1]) * .5f * .82f + wrist * .18f;
            for (const float side : {-100.f, 100.f}) {
                m.quadOut(wrist, tips[i], sag, sag, wing, {0, 0, side});
                m.quadOut(wrist, sag, tips[i + 1], tips[i + 1], wing, {0, 0, side});
            }
        }
        for (const float side : {-100.f, 100.f}) m.quadOut(wrist, tips[4], root, elbow, wing, {0, 0, side});
    }
    const Vec3 back[]{{0, 5.0f, -1.55f}, {0, 4.3f, -1.2f}, {0, 3.6f, -1.15f}, {0, 3.15f, -.7f}, {0, 3.2f, 0}, {0, 3.05f, .8f}, {0, 2.7f, 1.6f}, {.2f, 2.0f, 2.5f}};
    for (const auto& b : back) m.cylinder(b, b + Vec3{0, .55f, .35f}, .16f, .01f, 4, wing, true); // Rückenstacheln
    Model model{"konzept-drache", {std::move(m.data)}, 0.f};
    model.materials = {mat(scales, "skin"), mat(belly, "skin"), mat(wing, "cloth"), mat(horn, "plain"), mat(ember, "glow")};
    return model;
}

/// Höhlenraum mit 24 m Radius, zur Kamera (+Z) offen: Boden, Wand, Tropfsteine, See.
inline Model cave() {
    fuhglgraphics::procedural::MeshBuilder m;
    const auto noise = [](float a) { return .5f + .5f * std::sin(a * 12.9898f + std::cos(a * 4.1f) * 3.f); };
    m.cylinder({0, -.4f, 0}, {0, .06f, 0}, 60.f, 60.f, 40, stone * .62f, true);
    Kit lumps;
    for (int ring = 0; ring < 3; ++ring)
        for (int i = 0; i < 26; ++i) {
            const float a = 6.2831853f * (float(i) + .5f * float(ring)) / 26.f, open = std::sin(a);
            if (open > .55f) continue; // hier steht die Kamera
            const float r = 24.f + 3.f * float(ring) + 3.f * noise(float(i + 40 * ring)), y = 1.5f + 5.5f * float(ring), size = 3.6f + 1.6f * noise(float(i) + 9.f);
            lumps.add(kit::ball({r * std::cos(a), y, r * std::sin(a)}, {size, size * 1.15f, size}), stone * (.75f + .25f * noise(float(3 * i + ring))));
        }
    m.append(lumps.build().mesh);
    const auto spike = [&](float x, float z, float high, float wide, bool hangs, float top = 17.f) {
        const float y0 = hangs ? top : 0.f, way = hangs ? -1.f : 1.f;
        const Vec3 c = stone * 1.18f;
        m.cylinder({x, y0, z}, {x, y0 + way * high * .35f, z}, wide, wide * .55f, 9, c, false);
        m.cylinder({x, y0 + way * high * .35f, z}, {x + .05f * high, y0 + way * high, z}, wide * .55f, .03f, 9, c * 1.08f, true);
    };
    for (int i = 0; i < 46; ++i) {
        const float a = 2.399963f * float(i), r = 13.f + 9.5f * noise(float(i) * 1.7f);
        if (std::sin(a) > .5f) continue;
        spike(r * std::cos(a), r * std::sin(a), 1.2f + 4.2f * noise(float(i) + .3f), .35f + .75f * noise(float(i) * 2.3f), false);
    }
    for (int i = 0; i < 60; ++i) {
        const float a = 2.399963f * float(i) + 1.f, r = 15.f + 9.f * noise(float(i) * 1.3f);
        if (std::sin(a) > -.15f) continue;
        spike(r * std::cos(a), r * std::sin(a), 3.f + 6.f * noise(float(i) + 5.f), .5f + .7f * noise(float(i) * 3.1f), true);
    }
    for (const float x : {-15.f, 14.5f}) { // Säulen: oben und unten zusammengewachsen
        m.cylinder({x, 0, -11.f}, {x, 6.f, -11.f}, 1.5f, .75f, 12, stone * 1.1f, false);
        m.cylinder({x, 6.f, -11.f}, {x, 16.f, -11.f}, .75f, 1.8f, 12, stone * 1.1f, false);
    }
    m.cylinder({-9.5f, .02f, 6.f}, {-9.5f, .12f, 6.f}, 6.2f, 6.2f, 28, water, true); // Höhlenseen
    m.cylinder({-14.f, .02f, .5f}, {-14.f, .11f, .5f}, 4.2f, 4.2f, 24, water, true);
    m.cylinder({11.f, .02f, 7.5f}, {11.f, .12f, 7.5f}, 3.6f, 3.6f, 22, water, true);
    Model model{"konzept-hoehle", {std::move(m.data)}, 0.f};
    model.materials = {mat(stone, "rock"), mat(water, "plain")};
    return model;
}

inline Model crystals() {
    fuhglgraphics::procedural::MeshBuilder m;
    for (int i = 0; i < 6; ++i) {
        const float a = 1.05f * float(i), lean = .25f + .1f * float(i % 3), high = 1.f + .45f * float((i * 5) % 4);
        const Vec3 foot{.3f * std::cos(a), 0, .3f * std::sin(a)}, tip = foot + Vec3{lean * high * std::cos(a), high, lean * high * std::sin(a)};
        m.cylinder(foot, foot + (tip - foot) * .75f, .13f, .17f, 5, teal, false);
        m.cylinder(foot + (tip - foot) * .75f, tip, .17f, .01f, 5, teal, true);
    }
    Model model{"konzept-kristall", {std::move(m.data)}, 0.f};
    model.lamp = {{0, 1.4f, 0}, {.25f, .9f, .85f}, 16.f, 13.f};
    model.materials = {mat(teal, "glow")};
    return model;
}

/// Nur das Licht des Feueratems; die Flamme zeichnet make_konzept_held.py.
inline Model breath() {
    Kit k;
    k.add(kit::ball({0, 5.05f, -3.1f}, .10f), ember);
    Model model{"konzept-feuer", {k.build().mesh}, 0.f};
    model.lamp = {{0, 3.0f, -6.0f}, {1.f, .48f, .14f}, 34.f, 20.f};
    model.materials = {mat(ember, "glow")};
    return model;
}

/// Hort: Haufen aus Gold mit Schwert und Schild.
inline Model hoard() {
    fuhglgraphics::procedural::MeshBuilder m;
    const Vec3 gold{.95f, .72f, .18f}, steel{.62f, .65f, .70f};
    for (int i = 0; i < 150; ++i) {
        const float a = 2.399963f * float(i), r = 2.5f * std::sqrt(float(i) / 150.f), y = 1.0f * (1.f - r * r / 6.6f);
        m.cylinder({r * std::cos(a), y, r * std::sin(a)}, {r * std::cos(a) + .02f, y + .05f, r * std::sin(a)}, .15f, .15f, 7, gold * (.85f + .15f * std::sin(float(i))), true);
    }
    m.cylinder({0, 0, 0}, {0, .95f, 0}, 2.5f, .35f, 16, gold * .8f, true);
    m.box({.7f, 1.5f, .5f}, {.05f, .85f, .02f}, steel);
    m.box({.7f, 1.95f, .5f}, {.28f, .04f, .04f}, gold);
    Model model{"konzept-hort", {std::move(m.data)}, 0.f};
    model.materials = {mat(steel, "iron"), mat(gold, "plain")};
    return model;
}

inline std::vector<Model> models() {
    auto all = gameModels();
    for (auto&& model : {dragon(), cave(), crystals(), breath(), hoard()}) all.push_back(model);
    return all;
}

} // namespace towerdefense::konzept
