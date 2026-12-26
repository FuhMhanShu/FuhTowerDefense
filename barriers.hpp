// Modelle der Bauabschnitte aus fuhgl::render::sculpt: 7 m lang entlang x, Außenseite nach -Z.
#pragma once

#include "kit.hpp"

#include "props.hpp"

namespace towerdefense::barriers {

using fuhgl::math::Vec3;
namespace sc = fuhgl::render::sculpt;

constexpr float length = 7.f;
const Vec3 bark{.33f, .21f, .11f}, cut{.72f, .54f, .32f}, plank{.45f, .30f, .16f}, rope{.62f, .52f, .33f};

inline float vary(int i, float k) { return std::sin(float(i) * k + 1.3f); }

/// Abgesteckt: Pflöcke mit Seil, liegendes Bauholz.
inline fuhgl::render::MeshData site() {
    Kit m;
    for (int i = 0; i < 4; ++i) {
        const float x = -3.3f + 2.2f * float(i);
        m.add(kit::capsule({x, -.3f, 0}, {x + .04f * vary(i, 2.1f), .75f, 0}, .07f, .06f), bark);
        if (i < 3) m.add(kit::capsule({x, .62f, 0}, {x + 2.2f, .62f, 0}, .03f, .03f), rope);
    }
    for (int i = 0; i < 3; ++i) m.add(kit::capsule({-.9f, .1f + (i == 2 ? .19f : 0.f), .5f + .24f * float(i % 2) + (i == 2 ? .12f : 0.f)},
                                                  {1.1f, .1f + (i == 2 ? .19f : 0.f), .55f + .24f * float(i % 2) + (i == 2 ? .12f : 0.f)}, .11f, .1f), bark);
    return lighten(m.build(.04f)).mesh;
}

inline fuhgl::render::MeshData fence(bool damaged = false) {
    Kit m;
    for (int i = 0; i < 6; ++i) {
        if (damaged && i == 3) continue;
        const float x = -3.35f + 1.34f * float(i), lean = .05f * vary(i, 1.7f);
        m.add(kit::box({x + lean, .45f, 0}, {.13f, 1.9f + .1f * vary(i, 2.9f), .13f}, .03f), bark);
    }
    for (const float y : {.5f, 1.02f})
        for (int i = 0; i < 3; ++i) { // drei Bretter je Reihe, etwas schief
            const float x = -2.34f + 2.34f * float(i);
            float dy = .05f * vary(i, 3.1f + y);
            if (damaged && i == 1) { // Bretter hängen herunter, eines liegt am Boden
                if (y > 1.f) { m.add(kit::capsule({x - 1.f, .08f, .5f}, {x + 1.1f, .1f, .9f}, .058f, .052f), plank); continue; }
                dy = .38f;
            }
            m.add(kit::capsule({x - 1.2f, y + dy, -.12f}, {x + 1.2f, y - dy, -.1f}, .058f, .052f), plank);
        }
    return lighten(m.build(.035f)).mesh;
}

inline fuhgl::render::MeshData palisade(bool damaged = false) {
    Kit m;
    for (int i = 0; i < 26; ++i) {
        const float x = -3.375f + .27f * float(i), r = .128f + .006f * vary(i, 4.1f);
        const float lean = .03f * vary(i, 1.9f);
        float h = 2.55f + .13f * vary(i, 2.3f);
        if (damaged && i >= 9 && i <= 16) { // eingeschlagene Stämme, gesplittert
            h = .9f + .35f * vary(i, 2.7f);
            m.add(kit::capsule({x, -.5f, 0}, {x + lean, h, 0}, r, r * .8f), bark);
            m.add(kit::capsule({x + lean, h, 0}, {x + lean + .06f * vary(i, 5.f), h + .3f, .05f}, r * .7f, .02f), cut);
            continue;
        }
        m.add(kit::capsule({x, -.5f, 0}, {x + lean, h, 0}, r, r), bark);
        m.add(kit::capsule({x + lean, h + .1f, 0}, {x + lean, h + .42f, 0}, r * .92f, .025f), cut); // angespitzt
    }
    m.add(kit::capsule({-3.5f, .75f, .25f}, {3.5f, .8f, .25f}, .1f, .1f), plank);
    if (!damaged) m.add(kit::capsule({-3.5f, 1.9f, .25f}, {3.5f, 1.95f, .25f}, .1f, .1f), plank);
    else {
        m.add(kit::capsule({-3.5f, 1.9f, .25f}, {-1.1f, 1.8f, .3f}, .1f, .08f), plank);
        m.add(kit::capsule({1.2f, 1.75f, .3f}, {3.5f, 1.95f, .25f}, .08f, .1f), plank);
        for (const float z : {.8f, 1.25f}) m.add(kit::capsule({-1.1f, .16f, z + .3f}, {1.f, .2f, z}, .19f, .17f), bark);
    }
    for (const float x : {-2.4f, 0.f, 2.4f}) { // Stützen auf der sicheren Seite
        if (damaged && x == 0.f) continue;
        m.add(kit::capsule({x, 1.9f, .3f}, {x, -.2f, 1.35f}, .1f, .11f), plank);
        m.add(kit::ball({x, 1.92f, .27f}, {.16f, .14f, .14f}), rope);
    }
    return lighten(m.build(.04f), .001f).mesh;
}

/// Tor mit 3,8 m Durchfahrt: seitlich Stämme, darüber ein Balken mit Dach. `iron`: Beschläge und dickere Pfosten.
inline fuhgl::render::MeshData gate(bool iron, bool open, bool damaged = false) {
    Kit m;
    const float post = iron ? .3f : .24f;
    for (const float side : {-1.f, 1.f}) {
        const float x = 2.22f * side;
        m.add(kit::box({x, 1.55f, 0}, {2.f * post, 4.1f, 2.f * post}, .05f), bark);
        if (iron) for (const float y : {.5f, 1.7f, 2.9f}) m.add(kit::box({x, y, 0}, {2.f * post + .07f, .16f, 2.f * post + .07f}, .03f), props::iron);
        for (int i = 0; i < 4; ++i) { // Stämme bis zum nächsten Abschnitt
            const float at = side * (2.58f + .27f * float(i)), h = 2.6f + .12f * vary(i, 2.3f + side);
            m.add(kit::capsule({at, -.5f, 0}, {at, h, 0}, .137f, .137f), bark);
            m.add(kit::capsule({at, h + .1f, 0}, {at, h + .42f, 0}, .126f, .025f), cut);
        }
        m.add(kit::capsule({x, 2.4f, .3f}, {x, -.2f, 1.5f}, .1f, .11f), plank);
        m.add(kit::capsule({x, 2.75f, 0}, {x - side * .7f, 3.42f, 0}, .09f, .09f), plank);
        // Torflügel an der Angel, offen nach innen geschwenkt.
        const float turn = open ? 1.45f : damaged && side > 0.f ? .32f : 0.f, c = std::cos(turn), s = std::sin(turn);
        const float hinge = side * (2.2f - post);
        const auto leaf = [&](float along, float y, float out) { // along: von der Angel zur Mitte
            return Vec3{hinge - side * along * c, y, along * s + out};
        };
        for (int i = 0; i < 6; ++i) {
            const float at = .17f + .315f * float(i);
            if (damaged && side < 0.f && (i == 3 || i == 4)) // abgebrochene Bretter
                m.add(kit::capsule(leaf(at, .2f, 0), leaf(at, .75f, .03f), .13f, .05f), plank);
            else m.add(kit::capsule(leaf(at, .22f, 0), leaf(at, 2.5f + .05f * vary(i, 3.1f), 0), .15f, .15f), i % 2 ? plank : bark);
        }
        const Vec3 band = iron ? props::iron : cut;
        for (const float y : {.65f, 2.05f}) m.add(kit::capsule(leaf(.05f, y, -.13f), leaf(1.8f, y, -.13f), .075f, .075f), band);
        m.add(kit::capsule(leaf(.15f, .75f, -.13f), leaf(1.7f, 1.95f, -.13f), .065f, .065f), band);
    }
    m.add(kit::box({0, 3.5f, 0}, {5.1f, .3f, .36f}, .05f), bark);
    for (const float z : {-.32f, .32f}) // Schindeldach
        for (int i = 0; i < 9; ++i) {
            const float x = -2.4f + .6f * float(i), dy = .03f * vary(i, 2.7f + z);
            m.add(kit::capsule({x, 4.02f + dy, z * .12f}, {x, 3.68f + dy, z * 1.9f}, .19f, .17f), i % 3 ? plank : bark);
        }
    m.add(kit::capsule({-2.75f, 4.12f, 0}, {2.75f, 4.12f, 0}, .11f, .11f), bark);
    return lighten(m.build(.05f), .0012f).mesh;
}

/// Abgesteckter Graben: nur Pflöcke und Seil.
inline fuhgl::render::MeshData ditchSite() {
    Kit m;
    for (const float z : {-1.2f, 1.2f})
        for (int i = 0; i < 4; ++i) {
            const float x = -3.2f + 2.13f * float(i);
            m.add(kit::capsule({x, -.3f, z}, {x + .03f * vary(i, 2.f + z), .42f, z}, .06f, .05f), bark);
            if (i < 3) m.add(kit::capsule({x, .34f, z}, {x + 2.13f, .34f, z}, .03f, .03f), rope);
        }
    m.add(kit::ball({2.4f, .05f, 0}, {.6f, .3f, .5f}), Vec3{.24f, .16f, .09f}); // erster Aushub
    m.add(kit::capsule({2.3f, .1f, .1f}, {2.75f, 1.15f, -.2f}, .035f, .035f), cut);
    return lighten(m.build(.04f)).mesh;
}

/// Graben mit Wällen und Spießen zum Feind. Das Gelände bleibt, wie es ist: Die Tiefe machen die Wälle
/// und das dunkle Wasser dazwischen.
inline fuhgl::render::MeshData ditch() {
    Kit m;
    const Vec3 earth{.25f, .17f, .10f}, mud{.045f, .05f, .045f};
    for (const float side : {-1.f, 1.f})
        for (int i = 0; i < 9; ++i) {
            const float x = -3.05f + .76f * float(i), h = .56f + .09f * vary(i, 2.3f + side);
            m.add(kit::ball({x, .02f, side * (1.14f + .05f * vary(i, 3.7f))}, {.62f, h, .44f}), i % 4 == 2 ? props::moss : earth);
        }
    m.add(kit::box({0, .08f, 0}, {6.9f, .44f, 1.7f}, .04f), mud); // über dem Pflaster
    for (int i = 0; i < 9; ++i) { // Spieße, abwechselnd steil und flach
        const float x = -3.1f + .77f * float(i), up = i % 2 ? .95f : 1.3f, lean = .06f * vary(i, 1.9f);
        m.add(kit::capsule({x, 0, .55f}, {x + lean, up * .8f, -.75f}, .09f, .08f), bark);
        m.add(kit::capsule({x + lean, up * .8f, -.75f}, {x + lean, up, -1.08f}, .075f, .015f), cut);
    }
    return lighten(m.build(.05f), .003f).mesh;
}

/// Ölgraben: statt Wasser schwarzes Öl bis zum Rand, am Ende steht ein Fass mit Kelle. `burnt`: verkohlt und fast leer.
inline fuhgl::render::MeshData oilDitch(bool burnt = false) {
    Kit m;
    const Vec3 earth = burnt ? Vec3{.09f, .08f, .07f} : Vec3{.25f, .17f, .10f}, oil{.05f, .035f, .045f}, char_{.07f, .06f, .055f};
    for (const float side : {-1.f, 1.f})
        for (int i = 0; i < 9; ++i) {
            const float x = -3.05f + .76f * float(i), h = .56f + .09f * vary(i, 2.3f + side);
            m.add(kit::ball({x, .02f, side * (1.14f + .05f * vary(i, 3.7f))}, {.62f, h, .44f}), earth);
        }
    m.add(kit::box({0, burnt ? .02f : .14f, 0}, {6.9f, .44f, 1.7f}, .04f), oil);
    if (!burnt)
        for (int i = 0; i < 6; ++i) m.add(kit::ball({-2.6f + 1.05f * float(i), .355f, .28f * vary(i, 2.9f)}, {.34f, .014f, .16f}), i % 2 ? Vec3{.42f, .30f, .48f} : Vec3{.24f, .38f, .46f}); // schillert
    for (int i = 0; i < 9; ++i) {
        const float x = -3.1f + .77f * float(i), up = (i % 2 ? .95f : 1.3f) * (burnt ? .62f : 1.f), lean = .06f * vary(i, 1.9f);
        m.add(kit::capsule({x, 0, .55f}, {x + lean, up * .8f, -.75f}, .09f, .08f), burnt ? char_ : bark);
        m.add(kit::capsule({x + lean, up * .8f, -.75f}, {x + lean, up, -1.08f}, .075f, .015f), burnt ? char_ : cut);
    }
    m.add(kit::capsule({3.15f, .55f, .95f}, {3.15f, 1.25f, .95f}, .34f, .34f), plank); // Vorratsfass
    for (const float y : {.68f, 1.12f}) m.add(kit::capsule({3.15f, y, .95f}, {3.15f, y + .06f, .95f}, .37f, .37f), props::iron);
    m.add(kit::capsule({3.0f, 1.45f, .9f}, {2.6f, 1.95f, .6f}, .035f, .035f), cut);
    return lighten(m.build(.05f), .003f).mesh;
}

/// Mauer mit Zinnen und Wehrgang; die Fugen macht die Relieftextur der Engine.
inline Masonry stoneWall(bool damaged = false) {
    using props::masonry;
    if (!damaged) { // aus Kästen; erst die Bresche braucht ein Voxelnetz
        fuhglgraphics::procedural::MeshBuilder wall, rest;
        wall.box({0, .1f, 0}, {3.53f, .6f, .675f}, masonry);
        wall.box({0, 1.3f, 0}, {3.53f, 1.5f, .525f}, masonry);
        wall.box({0, 3.f, -.33f}, {3.53f, .4f, .19f}, masonry);
        for (int i = 0; i < 5; ++i) wall.box({-2.8f + 1.4f * float(i), 3.7f, -.33f}, {.39f, .3f, .19f}, masonry);
        for (const float x : {-2.6f, 0.f, 2.6f}) wall.box({x, 1.f, .62f}, {.25f, 1.3f, .25f}, masonry);
        rest.box({0, 2.82f, .2f}, {3.53f, .05f, .33f}, plank);
        for (int i = 0; i < 6; ++i) rest.box({-3.f + 1.15f * float(i), .12f + .05f * vary(i, 2.f), i % 2 ? .69f : -.69f}, {.3f, .2f, .03f}, props::moss);
        return {std::move(rest.data), std::move(wall.data)};
    }
    sc::Sculpt m;
    m.add(sc::box({0, .1f, 0}, {7.06f, 1.2f, 1.35f}, .08f), masonry);
    m.add(sc::box({0, 1.3f, 0}, {7.06f, 3.f, 1.05f}, .05f), masonry);
    for (int i = 0; i < 5; ++i) m.add(sc::box({-2.8f + 1.4f * float(i), 3.35f, -.33f}, {.78f, 1.3f, .38f}, .05f), masonry);
    m.add(sc::box({0, 3.f, -.33f}, {7.06f, .8f, .38f}, .05f), masonry); // Brüstung zwischen den Zinnen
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
    }), .001f, true).mesh, masonry); // genau: an den Farbgrenzen trennt sich das Mauerwerk
}

} // namespace towerdefense::barriers
