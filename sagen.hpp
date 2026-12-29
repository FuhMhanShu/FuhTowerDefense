// Gestalten und Kulissen aus Sagen des Vogtlands: der Wilde Jäger bei Schöneck, der Riese vom Schneckenstein, der verfluchte Fürst
// vom Hohen Stein bei Erlbach. Quellen und was daran erfunden ist: docs/concepts/sagen.md.
#pragma once

#include "nachtvolk.hpp"
#include "props.hpp"

#include <array>
#include <cmath>
#include <vector>

namespace towerdefense::sagen {

using undead::Body;
using undead::Frames;
using undead::Gear;
using undead::same;
using nachtvolk::Pose;
using nachtvolk::turn;
using fuhgl::math::Vec3;
using fuhglgraphics::procedural::MeshBuilder;
namespace sc = fuhgl::render::sculpt;

const Vec3 night{.11f, .11f, .15f}, shade{.17f, .17f, .23f}, moon{.45f, .95f, 1.f}, antler{.80f, .73f, .55f}, hide{.27f, .22f, .18f}, hunt{.13f, .22f, .16f},
    boulder{.52f, .50f, .46f}, slate{.40f, .39f, .37f}, green{.27f, .33f, .16f}, amber{1.f, .62f, .08f}, timber{.42f, .26f, .13f}, cream{.93f, .87f, .70f}, fur{.44f, .36f, .24f};

// ---- Der Wilde Jäger: Geisterpferd mit glühenden Augen, darauf ein Reiter mit Geweih, Horn und Spieß ----
namespace hunt_ride { // eigene Gelenknamen, sie heißen zum Teil wie die des Zombies
enum { Trunk, Neck, Skull, Jaw, FrontL, PawL, FrontR, PawR, HindL, HockL, HindR, HockR, Tail, Rider, Head, ArmL, ForeL, ArmR, ForeR, Bones };
inline std::vector<sc::Bone> horseBones() {
    return {{-1, {0, 1.28f, 0}}, {Trunk, {0, 1.46f, .56f}}, {Neck, {0, 2.02f, .92f}}, {Skull, {0, 1.94f, 1.0f}},
            {Trunk, {.18f, 1.14f, .50f}}, {FrontL, {.19f, .62f, .48f}}, {Trunk, {-.18f, 1.14f, .50f}}, {FrontR, {-.19f, .62f, .48f}},
            {Trunk, {.18f, 1.20f, -.62f}}, {HindL, {.19f, .66f, -.74f}}, {Trunk, {-.18f, 1.20f, -.62f}}, {HindR, {-.19f, .66f, -.74f}}, {Trunk, {0, 1.42f, -.86f}},
            {Trunk, {0, 1.62f, -.06f}}, {Rider, {0, 2.30f, -.04f}}, {Rider, {.25f, 2.16f, -.06f}}, {ArmL, {.36f, 1.86f, .02f}}, {Rider, {-.25f, 2.16f, -.06f}}, {ArmR, {-.36f, 1.86f, .02f}}};
}
inline sc::Sculpt hunter() {
    using zombie::bone;
    sc::Sculpt z;
    const auto add = [&](const Vec3& colour, int joint, const sc::Shape& shape, float k = 0.f) { z.add(shape, colour, joint, k); };
    // Pferd
    add(night, Trunk, sc::ball({0, 1.30f, .34f}, {.29f, .36f, .40f}));
    add(night, Trunk, sc::capsule({0, 1.32f, .28f}, {0, 1.36f, -.50f}, .29f, .26f), .08f);
    add(night, Trunk, sc::ball({0, 1.36f, -.62f}, {.28f, .31f, .32f}), .08f);
    for (int i = 0; i < 5; ++i) // Rippen scheinen durch
        for (const float s : {1.f, -1.f}) add(bone, Trunk, sc::capsule({s * .235f, 1.46f, .24f - .13f * float(i)}, {s * .270f, 1.16f, .22f - .13f * float(i)}, .030f, .022f), .012f);
    add(night, Neck, sc::capsule({0, 1.46f, .52f}, {0, 1.96f, .88f}, .21f, .135f), .08f);
    add(night, Skull, sc::ball({0, 2.00f, .96f}, {.125f, .145f, .16f}), .03f);
    add(shade, Skull, sc::capsule({0, 1.96f, 1.04f}, {0, 1.78f, 1.36f}, .105f, .080f), .03f);
    add(shade, Jaw, sc::capsule({0, 1.86f, 1.02f}, {0, 1.70f, 1.28f}, .060f, .045f), .02f);
    for (int i = 0; i < 9; ++i) { // Mähne aus kaltem Feuer
        const float t = float(i) / 8.f, lean = .05f * std::sin(2.6f * float(i));
        const Vec3 at{0, 1.56f + .56f * t, .40f + .46f * t};
        add(moon, i < 7 ? Neck : Skull, sc::capsule(at, {lean, at.y + .13f, at.z - .26f}, .050f, .018f), .015f);
    }
    for (int i = 0; i < 4; ++i) add(moon, Tail, sc::capsule({.03f * float(i % 2), 1.44f, -.88f}, {.10f * float(i - 1) - .05f, .74f + .10f * float(i % 3), -1.24f - .07f * float(i)}, .065f, .022f), .02f);
    for (const float s : {1.f, -1.f}) {
        add(night, Skull, sc::capsule({s * .070f, 2.10f, .92f}, {s * .095f, 2.27f, .90f}, .045f, .018f), .01f);
        add(moon, Skull, sc::ball({s * .105f, 2.02f, 1.035f}, .042f));
        const int up = s > 0 ? FrontL : FrontR, low = s > 0 ? PawL : PawR, thigh = s > 0 ? HindL : HindR, hock = s > 0 ? HockL : HockR;
        add(night, up, sc::capsule({s * .17f, 1.20f, .48f}, {s * .19f, .64f, .48f}, .135f, .075f), .05f);
        add(shade, low, sc::capsule({s * .19f, .64f, .48f}, {s * .19f, .14f, .50f}, .068f, .050f), .02f);
        add(night, thigh, sc::capsule({s * .16f, 1.26f, -.62f}, {s * .19f, .68f, -.70f}, .185f, .085f), .06f);
        add(shade, hock, sc::capsule({s * .19f, .68f, -.73f}, {s * .19f, .14f, -.66f}, .072f, .052f), .02f);
        for (const auto& [joint, foot] : {std::pair{low, .52f}, std::pair{hock, -.64f}}) {
            add(zombie::leather, joint, sc::capsule({s * .19f, .11f, foot}, {s * .19f, .05f, foot + .02f}, .070f, .085f), .01f);
            add(moon, joint, sc::ball({s * .19f, .15f, foot - .07f}, {.055f, .060f, .055f}), .01f); // Glimmen an den Fesseln
        }
    }
    // Reiter
    add(hunt, Rider, sc::capsule({0, 1.66f, -.06f}, {0, 2.12f, -.06f}, .185f, .215f), .02f);
    add(hunt, Rider, sc::capsule({-.20f, 2.17f, -.06f}, {.20f, 2.17f, -.06f}, .115f, .115f), .04f);
    for (int i = 0; i < 6; ++i) { // Umhang weht nach hinten
        const float x = -.25f + .10f * float(i);
        add(i % 2 ? hunt * .8f : hunt, Rider, sc::capsule({x * .8f, 2.16f, -.18f}, {x * 1.7f, 1.48f + .07f * float(i % 3), -.92f - .06f * float(i % 2)}, .080f, .052f), .03f);
    }
    for (const float s : {1.f, -1.f}) {
        add(hunt, Rider, sc::capsule({s * .13f, 1.64f, -.02f}, {s * .33f, 1.32f, .20f}, .125f, .095f), .03f); // Schenkel am Sattel
        add(zombie::leather, Rider, sc::capsule({s * .33f, 1.30f, .20f}, {s * .34f, .88f, .08f}, .085f, .065f), .02f);
        add(zombie::leather, Rider, sc::capsule({s * .34f, .84f, .08f}, {s * .34f, .82f, .24f}, .060f, .050f), .01f);
        const int a = s > 0 ? ArmL : ArmR, f = s > 0 ? ForeL : ForeR;
        add(hunt, a, sc::capsule({s * .27f, 2.15f, -.06f}, {s * .36f, 1.88f, .01f}, .095f, .075f), .03f);
        add(zombie::leather, f, sc::capsule({s * .36f, 1.86f, .02f}, {s * .30f, 1.70f, .30f}, .072f, .055f), .02f);
        add(bone, f, sc::ball({s * .29f, 1.69f, .36f}, {.055f, .055f, .065f}), .01f);
        // Geweih
        const Vec3 root{s * .075f, 2.62f, -.05f}, fork{s * .26f, 2.88f, -.12f}, top{s * .30f, 3.26f, -.04f};
        add(antler, Head, sc::capsule(root, fork, .042f, .036f), .01f);
        add(antler, Head, sc::capsule(fork, top, .036f, .016f), .01f);
        add(antler, Head, sc::capsule(fork, {s * .47f, 3.04f, .04f}, .032f, .015f), .01f);
        add(antler, Head, sc::capsule({s * .28f, 3.05f, -.08f}, {s * .44f, 3.24f, .06f}, .029f, .014f), .01f);
        add(antler, Head, sc::capsule({s * .18f, 2.76f, -.09f}, {s * .21f, 2.90f, .10f}, .029f, .014f), .01f);
    }
    add(bone, Head, sc::ball({0, 2.47f, -.01f}, {.115f, .14f, .13f}), .01f); // Schädel unter der Kapuze
    add(bone, Head, sc::capsule({0, 2.42f, .06f}, {0, 2.33f, .11f}, .070f, .045f), .02f);
    add(hunt * .8f, Head, sc::ball({0, 2.53f, -.07f}, {.17f, .165f, .155f}), .02f);
    add(hunt * .8f, Head, sc::capsule({0, 2.48f, -.12f}, {0, 2.24f, -.13f}, .145f, .165f), .03f);
    for (const float s : {1.f, -1.f}) add(moon, Head, sc::ball({s * .050f, 2.475f, .105f}, .034f));
    return z;
}
/// Spieß in der Rechten, Jagdhorn an der Seite.
inline std::vector<Gear> hunterGear() {
    Gear spear{ForeR, {}}, horn{Rider, {}};
    spear.part.cylinder({-.29f, 1.16f, .06f}, {-.29f, 2.70f, .92f}, .030f, .030f, 6, undead::wood, true);
    spear.part.cylinder({-.29f, 2.68f, .91f}, {-.29f, 3.05f, 1.115f}, .085f, .004f, 4, undead::steel, true);
    spear.part.cylinder({-.29f, 2.58f, .855f}, {-.29f, 2.66f, .90f}, .060f, .060f, 6, zombie::leather, true);
    Vec3 last{.30f, 1.72f, .10f};
    for (int i = 1; i < 6; ++i) { // gebogenes Horn
        const float a = .5f * float(i);
        const Vec3 at{.36f, 1.72f - .22f * std::sin(a), .10f - .26f * (1.f - std::cos(a))};
        horn.part.cylinder(last, at, .022f + .013f * float(i - 1), .022f + .013f * float(i), 7, cream, i == 5);
        last = at;
    }
    return {spear, horn};
}
inline Pose ride(float ph) {
    const float w = 6.2831853f * ph, s = std::sin(w), c = std::cos(w);
    Pose p(Bones);
    p[Trunk].rotation = turn(.09f * s);
    p[Trunk].offset = {0, .10f * std::max(0.f, c), 0};
    p[Neck].rotation = turn(.10f - .13f * s);
    p[Skull].rotation = turn(.10f + .06f * s);
    p[Jaw].rotation = turn(.12f);
    for (const auto& [leg, shin, lag] : {std::tuple{FrontL, PawL, 0.f}, std::tuple{FrontR, PawR, .7f}}) {
        p[std::size_t(leg)].rotation = turn(-.10f - .72f * std::sin(w + lag));
        p[std::size_t(shin)].rotation = turn(.12f + 1.1f * std::max(0.f, std::cos(w + lag)));
    }
    for (const auto& [leg, shin, lag] : {std::tuple{HindL, HockL, 2.8f}, std::tuple{HindR, HockR, 3.4f}}) {
        p[std::size_t(leg)].rotation = turn(-.68f * std::sin(w + lag));
        p[std::size_t(shin)].rotation = turn(.05f + .85f * std::max(0.f, std::cos(w + lag)));
    }
    p[Tail].rotation = turn(.45f + .15f * s, .12f * c);
    p[Rider].rotation = turn(.14f - .08f * s);
    p[Head].rotation = turn(-.10f + .05f * s, .12f * std::sin(w * .5f));
    p[ArmL].rotation = turn(-.20f + .06f * s);
    p[ArmR].rotation = turn(-.25f, 0, -.12f);
    return p;
}
/// Das Pferd steigt, der Spieß fährt herab.
inline Pose strike(float ph) {
    const float up = ph < .52f ? std::sin(ph / .52f * 1.5707963f) : std::max(0.f, 1.f - (ph - .52f) / .16f);
    const float hit = ph < .52f ? 0.f : std::min(1.f, (ph - .52f) / .16f) * (1.f - std::clamp((ph - .84f) / .16f, 0.f, 1.f));
    auto p = ride(0.f);
    p[Trunk].rotation = turn(-.52f * up + .08f * hit);
    p[Trunk].offset = {0, .22f * up, -.10f * up + .12f * hit};
    p[Neck].rotation = turn(-.10f * up + .25f * hit);
    p[FrontL].rotation = turn(-1.15f * up - .15f * hit);
    p[FrontR].rotation = turn(-.85f * up + .10f * hit);
    p[PawL].rotation = p[PawR].rotation = turn(1.35f * up);
    p[HindL].rotation = p[HindR].rotation = turn(.42f * up);
    p[HockL].rotation = p[HockR].rotation = turn(.10f * up);
    p[Rider].rotation = turn(.30f * up + .35f * hit, .25f * up - .20f * hit);
    p[ArmR].rotation = turn(-1.9f * up + .1f * hit, 0, -.30f);
    p[ForeR].rotation = turn(.55f * up + .95f * hit);
    return p;
}
/// Pferd und Reiter sinken in sich zusammen.
inline Pose sink(float ph) {
    const float fall = ph * ph * (3.f - 2.f * ph), kick = std::sin(3.1415927f * ph);
    auto p = ride(0.f);
    p[Trunk].rotation = turn(-.25f * kick, 0, 1.35f * fall);
    p[Trunk].offset = {-.25f * fall, -.98f * fall + .15f * kick, 0};
    p[Neck].rotation = turn(.55f * fall - .4f * kick);
    for (const int leg : {FrontL, FrontR, HindL, HindR}) p[std::size_t(leg)].rotation = turn((leg < HindL ? -.7f : .6f) * kick + .35f * fall);
    for (const int shin : {PawL, PawR, HockL, HockR}) p[std::size_t(shin)].rotation = turn(.7f * kick + .4f * fall);
    p[Rider].rotation = turn(.5f * fall, 0, .25f * fall);
    p[Head].rotation = turn(.6f * fall);
    p[ArmR].rotation = turn(-.8f * kick, 0, -.5f * fall);
    return p;
}
inline Frames hunterFrames(const sc::Model& model, int count, Pose (*at)(float), float last, float scale) {
    const auto skeleton = horseBones();
    Frames frames;
    for (int k = 0; k < count; ++k) {
        auto mesh = sc::pose(model, skeleton, at(float(k) / last));
        for (std::size_t v = 0; v < mesh.vertexCount(); ++v) { // Blick nach -Z
            float* f = &mesh.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex];
            f[0] *= -scale; f[1] *= scale; f[2] *= -scale; f[3] = -f[3]; f[5] = -f[5];
        }
        frames.push_back(std::move(mesh));
    }
    return frames;
}
} // namespace hunt_ride

