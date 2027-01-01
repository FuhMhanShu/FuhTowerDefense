// Belagerungsgeräte: ausschließlich visuelle Modelle, ohne Spielwerte oder Laufzeitregeln.
// Ursprung am Boden, Vorderseite -Z; Maße in Metern, Stufen 1 bis 3.
#pragma once

#include <fuhgame/project/model_mesh.hpp>
#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace towerdefense::siegemodels {

using fuhgl::math::Vec3;
using fuhgl::render::MeshData;
using fuhglgraphics::procedural::MeshBuilder;
using fuhgame::project::ModelMesh;

enum class Device { Blide, Rammbock, Sturmleiter, Schutzwand };
inline constexpr std::array<Device, 4> devices{Device::Blide, Device::Rammbock, Device::Sturmleiter, Device::Schutzwand};
inline constexpr int actionFrames = 16;
inline constexpr int triangleBudget = 1200;
inline constexpr float pi = 3.14159265358979323846f;

// Dieselben Farben wie die Türme und Kulisse (materials.hpp). Holzmaserung,
// Brettfugen und Metallrelief kommen aus der bestehenden Texturpipeline.
inline const Vec3 timber{.30f, .17f, .10f}, planks{.66f, .45f, .27f},
    darkPlanks{.36f, .21f, .09f}, iron{.24f, .25f, .28f}, hide{.62f, .52f, .33f},
    binding{.72f, .54f, .32f}, trim{.75f, .58f, .18f};

inline const char* id(Device device) {
    switch (device) {
        case Device::Blide: return "blide";
        case Device::Rammbock: return "rammbock";
        case Device::Sturmleiter: return "sturmleiter";
        case Device::Schutzwand: return "schutzwand";
    }
    return "";
}
inline std::string name(Device device, int level) {
    return std::string("belagerung-") + id(device) + "-" + std::to_string(level);
}

// Quader mit voller Kantenlänge. Balken liegen in der YZ-Ebene (X bleibt
// quer), damit diagonale Streben echte rechteckige Holzquerschnitte haben.
inline void box(MeshBuilder& mesh, Vec3 center, Vec3 size, Vec3 color) {
    mesh.box(center, size * .5f, color);
}
inline void beam(MeshBuilder& mesh, Vec3 from, Vec3 to, float width, float depth, Vec3 color) {
    const Vec3 sideways{width * .5f, 0, 0};
    const Vec3 axis = fuhgl::math::normalize(to - from);
    const Vec3 normal{0, -axis.z * depth * .5f, axis.y * depth * .5f};
    const Vec3 corners[]{from - sideways - normal, from + sideways - normal,
        from + sideways + normal, from - sideways + normal,
        to - sideways - normal, to + sideways - normal,
        to + sideways + normal, to - sideways + normal};
    mesh.hexa(corners, color);
}
inline void rod(MeshBuilder& mesh, Vec3 from, Vec3 to, float radius, Vec3 color, int sides = 6) {
    mesh.cylinder(from, to, radius, radius, sides, color);
}

// Scheibenräder mit strukturierten Brettern statt modellierter Holzfugen.
// Ein Eisenreif bildet nur bei der höheren Stufe eine zusätzliche Silhouette.
inline void wheels(MeshBuilder& mesh, float halfWidth, float radius, float halfLength, int level) {
    for (float z : {-halfLength, halfLength}) {
        rod(mesh, {-halfWidth, radius, z}, {halfWidth, radius, z}, .09f, iron);
        for (float side : {-1.f, 1.f}) {
            const float x = side * halfWidth;
            mesh.cylinder({x - .10f, radius, z}, {x + .10f, radius, z},
                          radius, radius, 12, level == 3 ? iron : darkPlanks);
            if (level == 3)
                rod(mesh, {x - .11f, radius, z}, {x + .11f, radius, z}, radius * .87f, planks, 12);
            rod(mesh, {x - .16f, radius, z}, {x + .16f, radius, z}, radius * .23f, iron, 8);
        }
    }
}

