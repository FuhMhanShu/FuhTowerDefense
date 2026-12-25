// Bewegungen der Heldin und ihre Fähigkeiten im Bild. Die Figur selbst steht in wilma.hpp, das Skelett ist das des Zombies (zombie.hpp).
#pragma once

#include "undead.hpp"
#include "wilma.hpp"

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

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::runtime::Model;
    const auto wilma = wilma::model();
    return {Model{"hero", zombie::posed(wilma, 16, run, 16.f), 2.6f}, Model{"hero-idle", zombie::posed(wilma, 10, stand, 10.f), 0.f},
            Model{"hero-whirl", whirl(), 0.f}, Model{"hero-cry", cry(), 0.f},
            Model{"hero-attack", zombie::posed(wilma, 12, strike, 11.f), 0.f}, Model{"hero-death", zombie::posed(wilma, 10, fall, 9.f), 0.f}};
}

} // namespace towerdefense::held
