// Zombie nach docs/images/vision/modell-zombie-csg-lauf.gif: dieselben Formen, dasselbe Skelett
// und derselbe Schlurfgang wie tools/make_zombie_csg.py, gebaut mit fuhgl::render::sculpt.
#pragma once

#include "lighten.hpp"

#include <fuhgl/render/sculpt.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace towerdefense::zombie {

using fuhgl::math::Quat;
using fuhgl::math::Vec3;
namespace sc = fuhgl::render::sculpt;

enum Joint { Hips, Spine, Head, ArmL, ForeL, ArmR, ForeR, LegL, ShinL, LegR, ShinR };

inline std::vector<sc::Bone> bones() {
    return {{-1, {0, .92f, 0}},     {Hips, {0, 1.08f, 0}},     {Spine, {0, 1.52f, .06f}},
            {Spine, {.27f, 1.42f, 0}}, {ArmL, {.33f, 1.13f, 0}},  {Spine, {-.27f, 1.42f, 0}},
            {ArmR, {-.33f, 1.13f, 0}}, {Hips, {.12f, .90f, 0}},   {LegL, {.13f, .49f, 0}},
            {Hips, {-.12f, .90f, 0}},  {LegR, {-.13f, .49f, 0}}};
}

const Vec3 skin{.43f, .55f, .32f}, rot{.26f, .33f, .18f}, shirt{.36f, .21f, .12f}, trousers{.13f, .16f, .23f},
    leather{.10f, .07f, .05f}, metal{.55f, .47f, .25f}, hair{.08f, .06f, .04f}, flesh{.36f, .04f, .04f},
    bone{.80f, .73f, .55f}, tooth{.78f, .70f, .45f}, eye{1.f, .62f, .08f}, pupil{.20f, .03f, 0.f};

