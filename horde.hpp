// M4: Werfer und König (Boss der letzten Nacht). Körper, Skelett und Gang wie der Zombie (zombie.hpp),
// dazu eigene Teile und Bewegungen. Vorlage: docs/images/vision/konzept-plauen-bossfinale.png.
#pragma once

#include "zombie.hpp"
#include "enemy_motion.hpp"

namespace towerdefense::horde_models {

using zombie::Vec3;
namespace sc = fuhgl::render::sculpt;
using Frames = std::vector<fuhgl::render::MeshData>;
using Poses = std::vector<sc::JointPose> (*)(float);

constexpr float kingScale = 1.8f;

inline bool same(const Vec3& a, const Vec3& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

// ---- Werfer: Kapuze, Steinsack auf dem Rücken, Stein in der rechten Hand ----

const Vec3 hood{.20f, .24f, .30f}, sack{.50f, .40f, .24f}, rock{.45f, .43f, .40f};

inline sc::Sculpt thrower(bool armed) {
    using namespace zombie;
    auto z = zombie::sculpt();
    z.add(sc::ball({0, 1.80f, .02f}, {.145f, .12f, .15f}), hood, Head, .02f);
    z.add(sc::capsule({0, 1.80f, -.06f}, {0, 1.52f, -.10f}, .13f, .10f), hood, Head, .03f);
    z.add(sc::capsule({-.2f, 1.47f, .02f}, {.2f, 1.47f, .02f}, .10f, .10f), hood, Spine, .04f);
    z.add(sc::ball({0, 1.24f, -.27f}, {.22f, .25f, .17f}), sack, Spine, .02f);
    z.add(sc::capsule({-.17f, 1.47f, .10f}, {.13f, 1.06f, .15f}, .028f, .028f), leather, Spine);
    for (int i = 0; i < 4; ++i)
        z.add(sc::ball({-.12f + .08f * float(i), 1.47f + .02f * float(i % 2), -.27f - .03f * float(i % 3)}, {.075f, .065f, .07f}), rock, Spine);
    if (armed) z.add(sc::ball({-.36f, .66f, .05f}, {.10f, .095f, .10f}), rock, ForeR);
    return z;
}

inline Vec3 throwerPaint(const Vec3& p, const Vec3& colour) {
    if (same(colour, zombie::shirt)) return {.30f, .30f, .20f};
    if (same(colour, zombie::trousers)) return {.22f, .15f, .10f};
    return zombie::paint(p, colour);
}

/// Ein Wurf: Bei 0 fliegt der Stein los, dann bücken, greifen und ausholen.
inline std::vector<sc::JointPose> throwStone(float ph) {
    using namespace zombie;
    using fuhgl::math::fromAxisAngle;
    const auto turn = [](float x, float y = 0.f, float z = 0.f) {
        return fromAxisAngle(z, {0, 0, 1}) * fromAxisAngle(y, {0, 1, 0}) * fromAxisAngle(x, {1, 0, 0});
    };
    const auto ease = [](float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3.f - 2.f * t); };
    const float after = 1.f - ease(ph / .3f) + ease((ph - .92f) / .08f);                       // Schwung nach dem Loslassen
    const float bend = ease((ph - .2f) / .2f) * (1.f - ease((ph - .5f) / .2f));
    const float wind = ease((ph - .6f) / .25f) * (1.f - ease((ph - .92f) / .08f)); // Arm hinter dem Kopf
    auto p = zombie::walk(0.f);
    p[Hips].offset = {0, -.02f - .16f * bend, 0};
    p[Spine].rotation = turn(.12f + .45f * after + .75f * bend - .35f * wind, .35f * after - .5f * wind);
    p[Head].rotation = turn(-.2f - .25f * after - .4f * bend + .2f * wind);
    p[ArmR].rotation = turn(-.5f - 1.1f * after - .3f * bend - 2.4f * wind, 0, .1f);
    p[ForeR].rotation = turn(-.3f - .2f * bend - 1.0f * wind);
    p[ArmL].rotation = turn(-.5f + .4f * after - .4f * bend - 1.1f * wind, 0, -.15f);
    p[ForeL].rotation = turn(-.4f);
    p[LegL].rotation = turn(-.35f - .3f * bend);
    p[LegR].rotation = turn(.3f - .5f * bend);
    p[ShinL].rotation = turn(.25f + .6f * bend);
    p[ShinR].rotation = turn(.2f + .8f * bend);
    return p;
}

// ---- König: Krone, Stachelschultern, zerrissener Umhang, Amulett ----

const Vec3 crown{.72f, .74f, .78f}, cape{.27f, .06f, .12f}, capeInner{.13f, .09f, .13f}, plate{.36f, .10f, .13f}, gem{.95f, .06f, .04f}, gold{.80f, .60f, .18f};

inline sc::Sculpt king() {
    using namespace zombie;
    auto z = zombie::sculpt();
    // Massiger als der Zombie
    z.add(sc::ball({0, 1.33f, -.02f}, {.27f, .20f, .15f}), skin, Spine, .05f);
    for (const float s : {1.f, -1.f}) {
        z.add(sc::capsule({s * .26f, 1.40f, 0}, {s * .33f, 1.17f, 0}, .115f, .085f), skin, s > 0 ? ArmL : ArmR, .03f);
        z.add(sc::capsule({s * .33f, 1.12f, 0}, {s * .355f, .86f, 0}, .078f, .055f), skin, s > 0 ? ForeL : ForeR, .02f);
        z.add(sc::capsule({s * .11f, .88f, 0}, {s * .13f, .52f, 0}, .125f, .09f), skin, s > 0 ? LegL : LegR, .02f);
        // Schulterplatte mit Stacheln
        z.add(sc::ball({s * .29f, 1.49f, 0}, {.17f, .10f, .16f}), plate, Spine, .01f);
        for (int i = 0; i < 4; ++i) {
            const float a = -.9f + .6f * float(i);
            const Vec3 foot{s * (.25f + .035f * float(i)), 1.54f - .012f * float(i * i), .10f * std::sin(a * 1.6f)};
            z.add(sc::capsule(foot, {foot.x + s * (.05f + .06f * float(i)), foot.y + .24f - .03f * float(i), foot.z * 1.6f}, .028f, .004f), crown, Spine);
        }
    }
    // Krone
    for (int i = 0; i < 10; ++i) {
        const float a = .6283f * float(i), x = .128f * std::cos(a), y = .135f * std::sin(a);
        z.add(sc::capsule({x, 1.83f, .045f + y}, {.128f * std::cos(a + .6283f), 1.83f, .045f + .135f * std::sin(a + .6283f)}, .024f, .024f), crown, Head);
        z.add(sc::capsule({x, 1.84f, .045f + y}, {x * 1.25f, i % 2 ? 1.99f : 2.06f, .045f + y * 1.25f}, .017f, .004f), crown, Head);
    }
    // Rippen quer über die Brust, Amulett, Gürtel, Schurz
    for (int i = 0; i < 4; ++i)
        for (const float s : {1.f, -1.f})
            z.add(sc::capsule({s * .02f, 1.40f - .06f * float(i), .165f}, {s * .20f, 1.36f - .06f * float(i), .10f}, .018f, .012f), bone, Spine);
    z.add(sc::ball({0, 1.455f, .16f}, {.05f, .05f, .03f}), gold, Spine);
    z.add(sc::ball({0, 1.455f, .185f}, .026f), gem, Spine);
    z.add(sc::box({0, .985f, 0}, {.36f, .07f, .29f}, .03f), gold, Hips);
    z.add(sc::box({0, .76f, .135f}, {.20f, .42f, .025f}, .01f), plate, Hips);
    // Umhang: Bahnen, die unten verschieden lang ausfransen
    for (int i = 0; i < 7; ++i) {
        const float x = -.30f + .10f * float(i), out = .10f * std::sin(1.9f * float(i) + .6f), low = .38f + .13f * std::sin(2.7f * float(i) + 1.f);
        z.add(sc::capsule({x * .85f, 1.50f, -.13f}, {x * 1.15f, .95f, -.26f}, .062f, .066f), i % 2 ? cape : capeInner, Spine, .02f);
        z.add(sc::capsule({x * 1.15f, .95f, -.26f}, {x * 1.45f + .3f * out, low, -.40f + out}, .066f, .018f), i % 2 ? cape : capeInner, Hips, .02f);
    }
    return z;
}

inline Vec3 kingPaint(const Vec3& p, const Vec3& colour) {
    if (same(colour, zombie::eye)) return gem;
    if (same(colour, zombie::shirt)) return {.34f, .40f, .36f};
    if (same(colour, zombie::trousers)) return {.26f, .10f, .14f};
    if (same(colour, zombie::skin)) return same(zombie::paint(p, colour), zombie::blotch) ? Vec3{.44f, .50f, .46f} : Vec3{.52f, .60f, .55f};
    return colour;
}

// ---- Bilder ----

inline Frames frames(const sc::Sculpt& body, Vec3 (*paint)(const Vec3&, const Vec3&), Poses at, int count, float last, float scale = 1.f, bool far = false) {
    auto out = zombie::posed(far ? lighten(body.build(zombie::farVoxel, paint), zombie::farTolerance, true) : lighten(body.build(zombie::voxel, paint), zombie::tolerance, true), count, at, last);
    for (auto& mesh : out)
        for (std::size_t v = 0; v < mesh.vertexCount(); ++v)
            for (int k = 0; k < 3; ++k) mesh.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex + std::size_t(k)] *= scale;
    return out;
}

inline Frames throwerWalk(int n = 14, bool far = false) { return frames(thrower(true), throwerPaint, enemy_motion::throwerWalk, n, float(n), 1.f, far); }
inline Frames throwerDie(int n = 10, bool far = false) { return frames(thrower(false), throwerPaint, zombie::die, n, float(n - 1), 1.f, far); }
inline Frames throwerThrow(int n = 16, bool far = false) {
    auto all = frames(thrower(true), throwerPaint, throwStone, n, float(n), 1.f, far);
    const auto empty = frames(thrower(false), throwerPaint, throwStone, n, float(n), 1.f, far);
    for (int k = 0; k < n * 2 / 5; ++k) all[std::size_t(k)] = empty[std::size_t(k)]; // geworfen, noch kein neuer Stein
    return all;
}
inline Frames kingWalk(int n = 16) { return frames(king(), kingPaint, enemy_motion::kingWalk, n, float(n), kingScale); }
inline Frames kingDie(int n = 12) { return frames(king(), kingPaint, zombie::die, n, float(n - 1), kingScale); }
inline Frames kingAttack(int n = 12) { return frames(king(), kingPaint, enemy_motion::kingStrike, n, float(n - 1), kingScale); }

} // namespace towerdefense::horde_models
