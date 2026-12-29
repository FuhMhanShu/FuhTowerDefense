// Leben im Land: gehendes Vieh, Rehe, Hund und Dorfbewohner. Alles Kulisse; die Engine lässt sie umhergehen
// (landscape.scenery mit "roam", siehe tools/farmland.py). Blick nach +Z, wie bei der Kuh in farm.hpp.
#pragma once

#include "farm.hpp"
#include "heromodel.hpp"

namespace towerdefense::folk {

using fuhgl::math::Vec3;
using Frames = std::vector<fuhgl::render::MeshData>;
namespace sc = fuhgl::render::sculpt;

/// Maße eines Vierbeiners in Metern.
struct Beast {
    float back, girth, length, leg, foot, neck, head; ///< Rückenhöhe, halbe Breite, halbe Länge, Beindicke oben und unten, Hals- und Kopfdicke
    Vec3 coat, belly, legs, face;
    float up;        ///< Kopfhöhe beim Gehen
    float ahead;     ///< Kopf vor der Brust
    bool wool = false, horns = false, pointed = false, bushy = false;
};

/// `gait` 0..1: ein Doppelschritt im Kreuzgang; `graze` 0..1 senkt den Kopf zum Boden.
inline fuhgl::render::MeshData beast(const Beast& b, float gait, float swing, float graze, float voxel) {
    sc::Sculpt m;
    const float w = 6.2831853f * gait, half = b.length, bob = .02f * b.back * std::cos(2.f * w) * (swing > 0.f ? 1.f : 0.f), y = b.back - b.girth + bob;
    // Hund und Wild haben eine eingezogene Taille, ausgeprägte Brust und Keulen.
    // Das Schaf behält den runden Wollkörper. Alle Maße bleiben in der bisherigen Größenordnung.
    const bool canine = b.pointed && b.bushy;
    const bool slender = !b.wool;
    const float waist = slender ? .76f : 1.f;
    m.add(sc::ball({0, y + .10f * b.girth, -.12f * half}, {b.girth * waist, b.girth * waist, half}), b.coat);
    m.add(sc::ball({0, y + .04f * b.back, .54f * half}, {b.girth * .91f, b.girth * 1.10f, half * .46f}), b.coat, 0, .035f);
    m.add(sc::ball({0, y + .08f * b.girth, -.73f * half}, {b.girth * .83f, b.girth * .86f, half * .37f}), b.coat, 0, .035f);
    m.add(sc::ball({0, y - .37f * b.girth, slender ? .38f * half : -.1f * half},
                   {b.girth * .72f, b.girth * .66f, half * (slender ? .42f : .72f)}), b.belly, 0, .025f);
    if (canine) // dunkler Sattel und helle Brust ohne zusätzliche Einzelobjekte
        m.add(sc::ball({0, y + .43f * b.girth, -.08f * half}, {b.girth * .68f, b.girth * .49f, half * .82f}), b.coat * .62f, 0, .02f);
    if (b.wool)
        for (int i = 0; i < 6; ++i) m.add(sc::ball({(i % 2 ? .45f : -.45f) * b.girth, y + .3f * b.girth, half * (-.8f + .32f * float(i))}, b.girth * .72f), b.coat * (.93f + .07f * float(i % 2)), 0, .05f);
    for (int i = 0; i < 4; ++i) { // Kreuzgang: vorn links mit hinten rechts
        const float s = i % 2 ? 1.f : -1.f, z = (i < 2 ? .62f : -.70f) * half, phase = w + ((i % 2) == (i / 2) ? 0.f : 3.1415927f);
        const float reach = swing * std::sin(phase), lift = swing * .55f * std::max(0.f, std::cos(phase));
        const bool frontLeg = i < 2;
        const Vec3 hip{.58f * b.girth * s, y + .04f * b.girth, z};
        const Vec3 knee{.60f * b.girth * s, y * .59f + lift * .5f, z + reach * .35f + (frontLeg ? -.08f : .22f) * half};
        const Vec3 hock{.59f * b.girth * s, y * .34f + lift * .8f, z + reach * .69f - (frontLeg ? .01f : .16f) * half};
        const Vec3 hoof{.56f * b.girth * s, b.foot + lift, z + reach - .4f * lift};
        m.add(sc::capsule(hip, knee, b.leg * (frontLeg ? 1.f : 1.24f), b.leg * .72f), b.coat, 0, .025f);
        m.add(sc::capsule(knee, hock, b.leg * .69f, b.foot * 1.12f), b.legs, 0, .013f);
        m.add(sc::capsule(hock, hoof, b.foot * 1.08f, b.foot * .79f), b.legs, 0, .01f);
        // Die Pfote reicht nach vorn; bei den Paarhufern bildet eine dunkle, leicht kantige Kappe den Huf.
        m.add(sc::ball(hoof + Vec3{0, -.12f * b.foot, .40f * b.foot},
                       {b.foot * 1.06f, b.foot * .84f, b.foot * (canine ? 1.65f : 1.24f)}),
              canine ? b.face : Vec3{.13f, .10f, .08f}, 0, .006f);
    }
    const float low = .24f * b.back, head = (b.up + (low - b.up) * graze) + bob, front = .85f * half + b.ahead * (1.f - .1f * graze);
    m.add(sc::capsule({0, y + .25f * b.girth, .72f * half}, {0, head, front}, b.neck, b.neck * .72f), b.coat, 0, .04f);
    const float muzzleDrop = (canine ? .35f : .78f) + .55f * graze;
    const float muzzleReach = canine ? 1.62f : 1.72f;
    const Vec3 muzzle{0, head - muzzleDrop * b.head, front + muzzleReach * b.head};
    m.add(sc::ball({0, head, front}, {b.head, b.head * .93f, b.head * 1.06f}), b.coat, 0, .024f);
    m.add(sc::capsule({0, head - .30f * b.head, front + .45f * b.head}, muzzle, b.head * .72f, b.head * .53f), b.face, 0, .01f);
    m.add(sc::ball(muzzle + Vec3{0, -.13f * b.head, .35f * b.head},
                   {.52f * b.head, .37f * b.head, .27f * b.head}), canine ? npcdetail::pupil : b.face, 0, .004f);
    for (const float s : {-1.f, 1.f}) {
        if (b.pointed) m.add(sc::capsule({.6f * b.head * s, head + .7f * b.head, front - .1f * b.head}, {1.0f * b.head * s, head + 2.1f * b.head, front - .4f * b.head}, .42f * b.head, .14f * b.head), b.coat, 0, .01f);
        else m.add(sc::capsule({.65f * b.head * s, head + .53f * b.head, front - .21f * b.head},
                              {1.8f * b.head * s, head + (b.wool ? .37f : 1.28f) * b.head, front - .33f * b.head},
                              .31f * b.head, .12f * b.head), b.face, 0, .008f);
    }
    const float wag = .25f * b.girth * std::sin(2.f * w);
    if (b.bushy) {
        const Vec3 bend{wag * .6f, b.back + .16f * b.girth, -1.30f * half};
        m.add(sc::capsule({0, y + .40f * b.girth, -half}, bend, .32f * b.girth, .25f * b.girth), b.coat, 0, .02f);
        m.add(sc::capsule(bend, {wag, b.back + .85f * b.girth, -1.43f * half}, .25f * b.girth, .08f * b.girth), b.coat * .78f, 0, .013f);
    }
    else m.add(sc::ball({0, y + .35f * b.girth, -1.06f * half}, {.28f * b.girth, .42f * b.girth, .22f * b.girth}), b.belly, 0, .02f);
    auto mesh = lighten(m.build(voxel), .0015f).mesh;
    // Augen und Nasenspiegel folgen dem Kopf auch beim Grasen; acht Dreiecke für beide Augen.
    farm::Builder faceDetails;
    for (const float side : {-1.f, 1.f}) {
        const Vec3 eyeCenter{side * b.head * .99f, head + .19f * b.head, front + .32f * b.head};
        npcdetail::eye(faceDetails, eyeCenter, {0, 0, .23f * b.head}, {0, .17f * b.head, 0}, {side, 0, 0});
    }
    const Vec3 nose = muzzle + Vec3{0, -.13f * b.head, .64f * b.head};
    faceDetails.quadOut(nose + Vec3{-.42f * b.head, 0, 0}, nose + Vec3{0, .24f * b.head, 0},
                        nose + Vec3{.42f * b.head, 0, 0}, nose + Vec3{0, -.19f * b.head, 0},
                        npcdetail::pupil, {0, head, front});
    sc::append(mesh, faceDetails.data);
    if (b.horns) { // zu dünn für die Voxel
        farm::Builder horns;
        const Vec3 bone{.62f, .50f, .34f};
        for (const float s : {-1.f, 1.f}) {
            const Vec3 root{.4f * b.head * s, head + .7f * b.head, front - .1f * b.head}, fork{1.9f * b.head * s, head + 3.6f * b.head, front - 1.2f * b.head}, tip = fork + Vec3{-.3f * s, 2.4f, .9f} * b.head;
            horns.cylinder(root, fork, .26f * b.head, .20f * b.head, 5, bone);
            horns.cylinder(fork, tip, .20f * b.head, .05f * b.head, 5, bone);
            horns.cylinder(root + (fork - root) * .3f, root + (fork - root) * .3f + Vec3{.3f * s, 1.3f, 1.7f} * b.head, .17f * b.head, .05f * b.head, 4, bone);
            horns.cylinder(fork, fork + Vec3{.5f * s, 1.1f, 1.6f} * b.head, .17f * b.head, .05f * b.head, 4, bone);
        }
        sc::append(mesh, horns.data);
    }
    return mesh;
}
inline Frames walking(const Beast& b, float swing, float voxel) {
    Frames frames;
    for (int k = 0; k < 8; ++k) frames.push_back(beast(b, float(k) / 8.f, swing, 0.f, voxel));
    return frames;
}
/// Fressen: Kopf unten, ab und zu ein Blick in die Runde.
inline Frames grazing(const Beast& b, float voxel) {
    Frames frames;
    for (const float graze : {1.f, .94f, 1.f, .94f, 1.f, .95f, .6f, .15f, 0.f, 0.f, 0.f, .5f}) frames.push_back(beast(b, .25f, 0.f, graze, voxel));
    const Frames eating(frames.begin(), frames.begin() + 6); // eigene Kopie: aus sich selbst einfügen hinterlässt leere Bilder
    for (int copy = 0; copy < 5; ++copy) frames.insert(frames.begin() + 6, eating.begin(), eating.end()); // frisst länger, als es schaut
    return frames;
}

inline Beast ewe() {
    const Vec3 wool{.96f, .93f, .84f}, face{.20f, .15f, .12f};
    return {.86f, .27f, .46f, .075f, .045f, .14f, .105f, wool, wool, face, face, .92f, .14f, true};
}
inline Beast deer(bool stag) {
    const Vec3 coat{.58f, .36f, .19f}, pale{.86f, .76f, .60f};
    Beast b{1.02f, .20f, .52f, .075f, .032f, .10f, .085f, coat, pale, coat * .8f, coat * .92f, 1.38f, .22f};
    b.horns = stag;
    return b;
}
inline Beast dog() {
    const Vec3 coat{.46f, .30f, .17f}, pale{.88f, .80f, .66f};
    Beast b{.52f, .14f, .36f, .055f, .034f, .10f, .088f, coat, pale, coat * .9f, coat * .7f, .62f, .10f};
    b.pointed = b.bushy = true;
    return b;
}

const Vec3 face{.78f, .58f, .44f}, locks{.45f, .30f, .16f}, boots{.30f, .17f, .10f}, dark{.12f, .09f, .08f}, hose{.50f, .40f, .24f};

/// Bauer mit Strohhut oder Bäuerin mit Kopftuch und Schürze. Skelett wie bei Wilma.
inline held::Body villager(bool woman) {
    using namespace held;
    const Vec3& cloth = woman ? dress : habit;
    sc::Sculpt z;
    z.add(sc::ball({0, .94f, 0}, {.165f, .11f, .125f}), cloth, Hips);
    z.add(sc::capsule({0, 1.02f, 0}, {0, 1.20f, .01f}, .13f, .15f), cloth, Spine, .05f);
    z.add(sc::ball({0, 1.31f, .01f}, {woman ? .175f : .20f, .17f, .135f}), cloth, Spine, .05f);
    z.add(sc::capsule({-.17f, 1.43f, 0}, {.17f, 1.43f, 0}, .08f, .08f), cloth, Spine, .05f);
    skirt(z, cloth, woman ? .24f : .66f, woman ? .28f : .20f);
    // Die Weste bzw. das Mieder liegt auf dem Rumpf; Kragen und Nähte folgen der Wirbelsäule.
    const Vec3 vest = woman ? Vec3{.13f, .24f, .38f} : Vec3{.24f, .14f, .08f};
    z.add(sc::ball({0, 1.27f, .085f}, {woman ? .15f : .17f, .19f, .085f}), vest, Spine, .015f);
    z.add(sc::capsule({0, 1.46f, .02f}, {0, 1.60f, .045f}, .058f, .056f), face, Spine, .02f);
    z.add(sc::ball({0, 1.735f, .05f}, {.112f, .135f, .122f}), face, Head, .01f);
    z.add(sc::capsule({0, 1.67f, .08f}, {0, 1.635f, .115f}, .08f, .055f), face, Head, .03f);
    z.add(sc::capsule({0, 1.73f, .165f}, {0, 1.695f, .188f}, .013f, .02f), face, Head, .012f);
    if (woman) {
        z.add(sc::ball({0, 1.79f, .005f}, {.135f, .125f, .14f}), linen, Head, .01f);
        z.add(sc::capsule({0, 1.78f, -.08f}, {0, 1.55f, -.13f}, .10f, .05f), linen, Head, .03f);
        z.cut(sc::ball({0, 1.725f, .20f}, {.088f, .085f, .075f}), face);
    } else {
        z.add(sc::ball({0, 1.77f, .0f}, {.124f, .11f, .13f}), locks, Head, .01f);
        z.cut(sc::ball({0, 1.735f, .20f}, {.088f, .075f, .075f}), face);
    }
    for (const float s : {1.f, -1.f}) {
        const int a = s > 0 ? ArmL : ArmR, f = s > 0 ? ForeL : ForeR, t = s > 0 ? LegL : LegR, u = s > 0 ? ShinL : ShinR;
        z.add(sc::capsule({s * .22f, 1.43f, 0}, {s * .325f, 1.14f, 0}, .080f, .066f), woman ? linen : cloth, a, .035f);
        z.add(sc::capsule({s * .33f, 1.13f, 0}, {s * .35f, .90f, 0}, .060f, .048f), woman ? linen : cloth, f, .02f);
        z.add(sc::capsule({s * .345f, .94f, 0}, {s * .35f, .90f, 0}, .057f, .057f), woman ? cloth : linen, f);
        z.add(sc::ball({s * .36f, .80f, .01f}, {.038f, .062f, .050f}), face, f, .02f);
        z.add(sc::capsule({s * .095f, .92f, 0}, {s * .128f, .50f, 0}, .092f, .070f), hose, t, .025f);
        z.add(sc::capsule({s * .128f, .50f, 0}, {s * .14f, .10f, 0}, .070f, .056f), woman ? hose : boots, u, .012f);
        z.add(sc::capsule({s * .14f, .055f, .0f}, {s * .15f, .05f, .13f}, .055f, .048f), boots, u, .025f);
    }
    Gear eyes{Head, {}}, belt{Hips, {}}, trim{Spine, {}};
    // Drei kleine Verschlüsse und ein flacher Gürtelschloss-Rahmen statt zusätzlicher Feinmeshes.
    // Flache Kragenspitzen liegen vor dem Mieder und werden beim Vereinfachen nicht zerschnitten.
    for (float side : {-1.f, 1.f}) {
        trim.part.quadOut({side * .014f, 1.40f, .168f}, {side * .039f, 1.46f, .145f},
                          {side * .089f, 1.43f, .152f}, {side * .045f, 1.375f, .172f},
                          linen, {0, 1.4f, 0});
    }
    const Vec3 clasp{.80f, .60f, .18f};
    for (float height : {1.19f, 1.25f, 1.31f})
        trim.part.box({0, height, .174f}, {.024f, .019f, .016f}, clasp);
    belt.part.box({0, 1.008f, .196f}, {.065f, .043f, .018f}, clasp);
    belt.part.box({0, 1.008f, .208f}, {.039f, .019f, .008f}, boots);
    // In der Ruhepose am Kopf befestigt: Augen mit Glanz, Brauen und Mund, statt zwei schwarzer Kästen.
    for (const float x : {-.043f, .043f}) {
        npcdetail::eye(eyes.part, {x, 1.738f, .174f}, {.022f, 0, 0}, {0, .013f, 0}, {0, 0, 1});
        const float side = x < 0.f ? -1.f : 1.f;
        eyes.part.quadOut({x - .022f, 1.759f, .167f}, {x + .022f, 1.761f + side * .004f, .167f},
                          {x + .020f, 1.768f + side * .004f, .165f}, {x - .020f, 1.767f, .165f}, locks, {0, 1.73f, .05f});
    }
    eyes.part.quadOut({-.026f, 1.630f, .173f}, {.026f, 1.630f, .173f}, {.021f, 1.637f, .173f},
                      {-.021f, 1.637f, .173f}, {.46f, .24f, .18f}, {0, 1.63f, .05f});
    if (woman) {
        const Vec3 a{-.13f, .99f, .165f}, b{.13f, .99f, .165f}, c{.20f, .32f, .29f}, d{-.20f, .32f, .29f};
        belt.part.quadOut(a, b, c, d, linen, {0, .6f, 0});
        belt.part.cylinder({0, .985f, 0}, {0, 1.03f, 0}, .185f, .18f, 10, linen, true);
        // Eine dezente Schürzentasche mit dunkler Naht, starr am gleichen Hüftgelenk.
        belt.part.quadOut({.025f, .66f, .236f}, {.118f, .66f, .236f}, {.118f, .76f, .215f},
                          {.025f, .76f, .215f}, {.80f, .74f, .56f}, {0, .70f, 0});
    } else {
        eyes.part.cylinder({0, 1.80f, .03f}, {0, 1.835f, .03f}, .30f, .27f, 12, straw, true);
        eyes.part.cylinder({0, 1.83f, .03f}, {0, 1.97f, .02f}, .155f, .11f, 9, straw, true);
        eyes.part.cylinder({0, 1.84f, .029f}, {0, 1.866f, .027f}, .158f, .151f, 9, boots, false); // Hutband
        belt.part.cylinder({0, .985f, 0}, {0, 1.03f, 0}, .195f, .19f, 10, boots, true);
        belt.part.box({.16f, .94f, .06f}, {.12f, .16f, .10f}, boots);
        belt.part.box({.16f, 1.f, .12f}, {.125f, .045f, .025f}, vest);
    }
    return {std::move(z), {eyes, belt, trim}};
}
/// Gemütlicher Gang.
inline std::vector<sc::JointPose> stroll(float ph) {
    using namespace held;
    const float w = 6.2831853f * ph, s = std::sin(w), c = std::cos(w);
    std::vector<sc::JointPose> p(11);
    p[Hips].offset = {0, .015f * std::cos(2.f * w) - .015f, 0};
    p[Spine].rotation = turn(.03f, -.08f * s);
    p[ArmL].rotation = turn(.38f * s, 0, .06f);
    p[ForeL].rotation = turn(-.25f);
    p[ArmR].rotation = turn(-.38f * s, 0, -.06f);
    p[ForeR].rotation = turn(-.25f);
    p[LegL].rotation = turn(-.42f * s);
    p[LegR].rotation = turn(.42f * s);
    p[ShinL].rotation = turn(.08f + .50f * std::max(0.f, c));
    p[ShinR].rotation = turn(.08f + .50f * std::max(0.f, -c));
    return p;
}
inline void addVillager(std::vector<fuhgame::runtime::Model>& to, const std::string& name, bool woman) {
    const auto shape = villager(woman);
    auto model = lighten(shape.flesh.build(.022f, held::plain), .0022f, true);
    for (const auto& gear : shape.gear) {
        sc::append(model.mesh, gear.part.data);
        for (std::size_t v = 0; v < gear.part.data.vertexCount(); ++v) {
            model.joints.insert(model.joints.end(), {decltype(model.joints)::value_type(gear.joint), 0, 0, 0});
            model.weights.insert(model.weights.end(), {1.f, 0.f, 0.f, 0.f});
        }
    }
    const auto facing = [](Frames frames) { // posed() dreht für Gegner nach -Z
        for (auto& mesh : frames)
            for (std::size_t v = 0; v + 10 < mesh.vertices.size(); v += fuhgl::render::MeshData::kFloatsPerVertex)
                for (const std::size_t k : {0u, 2u, 3u, 5u}) mesh.vertices[v + k] = -mesh.vertices[v + k];
        return frames;
    };
    to.push_back({name, facing(zombie::posed(model, 12, held::stand, 12.f)), 0.f});
    to.push_back({name + "-walk", facing(zombie::posed(model, 12, stroll, 12.f)), 1.35f});
}

inline std::vector<fuhgame::runtime::Model> models() {
    std::vector<fuhgame::runtime::Model> all;
    addVillager(all, "villager", false);
    addVillager(all, "villager-woman", true);
    all.push_back({"cow-walk", farm::cow(false, true), 1.3f});
    all.push_back({"cow-brown-walk", farm::cow(true, true), 1.3f});
    all.push_back({"sheep-one", grazing(ewe(), .05f), 0.f});
    all.push_back({"sheep-one-walk", walking(ewe(), .17f, .05f), .75f});
    all.push_back({"deer", grazing(deer(false), .035f), 0.f});
    all.push_back({"deer-walk", walking(deer(false), .28f, .035f), 1.2f});
    all.push_back({"stag", grazing(deer(true), .035f), 0.f});
    all.push_back({"stag-walk", walking(deer(true), .28f, .035f), 1.2f});
    all.push_back({"dog", {beast(dog(), 0.f, 0.f, 0.f, .025f), beast(dog(), .06f, 0.f, 0.f, .025f), beast(dog(), 0.f, 0.f, 0.f, .025f), beast(dog(), .94f, 0.f, 0.f, .025f)}, 0.f});
    all.push_back({"dog-walk", walking(dog(), .17f, .025f), .8f});
    return all;
}

} // namespace towerdefense::folk