inline void blide(MeshBuilder& mesh, int level, float motion) {
    const float height = 2.4f + .35f * float(level - 1);
    const float length = 1.65f + .15f * float(level - 1);
    for (float side : {-1.f, 1.f}) {
        const float x = side * .85f;
        box(mesh, {x, .15f, 0}, {.28f, .30f, 3.6f}, timber);
        beam(mesh, {x, .3f, -1.55f}, {x, height, 0}, .23f, .23f, timber);
        beam(mesh, {x, .3f, 1.55f}, {x, height, 0}, .23f, .23f, timber);
        if (level >= 2) box(mesh, {x, height * .48f, 0}, {.27f, .22f, 1.7f}, darkPlanks);
        if (level == 3) box(mesh, {x, height - .12f, 0}, {.33f, .35f, .38f}, iron);
    }
    for (float z : {-1.35f, 1.35f}) box(mesh, {0, .23f, z}, {2.1f, .22f, .28f}, planks);
    rod(mesh, {-1.04f, height, 0}, {1.04f, height, 0}, .13f, iron, 10);
    const Vec3 pivot{0, height, 0};
    const float angle = -.48f + 2.72f * motion;
    const Vec3 along{0, std::sin(angle), std::cos(angle)};
    const Vec3 tip = pivot + along * length;
    const Vec3 shortEnd = pivot - along * .72f;
    beam(mesh, shortEnd, tip, .24f, .24f, timber);
    // Gegengewicht bleibt senkrecht; die Schleuder folgt dem Wurfarm.
    const Vec3 weight = shortEnd + Vec3{0, -.49f, 0};
    rod(mesh, shortEnd, weight, .045f, iron);
    box(mesh, weight, {.74f + .16f * float(level - 1), .65f, .62f}, darkPlanks);
    if (level >= 2) for (float x : {-.26f, .26f})
        box(mesh, weight + Vec3{x, 0, 0}, {.10f, .68f, .65f}, iron);
    const Vec3 sling = tip + Vec3{0, -.43f * (1.f - motion), -.42f * motion};
    rod(mesh, tip, sling, .023f, binding);
    box(mesh, sling, {.31f, .10f, .26f}, hide);
    if (level == 3) {
        box(mesh, {0, .39f, 1.35f}, {1.1f, .10f, .24f}, trim);
        rod(mesh, {-.68f, .7f, 1.12f}, {.68f, .7f, 1.12f}, .12f, iron);
    }
}

inline void rammbock(MeshBuilder& mesh, int level, float motion) {
    const float width = .91f + .10f * float(level - 1);
    const float radius = .43f;
    wheels(mesh, width, radius, 1.25f, level);
    for (float side : {-1.f, 1.f}) {
        const float x = side * width * .76f;
        box(mesh, {x, .7f, 0}, {.24f, .25f, 3.5f}, timber);
        for (float z : {-1.25f, 1.25f}) {
            box(mesh, {x, 1.54f, z}, {.22f, 1.6f, .23f}, timber);
            if (level >= 2) beam(mesh, {x, .83f, z * .5f}, {x, 2.25f, z}, .14f, .14f, planks);
        }
        box(mesh, {x, 2.28f, 0}, {.25f, .22f, 3.5f}, timber);
    }
    for (float z : {-1.25f, 1.25f}) box(mesh, {0, 2.28f, z}, {width * 1.8f, .23f, .24f}, timber);
    if (level >= 2) {
        // Zwei geneigte Dachflächen; Brettfugen gehören in die Textur.
        for (float side : {-1.f, 1.f}) {
            const float x = side * width;
            const Vec3 corners[]{{x, 2.29f, -1.75f}, {x, 2.29f, 1.75f}, {0, 2.84f, 1.75f}, {0, 2.84f, -1.75f},
                                 {x, 2.43f, -1.75f}, {x, 2.43f, 1.75f}, {0, 2.98f, 1.75f}, {0, 2.98f, -1.75f}};
            mesh.hexa(corners, level == 3 ? iron : darkPlanks);
        }
        if (level == 3) for (float side : {-1.f, 1.f})
            box(mesh, {side * width, 1.97f, 0}, {.12f, .48f, 3.4f}, planks);
    }
    const float shift = .48f - .98f * motion;
    const Vec3 front{0, 1.26f, -1.75f + shift}, back{0, 1.26f, 1.34f + shift};
    rod(mesh, front, back, .24f + .03f * float(level - 1), darkPlanks, 10);
    mesh.cylinder(front + Vec3{0, 0, -.23f}, front + Vec3{0, 0, .13f},
                  .22f, .31f, 10, iron);
    for (float z : {-.85f, .85f}) {
        rod(mesh, {0, 2.17f, z}, {0, 1.50f, z + shift}, .035f, binding);
        rod(mesh, {0, 1.26f, z + shift - .06f}, {0, 1.26f, z + shift + .06f}, .30f, iron, 10);
    }
}

