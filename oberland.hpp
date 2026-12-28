// Kulissen für die beschaulichen Orte im oberen Vogtland: Dorflinde (Landwüst), Brunnenhaus (Elster), Berghütte (Aschberg), Blumenwiesen.
// Alles erfunden, siehe docs/concepts/oberland.md.
#pragma once

#include "props.hpp"

#include <fuhgame/runtime/spawn.hpp>
#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <cmath>
#include <vector>

namespace towerdefense::oberland {

using fuhgl::math::Vec3;
using fuhglgraphics::procedural::MeshBuilder;

const Vec3 timber{.42f, .26f, .13f}, plank{.336f, .208f, .104f}, stone{.52f, .50f, .46f}, slate{.40f, .39f, .37f}, leaf{.36f, .62f, .16f}, water{.45f, .95f, 1.f}, straw{.86f, .70f, .34f}, stalk{.27f, .33f, .16f};
inline float vary(int i, float k) { return std::sin(12.9898f * float(i) + k) * .5f + std::sin(4.137f * float(i) + 1.7f * k) * .5f; }

/// Runde Bank um einen Stamm, `r` Meter weit.
inline void bench(MeshBuilder& m, float r, int sides) {
    for (int i = 0; i < sides; ++i) {
        const float a = 6.2831853f * float(i) / float(sides), b = 6.2831853f * float(i + 1) / float(sides);
        const Vec3 in0{(r - .22f) * std::cos(a), .50f, (r - .22f) * std::sin(a)}, in1{(r - .22f) * std::cos(b), .50f, (r - .22f) * std::sin(b)}, out0{(r + .22f) * std::cos(a), .50f, (r + .22f) * std::sin(a)}, out1{(r + .22f) * std::cos(b), .50f, (r + .22f) * std::sin(b)};
        m.quadOut(in0, in1, out1, out0, timber, {0, 0, 0});
        m.quadOut(out0, out1, out1 - Vec3{0, .09f, 0}, out0 - Vec3{0, .09f, 0}, plank, {0, .4f, 0});
        m.cylinder({r * std::cos(a), -.2f, r * std::sin(a)}, {r * std::cos(a), .48f, r * std::sin(a)}, .07f, .07f, 5, plank, false);
    }
}
/// Platz unter der Dorflinde: Rundbank und vier Laternen am Pfosten. Den Baum selbst pflanzt das Level (`plants`), er rauscht im Wind.
/// Die Engine räumt Bäume bis zu 10 m um jede Kulisse, darum liegt die Mitte des Platzes neben dem Ursprung.
constexpr float squareAside = 10.f;
inline fuhgl::render::MeshData limeSquare() {
    MeshBuilder m;
    bench(m, 1.9f, 10);
    for (int i = 0; i < 4; ++i) {
        const float a = 1.5708f * float(i) + .6f;
        const Vec3 foot{4.2f * std::cos(a), -.4f, 4.2f * std::sin(a)}, top = foot + Vec3{0, 3.1f, 0}, arm = top - Vec3{.7f * std::cos(a), -.1f, .7f * std::sin(a)};
        m.cylinder(foot, top, .09f, .07f, 6, timber, true);
        m.cylinder(top - Vec3{0, .1f, 0}, arm, .05f, .04f, 5, timber, true);
        m.cylinder(arm - Vec3{0, .55f, 0}, arm - Vec3{0, .20f, 0}, .14f, .17f, 6, {1.f, .78f, .15f}, true);
        m.cylinder(arm - Vec3{0, .20f, 0}, arm - Vec3{0, .06f, 0}, .20f, .03f, 6, slate, true);
    }
    for (std::size_t v = 0; v < m.data.vertexCount(); ++v) m.data.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex] += squareAside;
    return m.data;
}
/// Offenes Brunnenhaus über einer Quelle: Steinbecken, acht Pfosten, Schindeldach.
inline fuhgl::render::MeshData springHouse() {
    MeshBuilder m;
    m.cylinder({0, -.9f, 0}, {0, .30f, 0}, 3.5f, 3.4f, 12, stone, true);
    m.cylinder({0, .30f, 0}, {0, 1.0f, 0}, 1.35f, 1.30f, 12, slate, true);
    m.cylinder({0, 1.0f, 0}, {0, 1.02f, 0}, 1.08f, 1.08f, 12, water, true);
    m.cylinder({0, 1.0f, 0}, {0, 1.75f, 0}, .20f, .15f, 8, stone, true);
    for (int i = 0; i < 4; ++i) { const float a = 1.5708f * float(i) + .4f; m.cylinder({.12f * std::cos(a), 1.62f, .12f * std::sin(a)}, {.52f * std::cos(a), 1.55f, .52f * std::sin(a)}, .035f, .035f, 5, slate, false); m.cylinder({.52f * std::cos(a), 1.55f, .52f * std::sin(a)}, {.60f * std::cos(a), 1.02f, .60f * std::sin(a)}, .030f, .045f, 5, water, false); }
    const Vec3 top{0, 5.6f, 0};
    for (int i = 0; i < 8; ++i) {
        const float a = .7853982f * float(i), b = a + .7853982f;
        const Vec3 foot{2.9f * std::cos(a), .30f, 2.9f * std::sin(a)}, next{2.9f * std::cos(b), .30f, 2.9f * std::sin(b)};
        m.cylinder(foot, foot + Vec3{0, 2.9f, 0}, .13f, .11f, 6, timber, false);
        m.cylinder(foot + Vec3{0, 2.85f, 0}, next + Vec3{0, 2.85f, 0}, .10f, .10f, 5, timber, false);
        m.cylinder(foot + Vec3{0, 2.1f, 0}, foot + (next - foot) * .28f + Vec3{0, 2.82f, 0}, .06f, .06f, 4, timber, false);
        m.cylinder(next + Vec3{0, 2.1f, 0}, next + (foot - next) * .28f + Vec3{0, 2.82f, 0}, .06f, .06f, 4, timber, false);
        const Vec3 ea{3.7f * std::cos(a), 2.85f, 3.7f * std::sin(a)}, eb{3.7f * std::cos(b), 2.85f, 3.7f * std::sin(b)};
        m.quadOut(ea, eb, top, top, plank, {0, 1.5f, 0});
        m.quadOut(eb, ea, top, top, timber, {0, 9.f, 0});
    }
    m.cylinder({0, 5.45f, 0}, {0, 6.3f, 0}, .10f, .02f, 6, timber, true);
    return m.data;
}
/// Berghütte aus Balken mit Steinsockel, tiefem Dach, Bank und Holzstapel; 7 x 5 m.
inline fuhgl::render::MeshData hut() {
    MeshBuilder m;
    m.box({0, -.2f, 0}, {3.5f, .75f, 2.5f}, stone);
    for (int i = 0; i < 9; ++i) { // Balken, an den Ecken überstehend
        const float y = .72f + .30f * float(i);
        for (const float s : {-1.f, 1.f}) {
            m.cylinder({-3.65f, y, s * 2.3f}, {3.65f, y, s * 2.3f}, .16f, .16f, 6, i % 2 ? timber : plank, true);
            m.cylinder({s * 3.3f, y + .15f, -2.65f}, {s * 3.3f, y + .15f, 2.65f}, .16f, .16f, 6, i % 2 ? plank : timber, true);
        }
    }
    const float eave = 2.9f, ridge = 5.3f;
    for (const float s : {-1.f, 1.f}) {
        m.quadOut({-4.2f, eave, s * 3.4f}, {4.2f, eave, s * 3.4f}, {4.2f, ridge, 0}, {-4.2f, ridge, 0}, plank, {0, 1.f, 0});
        m.quadOut({4.2f, eave, s * 3.4f}, {-4.2f, eave, s * 3.4f}, {-4.2f, ridge, 0}, {4.2f, ridge, 0}, timber, {0, 9.f, 0});
        m.quadOut({s * 3.3f, 3.2f, -2.3f}, {s * 3.3f, 3.2f, 2.3f}, {s * 3.3f, 5.1f, 0}, {s * 3.3f, 5.1f, 0}, timber, {0, 3.f, 0});
        for (int i = 0; i < 5; ++i) m.box({-3.4f + 1.7f * float(i), 3.55f + .0f * s, s * 2.62f}, {.22f, .16f, .20f}, stone); // Steine beschweren das Dach
    }
    m.box({.4f, 1.55f, 2.50f}, {.50f, 1.0f, .05f}, plank);
    for (const float x : {-1.8f, 2.3f}) { m.box({x, 1.85f, 2.50f}, {.42f, .38f, .05f}, {1.f, .78f, .15f}); m.box({x, 1.85f, 2.56f}, {.03f, .38f, .02f}, timber); m.box({x, 1.40f, 2.62f}, {.50f, .10f, .14f}, timber); }
    for (const float x : {-2.05f, -1.8f, -1.55f, 2.05f, 2.3f, 2.55f}) m.cylinder({x, 1.5f, 2.64f}, {x, 1.68f, 2.66f}, .09f, .11f, 5, {.80f, .16f, .12f}, true); // Blumenkästen
    m.box({-1.9f, .42f, 3.1f}, {1.0f, .05f, .20f}, timber); // Bank vor dem Haus
    for (const float x : {-2.7f, -1.1f}) m.box({x, .20f, 3.1f}, {.06f, .22f, .16f}, plank);
    m.box({-2.2f, 5.0f, -.9f}, {.36f, 1.1f, .36f}, stone);
    for (int i = 0; i < 15; ++i) m.cylinder({3.65f, .2f + .27f * float(i / 5), -1.4f + .30f * float(i % 5)}, {4.35f, .2f + .27f * float(i / 5), -1.4f + .30f * float(i % 5)}, .14f, .14f, 6, i % 2 ? timber : straw, true);
    return m.data;
}
/// Ein Fleck Bergwiese, 9 m breit: Margeriten, Glockenblumen, Mohn und Arnika. Blüten als kleine Sterne.
inline fuhgl::render::MeshData flowers() {
    MeshBuilder m;
    const Vec3 petals[]{{.95f, .95f, .93f}, {.36f, .44f, .90f}, {.86f, .16f, .10f}, {.98f, .74f, .12f}, {.78f, .36f, .78f}};
    for (int i = 0; i < 260; ++i) {
        const float a = 2.39996f * float(i), r = .28f * std::sqrt(float(i)), high = .38f + .16f * vary(i, 1.f), size = .150f + .045f * vary(i, 2.f);
        const Vec3 foot{r * std::cos(a) + .3f * vary(i, 3.f), 0, r * std::sin(a) + .3f * vary(i, 4.f)}, top = foot + Vec3{.06f * vary(i, 5.f), high, .06f * vary(i, 6.f)};
        const Vec3& colour = petals[std::size_t(i * 7 + i / 9) % 5];
        m.quadOut(foot - Vec3{.010f, .1f, 0}, foot + Vec3{.010f, -.1f, 0}, top + Vec3{.008f, 0, 0}, top - Vec3{.008f, 0, 0}, stalk, foot - Vec3{0, 0, 1.f});
        for (int k = 0; k < 2; ++k) { // zwei gekreuzte Rauten, nach oben offen
            const float t = 1.5708f * float(k) + a;
            const Vec3 side{size * std::cos(t), .018f, size * std::sin(t)}, cross{-.55f * size * std::sin(t), .0f, .55f * size * std::cos(t)};
            m.quadOut(top - Vec3{side.x, -side.y, side.z}, top + cross, top + side, top - cross, colour, top - Vec3{0, 1.f, 0});
        }
    }
    return m.data;
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::project::ModelSolid;
    using fuhgame::project::ModelStand;
    using fuhgame::runtime::Model;
    Model lime{"dorflinde", {limeSquare()}, 0.f}, spring{"brunnenhaus", {springHouse()}, 0.f}, home{"berghuette", {hut()}, 0.f}, meadow{"blumenwiese", {flowers()}, 0.f};
    lime.lamp = {{squareAside, 2.9f, 0}, {1.f, .72f, .36f}, 6.f, 17.f};
    spring.lamp = {{0, 2.0f, 0}, {.55f, .90f, 1.f}, 4.f, 13.f};
    home.lamp = props::flame(3.4f, 2.2f, 6.f, 15.f);
    home.solid = ModelSolid::Mesh;
    lime.solid = spring.solid = ModelSolid::Box;
    meadow.stand = ModelStand::Lean;
    return {lime, spring, home, meadow};
}

} // namespace towerdefense::oberland