// ---- Der Riese vom Schneckenstein: Fels mit Moos, in den Rissen leuchtet Topas ----
inline Body giant() {
    using namespace zombie;
    auto body = nachtvolk::tank();
    auto& z = body.flesh;
    const auto block = [&](int joint, Vec3 at, Vec3 size, float tilt) { z.add(sc::box(at, size, .035f + .01f * tilt), boulder, joint, .012f); };
    block(Spine, {.17f, 1.60f, -.06f}, {.30f, .20f, .30f}, 0.f);
    block(Spine, {-.20f, 1.57f, -.04f}, {.34f, .22f, .32f}, 1.f);
    block(Spine, {.02f, 1.36f, .22f}, {.34f, .20f, .16f}, 0.f);
    block(Spine, {.0f, 1.44f, -.22f}, {.44f, .36f, .18f}, 1.f);
    for (const float s : {1.f, -1.f}) {
        block(s > 0 ? ForeL : ForeR, {s * .39f, .98f, 0}, {.27f, .25f, .27f}, 1.f);
        block(s > 0 ? LegL : LegR, {s * .15f, .70f, .05f}, {.27f, .24f, .24f}, 0.f);
        block(s > 0 ? ShinL : ShinR, {s * .16f, .14f, .03f}, {.27f, .24f, .32f}, 1.f);
        z.add(sc::ball({s * .22f, 1.72f, -.06f}, {.16f, .055f, .15f}), green, Spine, .02f); // Moos auf den Schultern
        z.add(sc::capsule({s * .05f, 1.80f, .13f}, {s * .12f, 1.79f, .12f}, .040f, .030f), boulder, Head, .02f); // Brauen
    }
    z.add(sc::ball({0, 1.83f, .03f}, {.145f, .07f, .14f}), green, Head, .02f);
    for (int i = 0; i < 7; ++i) z.add(sc::capsule({-.09f + .03f * float(i), 1.60f, .17f}, {-.12f + .04f * float(i), 1.40f - .05f * std::sin(.52f * float(i)), .22f}, .032f, .014f), green, Head, .015f); // Moosbart
    Gear stones{Spine, {}}, tree{Spine, {}}, fist{ForeR, {}};
    const auto crystal = [](MeshBuilder& m, Vec3 at, Vec3 way, float r) { m.cylinder(at, at + way * .7f, r, r * .9f, 6, amber, false); m.cylinder(at + way * .7f, at + way, r * .9f, .004f, 6, amber, false); };
    for (const auto& c : {std::array<float, 7>{.10f, 1.30f, .30f, .05f, .10f, .14f, .035f}, {-.05f, 1.26f, .30f, -.05f, .05f, .15f, .028f}, {.26f, 1.66f, .04f, .10f, .22f, .02f, .045f}, {-.30f, 1.64f, .02f, -.12f, .20f, .05f, .050f},
                          {-.22f, 1.67f, -.14f, -.04f, .26f, -.08f, .042f}, {.14f, 1.60f, -.24f, .08f, .20f, -.14f, .050f}, {.38f, 1.02f, .13f, .06f, .04f, .14f, .030f}})
        crystal(stones.part, {c[0], c[1], c[2]}, {c[3], c[4], c[5]}, c[6]);
    tree.part.cylinder({-.03f, 1.55f, -.24f}, {-.06f, 1.95f, -.30f}, .030f, .018f, 5, timber, false); // eine junge Fichte wächst ihm auf dem Buckel
    for (int i = 0; i < 4; ++i) tree.part.cylinder({-.05f - .004f * float(i), 1.74f + .12f * float(i), -.27f - .012f * float(i)}, {-.055f - .005f * float(i), 1.95f + .12f * float(i), -.30f - .012f * float(i)}, .17f - .035f * float(i), .01f, 7, green, true);
    body.gear.insert(body.gear.end(), {stones, tree});
    return body;
}
inline Vec3 stonePaint(const Vec3& p, const Vec3& colour) {
    if (same(colour, zombie::skin) || same(colour, zombie::shirt)) return std::sin(p.x * 23.f + 3.f * std::sin(p.y * 17.f)) + std::sin(p.y * 19.f + p.z * 21.f) > .9f ? slate : boulder;
    if (same(colour, zombie::trousers) || same(colour, zombie::leather)) return slate;
    if (same(colour, zombie::eye)) return amber;
    if (same(colour, zombie::flesh) || same(colour, zombie::rot) || same(colour, zombie::hair) || same(colour, horde_models::plate)) return slate;
    if (same(colour, nachtvolk::olive)) return green;
    return colour;
}
/// Reißt einen Felsen hoch und schleudert ihn über den Kopf.
inline fuhgl::render::MeshData rock(float r) {
    Kit m;
    m.add(kit::ball({0, 0, 0}, {r, r * .85f, r * .9f}), boulder);
    m.add(kit::ball({.35f * r, .25f * r, .2f * r}, r * .72f), slate);
    m.add(kit::ball({-.3f * r, -.2f * r, -.3f * r}, r * .75f), boulder);
    m.add(kit::ball({-.1f * r, .55f * r, 0}, {.5f * r, .3f * r, .5f * r}), green);
    return m.build().mesh;
}
inline Frames flyingRock() {
    Frames frames;
    for (int k = 0; k < 8; ++k) {
        auto mesh = rock(.55f);
        const float a = .7853982f * float(k), c = std::cos(a), s = std::sin(a);
        for (std::size_t v = 0; v < mesh.vertexCount(); ++v) {
            float* f = &mesh.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex];
            for (const std::size_t at : {std::size_t(0), std::size_t(3)}) {
                const float y = f[at + 1], z = f[at + 2];
                f[at + 1] = c * y - s * z;
                f[at + 2] = s * y + c * z;
            }
        }
        frames.push_back(std::move(mesh));
    }
    return frames;
}