inline void sturmleiter(MeshBuilder& mesh, int level, float motion) {
    const float length = 3.8f + .7f * float(level - 1), width = .58f + .09f * float(level - 1);
    const float angle = .76f + .61f * motion; // Aufrichten um die unteren Holme
    const Vec3 direction{0, std::sin(angle), -std::cos(angle)};
    for (float side : {-1.f, 1.f}) {
        const Vec3 foot{side * width, .13f, 0};
        beam(mesh, foot, foot + direction * length, .16f, .18f, timber);
        if (level >= 2) {
            beam(mesh, foot + direction * (length - .40f), foot + direction * length, .21f, .22f, iron);
            beam(mesh, foot, foot + direction * .32f, .21f, .22f, iron);
        }
    }
    const int rungs = 10 + 2 * (level - 1);
    for (int i = 1; i <= rungs; ++i) {
        const Vec3 center = Vec3{0, .13f, 0} + direction * (length * float(i) / float(rungs + 1));
        rod(mesh, center + Vec3{-width, 0, 0}, center + Vec3{width, 0, 0}, .065f, planks);
        if (level == 3 && i % 4 == 0) box(mesh, center, {width * 2.f, .13f, .15f}, iron);
    }
}

inline void schutzwand(MeshBuilder& mesh, int level, float motion) {
    const float width = 2.15f + .25f * float(level - 1), height = 1.85f + .22f * float(level - 1);
    const float tilt = .24f * motion;
    const Vec3 up{0, std::cos(tilt), -std::sin(tilt)};
    const Vec3 base{0, .30f, -.44f};
    const Vec3 top = base + up * height;
    beam(mesh, base, top, width, .18f, planks);
    for (float side : {-1.f, 1.f}) {
        const Vec3 offset{side * (width * .5f - .12f), 0, 0};
        beam(mesh, base + offset, top + offset, .20f, .24f, timber);
        box(mesh, {offset.x, .13f, .28f}, {.24f, .26f, 1.7f}, timber);
        beam(mesh, {offset.x, .26f, .94f}, base + offset + up * (height * .69f), .13f, .13f, darkPlanks);
    }
    for (float fraction : {.19f, .78f}) {
        const Vec3 middle = base + up * (height * fraction);
        beam(mesh, middle - up * .095f, middle + up * .095f, width + .05f, .25f, level == 3 ? iron : timber);
    }
    if (level >= 2) {
        // Lederauflage als eine Fläche statt einzelner Nähte oder Bretter.
        const Vec3 front{0, 0, -.13f};
        beam(mesh, base + up * .27f + front, top - up * .23f + front, width * .72f, .07f, hide);
    }
    if (level == 3) {
        beam(mesh, top - up * .12f, top + up * .08f, width + .1f, .30f, iron);
        const Vec3 middle = base + up * (.48f * height) + Vec3{0, 0, -.19f};
        beam(mesh, middle - up * .10f, middle + up * .10f, width * .78f, .10f, iron);
    }
}

// Aufziehen, schnelle Aktion, langsames Zurückgehen. Enden entsprechen der
// Ruhepose; der Host kann Einzelbilder oder den ganzen Clip anzeigen.
inline float actionPose(int frame) {
    if (frame <= 0 || frame >= actionFrames - 1) return 0.f;
    const float phase = float(frame) / float(actionFrames - 1);
    const auto smooth = [](float t) { return t * t * (3.f - 2.f * t); };
    if (phase <= .25f) return .14f * smooth(phase / .25f);
    if (phase <= .47f) return .14f + .86f * smooth((phase - .25f) / .22f);
    return 1.f - smooth((phase - .47f) / .53f);
}
inline MeshData mesh(Device device, int level, float motion = 0.f) {
    MeshBuilder builder;
    switch (device) {
        case Device::Blide: blide(builder, level, motion); break;
        case Device::Rammbock: rammbock(builder, level, motion); break;
        case Device::Sturmleiter: sturmleiter(builder, level, motion); break;
        case Device::Schutzwand: schutzwand(builder, level, motion); break;
    }
    return std::move(builder.data);
}
inline std::vector<ModelMesh> models() {
    std::vector<ModelMesh> result;
    result.reserve(devices.size() * 3 * 2);
    for (const auto device : devices) for (int level = 1; level <= 3; ++level) {
        const auto modelName = name(device, level);
        const MeshData rest = mesh(device, level);
        result.push_back({modelName, {rest}, 0.f});
        std::vector<MeshData> frames;
        frames.reserve(actionFrames);
        // Dieselben Vertex- und Indexdaten an beiden Clipgrenzen: getrennte
        // Berechnungen können trotz gleicher Pose je nach Compiler geringfügig
        // andere Gleitkommawerte ergeben (z. B. bei der geneigten Sturmleiter).
        frames.push_back(rest);
        for (int frame = 1; frame < actionFrames - 1; ++frame)
            frames.push_back(mesh(device, level, actionPose(frame)));
        frames.push_back(rest);
        result.push_back({modelName + "-aktion", std::move(frames), 0.f});
    }
    return result;
}

} // namespace towerdefense::siegemodels
