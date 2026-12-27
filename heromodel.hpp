// Bewegungen der Heldin und ihre Fähigkeiten im Bild. Die Figur selbst steht in wilma.hpp, das Skelett ist das des Zombies (zombie.hpp).
#pragma once

#include "undead.hpp"
#include "wilma.hpp"
#include "worn.hpp"

namespace towerdefense::held {

using namespace undead;
using zombie::Hips, zombie::Spine, zombie::Head, zombie::ArmL, zombie::ForeL, zombie::ArmR, zombie::ForeR, zombie::LegL, zombie::ShinL, zombie::LegR,
    zombie::ShinR;
using fuhgl::math::fromAxisAngle;

inline fuhgl::math::Quat turn(float x, float y = 0.f, float z = 0.f) {
    return fromAxisAngle(z, {0, 0, 1}) * fromAxisAngle(y, {0, 1, 0}) * fromAxisAngle(x, {1, 0, 0});
}
/// Laufen, ph in 0..1: federnd, das Schwert gesenkt zur Seite.
inline std::vector<sc::JointPose> run(float ph) {
    const float w = 6.2831853f * ph, s = std::sin(w), c = std::cos(w);
    std::vector<sc::JointPose> p(11);
    p[Hips].rotation = turn(.05f, .10f * s);
    p[Hips].offset = {0, .035f * std::cos(2.f * w) - .05f, 0};
    p[Spine].rotation = turn(.14f, -.18f * s);
    p[Head].rotation = turn(-.12f, .06f * s);
    p[ArmL].rotation = turn(.65f * s, 0, .10f);
    p[ForeL].rotation = turn(-1.1f - .2f * s);
    p[ArmR].rotation = turn(-.35f * s + .1f, 0, -.18f);
    p[ForeR].rotation = turn(-.45f);
    p[LegL].rotation = turn(-.75f * s);
    p[LegR].rotation = turn(.75f * s);
    p[ShinL].rotation = turn(.25f + .95f * std::max(0.f, c));
    p[ShinR].rotation = turn(.25f + .95f * std::max(0.f, -c));
    return p;
}
/// Stehen: ruhiger Atem, breiter Stand.
inline std::vector<sc::JointPose> stand(float ph) {
    const float s = std::sin(6.2831853f * ph);
    std::vector<sc::JointPose> p(11);
    p[Spine].rotation = turn(.015f * s);
    p[Head].rotation = turn(-.015f * s, .10f * std::sin(6.2831853f * ph + 1.f));
    p[ArmL].rotation = turn(.05f, 0, .12f + .015f * s);
    p[ForeL].rotation = turn(-.25f);
    p[ArmR].rotation = turn(.05f, 0, -.16f - .015f * s);
    p[ForeR].rotation = turn(-.30f);
    p[LegL].rotation = turn(-.04f, 0, .07f);
    p[LegR].rotation = turn(.08f, 0, -.07f);
    p[ShinR].rotation = turn(.04f);
    return p;
}
/// Schwerthieb: Der Schlag sitzt am Anfang (die Engine beginnt die Runde mit dem Treffer), dann zurück und neu ausholen.
inline std::vector<sc::JointPose> strike(float ph) {
    const float up = ph < .15f ? 1.f - ph / .15f : ph < .45f ? 0.f : .5f - .5f * std::cos((ph - .45f) / .55f * 3.1415927f);
    std::vector<sc::JointPose> p(11);
    p[Hips].rotation = turn(.05f, .25f - .5f * up);
    p[Hips].offset = {0, -.05f, 0};
    p[Spine].rotation = turn(.25f - .30f * up, .35f - .7f * up);
    p[Head].rotation = turn(-.1f, -.3f + .6f * up);
    p[ArmL].rotation = turn(-.4f - .5f * up, 0, .35f);
    p[ForeL].rotation = turn(-1.0f);
    p[ArmR].rotation = turn(-.9f - 1.6f * up, 0, .25f - .4f * up);
    p[ForeR].rotation = turn(-.15f - .9f * up);
    p[LegL].rotation = turn(-.45f);
    p[ShinL].rotation = turn(.40f);
    p[LegR].rotation = turn(.40f);
    p[ShinR].rotation = turn(.20f);
    return p;
}
inline std::vector<sc::JointPose> fall(float ph) {
    auto p = zombie::die(ph);
    p[ArmL].rotation = turn(.05f - .8f * std::sin(3.1415927f * ph), 0, .15f + .8f * ph);
    p[ArmR].rotation = turn(.05f - .8f * std::sin(3.1415927f * ph), 0, -.15f - .8f * ph);
    return p;
}
inline Vec3 plain(const Vec3&, const Vec3& colour) { return colour; }

/// Rundumschlag: drei Klingenbögen wirbeln nach außen.
inline Frames whirl() {
    Frames frames;
    for (int k = 0; k < 9; ++k) {
        const float ph = (float(k) + .5f) / 9.f, r = 3.3f * std::sqrt(ph), thick = .34f * (1.f - ph) + .02f;
        fuhglgraphics::procedural::MeshBuilder b;
        for (int arc = 0; arc < 3; ++arc)
            for (int i = 0; i < 9; ++i) {
                const auto at = [&](int step, float out, float up) {
                    const float a = 2.0943951f * float(arc) + 7.f * ph + .16f * float(step);
                    return Vec3{(r + out) * std::cos(a), 1.f + up, (r + out) * std::sin(a)};
                };
                const float w0 = thick * std::sin(3.1415927f * float(i) / 9.f), w1 = thick * std::sin(3.1415927f * float(i + 1) / 9.f);
                const Vec3 glow{1.f, .62f, .08f};
                b.quadOut(at(i, -w0, 0), at(i + 1, -w1, 0), at(i + 1, w1, .12f), at(i, w0, .12f), glow, {0, -5.f, 0}); // von oben sichtbar
                b.quadOut(at(i, 0, -w0), at(i + 1, 0, -w1), at(i + 1, 0, w1), at(i, 0, w0), glow, {0, 1.f, 0});
            }
        frames.push_back(std::move(b.data));
    }
    return frames;
}
/// Kriegsruf: zwei Ringe laufen über den Boden.
inline Frames cry() {
    Frames frames;
    for (int k = 0; k < 12; ++k) {
        fuhglgraphics::procedural::MeshBuilder b;
        for (int wave = 0; wave < 2; ++wave) {
            const float ph = (float(k) + .5f) / 12.f * 1.35f - .35f * float(wave);
            if (ph <= 0.f || ph >= 1.f) continue;
            const float r = .6f + 4.2f * ph, w = .22f * (1.f - ph) + .02f;
            b.cylinder({0, .25f + .9f * ph, 0}, {0, .25f + .9f * ph + w, 0}, r + w, r, 56, {1.f, .62f, .08f}, false);
        }
        if (b.data.vertices.empty()) b.box({0, -3.f, 0}, {.01f, .01f, .01f}, {1.f, .62f, .08f});
        frames.push_back(std::move(b.data));
    }
    return frames;
}

/// Blitz vom Himmel: gezackter Strahl, der nach unten breiter leuchtet, und ein Ring am Boden. `tall` = 0: nur Funken.
inline Frames bolt(float tall) {
    Frames frames;
    for (int k = 0; k < 6; ++k) {
        const float ph = (float(k) + .5f) / 6.f, fade = 1.f - ph;
        fuhglgraphics::procedural::MeshBuilder b;
        const Vec3 glow{.35f, .95f, .85f}, core{.95f, .96f, .98f};
        const int parts = tall > 0.f ? 9 : 0;
        const auto at = [&](int i, int salt) {
            const float y = tall * float(i) / float(std::max(1, parts)), jag = i == 0 ? 0.f : .42f;
            return Vec3{jag * std::sin(7.3f * float(i) + 2.1f * float(k / 2) + float(salt)), y, jag * std::cos(5.1f * float(i) + 1.7f * float(k / 2) + float(salt))};
        };
        for (int i = 0; i < parts; ++i) {
            b.cylinder(at(i, 0), at(i + 1, 0), .13f * fade + .02f, .13f * fade + .02f, 5, glow, false);
            b.cylinder(at(i, 0), at(i + 1, 0), .06f * fade + .01f, .06f * fade + .01f, 4, core, false);
            if (i % 3 == 1) b.cylinder(at(i, 0), at(i, 0) + Vec3{.9f * std::sin(3.f * float(i)), -.7f, .9f * std::cos(3.f * float(i))}, .05f * fade + .01f, .01f, 4, glow, false);
        }
        for (int i = 0; i < 7; ++i) { // Funken springen vom Boden
            const float a = .8976f * float(i) + float(k), r = (.3f + 1.3f * ph) * (tall > 0.f ? 1.f : .7f), y = .25f + 1.5f * ph * (1.f - .6f * ph) + .5f * float(i % 2);
            b.box({r * std::cos(a), y, r * std::sin(a)}, {.05f, .11f * fade + .02f, .05f}, i % 2 ? core : glow);
        }
        if (tall > 0.f) b.cylinder({0, .12f, 0}, {0, .12f + .12f * fade, 0}, .4f + 1.8f * ph, .3f + 1.8f * ph, 24, glow, false);
        frames.push_back(std::move(b.data));
    }
    return frames;
}
/// Runenkreis: ein Ring aus Runen steigt auf und dreht sich.
inline Frames circle() {
    Frames frames;
    for (int k = 0; k < 18; ++k) {
        const float ph = (float(k) + .5f) / 18.f, open = std::min(1.f, ph * 4.f), fade = std::min(1.f, (1.f - ph) * 3.f), r = 3.4f * open, y = .15f + 1.1f * ph;
        fuhglgraphics::procedural::MeshBuilder b;
        const Vec3 rune{.35f, .95f, .85f}, warm{1.f, .62f, .08f};
        b.cylinder({0, .1f, 0}, {0, .1f + .08f * fade, 0}, r + .08f, r, 48, rune, false);
        b.cylinder({0, .1f, 0}, {0, .1f + .08f * fade, 0}, r * .62f + .06f, r * .62f, 40, warm, false);
        for (int i = 0; i < 10; ++i) { // jede Rune ein Stab mit zwei schrägen Zweigen
            const float a = .6283f * float(i) + 1.1f * ph, h = .55f * fade + .02f;
            const Vec3 foot{r * std::cos(a), y, r * std::sin(a)}, side{-std::sin(a), 0, std::cos(a)}, up{0, h, 0};
            b.cylinder(foot, foot + up * 1.6f, .045f, .045f, 4, rune, false);
            b.cylinder(foot + up * 1.5f, foot + up * (i % 2 ? .9f : 1.1f) + side * .32f, .04f, .04f, 4, rune, false);
            b.cylinder(foot + up * (i % 3 ? .9f : .5f), foot + up * (i % 3 ? .4f : 1.f) + side * (i % 2 ? .32f : -.32f), .04f, .04f, 4, rune, false);
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}
/// Wirbel aus Bändern (Windschritt) oder steigende Münzen (Goldrausch).
inline Frames rising(bool coins) {
    Frames frames;
    for (int k = 0; k < 14; ++k) {
        const float ph = (float(k) + .5f) / 14.f, fade = 1.f - ph;
        fuhglgraphics::procedural::MeshBuilder b;
        for (int i = 0; i < (coins ? 14 : 5); ++i) {
            const float a = (coins ? 2.4f : 1.2566f) * float(i) + (coins ? 1.f : 7.f) * ph;
            if (coins) {
                const float r = .6f + .12f * float(i), y = .2f + (2.4f + .1f * float(i % 5)) * ph;
                const Vec3 m{r * std::cos(a), y, r * std::sin(a)}, axis{std::cos(9.f * ph + float(i)), .2f, std::sin(9.f * ph + float(i))};
                b.cylinder(m, m + axis * .05f, .16f * fade + .02f, .16f * fade + .02f, 10, {1.f, .62f, .08f});
            } else
                for (int s = 0; s < 7; ++s) { // ein Band, das nach oben enger wird
                    const auto at = [&](int n, float more) { const float t = float(n) / 7.f, r = 1.5f - .7f * t; return Vec3{r * std::cos(a + 1.3f * t), .15f + 2.f * t * std::min(1.f, 2.f * ph) + more, r * std::sin(a + 1.3f * t)}; };
                    const float w = .16f * fade + .01f;
                    b.quadOut(at(s, -w), at(s + 1, -w), at(s + 1, w), at(s, w), {.95f, .96f, .98f}, {0, 1.f, 0});
                }
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::runtime::Model;
    const auto wilma = wilma::model();
    const auto shining = [](const char* name, Frames frames, Vec3 light) {
        Model model{name, std::move(frames), 0.f};
        model.shine[0] = light.x; model.shine[1] = light.y; model.shine[2] = light.z;
        model.besideEffect = true; // der Strahl, der Kreis: dazu kommen Partikel (effects/)
        return model;
    };
    std::vector<Model> all{Model{"hero", zombie::posed(wilma, 16, run, 16.f), 2.6f}, Model{"hero-idle", zombie::posed(wilma, 10, stand, 10.f), 0.f},
            shining("hero-whirl", whirl(), {.35f, .20f, .02f}), shining("hero-cry", cry(), {.35f, .20f, .02f}), shining("hero-bolt", bolt(9.f), {.35f, .75f, .85f}), shining("hero-spark", bolt(0.f), {.35f, .75f, .85f}),
            shining("hero-circle", circle(), {.15f, .55f, .45f}), shining("hero-wind", rising(false), {.35f, .45f, .50f}), shining("hero-gold", rising(true), {.55f, .35f, .04f}),
            Model{"hero-attack", zombie::posed(wilma, 12, strike, 11.f), 0.f}, Model{"hero-death", zombie::posed(wilma, 10, fall, 9.f), 0.f}};
    all[0].sockets = worn::sockets(worn::reference(), 16, run, 16.f);
    all[1].sockets = worn::sockets(worn::reference(), 10, stand, 10.f);
    all[all.size() - 2].sockets = worn::sockets(worn::reference(), 12, strike, 11.f);
    all[all.size() - 1].sockets = worn::sockets(worn::reference(), 10, fall, 9.f);
    // Ausrüstung: eigene Modelle, die jede Figur mit Haltepunkten tragen kann.
    std::vector<std::string> names{"circlet"};
    for (const auto& kind : gearKinds) names.push_back(kind.id);
    for (const auto& name : names)
        for (auto& part : worn::partsOf(name)) all.push_back(std::move(part));
    return all;
}

} // namespace towerdefense::held
