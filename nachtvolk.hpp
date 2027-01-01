// Runner, Koloss und die vier Neuen: Zombiehund, Totengräber, Fackelträger, Rammbock. Körper und Skelett wie in
// undead.hpp, nur der Hund hat vier Beine und ein eigenes Skelett.
#pragma once

#include "siege.hpp"
#include "undead.hpp"

namespace towerdefense::nachtvolk {

using undead::Body;
using undead::Gear;
using undead::Frames;
using undead::Set;
using undead::same;
using zombie::Vec3;
namespace sc = fuhgl::render::sculpt;
using Pose = std::vector<sc::JointPose>;

inline fuhgl::math::Quat turn(float x, float y = 0.f, float z = 0.f) {
    using fuhgl::math::fromAxisAngle;
    return fromAxisAngle(z, {0, 0, 1}) * fromAxisAngle(y, {0, 1, 0}) * fromAxisAngle(x, {1, 0, 0});
}

const Vec3 coat{.24f, .22f, .26f}, boar{.30f, .26f, .20f}, olive{.27f, .33f, .16f}, soot{.10f, .09f, .09f};

// ---- Runner: ausgezehrt, ohne Hemd, rennt vornübergebeugt ----
inline Body runner() {
    using namespace zombie;
    auto z = zombie::sculpt();
    for (int i = 0; i < 4; ++i) // Rippen drücken durch die Haut
        for (const float s : {1.f, -1.f}) z.add(sc::capsule({s * .05f, 1.37f - .05f * float(i), .138f - .006f * float(i)}, {s * .165f, 1.34f - .052f * float(i), .075f}, .012f, .009f), shirt, Spine, .012f);
    for (int i = 0; i < 6; ++i) z.add(sc::ball({0, 1.06f + .075f * float(i), -.125f - .012f * float(i % 2)}, {.022f, .022f, .026f}), shirt, Spine, .012f); // Wirbel
    z.cut(sc::ball({-.05f, 1.08f, .150f}, {.11f, .055f, .06f}), shirt); // eingefallener Bauch
    z.add(sc::capsule({-.13f, .985f, -.03f}, {-.19f, .74f, -.10f}, .030f, .008f), trousers, Hips, .01f); // Hemdfetzen am Bund
    z.add(sc::capsule({.12f, .985f, -.05f}, {.17f, .70f, -.13f}, .034f, .008f), trousers, Hips, .01f);
    return {std::move(z), {}};
}
inline Vec3 barePaint(const Vec3& p, const Vec3& colour) { return zombie::paint(p, same(colour, zombie::shirt) ? zombie::skin : colour); }
inline Pose run(float ph) {
    using namespace zombie;
    const float w = 6.2831853f * ph, s = std::sin(w), c = std::cos(w);
    Pose p(11);
    p[Hips].rotation = turn(.16f, .16f * s, .04f * s);
    p[Hips].offset = {0, .07f * std::fabs(c) - .07f, 0};
    p[Spine].rotation = turn(.42f, -.30f * s);
    p[Head].rotation = turn(-.55f + .08f * std::sin(2 * w), .10f * s, .14f);
    p[ArmL].rotation = turn(-.75f + 1.0f * s, 0, .10f); // Arme schlackern mit
    p[ArmR].rotation = turn(-.75f - 1.0f * s, 0, -.10f);
    p[ForeL].rotation = turn(-.95f + .35f * s);
    p[ForeR].rotation = turn(-.95f - .35f * s);
    p[LegL].rotation = turn(-.25f - .95f * s);
    p[LegR].rotation = turn(-.25f + .95f * s);
    p[ShinL].rotation = turn(.30f + 1.15f * std::max(0.f, c));
    p[ShinR].rotation = turn(.30f + 1.15f * std::max(0.f, -c));
    return p;
}
/// Springt an und schlägt mit beiden Klauen abwechselnd.
inline Pose claw(float ph) {
    using namespace zombie;
    const float left = ph < .45f ? std::sin(ph / .45f * 1.5707963f) : std::max(0.f, 1.f - (ph - .45f) / .12f), hitL = std::clamp((ph - .45f) / .12f, 0.f, 1.f) * (1.f - std::clamp((ph - .75f) / .25f, 0.f, 1.f));
    const float right = ph < .62f ? std::sin(std::max(0.f, ph - .15f) / .47f * 1.5707963f) : std::max(0.f, 1.f - (ph - .62f) / .10f), hitR = std::clamp((ph - .62f) / .10f, 0.f, 1.f) * (1.f - std::clamp((ph - .85f) / .15f, 0.f, 1.f));
    Pose p(11);
    p[Hips].rotation = turn(.12f);
    p[Hips].offset = {0, -.06f, .10f * (hitL + hitR)};
    p[Spine].rotation = turn(.30f + .18f * (hitL + hitR), .45f * (hitL - hitR) - .35f * (left - right));
    p[Head].rotation = turn(-.45f - .2f * hitR, 0, .12f);
    p[ArmL].rotation = turn(-1.2f - 1.5f * left + .3f * hitL, 0, .25f * left - .35f * hitL);
    p[ArmR].rotation = turn(-1.2f - 1.5f * right + .3f * hitR, 0, -.25f * right + .35f * hitR);
    p[ForeL].rotation = turn(-.9f + .6f * hitL);
    p[ForeR].rotation = turn(-.9f + .6f * hitR);
    p[LegL].rotation = turn(-.55f);
    p[LegR].rotation = turn(.35f);
    p[ShinL].rotation = turn(.55f);
    p[ShinR].rotation = turn(.35f);
    return p;
}

// ---- Koloss: Fleischberg mit Schulterkissen aus Moos und Knochen, Fäuste in Eisen ----
inline Body tank() {
    using namespace zombie;
    auto z = zombie::sculpt();
    z.add(sc::ball({0, 1.13f, .07f}, {.33f, .27f, .27f}), skin, Spine, .06f);         // Bauch
    z.add(sc::capsule({-.26f, 1.42f, -.02f}, {.26f, 1.42f, -.02f}, .19f, .19f), skin, Spine, .06f);
    z.add(sc::ball({0, 1.52f, -.09f}, {.26f, .16f, .16f}), skin, Spine, .05f);         // Buckel
    z.add(sc::ball({0, .91f, .01f}, {.27f, .15f, .20f}), trousers, Hips, .05f);
    z.cut(sc::ball({.10f, 1.10f, .33f}, {.09f, .10f, .06f}), flesh);                    // offene Wunde
    for (int i = 0; i < 3; ++i) z.add(sc::capsule({.03f, 1.06f + .04f * float(i), .275f}, {.17f, 1.07f + .04f * float(i), .245f}, .012f, .010f), bone, Spine);
    for (int i = 0; i < 5; ++i) z.add(sc::capsule({-.22f + .035f * float(i), 1.26f - .055f * float(i), .27f + .01f * float(i % 2)}, {-.17f + .035f * float(i), 1.29f - .055f * float(i), .275f}, .008f, .008f), soot, Spine); // Nähte
    for (const float s : {1.f, -1.f}) {
        const int a = s > 0 ? ArmL : ArmR, f = s > 0 ? ForeL : ForeR, t = s > 0 ? LegL : LegR, u = s > 0 ? ShinL : ShinR;
        z.add(sc::capsule({s * .33f, 1.40f, 0}, {s * .37f, 1.15f, 0}, .145f, .115f), skin, a, .05f);
        z.add(sc::capsule({s * .37f, 1.12f, 0}, {s * .385f, .86f, 0}, .115f, .10f), skin, f, .04f);
        z.add(sc::ball({s * .385f, .74f, .02f}, {.125f, .13f, .125f}), skin, f, .03f);  // Faust
        for (int k = 0; k < 4; ++k) z.add(sc::ball({s * .39f, .665f, -.055f + .045f * float(k)}, {.055f, .035f, .027f}), skin, f, .008f);
        z.add(sc::capsule({s * .33f, .90f, 0}, {s * .43f, .90f, 0}, .115f, .115f), horde_models::plate, f, .005f); // eiserner Armreif
        z.add(sc::ball({s * .34f, 1.50f, -.01f}, {.18f, .13f, .17f}), olive, Spine, .02f);
        for (int k = 0; k < 3; ++k) {
            const Vec3 foot{s * (.27f + .075f * float(k)), 1.60f - .03f * float(k * k), -.04f + .05f * float(k % 2)};
            z.add(sc::capsule(foot, {foot.x + s * (.02f + .05f * float(k)), foot.y + .17f - .03f * float(k), foot.z * 1.3f}, .030f, .004f), bone, Spine, .008f);
        }
        z.add(sc::capsule({s * .13f, .88f, 0}, {s * .16f, .50f, 0}, .145f, .115f), trousers, t, .03f);
        z.add(sc::capsule({s * .16f, .48f, 0}, {s * .16f, .12f, 0}, .115f, .095f), trousers, u, .02f);
        z.add(sc::capsule({s * .16f, .07f, -.02f}, {s * .17f, .06f, .14f}, .085f, .075f), leather, u, .02f);
    }
    return {std::move(z), {}};
}
inline Pose stomp(float ph) {
    using namespace zombie;
    const float w = 6.2831853f * ph, s = std::sin(w), c = std::cos(w);
    Pose p(11);
    p[Hips].rotation = turn(0, .12f * s, .10f * s);
    p[Hips].offset = {.05f * s, .03f * std::cos(2 * w) - .03f, 0};
    p[Spine].rotation = turn(.24f, -.18f * s, -.07f * s);
    p[Head].rotation = turn(-.18f, .08f * s, .05f * s);
    p[ArmL].rotation = turn(-.30f + .45f * s, 0, .26f);
    p[ArmR].rotation = turn(-.30f - .45f * s, 0, -.26f);
    p[ForeL].rotation = turn(-.55f + .15f * s);
    p[ForeR].rotation = turn(-.55f - .15f * s);
    p[LegL].rotation = turn(-.42f * s, 0, .05f);
    p[LegR].rotation = turn(.42f * s, 0, -.05f);
    p[ShinL].rotation = turn(.10f + .55f * std::max(0.f, c));
    p[ShinR].rotation = turn(.10f + .55f * std::max(0.f, -c));
    return p;
}
/// Hebt beide Fäuste über den Kopf und lässt sie fallen.
inline Pose smash(float ph) {
    using namespace zombie;
    const float up = ph < .55f ? std::sin(ph / .55f * 1.5707963f) : std::max(0.f, 1.f - (ph - .55f) / .15f);
    const float hit = ph < .55f ? 0.f : std::min(1.f, (ph - .55f) / .15f) * (1.f - .8f * std::clamp((ph - .85f) / .15f, 0.f, 1.f));
    auto p = stomp(0.f);
    p[Hips].offset = {0, -.03f - .14f * hit, .06f * hit};
    p[Spine].rotation = turn(.24f - .55f * up + .55f * hit);
    p[Head].rotation = turn(-.18f - .25f * up + .1f * hit);
    p[ArmL].rotation = turn(-.30f - 2.5f * up - .7f * hit, 0, .26f - .30f * up - .20f * hit);
    p[ArmR].rotation = turn(-.30f - 2.5f * up - .7f * hit, 0, -.26f + .30f * up + .20f * hit);
    p[ForeL].rotation = p[ForeR].rotation = turn(-.55f - .5f * up + .35f * hit);
    p[LegL].rotation = turn(-.5f * hit, 0, .12f);
    p[LegR].rotation = turn(-.35f * hit, 0, -.12f);
    p[ShinL].rotation = p[ShinR].rotation = turn(.10f + .7f * hit);
    return p;
}

// ---- Totengräber: Schlapphut, langer Mantel, Schaufel, Knochen im Gürtel ----
inline Body digger() {
    using namespace zombie;
    auto z = zombie::sculpt();
    z.add(sc::capsule({0, 1.04f, 0}, {0, 1.38f, 0}, .165f, .185f), coat, Spine, .03f);
    z.add(sc::capsule({-.2f, 1.45f, 0}, {.2f, 1.45f, 0}, .10f, .10f), coat, Spine, .04f);
    for (int i = 0; i < 9; ++i) { // Mantelschöße in Bahnen, vorn offen
        const float a = .65f + .62f * float(i), low = .36f + .05f * std::sin(2.9f * float(i));
        z.add(sc::capsule({.13f * std::sin(a), 1.0f, .11f * std::cos(a)}, {.25f * std::sin(a), low, .22f * std::cos(a) - .02f}, .060f, .050f), i % 2 ? coat : coat * .8f, Hips, .015f);
    }
    for (const float s : {1.f, -1.f}) {
        z.add(sc::capsule({s * .25f, 1.40f, 0}, {s * .33f, 1.14f, 0}, .095f, .075f), coat, s > 0 ? ArmL : ArmR, .03f);
        z.add(sc::capsule({s * .33f, 1.12f, 0}, {s * .345f, .96f, 0}, .072f, .080f), coat, s > 0 ? ForeL : ForeR, .02f);
        z.add(sc::capsule({s * .05f, 1.50f, .06f}, {s * .13f, 1.40f, .13f}, .030f, .022f), coat * .8f, Spine, .01f); // Kragen
    }
    Gear hat{Head, {}}, spade{ForeR, {}}, belt{Hips, {}};
    hat.part.cylinder({0, 1.80f, .03f}, {.01f, 1.825f, .03f}, .31f, .28f, 16, soot, true);
    hat.part.cylinder({0, 1.82f, .03f}, {.02f, 2.03f, -.01f}, .150f, .115f, 12, soot, true);
    hat.part.cylinder({0, 1.825f, .03f}, {.005f, 1.865f, .027f}, .157f, .152f, 12, undead::cord, false);
    spade.part.cylinder({-.36f, .73f, -.55f}, {-.36f, .71f, .80f}, .018f, .018f, 6, undead::wood, true);
    spade.part.box({-.36f, .73f, -.57f}, {.07f, .016f, .016f}, undead::wood);
    const Vec3 a{-.46f, .715f, .78f}, b{-.26f, .715f, .78f}, c{-.27f, .700f, 1.04f}, d{-.45f, .700f, 1.04f}, tip{-.36f, .695f, 1.14f};
    for (const float side : {.011f, -.011f}) {
        const Vec3 o{0, side, 0}, in{-.36f, .705f, .95f};
        spade.part.quadOut(a + o, b + o, c + o, d + o, undead::steel, in);
        spade.part.quadOut(d + o, c + o, tip + o, tip + o, undead::steel, in);
    }
    belt.part.cylinder({0, .985f, 0}, {0, 1.03f, 0}, .205f, .20f, 12, zombie::leather, true);
    for (int i = 0; i < 3; ++i) belt.part.cylinder({.13f + .045f * float(i), .98f, .17f - .03f * float(i)}, {.15f + .05f * float(i), .80f, .19f - .03f * float(i)}, .014f, .010f, 5, bone, true);
    return {std::move(z), {hat, spade, belt}};
}

// ---- Fackelträger: verkohlt, Lederschürze, in jeder Hand Feuer ----
inline Gear torch(int joint, float s) {
    Gear g{joint, {}};
    g.part.cylinder({s * .36f, .75f, -.20f}, {s * .36f, .73f, .52f}, .020f, .026f, 6, undead::wood, true);
    g.part.cylinder({s * .36f, .73f, .46f}, {s * .36f, .725f, .60f}, .055f, .065f, 8, soot, true);
    for (int i = 0; i < 5; ++i) { // Flammen lodern nach vorn, in der Faust also später nach oben
        const float a = 1.2566f * float(i), r = .035f;
        g.part.cylinder({s * .36f + r * std::cos(a), .725f + r * std::sin(a), .58f}, {s * .36f + 1.6f * r * std::cos(a + .5f), .725f + 1.6f * r * std::sin(a + .5f), .80f + .05f * float(i % 3)}, .045f, .004f, 5, zombie::eye, true);
    }
    return g;
}
inline Body torchbearer() {
    using namespace zombie;
    auto z = zombie::sculpt();
    Gear apron{Hips, {}};
    z.add(sc::ball({0, 1.80f, .005f}, {.135f, .10f, .135f}), leather, Head, .01f); // Lederkappe
    z.add(sc::capsule({0, 1.06f, .02f}, {0, 1.34f, .03f}, .155f, .175f), leather, Spine, .02f);
    const Vec3 a{-.15f, .99f, .175f}, b{.15f, .99f, .175f}, c{.17f, .50f, .22f}, d{-.17f, .50f, .22f};
    apron.part.quadOut(a, b, c, d, undead::habit, {0, .7f, 0});
    apron.part.cylinder({0, .985f, 0}, {0, 1.03f, 0}, .205f, .20f, 12, undead::cord, true);
    return {std::move(z), {apron, torch(ForeR, -1.f), torch(ForeL, 1.f)}};
}
inline Vec3 charredPaint(const Vec3& p, const Vec3& colour) {
    if (same(colour, zombie::skin)) return same(zombie::paint(p, colour), zombie::blotch) ? Vec3{.22f, .17f, .13f} : Vec3{.36f, .27f, .19f};
    if (same(colour, zombie::shirt)) return {.17f, .12f, .09f};
    return colour;
}
// ---- Zombiehund ----
enum HoundJoint { Trunk, Neck, Skull, Jaw, FrontL, PawL, FrontR, PawR, HindL, HockL, HindR, HockR, Tail };
inline std::vector<sc::Bone> houndBones() {
    return {{-1, {0, .62f, 0}}, {Trunk, {0, .72f, .34f}}, {Neck, {0, .90f, .52f}}, {Skull, {0, .87f, .56f}},
            {Trunk, {.11f, .58f, .30f}}, {FrontL, {.115f, .30f, .27f}}, {Trunk, {-.11f, .58f, .30f}}, {FrontR, {-.115f, .30f, .27f}},
            {Trunk, {.10f, .60f, -.36f}}, {HindL, {.11f, .32f, -.42f}}, {Trunk, {-.10f, .60f, -.36f}}, {HindR, {-.11f, .32f, -.42f}}, {Trunk, {0, .70f, -.48f}}};
}
inline sc::Sculpt hound() {
    using zombie::bone; using zombie::flesh; using zombie::tooth;
    const Vec3 fur{.27f, .22f, .18f}, raw{.36f, .27f, .19f};
    sc::Sculpt z;
    const auto add = [&](const Vec3& colour, int joint, const sc::Shape& shape, float k = 0.f) { z.add(shape, colour, joint, k); };
    add(fur, Trunk, sc::ball({0, .64f, .20f}, {.155f, .19f, .25f}));
    add(fur, Trunk, sc::capsule({0, .65f, .15f}, {0, .66f, -.34f}, .135f, .10f), .06f);
    add(fur, Trunk, sc::ball({0, .64f, -.36f}, {.12f, .14f, .15f}), .04f);
    z.cut(sc::ball({0, .50f, -.14f}, {.13f, .09f, .20f}), raw); // hohler Bauch
    z.cut(sc::ball({.13f, .62f, .02f}, {.07f, .115f, .15f}), flesh);
    for (int i = 0; i < 5; ++i) add(bone, Trunk, sc::capsule({.045f, .73f, -.085f + .05f * float(i)}, {.108f, .60f, -.075f + .05f * float(i)}, .012f, .009f));
    for (int i = 0; i < 9; ++i) add(bone, Trunk, sc::ball({0, .785f - .003f * float(i * i) * .3f, .28f - .085f * float(i)}, {.016f, .026f, .024f}), .012f); // Rückgrat
    add(fur, Neck, sc::capsule({0, .72f, .32f}, {0, .88f, .50f}, .105f, .075f), .05f);
    for (int i = 0; i < 6; ++i) add(zombie::hair, Neck, sc::capsule({.02f * float(i % 3 - 1), .82f + .022f * float(i), .27f + .035f * float(i)}, {.03f * float(i % 3 - 1), .92f + .022f * float(i), .19f + .035f * float(i)}, .022f, .004f), .01f); // Mähne
    add(fur, Skull, sc::ball({0, .92f, .55f}, {.078f, .075f, .095f}), .01f);
    add(raw, Skull, sc::capsule({0, .905f, .60f}, {0, .880f, .765f}, .050f, .034f), .02f);
    add(zombie::leather, Skull, sc::ball({0, .895f, .800f}, {.020f, .016f, .016f}), .004f);
    for (const float s : {1.f, -1.f}) {
        add(fur, Skull, sc::capsule({s * .045f, .975f, .515f}, {s * .075f, s > 0 ? 1.075f : 1.03f, .485f}, .030f, .006f), .008f); // ein Ohr ist halb ab
        z.cut(sc::ball({s * .042f, .930f, .628f}, {.022f, .020f, .024f}), zombie::rot);
        add(zombie::eye, Skull, sc::ball({s * .041f, .930f, .620f}, .020f));
        for (int i = 0; i < 4; ++i) add(tooth, Skull, sc::capsule({s * (.034f - .003f * float(i)), .862f, .660f + .036f * float(i)}, {s * (.033f - .003f * float(i)), i == 3 ? .818f : .838f, .664f + .036f * float(i)}, .0085f, .003f));
        for (int i = 0; i < 3; ++i) add(tooth, Jaw, sc::capsule({s * .026f, .818f, .655f + .04f * float(i)}, {s * .026f, .844f, .657f + .04f * float(i)}, .0075f, .003f));
    }
    add(raw, Jaw, sc::capsule({0, .845f, .575f}, {0, .803f, .745f}, .032f, .022f));
    add(flesh, Jaw, sc::capsule({0, .835f, .62f}, {.012f, .815f, .775f}, .017f, .011f), .004f); // Zunge
    for (const float s : {1.f, -1.f}) {
        const int up = s > 0 ? FrontL : FrontR, low = s > 0 ? PawL : PawR, thigh = s > 0 ? HindL : HindR, hock = s > 0 ? HockL : HockR;
        add(fur, up, sc::capsule({s * .105f, .60f, .29f}, {s * .115f, .31f, .27f}, .062f, .038f), .02f);
        add(raw, low, sc::capsule({s * .115f, .31f, .27f}, {s * .118f, .06f, .29f}, .034f, .024f), .01f);
        add(raw, low, sc::ball({s * .118f, .035f, .315f}, {.038f, .030f, .055f}), .012f);
        add(fur, thigh, sc::capsule({s * .095f, .62f, -.36f}, {s * .112f, .34f, -.40f}, .080f, .042f), .03f);
        if (s < 0) { // ein Hinterlauf ist bis auf den Knochen kahl
            add(bone, hock, sc::capsule({s * .112f, .33f, -.41f}, {s * .118f, .20f, -.50f}, .020f, .016f));
            add(bone, hock, sc::capsule({s * .118f, .20f, -.50f}, {s * .118f, .05f, -.44f}, .016f, .014f));
        } else {
            add(raw, hock, sc::capsule({s * .112f, .33f, -.41f}, {s * .118f, .20f, -.50f}, .036f, .026f), .01f);
            add(raw, hock, sc::capsule({s * .118f, .20f, -.50f}, {s * .118f, .06f, -.44f}, .025f, .022f), .01f);
        }
        add(raw, hock, sc::ball({s * .118f, .032f, -.415f}, {.036f, .028f, .052f}), .012f);
        for (int i = 0; i < 3; ++i)
            for (const auto& [joint, z0] : {std::pair{low, .355f}, std::pair{hock, -.378f}})
                add(zombie::leather, joint, sc::capsule({s * .118f + .020f * float(i - 1), .028f, z0}, {s * .118f + .024f * float(i - 1), .012f, z0 + .035f}, .009f, .003f));
    }
    add(fur, Tail, sc::capsule({0, .71f, -.46f}, {0, .60f, -.66f}, .036f, .020f), .02f);
    add(bone, Tail, sc::capsule({0, .60f, -.66f}, {0, .53f, -.76f}, .013f, .006f));
    return z;
}
inline Pose gallop(float ph) {
    const float w = 6.2831853f * ph, s = std::sin(w), c = std::cos(w);
    Pose p(13);
    p[Trunk].rotation = turn(.16f * s, 0, .02f * c);
    p[Trunk].offset = {0, .07f * std::max(0.f, c) - .02f, 0};
    p[Neck].rotation = turn(.20f - .14f * s);
    p[Skull].rotation = turn(.05f - .10f * s);
    p[Jaw].rotation = turn(.30f + .08f * s);
    for (const auto& [leg, shin, lag] : {std::tuple{FrontL, PawL, 0.f}, std::tuple{FrontR, PawR, .55f}}) {
        p[std::size_t(leg)].rotation = turn(-.85f * std::sin(w + lag));
        p[std::size_t(shin)].rotation = turn(.15f + .95f * std::max(0.f, std::cos(w + lag)));
    }
    for (const auto& [leg, shin, lag] : {std::tuple{HindL, HockL, 2.7f}, std::tuple{HindR, HockR, 3.2f}}) {
        p[std::size_t(leg)].rotation = turn(-.15f - .85f * std::sin(w + lag));
        p[std::size_t(shin)].rotation = turn(-.10f + .70f * std::max(0.f, std::cos(w + lag)));
    }
    p[Tail].rotation = turn(.55f + .2f * s, .15f * c);
    return p;
}
/// Duckt sich, springt hoch und verbeißt sich.
inline Pose bite(float ph) {
    const float crouch = std::sin(std::clamp(ph / .40f, 0.f, 1.f) * 3.1415927f), leap = std::clamp((ph - .35f) / .30f, 0.f, 1.f) * (1.f - std::clamp((ph - .80f) / .20f, 0.f, 1.f));
    const float shake = leap > .95f ? std::sin(ph * 70.f) : 0.f;
    Pose p(13);
    p[Trunk].rotation = turn(-.55f * leap + .10f * crouch);
    p[Trunk].offset = {0, -.12f * crouch + .20f * leap, .18f * leap - .08f * crouch};
    p[Neck].rotation = turn(.10f * crouch - .15f * leap, .25f * shake);
    p[Skull].rotation = turn(-.10f + .25f * leap, .20f * shake);
    p[Jaw].rotation = turn(ph < .66f ? .25f + .75f * leap : .10f);
    p[FrontL].rotation = turn(-1.3f * leap + .4f * crouch, 0, .1f);
    p[FrontR].rotation = turn(-1.1f * leap + .4f * crouch, 0, -.1f);
    p[PawL].rotation = p[PawR].rotation = turn(.9f * leap - .5f * crouch);
    p[HindL].rotation = p[HindR].rotation = turn(.55f * leap - .5f * crouch);
    p[HockL].rotation = p[HockR].rotation = turn(.6f * crouch);
    p[Tail].rotation = turn(.6f);
    return p;
}
inline Pose tumble(float ph) {
    const float fall = ph * ph * (3.f - 2.f * ph), kick = std::sin(3.1415927f * ph);
    Pose p(13);
    p[Trunk].rotation = turn(.25f * kick, 0, 1.5f * fall);
    p[Trunk].offset = {-.10f * fall, -.47f * fall + .10f * kick, 0};
    p[Neck].rotation = turn(.5f * fall - .4f * kick);
    p[Jaw].rotation = turn(.5f);
    for (const int leg : {FrontL, FrontR, HindL, HindR}) p[std::size_t(leg)].rotation = turn((leg < HindL ? -.6f : .5f) * kick + .3f * fall);
    for (const int shin : {PawL, PawR, HockL, HockR}) p[std::size_t(shin)].rotation = turn(.6f * kick + .2f * fall);
    return p;
}
inline Frames houndFrames(const sc::Model& model, int count, Pose (*at)(float), float last, float scale) {
    const auto skeleton = houndBones();
    Frames frames;
    for (int k = 0; k < count; ++k) {
        auto mesh = sc::pose(model, skeleton, at(float(k) / last));
        for (std::size_t v = 0; v < mesh.vertexCount(); ++v) {
            float* f = &mesh.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex];
            f[0] *= -scale; f[1] *= scale; f[2] *= -scale; f[3] = -f[3]; f[5] = -f[5];
        }
        frames.push_back(std::move(mesh));
    }
    return frames;
}

