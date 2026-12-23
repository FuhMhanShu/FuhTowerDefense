// Modelle der Bauabschnitte aus fuhgl::render::sculpt: 7 m lang entlang x, Außenseite nach -Z.
#pragma once

#include "props.hpp"

namespace towerdefense::barriers {

using fuhgl::math::Vec3;
namespace sc = fuhgl::render::sculpt;

constexpr float length = 7.f;
const Vec3 bark{.33f, .21f, .11f}, cut{.72f, .54f, .32f}, plank{.45f, .30f, .16f}, rope{.62f, .52f, .33f};

inline float vary(int i, float k) { return std::sin(float(i) * k + 1.3f); }

/// Abgesteckt: Pflöcke mit Seil, liegendes Bauholz.
inline fuhgl::render::MeshData site() {
    sc::Sculpt m;
    for (int i = 0; i < 4; ++i) {
        const float x = -3.3f + 2.2f * float(i);
        m.add(sc::capsule({x, -.3f, 0}, {x + .04f * vary(i, 2.1f), .75f, 0}, .07f, .06f), bark);
        if (i < 3) m.add(sc::capsule({x, .62f, 0}, {x + 2.2f, .62f, 0}, .03f, .03f), rope);
    }
    for (int i = 0; i < 3; ++i) m.add(sc::capsule({-.9f, .1f + (i == 2 ? .19f : 0.f), .5f + .24f * float(i % 2) + (i == 2 ? .12f : 0.f)},
                                                  {1.1f, .1f + (i == 2 ? .19f : 0.f), .55f + .24f * float(i % 2) + (i == 2 ? .12f : 0.f)}, .11f, .1f), bark);
    return lighten(m.build(.04f)).mesh;
}

inline fuhgl::render::MeshData fence() {
    sc::Sculpt m;
    for (int i = 0; i < 6; ++i) {
        const float x = -3.35f + 1.34f * float(i), lean = .05f * vary(i, 1.7f);
        m.add(sc::box({x + lean, .45f, 0}, {.17f, 1.9f + .1f * vary(i, 2.9f), .17f}, .03f), bark);
    }
    for (const float y : {.5f, 1.02f})
        for (int i = 0; i < 3; ++i) { // drei Bretter je Reihe, etwas schief
            const float x = -2.34f + 2.34f * float(i), dy = .05f * vary(i, 3.1f + y);
            m.add(sc::capsule({x - 1.2f, y + dy, -.12f}, {x + 1.2f, y - dy, -.12f}, .085f, .08f), plank);
        }
    return lighten(m.build(.035f)).mesh;
}

inline fuhgl::render::MeshData palisade() {
    sc::Sculpt m;
    for (int i = 0; i < 17; ++i) {
        const float x = -3.34f + .4175f * float(i), h = 2.55f + .13f * vary(i, 2.3f), r = .205f + .015f * vary(i, 4.1f);
        const float lean = .03f * vary(i, 1.9f);
        m.add(sc::capsule({x, -.5f, 0}, {x + lean, h, 0}, r, r), bark);
        m.add(sc::capsule({x + lean, h + .1f, 0}, {x + lean, h + .58f, 0}, r * .92f, .03f), cut); // angespitzt
    }
    for (const float y : {.75f, 1.9f}) m.add(sc::capsule({-3.5f, y, .25f}, {3.5f, y + .05f, .25f}, .1f, .1f), plank);
    for (const float x : {-2.4f, 0.f, 2.4f}) { // Stützen auf der sicheren Seite
        m.add(sc::capsule({x, 1.9f, .3f}, {x, -.2f, 1.35f}, .1f, .11f), plank);
        m.add(sc::ball({x, 1.92f, .27f}, {.16f, .14f, .14f}), rope);
    }
    return lighten(m.build(.065f), .002f).mesh;
}

/// Mauer mit Zinnen und Wehrgang; die Fugen macht die Relieftextur der Engine.
inline Masonry stoneWall() {
    using props::masonry;
    sc::Sculpt m;
    m.add(sc::box({0, .1f, 0}, {7.06f, 1.2f, 1.35f}, .08f), masonry);
    m.add(sc::box({0, 1.3f, 0}, {7.06f, 3.f, 1.05f}, .05f), masonry);
    for (int i = 0; i < 5; ++i) m.add(sc::box({-2.8f + 1.4f * float(i), 3.1f, -.33f}, {.78f, .8f, .38f}, .05f), masonry);
    m.add(sc::box({0, 2.82f, .2f}, {7.06f, .1f, .66f}, .02f), plank);
    for (const float x : {-2.6f, 0.f, 2.6f}) m.add(sc::box({x, 1.f, .62f}, {.5f, 2.6f, .5f}, .08f), masonry); // Pfeiler innen
    return splitMasonry(lighten(m.build(.07f, [](const Vec3& p, const Vec3& c) {
        const float n = std::sin(4.3f * p.x + 1.1f * p.y) * std::sin(3.7f * p.x - 3.9f * p.y);
        return c.x == props::masonry.x && p.y < .55f && n > .35f ? props::moss : c;
    })).mesh, masonry);
}

} // namespace towerdefense::barriers
