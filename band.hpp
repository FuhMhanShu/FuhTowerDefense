// Totenkapelle aus Markneukirchen: Geiger, Trommler, Tubist und Kapellmeister. Körper und Gang vom Zombie (undead.hpp),
// die Instrumente sind einfache Körper am Gelenk und absichtlich zu groß, damit man sie von oben erkennt.
// Über den Spielenden steigen Noten auf; sie stecken in den Bildern des Laufs und kosten keine eigenen Modelle.
#pragma once

#include "undead.hpp"

#include <string>
#include <vector>

namespace towerdefense::band {

using undead::Body;
using undead::Frames;
using undead::Gear;
using undead::Vec3;
using undead::same;
using fuhglgraphics::procedural::MeshBuilder;
namespace sc = fuhgl::render::sculpt;

const Vec3 varnish{.72f, .30f, .08f}, ebony{.07f, .05f, .05f}, string{.88f, .84f, .74f}, brassy{.95f, .70f, .20f}, brassDark{.55f, .34f, .08f}, coat{.12f, .20f, .48f}, green{.16f, .36f, .20f},
    red{.78f, .13f, .10f}, white{.92f, .90f, .84f}, black{.09f, .09f, .12f}, ghost{.45f, .95f, 1.f}, glow{1.f, .84f, .30f};

/// Ein Kasten von a nach b, `side` quer, `up` hoch.
inline void bar(MeshBuilder& to, const Vec3& a, const Vec3& b, float radius, const Vec3& colour, int sides = 5) { to.cylinder(a, b, radius, radius, sides, colour, true); }

/// Geige von der Schulter (`from`) nach vorn (`to`): zwei Bäuche mit Taille, Griffbrett, Schnecke.
inline void violin(MeshBuilder& m, const Vec3& from, const Vec3& to, float size) {
    using namespace fuhgl::math;
    const Vec3 way = normalize(to - from), side = normalize(cross(Vec3{0, 1, 0}, way)), up = cross(way, side);
    const auto at = [&](float along, float out, float high) { return from + way * (along * size) + side * (out * size) + up * (high * size); };
    const float outline[][2] = {{0, .05f}, {.03f, .13f}, {.10f, .155f}, {.17f, .135f}, {.22f, .09f}, {.28f, .09f}, {.33f, .115f}, {.39f, .12f}, {.45f, .09f}, {.48f, .03f}};
    for (std::size_t i = 0; i + 1 < std::size(outline); ++i) {
        const auto& p = outline[i];
        const auto& q = outline[i + 1];
        const Vec3 middle = at(.24f, 0, 0);
        for (const float high : {-.035f, .035f}) m.quadOut(at(p[0], -p[1], high), at(p[0], p[1], high), at(q[0], q[1], high), at(q[0], -q[1], high), varnish, middle);
        for (const float s : {-1.f, 1.f}) m.quadOut(at(p[0], s * p[1], -.035f), at(p[0], s * p[1], .035f), at(q[0], s * q[1], .035f), at(q[0], s * q[1], -.035f), varnish * .7f, middle);
    }
    bar(m, at(.26f, 0, .055f), at(.74f, 0, .05f), .022f * size, ebony, 4);
    bar(m, at(.05f, 0, .05f), at(.17f, 0, .055f), .03f * size, ebony, 4);
    bar(m, at(.10f, 0, .065f), at(.72f, 0, .075f), .009f * size, string, 3);
    bar(m, at(.74f, 0, .03f), at(.82f, 0, -.01f), .035f * size, varnish, 6);
    for (const float s : {-1.f, 1.f}) bar(m, at(.75f, s * .015f, .03f), at(.75f, s * .09f, .03f), .012f * size, ebony, 4);
    for (const float s : {-1.f, 1.f}) bar(m, at(.20f, s * .055f, .037f), at(.29f, s * .05f, .037f), .008f * size, ebony, 3); // f-Löcher
}

/// Achtelnote: Kopf, Hals, Fähnchen; steht zur Kamera schräg von oben.
inline void note(MeshBuilder& m, const Vec3& at, float size, const Vec3& colour, bool pair) {
    const auto head = [&](float x) {
        m.box(at + Vec3{x * size, 0, 0}, {.085f * size, .06f * size, .05f * size}, colour);
        m.box(at + Vec3{(x + .07f) * size, .20f * size, 0}, {.017f * size, .20f * size, .02f * size}, colour);
    };
    head(0);
    if (pair) { head(.26f); m.box(at + Vec3{.20f * size, .39f * size, 0}, {.15f * size, .035f * size, .02f * size}, colour); }
    else m.box(at + Vec3{.13f * size, .35f * size, 0}, {.06f * size, .04f * size, .02f * size}, colour);
}
/// Drei Noten steigen je Durchlauf auf, wachsen und verschwinden.
inline void sing(Frames& frames, const Vec3& from, float high, const Vec3& colour, float size) {
    for (std::size_t k = 0; k < frames.size(); ++k) {
        MeshBuilder notes;
        for (int n = 0; n < 3; ++n) {
            float t = float(k) / float(frames.size()) + float(n) / 3.f;
            t -= std::floor(t);
            const float turn = 2.1f * float(n) + 3.f * t, grow = std::min({1.f, 4.f * t, 3.f * (1.f - t)});
            if (grow > .05f) note(notes, from + Vec3{(.18f + .30f * t) * std::cos(turn), high * t, (.18f + .30f * t) * std::sin(turn)}, size * grow, n == 1 ? white : colour, n == 0);
        }
        sc::append(frames[k], notes.data);
    }
}

inline void uniform(sc::Sculpt& z, const Vec3& colour, const Vec3& trim) {
    using namespace zombie;
    z.add(sc::capsule({0, 1.08f, 0}, {0, 1.36f, 0}, .165f, .185f), colour, Spine, .03f);
    z.add(sc::capsule({0, 1.0f, 0}, {0, .74f, 0}, .17f, .20f), colour, Hips, .02f);
    for (const float s : {1.f, -1.f}) {
        z.add(sc::capsule({s * .24f, 1.43f, 0}, {s * .325f, 1.15f, 0}, .095f, .075f), colour, s > 0 ? ArmL : ArmR, .02f);
        z.add(sc::capsule({s * .335f, 1.11f, 0}, {s * .35f, .92f, 0}, .066f, .060f), colour, s > 0 ? ForeL : ForeR, .01f);
        z.add(sc::ball({s * .27f, 1.475f, 0}, {.12f, .05f, .11f}), trim, Spine); // Schulterstücke
    }
}
inline Gear buttons(const Vec3& colour) {
    Gear g{zombie::Spine, {}};
    for (int i = 0; i < 4; ++i)
        for (const float s : {1.f, -1.f}) g.part.box({s * .055f, 1.12f + .08f * float(i), .20f}, {.018f, .018f, .012f}, colour);
    return g;
}
/// Tschako mit Federbusch.
inline Gear shako(const Vec3& colour, const Vec3& plume) {
    Gear g{zombie::Head, {}};
    g.part.cylinder({0, 1.79f, .03f}, {0, 2.03f, .02f}, .150f, .175f, 12, colour, true);
    g.part.cylinder({0, 1.79f, .03f}, {0, 1.835f, .03f}, .162f, .160f, 12, brassy, false);
    g.part.box({0, 1.93f, .185f}, {.05f, .05f, .012f}, brassy);
    g.part.box({0, 1.79f, .20f}, {.11f, .012f, .06f}, ebony);
    g.part.cylinder({0, 2.0f, .13f}, {0, 2.30f, .10f}, .03f, .065f, 6, plume, true);
    return g;
}

// ---- Geiger ----
inline Body fiddler() {
    using namespace zombie;
    auto z = zombie::sculpt();
    z.add(sc::capsule({0, 1.08f, 0}, {0, 1.36f, 0}, .16f, .18f), green, Spine, .03f);
    z.add(sc::capsule({0, 1.0f, -.02f}, {0, .62f, -.06f}, .165f, .22f), green, Hips, .02f); // Rockschöße
    for (const float s : {1.f, -1.f}) z.add(sc::capsule({s * .24f, 1.42f, 0}, {s * .325f, 1.16f, 0}, .10f, .09f), undead::linen, s > 0 ? ArmL : ArmR, .02f);
    Gear hat{Head, {}}, fiddle{Spine, {}}, bow{ForeR, {}};
    hat.part.cylinder({0, 1.80f, .03f}, {0, 1.83f, .03f}, .29f, .27f, 12, green, true);
    hat.part.cylinder({0, 1.83f, .03f}, {0, 1.98f, 0}, .16f, .10f, 10, green, true);
    hat.part.cylinder({0, 1.83f, .03f}, {0, 1.865f, .03f}, .166f, .160f, 10, brassy, false);
    hat.part.cylinder({.14f, 1.86f, -.02f}, {.24f, 2.24f, -.20f}, .045f, .008f, 4, red, true); // Feder
    violin(fiddle.part, {.05f, 1.55f, .17f}, {.36f, 1.50f, .86f}, 1.25f);
    bar(bow.part, {-.42f, .70f, .03f}, {.50f, .70f, .03f}, .014f, undead::wood, 4);
    bow.part.box({.04f, .675f, .03f}, {.44f, .006f, .012f}, white);
    bow.part.box({-.40f, .685f, .03f}, {.03f, .025f, .018f}, ebony);
    return {std::move(z), {hat, buttons(brassy), fiddle, bow}};
}
// ---- Trommler ----
inline Body drummer() {
    using namespace zombie;
    auto z = zombie::sculpt();
    uniform(z, red, brassy);
    Gear drum{Hips, {}}, strap{Spine, {}}, left{ForeL, {}}, right{ForeR, {}};
    const Vec3 low{.02f, .80f, .47f}, top{.02f, 1.13f, .43f};
    drum.part.cylinder(low, top, .30f, .30f, 14, coat, false);
    drum.part.cylinder(top, top + Vec3{0, .035f, 0}, .315f, .305f, 14, brassy, false);
    drum.part.cylinder(top + Vec3{0, .02f, 0}, top + Vec3{0, .03f, 0}, .295f, .295f, 14, white, true);
    drum.part.cylinder(low - Vec3{0, .035f, 0}, low, .305f, .315f, 14, brassy, true);
    for (int i = 0; i < 8; ++i) { // Spannschnüre im Zickzack
        const float a = .7853982f * float(i), b = a + .3926991f;
        bar(drum.part, low + Vec3{.31f * std::cos(a), .01f, .31f * std::sin(a)}, top + Vec3{.31f * std::cos(b), 0, .31f * std::sin(b)}, .011f, white, 3);
        bar(drum.part, top + Vec3{.31f * std::cos(b), 0, .31f * std::sin(b)}, low + Vec3{.31f * std::cos(a + .7853982f), .01f, .31f * std::sin(a + .7853982f)}, .011f, white, 3);
    }
    strap.part.box({0, 1.27f, .195f}, {.035f, .17f, .012f}, white);
    for (auto* stick : {&left, &right}) {
        const float s = stick == &left ? 1.f : -1.f;
        bar(stick->part, {s * .36f, .70f, -.06f}, {s * .30f, .66f, .42f}, .016f, undead::straw, 4);
        stick->part.box({s * .297f, .658f, .44f}, {.03f, .03f, .035f}, undead::wood);
    }
    return {std::move(z), {shako(black, white), buttons(brassy), drum, strap, left, right}};
}
// ---- Tubist: dick, mit einer Tuba über der Schulter ----
inline Body tubist() {
    using namespace zombie;
    auto z = zombie::sculpt();
    z.add(sc::ball({0, 1.13f, .07f}, {.29f, .28f, .27f}), coat, Spine, .05f);
    uniform(z, coat, brassy);
    Gear tuba{Spine, {}};
    auto& t = tuba.part;
    const auto pipe = [&](const Vec3& a, const Vec3& b, float ra, float rb, int n = 8) { t.cylinder(a, b, ra, rb, n, brassy, true); };
    // Schleife vor dem Bauch, Schallbecher schräg nach vorn oben
    const Vec3 middle{.12f, 1.22f, .40f};
    for (int i = 0; i < 10; ++i) {
        const float a = .6283185f * float(i), b = a + .6283185f;
        const auto at = [&](float w) { return middle + Vec3{.20f * std::cos(w), .30f * std::sin(w), .05f * std::cos(2.f * w)}; };
        pipe(at(a), at(b), .055f + .004f * float(i % 5), .055f + .004f * float((i + 1) % 5), 6);
    }
    pipe({.30f, 1.20f, .38f}, {.30f, 1.62f, .40f}, .08f, .11f);
    t.cylinder({.30f, 1.62f, .40f}, {.31f, 1.90f, .48f}, .11f, .20f, 12, brassy, false);
    t.cylinder({.31f, 1.90f, .48f}, {.32f, 2.02f, .55f}, .20f, .38f, 14, brassy, false);
    t.cylinder({.315f, 1.955f, .515f}, {.32f, 2.015f, .548f}, .30f, .365f, 14, brassDark, true); // Inneres des Bechers
    pipe({0, 1.645f, .22f}, {.04f, 1.50f, .40f}, .035f, .03f, 6);
    pipe({.04f, 1.50f, .40f}, {.10f, 1.36f, .42f}, .03f, .03f, 6);
    for (int i = 0; i < 3; ++i) pipe({.05f + .07f * float(i), 1.18f, .47f}, {.05f + .07f * float(i), 1.40f, .47f}, .026f, .026f, 6);
    return {std::move(z), {shako(coat, red), buttons(brassy), tuba}};
}
// ---- Kapellmeister ----
inline Body maestro() {
    using namespace zombie;
    auto z = zombie::sculpt();
    uniform(z, black, brassy);
    for (const float s : {1.f, -1.f}) z.add(sc::capsule({s * .10f, .98f, -.13f}, {s * .13f, .28f, -.24f}, .10f, .05f), black, Hips, .02f); // Frack
    z.add(sc::capsule({0, 1.32f, .155f}, {0, 1.10f, .165f}, .075f, .045f), white, Spine);
    for (int i = 0; i < 9; ++i) { // wilde weiße Mähne
        const float a = -.35f + .48f * float(i), x = std::cos(a), y = std::sin(a);
        z.add(sc::capsule({.10f * x, 1.76f, .02f - .10f * std::fabs(y)}, {.27f * x, 1.84f - .13f * float(i % 3), -.04f - .22f * std::fabs(y)}, .055f, .018f), white, Head, .02f);
    }
    Gear hat{Head, {}}, baton{ForeR, {}}, sash{Spine, {}}, collar{Spine, {}};
    hat.part.cylinder({0, 1.83f, .02f}, {0, 1.86f, .02f}, .29f, .28f, 14, black, true);
    hat.part.cylinder({0, 1.86f, .02f}, {0, 2.26f, -.02f}, .165f, .19f, 12, black, true);
    hat.part.cylinder({0, 1.86f, .02f}, {0, 1.93f, .015f}, .172f, .174f, 12, red, false);
    bar(baton.part, {-.36f, .72f, -.05f}, {-.36f, .66f, .62f}, .016f, white, 4);
    baton.part.box({-.36f, .725f, -.07f}, {.035f, .035f, .05f}, varnish);
    baton.part.box({-.36f, .655f, .64f}, {.045f, .045f, .045f}, glow); // die Spitze leuchtet
    bar(sash.part, {-.20f, 1.44f, .15f}, {.17f, 1.04f, .20f}, .05f, red, 4);
    collar.part.box({0, 1.475f, .135f}, {.09f, .035f, .02f}, red);
    return {std::move(z), {hat, buttons(brassy), baton, sash, collar}};
}

// ---- Bewegungen: Beine vom Schlurfgang, Arme spielen ----
inline fuhgl::math::Quat turn(float x, float y = 0.f, float z = 0.f) {
    using fuhgl::math::fromAxisAngle;
    return fromAxisAngle(z, {0, 0, 1}) * fromAxisAngle(y, {0, 1, 0}) * fromAxisAngle(x, {1, 0, 0});
}
inline std::vector<sc::JointPose> fiddle(float ph) {
    using namespace zombie;
    auto p = zombie::walk(ph);
    const float w = 6.2831853f * ph, stroke = std::sin(2.f * w);
    p[Spine].rotation = turn(.06f, .10f * std::sin(w), .05f * std::sin(w));
    p[Head].rotation = turn(.05f, .25f, -.30f + .06f * std::sin(w)); // Kinn auf der Geige
    p[ArmL].rotation = turn(-1.25f, .10f, -.10f);
    p[ForeL].rotation = turn(-.55f + .08f * std::sin(3.f * w));
    p[ArmR].rotation = turn(-1.15f - .12f * stroke, .30f * stroke, .12f + .16f * stroke);
    p[ForeR].rotation = turn(-1.10f + .22f * stroke);
    return p;
}
inline std::vector<sc::JointPose> beat(float ph) {
    using namespace zombie;
    auto p = zombie::walk(ph);
    const float w = 6.2831853f * ph, l = std::max(0.f, std::sin(2.f * w)), r = std::max(0.f, -std::sin(2.f * w));
    p[Spine].rotation = turn(-.04f, .06f * std::sin(w));
    p[Head].rotation = turn(-.05f + .10f * std::sin(2.f * w), 0, .10f * std::sin(w));
    p[ArmL].rotation = turn(-.55f - 1.05f * l, 0, -.10f);
    p[ForeL].rotation = turn(-.95f - .55f * l);
    p[ArmR].rotation = turn(-.55f - 1.05f * r, 0, .10f);
    p[ForeR].rotation = turn(-.95f - .55f * r);
    return p;
}
inline std::vector<sc::JointPose> blow(float ph) {
    using namespace zombie;
    auto p = zombie::walk(ph);
    const float w = 6.2831853f * ph;
    p[Spine].rotation = turn(-.10f, .08f * std::sin(w));
    p[Head].rotation = turn(.08f);
    p[ArmL].rotation = turn(-.80f, 0, .12f);
    p[ForeL].rotation = turn(-1.05f);
    p[ArmR].rotation = turn(-.95f, 0, -.22f);
    p[ForeR].rotation = turn(-.95f + .10f * std::sin(4.f * w));
    return p;
}
/// Ein Stoß in die Tuba: Bei 0 fliegt der Ton los, danach Luft holen und zurücklehnen.
inline std::vector<sc::JointPose> blast(float ph) {
    using namespace zombie;
    auto p = blow(0.f);
    const float out = std::max(0.f, 1.f - ph / .35f), in = ph > .4f ? std::sin((ph - .4f) / .6f * 3.1415927f * .5f) : 0.f;
    p[Spine].rotation = turn(-.10f + .42f * out - .34f * in);
    p[Hips].offset = {0, -.02f - .05f * out, 0};
    p[LegL].rotation = turn(-.30f * out - .12f);
    p[LegR].rotation = turn(.18f);
    p[ShinL].rotation = turn(.35f * out + .10f);
    p[ShinR].rotation = turn(.10f);
    return p;
}
inline std::vector<sc::JointPose> conduct(float ph) { // vier Schläge: ab, innen, außen, auf
    using namespace zombie;
    auto p = zombie::walk(ph);
    const float w = 6.2831853f * ph, up = std::sin(2.f * w), out = std::sin(w);
    p[Spine].rotation = turn(-.02f + .08f * up, .14f * out);
    p[Head].rotation = turn(-.12f + .12f * up, .2f * out);
    p[ArmR].rotation = turn(-1.75f - .55f * up, 0, -.25f - .30f * out);
    p[ForeR].rotation = turn(-.55f - .35f * up);
    p[ArmL].rotation = turn(-1.55f + .45f * up, 0, .25f - .25f * out);
    p[ForeL].rotation = turn(-.75f + .25f * up);
    return p;
}

inline Vec3 paint(const Vec3& p, const Vec3& colour) { return undead::palePaint(p, colour); }

/// Schall: Ringe, die nach vorn wachsen, mit einer Note darin. Fliegt mit der Spitze nach -Z.
inline Frames sound() {
    Frames frames;
    for (int k = 0; k < 6; ++k) {
        MeshBuilder m;
        for (int ring = 0; ring < 3; ++ring) {
            const float t = (float(k) / 6.f + float(ring)) / 3.f, r = .18f + .50f * t, z = -.55f + 1.1f * t;
            for (int i = 0; i < 10; ++i) {
                const float a = .6283185f * float(i), b = a + .6283185f;
                bar(m, {r * std::cos(a), r * std::sin(a), z}, {r * std::cos(b), r * std::sin(b), z}, .035f * (1.2f - t), ring == 0 ? glow : brassy, 4);
            }
        }
        note(m, {-.10f, -.10f, -.3f}, 1.1f, white, true);
        frames.push_back(m.data);
    }
    return frames;
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::runtime::Model;
    std::vector<Model> all;
    const auto add = [&](const std::string& name, undead::Set set, float stride, float scale, const Vec3& tint) {
        sing(set.walk, {0, 2.15f * scale, 0}, 1.15f, tint, 1.25f * scale);
        sing(set.attack, {0, 2.15f * scale, 0}, 1.15f, tint, 1.25f * scale);
        all.push_back(Model{name, std::move(set.walk), stride});
        all.push_back(Model{name + "-death", std::move(set.die), 0.f});
        all.push_back(Model{name + "-attack", std::move(set.attack), 0.f});
    };
    add("fiddler", undead::animate(fiddler(), paint, 1.06f, fiddle, zombie::die, fiddle), 1.1f, 1.06f, ghost);
    add("drummer", undead::animate(drummer(), paint, 1.08f, beat, zombie::die, beat), 1.1f, 1.08f, Vec3{1.f, .45f, .25f});
    add("tubist", undead::animate(tubist(), paint, 1.16f, blow, zombie::die, blast), 1.1f, 1.16f, glow);
    add("maestro", undead::animate(maestro(), paint, 1.5f, conduct, zombie::die, conduct), 1.6f, 1.5f, glow);
    all.push_back(Model{"sound-shot", sound(), 0.f});
    return all;
}

} // namespace towerdefense::band
