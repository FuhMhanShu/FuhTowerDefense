// M4: Katapult und Frostkristall für die Turmplattform, Geschosse und Einschläge. Blick und Flug nach -Z.
#pragma once

#include "kit.hpp"
#include "lighten.hpp"

#include <fuhgl/render/sculpt.hpp>

#include <cmath>
#include <vector>

namespace towerdefense::weapons {

using fuhgl::math::Vec3;
namespace sc = fuhgl::render::sculpt;
using Frames = std::vector<fuhgl::render::MeshData>;

const Vec3 wood{.34f, .20f, .10f}, beam{.46f, .30f, .16f}, iron{.22f, .23f, .26f}, rope{.62f, .52f, .33f}, rock{.40f, .38f, .36f},
    ice{.42f, .78f, .95f}, frost{.80f, .95f, 1.f}, dust{.52f, .45f, .36f}, spark{1.f, .82f, .35f}, pitch{.12f, .07f, .05f}, flame{1.f, .78f, .15f}, ember{1.f, .62f, .08f}, feather{.60f, .10f, .08f};

inline float vary(int i, float k) { return std::sin(float(i) * k + .7f); }

/// Ein Schuss: Der Arm schnellt hoch und wird wieder gespannt. Bild 0 ist geladen.
inline Frames catapultFrames(int count, bool fire = false) {
    Frames frames;
    for (int k = 0; k < count; ++k) {
        const float ph = float(k) / float(count);
        const float swing = ph < .2f ? ph / .2f : 1.f - (ph - .2f) / .8f; // 0 gespannt, 1 am Querbalken
        const float a = -.12f + 1.55f * swing; // Winkel des Arms über der Waagerechten, nach hinten gemessen
        Kit m;
        for (const float s : {-1.f, 1.f}) {
            m.add(kit::box({s * .52f, .24f, .05f}, {.17f, .24f, 2.1f}, .03f), wood);
            m.add(kit::box({s * .52f, .85f, -.35f}, {.16f, 1.2f, .18f}, .03f), beam);
            m.add(kit::capsule({s * .52f, 1.25f, -.35f}, {s * .52f, .3f, -.95f}, .06f, .06f), beam);
            m.add(kit::capsule({s * .52f, 1.0f, -.35f}, {s * .52f, .3f, .4f}, .06f, .06f), beam);
            m.add(kit::ball({s * .64f, .5f, -.35f}, {.07f, .17f, .17f}), iron);
        }
        for (const float z : {-.8f, .9f}) m.add(kit::box({0, .22f, z}, {1.2f, .16f, .16f}, .03f), wood);
        m.add(kit::capsule({-.6f, 1.42f, -.35f}, {.6f, 1.42f, -.35f}, .1f, .1f), wood); // Querbalken
        m.add(kit::capsule({-.2f, 1.42f, -.33f}, {.2f, 1.42f, -.33f}, .14f, .14f), rope);
        m.add(kit::capsule({-.45f, .5f, -.35f}, {.45f, .5f, -.35f}, .13f, .13f), rope); // gedrehtes Seilbündel
        const Vec3 root{0, .5f, -.35f}, along{0, std::sin(a), std::cos(a)};
        const Vec3 tip = root + along * 1.5f, up{0, along.z, -along.y};
        m.add(kit::capsule(root, tip, .085f, .065f), beam);
        m.add(kit::ball(tip, {.24f, .15f, .24f}), wood);
        if (ph == 0.f || ph > .75f) {
            m.add(kit::ball(tip + up * .2f, {.21f, .2f, .21f}), fire ? pitch : rock);
            for (int i = 0; fire && i < 5; ++i) { // brennendes Pech
                const float b = 1.2566f * float(i) + float(k);
                const Vec3 at = tip + up * .3f + Vec3{.13f * std::cos(b), 0, .13f * std::sin(b)};
                m.add(kit::capsule(at, at + Vec3{0, .3f + .1f * vary(i + k, 2.1f), 0}, .07f, .012f), i % 2 ? flame : ember);
            }
        }
        if (fire) for (const float s : {-1.f, 1.f}) { // Feuerkörbe am Rahmen
            m.add(kit::capsule({s * .72f, .3f, .85f}, {s * .72f, .75f, .85f}, .05f, .13f), iron);
            m.add(kit::capsule({s * .72f, .78f, .85f}, {s * .72f, 1.12f + .08f * vary(k, 1.9f), .85f}, .1f, .015f), k % 2 ? flame : ember);
        }
        frames.push_back(lighten(m.build(.04f), .002f).mesh);
    }
    return frames;
}

inline void crystal(Kit& m, Vec3 foot, Vec3 tip, float r, Vec3 color) {
    const Vec3 belly = foot + (tip - foot) * .4f;
    m.add(kit::capsule(foot, belly, r * .7f, r), color);
    m.add(kit::capsule(belly, tip, r, .015f), color);
}

/// Kristall in einer Eisenschale; beim Schuss leuchten die Spitzen auf und die Splitter kreisen.
inline Frames frostFrames(int count) {
    Frames frames;
    for (int k = 0; k < count; ++k) {
        const float ph = float(k) / float(count), pulse = std::sin(3.1415927f * ph);
        Kit m;
        m.add(kit::ball({0, .16f, 0}, {.62f, .22f, .62f}), iron);
        for (int i = 0; i < 4; ++i) {
            const float a = 1.5708f * float(i) + .785f;
            m.add(kit::capsule({.45f * std::cos(a), .1f, .45f * std::sin(a)}, {.62f * std::cos(a), .75f, .62f * std::sin(a)}, .06f, .03f), iron);
        }
        crystal(m, {0, .2f, 0}, {0, 1.75f + .25f * pulse, 0}, .24f, frost);
        for (int i = 0; i < 5; ++i) {
            const float a = 1.2566f * float(i) + .3f;
            crystal(m, {.2f * std::cos(a), .2f, .2f * std::sin(a)}, {.55f * std::cos(a), 1.02f + .14f * vary(i, 2.1f), .55f * std::sin(a)}, .14f, ice);
        }
        for (int i = 0; i < 3; ++i) { // schwebende Splitter
            const float a = 2.0944f * (float(i) + ph), r = .72f + .2f * pulse, y = 1.35f + .1f * vary(i, 1.7f);
            crystal(m, {r * std::cos(a), y - .13f, r * std::sin(a)}, {r * std::cos(a), y + .17f, r * std::sin(a)}, .07f, frost);
        }
        frames.push_back(lighten(m.build(.035f), .002f).mesh);
    }
    return frames;
}

/// Größer als echt: aus der Strategiekamera wäre ein Bolzen sonst unsichtbar.
inline Frames bolt() {
    Kit m;
    m.add(kit::capsule({0, 0, .55f}, {0, 0, -.45f}, .045f, .045f), beam);
    m.add(kit::capsule({0, 0, -.42f}, {0, 0, -.72f}, .09f, .01f), iron);
    for (const float s : {-1.f, 1.f}) {
        m.add(kit::box({s * .08f, 0, .45f}, {.13f, .03f, .26f}, .01f), feather);
        m.add(kit::box({0, s * .08f, .45f}, {.03f, .13f, .26f}, .01f), feather);
    }
    return {lighten(m.build(.032f), .003f).mesh};
}

inline Frames boulder() {
    Frames frames;
    for (int k = 0; k < 6; ++k) { // rollt im Flug
        const float a = -1.0472f * float(k);
        sc::Sculpt m;
        m.add(sc::ball({0, 0, 0}, .3f), rock);
        for (int i = 0; i < 5; ++i) {
            const float b = a + 1.2566f * float(i);
            m.add(sc::ball({.14f * vary(i, 2.3f), .16f * std::sin(b), .16f * std::cos(b)}, {.2f, .19f + .03f * vary(i, 1.3f), .2f}), i % 2 ? rock : dust);
        }
        frames.push_back(lighten(m.build(.07f), .004f).mesh);
    }
    return frames;
}

/// Schwerer Bolzen mit Leuchtspur: Man sieht, wie er durch die Reihe geht.
inline Frames longBolt() {
    Kit m;
    m.add(kit::capsule({0, 0, .8f}, {0, 0, -.8f}, .06f, .06f), beam);
    m.add(kit::capsule({0, 0, -.75f}, {0, 0, -1.25f}, .14f, .01f), iron);
    for (const float s : {-1.f, 1.f}) {
        m.add(kit::box({s * .11f, 0, .7f}, {.18f, .035f, .34f}, .01f), Vec3{.10f, .16f, .34f});
        m.add(kit::box({0, s * .11f, .7f}, {.035f, .18f, .34f}, .01f), Vec3{.10f, .16f, .34f});
    }
    m.add(kit::capsule({0, 0, .9f}, {0, 0, 3.8f}, .05f, .006f), spark);
    return {lighten(m.build(.032f), .003f).mesh};
}

/// Pechkugel: dunkler Kern, Flammen wehen nach hinten.
inline Frames fireBall() {
    Frames frames;
    for (int k = 0; k < 4; ++k) {
        sc::Sculpt m;
        m.add(sc::ball({0, 0, 0}, .3f), pitch);
        for (int i = 0; i < 9; ++i) {
            const float a = 2.4f * float(i) + .8f * float(k), r = .1f + .2f * float(i % 3) / 2.f, far = .7f + .45f * vary(i + 2 * k, 1.7f);
            m.add(sc::capsule({r * std::cos(a), r * std::sin(a), -.12f}, {.6f * r * std::cos(a), .6f * r * std::sin(a), far}, .15f, .02f), i % 2 ? flame : ember);
        }
        frames.push_back(lighten(m.build(.05f), .003f).mesh);
    }
    return frames;
}

inline Frames iceShard() {
    Kit m;
    crystal(m, {0, 0, .3f}, {0, 0, -.65f}, .14f, frost);
    for (int i = 0; i < 3; ++i) {
        const float a = 2.0944f * float(i);
        crystal(m, {.05f * std::cos(a), .05f * std::sin(a), .35f}, {.2f * std::cos(a), .2f * std::sin(a), -.1f}, .07f, ice);
    }
    return {lighten(m.build(.045f), .003f).mesh};
}

/// Staub und Steine; `size` ist der Umkreis in Metern.
inline Frames rockHit(float size, int count = 9) {
    Frames frames;
    for (int k = 0; k < count; ++k) {
        const float ph = (float(k) + .6f) / float(count), grow = std::sqrt(ph), fade = 1.f - ph;
        sc::Sculpt m;
        for (int i = 0; i < 13; ++i) { // einzelne Wolken, verschieden groß und weit, damit kein glatter Ring entsteht
            const float a = 2.4f * float(i), r = size * (.15f + (.45f + .3f * vary(i, 3.3f)) * grow), puff = (.4f + .2f * vary(i, 2.9f)) * std::min(1.f, 2.f * fade) + .05f;
            m.add(sc::ball({r * std::cos(a), .2f + (.7f + .5f * vary(i, 1.7f)) * grow, r * std::sin(a)}, {puff, .8f * puff, puff}), i % 3 ? dust : rock);
        }
        for (int i = 0; i < 7; ++i) { // Brocken fliegen hoch und fallen
            const float a = .8976f * float(i) + .4f, r = size * .8f * ph;
            m.add(sc::ball({r * std::cos(a), .2f + (3.f + vary(i, 2.2f)) * 1.6f * ph * (1.f - ph), r * std::sin(a)}, .1f + .1f * fade), rock);
        }
        frames.push_back(lighten(m.build(.08f), .004f).mesh);
    }
    return frames;
}

/// Eiszapfen schießen aus dem Boden und tauen weg.
inline Frames iceHit(float size, int count = 9) {
    Frames frames;
    for (int k = 0; k < count; ++k) {
        const float ph = (float(k) + .7f) / float(count), high = std::sin(3.1415927f * std::sqrt(ph));
        Kit m;
        for (int i = 0; i < 11; ++i) {
            const float a = 2.4f * float(i), r = size * std::sqrt((float(i) + .5f) / 11.f) * .9f, h = (1.05f + .35f * vary(i, 1.9f)) * high + .05f;
            crystal(m, {r * std::cos(a), -.1f, r * std::sin(a)}, {1.16f * r * std::cos(a), h, 1.16f * r * std::sin(a)}, .17f * high + .03f, i % 2 ? ice : frost);
        }
        frames.push_back(lighten(m.build(.045f), .003f).mesh);
    }
    return frames;
}

inline Frames boltHit(int count = 6) {
    Frames frames;
    for (int k = 0; k < count; ++k) {
        const float ph = (float(k) + .5f) / float(count);
        sc::Sculpt m;
        for (int i = 0; i < 8; ++i) {
            const float a = .7854f * float(i), y = .5f * vary(i, 2.6f), from = .15f + .45f * ph, to = from + .32f * (1.f - ph);
            m.add(sc::capsule({from * std::cos(a), y * from, from * std::sin(a)}, {to * std::cos(a), y * to, to * std::sin(a)}, .06f * (1.f - ph) + .012f, .012f), spark);
        }
        frames.push_back(lighten(m.build(.045f), .003f).mesh);
    }
    return frames;
}

// Magie: Gold und Violett, damit man sie nicht mit dem Frostturm verwechselt.
const Vec3 gilt{.82f, .60f, .18f}, violet{.48f, .16f, .86f}, lilac{.80f, .55f, 1.f}, robe{.20f, .10f, .34f};

/// Goldener Stab mit Kristall in einer Fassung, zwei schwebende Ringe mit Runen. Beim Schuss hebt sich der Kristall und
/// die Ringe drehen sich einmal weiter. Bild 0 ist Ruhe.
inline Frames magicFrames(int count) {
    Frames frames;
    for (int k = 0; k < count; ++k) {
        const float ph = float(k) / float(count), pulse = std::sin(3.1415927f * ph);
        Kit m;
        m.add(kit::ball({0, .1f, 0}, {.7f, .16f, .7f}), robe); // Sockel mit Goldrand
        for (int i = 0; i < 14; ++i) {
            const float a = .4488f * float(i);
            m.add(kit::ball({.62f * std::cos(a), .16f, .62f * std::sin(a)}, .08f), gilt);
        }
        m.add(kit::capsule({0, .1f, 0}, {0, 1.35f, 0}, .11f, .085f), gilt);
        for (int i = 0; i < 9; ++i) { // Wicklung
            const float a = 1.1f * float(i);
            m.add(kit::ball({.1f * std::cos(a), .3f + .11f * float(i), .1f * std::sin(a)}, .055f), robe);
        }
        for (int i = 0; i < 4; ++i) { // Krallen der Fassung
            const float a = 1.5708f * float(i) + .785f, c = std::cos(a), s = std::sin(a);
            m.add(kit::capsule({0, 1.3f, 0}, {.3f * c, 1.55f, .3f * s}, .07f, .06f), gilt);
            m.add(kit::capsule({.3f * c, 1.55f, .3f * s}, {.2f * c, 1.92f, .2f * s}, .06f, .02f), gilt);
        }
        const float y = 2.f + .25f * pulse, r = .25f + .07f * pulse; // Kristall: oben und unten spitz
        m.add(kit::capsule({0, y - .5f, 0}, {0, y - .05f, 0}, .015f, r), violet);
        m.add(kit::capsule({0, y - .05f, 0}, {0, y + .6f, 0}, r, .015f), lilac);
        for (int ring = 0; ring < 2; ++ring)
            for (int i = 0; i < 8; ++i) {
                const float a = .7854f * (float(i) + ph * (ring ? -1.f : 1.f)), w = (ring ? .62f : .85f) + .12f * pulse;
                const Vec3 p{w * std::cos(a), (ring ? 2.35f : 1.1f) + .1f * std::sin(2.f * a), w * std::sin(a)};
                m.add(kit::box(p, i % 2 ? Vec3{.1f, .16f, .1f} : Vec3{.13f, .08f, .13f}, .02f), i % 2 ? lilac : gilt);
            }
        frames.push_back(lighten(m.build(.035f), .002f).mesh);
    }
    return frames;
}

/// Kugel mit Schweif; sie flackert im Flug.
inline Frames magicOrb() {
    Frames frames;
    for (int k = 0; k < 4; ++k) {
        sc::Sculpt m;
        m.add(sc::ball({0, 0, 0}, .17f + .02f * float(k % 2)), lilac);
        m.add(sc::capsule({0, 0, .03f}, {0, 0, .8f + .1f * float(k % 2)}, .145f, .02f), violet);
        for (int i = 0; i < 5; ++i) {
            const float a = 1.2566f * (float(i) + .5f * float(k));
            m.add(sc::capsule({.09f * std::cos(a), .09f * std::sin(a), 0}, {.31f * std::cos(a), .31f * std::sin(a), .24f}, .055f, .015f), i % 2 ? lilac : violet);
        }
        frames.push_back(lighten(m.build(.03f), .002f).mesh);
    }
    return frames;
}

/// Sternförmiger Blitz, der nach oben zieht.
inline Frames magicHit(int count = 8) {
    Frames frames;
    for (int k = 0; k < count; ++k) {
        const float ph = (float(k) + .6f) / float(count), fade = 1.f - ph;
        sc::Sculpt m;
        m.add(sc::ball({0, .2f, 0}, .55f * fade + .05f), lilac);
        for (int i = 0; i < 12; ++i) {
            const float a = 2.4f * float(i), up = .9f * vary(i, 1.7f), w = std::sqrt(1.f - up * up), far = 1.9f * std::sqrt(ph);
            const Vec3 out{w * std::cos(a), up + .4f * ph, w * std::sin(a)}, c{0, .2f, 0};
            m.add(sc::capsule(c + out * (.35f * far), c + out * far, .24f * fade + .05f, .02f), i % 2 ? violet : lilac);
        }
        frames.push_back(lighten(m.build(.05f), .002f).mesh);
    }
    return frames;
}

} // namespace towerdefense::weapons
