// Kulissen für Markneukirchen: die Riesengeige, die mit dem Riss kam, und der Pavillon der Stadtpfeifer. Beide sperren den halben Markt,
// die Mauern stehen in den Lücken daneben. Gesetzt von tools/make_markneukirchen.py.
#pragma once

#include "band.hpp"
#include "props.hpp"

#include <cmath>

namespace towerdefense::musikstadt {

using band::bar;
using fuhgl::math::Vec3;
using fuhglgraphics::procedural::MeshBuilder;

const Vec3 paving{.50f, .47f, .43f}, step{.60f, .57f, .52f}, timber{.42f, .26f, .13f}, tile{.62f, .22f, .15f}, cloth{.80f, .16f, .12f}, cream{.93f, .87f, .70f};

inline void ring(MeshBuilder& m, float y0, float y1, float r0, float r1, int sides, const Vec3& colour, bool lid) { m.cylinder({0, y0, 0}, {0, y1, 0}, r0, r1, sides, colour, lid); }

/// 9 m hoch, steht schräg im geborstenen Pflaster. Boden 8 m breit.
inline fuhgl::render::MeshData giantViolin() {
    MeshBuilder m;
    ring(m, -.6f, .35f, 3.9f, 3.7f, 14, paving, true);
    ring(m, .35f, .75f, 2.9f, 2.7f, 12, step, true);
    band::violin(m, {0, .45f, .45f}, {-.55f, 9.f, -1.3f}, 10.4f);
    for (int i = 0; i < 4; ++i) { // vier Saiten über den Steg
        const float x = -.27f + .18f * float(i);
        bar(m, {x, 1.75f, 1.02f}, {x * .6f - .42f, 8.0f, -.42f}, .022f, band::string, 4);
    }
    m.box({-.13f, 2.65f, .88f}, {.62f, .28f, .06f}, cream); // Steg
    for (int i = 0; i < 11; ++i) { // Trümmer vom Aufschlag
        const float a = .5712f * float(i) + .2f, r = 2.1f + .9f * std::fabs(std::sin(2.3f * float(i)));
        m.box({r * std::cos(a), .55f + .1f * std::sin(3.f * float(i)), r * std::sin(a)}, {.28f + .1f * std::sin(float(i)), .22f, .24f}, i % 3 ? paving : step);
    }
    // Der Bogen lehnt daneben
    bar(m, {2.6f, .5f, 1.9f}, {.9f, 6.6f, -.2f}, .07f, timber, 6);
    bar(m, {2.42f, .55f, 2.0f}, {.86f, 6.4f, .0f}, .035f, cream, 4);
    return m.data;
}

/// Achteckiges Podest mit Zeltdach, Wimpeln und Notenpulten; 8 m breit.
inline fuhgl::render::MeshData pavilion() {
    MeshBuilder m;
    ring(m, -.8f, .55f, 3.95f, 3.85f, 8, paving, true);
    ring(m, .55f, .72f, 3.75f, 3.75f, 8, timber, true);
    for (int i = 0; i < 8; ++i) {
        const float a = .7853982f * float(i) + .3926991f, b = a + .7853982f;
        const Vec3 foot{3.4f * std::cos(a), .72f, 3.4f * std::sin(a)}, next{3.4f * std::cos(b), .72f, 3.4f * std::sin(b)};
        m.cylinder(foot, foot + Vec3{0, 3.1f, 0}, .12f, .10f, 6, timber, true);
        if (i != 1) { // vorne offen
            bar(m, foot + Vec3{0, .95f, 0}, next + Vec3{0, .95f, 0}, .05f, timber, 4);
            for (int k = 1; k < 4; ++k) { const Vec3 at = foot + (next - foot) * (.25f * float(k)); bar(m, at, at + Vec3{0, .95f, 0}, .035f, cream, 4); }
        }
        for (int k = 0; k < 4; ++k) { // Wimpel zwischen den Pfosten
            const float t = (float(k) + .5f) / 4.f, sag = .35f * std::sin(3.1415927f * t);
            const Vec3 at = foot + (next - foot) * t + Vec3{0, 3.0f - sag, 0}, way = (next - foot) * .07f;
            m.quadOut(at - way, at + way, at + Vec3{0, -.42f, 0}, at + Vec3{0, -.42f, 0}, (i + k) % 2 ? cloth : band::brassy, {0, 2.5f, 0});
            m.quadOut(at + way, at - way, at + Vec3{0, -.42f, 0}, at + Vec3{0, -.42f, 0}, (i + k) % 2 ? cloth : band::brassy, at * 2.f);
        }
        const Vec3 ea{4.2f * std::cos(a), 3.72f, 4.2f * std::sin(a)}, eb{4.2f * std::cos(b), 3.72f, 4.2f * std::sin(b)}, top{0, 6.1f, 0};
        m.quadOut(ea, eb, top, top, i % 2 ? cloth : cream, {0, 2.f, 0});
        m.quadOut(eb, ea, top, top, i % 2 ? cloth : cream, {0, 9.f, 0});
    }
    m.cylinder({0, 6.0f, 0}, {0, 6.9f, 0}, .10f, .05f, 6, timber, true);
    band::note(m, {-.35f, 7.1f, 0}, 3.4f, band::brassy, true); // Wetterfahne
    for (int i = 0; i < 3; ++i) { // Pulte
        const float a = 3.6f + .9f * float(i);
        const Vec3 at{1.7f * std::cos(a), .72f, 1.7f * std::sin(a)};
        bar(m, at, at + Vec3{0, 1.0f, 0}, .035f, timber, 4);
        m.box(at + Vec3{0, 1.15f, 0}, {.30f, .20f, .03f}, cream);
    }
    return m.data;
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::project::ModelSolid;
    using fuhgame::runtime::Model;
    Model violin{"riesengeige", {giantViolin()}, 0.f}, stage{"musikpavillon", {pavilion()}, 0.f};
    violin.lamp = {{1.8f, 1.6f, 2.2f}, {.45f, .95f, 1.f}, 5.f, 15.f}; // schimmert noch vom Riss
    stage.lamp = props::flame(.2f, 3.0f, 7.f, 17.f);
    violin.solid = stage.solid = ModelSolid::Box; // als Klotz, sonst liefe die Horde über den Sockel
    return {violin, stage};
}

} // namespace towerdefense::musikstadt
