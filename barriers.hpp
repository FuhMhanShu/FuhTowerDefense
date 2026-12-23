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

inline fuhgl::render::MeshData fence(bool damaged = false) {
    sc::Sculpt m;
    for (int i = 0; i < 6; ++i) {
        if (damaged && i == 3) continue;
        const float x = -3.35f + 1.34f * float(i), lean = .05f * vary(i, 1.7f);
        m.add(sc::box({x + lean, .45f, 0}, {.17f, 1.9f + .1f * vary(i, 2.9f), .17f}, .03f), bark);
    }
    for (const float y : {.5f, 1.02f})
        for (int i = 0; i < 3; ++i) { // drei Bretter je Reihe, etwas schief
            const float x = -2.34f + 2.34f * float(i);
            float dy = .05f * vary(i, 3.1f + y);
            if (damaged && i == 1) { // Bretter hängen herunter, eines liegt am Boden
                if (y > 1.f) { m.add(sc::capsule({x - 1.f, .08f, .5f}, {x + 1.1f, .1f, .9f}, .085f, .08f), plank); continue; }
                dy = .38f;
            }
            m.add(sc::capsule({x - 1.2f, y + dy, -.12f}, {x + 1.2f, y - dy, -.12f}, .085f, .08f), plank);
        }
    return lighten(m.build(.035f)).mesh;
}

inline fuhgl::render::MeshData palisade(bool damaged = false) {
    sc::Sculpt m;
    for (int i = 0; i < 17; ++i) {
        const float x = -3.34f + .4175f * float(i), r = .205f + .015f * vary(i, 4.1f);
        const float lean = .03f * vary(i, 1.9f);
        float h = 2.55f + .13f * vary(i, 2.3f);
        if (damaged && i >= 6 && i <= 10) { // eingeschlagene Stämme, gesplittert
            h = .9f + .35f * vary(i, 2.7f);
            m.add(sc::capsule({x, -.5f, 0}, {x + lean, h, 0}, r, r * .8f), bark);
            m.add(sc::capsule({x + lean, h, 0}, {x + lean + .06f * vary(i, 5.f), h + .3f, .05f}, r * .7f, .02f), cut);
            continue;
        }
        m.add(sc::capsule({x, -.5f, 0}, {x + lean, h, 0}, r, r), bark);
        m.add(sc::capsule({x + lean, h + .1f, 0}, {x + lean, h + .58f, 0}, r * .92f, .03f), cut); // angespitzt
    }
    m.add(sc::capsule({-3.5f, .75f, .25f}, {3.5f, .8f, .25f}, .1f, .1f), plank);
    if (!damaged) m.add(sc::capsule({-3.5f, 1.9f, .25f}, {3.5f, 1.95f, .25f}, .1f, .1f), plank);
    else {
        m.add(sc::capsule({-3.5f, 1.9f, .25f}, {-1.1f, 1.8f, .3f}, .1f, .08f), plank);
        m.add(sc::capsule({1.2f, 1.75f, .3f}, {3.5f, 1.95f, .25f}, .08f, .1f), plank);
        for (const float z : {.8f, 1.25f}) m.add(sc::capsule({-1.1f, .16f, z + .3f}, {1.f, .2f, z}, .19f, .17f), bark);
    }
    for (const float x : {-2.4f, 0.f, 2.4f}) { // Stützen auf der sicheren Seite
        if (damaged && x == 0.f) continue;
        m.add(sc::capsule({x, 1.9f, .3f}, {x, -.2f, 1.35f}, .1f, .11f), plank);
        m.add(sc::ball({x, 1.92f, .27f}, {.16f, .14f, .14f}), rope);
    }
    return lighten(m.build(.065f), .002f).mesh;
}

/// Mauer mit Zinnen und Wehrgang; die Fugen macht die Relieftextur der Engine.
inline Masonry stoneWall(bool damaged = false) {
    using props::masonry;
    sc::Sculpt m;
    m.add(sc::box({0, .1f, 0}, {7.06f, 1.2f, 1.35f}, .08f), masonry);
    m.add(sc::box({0, 1.3f, 0}, {7.06f, 3.f, 1.05f}, .05f), masonry);
    for (int i = 0; i < 5; ++i) m.add(sc::box({-2.8f + 1.4f * float(i), 3.1f, -.33f}, {.78f, .8f, .38f}, .05f), masonry);
    m.add(sc::box({0, 2.82f, .2f}, {7.06f, .1f, .66f}, .02f), plank);
    for (const float x : {-2.6f, 0.f, 2.6f}) m.add(sc::box({x, 1.f, .62f}, {.5f, 2.6f, .5f}, .08f), masonry); // Pfeiler innen
    if (damaged) { // Bresche von oben, Schutt davor und dahinter
        m.cut(sc::ball({.3f, 3.1f, 0}, {1.7f, 1.75f, 1.6f}), masonry);
        m.cut(sc::ball({-1.1f, 3.2f, 0}, {1.f, .9f, 1.5f}), masonry);
        for (int i = 0; i < 9; ++i)
            m.add(sc::box({-1.5f + .42f * float(i), .16f + .08f * vary(i, 3.3f), (i % 2 ? -1.05f : 1.1f) + .25f * vary(i, 2.1f)},
                          {.46f + .1f * vary(i, 1.7f), .36f, .4f}, .08f), masonry);
    }
    return splitMasonry(lighten(m.build(.07f, [](const Vec3& p, const Vec3& c) {
        const float n = std::sin(4.3f * p.x + 1.1f * p.y) * std::sin(3.7f * p.x - 3.9f * p.y);
        return c.x == props::masonry.x && p.y < .55f && n > .35f ? props::moss : c;
    })).mesh, masonry);
}

} // namespace towerdefense::barriers