inline sc::Sculpt sculpt() {
    sc::Sculpt z;
    const auto add = [&](const Vec3& c, int j, const sc::Shape& s, float k = 0.f) { z.add(s, c, j, k); };
    const auto cut = [&](const Vec3& c, const sc::Shape& s) { z.cut(s, c); };
    const auto ball = [](float x, float y, float zz, float r) { return sc::ball({x, y, zz}, r); };
    const auto oval = [](const Vec3& c, const Vec3& r) { return sc::ball(c, r); };
    const auto cone = [](const Vec3& a, const Vec3& b, float ra, float rb = -1.f) {
        return sc::capsule(a, b, ra, rb < 0.f ? ra : rb);
    };
    const auto box = [](const Vec3& c, const Vec3& size, float r = .004f) { return sc::box(c, size, r); };

    // Rumpf
    add(trousers, Hips, oval({0, .93f, 0}, {.165f, .11f, .12f}));
    add(shirt, Spine, cone({0, 1.02f, 0}, {0, 1.20f, .01f}, .125f, .14f), .05f);
    add(shirt, Spine, oval({0, 1.30f, .015f}, {.21f, .19f, .135f}), .06f);
    add(shirt, Spine, cone({-.19f, 1.42f, 0}, {.19f, 1.42f, 0}, .085f), .05f);
    for (const float x : {-.085f, .085f}) add(shirt, Spine, oval({x, 1.33f, .085f}, {.095f, .075f, .06f}), .03f);
    for (const auto& f : {Vec3{-.10f, 1.20f, .16f}, Vec3{.02f, 1.13f, .16f}, Vec3{-.05f, 1.26f, .16f}})
        cut(shirt, cone(f, {f.x + .09f, f.y + .035f, f.z}, .016f));
    cut(shirt, cone({0, 1.45f, .14f}, {0, 1.33f, .15f}, .028f, .004f));
    // Offene Flanke mit Rippen
    cut(flesh, oval({.10f, 1.22f, .13f}, {.095f, .125f, .095f}));
    for (int k = 0; k < 4; ++k) {
        const float y = 1.14f + k * .052f;
        add(bone, Spine, cone({.015f, y - .012f, .055f}, {.09f, y + .006f, .105f}, .013f));
        add(bone, Spine, cone({.09f, y + .006f, .105f}, {.175f, y - .01f, .05f}, .013f, .009f), .008f);
    }
    add(bone, Spine, cone({.02f, 1.10f, .05f}, {.02f, 1.34f, .06f}, .016f), .008f);
    for (const auto& p : {Vec3{.02f, 1.10f, .125f}, Vec3{.19f, 1.19f, .125f}, Vec3{.14f, 1.34f, .125f}, Vec3{.04f, 1.33f, .125f}})
        cut(flesh, ball(p.x, p.y, p.z, .032f));
    // Flicken, Knöpfe, Gürtel, Saum
    add(leather, Spine, box({-.085f, 1.17f, .112f}, {.07f, .06f, .016f}));
    for (const float y : {1.30f, 1.23f, 1.16f, 1.09f}) add(bone, Spine, ball(-.018f, y, y > 1.2f ? .145f : .128f, .013f));
    add(leather, Hips, cone({-.10f, 1.0f, 0}, {.10f, 1.0f, 0}, .065f), .01f);
    add(leather, Hips, box({0, .995f, 0}, {.30f, .055f, .23f}, .025f));
    add(metal, Hips, box({0, .995f, .118f}, {.075f, .06f, .022f}));
    cut(leather, box({0, .995f, .135f}, {.04f, .03f, .03f}));
    int i = 0;
    for (const float x : {-.14f, -.085f, -.02f, .06f, .125f}) {
        cut(shirt, cone({x, 1.035f + .012f * (i % 3), .15f}, {x + .012f, 1.10f + .022f * (i % 2), .14f}, .022f, .003f));
        ++i;
    }
    // Hals
    add(skin, Spine, cone({0, 1.45f, .02f}, {0, 1.59f, .06f}, .062f, .055f), .02f);
    for (const float x : {-.035f, .035f}) add(skin, Spine, cone({x * .4f, 1.47f, .075f}, {x * 1.6f, 1.60f, .075f}, .013f), .012f);
    cut(flesh, oval({-.062f, 1.535f, .05f}, {.03f, .035f, .04f}));
    // Kopf
    add(skin, Head, oval({0, 1.73f, .055f}, {.115f, .135f, .125f}), .01f);
    add(skin, Head, cone({0, 1.66f, .08f}, {0, 1.615f, .125f}, .085f, .055f), .03f);
    add(skin, Head, cone({-.07f, 1.752f, .155f}, {.07f, 1.752f, .155f}, .030f), .02f);
    for (const float x : {-.072f, .072f}) add(skin, Head, oval({x, 1.69f, .135f}, {.034f, .028f, .032f}), .018f);
    for (const float x : {-.117f, .117f}) add(skin, Head, oval({x, 1.715f, .05f}, {.018f, .038f, .028f}), .006f);
    cut(rot, ball(.128f, 1.735f, .05f, .022f));
    for (const float x : {-.047f, .047f}) {
        cut(rot, oval({x, 1.722f, .175f}, {.037f, .029f, .042f}));
        add(eye, Head, ball(x, 1.718f, .146f, .022f));
        add(pupil, Head, ball(x * .96f, 1.718f, .168f, .008f));
    }
    add(skin, Head, cone({0, 1.725f, .172f}, {0, 1.685f, .198f}, .014f, .022f), .012f);
    cut(flesh, oval({.012f, 1.678f, .20f}, {.014f, .012f, .02f}));
    cut(flesh, box({0, 1.632f, .17f}, {.105f, .05f, .11f}, .02f));
    const float teeth[] = {-.039f, -.020f, .001f, .022f, .040f};
    for (int t = 0; t < 5; ++t) {
        const float x = teeth[t];
        if (t != 3) add(tooth, Head, cone({x, 1.662f, .165f}, {x, 1.636f, .170f}, .0095f, .0045f));
        if (t != 1) add(tooth, Head, cone({x + .006f, 1.600f, .160f}, {x + .006f, 1.624f, .166f}, .009f, .0045f));
    }
    cut(bone, oval({-.085f, 1.805f, .11f}, {.04f, .032f, .045f}));
    const float tufts[][6] = {{0, 1.855f, .06f, .02f, .035f, .05f},   {.05f, 1.845f, .04f, .05f, .02f, .03f},
                              {.09f, 1.81f, .02f, .05f, -.03f, 0},    {-.02f, 1.86f, 0, -.03f, .03f, -.04f},
                              {.02f, 1.84f, -.05f, .02f, 0, -.07f},   {-.07f, 1.80f, -.04f, -.05f, -.04f, -.03f},
                              {.07f, 1.77f, -.05f, .03f, -.08f, -.02f}, {-.01f, 1.78f, -.075f, 0, -.09f, -.02f},
                              {.035f, 1.85f, .085f, .01f, -.005f, .05f}};
    for (const auto& t : tufts)
        add(hair, Head, cone({t[0], t[1], t[2]}, {t[0] + t[3], t[1] + t[4], t[2] + t[5]}, .028f, .006f), .012f);
    // Arme und Hände
    for (const float s : {1.f, -1.f}) {
        const int a = s > 0 ? ArmL : ArmR, f = s > 0 ? ForeL : ForeR;
        add(shirt, a, cone({s * .21f, 1.43f, 0}, {s * .315f, 1.23f, 0}, .082f, .062f), .035f);
        for (const auto& d : {Vec3{0, 0, .055f}, Vec3{.05f, 0, 0}, Vec3{0, 0, -.055f}})
            cut(shirt, cone({s * (.315f + d.x), 1.205f, d.z}, {s * (.30f + d.x * .6f), 1.285f, d.z * .8f}, .022f, .002f));
        add(skin, a, cone({s * .30f, 1.27f, 0}, {s * .33f, 1.13f, 0}, .048f, .042f), .008f);
        add(skin, f, cone({s * .33f, 1.13f, 0}, {s * .342f, 1.02f, 0}, .052f, .046f), .02f);
        add(skin, f, cone({s * .342f, 1.02f, 0}, {s * .357f, .83f, 0}, .046f, .027f), .015f);
        add(skin, f, oval({s * .36f, .79f, .006f}, {.030f, .048f, .046f}), .012f);
        const float finger[] = {-.033f, -.011f, .011f, .033f};
        for (int n = 0; n < 4; ++n) {
            const float dz = finger[n], drop = (n == 1 || n == 2) ? .012f : 0.f;
            const Vec3 m{s * .366f, .718f - drop, dz * 1.15f + .012f};
            add(skin, f, cone({s * .362f, .775f, dz + .006f}, m, .0115f, .010f), .006f);
            add(skin, f, cone(m, {s * .350f, .675f - drop, dz * 1.2f + .038f}, .010f, .007f));
            add(leather, f, ball(s * .349f, .668f - drop, dz * 1.2f + .042f, .0075f));
        }
        add(skin, f, cone({s * .345f, .80f, .035f}, {s * .33f, .735f, .07f}, .016f, .010f), .008f);
    }
    cut(flesh, box({-.35f, .955f, .04f}, {.10f, .135f, .065f}, .03f));
    for (const float dx : {-.012f, .014f}) add(bone, ForeR, cone({-.342f + dx, 1.035f, .012f}, {-.352f + dx, .875f, .012f}, .0095f));
    for (const float y : {1.02f, .89f}) cut(flesh, ball(-.375f, y, .04f, .018f));
    // Beine
    for (const float s : {1.f, -1.f}) {
        const int t = s > 0 ? LegL : LegR, u = s > 0 ? ShinL : ShinR;
        add(trousers, t, cone({s * .095f, .92f, 0}, {s * .128f, .50f, 0}, .098f, .068f), .025f);
        add(trousers, u, cone({s * .128f, .50f, 0}, {s * .14f, s > 0 ? .14f : .27f, 0}, .070f, .056f), .012f);
        for (const float y : {.56f, .47f}) cut(trousers, cone({s * .07f, y, .085f}, {s * .19f, y + .018f, .082f}, .012f));
    }
    add(skin, ShinR, cone({-.136f, .30f, 0}, {-.14f, .08f, 0}, .046f, .036f), .006f);
    int c = 0;
    for (const auto& d : {Vec3{-.04f, 0, .045f}, Vec3{0, 0, .058f}, Vec3{.042f, 0, .045f}, Vec3{.05f, 0, -.02f}}) {
        cut(trousers, cone({-.138f + d.x, .255f, d.z}, {-.138f + d.x * .8f, .325f + .02f * (c % 2), d.z * .8f}, .022f, .002f));
        ++c;
    }
    cut(flesh, oval({.135f, .52f, .082f}, {.046f, .058f, .04f}));
    add(bone, ShinL, oval({.133f, .515f, .047f}, {.026f, .030f, .022f}), .006f);
    add(leather, ShinL, cone({.14f, .21f, 0}, {.14f, .07f, .005f}, .068f, .066f), .01f);
    add(leather, ShinL, cone({.14f, .065f, .02f}, {.14f, .055f, .15f}, .062f, .055f), .025f);
    add(rot, ShinL, box({.14f, .018f, .065f}, {.14f, .036f, .27f}, .012f));
    add(metal, ShinL, box({.14f, .15f, .068f}, {.06f, .025f, .018f}));
    add(skin, ShinR, cone({-.14f, .06f, 0}, {-.14f, .035f, .12f}, .046f, .035f), .025f);
    int toe = 0;
    for (const float x : {-.175f, -.152f, -.130f, -.108f}) {
        add(skin, ShinR, cone({x, .026f, .12f}, {x - .004f, .022f, .175f + toe * .006f}, .0135f, .011f), .004f);
        ++toe;
    }
    return z;
}