// ---- Der Fürst vom Hohen Stein: alter Heerführer, zu Eis erstarrt, Pelz, Reif und Schwert ----
inline Body prince() {
    using namespace zombie;
    auto z = zombie::sculpt();
    undead::skirt(z, night, .42f, .24f);
    z.add(sc::capsule({0, 1.06f, 0}, {0, 1.36f, 0}, .170f, .200f), night, Spine, .03f);
    z.add(sc::capsule({-.25f, 1.47f, -.01f}, {.25f, 1.47f, -.01f}, .125f, .125f), fur, Spine, .04f); // Pelzkragen
    for (int i = 0; i < 11; ++i) { const float a = .3f + .628f * float(i); z.add(sc::capsule({.20f * std::sin(a), 1.46f, .13f * std::cos(a)}, {.31f * std::sin(a), 1.33f, .21f * std::cos(a)}, .050f, .016f), fur, Spine, .015f); }
    for (int i = 0; i < 6; ++i) { const float x = -.25f + .10f * float(i); z.add(sc::capsule({x * .8f, 1.42f, -.15f}, {x * 1.35f, .12f + .05f * float(i % 3), -.36f - .04f * float(i % 2)}, .075f, .060f), i % 2 ? hide : fur, Spine, .03f); } // Pelzmantel
    for (const float s : {1.f, -1.f}) {
        z.add(sc::capsule({s * .28f, 1.38f, 0}, {s * .335f, 1.14f, 0}, .095f, .072f), night, s > 0 ? ArmL : ArmR, .02f);
        z.add(sc::capsule({s * .335f, 1.10f, 0}, {s * .355f, .88f, 0}, .070f, .060f), undead::steel, s > 0 ? ForeL : ForeR, .01f);
    }
    for (int i = 0; i < 7; ++i) z.add(sc::capsule({-.075f + .025f * float(i), 1.60f, .15f}, {-.11f + .037f * float(i), 1.27f - .05f * std::sin(.52f * float(i)), .205f}, .030f, .012f), undead::linen, Head, .015f); // Bart
    for (const float s : {1.f, -1.f}) z.add(sc::capsule({s * .115f, 1.78f, .0f}, {s * .16f, 1.42f, -.04f}, .050f, .026f), undead::linen, Head, .02f);
    Gear crown{Head, {}}, belt{Hips, {}}, sword{ForeR, {}}, frost{Spine, {}};
    crown.part.cylinder({0, 1.80f, .045f}, {0, 1.87f, .045f}, .150f, .155f, 14, undead::yellow, false);
    crown.part.cylinder({0, 1.87f, .045f}, {0, 1.80f, .045f}, .148f, .142f, 14, undead::yellow, false);
    for (int i = 0; i < 7; ++i) { const float a = .8976f * float(i); const Vec3 at{.150f * std::sin(a), 1.86f, .045f + .150f * std::cos(a)}; crown.part.cylinder(at, at + Vec3{.02f * std::sin(a), i ? .10f : .17f, .02f * std::cos(a)}, .028f, .004f, 4, i % 2 ? undead::yellow : moon, true); }
    belt.part.cylinder({0, .98f, 0}, {0, 1.04f, 0}, .215f, .21f, 12, zombie::leather, true);
    belt.part.cylinder({0, 1.01f, .20f}, {0, 1.01f, .235f}, .060f, .050f, 8, undead::yellow, true);
    sword.part.box({-.36f, .75f, .66f}, {.014f, .060f, .56f}, undead::steel);
    sword.part.box({-.36f, .75f, .66f}, {.017f, .016f, .50f}, moon); // Rune in der Klinge
    sword.part.box({-.36f, .75f, .09f}, {.030f, .18f, .030f}, undead::yellow);
    sword.part.box({-.36f, .75f, -.05f}, {.022f, .028f, .12f}, undead::wood);
    for (int i = 0; i < 6; ++i) { const float s = i % 2 ? 1.f : -1.f; const Vec3 at{s * (.17f + .05f * float(i / 2)), 1.54f, -.06f}; frost.part.cylinder(at, at + Vec3{s * .06f, .20f - .04f * float(i / 2), -.05f}, .034f, .004f, 5, moon, true); }
    return {std::move(z), {crown, belt, sword, frost}};
}
inline Vec3 frozenPaint(const Vec3& p, const Vec3& colour) {
    if (same(colour, zombie::skin)) return same(zombie::paint(p, colour), zombie::blotch) ? Vec3{.44f, .52f, .56f} : Vec3{.52f, .60f, .55f};
    if (same(colour, zombie::eye)) return moon;
    if (same(colour, zombie::shirt)) return night;
    return colour;
}

