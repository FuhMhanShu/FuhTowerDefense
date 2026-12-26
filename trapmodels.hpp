// M4: Rollstein auf seiner Rampe, Ölfass, Explosion und Balkenfalle aus fuhgl::render::sculpt.
#pragma once

#include "kit.hpp"

#include "weapons.hpp"

namespace towerdefense::trapmodels {

using namespace weapons;

const Vec3 stave{.42f, .24f, .11f}, hoop{.20f, .21f, .24f}, chalk{.80f, .74f, .62f}, fire{1.f, .45f, .06f}, glow{1.f, .85f, .30f}, smoke{.13f, .12f, .12f}, cloud{.24f, .22f, .21f};

inline void ramp(Kit& m) {
    for (const float s : {-1.f, 1.f}) { // zwei Balken, vorn flach auslaufend
        m.add(kit::capsule({s * .55f, .5f, 1.1f}, {s * .55f, .42f, .1f}, .13f, .13f), wood);
        m.add(kit::capsule({s * .55f, .42f, .1f}, {s * .55f, .06f, -1.9f}, .13f, .1f), wood);
        m.add(kit::capsule({s * .55f, .45f, 1.f}, {s * .75f, -.1f, 1.25f}, .1f, .1f), beam);
        m.add(kit::capsule({s * .55f, .4f, 0.f}, {s * .75f, -.1f, 0.f}, .1f, .1f), beam);
    }
    for (const float z : {1.f, 0.f}) m.add(kit::capsule({-.7f, .25f, z}, {.7f, .25f, z}, .08f, .08f), beam);
}

inline void stone(Kit& m, Vec3 c, float r) {
    m.add(kit::ball(c, r * .93f), rock);
    for (int i = 0; i < 11; ++i) { // Buckel rundum, damit man das Rollen sieht
        const float a = 2.4f * float(i), y = 1.f - 2.f * (float(i) + .5f) / 11.f, w = std::sqrt(1.f - y * y);
        const Vec3 out{w * std::cos(a), y, w * std::sin(a)};
        m.add(kit::ball(c + out * (r * .74f), r * (.30f + .05f * vary(i, 2.1f))), i % 3 == 0 ? dust : i % 3 == 1 ? rock : Vec3{.32f, .31f, .30f});
    }
}

inline fuhgl::render::MeshData boulderSite() {
    Kit m;
    ramp(m);
    return lighten(m.build(.05f), .002f).mesh;
}
inline fuhgl::render::MeshData boulderArmed(float r) {
    Kit m;
    ramp(m);
    stone(m, {0, r + .5f, .35f}, r);
    m.add(kit::box({0, .5f, -.55f}, {1.3f, .3f, .2f}, .04f), stave); // Keil, der ihn hält
    m.add(kit::capsule({.3f, .55f, -.55f}, {1.3f, .9f, -.75f}, .05f, .05f), rope);
    return lighten(m.build(.06f), .003f).mesh;
}
inline fuhgl::render::MeshData boulderStone(float r) {
    Kit m;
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
    fuhglgraphics::procedural::MeshBuilder m; // Dauben und Fugen macht die Holztextur
    const float bulge[][2] = {{0.f, .40f}, {.3f, .455f}, {.62f, .475f}, {.94f, .455f}, {1.22f, .40f}};
    for (int i = 0; i < 4; ++i) m.cylinder({0, bulge[i][0], 0}, {0, bulge[i + 1][0], 0}, bulge[i][1], bulge[i + 1][1], 14, stave, false);
    m.cylinder({0, 1.14f, 0}, {0, 1.16f, 0}, .39f, .39f, 14, stave * .8f, true);
    for (const float y : {.12f, .42f, .82f, 1.06f}) {
        const float r = .485f - .2f * (y - .62f) * (y - .62f);
        m.cylinder({0, y, 0}, {0, y + .08f, 0}, r, r, 14, hoop, true);
    }
    m.box({0, .66f, -.475f}, {.15f, .15f, .015f}, chalk); // heller Fleck: Vorsicht, Pulver
    m.box({0, .67f, -.49f}, {.06f, .07f, .01f}, smoke);
    m.cylinder({.1f, 1.15f, 0}, {.2f, 1.42f, .05f}, .03f, .02f, 4, rope); // Lunte
    m.box({.2f, 1.45f, .05f}, {.045f, .05f, .045f}, fire);
    return m.data;
}

/// Pfosten der Balkenfalle mit Streben; der Balken dreht sich in Höhe `beamHub` darum.
inline void beamStand(Kit& m) {
    m.add(kit::capsule({0, -.4f, 0}, {0, beamHub + .75f, 0}, .19f, .15f), wood);
    for (int i = 0; i < 4; ++i) {
        const float a = 1.5708f * float(i) + .785f, c = std::cos(a), s = std::sin(a);
        m.add(kit::capsule({.85f * c, -.1f, .85f * s}, {.12f * c, beamHub - .4f, .12f * s}, .09f, .08f), beam);
        m.add(kit::capsule({.85f * c, .04f, .85f * s}, {-.85f * c, .04f, -.85f * s}, .08f, .08f), beam);
    }
    m.add(kit::ball({0, beamHub + .78f, 0}, {.21f, .1f, .21f}), hoop);
    m.add(kit::ball({0, beamHub - .28f, 0}, {.26f, .07f, .26f}), hoop); // Lager
}
/// Der Balken selbst, um seine Nabe: nach -Z der Schlagarm mit Eisen und Dornen, hinten das Gegengewicht.
inline void beamArm(Kit& m, float length, float y) {
    m.add(kit::capsule({0, y, 1.f}, {0, y, -length + .2f}, .17f, .2f), stave);
    m.add(kit::box({0, y, 1.05f}, {.62f, .56f, .5f}, .08f), rock);
    m.add(kit::ball({0, y, 0}, {.3f, .24f, .3f}), hoop);
    for (int i = 0; i < 4; ++i) m.add(kit::ball({0, y, -length + .25f + .72f * float(i)}, {.25f, .25f, .07f}), hoop);
    for (int i = 0; i < 6; ++i) { // Dornen auf beiden Seiten
        const float z = -length + .55f + .36f * float(i);
        for (const float s : {-1.f, 1.f}) m.add(kit::capsule({.1f * s, y, z}, {.46f * s, y + .03f * vary(i, 1.9f), z}, .06f, .012f), chalk);
    }
    m.add(kit::capsule({0, y - .1f, -length + .1f}, {0, y + .1f, -length + .1f}, .2f, .2f), hoop);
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
    Kit m;
    beamStand(m);
    return lighten(m.build(.045f), .002f).mesh;
}
inline fuhgl::render::MeshData beamArmed(float length) {
    Kit m;
    beamStand(m);
    beamArm(m, length, beamHub);
    m.add(kit::capsule({0, beamHub + .7f, 0}, {0, beamHub + .15f, -.75f * length}, .03f, .03f), rope); // Spannseil
    return lighten(m.build(.045f), .0015f).mesh;
}
inline fuhgl::render::MeshData beamLog(float length) {
    Kit m;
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

/// Eine Flammenzunge als Tropfen: unten rund, oben spitz und im Wind gebogen. `phase` 0..1 läuft im Kreis.
inline void tongue(Kit& m, const fuhgl::math::Vec3& foot, float wide, float high, float phase, float seed) {
    using fuhgl::math::Vec3;
    const float w = 6.2831853f * phase, lick = 1.f + .28f * std::sin(w + 2.1f * seed) + .14f * std::sin(2.f * w + 3.7f * seed);
    const Vec3 tip{foot.x + .16f * high * std::sin(w + 1.3f * seed), foot.y + high * lick, foot.z + .12f * high * std::cos(w + 2.9f * seed)};
    // Von unten nach oben: hellgelb, orange, rot. Außen deckt innen zu, deshalb wechselt die Farbe mit der Höhe.
    const Vec3 a = foot + (tip - foot) * .24f + Vec3{-.05f * high * std::sin(w + seed), 0, .04f * high * std::cos(w + seed)}, b = foot + (tip - foot) * .55f + Vec3{-.06f * high * std::sin(w + .6f + seed), 0, .05f * high * std::cos(w + .6f + seed)};
    m.add(kit::capsule(foot, a, wide * .62f, wide), {.95f, .62f, .12f});
    m.add(kit::capsule(a, b, wide * .98f, wide * .66f), {.95f, .30f, .03f});
    m.add(kit::capsule(b, tip, wide * .66f, .012f), {.80f, .12f, .02f});
}
/// Flammen am Körper eines Brennenden, einmal abgespielt: wachsen und vergehen.
inline std::vector<fuhgl::render::MeshData> bodyFlames(int count = 9) {
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        const float t = (float(k) + .5f) / float(count), grow = std::sin(3.1415927f * t);
        Kit m;
        for (int i = 0; i < 5; ++i) {
            const float a = 2.4f * float(i), r = .10f + .07f * float(i % 3);
            tongue(m, {r * std::cos(a), .25f + .28f * float(i) + .5f * t, r * std::sin(a)}, (.13f + .02f * float(i % 2)) * grow + .02f, (.75f - .07f * float(i)) * grow + .05f, t, float(i));
        }
        frames.push_back(m.build().mesh);
    }
    return frames;
}
/// Brennende Fläche als Schleife: ein Streifen (`halfX`, `halfZ`) oder eine runde Pfütze (`halfZ` 0).
inline std::vector<fuhgl::render::MeshData> burningGround(float halfX, float halfZ, int tongues, float high, int count = 10) {
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        Kit m;
        if (halfZ <= 0.f) m.add(kit::ball({0, .02f, 0}, {halfX, .06f, halfX}), {.05f, .035f, .045f});
        for (int i = 0; i < tongues; ++i) {
            const float s = float(i), a = 2.4f * s, r = halfX * .88f * std::sqrt((s + .4f) / float(tongues));
            const fuhgl::math::Vec3 foot = halfZ > 0.f ? fuhgl::math::Vec3{halfX * (2.f * (s + .5f) / float(tongues) - 1.f), .32f, halfZ * std::sin(2.6f * s)} : fuhgl::math::Vec3{r * std::cos(a), .05f, r * std::sin(a)};
            const float size = .72f + .28f * std::sin(4.1f * s);
            tongue(m, foot, .30f * size, high * size, float(k) / float(count), s);
        }
        frames.push_back(m.build().mesh);
    }
    return frames;
}

} // namespace towerdefense::trapmodels
