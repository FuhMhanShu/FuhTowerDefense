// Turm und Armbrustschütze aus fuhgl::render::sculpt; der Schütze dreht zum Ziel und schießt.
#pragma once

#include "kit.hpp"
#include "lighten.hpp"

#include <fuhgl/render/sculpt.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace towerdefense::tower {

using fuhgl::math::Vec3;
namespace sc = fuhgl::render::sculpt;

constexpr float scale = 1.3f;            // Modellmaß zu Metern: Tür 2,1 m, passend zum Zombie mit 1,86 m
constexpr float modelPlatform = 5.f;     // Plattform im Modellmaß
constexpr float platform = modelPlatform * scale; // Höhe in Metern, auf der der Schütze steht

constexpr float masonryRadius = 4.f * 2.4f / 6.2831853f;

const Vec3 stone{.86f, .83f, .78f}, dark{.30f, .29f, .30f}, wood{.30f, .18f, .09f},
    iron{.22f, .23f, .26f}, green{.18f, .30f, .16f}, leather{.16f, .10f, .06f}, skin{.72f, .52f, .38f},
    cloth{.55f, .10f, .08f}, black{.05f, .04f, .04f}, brass{.80f, .60f, .18f};

// Die Mauerfugen macht die Engine mit einer Relieftextur, siehe splitMasonry().
// Stufe 1 ist der schlichte Turm, Stufe 2 bekommt Eisenbänder und Banner, Stufe 3 Strebepfeiler und Gold,
// Stufe 4 Eckstangen mit Wimpeln, Stufe 5 dazu einen goldenen Zinnenkranz und blaue Prunkbanner.
inline Masonry mesh(int level = 0) {
    fuhglgraphics::procedural::MeshBuilder wall, rest; // Maße in Metern
    constexpr float top = platform;
    wall.cylinder({0, -.2f, 0}, {0, .55f, 0}, 2.25f, 1.9f, 20, stone * .8f);
    wall.cylinder({0, .5f, 0}, {0, 5.75f, 0}, 1.7f, 1.38f, 20, stone);
    wall.cylinder({0, 5.7f, 0}, {0, 6.15f, 0}, 1.38f, 2.12f, 20, stone); // Auskragung
    wall.cylinder({0, 6.15f, 0}, {0, top, 0}, 2.12f, 2.12f, 20, stone);
    rest.cylinder({0, top - .05f, 0}, {0, top + .02f, 0}, 1.78f, 1.78f, 20, wood);
    for (int i = 0; i < 8; ++i) { // Zinnen: Klötze auf dem Rand
        const float mid = .7853982f * (float(i) + .5f);
        fuhgl::math::Vec3 c[8];
        for (int k = 0; k < 8; ++k) {
            const float turn = mid + (k % 4 == 0 || k % 4 == 3 ? -.21f : .21f), r = k % 4 < 2 ? 1.74f : 2.12f;
            c[k] = {r * std::cos(turn), top + (k > 3 ? .72f : -.02f), r * std::sin(turn)};
        }
        wall.hexa(c, stone);
    }
    // Tür nach -Z mit Gewände, Schießscharten zu den anderen Seiten
    rest.box({0, 1.12f, -1.66f}, {.46f, 1.03f, .12f}, wood);
    for (const float y : {.6f, 1.6f}) rest.box({0, y, -1.79f}, {.44f, .06f, .015f}, iron);
    for (const float x : {-1.f, 1.f}) wall.box({x * .56f, 1.1f, -1.68f}, {.12f, 1.1f, .17f}, stone);
    wall.box({0, 2.28f, -1.64f}, {.72f, .14f, .2f}, stone);
    for (const float a : {0.f, 1.5707963f, 3.1415927f}) {
        const float x = std::cos(a), z = std::sin(a);
        rest.box({1.5f * x, 3.75f, 1.5f * z}, {.09f + .02f * std::fabs(x), .42f, .09f + .02f * std::fabs(z)}, black);
    }
    if (level > 0) {
        for (const float y : {2.3f, 4.85f}) {
            const float r = 1.78f - .061f * y;
            rest.cylinder({0, y, 0}, {0, y + .2f, 0}, r + .06f, r + .05f, 20, level > 1 ? brass : iron);
        }
        for (const float s : {-1.f, 1.f}) { // Banner links und rechts
            rest.box({s * 1.76f, 4.3f, 0}, {.03f, 1.1f, .47f}, cloth);
            rest.box({s * 1.8f, 4.45f, 0}, {.02f, .33f, .2f}, level > 1 ? brass : skin);
            rest.cylinder({s * 1.76f, 5.42f, -.6f}, {s * 1.76f, 5.42f, .6f}, .06f, .06f, 5, wood);
        }
    }
    if (level > 1)
        for (int i = 0; i < 4; ++i) { // Strebepfeiler, goldene Knäufe
            const float a = i * 1.5707963f + .7853982f, x = std::cos(a), z = std::sin(a);
            wall.cylinder({2.3f * x, -.1f, 2.3f * z}, {1.45f * x, 4.1f, 1.45f * z}, .42f, .2f, 6, stone * .85f);
            Kit knob;
            knob.add(kit::ball({2.f * x, top + .84f, 2.f * z}, .17f), brass);
            rest.append(knob.build().mesh);
        }
    if (level > 2) {
        for (int i = 0; i < 4; ++i) { // Fahnenstangen außen am Rand, damit die Schützen Platz haben
            const float a = i * 1.5707963f, x = std::cos(a), z = std::sin(a);
            const Vec3 foot{2.05f * x, top - .1f, 2.05f * z}, tip = foot + Vec3{0, 2.9f, 0};
            rest.cylinder(foot, tip, .055f, .04f, 6, level > 3 ? brass : wood);
            const Vec3 flag = level > 3 ? Vec3{.12f, .24f, .62f} : cloth, out{-z * 1.1f, -.32f, x * 1.1f}, low{0, -.62f, 0};
            rest.quad(tip, tip + out, tip + out * .98f, tip + low, flag);
            rest.quad(tip + low, tip + out * .98f, tip + out, tip, flag);
        }
        for (const float s : {-1.f, 1.f}) rest.box({0, 3.6f, s * 1.62f}, {.42f, .55f, .05f}, level > 3 ? Vec3{.12f, .24f, .62f} : cloth); // Schild über Tür und Rückseite
        for (const float s : {-1.f, 1.f}) rest.box({0, 3.65f, s * 1.68f}, {.2f, .26f, .03f}, brass);
    }
    if (level > 3) {
        rest.cylinder({0, top - .28f, 0}, {0, top - .08f, 0}, 2.2f, 2.2f, 24, brass, false);
        for (int i = 0; i < 8; ++i) { // goldene Hauben auf den Zinnen
            const float a = .7853982f * (float(i) + .5f);
            const Vec3 c{1.93f * std::cos(a), top + .72f, 1.93f * std::sin(a)};
            rest.cylinder(c, c + Vec3{0, .42f, 0}, .30f, 0.f, 6, brass);
        }
    }
    return {std::move(rest.data), std::move(wall.data)};
}