// Fäulnisflecken auf der Haut.
inline Vec3 paint(const Vec3& p, const Vec3& colour) {
    if (colour.x != skin.x || colour.y != skin.y) return colour;
    const float x = p.x * .8f, y = p.y * .8f, z = p.z * .8f;
    const float n = std::sin(43 * x + 17 * y) * std::sin(39 * y - 23 * z) * std::sin(47 * z + 29 * x);
    return n > .22f ? rot : colour;
}

// Schlurfgang, ph in 0..1 (wie pose() in tools/make_zombie_model.py).
inline std::vector<sc::JointPose> walk(float ph) {
    const float w = 6.2831853f * ph, s = std::sin(w), c = std::cos(w);
    const auto turn = [](float x, float y = 0.f, float z = 0.f) {
        using fuhgl::math::fromAxisAngle;
        return fromAxisAngle(z, {0, 0, 1}) * fromAxisAngle(y, {0, 1, 0}) * fromAxisAngle(x, {1, 0, 0});
    };
    std::vector<sc::JointPose> p(11);
    p[Hips].rotation = turn(0, .07f * s, .05f * s);
    p[Hips].offset = {.02f * s, .025f * std::cos(2 * w) - .02f, 0};
    p[Spine].rotation = turn(.26f + .04f * std::sin(2 * w), -.10f * s, -.04f * s);
    p[Head].rotation = turn(-.16f + .05f * std::sin(2 * w + 1), 0, .16f + .06f * s);
    p[ArmL].rotation = turn(-1.45f + .13f * s, 0, -.05f);
    p[ArmR].rotation = turn(-1.05f - .16f * s, 0, .08f);
    p[ForeL].rotation = turn(-.18f + .08f * c);
    p[ForeR].rotation = turn(-.55f - .10f * c);
    p[LegL].rotation = turn(-.48f * s);
    p[LegR].rotation = turn(.34f * s);
    p[ShinL].rotation = turn(.08f + .75f * std::max(0.f, c));
    p[ShinR].rotation = turn(.06f + .38f * std::max(0.f, -c));
    return p;
}

