// M4: Rollstein auf seiner Rampe, Pulverfass, Explosion und Balkenfalle aus fuhgl::render::sculpt.
#pragma once

#include "weapons.hpp"

namespace towerdefense::trapmodels {

using namespace weapons;

const Vec3 stave{.42f, .24f, .11f}, hoop{.20f, .21f, .24f}, chalk{.80f, .74f, .62f}, fire{1.f, .45f, .06f}, glow{1.f, .85f, .30f}, smoke{.13f, .12f, .12f}, cloud{.24f, .22f, .21f};

inline void ramp(sc::Sculpt& m) {
    for (const float s : {-1.f, 1.f}) { // zwei Balken, vorn flach auslaufend
        m.add(sc::capsule({s * .55f, .5f, 1.1f}, {s * .55f, .42f, .1f}, .13f, .13f), wood);
        m.add(sc::capsule({s * .55f, .42f, .1f}, {s * .55f, .06f, -1.9f}, .13f, .1f), wood);
        m.add(sc::capsule({s * .55f, .45f, 1.f}, {s * .75f, -.1f, 1.25f}, .1f, .1f), beam);
        m.add(sc::capsule({s * .55f, .4f, 0.f}, {s * .75f, -.1f, 0.f}, .1f, .1f), beam);
    }
    for (const float z : {1.f, 0.f}) m.add(sc::capsule({-.7f, .25f, z}, {.7f, .25f, z}, .08f, .08f), beam);
}

inline void stone(sc::Sculpt& m, Vec3 c, float r) {
    m.add(sc::ball(c, r * .93f), rock);
    for (int i = 0; i < 11; ++i) { // Buckel rundum, damit man das Rollen sieht
        const float a = 2.4f * float(i), y = 1.f - 2.f * (float(i) + .5f) / 11.f, w = std::sqrt(1.f - y * y);
        const Vec3 out{w * std::cos(a), y, w * std::sin(a)};
        m.add(sc::ball(c + out * (r * .74f), r * (.30f + .05f * vary(i, 2.1f))), i % 3 == 0 ? dust : i % 3 == 1 ? rock : Vec3{.32f, .31f, .30f});
    }
}

inline fuhgl::render::MeshData boulderSite() {
    sc::Sculpt m;
    ramp(m);
    return lighten(m.build(.05f), .002f).mesh;
}
inline fuhgl::render::MeshData boulderArmed(float r) {
    sc::Sculpt m;
    ramp(m);
    stone(m, {0, r + .5f, .35f}, r);
    m.add(sc::box({0, .5f, -.55f}, {1.3f, .3f, .2f}, .04f), stave); // Keil, der ihn hält
    m.add(sc::capsule({.3f, .55f, -.55f}, {1.3f, .9f, -.75f}, .05f, .05f), rope);
    return lighten(m.build(.06f), .003f).mesh;
}
inline fuhgl::render::MeshData boulderStone(float r) {
    sc::Sculpt m;
    stone(m, {0, 0, 0}, r);
    return lighten(m.build(.07f), .004f).mesh;
}

inline fuhgl::render::MeshData barrelSite() { // Kreidekreis aus Steinchen
    sc::Sculpt m;
    for (int i = 0; i < 12; ++i) {
        const float a = .5236f * float(i);
        m.add(sc::ball({.72f * std::cos(a), .03f, .72f * std::sin(a)}, {.11f, .06f + .02f * vary(i, 1.7f), .11f}), i % 3 ? chalk : rock);
    }
    m.add(sc::capsule({-.3f, .05f, -.3f}, {.3f, .05f, .3f}, .05f, .05f), stave);
    m.add(sc::capsule({.3f, .05f, -.3f}, {-.3f, .05f, .3f}, .05f, .05f), stave);
    return lighten(m.build(.05f), .002f).mesh;
}
inline fuhgl::render::MeshData barrelArmed() {
    sc::Sculpt m;
    m.add(sc::capsule({0, .35f, 0}, {0, .95f, 0}, .46f, .46f), stave);
    m.cut(sc::box({0, 1.55f, 0}, {2.f, .7f, 2.f}), stave);
    m.cut(sc::box({0, -.3f, 0}, {2.f, .6f, 2.f}), stave);
    for (int i = 0; i < 12; ++i) { // Fugen zwischen den Dauben
        const float a = .5236f * float(i);
        m.cut(sc::capsule({.49f * std::cos(a), 0, .49f * std::sin(a)}, {.49f * std::cos(a), 1.3f, .49f * std::sin(a)}, .035f, .035f), smoke);
    }
    for (const float y : {.2f, .62f, 1.04f}) m.add(sc::ball({0, y, 0}, {.5f, .075f, .5f}), hoop);
    m.add(sc::ball({0, .72f, -.44f}, {.2f, .2f, .06f}), chalk); // heller Fleck: Vorsicht, Pulver
    m.add(sc::ball({0, .74f, -.49f}, {.08f, .09f, .04f}), smoke);
    m.add(sc::capsule({.1f, 1.15f, 0}, {.2f, 1.42f, .05f}, .03f, .02f), rope); // Lunte
    m.add(sc::ball({.2f, 1.45f, .05f}, .05f), fire);
    return lighten(m.build(.04f), .002f).mesh;
}

/// Pfosten der Balkenfalle mit Streben; der Balken dreht sich in Höhe `beamHub` darum.
inline void beamStand(sc::Sculpt& m) {
    m.add(sc::capsule({0, -.4f, 0}, {0, beamHub + .75f, 0}, .19f, .15f), wood);
    for (int i = 0; i < 4; ++i) {
        const float a = 1.5708f * float(i) + .785f, c = std::cos(a), s = std::sin(a);
        m.add(sc::capsule({.85f * c, -.1f, .85f * s}, {.12f * c, beamHub - .4f, .12f * s}, .09f, .08f), beam);
        m.add(sc::capsule({.85f * c, .04f, .85f * s}, {-.85f * c, .04f, -.85f * s}, .08f, .08f), beam);
    }
    m.add(sc::ball({0, beamHub + .78f, 0}, {.21f, .1f, .21f}), hoop);
    m.add(sc::ball({0, beamHub - .28f, 0}, {.26f, .07f, .26f}), hoop); // Lager
}
/// Der Balken selbst, um seine Nabe: nach -Z der Schlagarm mit Eisen und Dornen, hinten das Gegengewicht.
inline void beamArm(sc::Sculpt& m, float length, float y) {
    m.add(sc::capsule({0, y, 1.f}, {0, y, -length + .2f}, .17f, .2f), stave);
    m.add(sc::box({0, y, 1.05f}, {.62f, .56f, .5f}, .08f), rock);
    m.add(sc::ball({0, y, 0}, {.3f, .24f, .3f}), hoop);
    for (int i = 0; i < 4; ++i) m.add(sc::ball({0, y, -length + .25f + .72f * float(i)}, {.25f, .25f, .07f}), hoop);
    for (int i = 0; i < 6; ++i) { // Dornen auf beiden Seiten
        const float z = -length + .55f + .36f * float(i);
        for (const float s : {-1.f, 1.f}) m.add(sc::capsule({.1f * s, y, z}, {.46f * s, y + .03f * vary(i, 1.9f), z}, .06f, .012f), chalk);
    }
    m.add(sc::capsule({0, y - .1f, -length + .1f}, {0, y + .1f, -length + .1f}, .2f, .2f), hoop);
}
inline fuhgl::render::MeshData beamSite(float length) { // Baustelle: Balken liegt neben dem Loch
    sc::Sculpt m;
    for (int i = 0; i < 10; ++i) {
        const float a = .6283f * float(i);
        m.add(sc::ball({.55f * std::cos(a), .03f, .55f * std::sin(a)}, {.13f, .08f + .02f * vary(i, 1.7f), .13f}), i % 3 ? dust : rock);
    }
    m.add(sc::capsule({.9f, .14f, .8f}, {.75f, .14f, .8f - .7f * length}, .15f, .15f), stave);
    m.add(sc::capsule({-.8f, .1f, .7f}, {-.95f, .1f, -1.2f}, .1f, .1f), wood);
    return lighten(m.build(.05f), .002f).mesh;
}
inline fuhgl::render::MeshData beamPost() {
    sc::Sculpt m;
    beamStand(m);
    return lighten(m.build(.045f), .002f).mesh;
}
inline fuhgl::render::MeshData beamArmed(float length) {
    sc::Sculpt m;
    beamStand(m);
    beamArm(m, length, beamHub);
    m.add(sc::capsule({0, beamHub + .7f, 0}, {0, beamHub + .15f, -.75f * length}, .03f, .03f), rope); // Spannseil
    return lighten(m.build(.045f), .0015f).mesh;
}
inline fuhgl::render::MeshData beamLog(float length) {
    sc::Sculpt m;
    beamArm(m, length, 0.f);
    return lighten(m.build(.045f), .0015f).mesh;
}

/// Feuerball, dann Rauch; Splitter fliegen. `size` ist der Umkreis in Metern.
inline Frames blast(float size, int count = 10) {
    Frames frames;
    for (int k = 0; k < count; ++k) {
        const float ph = (float(k) + .5f) / float(count), grow = std::sqrt(ph), heat = std::max(0.f, 1.f - 1.7f * ph);
        sc::Sculpt m;
        for (int i = 0; i < 16; ++i) {
            const float a = 2.4f * float(i), r = size * (.12f + .055f * float(i % 7)) * grow * 1.5f, y = .4f + (1.f + 2.2f * std::fabs(vary(i, 1.3f))) * grow;
            const float puff = (.68f + .3f * vary(i, 2.9f)) * std::min(1.f, .45f + 3.f * ph) * std::min(1.f, 2.4f * (1.f - ph)) + .05f;
            m.add(sc::ball({r * std::cos(a), y, r * std::sin(a)}, puff), heat > .1f * float(i % 5) ? (i % 3 ? fire : glow) : i % 2 ? smoke : cloud);
        }
        if (heat > .15f)
            for (int i = 0; i < 15; ++i) { // spitze Flammen in alle Richtungen, wie im Comic
                const float a = 2.4f * float(i), up = .15f + .8f * std::fabs(vary(i, 1.7f)), w = std::sqrt(1.f - up * up);
                const Vec3 out{w * std::cos(a), up, w * std::sin(a)}, c{0, .6f, 0};
                m.add(sc::capsule(c + out * (size * .2f * grow), c + out * (size * (.8f + .2f * vary(i, 2.3f)) * std::min(1.f, 1.9f * grow)), .8f * heat + .3f, .03f), i % 2 ? glow : fire);
            }
        for (int i = 0; i < 9; ++i) {
            const float a = .698f * float(i) + .3f, r = size * .95f * ph;
            const Vec3 c{r * std::cos(a), .3f + (4.f + 1.5f * vary(i, 2.2f)) * 1.7f * ph * (1.f - ph), r * std::sin(a)};
            m.add(sc::capsule(c, c + Vec3{.3f * std::sin(a + 7.f * ph), .25f * std::cos(9.f * ph + float(i)), .2f}, .07f, .05f), i % 3 ? stave : hoop);
        }
        frames.push_back(lighten(m.build(.11f), .0012f).mesh); // stärker vereinfacht zerreißen die Wolken
    }
    return frames;
}

} // namespace towerdefense::trapmodels
