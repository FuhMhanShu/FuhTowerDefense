// Modelle der Superkräfte und Boni (powers.hpp): glühende Pfeile, Walküren aus Licht, Frostwelle und drei Boni zum Aufheben.
// Alles leuchtet aus sich heraus, damit es auch nachts und von weit oben zu sehen ist.
#pragma once

#include <fuhgame/runtime/spawn.hpp>
#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <cmath>
#include <vector>

namespace towerdefense::powermodels {

using fuhgl::math::Vec3;
using Builder = fuhglgraphics::procedural::MeshBuilder;
using Frames = std::vector<fuhgl::render::MeshData>;

/// Ein Blatt aus zwei Dreiecken je Seite: Federn, Kleid, Licht.
inline void leaf(Builder& b, Vec3 a, Vec3 c, Vec3 d, Vec3 e, Vec3 colour) { b.quad(a, c, d, e, colour); b.quad(e, d, c, a, colour); }

/// Pfeil mit Glutschweif, zeigt nach -Z.
inline Frames arrow() {
    Builder b;
    const Vec3 glow{1.f, .62f, .16f}, tail{1.f, .40f, .06f};
    b.cylinder({0, 0, .7f}, {0, 0, -.7f}, .045f, .045f, 5, {.80f, .62f, .36f}, true);
    b.cylinder({0, 0, -.65f}, {0, 0, -1.05f}, .13f, 0.f, 5, glow, true);
    for (const float turn : {0.f, 1.5708f}) {
        const Vec3 side{.15f * std::cos(turn), .15f * std::sin(turn), 0};
        leaf(b, side + Vec3{0, 0, .75f}, side * -1.f + Vec3{0, 0, .75f}, Vec3{0, 0, .35f}, Vec3{0, 0, .35f}, {.95f, .92f, .85f});
        leaf(b, side * .9f + Vec3{0, 0, .8f}, side * -.9f + Vec3{0, 0, .8f}, Vec3{0, 0, 5.5f}, Vec3{0, 0, 5.5f}, tail);
    }
    return {b.data};
}

/// Walküre im Sturzflug nach -Z, etwas größer als Wilma: Flügelschlag in acht Bildern, Speer voraus, Kleid und Zöpfe wehen.
inline Frames valkyrie() {
    Frames frames;
    const Vec3 dress{.20f, .42f, .80f}, hem{.42f, .68f, .95f}, feather{.86f, .90f, .96f}, tip{.40f, .66f, .92f}, gold{.92f, .58f, .14f}, hair{.92f, .52f, .16f}, skin{.90f, .66f, .52f};
    for (int k = 0; k < 8; ++k) {
        const float ph = 6.2831853f * float(k) / 8.f, beat = .55f * std::sin(ph);
        Builder b;
        b.cylinder({0, 0, -.62f}, {0, .02f, .06f}, .27f, .21f, 10, gold, true);          // Brustpanzer
        b.cylinder({0, .02f, .02f}, {0, .04f, .12f}, .23f, .23f, 10, hair * .6f, false); // Gürtel
        b.cylinder({0, .03f, .10f}, {0, .06f, 1.70f}, .22f, .58f, 12, dress, false);     // wehendes Kleid
        for (int i = 0; i < 6; ++i) {                                                    // sein Saum flattert
            const float x = -.50f + .20f * float(i), y = .06f + .12f * std::sin(ph + 1.3f * float(i));
            leaf(b, {x - .1f, .10f, 1.55f}, {x + .1f, .10f, 1.55f}, {x + .05f, y + .1f, 2.35f}, {x - .05f, y + .1f, 2.35f}, hem);
        }
        b.cylinder({0, .05f, -.70f}, {0, .07f, -.86f}, .10f, .10f, 7, skin, true);
        b.cylinder({0, .06f, -.82f}, {0, .08f, -1.18f}, .19f, .17f, 10, skin, true);     // Kopf
        b.cylinder({0, .13f, -.80f}, {0, .18f, -1.10f}, .235f, .12f, 10, hair, true);
        b.cylinder({0, .16f, -.92f}, {0, .18f, -1.06f}, .225f, .20f, 10, gold, true);    // Helmreif
        for (const float s : {-1.f, 1.f}) {
            leaf(b, {s * .20f, .20f, -1.04f}, {s * .20f, .34f, -.96f}, {s * .44f, .70f, -.52f}, {s * .28f, .38f, -.66f}, feather); // Helmflügel
            for (int i = 0; i < 5; ++i) {                                                // Zöpfe
                const auto at = [&](int n) { return Vec3{s * (.16f + .05f * float(n)), .16f + .07f * std::sin(ph + .9f * float(n)), -.84f + .27f * float(n)}; };
                b.cylinder(at(i), at(i + 1), .085f, .075f, 6, hair, true);
            }
            // Je Flügel elf Schwungfedern, außen dunkler, und eine helle Deckreihe; außen schlagen sie weiter aus.
            const auto bone = [&](float t) { return Vec3{s * (.20f + 1.95f * t), .12f + (beat + .25f) * 1.3f * t * t + .3f * t, -.40f - .60f * std::sin(2.3f * t) + .65f * t}; };
            for (int i = 0; i < 11; ++i) {
                const float t0 = float(i) / 11.f, t1 = t0 + .10f, length = .55f + .95f * std::sin(.5f + 1.9f * t0);
                const Vec3 a = bone(t0), c = bone(t1), out{s * .75f * t0, -.10f, length}, shade = feather + (tip - feather) * (.25f + .7f * t0);
                leaf(b, a, c, c + out * .96f, a + out, shade);
                leaf(b, a + Vec3{0, .04f, 0}, c + Vec3{0, .04f, 0}, c + out * .5f + Vec3{0, .06f, 0}, a + out * .52f + Vec3{0, .06f, 0}, feather);
                b.cylinder(a, bone(std::min(1.f, t1)), .065f - .04f * t0, .06f - .04f * t0, 5, gold, false);
            }
        }
        b.cylinder({.30f, -.08f, 1.1f}, {.30f, -.08f, -2.1f}, .045f, .045f, 6, hair * .55f, true); // Speer
        b.cylinder({.30f, -.08f, -2.05f}, {.30f, -.08f, -2.85f}, .15f, 0.f, 4, feather, true);
        b.cylinder({.24f, .05f, -.50f}, {.30f, -.06f, -1.02f}, .075f, .06f, 6, skin, true);
        frames.push_back(std::move(b.data));
    }
    return frames;
}

/// Eine Reifwelle läuft 26 m weit über den Boden.
inline Frames frostWave() {
    Frames frames;
    for (int k = 0; k < 14; ++k) {
        const float ph = (float(k) + .5f) / 14.f, r = 1.f + 25.f * ph, w = 1.f - ph;
        Builder b;
        const Vec3 ice{.62f, .90f, 1.f}, white{.95f, .98f, 1.f};
        b.cylinder({0, .15f, 0}, {0, .25f + .9f * w, 0}, r + .5f, r, 72, ice, false);
        for (int i = 0; i < 40; ++i) {
            const float a = .15708f * float(i) + .3f * float(k % 2), h = (.5f + .9f * float((i * 7) % 5) / 4.f) * w + .05f;
            b.cylinder({r * std::cos(a), 0, r * std::sin(a)}, {(r + .5f) * std::cos(a), h, (r + .5f) * std::sin(a)}, .14f * w + .02f, 0.f, 4, i % 3 ? white : ice, true);
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

/// Unter jedem Bonus liegt ein Ring am Boden, darüber steht ein schmaler Lichtstrahl. Der Bonus schwebt 1,1 m hoch.
inline Builder beacon(Vec3 colour) {
    Builder b;
    b.cylinder({0, -.95f, 0}, {0, -.88f, 0}, 1.05f, .90f, 32, colour, false);
    b.cylinder({0, -.95f, 0}, {0, -.90f, 0}, .70f, .62f, 28, colour, false);
    b.cylinder({0, .75f, 0}, {0, 5.5f, 0}, .06f, .01f, 6, colour, false);
    return b;
}
/// Zwei gekreuzte Klingen.
inline Frames doubled() {
    const Vec3 glow{.95f, .16f, .06f}, steel{.80f, .80f, .82f}, gold{.95f, .60f, .12f};
    Builder b = beacon(glow);
    for (const float s : {-1.f, 1.f}) {
        const Vec3 way{s * .66f, .75f, 0}, side{.75f * .10f, -s * .66f * .10f, 0}, z{0, 0, s * .07f}, foot = way * -.75f + z;
        const Vec3 up = way * 1.05f + z, thin{0, 0, .035f};
        b.cylinder(foot, up, .085f, .085f, 4, steel, true);
        b.cylinder(up, up + way * .28f, .085f, 0.f, 4, steel, true);
        b.cylinder(foot - side * 2.6f + thin, foot + side * 2.6f + thin, .055f, .055f, 6, gold, true);
        b.cylinder(foot, foot - way * .32f, .05f, .07f, 6, glow, true);
    }
    return {b.data};
}
/// Schneekristall aus sechs Armen.
inline Frames frost() {
    const Vec3 ice{.16f, .52f, .92f}, white{.74f, .88f, .98f};
    Builder b = beacon(ice);
    for (int i = 0; i < 6; ++i) {
        const float a = 1.0472f * float(i) + .5236f;
        const Vec3 way{std::cos(a), std::sin(a), 0}, l{std::cos(a + .9f), std::sin(a + .9f), 0}, r{std::cos(a - .9f), std::sin(a - .9f), 0};
        b.cylinder({0, 0, 0}, way * .85f, .085f, .05f, 5, white, true);
        for (const float at : {.38f, .62f})
            for (const Vec3 branch : {l, r}) b.cylinder(way * at, way * at + branch * (.52f - .4f * at), .05f, .02f, 4, ice, true);
    }
    b.cylinder({0, 0, -.12f}, {0, 0, .12f}, .17f, .17f, 6, ice, true);
    return {b.data};
}
/// Praller Beutel mit Münzen davor.
inline Frames gold() {
    const Vec3 coin{.98f, .60f, .06f}, sack{.62f, .40f, .20f}, cord{.95f, .85f, .55f};
    Builder b = beacon(coin);
    constexpr float rim[7][2] = {{-.55f, .30f}, {-.42f, .50f}, {-.12f, .56f}, {.18f, .42f}, {.36f, .17f}, {.46f, .18f}, {.62f, .32f}};
    for (int i = 0; i < 6; ++i) b.cylinder({0, rim[i][0], 0}, {0, rim[i + 1][0], 0}, rim[i][1], rim[i + 1][1], 12, sack, i == 0);
    b.cylinder({0, .33f, 0}, {0, .42f, 0}, .21f, .21f, 12, cord, false);
    for (const float s : {-1.f, 1.f}) b.cylinder({0, -.08f, s * .52f}, {0, -.08f, s * .62f}, .27f, .27f, 14, coin, true);
    for (int i = 0; i < 6; ++i) {
        const float a = 1.0472f * float(i) + .4f;
        b.cylinder({.72f * std::cos(a), -.52f + .08f * float(i % 3), .72f * std::sin(a)}, {.72f * std::cos(a), -.46f + .08f * float(i % 3), .72f * std::sin(a)}, .19f, .19f, 10, coin, true);
    }
    return {b.data};
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::runtime::Model;
    const auto shining = [](const char* name, Frames frames, Vec3 light, bool effect = false) {
        Model model{name, std::move(frames), 0.f};
        model.shine[0] = light.x; model.shine[1] = light.y; model.shine[2] = light.z;
        model.besideEffect = effect; // dazu kommen Partikel (effects/)
        return model;
    };
    return {shining("hail-arrow", arrow(), {1.1f, .45f, .05f}), shining("valkyrie", valkyrie(), {.008f, .012f, .02f}), shining("frost-wave", frostWave(), {.08f, .16f, .22f}),
            shining("bonus-double", doubled(), {.16f, .03f, .01f}), shining("bonus-frost", frost(), {.03f, .09f, .15f}), shining("bonus-gold", gold(), {.10f, .06f, .01f})};
}

} // namespace towerdefense::powermodels