// ---- Kulissen ----
inline float wobble(int i, float k) { return std::sin(12.9898f * float(i) + k) * .5f + std::sin(4.137f * float(i) + 1.7f * k) * .5f; }
/// Drei hölzerne Kreuze auf einem Hügel. Hier hat der Wilde Jäger keine Macht.
inline fuhgl::render::MeshData crosses() {
    MeshBuilder m;
    m.cylinder({0, -.8f, 0}, {0, .55f, 0}, 3.2f, 1.7f, 14, green, true);
    for (int i = 0; i < 9; ++i) { const float a = .698f * float(i), r = 2.2f + .3f * wobble(i, 1.f); m.cylinder({r * std::cos(a), -.2f, r * std::sin(a)}, {r * std::cos(a), .34f + .12f * wobble(i, 2.f), r * std::sin(a)}, .42f, .28f, 6, boulder, true); }
    for (int i = 0; i < 3; ++i) {
        const float x = 1.15f * float(i - 1), h = i == 1 ? 3.7f : 2.8f, lean = .10f * float(i - 1), z = i == 1 ? -.15f : .2f;
        const Vec3 foot{x, .3f, z}, top{x + lean * h, .3f + h, z}, mid = foot + (top - foot) * .70f;
        m.cylinder(foot, top, .13f, .11f, 6, timber, true);
        m.cylinder(mid - Vec3{.30f * h, -.03f * h * float(i - 1), 0}, mid + Vec3{.30f * h, -.03f * h * float(i - 1), 0}, .10f, .10f, 6, timber, true);
        for (const float s : {-1.f, 1.f}) m.quadOut(top + Vec3{0, .10f, -.25f}, top + Vec3{0, .10f, .25f}, top + Vec3{s * .62f, -.34f, .25f}, top + Vec3{s * .62f, -.34f, -.25f}, timber * .8f, top - Vec3{0, .5f, 0});
    }
    m.box({0, .72f, .62f}, {.16f, .16f, .16f}, slate); // Licht am mittleren Kreuz
    m.cylinder({0, .88f, .62f}, {0, 1.12f, .62f}, .10f, .02f, 6, {1.f, .78f, .15f}, true);
    return m.data;
}
/// Felsturm mit freigelegten Kristallen, etwa 13 m hoch.
inline fuhgl::render::MeshData topazRock() {
    MeshBuilder m;
    for (int i = 0; i < 13; ++i) {
        const float a = 2.39996f * float(i), r = i ? 1.0f + .40f * std::sqrt(float(i)) * 2.1f : 0.f, h = 12.5f - 1.25f * r + 1.6f * wobble(i, 3.f), thick = 2.1f - .06f * float(i) + .3f * wobble(i, 5.f);
        const Vec3 at{r * std::cos(a), -2.f, r * std::sin(a)}, lean{.5f * wobble(i, 7.f), h * .55f + 2.f, .5f * wobble(i, 8.f)};
        m.cylinder(at, at + lean, thick * 1.15f, thick, 6 + i % 2, i % 3 ? boulder : slate, false);
        m.cylinder(at + lean, at + lean + Vec3{1.1f * wobble(i, 9.f), h * .45f, 1.1f * wobble(i, 10.f)}, thick, thick * (.12f + .14f * std::fabs(wobble(i, 12.f))), 6 + i % 2, i % 3 ? boulder : slate, true);
    }
    for (int i = 0; i < 26; ++i) { // Topase in den Spalten
        const float a = 2.39996f * float(i) + .4f, y = .5f + .36f * float(i), r = 6.4f - .42f * y + .35f * wobble(i, 4.f);
        const Vec3 at{r * std::cos(a), y, r * std::sin(a)}, way{std::cos(a) * .8f, .55f + .3f * wobble(i, 6.f), std::sin(a) * .8f};
        const float size = 1.0f + .8f * std::fabs(wobble(i, 11.f));
        m.cylinder(at - way * .6f, at + way * (.7f * size), .17f * size + .06f, .15f * size + .05f, 6, amber, false);
        m.cylinder(at + way * (.7f * size), at + way * size, .15f * size + .05f, .01f, 6, amber, false);
    }
    return m.data;
}
/// Was vom Schloss auf dem Hohen Stein blieb: geborstene Säulen und Mauern um einen See aus Stein.
inline fuhgl::render::MeshData sunkenCastle() {
    MeshBuilder m;
    m.cylinder({0, -1.5f, 0}, {0, .22f, 0}, 7.2f, 6.6f, 18, slate, true);
    for (int i = 0; i < 4; ++i) { const float r = 5.6f - 1.35f * float(i); m.cylinder({0, .22f, 0}, {0, .30f + .03f * float(i), 0}, r, r - .22f, 18, i % 2 ? slate : boulder, true); } // erstarrte Wellen
    for (int i = 0; i < 9; ++i) {
        const float a = .698f * float(i) + .2f, h = i % 3 == 0 ? 5.6f : 1.6f + 1.5f * std::fabs(wobble(i, 2.f));
        const Vec3 foot{6.3f * std::cos(a), -.6f, 6.3f * std::sin(a)}, top = foot + Vec3{.35f * wobble(i, 1.f), h, .35f * wobble(i, 3.f)};
        m.box(foot + Vec3{0, .75f, 0}, {.72f, .28f, .72f}, slate);
        m.cylinder(foot, top, .50f, .44f, 10, boulder, true);
        if (i % 3 == 0) m.box(top + Vec3{0, .16f, 0}, {.66f, .18f, .66f}, slate);
    }
    m.cylinder({2.2f, .62f, 2.6f}, {4.9f, .70f, -.8f}, .46f, .44f, 10, boulder, true); // umgestürzt
    m.cylinder({-3.9f, .60f, 1.0f}, {-2.0f, .66f, 3.6f}, .44f, .42f, 10, boulder, true);
    for (int i = 0; i < 4; ++i) m.box({-.9f + .25f * float(i % 2), .55f + .48f * float(i), -6.2f}, {2.3f - .45f * float(i), .24f, .42f}, i % 2 ? boulder : slate); // Mauerrest
    for (const float s : {-1.f, 1.f}) { // zwei Gestalten, zu Stein geworden, Hand in Hand
        m.cylinder({s * .34f, .3f, 0}, {s * .28f, 1.45f, 0}, .34f, .17f, 9, boulder, true);
        m.cylinder({s * .28f, 1.60f, 0}, {s * .28f, 1.93f, 0}, .13f, .11f, 8, boulder, true);
        m.cylinder({s * .32f, 1.40f, 0}, {0, .98f, .12f}, .07f, .06f, 6, boulder, true);
    }
    return m.data;
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::project::ModelSolid;
    using fuhgame::runtime::Model;
    std::vector<Model> all;
    using namespace hunt_ride;
    auto steed = lighten(hunter().build(.022f), .0022f, true);
    for (const auto& gear : hunterGear()) {
        sc::append(steed.mesh, gear.part.data);
        for (std::size_t v = 0; v < gear.part.data.vertexCount(); ++v) {
            steed.joints.insert(steed.joints.end(), {decltype(steed.joints)::value_type(gear.joint), 0, 0, 0});
            steed.weights.insert(steed.weights.end(), {1.f, 0.f, 0.f, 0.f});
        }
    }
    all.push_back(Model{"hunter", hunterFrames(steed, 14, ride, 14.f, 1.22f), 3.4f});
    all.push_back(Model{"hunter-death", hunterFrames(steed, 10, sink, 9.f, 1.22f), 0.f});
    all.push_back(Model{"hunter-attack", hunterFrames(steed, 12, strike, 11.f, 1.22f), 0.f});
    const auto add = [&](const std::string& name, undead::Set set, float stride) {
        all.push_back(Model{name, std::move(set.walk), stride});
        all.push_back(Model{name + "-death", std::move(set.die), 0.f});
        all.push_back(Model{name + "-attack", std::move(set.attack), 0.f});
    };
    add("giant", undead::animate(giant(), stonePaint, 3.0f, nachtvolk::stomp, zombie::die, nachtvolk::smash), 4.2f);
    add("prince", undead::animate(prince(), frozenPaint, 1.75f, enemy_motion::princeWalk, zombie::die, enemy_motion::princeStrike), 1.9f);
    for (std::size_t i = 3; i < 9; ++i) all[i].shine[0] = i < 6 ? .05f : .02f, all[i].shine[1] = .04f, all[i].shine[2] = i < 6 ? .01f : .07f;
    all.push_back(Model{"giant-rock", flyingRock(), 0.f});
    Model holy{"drei-kreuze", {crosses()}, 0.f}, topaz{"topasfelsen", {topazRock()}, 0.f}, sunken{"hoher-stein", {sunkenCastle()}, 0.f};
    holy.lamp = props::flame(.62f, 1.0f, 6.f, 16.f);
    topaz.lamp = {{0, 5.f, 6.2f}, {1.f, .70f, .25f}, 7.f, 22.f};
    sunken.lamp = {{0, 2.4f, 1.6f}, {.45f, .85f, 1.f}, 5.f, 16.f};
    holy.solid = topaz.solid = sunken.solid = ModelSolid::Box;
    all.insert(all.end(), {holy, topaz, sunken});
    return all;
}

} // namespace towerdefense::sagen