enum Joint { Hips, Spine, Head, ArmL, ForeL, ArmR, ForeR, LegL, LegR };

inline std::vector<sc::Bone> bones() {
    return {{-1, {0, .92f, 0}},        {Hips, {0, 1.08f, 0}},    {Spine, {0, 1.52f, 0}},
            {Spine, {.26f, 1.42f, 0}},  {ArmL, {.32f, 1.13f, 0}}, {Spine, {-.26f, 1.42f, 0}},
            {ArmR, {-.32f, 1.13f, 0}},  {Hips, {.12f, .90f, 0}},  {Hips, {-.12f, .90f, 0}}};
}

// Blick beim Modellieren nach +Z; die Arme hängen, die Armbrust zeigt deshalb nach unten.
inline sc::Sculpt archer() {
    sc::Sculpt m;
    m.add(sc::ball({0, .94f, 0}, {.17f, .12f, .13f}), leather, Hips);
    m.add(sc::capsule({0, 1.02f, 0}, {0, 1.34f, 0}, .15f, .19f), green, Spine, .05f);
    m.add(sc::capsule({-.2f, 1.42f, 0}, {.2f, 1.42f, 0}, .09f, .09f), green, Spine, .06f);
    m.add(sc::box({0, 1.03f, 0}, {.34f, .07f, .27f}, .03f), leather, Hips);
    m.add(sc::box({0, 1.03f, .14f}, {.08f, .07f, .03f}), brass, Hips);
    // Köchertragegurt, Riemen und Tasche: dem jeweiligen Skelettteil zugeordnet.
    m.add(sc::capsule({-.15f, 1.45f, .12f}, {.13f, 1.13f, .16f}, .036f, .031f), leather, Spine);
    m.add(sc::box({-.02f, 1.30f, .19f}, {.065f, .055f, .025f}, .008f), brass, Spine);
    m.add(sc::box({.17f, .97f, -.035f}, {.12f, .15f, .15f}, .02f), wood, Hips);
    m.add(sc::capsule({-.12f, 1.45f, -.17f}, {.12f, 1.05f, -.19f}, .08f, .07f), wood, Spine); // Köcher
    for (const float x : {-.17f, -.12f, -.07f}) m.add(sc::capsule({x, 1.45f, -.18f}, {x - .05f, 1.62f, -.2f}, .014f, .014f), cloth, Spine);
    m.add(sc::ball({0, 1.68f, .02f}, {.13f, .15f, .13f}), skin, Head, .02f);
    m.add(sc::ball({0, 1.71f, -.02f}, {.18f, .19f, .18f}), cloth, Head, .02f); // Kapuze
    m.add(sc::capsule({0, 1.82f, -.04f}, {0, 1.9f, -.24f}, .09f, .015f), cloth, Head, .05f);
    m.cut(sc::ball({0, 1.67f, .19f}, {.115f, .13f, .1f}), black);
    m.add(sc::ball({0, 1.66f, .045f}, {.105f, .12f, .11f}), skin, Head);
    for (const float x : {-.04f, .04f}) m.add(sc::ball({x, 1.69f, .145f}, .017f), black, Head);
    // Der Nasenrücken ist geformt statt kugelig, die Kontur bleibt auch im Standardprofil lesbar.
    m.add(sc::capsule({0, 1.69f, .148f}, {0, 1.642f, .166f}, .016f, .022f), skin, Head, .01f);
    for (const float s : {1.f, -1.f}) {
        const int a = s > 0 ? ArmL : ArmR, f = s > 0 ? ForeL : ForeR, l = s > 0 ? LegL : LegR;
        m.add(sc::capsule({s * .24f, 1.42f, 0}, {s * .32f, 1.13f, 0}, .08f, .06f), green, a, .03f);
        m.add(sc::ball({s * .24f, 1.39f, -.01f}, {.115f, .105f, .13f}), leather, a, .015f);
        m.add(sc::ball({s * .25f, 1.43f, .02f}, {.085f, .065f, .114f}), iron, a, .01f);
        m.add(sc::capsule({s * .32f, 1.13f, 0}, {s * .34f, .87f, 0}, .062f, .048f), leather, f, .02f);
        m.add(sc::capsule({s * .33f, 1.07f, .0f}, {s * .34f, 1.03f, 0}, .074f, .07f), iron, f);
        m.add(sc::ball({s * .345f, .81f, .005f}, {.045f, .065f, .055f}), skin, f, .015f);
        m.add(sc::capsule({s * .1f, .92f, 0}, {s * .13f, .5f, 0}, .095f, .07f), leather, l, .03f);
        m.add(sc::capsule({s * .13f, .5f, 0}, {s * .14f, .1f, 0}, .072f, .06f), leather, l, .02f);
        m.add(sc::capsule({s * .135f, .31f, 0}, {s * .14f, .27f, 0}, .08f, .078f), black, l);
        m.add(sc::box({s * .14f, .06f, .05f}, {.14f, .12f, .26f}, .04f), black, l);
    }
    return m;
}

