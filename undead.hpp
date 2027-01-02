// Mehr Untote: Kleidung für den einfachen Zombie (Mönch, Magd, Wächter) und drei eigene Gegner
// (Kriecher, Seuchenträger, Ritter). Körper, Skelett und Gang vom Zombie (zombie.hpp).
// Von oben erkennt man sie an Kopfbedeckung und Umriss, deshalb sind die groß und hell.
#pragma once

#include "worn.hpp"
#include "horde.hpp"
#include "kit.hpp"

#include <fuhgame/runtime/spawn.hpp>

#include <string>
#include <vector>

namespace towerdefense::undead {

using zombie::Vec3;
using horde_models::Frames;
using horde_models::Poses;
using horde_models::same;
namespace sc = fuhgl::render::sculpt;
using Paint = Vec3 (*)(const Vec3&, const Vec3&);

const Vec3 straw{.86f, .70f, .34f}, habit{.40f, .27f, .17f}, cord{.80f, .74f, .56f}, dress{.24f, .38f, .58f}, linen{.90f, .87f, .78f},
    steel{.62f, .65f, .70f}, tabard{.72f, .16f, .12f}, yellow{.88f, .68f, .20f}, boil{.50f, 1.f, .20f}, sick{.66f, .68f, .34f}, wood{.36f, .21f, .09f};

/// Hartes (Hüte, Helme, Waffen) steht als einfacher Körper starr am Gelenk: scharfe Kanten, wenige Dreiecke.
struct Gear { int joint; fuhglgraphics::procedural::MeshBuilder part; };
using Gears = std::vector<Gear>;
struct Body { sc::Sculpt flesh; Gears gear; };

inline void skirt(sc::Sculpt& z, const Vec3& colour, float hem, float wide) {
    z.add(sc::capsule({0, .98f, 0}, {0, hem, .01f}, .165f, wide - .03f), colour, zombie::Hips, .03f);
    for (int i = 0; i < 13; ++i) { // Falten vom Gürtel bis zum Saum, der ungleich ausfranst
        const float a = .4833f * float(i), low = hem - .5f * wide + .05f * std::sin(3.7f * float(i));
        z.add(sc::capsule({.13f * std::sin(a), .97f, .13f * std::cos(a)}, {(wide - .035f) * std::sin(a), low, (wide - .035f) * std::cos(a) + .01f}, .022f, .052f), colour * (i % 2 ? 1.f : .86f), zombie::Hips, .022f);
    }
    z.cut(sc::ball({0, hem - .5f * wide, .01f}, {wide - .09f, .10f, wide - .09f}), colour * .4f); // innen hohl
}

// ---- Bauer: Strohhut ----
inline Body farmer() {
    Gear hat{zombie::Head, {}};
    hat.part.cylinder({0, 1.80f, .03f}, {0, 1.835f, .03f}, .33f, .30f, 14, straw, true);
    hat.part.cylinder({0, 1.83f, .03f}, {0, 1.99f, .02f}, .165f, .115f, 10, straw, true);
    hat.part.cylinder({0, 1.835f, .03f}, {0, 1.875f, .03f}, .172f, .166f, 10, tabard, false);
    return {zombie::sculpt(), {hat}};
}

// ---- Mönch: Kutte mit Kapuze, heller Strick ----
inline Body monk() {
    using namespace zombie;
    auto z = zombie::sculpt();
    skirt(z, habit, .22f, .25f);
    z.add(sc::capsule({0, 1.05f, 0}, {0, 1.38f, 0}, .175f, .19f), habit, Spine, .04f);
    z.add(sc::capsule({-.2f, 1.46f, 0}, {.2f, 1.46f, 0}, .105f, .105f), habit, Spine, .04f);
    z.add(sc::ball({0, 1.80f, -.01f}, {.165f, .15f, .15f}), habit, Head, .02f);
    z.add(sc::capsule({0, 1.86f, -.07f}, {0, 1.70f, -.24f}, .09f, .03f), habit, Head, .04f);
    for (const float s : {1.f, -1.f}) z.add(sc::capsule({s * .25f, 1.40f, 0}, {s * .335f, 1.10f, 0}, .10f, .115f), habit, s > 0 ? ArmL : ArmR, .03f);
    Gear rope{Hips, {}};
    rope.part.cylinder({0, .99f, 0}, {0, 1.04f, 0}, .215f, .212f, 10, cord, true);
    rope.part.cylinder({.08f, 1.0f, .20f}, {.10f, .50f, .25f}, .022f, .028f, 4, cord, true);
    Gear cross{Spine, {}};
    cross.part.box({0, 1.24f, .215f}, {.018f, .085f, .012f}, yellow);
    cross.part.box({0, 1.265f, .215f}, {.055f, .018f, .012f}, yellow);
    return {std::move(z), {rope, cross}};
}

// ---- Magd: blaues Kleid, helle Schürze, Kopftuch ----
inline Body maid() {
    using namespace zombie;
    auto z = zombie::sculpt();
    skirt(z, dress, .26f, .31f);
    z.add(sc::capsule({0, 1.06f, 0}, {0, 1.36f, 0}, .15f, .175f), dress, Spine, .03f);
    z.add(sc::ball({0, 1.80f, .015f}, {.165f, .14f, .155f}), linen, Head, .01f);
    z.add(sc::capsule({0, 1.78f, -.09f}, {0, 1.54f, -.20f}, .11f, .05f), linen, Head, .03f);
    for (const float s : {1.f, -1.f}) z.add(sc::ball({s * .24f, 1.41f, 0}, {.125f, .12f, .12f}), linen, s > 0 ? ArmL : ArmR, .02f);
    Gear apron{Hips, {}}, bib{Spine, {}};
    const Vec3 a{-.14f, .98f, .185f}, b{.14f, .98f, .185f}, c{.22f, .34f, .315f}, d{-.22f, .34f, .315f};
    apron.part.quadOut(a, b, c, d, linen, {0, .6f, 0});
    apron.part.cylinder({0, .985f, 0}, {0, 1.03f, 0}, .205f, .20f, 10, linen, true);
    bib.part.box({0, 1.20f, .19f}, {.11f, .15f, .012f}, linen);
    return {std::move(z), {apron, bib}};
}

// ---- Wächter: Eisenhut, Waffenrock in Rot und Gelb ----
inline Body guard() {
    using namespace zombie;
    auto z = zombie::sculpt();
    for (const float s : {1.f, -1.f}) {
        const Vec3& half = s > 0 ? tabard : yellow;
        z.add(sc::capsule({s * .08f, 1.38f, 0}, {s * .08f, 1.05f, 0}, .14f, .125f), half, Spine);
        z.add(sc::capsule({s * .09f, .96f, .01f}, {s * .11f, .60f, .02f}, .125f, .145f), half, Hips);
        z.add(sc::capsule({s * .24f, 1.43f, 0}, {s * .325f, 1.16f, 0}, .10f, .075f), steel, s > 0 ? ArmL : ArmR, .02f);
    }
    Gear hat{Head, {}}, belt{Hips, {}}, spear{ForeR, {}};
    hat.part.cylinder({0, 1.79f, .03f}, {0, 1.83f, .03f}, .27f, .20f, 14, steel, true);
    hat.part.cylinder({0, 1.82f, .03f}, {0, 1.93f, .03f}, .165f, .14f, 12, steel, false);
    hat.part.cylinder({0, 1.93f, .03f}, {0, 1.99f, .03f}, .14f, .03f, 12, steel, true);
    belt.part.cylinder({0, .985f, 0}, {0, 1.035f, 0}, .215f, .21f, 10, zombie::leather, true);
    spear.part.cylinder({-.36f, .74f, -.75f}, {-.36f, .70f, 1.05f}, .02f, .02f, 5, wood, true); // quer in der Faust
    spear.part.cylinder({-.36f, .70f, 1.03f}, {-.36f, .695f, 1.30f}, .05f, .004f, 4, steel, true);
    return {std::move(z), {hat, belt, spear}};
}

// ---- Kriecher: ohne Beine, zieht sich mit den Armen ----
inline Body crawler() {
    using namespace zombie;
    auto z = zombie::sculpt();
    z.cut(sc::box({0, .38f, 0}, {.62f, .92f, .8f}, .02f), flesh);
    z.add(sc::capsule({.04f, .86f, 0}, {-.02f, .56f, -.02f}, .045f, .02f), bone, Hips); // Rückgrat schleift nach
    for (const float x : {-.09f, .08f}) z.add(sc::capsule({x, .87f, 0}, {x * 1.6f, .62f, .03f}, .075f, .02f), shirt, Hips, .02f);
    for (int i = 0; i < 5; ++i) z.add(sc::ball({0, 1.02f + .1f * float(i), -.15f}, {.035f, .03f, .05f}), bone, Spine); // Wirbel
    return {std::move(z), {}};
}
inline std::vector<sc::JointPose> crawlPose(float ph, float reach) {
    using namespace zombie;
    using fuhgl::math::fromAxisAngle;
    const auto turn = [](float x, float y = 0.f, float z = 0.f) {
        return fromAxisAngle(z, {0, 0, 1}) * fromAxisAngle(y, {0, 1, 0}) * fromAxisAngle(x, {1, 0, 0});
    };
    const float w = 6.2831853f * ph, s = std::sin(w), c = std::cos(w);
    std::vector<sc::JointPose> p(11);
    p[Hips].rotation = turn(1.32f, 0, .10f * s);
    p[Hips].offset = {0, -.72f + .02f * std::fabs(c), .10f * std::sin(2.f * w)};
    p[Spine].rotation = turn(-.22f, 0, .14f * s);
    p[Head].rotation = turn(-.75f, 0, -.16f * s);
    p[ArmL].rotation = turn(-2.1f - reach * std::max(0.f, s) + .55f * std::max(0.f, -s), 0, .25f);
    p[ArmR].rotation = turn(-2.1f - reach * std::max(0.f, -s) + .55f * std::max(0.f, s), 0, -.25f);
    p[ForeL].rotation = turn(-.25f - .5f * std::max(0.f, -s));
    p[ForeR].rotation = turn(-.25f - .5f * std::max(0.f, s));
    return p;
}
inline std::vector<sc::JointPose> crawl(float ph) { return crawlPose(ph, .7f); }
inline std::vector<sc::JointPose> crawlAttack(float ph) {
    auto p = crawlPose(0.f, .7f);
    const float up = ph < .55f ? std::sin(ph / .55f * 1.5707963f) : std::max(0.f, 1.f - (ph - .55f) / .15f);
    using fuhgl::math::fromAxisAngle;
    p[zombie::Hips].rotation = fromAxisAngle(1.32f - .55f * up, {1, 0, 0});
    for (const int a : {zombie::ArmL, zombie::ArmR}) p[std::size_t(a)].rotation = fromAxisAngle(-1.7f - 1.2f * up, {1, 0, 0});
    return p;
}
inline std::vector<sc::JointPose> crawlDie(float ph) {
    using fuhgl::math::fromAxisAngle;
    auto p = crawlPose(0.f, .7f);
    const float t = ph * ph * (3.f - 2.f * ph);
    p[zombie::Hips].rotation = fromAxisAngle(2.6f * t, {0, 0, 1}) * fromAxisAngle(1.32f + .25f * t, {1, 0, 0}); // rollt auf den Rücken
    p[zombie::Hips].offset = {0, -.72f + .16f * std::sin(3.1415927f * ph) - .02f * t, 0};
    p[zombie::Head].rotation = fromAxisAngle(-.75f + .9f * t, {1, 0, 0});
    return p;
}

// ---- Seuchenträger: aufgedunsen, leuchtende Beulen; platzt, wenn er fällt ----
inline Body plague() {
    using namespace zombie;
    auto z = zombie::sculpt();
    z.add(sc::ball({0, 1.14f, .09f}, {.30f, .29f, .29f}), skin, Spine, .06f);
    z.add(sc::ball({.03f, 1.38f, -.13f}, {.25f, .19f, .18f}), skin, Spine, .06f);
    z.add(sc::ball({0, .90f, .02f}, {.23f, .16f, .21f}), trousers, Hips, .05f);
    for (const float s : {1.f, -1.f}) z.add(sc::capsule({s * .27f, 1.40f, 0}, {s * .335f, 1.14f, 0}, .10f, .085f), skin, s > 0 ? ArmL : ArmR, .03f);
    const float spots[][4] = {{.12f, 1.30f, .33f, .06f}, {-.13f, 1.12f, .355f, .08f}, {.17f, 1.02f, .27f, .06f}, {-.02f, 1.33f, .335f, .045f},
                              {.12f, 1.54f, -.17f, .09f}, {-.13f, 1.52f, -.18f, .075f}, {0, 1.45f, -.31f, .085f}, {.21f, 1.36f, -.22f, .06f}, {-.24f, 1.22f, .13f, .06f}};
    const auto blister = [&](int joint, const Vec3& at, float r) { // in geröteter Haut, prall und glatt
        z.add(sc::ball(at, r * 1.18f), rot, joint, .02f);
        z.add(sc::ball(at + fuhgl::math::normalize(at - Vec3{0, 1.2f, 0}) * (.35f * r), r * .92f), boil, joint);
    };
    for (const auto& b : spots) blister(Spine, {b[0], b[1], b[2]}, b[3]);
    blister(Head, {.05f, 1.855f, .04f}, .050f);
    blister(Head, {-.07f, 1.825f, -.01f}, .042f);
    blister(ArmL, {.36f, 1.32f, .02f}, .055f);
    blister(ArmR, {-.345f, 1.42f, -.02f}, .060f);
    return {std::move(z), {}};
}
inline Frames burst(float size, int count = 9) {
    Frames frames;
    for (int k = 0; k < count; ++k) { // Schleim spritzt, die Wolke steigt und wird dünn
        const float t = float(k + 1) / float(count), out = size * (1.f - (1.f - t) * (1.f - t));
        Kit m;
        for (int i = 0; i < 12; ++i) {
            const float a = .5236f * float(i) + .3f * std::sin(2.3f * float(i)), far = out * (.45f + .2f * std::sin(5.1f * float(i))), r = (.55f + .15f * std::sin(3.7f * float(i))) * (1.15f - t) * size * .32f;
            m.add(kit::ball({far * std::cos(a), .35f + 1.5f * t * (.6f + .4f * std::sin(4.4f * float(i))), far * std::sin(a)}, {r, r * .8f, r}), i % 3 ? Vec3{.42f, .62f, .16f} : boil);
        }
        for (int i = 0; i < 10; ++i) {
            const float a = .6283f * float(i) + .2f, far = out * .95f;
            m.add(kit::ball({far * std::cos(a), std::max(.05f, 1.9f * 4.f * t * (1.f - t) * (.5f + .05f * float(i))), far * std::sin(a)}, .13f * (1.2f - t)), boil);
        }
        frames.push_back(m.build().mesh);
    }
    return frames;
}

// ---- Ritter: Topfhelm, Platten, Schild und Schwert ----
inline Body knight() {
    using namespace zombie;
    auto z = zombie::sculpt();
    z.add(sc::capsule({0, 1.10f, .01f}, {0, 1.37f, .01f}, .175f, .205f), steel, Spine, .02f);
    z.add(sc::capsule({0, .97f, .01f}, {0, .66f, .02f}, .165f, .20f), tabard, Hips);
    for (const float s : {1.f, -1.f}) {
        z.add(sc::capsule({s * .30f, 1.36f, 0}, {s * .335f, 1.14f, 0}, .085f, .07f), steel, s > 0 ? ArmL : ArmR, .02f);
        z.add(sc::capsule({s * .335f, 1.10f, 0}, {s * .355f, .86f, 0}, .068f, .058f), steel, s > 0 ? ForeL : ForeR, .01f);
        z.add(sc::capsule({s * .12f, .86f, 0}, {s * .13f, .52f, 0}, .105f, .085f), steel, s > 0 ? LegL : LegR, .02f);
        z.add(sc::capsule({s * .13f, .47f, 0}, {s * .14f, .12f, 0}, .085f, .075f), steel, s > 0 ? ShinL : ShinR, .02f);
    }
    Gear helm{Head, {}}, armour{Spine, {}}, belt{Hips, {}}, sword{ForeR, {}}, shield{ForeL, {}};
    helm.part.cylinder({0, 1.55f, .055f}, {0, 1.86f, .045f}, .17f, .175f, 12, steel, true);
    helm.part.cylinder({0, 1.86f, .045f}, {0, 1.92f, .04f}, .175f, .10f, 12, steel, true);
    helm.part.box({0, 1.745f, .222f}, {.125f, .018f, .012f}, zombie::eye); // glühender Sehschlitz
    helm.part.box({0, 1.70f, .232f}, {.018f, .13f, .012f}, yellow);
    helm.part.cylinder({0, 1.90f, .06f}, {0, 2.10f, -.05f}, .035f, .07f, 6, tabard, true); // Helmbusch
    helm.part.cylinder({0, 2.10f, -.05f}, {0, 2.02f, -.24f}, .07f, .02f, 6, tabard, true);
    Kit plates;
    for (const float s : {1.f, -1.f}) plates.add(kit::ball({s * .29f, 1.47f, 0}, {.155f, .11f, .15f}), steel);
    armour.part.append(plates.build().mesh);
    belt.part.cylinder({0, .975f, .01f}, {0, 1.03f, .01f}, .225f, .22f, 10, zombie::leather, true);
    // Die Arme hängen beim Modellieren; quer in der Faust zeigt die Klinge später nach oben vorn.
    sword.part.box({-.36f, .75f, .56f}, {.012f, .04f, .47f}, steel);
    sword.part.box({-.36f, .75f, .09f}, {.022f, .14f, .025f}, yellow);
    sword.part.box({-.36f, .75f, -.03f}, {.02f, .025f, .10f}, wood);
    // Schild außen am Unterarm: Wappenform, rot mit gelbem Kreuz
    const float x = .435f;
    const Vec3 top0{x, 1.22f, -.22f}, top1{x, 1.22f, .26f}, mid0{x, .88f, -.20f}, mid1{x, .88f, .24f}, tip{x, .60f, .02f};
    for (const float d : {0.f, .035f}) {
        const Vec3 o{d, 0, 0}, inner{x + .0175f, .9f, .02f};
        shield.part.quadOut(top0 + o, top1 + o, mid1 + o, mid0 + o, tabard, inner);
        shield.part.quadOut(mid0 + o, mid1 + o, tip + o, tip + o, tabard, inner);
    }
    shield.part.box({x + .04f, .95f, .02f}, {.008f, .26f, .03f}, yellow);
    shield.part.box({x + .04f, 1.05f, .02f}, {.008f, .03f, .20f}, yellow);
    return {std::move(z), {helm, armour, belt, sword, shield}};
}

// ---- Farben ----
inline Vec3 clothPaint(const Vec3& p, const Vec3& colour) { return zombie::paint(p, colour); }
inline Vec3 palePaint(const Vec3& p, const Vec3& colour) { // Mönch und Magd: graue Haut
    if (!same(colour, zombie::skin)) return colour;
    return same(zombie::paint(p, colour), zombie::blotch) ? Vec3{.48f, .53f, .44f} : Vec3{.56f, .62f, .52f};
}
inline Vec3 plaguePaint(const Vec3& p, const Vec3& colour) {
    if (same(colour, zombie::skin)) return same(zombie::paint(p, colour), zombie::blotch) ? Vec3{.56f, .57f, .28f} : sick;
    if (same(colour, zombie::shirt)) return {.30f, .24f, .20f};
    if (same(colour, zombie::eye)) return boil;
    return colour;
}

/// Gang, Sterben und Angriff eines Körpers; geformt wird er nur einmal.
struct Set { Frames walk, die, attack, farWalk, farDie, farAttack; std::array<std::vector<fuhgame::project::ModelSocket>, 3> sockets{}; }; ///< sockets: wo sie etwas tragen kann, worn.hpp
inline void grow(Set& set, float scale) { ///< Netze und Haltepunkte
    if (scale == 1.f) return;
    for (auto* frames : {&set.walk, &set.die, &set.attack, &set.farWalk, &set.farDie, &set.farAttack})
        for (auto& mesh : *frames)
            for (std::size_t v = 0; v + 10 < mesh.vertices.size(); v += fuhgl::render::MeshData::kFloatsPerVertex)
                for (std::size_t k = 0; k < 3; ++k) mesh.vertices[v + k] *= scale;
    for (auto& clip : set.sockets)
        for (auto& socket : clip) {
            for (float& size : socket.size) size *= scale;
            for (auto& place : socket.frames) for (float& at : place.at) at *= scale;
        }
}
inline Set animate(const Body& body, Paint paint, float scale = 1.f, Poses walk = zombie::walk, Poses die = zombie::die, Poses attack = zombie::attack) {
    const auto whole = [&](bool far) {
        auto model = far ? lighten(body.flesh.build(zombie::farVoxel, paint), zombie::farTolerance, true) : lighten(body.flesh.build(zombie::voxel, paint), zombie::tolerance, true);
        fuhgl::render::ReduceOptions rough;
        rough.tolerance = .02f;
        for (const auto& gear : body.gear) {
            const auto part = far ? fuhgl::render::reduceMesh(gear.part.data, rough) : gear.part.data;
            sc::append(model.mesh, part);
            for (std::size_t v = 0; v < part.vertexCount(); ++v) {
                model.joints.insert(model.joints.end(), {decltype(model.joints)::value_type(gear.joint), 0, 0, 0});
                model.weights.insert(model.weights.end(), {1.f, 0.f, 0.f, 0.f});
            }
        }
        return model;
    };
    const auto model = whole(false), far = whole(true);
    Set set{zombie::posed(model, 14, walk, 14.f), zombie::posed(model, 10, die, 9.f), zombie::posed(model, 10, attack, 9.f),
            zombie::posed(far, 14, walk, 14.f), zombie::posed(far, 10, die, 9.f), zombie::posed(far, 10, attack, 9.f)};
    const auto places = worn::measured(model);
    set.sockets = {worn::sockets(places, 14, walk, 14.f), worn::sockets(places, 10, die, 9.f), worn::sockets(places, 10, attack, 9.f)};
    grow(set, scale);
    return set;
}

/// Alle Modelle dieser Datei, je Figur "<name>", "<name>-death" und "<name>-attack".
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
    add("zombie-farmer", animate(farmer(), clothPaint), 1.1f);
    add("zombie-monk", animate(monk(), palePaint), 1.1f);
    add("zombie-maid", animate(maid(), palePaint, .96f), 1.05f);
    add("zombie-guard", animate(guard(), clothPaint, 1.03f, enemy_motion::guardWalk, zombie::die, enemy_motion::guardStrike), 1.1f);
    add("crawler", animate(crawler(), clothPaint, 1.05f, crawl, crawlDie, crawlAttack), .9f);
    add("plague", animate(plague(), plaguePaint, 1.12f, enemy_motion::plagueWalk, zombie::die, enemy_motion::plagueStrike), 1.0f);
    const auto rider = animate(knight(), clothPaint, 1.15f, enemy_motion::knightWalk, zombie::die, enemy_motion::knightStrike);
    add("knight", rider, 1.2f);
    // Der Gruftherr (crypt.hpp): derselbe Ritter, größer und in schwarzem Eisen.
    auto lord = rider;
    grow(lord, 1.25f);
    for (auto* frames : {&lord.walk, &lord.die, &lord.attack, &lord.farWalk, &lord.farDie, &lord.farAttack})
        for (auto& mesh : *frames)
            for (std::size_t v = 0; v + 10 < mesh.vertices.size(); v += fuhgl::render::MeshData::kFloatsPerVertex) {
                float* colour = &mesh.vertices[v + 6];
                if (same({colour[0], colour[1], colour[2]}, steel)) colour[0] = .24f, colour[1] = .25f, colour[2] = .28f;
            }
    add("crypt-lord", std::move(lord), 1.5f);
    all.push_back(Model{"plague-hit", burst(3.2f), 0.f});
    all.push_back(Model{"hero-mist", burst(4.f), 0.f});
    all.push_back(Model{"hero-net", burst(2.f), 0.f});
    return all;
}

} // namespace towerdefense::undead
