// Zombie-Katapult: fahrbares Belagerungsgerät mit zwei Zombies als Mannschaft, dazu der Zombie im Flug.
// Bleibt außer Reichweite stehen; Reichweite, Schaden und wie oft ein Zombie fliegt stehen in balance.json (enemies.siege).
#pragma once

#include "kit.hpp"
#include "lighten.hpp"
#include "weapons.hpp"
#include "zombie.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace towerdefense::siege {

using fuhgl::math::Vec3;
using fuhgl::render::MeshData;
namespace sc = fuhgl::render::sculpt;
using Frames = std::vector<MeshData>;

constexpr float wheel = .7f, stride = wheel * 1.5707963f; // eine Vierteldrehung je Zyklus: Die acht Speichen schließen nahtlos an

inline Vec3 around(Vec3 p, Vec3 pivot, float angle) { // um die X-Achse
    const Vec3 d = p - pivot;
    const float c = std::cos(angle), s = std::sin(angle);
    return pivot + Vec3{d.x, d.y * c - d.z * s, d.y * s + d.z * c};
}
/// Hängt ein Teil an: erst um `pivot` (X-Achse) gedreht, dann zur Seite gekippt, dann verschoben.
inline void append(MeshData& to, MeshData part, Vec3 at, float pitch = 0.f, Vec3 pivot = {}, float roll = 0.f) {
    const float c = std::cos(roll), s = std::sin(roll);
    for (std::size_t v = 0; v + 10 < part.vertices.size(); v += MeshData::kFloatsPerVertex) {
        float* f = &part.vertices[v];
        Vec3 p = around({f[0], f[1], f[2]}, pivot, pitch), n = around({f[3], f[4], f[5]}, {}, pitch);
        p = {p.x * c - p.y * s, p.x * s + p.y * c, p.z}; // Rolle: kippt zur Seite
        n = {n.x * c - n.y * s, n.x * s + n.y * c, n.z};
        f[0] = p.x + at.x; f[1] = p.y + at.y; f[2] = p.z + at.z;
        f[3] = n.x; f[4] = n.y; f[5] = n.z;
    }
    const auto first = unsigned(to.vertexCount());
    to.vertices.insert(to.vertices.end(), part.vertices.begin(), part.vertices.end());
    for (const unsigned index : part.indices) to.indices.push_back(first + index);
}

inline MeshData wheelMesh() { // Mitte im Ursprung, Achse entlang X
    Kit m;
    for (int i = 0; i < 12; ++i) {
        const float a = .5235988f * float(i), b = a + .5235988f;
        m.add(kit::capsule({0, wheel * .9f * std::cos(a), wheel * .9f * std::sin(a)}, {0, wheel * .9f * std::cos(b), wheel * .9f * std::sin(b)}, .075f, .075f), weapons::wood);
    }
    for (int i = 0; i < 8; ++i) {
        const float a = .7853982f * float(i);
        m.add(kit::capsule({0, 0, 0}, {0, wheel * .88f * std::cos(a), wheel * .88f * std::sin(a)}, .04f, .035f), weapons::beam);
    }
    m.add(kit::ball({0, 0, 0}, {.13f, .14f, .14f}), weapons::iron);
    return m.build().mesh;
}

/// Gestell ohne Arm und Räder. Schädel, Rippen und Fetzen zeigen: Das hat kein Mensch gebaut.
inline MeshData frameMesh() {
    using namespace weapons;
    const Vec3 bone{.80f, .74f, .56f}, cloth{.27f, .06f, .12f};
    Kit m;
    for (const float s : {-1.f, 1.f}) {
        m.add(kit::box({s * .62f, .78f, .15f}, {.2f, .26f, 3.1f}), wood);
        m.add(kit::box({s * .62f, 1.62f, -.45f}, {.2f, 1.6f, .22f}), beam);
        m.add(kit::capsule({s * .62f, 2.2f, -.45f}, {s * .62f, .85f, -1.3f}, .075f, .075f), beam);
        m.add(kit::capsule({s * .62f, 1.9f, -.45f}, {s * .62f, .85f, .65f}, .075f, .075f), beam);
        m.add(kit::capsule({s * .62f, 2.38f, -.45f}, {s * .74f, 2.95f, -.6f}, .07f, .015f), bone); // Hörner
        m.add(kit::ball({s * .62f, 1.1f, -1.45f}, {.15f, .17f, .16f}), bone); // Schädel vorn auf den Holmen
        for (const float e : {-.055f, .055f}) m.add(kit::ball({s * .62f + e, 1.12f, -1.59f}, .035f), Vec3{.50f, 1.f, .20f});
        m.add(kit::box({s * .75f, 1.35f, .1f}, {.03f, .75f, .34f}), cloth);
    }
    for (const float z : {-1.2f, 1.45f}) m.add(kit::box({0, .76f, z}, {1.45f, .2f, .2f}), wood);
    for (const float z : {-.95f, 1.15f}) m.add(kit::capsule({-.95f, wheel, z}, {.95f, wheel, z}, .07f, .07f), iron);
    m.add(kit::capsule({-.75f, 2.2f, -.45f}, {.75f, 2.2f, -.45f}, .12f, .12f), wood); // Querbalken
    m.add(kit::capsule({-.28f, 2.2f, -.43f}, {.28f, 2.2f, -.43f}, .17f, .17f), rope);
    m.add(kit::capsule({-.55f, .95f, -.45f}, {.55f, .95f, -.45f}, .17f, .17f), rope); // gedrehtes Seilbündel
    m.add(kit::capsule({-.75f, 1.05f, 1.35f}, {.75f, 1.05f, 1.35f}, .1f, .1f), beam); // Winde
    for (int i = 0; i < 4; ++i) m.add(kit::capsule({-.3f + .2f * float(i), .95f, -1.32f}, {-.3f + .2f * float(i), 1.5f - .08f * float(i % 2), -1.38f}, .05f, .012f), bone);
    return m.build().mesh;
}