// Armbrust in der rechten Hand: Schaft entlang des Unterarms, Bogen quer am Ende. Eigenes
// Netz und starr am Unterarm, sonst würden Bogenarme an Beinen und Hüfte hängen bleiben.
inline sc::Sculpt crossbow() {
    sc::Sculpt m;
    m.add(sc::box({-.345f, .66f, .07f}, {.07f, .62f, .09f}, .02f), wood, ForeR);
    for (const float s : {1.f, -1.f}) {
        m.add(sc::capsule({-.345f, .40f, .10f}, {-.345f + s * .34f, .50f, .10f}, .035f, .018f), iron, ForeR);
        m.add(sc::capsule({-.345f + s * .34f, .50f, .10f}, {-.345f, .68f, .13f}, .008f, .008f), black, ForeR); // Sehne
    }
    m.add(sc::capsule({-.345f, .72f, .14f}, {-.345f, .28f, .14f}, .016f, .016f), dark, ForeR); // Bolzen
    return m;
}

// Schuss, ph in 0..1: Rückstoß, dann nachspannen; 0 ist die Ruhe im Anschlag.
inline std::vector<sc::JointPose> shoot(float ph) {
    using fuhgl::math::fromAxisAngle;
    const auto turn = [](float x, float y = 0.f) { return fromAxisAngle(y, {0, 1, 0}) * fromAxisAngle(x, {1, 0, 0}); };
    const float kick = ph < .3f ? std::sin(ph / .3f * 3.1415927f) : 0.f;
    const float load = ph > .3f ? std::sin((ph - .3f) / .7f * 3.1415927f) : 0.f;
    std::vector<sc::JointPose> p(9);
    p[Spine].rotation = turn(-.22f * kick + .18f * load, -.12f);
    p[Head].rotation = turn(.08f * load, .1f);
    p[ArmR].rotation = turn(-1.35f - .3f * kick + .55f * load, .22f);
    p[ForeR].rotation = turn(-.22f - .25f * kick);
    p[ArmL].rotation = turn(-1.15f + .75f * load, -.75f + .4f * load); // Stützhand
    p[ForeL].rotation = turn(-.55f - .7f * load);
    p[LegL].rotation = turn(-.18f);
    p[LegR].rotation = turn(.16f);
    return p;
}