// Sterben, ph in 0..1: einknicken, nach hinten kippen, liegen bleiben.
inline std::vector<sc::JointPose> die(float ph) {
    using fuhgl::math::fromAxisAngle;
    auto p = walk(0.f);
    const auto turn = [](float x, float z = 0.f) { return fromAxisAngle(z, {0, 0, 1}) * fromAxisAngle(x, {1, 0, 0}); };
    const float fall = ph * ph, knees = std::sin(ph * 3.1415927f);
    p[Hips].rotation = turn(-1.5707963f * fall);
    p[Hips].offset = {0, -.78f * fall - .1f * knees, -.55f * fall};
    p[Spine].rotation = turn(.26f - .3f * ph);
    p[Head].rotation = turn(-.16f - .25f * knees, .16f + .4f * ph);
    p[ArmL].rotation = turn(-1.45f - 1.2f * knees + 1.3f * fall, -.05f + .7f * fall);
    p[ArmR].rotation = turn(-1.05f - 1.0f * knees + .9f * fall, .08f - .8f * fall);
    p[LegL].rotation = turn(-.5f * knees, .12f * fall);
    p[LegR].rotation = turn(-.3f * knees, -.14f * fall);
    p[ShinL].rotation = turn(.9f * knees);
    p[ShinR].rotation = turn(.7f * knees);
    return p;
}

