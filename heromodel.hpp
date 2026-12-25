// Der Held: aufrecht, blauer Waffenrock, roter Umhang, Schwert. Skelett wie der Zombie (zombie.hpp), eigener Körper und eigener Gang.
// Von oben erkennt man ihn an Umhang, hellem Haar und Goldreif.
#pragma once

#include "undead.hpp"

namespace towerdefense::held {

using namespace undead;
using zombie::Hips, zombie::Spine, zombie::Head, zombie::ArmL, zombie::ForeL, zombie::ArmR, zombie::ForeR, zombie::LegL, zombie::ShinL, zombie::LegR,
    zombie::ShinR;
using fuhgl::math::fromAxisAngle;

const Vec3 face{.78f, .58f, .44f}, locks{.45f, .30f, .16f}, coat{.18f, .40f, .72f}, cape{.72f, .16f, .12f}, boots{.30f, .17f, .10f}, dark{.12f, .09f, .08f},
    hose{.50f, .40f, .24f};

inline Body body() {
    sc::Sculpt z;
    // Rumpf und Waffenrock
    z.add(sc::ball({0, .94f, 0}, {.165f, .11f, .125f}), coat, Hips);
    z.add(sc::capsule({0, 1.02f, 0}, {0, 1.20f, .01f}, .13f, .15f), coat, Spine, .05f);
    z.add(sc::ball({0, 1.31f, .01f}, {.215f, .18f, .14f}), coat, Spine, .05f);
    z.add(sc::capsule({-.19f, 1.43f, 0}, {.19f, 1.43f, 0}, .085f, .085f), coat, Spine, .05f);
    skirt(z, coat, .64f, .215f);
    z.cut(sc::box({0, .66f, .2f}, {.035f, .36f, .3f}, .01f), hose); // vorn geschlitzt
    // Kopf
    z.add(sc::capsule({0, 1.46f, .02f}, {0, 1.60f, .045f}, .058f, .056f), face, Spine, .02f);
    z.add(sc::ball({0, 1.735f, .05f}, {.112f, .135f, .122f}), face, Head, .01f);
    z.add(sc::capsule({0, 1.67f, .08f}, {0, 1.635f, .115f}, .08f, .055f), face, Head, .03f);
    z.add(sc::capsule({0, 1.73f, .165f}, {0, 1.695f, .188f}, .013f, .02f), face, Head, .012f);
    for (const float x : {-.115f, .115f}) z.add(sc::ball({x, 1.72f, .045f}, {.017f, .035f, .026f}), face, Head, .006f);
    z.add(sc::ball({0, 1.79f, .01f}, {.128f, .115f, .135f}), locks, Head, .01f); // Haar
    z.add(sc::capsule({0, 1.78f, -.07f}, {0, 1.58f, -.085f}, .105f, .07f), locks, Head, .03f);
    z.cut(sc::ball({0, 1.735f, .20f}, {.088f, .075f, .075f}), face);
    z.add(sc::capsule({-.055f, 1.635f, .10f}, {.055f, 1.635f, .10f}, .048f, .048f), locks, Head, .02f); // Bart
    // Arme
    for (const float s : {1.f, -1.f}) {
        const int a = s > 0 ? ArmL : ArmR, f = s > 0 ? ForeL : ForeR, t = s > 0 ? LegL : LegR, u = s > 0 ? ShinL : ShinR;
        z.add(sc::capsule({s * .22f, 1.43f, 0}, {s * .325f, 1.14f, 0}, .085f, .066f), coat, a, .035f);
        z.add(sc::capsule({s * .33f, 1.13f, 0}, {s * .35f, .90f, 0}, .062f, .052f), boots, f, .02f); // Armschienen
        z.add(sc::ball({s * .36f, .80f, .01f}, {.038f, .062f, .050f}), face, f, .02f);
        z.add(sc::capsule({s * .095f, .92f, 0}, {s * .128f, .50f, 0}, .095f, .070f), hose, t, .025f);
        z.add(sc::capsule({s * .128f, .50f, 0}, {s * .14f, .10f, 0}, .074f, .064f), boots, u, .012f);
        z.add(sc::capsule({s * .14f, .055f, .0f}, {s * .15f, .05f, .15f}, .058f, .050f), boots, u, .025f);
    }
    // Umhang
    for (int i = 0; i < 5; ++i) {
        const float x = -.22f + .11f * float(i);
        z.add(sc::capsule({x * .9f, 1.47f, -.12f}, {x * 1.2f, .95f, -.22f}, .070f, .078f), cape, Spine, .03f);
        z.add(sc::capsule({x * 1.2f, .95f, -.22f}, {x * 1.5f, .42f, -.34f}, .078f, .045f), cape, Hips, .03f);
    }
    // Hartes: Reif, Schulterplatten, Gürtel, Schwert
    Gear crown{Head, {}}, plates{Spine, {}}, belt{Hips, {}}, sword{ForeR, {}};
    crown.part.cylinder({0, 1.795f, .025f}, {0, 1.825f, .02f}, .137f, .135f, 12, yellow, false);
    for (const float x : {-.043f, .043f}) { // Augen und Brauen
        crown.part.box({x, 1.738f, .166f}, {.022f, .015f, .010f}, linen);
        crown.part.box({x, 1.738f, .174f}, {.010f, .013f, .006f}, dark);
        crown.part.box({x, 1.767f, .168f}, {.028f, .007f, .012f}, boots);
    }
    Kit shoulders;
    for (const float s : {1.f, -1.f}) shoulders.add(kit::ball({s * .27f, 1.485f, 0}, {.125f, .085f, .125f}), steel);
    plates.part.append(shoulders.build().mesh);
    plates.part.box({0, 1.44f, .135f}, {.03f, .03f, .015f}, yellow); // Fibel
    belt.part.cylinder({0, .985f, 0}, {0, 1.04f, 0}, .20f, .195f, 10, boots, true);
    belt.part.box({0, 1.012f, .195f}, {.04f, .035f, .012f}, yellow);
    sword.part.box({-.36f, .78f, .55f}, {.011f, .035f, .45f}, steel); // quer in der Faust wie beim Ritter
    sword.part.box({-.36f, .78f, .09f}, {.02f, .12f, .022f}, yellow);
    sword.part.box({-.36f, .78f, -.03f}, {.018f, .022f, .09f}, boots);
    return {std::move(z), {crown, plates, belt, sword}};
}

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
    const auto shape = body();
    auto moving = animate(shape, plain, 1.f, run, fall, strike);
    auto resting = animate(shape, plain, 1.f, stand, fall, strike);
    return {Model{"hero", std::move(moving.walk), 2.6f}, Model{"hero-idle", std::move(resting.walk), 0.f},
            Model{"hero-whirl", whirl(), 0.f}, Model{"hero-cry", cry(), 0.f},
            Model{"hero-attack", std::move(moving.attack), 0.f}, Model{"hero-death", std::move(moving.die), 0.f}};
}

} // namespace towerdefense::held