/// `sniper`: dunkelblau gekleidet, mit einer schweren Armbrust.
inline std::vector<fuhgl::render::MeshData> shootFrames(int count, float voxel = .016f, bool sniper = false) {
    auto model = lighten(archer().build(voxel));
    auto weapon = lighten(crossbow().build(voxel * .75f));
    if (sniper) {
        const auto paint = [&](fuhgl::render::MeshData& mesh, Vec3 from, Vec3 to) {
            for (std::size_t v = 0; v < mesh.vertexCount(); ++v) {
                float* f = &mesh.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex];
                if (std::fabs(f[6] - from.x) + std::fabs(f[7] - from.y) + std::fabs(f[8] - from.z) < .06f) f[6] = to.x, f[7] = to.y, f[8] = to.z;
            }
        };
        paint(model.mesh, cloth, {.10f, .16f, .34f});
        paint(model.mesh, green, {.14f, .20f, .32f});
        paint(weapon.mesh, iron, brass);
        for (std::size_t v = 0; v < weapon.mesh.vertexCount(); ++v) { // um die Hand herum vergrößert
            float* f = &weapon.mesh.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex];
            f[0] = -.345f + 1.5f * (f[0] + .345f), f[1] = .81f + 1.5f * (f[1] - .81f), f[2] = .07f + 1.4f * (f[2] - .07f);
        }
    }
    for (std::size_t v = 0; v < weapon.mesh.vertexCount(); ++v) {
        model.joints.insert(model.joints.end(), {std::uint8_t(ForeR), 0, 0, 0});
        model.weights.insert(model.weights.end(), {1.f, 0.f, 0.f, 0.f});
    }
    sc::append(model.mesh, weapon.mesh);
    const auto skeleton = bones();
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < count; ++k) {
        auto frame = sc::pose(model, skeleton, shoot(float(k) / count));
        for (std::size_t v = 0; v < frame.vertexCount(); ++v) {
            float* f = &frame.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex];
            f[0] *= -1.15f; f[1] *= 1.15f; f[2] *= -1.15f; // Blick nach -Z, Comic-Größe
            f[3] = -f[3]; f[5] = -f[5];
        }
        frames.push_back(std::move(frame));
    }
    return frames;
}

} // namespace towerdefense::tower
