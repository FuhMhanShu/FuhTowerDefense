// Darsteller der Zwischenszenen (scenes/*.cinematic.json): Nachbarn von heute, Vogt Heinrich und die Ahnin. Nur Kulisse, niemand kämpft.
// Ein Baukasten: dasselbe Skelett wie Wilma, dazu Haare, Kleidung und Kleinkram je Person. Blick nach -Z.
#pragma once

#include "folk.hpp"

namespace towerdefense::cast {

using fuhgl::math::Vec3;
namespace sc = fuhgl::render::sculpt;
using Poses = std::vector<sc::JointPose>;

enum class Hair { Bob, Ponytail, Grey, Dark, Veil };
struct Look {
    Hair hair = Hair::Dark;
    Vec3 hairColour, top, legs, shoes, skin;
    float skirt = 0.f;                  ///< Saumhöhe eines langen Kleides oder Mantels; 0 = Hose
    bool slim = true, beard = false, hood = false, bib = false, cap = false, tabard = false, cape = false, lady = false;
    bool kerchief = false, apron = false, hat = false, mask = false, basket = false;
    Vec3 linen{.88f, .87f, .84f};       ///< Farbe des Kopftuchs
};

inline held::Body person(const Look& look) {
    using namespace held;
    sc::Sculpt z;
    const float wide = look.slim ? .88f : 1.f;
    z.add(sc::ball({0, .94f, 0}, {.158f, .11f, .12f}), look.skirt > 0.f ? look.top : look.legs, Hips);
    z.add(sc::capsule({0, 1.02f, 0}, {0, 1.20f, .01f}, (look.lady ? .100f : .125f) * wide, (look.lady ? .128f : .15f) * wide), look.top, Spine, .05f);
    z.add(sc::ball({0, 1.31f, .01f}, {.195f * wide, .17f, look.slim ? .135f : .15f}), look.top, Spine, .05f);
    if (look.lady) { // weichere Hüfte und Brust, schmale Taille
        z.add(sc::ball({0, .93f, -.01f}, {.178f, .105f, .135f}), look.skirt > 0.f ? look.top : look.legs, Hips, .03f);
        for (const float s : {-1.f, 1.f}) z.add(sc::ball({s * .062f, 1.30f, .095f}, {.070f, .070f, .062f}), look.top, Spine, .04f);
    }
    if (!look.slim) z.add(sc::ball({0, 1.10f, .06f}, {.165f, .15f, .14f}), look.top, Spine, .05f); // ein Bäuchlein
    z.add(sc::capsule({-.165f * wide, 1.43f, 0}, {.165f * wide, 1.43f, 0}, .078f, .078f), look.top, Spine, .05f);
    if (look.skirt > 0.f) skirt(z, look.top, look.skirt, .25f);
    z.add(sc::capsule({0, 1.46f, .02f}, {0, 1.60f, .045f}, .055f, .053f), look.skin, Spine, .02f);
    z.add(sc::ball({0, 1.735f, .05f}, {.110f, .135f, .120f}), look.skin, Head, .01f);
    z.add(sc::capsule({0, 1.67f, .08f}, {0, 1.635f, .112f}, .078f, .053f), look.skin, Head, .03f);
    z.add(sc::capsule({0, 1.73f, .163f}, {0, 1.695f, .186f}, .012f, .019f), look.skin, Head, .012f);
    const Vec3 locks = look.hairColour;
    switch (look.hair) {
        case Hair::Bob:
            z.add(sc::ball({0, 1.785f, .005f}, {.137f, .118f, .140f}), locks, Head, .01f);
            for (const float s : {-1.f, 1.f}) z.add(sc::capsule({s * .112f, 1.77f, .02f}, {s * .118f, 1.62f, .03f}, .047f, .040f), locks, Head, .02f);
            z.add(sc::capsule({0, 1.76f, -.09f}, {0, 1.61f, -.07f}, .085f, .070f), locks, Head, .03f);
            z.cut(sc::ball({0, 1.72f, .205f}, {.085f, .092f, .080f}), look.skin);
            break;
        case Hair::Ponytail:
            z.add(sc::ball({0, 1.785f, .0f}, {.126f, .112f, .134f}), locks, Head, .01f);
            z.add(sc::capsule({0, 1.83f, -.12f}, {0, 1.77f, -.21f}, .045f, .055f), locks, Head, .02f);
            for (const float s : {-1.f, 1.f}) z.add(sc::capsule({s * .100f, 1.79f, .065f}, {s * .112f, 1.63f, .075f}, .026f, .014f), locks, Head, .012f); // Strähnen vor den Ohren
            z.add(sc::ball({.02f, 1.835f, .075f}, {.095f, .040f, .060f}), locks, Head, .015f);
            z.add(sc::capsule({0, 1.77f, -.21f}, {.02f, 1.50f, -.20f}, .055f, .024f), locks, Head, .02f);
            z.cut(sc::ball({0, 1.725f, .20f}, {.088f, .083f, .075f}), look.skin);
            break;
        case Hair::Grey: // Kranz um die Glatze
            for (const float s : {-1.f, 1.f}) z.add(sc::ball({s * .100f, 1.735f, -.01f}, {.030f, .055f, .075f}), locks, Head, .01f);
            z.add(sc::ball({0, 1.72f, -.075f}, {.100f, .070f, .055f}), locks, Head, .02f);
            break;
        case Hair::Dark:
            z.add(sc::ball({0, 1.78f, .0f}, {.126f, .112f, .132f}), locks, Head, .01f);
            z.add(sc::capsule({0, 1.75f, -.08f}, {0, 1.60f, -.09f}, .085f, .055f), locks, Head, .03f);
            z.cut(sc::ball({0, 1.735f, .20f}, {.088f, .075f, .075f}), look.skin);
            break;
        case Hair::Veil: // langer Schleier, das Gesicht bleibt im Schatten
            z.add(sc::ball({0, 1.79f, .0f}, {.150f, .135f, .155f}), locks, Head, .01f);
            z.add(sc::capsule({0, 1.78f, -.08f}, {0, 1.20f, -.17f}, .13f, .17f), locks, Spine, .06f);
            z.add(sc::capsule({0, 1.20f, -.17f}, {0, .60f, -.24f}, .17f, .22f), locks, Hips, .06f);
            z.cut(sc::ball({0, 1.72f, .21f}, {.090f, .100f, .085f}), look.skin);
            break;
    }
    if (look.kerchief) { // liegt eng am Kopf, der Ansatz der Haare bleibt frei
        const Vec3 linen = look.linen;
        z.add(sc::ball({0, 1.800f, -.018f}, {.138f, .112f, .138f}), linen, Head, .004f);
        z.add(sc::capsule({0, 1.74f, -.105f}, {0, 1.655f, -.135f}, .072f, .036f), linen, Head, .02f);
        z.add(sc::capsule({0, 1.64f, -.145f}, {.03f, 1.50f, -.165f}, .030f, .012f), linen * .9f, Head, .01f);
        z.cut(sc::ball({0, 1.725f, .205f}, {.092f, .090f, .080f}), look.skin);
    }
    if (look.beard) {
        z.add(sc::capsule({-.055f, 1.655f, .125f}, {.055f, 1.655f, .125f}, .035f, .035f), locks, Head, .015f);
        z.add(sc::capsule({0, 1.64f, .135f}, {0, 1.56f, .150f}, .050f, .026f), locks, Head, .02f);
    }
    if (look.hood) { // Kapuze liegt im Nacken, Bauchtasche
        z.add(sc::capsule({-.09f, 1.50f, -.09f}, {.09f, 1.50f, -.09f}, .062f, .062f), look.top * .88f, Spine, .03f);
        z.add(sc::ball({0, 1.10f, .125f}, {.105f, .060f, .030f}), look.top * .88f, Spine, .012f);
    }
    if (look.bib) { // Latzhose: Latz und Träger liegen auf dem Hemd
        z.add(sc::ball({0, 1.10f, .01f}, {.128f, .13f, .125f}), look.legs, Spine, .02f);
        z.add(sc::ball({0, 1.24f, .085f}, {.092f, .125f, .078f}), look.legs, Spine, .015f);
        for (const float s : {-1.f, 1.f}) {
            z.add(sc::capsule({s * .075f, 1.33f, .145f}, {s * .085f, 1.49f, .045f}, .018f, .018f), look.legs, Spine, .008f);
            z.add(sc::capsule({s * .085f, 1.49f, .045f}, {s * .055f, 1.20f, -.125f}, .018f, .020f), look.legs, Spine, .008f);
        }
    }
    if (look.tabard) // Pelzkragen
        for (const float s : {-1.f, 1.f}) z.add(sc::capsule({s * .05f, 1.44f, .125f}, {s * .17f, 1.50f, -.02f}, .048f, .060f), {.42f, .31f, .22f}, Spine, .03f), z.add(sc::capsule({s * .17f, 1.50f, -.02f}, {0, 1.52f, -.10f}, .060f, .055f), {.42f, .31f, .22f}, Spine, .03f);
    if (look.cape)
        for (const auto& [y0, y1, back] : {std::tuple{1.44f, 1.05f, -.15f}, {1.05f, .62f, -.20f}, {.62f, .22f, -.25f}})
            z.add(sc::capsule({0, y0, back + .03f}, {0, y1, back}, .17f, .20f), look.legs, y0 > 1.1f ? Spine : Hips, .05f);
    for (const float s : {1.f, -1.f}) {
        const int a = s > 0 ? ArmL : ArmR, f = s > 0 ? ForeL : ForeR, t = s > 0 ? LegL : LegR, u = s > 0 ? ShinL : ShinR;
        z.add(sc::capsule({s * .212f, 1.43f, 0}, {s * .325f, 1.14f, 0}, .076f * wide, .060f), look.top, a, .035f);
        z.add(sc::capsule({s * .33f, 1.13f, 0}, {s * .35f, .90f, 0}, .057f, .046f), look.top, f, .02f);
        z.add(sc::ball({s * .36f, .80f, .01f}, {.037f, .060f, .048f}), look.skin, f, .02f);
        z.add(sc::capsule({s * .095f, .92f, 0}, {s * .128f, .50f, 0}, .090f, .068f), look.legs, t, .025f);
        z.add(sc::capsule({s * .128f, .50f, 0}, {s * .14f, .10f, 0}, .068f, .054f), look.legs, u, .012f);
        z.add(sc::capsule({s * .14f, .055f, .0f}, {s * .15f, .05f, .13f}, .055f, .050f), look.shoes, u, .025f);
    }
    Gear head{Head, {}}, chest{Spine, {}}, belt{Hips, {}};
    if (look.hair != Hair::Veil) {
        for (const float x : {-.043f, .043f}) {
            npcdetail::eye(head.part, {x, 1.738f, .172f}, {.022f, 0, 0}, {0, .013f, 0}, {0, 0, 1});
            head.part.quadOut({x - .022f, 1.759f, .165f}, {x + .022f, 1.761f, .165f}, {x + .020f, 1.768f, .163f}, {x - .020f, 1.767f, .163f}, locks * .8f, {0, 1.73f, .05f});
        }
        if (!look.beard) head.part.quadOut({-.026f, 1.630f, .171f}, {.026f, 1.630f, .171f}, {.021f, 1.637f, .171f}, {-.021f, 1.637f, .171f}, {.62f, .28f, .24f}, {0, 1.63f, .05f});
    }
    if (look.bib) { // Knöpfe der Träger, Zollstock in der Beintasche
        for (const float s : {-1.f, 1.f}) chest.part.box({s * .072f, 1.335f, .172f}, {.024f, .024f, .014f}, {.85f, .70f, .30f});
        chest.part.box({0, 1.20f, .158f}, {.095f, .060f, .016f}, look.legs * 1.25f);
        belt.part.box({.158f, .80f, .045f}, {.020f, .17f, .034f}, {.90f, .76f, .22f});
    }
    if (look.cap) { // Schirmmütze
        head.part.cylinder({0, 1.815f, .01f}, {0, 1.885f, .0f}, .142f, .115f, 12, {.24f, .30f, .24f}, true);
        head.part.box({0, 1.822f, .165f}, {.17f, .016f, .11f}, {.20f, .25f, .20f});
    }
    if (look.kerchief) { // Kopftuch, im Nacken geknotet
        const Vec3 linen = look.linen;
        head.part.box({0, 1.665f, -.150f}, {.060f, .045f, .045f}, linen * .85f);
    }
    if (look.hat) { // Schlapphut mit Feder
        const Vec3 felt{.20f, .15f, .12f};
        head.part.cylinder({0, 1.812f, .015f}, {0, 1.832f, .005f}, .255f, .250f, 16, felt, true);
        head.part.cylinder({0, 1.832f, .005f}, {0, 1.955f, -.015f}, .142f, .112f, 14, felt * 1.15f, true);
        head.part.cylinder({0, 1.834f, .005f}, {0, 1.862f, .0f}, .147f, .142f, 14, {.52f, .12f, .10f}, true);
        for (int i = 0; i < 4; ++i) head.part.box({.135f + .012f * float(i), 1.87f + .060f * float(i), -.03f - .035f * float(i)}, {.016f, .075f, .060f - .010f * float(i)}, {.90f, .88f, .80f});
    }
    if (look.mask) // Halstuch vor Mund und Nase
        head.part.cylinder({0, 1.575f, .075f}, {0, 1.690f, .060f}, .098f, .134f, 12, {.56f, .14f, .12f}, true);
    if (look.basket) { // Korb mit Kräutern an der linken Hüfte
        belt.part.cylinder({.27f, .84f, .02f}, {.27f, 1.00f, .02f}, .095f, .130f, 12, {.60f, .44f, .24f}, true);
        for (int i = 0; i < 6; ++i) belt.part.box({.27f + .065f * std::cos(1.05f * float(i)), 1.04f + .012f * float(i % 3), .02f + .065f * std::sin(1.05f * float(i))}, {.045f, .085f, .045f}, i % 3 ? Vec3{.28f, .50f, .18f} : Vec3{.66f, .40f, .72f});
    }
    if (look.apron) { // Lederschürze mit Rußflecken, am Gürtel die Zange
        const Vec3 hide{.36f, .22f, .13f};
        chest.part.quadOut({-.105f, 1.02f, .158f}, {.105f, 1.02f, .158f}, {.080f, 1.38f, .176f}, {-.080f, 1.38f, .176f}, hide, {0, 1.2f, 0});
        belt.part.quadOut({-.150f, 1.03f, .158f}, {.150f, 1.03f, .158f}, {.185f, .46f, .292f}, {-.185f, .46f, .292f}, hide, {0, .8f, 0});
        belt.part.quadOut({-.060f, .80f, .214f}, {.050f, .78f, .219f}, {.070f, .66f, .248f}, {-.050f, .67f, .246f}, hide * .45f, {0, .7f, 0});
        belt.part.cylinder({0, .99f, 0}, {0, 1.03f, 0}, .188f, .182f, 10, hide * .7f, true);
        belt.part.box({.195f, .84f, .03f}, {.022f, .32f, .035f}, {.30f, .31f, .34f});
    }
    if (look.tabard) { // zerstoßener Wappenrock: ein goldener Streifen, kein Zeichen, das später verraten könnte
        const Vec3 gold{.72f, .55f, .18f};
        chest.part.quadOut({-.095f, 1.03f, .150f}, {-.035f, 1.03f, .156f}, {-.030f, 1.40f, .160f}, {-.085f, 1.42f, .150f}, gold, {0, 1.2f, 0});
        belt.part.quadOut({-.13f, .98f, .175f}, {.13f, .98f, .175f}, {.15f, .52f, .30f}, {-.11f, .58f, .30f}, {.10f, .09f, .10f}, {0, .8f, 0});
        belt.part.cylinder({0, .985f, 0}, {0, 1.03f, 0}, .195f, .19f, 10, {.32f, .20f, .12f}, true);
        belt.part.box({.19f, .78f, -.02f}, {.035f, .52f, .07f}, {.22f, .15f, .10f}); // leere Schwertscheide
    }
    return {std::move(z), {head, chest, belt}};
}

/// Reden: ruhiger Stand, eine Hand zeigt, der Kopf geht mit.
inline Poses talk(float ph) {
    using namespace held;
    const float w = 6.2831853f * ph;
    auto p = stand(ph);
    p[Head].rotation = turn(.06f * std::sin(2.f * w), .14f * std::sin(w));
    p[Spine].rotation = turn(.02f, .07f * std::sin(w));
    p[ArmR].rotation = turn(-.42f - .18f * std::sin(w), 0, -.20f);
    p[ForeR].rotation = turn(-1.15f - .35f * std::sin(2.f * w + .5f), .20f * std::sin(w));
    p[ForeL].rotation = turn(-.50f - .12f * std::sin(w + 1.f));
    return p;
}
/// Zuhören: Hände vor dem Bauch gefaltet, ein Nicken dann und wann.
inline Poses listen(float ph) {
    using namespace held;
    const float w = 6.2831853f * ph;
    auto p = stand(ph);
    p[Head].rotation = turn(.05f + .07f * std::max(0.f, std::sin(2.f * w)), .10f * std::sin(w));
    p[ArmL].rotation = turn(-.30f, 0, -.10f), p[ArmR].rotation = turn(-.30f, 0, .10f);
    p[ForeL].rotation = turn(-1.00f, -.75f), p[ForeR].rotation = turn(-1.05f, .75f);
    return p;
}
/// Hämmern am Zaun, leicht gebückt.
inline Poses hammer(float ph) {
    using namespace held;
    const float lift = .5f + .5f * std::cos(6.2831853f * ph), swing = lift * lift;
    auto p = stand(0.f);
    p[Hips].rotation = turn(.10f);
    p[Spine].rotation = turn(.38f - .10f * swing);
    p[Head].rotation = turn(-.10f);
    p[ArmL].rotation = turn(-.95f, 0, .10f);
    p[ForeL].rotation = turn(-.35f);
    p[ArmR].rotation = turn(-.70f - 1.15f * swing, 0, -.12f);
    p[ForeR].rotation = turn(-.40f - .75f * swing);
    p[LegL].rotation = turn(-.28f);
    p[ShinL].rotation = turn(.32f);
    return p;
}
/// Die Erscheinung schwebt und streckt langsam die Hände aus.
inline Poses beckon(float ph) {
    using namespace held;
    const float w = 6.2831853f * ph, reach = .5f - .5f * std::cos(w);
    auto p = stand(ph);
    p[Hips].offset = {0, .10f + .05f * std::sin(w), 0};
    p[Spine].rotation = turn(.03f * std::sin(w), .04f * std::sin(w));
    p[Head].rotation = turn(.08f * reach);
    p[ArmL].rotation = turn(-.55f - .45f * reach, 0, .16f);
    p[ArmR].rotation = turn(-.55f - .45f * reach, 0, -.16f);
    p[ForeL].rotation = turn(-.55f + .25f * reach);
    p[ForeR].rotation = turn(-.55f + .25f * reach);
    for (const int leg : {LegL, LegR}) p[std::size_t(leg)].rotation = turn(.05f);
    return p;
}

/// Der Klöppel der großen Glocke, liegend: dunkle Bronze auf drei Hölzern.
inline fuhgl::render::MeshData clapper() {
    decltype(held::Gear::part) part;
    const Vec3 bronze{.34f, .25f, .13f}, worn{.62f, .46f, .20f};
    part.cylinder({-.95f, .26f, 0}, {.45f, .27f, 0}, .055f, .085f, 10, bronze, true);
    part.cylinder({.45f, .27f, 0}, {.60f, .28f, 0}, .085f, .185f, 12, bronze, true);
    part.cylinder({.60f, .28f, 0}, {.80f, .28f, 0}, .185f, .185f, 12, worn, true);
    part.cylinder({.80f, .28f, 0}, {.95f, .28f, 0}, .185f, .090f, 12, bronze, true);
    part.cylinder({.95f, .28f, 0}, {1.15f, .27f, 0}, .060f, .050f, 10, bronze, true);
    part.cylinder({-1.10f, .26f, -.06f}, {-1.10f, .26f, .06f}, .13f, .13f, 12, worn * .8f, true);
    for (const float x : {-.72f, .28f}) part.box({x, .05f, 0}, {.13f, .10f, .62f}, {.44f, .31f, .18f}); // liegt auf zwei Hölzern
    part.box({.70f, .025f, 0}, {.13f, .05f, .62f}, {.44f, .31f, .18f});
    return std::move(part.data);
}

struct Clip { const char* ending; Poses (*pose)(float); float stride; };
inline void add(std::vector<fuhgame::runtime::Model>& to, const std::string& name, const Look& look, const std::vector<Clip>& clips, float voxel = .020f, Vec3 shine = {}) {
    const auto shape = person(look);
    auto model = lighten(shape.flesh.build(voxel, held::plain), .0020f, true);
    for (const auto& gear : shape.gear) {
        if (gear.part.data.vertices.empty()) continue;
        sc::append(model.mesh, gear.part.data);
        for (std::size_t v = 0; v < gear.part.data.vertexCount(); ++v) {
            model.joints.insert(model.joints.end(), {decltype(model.joints)::value_type(gear.joint), 0, 0, 0});
            model.weights.insert(model.weights.end(), {1.f, 0.f, 0.f, 0.f});
        }
    }
    for (const auto& clip : clips) {
        fuhgame::runtime::Model one{name + clip.ending, zombie::posed(model, 16, clip.pose, 16.f), clip.stride};
        one.shine[0] = shine.x, one.shine[1] = shine.y, one.shine[2] = shine.z;
        to.push_back(std::move(one));
    }
}

inline std::vector<fuhgame::runtime::Model> models() {
    std::vector<fuhgame::runtime::Model> all;
    const Vec3 skin{.84f, .62f, .48f}, denim{.16f, .26f, .44f}, white{.90f, .90f, .88f};
    const Clip standing{"", held::stand, 0.f}, talking{"-talk", talk, 0.f}, walking{"-walk", folk::stroll, 1.35f};
    Look jana{Hair::Bob, {.10f, .07f, .07f}, {.12f, .46f, .46f}, {.15f, .17f, .22f}, white, skin};
    jana.hood = jana.lady = true;
    add(all, "jana", jana, {standing, talking, walking});
    Look elsbeth{Hair::Ponytail, {.56f, .22f, .09f}, {.86f, .74f, .40f}, denim, {.36f, .20f, .12f}, skin};
    elsbeth.bib = elsbeth.lady = true;
    add(all, "elsbeth", elsbeth, {standing, talking, walking});
    Look pfund{Hair::Grey, {.74f, .74f, .72f}, {.52f, .30f, .24f}, {.34f, .30f, .24f}, {.16f, .12f, .10f}, {.86f, .60f, .48f}};
    pfund.slim = false, pfund.cap = true;
    add(all, "pfund", pfund, {standing, talking, {"-hammer", hammer, 0.f}});
    Look heinrich{Hair::Dark, {.20f, .13f, .09f}, {.16f, .14f, .16f}, {.12f, .10f, .12f}, {.20f, .13f, .09f}, {.76f, .56f, .44f}};
    heinrich.skirt = .58f, heinrich.slim = false, heinrich.beard = heinrich.tabard = heinrich.cape = true;
    add(all, "heinrich", heinrich, {standing, talking, walking});
    Look marga{Hair::Dark, {.50f, .25f, .12f}, {.62f, .26f, .22f}, {.52f, .22f, .19f}, {.22f, .14f, .09f}, {.84f, .62f, .48f}};
    marga.skirt = .24f, marga.lady = marga.kerchief = marga.apron = true, marga.linen = {.20f, .40f, .46f};
    add(all, "marga", marga, {standing, talking, walking});
    Look leif{Hair::Dark, {.72f, .52f, .26f}, {.28f, .40f, .24f}, {.22f, .17f, .13f}, {.24f, .16f, .10f}, skin};
    leif.hood = true, leif.skirt = .74f;
    add(all, "leif", leif, {standing, talking, walking});
    Look man{Hair::Grey, {.44f, .36f, .28f}, {.44f, .34f, .24f}, {.30f, .26f, .22f}, {.20f, .14f, .10f}, {.80f, .58f, .46f}};
    man.slim = false, man.beard = true;
    add(all, "buerger", man, {{"", listen, 0.f}});
    Look woman{Hair::Dark, {.30f, .20f, .13f}, {.28f, .36f, .50f}, {.26f, .32f, .44f}, {.20f, .14f, .10f}, skin};
    woman.skirt = .18f, woman.lady = woman.kerchief = true;
    add(all, "buergerin", woman, {{"", listen, 0.f}});
    Look marthe{Hair::Grey, {.70f, .68f, .64f}, {.30f, .36f, .24f}, {.26f, .30f, .20f}, {.20f, .14f, .10f}, {.80f, .60f, .48f}};
    marthe.skirt = .16f, marthe.lady = marthe.kerchief = marthe.basket = true, marthe.linen = {.46f, .30f, .48f};
    add(all, "marthe", marthe, {standing, talking, walking});
    Look crow{Hair::Ponytail, {.12f, .10f, .11f}, {.24f, .22f, .26f}, {.16f, .14f, .14f}, {.20f, .13f, .09f}, {.80f, .58f, .44f}};
    crow.lady = crow.hat = true;
    add(all, "kraehe", crow, {standing, talking, walking});
    Look robber{Hair::Dark, {.22f, .15f, .10f}, {.36f, .28f, .18f}, {.22f, .18f, .14f}, {.18f, .12f, .08f}, {.78f, .56f, .44f}};
    robber.hood = robber.mask = true;
    add(all, "raeuber", robber, {standing, walking});
    all.push_back({"kloeppel", {clapper()}, 0.f});
    Look forebear{Hair::Veil, {.74f, .86f, .92f}, {.62f, .78f, .88f}, {.56f, .72f, .84f}, {.56f, .72f, .84f}, {.34f, .44f, .54f}};
    forebear.skirt = .10f, forebear.lady = true;
    add(all, "ahnin", forebear, {{"", beckon, 0.f}}, .022f, {.10f, .22f, .26f});
    Look shade{Hair::Veil, {.10f, .13f, .15f}, {.09f, .12f, .14f}, {.08f, .10f, .12f}, {.08f, .10f, .12f}, {.05f, .06f, .07f}};
    shade.skirt = .12f, shade.slim = false;
    add(all, "schemen", shade, {{"", held::stand, 0.f}}, .026f, {.02f, .05f, .06f});
    return all;
}

} // namespace towerdefense::cast