// Angriff, ph in 0..1: ausholen, mit beiden Armen zuschlagen.
inline std::vector<sc::JointPose> attack(float ph) {
    using fuhgl::math::fromAxisAngle;
    auto p = walk(0.f);
    const auto turn = [](float x, float z = 0.f) { return fromAxisAngle(z, {0, 0, 1}) * fromAxisAngle(x, {1, 0, 0}); };
    const float up = ph < .6f ? std::sin(ph / .6f * 1.5707963f) : std::max(0.f, 1.f - (ph - .6f) / .2f);
    const float hit = ph < .6f ? 0.f : std::min(1.f, (ph - .6f) / .2f);
    p[Spine].rotation = turn(.26f - .45f * up + .4f * hit);
    p[Head].rotation = turn(-.16f - .3f * up + .35f * hit, .16f);
    p[ArmL].rotation = turn(-1.45f - 1.45f * up + .8f * hit, -.12f);
    p[ArmR].rotation = turn(-1.15f - 1.65f * up + .55f * hit, .14f);
    p[LegL].rotation = turn(-.35f * hit);
    p[ShinL].rotation = turn(.3f * hit);
    p[LegR].rotation = turn(.2f * hit);
    return p;
}

// Netze in gegebenen Posen, Blick nach -Z (Blickrichtung der Engine).
inline std::vector<fuhgl::render::MeshData> posed(const sc::Model& model, int count,
                                                  std::vector<sc::JointPose> (*at)(float), float last) {
    const auto skeleton = bones();
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        auto mesh = sc::pose(model, skeleton, at(float(k) / last));
        for (std::size_t v = 0; v < mesh.vertexCount(); ++v) {
            float* f = &mesh.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex];
            f[0] = -f[0]; f[2] = -f[2]; f[3] = -f[3]; f[5] = -f[5];
        }
        frames.push_back(std::move(mesh));
    }
    return frames;
}

inline std::vector<fuhgl::render::MeshData> dieFrames(int count, float voxel) {
    return posed(lighten(sculpt().build(voxel, paint), .001f), count, die, float(count - 1));
}

inline std::vector<fuhgl::render::MeshData> walkFrames(int count, float voxel) {
    return posed(lighten(sculpt().build(voxel, paint), .001f), count, walk, float(count));
}

inline std::vector<fuhgl::render::MeshData> attackFrames(int count, float voxel) {
    return posed(lighten(sculpt().build(voxel, paint), .001f), count, attack, float(count - 1));
}

} // namespace towerdefense::zombie