/// Wurfarm, `swing` 0 = gespannt, 1 = am Querbalken.
inline MeshData armMesh(float swing, bool loaded) {
    using namespace weapons;
    const float a = .05f + 1.5f * swing;
    const Vec3 root{0, .95f, -.45f}, along{0, std::sin(a), std::cos(a)}, up{0, along.z, -along.y}, tip = root + along * 2.2f;
    Kit m;
    m.add(kit::capsule(root, tip, .11f, .08f), beam);
    m.add(kit::ball(tip, {.36f, .2f, .36f}), wood);
    if (swing < .9f) m.add(kit::capsule(tip, {0, 1.05f, 1.35f}, .025f, .025f), rope);
    if (loaded) m.add(kit::ball(tip + up * .28f, {.3f, .28f, .3f}), rock);
    return m.build().mesh;
}

inline sc::Model crewBody() { return lighten(zombie::sculpt().build(.022f, zombie::paint), .0050f, true); }

inline Vec3 place(float side) { return {side * 1.45f, 0.f, 1.25f}; }

inline Frames walkFrames(const sc::Model& body, int n = 16) {
    const auto crew = zombie::posed(body, n, zombie::walk, float(n));
    const MeshData frame = frameMesh(), rim = wheelMesh(), arm = armMesh(0.f, true);
    Frames frames;
    for (int k = 0; k < n; ++k) {
        MeshData mesh = frame;
        append(mesh, arm, {});
        for (const float s : {-1.f, 1.f}) {
            for (const float z : {-.95f, 1.15f}) append(mesh, rim, {s * .92f, wheel, z}, -1.5707963f * float(k) / float(n));
            append(mesh, crew[std::size_t((k + (s > 0 ? n / 2 : 0)) % n)], place(s));
        }
        frames.push_back(std::move(mesh));
    }
    return frames;
}

/// Eine Runde je Wurf, Beginn beim Loslassen: Arm schnellt hoch, die Mannschaft zieht ihn herunter und lädt.
inline Frames throwFrames(const sc::Model& body, int n = 18) {
    const auto crew = zombie::posed(body, 9, zombie::attack, 8.f);
    const MeshData frame = frameMesh(), rim = wheelMesh();
    Frames frames;
    for (int k = 0; k < n; ++k) {
        const float ph = float(k) / float(n), swing = ph < .1f ? .55f + 4.5f * ph : ph < .25f ? 1.f : std::max(0.f, 1.f - (ph - .25f) / .55f);
        MeshData mesh = frame;
        append(mesh, armMesh(std::min(1.f, swing), ph > .85f), {});
        for (const float s : {-1.f, 1.f}) {
            for (const float z : {-.95f, 1.15f}) append(mesh, rim, {s * .92f, wheel, z});
            append(mesh, crew[std::size_t((k + (s > 0 ? 4 : 0)) % 9)], place(s));
        }
        frames.push_back(std::move(mesh));
    }
    return frames;
}

/// Bricht zusammen: Das Gestell sackt durch, die Räder kippen weg, die Mannschaft fällt um.
inline Frames dieFrames(const sc::Model& body, int n = 12) {
    const auto crew = zombie::posed(body, n, zombie::die, float(n - 1));
    const MeshData frame = frameMesh(), rim = wheelMesh(), arm = armMesh(.35f, false);
    Frames frames;
    for (int k = 0; k < n; ++k) {
        const float ph = float(k) / float(n - 1), fall = ph * ph;
        MeshData mesh;
        append(mesh, frame, {0.f, -.62f * fall, 0.f}, -.16f * fall, {0.f, .7f, 1.4f}, .14f * fall);
        append(mesh, arm, {.35f * fall, -.75f * fall, .3f * fall}, 0.f, {}, -.5f * fall);
        for (const float s : {-1.f, 1.f}) {
            for (const float z : {-.95f, 1.15f}) append(mesh, rim, {s * (.92f + .75f * ph), wheel * (1.f - fall) + .09f, z * (1.f + .25f * ph)}, .9f * ph, {}, s * 1.45f * fall);
            append(mesh, crew[std::size_t(k)], place(s));
        }
        frames.push_back(std::move(mesh));
    }
    return frames;
}

/// Der geworfene Zombie überschlägt sich mit rudernden Armen; der Ursprung liegt in seiner Mitte.
inline Frames flyFrames(const sc::Model& body, int n = 10) {
    const auto poses = zombie::posed(body, n, zombie::attack, float(n));
    Frames frames;
    for (int k = 0; k < n; ++k) {
        MeshData mesh;
        append(mesh, poses[std::size_t(k)], {0.f, -.95f, 0.f}, -6.2831853f * float(k) / float(n), {0.f, .95f, 0.f});
        frames.push_back(std::move(mesh));
    }
    return frames;
}

} // namespace towerdefense::siege