// ---- Rammbock: vier Zombies tragen einen Baumstamm mit eisernem Widderkopf ----
inline fuhgl::render::MeshData ramLog() { // hängt in der Hocke auf Hüfthöhe, Stoßrichtung +Z
    Kit m;
    const Vec3 bark{.36f, .21f, .09f}, iron{.24f, .25f, .28f}, horn{.80f, .73f, .55f};
    m.add(kit::capsule({0, .98f, -1.7f}, {0, .98f, 1.55f}, .20f, .22f), bark);
    for (const float z : {-1.35f, -.45f, .45f, 1.25f}) m.add(kit::capsule({0, .98f, z}, {0, .98f, z + .10f}, .245f, .245f), iron);
    m.add(kit::ball({0, 1.0f, 1.78f}, {.24f, .26f, .30f}), iron);
    m.add(kit::ball({0, .92f, 2.02f}, {.15f, .15f, .16f}), iron);
    for (const float s : {-1.f, 1.f}) {
        const Vec3 way[] = {{s * .17f, 1.16f, 1.72f}, {s * .36f, 1.22f, 1.58f}, {s * .44f, 1.04f, 1.50f}, {s * .42f, .88f, 1.66f}, {s * .34f, .86f, 1.84f}};
        for (int i = 0; i < 4; ++i) m.add(kit::capsule(way[i], way[i + 1], .075f - .014f * float(i), .061f - .014f * float(i)), horn);
        m.add(kit::ball({s * .10f, 1.08f, 1.99f}, .045f), zombie::eye);
        for (const float z : {-.95f, .95f}) m.add(kit::capsule({0, .98f, z}, {s * .55f, .93f, z}, .045f, .040f), bark); // Tragestangen
    }
    return m.build().mesh;
}
inline Pose haul(float ph) { // schleppen: tief in den Knien, die Hände an der Stange
    auto p = zombie::walk(ph);
    p[zombie::ArmL].rotation = turn(-.45f, 0, .10f);
    p[zombie::ArmR].rotation = turn(-.45f, 0, -.10f);
    p[zombie::ForeL].rotation = p[zombie::ForeR].rotation = turn(-.35f);
    p[zombie::Spine].rotation = turn(.40f);
    p[zombie::Head].rotation = turn(-.45f, 0, .1f);
    return p;
}
/// `kind`: 0 = tragen, 1 = zurückschwingen und stoßen, 2 = fallen lassen.
inline Frames ramFrames(const std::array<sc::Model, 2>& crew, int kind, int n) {
    std::array<Frames, 2> men;
    for (std::size_t i = 0; i < 2; ++i) men[i] = zombie::posed(crew[i], n, kind == 2 ? zombie::die : haul, kind == 2 ? float(n - 1) : float(n));
    auto log = ramLog();
    for (std::size_t v = 0; v + 10 < log.vertices.size(); v += fuhgl::render::MeshData::kFloatsPerVertex) // Blickrichtung -Z
        for (const std::size_t k : {0u, 2u, 3u, 5u}) log.vertices[v + k] = -log.vertices[v + k];
    Frames frames;
    for (int k = 0; k < n; ++k) {
        const float ph = float(k) / float(kind == 2 ? n - 1 : n);
        const float swing = kind != 1 ? 0.f : ph < .55f ? .55f * std::sin(ph / .55f * 1.5707963f) : ph < .72f ? .55f - 1.25f * (ph - .55f) / .17f : -.70f + .70f * (ph - .72f) / .28f;
        fuhgl::render::MeshData mesh;
        siege::append(mesh, log, {0, kind == 2 ? -.76f * ph * ph : .02f * std::cos(12.566371f * ph), swing});
        for (int i = 0; i < 4; ++i) {
            const float side = i % 2 ? 1.f : -1.f, z = i < 2 ? -.80f : 1.10f;
            const auto at = std::size_t(kind == 1 ? 0 : kind == 2 ? k : (k + i * n / 4) % n);
            siege::append(mesh, men[std::size_t((i + i / 2) % 2)][at], {side * .62f + (kind == 2 ? .35f * side * ph : 0.f), 0, z + .35f * swing});
        }
        frames.push_back(std::move(mesh));
    }
    return frames;
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::runtime::Model;
    std::vector<Model> all;
    const auto add = [&](const std::string& name, Set set, float stride) {
        all.push_back(Model{name, std::move(set.walk), stride});
        all.push_back(Model{name + "-death", std::move(set.die), 0.f});
        all.push_back(Model{name + "-attack", std::move(set.attack), 0.f});
        for (std::size_t clip = 0; clip < 3; ++clip) all[all.size() - 3 + clip].sockets = std::move(set.sockets[clip]);
        all[all.size() - 3].distant = std::move(set.farWalk), all[all.size() - 2].distant = std::move(set.farDie), all.back().distant = std::move(set.farAttack);
    };
    add("runner", undead::animate(runner(), barePaint, .98f, run, zombie::die, claw), 2.4f);
    add("tank", undead::animate(tank(), zombie::paint, 1.22f, stomp, zombie::die, smash), 1.6f);
    add("digger", undead::animate(digger(), undead::palePaint, 1.06f, enemy_motion::diggerWalk, zombie::die, enemy_motion::diggerStrike), 1.1f);
    add("torchbearer", undead::animate(torchbearer(), charredPaint, 1.02f, enemy_motion::torchWalk, zombie::die, enemy_motion::torchStrike), 1.2f);
    const auto beast = lighten(hound().build(.0125f), .0016f, true), farBeast = lighten(hound().build(.035f), .010f, true);
    all.push_back(Model{"hound", houndFrames(beast, 12, gallop, 12.f, 1.12f), 2.2f});
    all.back().distant = houndFrames(farBeast, 12, gallop, 12.f, 1.12f);
    all.push_back(Model{"hound-death", houndFrames(beast, 10, tumble, 9.f, 1.12f), 0.f});
    all.back().distant = houndFrames(farBeast, 10, tumble, 9.f, 1.12f);
    all.push_back(Model{"hound-attack", houndFrames(beast, 12, bite, 11.f, 1.12f), 0.f});
    all.back().distant = houndFrames(farBeast, 12, bite, 11.f, 1.12f);
    const auto man = [](const Body& body, undead::Paint paint) { return lighten(body.flesh.build(.022f, paint), .0055f, true); };
    const std::array<sc::Model, 2> crew{man({zombie::sculpt(), {}}, zombie::paint), man(runner(), barePaint)};
    all.push_back(Model{"ram", ramFrames(crew, 0, 12), 1.1f});
    all.push_back(Model{"ram-death", ramFrames(crew, 2, 10), 0.f});
    all.push_back(Model{"ram-attack", ramFrames(crew, 1, 12), 0.f});
    return all;
}

} // namespace towerdefense::nachtvolk
