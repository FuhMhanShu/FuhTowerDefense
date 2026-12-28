// Der Drache unter Syrau: Rumpf, Hals und Schwanz sind Schläuche entlang einer Linie, Flügel und Zacken sitzen darauf. Jede Haltung ist ein
// Satz Zahlen (Pose), aus dem alle Bilder entstehen: Gang, Angriff mit Feuerstoß, Sterben und Schlaf auf dem Erz. Vorne ist +z, 1 = 1 m.
#pragma once

#include "kit.hpp"

#include <fuhgame/runtime/spawn.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace towerdefense::dragon {

using fuhgl::math::Vec3;
using fuhgl::render::MeshData;
using Frames = std::vector<MeshData>;

const Vec3 scale{.52f, .17f, .09f}, scaleDark{.30f, .09f, .07f}, belly{.80f, .60f, .30f}, spike{.23f, .42f, .33f}, skinWing{.62f, .26f, .12f}, horn{.86f, .80f, .64f},
    eye{1.f, .62f, .08f}, fire{1.f, .45f, .10f}, core{1.f, .84f, .30f}, throat{.36f, .05f, .05f},
    copper{.50f, .27f, .14f}, verdigris{.30f, .56f, .46f}, tin{.66f, .69f, .72f}, gold{.88f, .68f, .20f}, rock{.46f, .44f, .41f};

struct Pose {
    float step = 0.f;      ///< Gang, 0..1
    bool walking = false;
    float height = 1.55f;  ///< Mitte des Rumpfs über dem Boden
    float neck = .55f;     ///< 0 = am Boden, 1 = hoch aufgerichtet
    float reach = 0.f;     ///< Kopf stößt vor, Meter
    float side = 0.f;      ///< Kopf und Hals zur Seite
    float jaw = .08f;      ///< Maul offen, Radiant
    float wings = .15f;    ///< 0 = angelegt, 1 = ausgebreitet
    float tail = 0.f;      ///< Schwung des Schwanzes
    float curl = 0.f;      ///< 1 = eingerollt
    float roll = 0.f;      ///< kippt zur Seite, Radiant
    float flame = 0.f;     ///< Länge des Feuerstoßes, Meter
    float legs = 1.f;      ///< 0 = Beine angezogen
    bool eyes = true;
};

struct Ring { Vec3 at; float wide, high; };

/// Schlauch durch die Ringe; unten Bauchfarbe, oben im Wechsel zwei Schuppenfarben.
inline void tube(MeshData& to, const std::vector<Ring>& rings, int sides, bool bellied, const Vec3& top, const Vec3& other) {
    using namespace fuhgl::math;
    const auto frame = [&](std::size_t i, Vec3& right, Vec3& up) {
        const Vec3 way = normalize(rings[std::min(i + 1, rings.size() - 1)].at - rings[i > 0 ? i - 1 : 0].at);
        right = normalize(cross(Vec3{0, 1, 0}, std::fabs(way.y) > .97f ? Vec3{way.x, 0, way.z + .3f} : way));
        up = cross(way, right);
    };
    const auto point = [&](std::size_t i, int k, Vec3& normal) {
        Vec3 right, up;
        frame(i, right, up);
        const float a = 6.2831853f * float(k) / float(sides), x = std::cos(a), y = std::sin(a);
        normal = normalize(right * (x / std::max(rings[i].wide, .01f)) + up * (y / std::max(rings[i].high, .01f)));
        return rings[i].at + right * (x * rings[i].wide) + up * (y * rings[i].high);
    };
    for (std::size_t i = 0; i + 1 < rings.size(); ++i)
        for (int k = 0; k < sides; ++k) {
            const float middle = std::sin(6.2831853f * (float(k) + .5f) / float(sides));
            const Vec3 colour = bellied && middle < -.55f ? belly : (int(i) + k) % 3 == 0 ? other : top;
            const auto base = std::uint32_t(to.vertexCount());
            for (const auto& [ring, turn] : {std::pair<std::size_t, int>{i, k}, {i + 1, k}, {i + 1, k + 1}, {i, k + 1}}) {
                Vec3 n;
                const Vec3 p = point(ring, turn, n);
                to.vertices.insert(to.vertices.end(), {p.x, p.y, p.z, n.x, n.y, n.z, colour.x, colour.y, colour.z, float(turn) * .3f, float(ring) * .4f});
            }
            // Ringwinkel laufen von rechts nach oben (gegen den Uhrzeigersinn).
            // Erst Umfang, dann Längsrichtung ergibt eine nach außen zeigende Fläche,
            // passend zur analytischen Normale von point() und zum Normal Mapping.
            to.indices.insert(to.indices.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
        }
}
/// Fläche mit beiden Seiten.
inline void sheet(MeshData& to, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& colour) {
    const Vec3 n = fuhgl::math::normalize(fuhgl::math::cross(b - a, c - a));
    for (const float s : {1.f, -1.f}) {
        const auto base = std::uint32_t(to.vertexCount());
        for (const Vec3& p : {a, s > 0 ? b : c, s > 0 ? c : b})
            to.vertices.insert(to.vertices.end(), {p.x, p.y, p.z, n.x * s, n.y * s, n.z * s, colour.x, colour.y, colour.z, p.x, p.z + p.y * .5f});
        to.indices.insert(to.indices.end(), {base, base + 1, base + 2});
    }
}
inline void append(MeshData& to, const MeshData& from) {
    const auto base = std::uint32_t(to.vertexCount());
    to.vertices.insert(to.vertices.end(), from.vertices.begin(), from.vertices.end());
    for (const auto i : from.indices) to.indices.push_back(base + i);
}
inline Vec3 curve(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, float t) {
    const float u = 1.f - t;
    return a * (u * u * u) + b * (3.f * u * u * t) + c * (3.f * u * t * t) + d * (t * t * t);
}

inline MeshData shape(const Pose& p) {
    using namespace fuhgl::math;
    MeshData m;
    Kit kit;
    const float bob = p.walking ? .05f * std::sin(12.566371f * p.step) : 0.f, y = p.height + bob;
    const Vec3 hip{0, y, -1.35f}, chest{0, y + .16f * p.neck, 1.25f};

    // Rumpf
    std::vector<Ring> body;
    for (int i = 0; i <= 8; ++i) {
        const float t = float(i) / 8.f, bulge = std::sin(3.1415927f * (.14f + .74f * t));
        body.push_back({hip * (1.f - t) + chest * t + Vec3{0, .10f * std::sin(3.1415927f * t), 0}, .48f + .42f * bulge, .46f + .44f * bulge});
    }
    // Hals: steigt aus der Brust, eingerollt liegt der Kopf neben dem Rumpf
    const float up = 2.5f * p.neck;
    const Vec3 a = chest + Vec3{0, .05f, .2f};
    const Vec3 headAwake = chest + Vec3{p.side, .25f + up - .35f * p.reach, 1.75f + .5f * (1.f - p.neck) + p.reach}, headAsleep{1.75f, .42f, .75f};
    const Vec3 d = headAwake * (1.f - p.curl) + headAsleep * p.curl;
    const Vec3 b = a + Vec3{.35f * p.curl, .35f + .55f * p.neck, .95f + .5f * p.curl};
    const Vec3 c = d + Vec3{-p.side * .3f + .2f * p.curl, .15f + .25f * p.neck, -.95f * (1.f - p.curl) + 1.05f * p.curl};
    std::vector<Ring> neck;
    for (int i = 0; i <= 10; ++i) {
        const float t = float(i) / 10.f, thick = .58f - .30f * std::sqrt(t);
        neck.push_back({curve(a - Vec3{0, 0, .45f}, b, c, d, t), thick, thick * 1.06f});
    }
    // Schwanz
    std::vector<Ring> tail;
    for (int i = 0; i <= 14; ++i) {
        const float t = float(i) / 14.f, sway = p.tail * std::sin(2.6f * t + 6.2831853f * p.step) * t, thick = .52f * std::pow(1.f - t, .85f) + .035f;
        const Vec3 straight{sway, hip.y * (1.f - t) * (1.f - .6f * t) + .16f, hip.z + .3f - 4.6f * t};
        const float angle = -1.75f + 3.5f * t;
        const Vec3 curled{-1.95f * std::cos(angle * .9f) + .35f, .30f * (1.f - t) + .16f + (hip.y - .4f) * std::pow(1.f - t, 6.f), -.25f + 2.05f * std::sin(angle)};
        const float near = std::min(1.f, t * 5.f) * p.curl; // die Wurzel bleibt am Rumpf
        tail.push_back({straight * (1.f - near) + curled * near, thick, thick});
    }
    tube(m, body, 14, true, scale, scaleDark);
    tube(m, neck, 11, true, scale, scaleDark);
    tube(m, tail, 10, true, scale, scaleDark);
    { // Schwanzspitze: ein Blatt
        const Vec3 tip = tail.back().at, way = normalize(tip - tail[tail.size() - 3].at), side = normalize(cross(Vec3{0, 1, 0}, way));
        for (const float s : {-1.f, 1.f}) sheet(m, tip - way * .15f, tip + side * (s * .34f) + way * .12f, tip + way * .75f, spike);
    }
    // Zacken auf dem Rücken
    const auto spikes = [&](const std::vector<Ring>& line, std::size_t from, std::size_t to, float size) {
        for (std::size_t i = from; i < to; ++i) {
            const Vec3 way = normalize(line[i + 1].at - line[i > 0 ? i - 1 : 0].at), side = normalize(cross(Vec3{0, 1, 0}, way)), high = cross(way, side);
            const float big = size * (.75f + .25f * float(i % 2));
            const Vec3 foot = line[i].at + high * (line[i].high * .94f), tip = foot + high * big - way * (big * .45f);
            for (const float s : {-1.f, 1.f}) sheet(m, foot + way * (big * .42f), foot - way * (big * .42f), tip + side * (s * .02f), spike);
        }
    };
    spikes(neck, 2, 10, .34f);
    spikes(body, 1, 8, .46f);
    spikes(tail, 1, 13, .32f);

    // Kopf: Oberkopf mit Schnauze, Unterkiefer am Gelenk
    Vec3 look = normalize(Vec3{p.side * .35f, -.30f * p.neck - .10f, 1.f});
    if (p.curl > 0.f) look = normalize(look * (1.f - p.curl) + Vec3{-.15f, -.06f, -1.f} * p.curl);
    const Vec3 right = normalize(cross(Vec3{0, 1, 0}, look)), high = cross(look, right);
    const auto at = [&](float x, float h, float z) { return d + right * x + high * h + look * z; };
    tube(m, {{at(0, .02f, -.30f), .24f, .24f}, {at(0, .08f, .02f), .36f, .32f}, {at(0, .08f, .32f), .33f, .25f}, {at(0, .02f, .70f), .22f, .16f}, {at(0, .02f, 1.0f), .19f, .15f}, {at(0, -.01f, 1.14f), .06f, .06f}}, 10, false, scale, scaleDark);
    const float cj = std::cos(p.jaw), sj = std::sin(p.jaw);
    const auto jaw = [&](float x, float h, float z) { return at(x, -.14f + h * cj - z * sj, .05f + z * cj + h * sj); };
    tube(m, {{jaw(0, -.02f, -.05f), .24f, .11f}, {jaw(0, -.05f, .30f), .25f, .10f}, {jaw(0, -.04f, .68f), .17f, .075f}, {jaw(0, -.02f, .98f), .06f, .04f}}, 8, false, belly, scale);
    kit.add(kit::box(jaw(0, .035f, .42f), {.22f, .03f, .30f}), throat);
    for (const float s : {-1.f, 1.f}) {
        kit.add(kit::capsule(at(s * .20f, .30f, -.05f), at(s * .34f, .52f, -.45f), .085f, .055f), horn); // Hörner, zweimal geknickt
        kit.add(kit::capsule(at(s * .34f, .52f, -.45f), at(s * .36f, .60f, -.90f), .055f, .012f), horn);
        kit.add(kit::capsule(at(s * .32f, -.02f, -.05f), at(s * .52f, .0f, -.38f), .05f, .01f), horn);
        kit.add(kit::capsule(at(s * .20f, .30f, .38f), at(s * .27f, .31f, .05f), .055f, .075f), scaleDark); // Brauen
        if (p.eyes) {
            kit.add(kit::ball(at(s * .27f, .19f, .30f), .085f), eye);
            // Senkrechte, nicht leuchtende Pupille sitzt an derselben Kopfpose wie das Auge.
            const Vec3 pupil{.02f, .02f, .025f};
            const Vec3 center = at(s * .356f, .19f, .30f);
            sheet(m, center - high * .060f, center + look * .017f, center + high * .060f, pupil);
            sheet(m, center - high * .060f, center + high * .060f, center - look * .017f, pupil);
        }
        else kit.add(kit::capsule(at(s * .29f, .16f, .22f), at(s * .27f, .15f, .40f), .025f, .02f), scaleDark);
        kit.add(kit::ball(at(s * .10f, .14f, 1.02f), .045f), throat);
        for (int i = 0; i < 4; ++i) {
            const float z = .45f + .15f * float(i), w = .235f - .035f * float(i);
            kit.add(kit::capsule(at(s * w, -.06f, z), at(s * w, -.19f - (i == 3 ? .06f : 0.f), z + .01f), .032f, .006f), horn);
            if (p.jaw > .2f) kit.add(kit::capsule(jaw(s * (w - .03f), .02f, z - .08f), jaw(s * (w - .03f), .13f, z - .08f), .026f, .006f), horn);
        }
    }

    // Beine: Diagonalgang
    for (int i = 0; i < 4; ++i) {
        const bool front = i < 2;
        const float s = i % 2 ? 1.f : -1.f, phase = p.step + (front == (s > 0) ? 0.f : .5f);
        const float swing = p.walking ? std::sin(6.2831853f * phase) : 0.f, lift = p.walking ? std::max(0.f, std::cos(6.2831853f * phase)) : 0.f;
        const Vec3 hipAt = (front ? chest : hip) + Vec3{s * .62f, -.05f, front ? -.10f : .10f};
        const Vec3 foot = hipAt * (1.f - p.legs) + Vec3{s * (front ? 1.0f : 1.08f), .10f + .34f * lift, hipAt.z + .12f + .62f * swing} * p.legs + Vec3{s * .45f, -.35f, .45f} * (1.f - p.legs);
        const Vec3 grounded{foot.x, std::max(.09f, foot.y), foot.z};
        const Vec3 knee = (hipAt + grounded) * .5f + Vec3{s * .28f, .16f, front ? -.38f : .34f};
        tube(m, {{hipAt + Vec3{-s * .2f, .1f, 0}, .30f, .36f}, {hipAt, .36f, .42f}, {(hipAt + knee) * .5f, .27f, .31f}, {knee, .17f, .19f}, {(knee + grounded) * .5f, .13f, .14f}, {grounded + Vec3{0, .08f, 0}, .13f, .13f}}, 8, false, scale, scaleDark);
        kit.add(kit::ball(grounded + Vec3{0, 0, .10f}, {.21f, .11f, .27f}), scaleDark);
        for (int k = -1; k <= 1; ++k) kit.add(kit::capsule(grounded + Vec3{float(k) * .12f, .02f, .30f}, grounded + Vec3{float(k) * .16f, -.05f, .52f}, .05f, .01f), horn);
    }

    // Flügel: Arm, drei Finger, Haut mit Bögen dazwischen
    for (const float s : {-1.f, 1.f}) {
        const float open = p.wings, flap = p.walking ? .10f * std::sin(6.2831853f * p.step) : 0.f;
        const Vec3 root = chest + Vec3{s * .45f, .62f, -.45f};
        const Vec3 elbow = root + Vec3{s * (.35f + 1.05f * open), .55f + .70f * open + flap, -.55f + .25f * open};
        const Vec3 wrist = elbow + Vec3{s * (.05f + 1.35f * open), .05f + .55f * open + flap, .75f - .35f * open};
        kit.add(kit::capsule(root, elbow, .15f, .10f), scale);
        kit.add(kit::capsule(elbow, wrist, .10f, .07f), scale);
        kit.add(kit::capsule(wrist, wrist + Vec3{s * .05f, .22f, .22f}, .05f, .01f), horn);
        const Vec3 folded[4] = {{s * .10f, -.55f, -2.5f}, {s * .02f, -.75f, -2.2f}, {-s * .06f, -.85f, -1.8f}, {-s * .12f, -.80f, -1.3f}};
        const Vec3 spread[4] = {{s * 2.3f, -.25f, -.35f}, {s * 1.65f, -.85f, -1.45f}, {s * .65f, -1.05f, -2.0f}, {-s * .55f, -1.05f, -2.05f}};
        Vec3 tips[5];
        for (int i = 0; i < 4; ++i) {
            tips[i] = wrist + folded[i] * (1.f - open) + spread[i] * open;
            tips[i].y = std::max(tips[i].y, .12f);
            if (i < 3) kit.add(kit::capsule(wrist, tips[i], .05f, .012f), scaleDark);
        }
        tips[4] = chest * .35f + hip * .65f + Vec3{s * .55f, .35f, 0};
        for (int i = 0; i < 4; ++i) {
            const Vec3 hub = i < 3 ? wrist : elbow, sag = (tips[i] + tips[i + 1]) * .5f + (hub - (tips[i] + tips[i + 1]) * .5f) * .24f;
            sheet(m, hub, tips[i], sag, skinWing);
            sheet(m, hub, sag, tips[i + 1], skinWing * .86f);
        }
        sheet(m, wrist, elbow, tips[3], skinWing);
        sheet(m, elbow, root, tips[4], skinWing);
    }

    // Feuerstoß: drei Kegel ineinander, flackern je Bild
    if (p.flame > .1f)
        for (int i = 0; i < 9; ++i) {
            const float t = float(i) / 9.f, wave = std::sin(float(i) * 2.4f + p.step * 25.f), wide = (.10f + .55f * t) * (.8f + .2f * wave);
            const Vec3 mid = jaw(.16f * wave * t, .10f + .10f * wave * t, .85f + p.flame * t);
            kit.add(kit::ball(mid, {wide, wide * .9f, wide * 1.3f}), i % 3 == 0 ? core : i % 3 == 1 ? eye : fire);
        }
    append(m, kit.build().mesh);

    if (p.curl == 0.f) // Kopf und Vorderfüße am Punkt der Figur: Er steht Wilma gegenüber, nicht über ihr
        for (std::size_t v = 0; v + 10 < m.vertices.size(); v += MeshData::kFloatsPerVertex) m.vertices[v + 2] -= 4.9f;

    if (p.roll != 0.f) { // um die Längsachse am Boden
        const float cr = std::cos(p.roll), sr = std::sin(p.roll);
        for (std::size_t v = 0; v + 10 < m.vertices.size(); v += MeshData::kFloatsPerVertex)
            for (const std::size_t k : {std::size_t(0), std::size_t(3)}) {
                float &x = m.vertices[v + k], &h = m.vertices[v + k + 1];
                const float ox = x, oh = h;
                x = cr * ox - sr * oh;
                h = sr * ox + cr * oh;
            }
        float low = 0.f;
        for (std::size_t v = 0; v + 10 < m.vertices.size(); v += MeshData::kFloatsPerVertex) low = std::min(low, m.vertices[v + 1]);
        for (std::size_t v = 0; v + 10 < m.vertices.size(); v += MeshData::kFloatsPerVertex) m.vertices[v + 1] -= low * .85f;
    }
    return m;
}

inline float ease(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3.f - 2.f * t); }

/// Glockenerz: Kupfer mit Grünspan, Zinn und dazwischen Gold. Leer bleiben nur Krümel.
inline MeshData hoard(bool looted) {
    Kit m;
    const Vec3 kinds[] = {copper, copper, verdigris, tin, copper, gold};
    std::uint32_t dice = 2463534242u;
    const auto next = [&] { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return float(dice % 1000u) / 1000.f; };
    const int count = looted ? 14 : 95;
    for (int i = 0; i < count; ++i) {
        const float a = 6.2831853f * next(), r = 2.9f * std::sqrt(next()), size = .10f + .26f * next(), pile = looted ? 0.f : .62f * std::max(0.f, 1.f - r / 2.9f);
        m.add(kit::ball({r * std::cos(a), .04f + pile + size * .3f, r * std::sin(a)}, {size, size * .75f, size * .9f}), kinds[i % 6]);
    }
    if (!looted) m.add(kit::ball({0, .05f, 0}, {2.7f, .62f, 2.7f}), copper * .8f);
    return m.build().mesh;
}
/// Knochen mit Schild und Truhe: was die letzten Schatzsucher zurückließen.
inline MeshData bones(bool looted) {
    Kit m;
    const Vec3 old{.80f, .76f, .62f}, wood{.36f, .21f, .09f}, iron{.24f, .25f, .28f};
    for (int i = 0; i < 9; ++i) {
        const float a = .7f * float(i), r = .5f + .11f * float(i % 5);
        m.add(kit::capsule({r * std::cos(a), .09f, r * std::sin(a)}, {r * std::cos(a) + .4f * std::cos(a * 2.3f), .10f, r * std::sin(a) + .4f * std::sin(a * 2.3f)}, .045f, .04f), old);
    }
    for (int i = 0; i < 5; ++i) m.add(kit::capsule({-.75f + .16f * float(i), .08f, -.75f}, {-.80f + .16f * float(i), .48f, -.52f}, .03f, .02f), old); // Rippen
    m.add(kit::ball({-.95f, .17f, -.45f}, {.17f, .18f, .20f}), old);
    for (const float s : {-.07f, .07f}) m.add(kit::ball({-.95f + s, .19f, -.63f}, .045f), {.02f, .02f, .025f});
    m.add(kit::box({.9f, .35f, -.3f}, {.10f, .75f, .60f}), iron);
    if (looted) { m.add(kit::box({0, .22f, .35f}, {1.0f, .42f, .7f}), wood); m.add(kit::box({0, .62f, .75f}, {1.0f, .42f, .12f}), wood); return m.build().mesh; }
    m.add(kit::box({0, .30f, .35f}, {1.0f, .55f, .7f}), wood);
    m.add(kit::box({0, .60f, .35f}, {1.06f, .12f, .76f}), iron);
    for (int i = 0; i < 7; ++i) m.add(kit::ball({-.5f + .17f * float(i), .09f, -.12f - .05f * float(i % 3)}, .09f), gold);
    return m.build().mesh;
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::runtime::Model;
    Frames walk, attack, die, sleep;
    for (int i = 0; i < 16; ++i) {
        Pose p;
        p.walking = true, p.step = float(i) / 16.f, p.neck = .48f + .05f * std::sin(6.2831853f * p.step), p.side = .22f * std::sin(6.2831853f * p.step), p.tail = .85f;
        walk.push_back(shape(p));
    }
    for (int i = 0; i < 14; ++i) { // aufrichten, Flügel auf, vorstoßen und Feuer speien
        const float t = float(i) / 13.f, rear = ease(t / .35f) * (1.f - ease((t - .42f) / .2f)), breathe = ease((t - .42f) / .14f) * (1.f - ease((t - .84f) / .16f));
        Pose p;
        p.step = t, p.neck = .5f + .5f * rear - .22f * breathe, p.reach = -.25f * rear + .75f * breathe, p.jaw = .08f + .25f * rear + .72f * breathe, p.wings = .15f + .85f * std::max(rear, breathe * .9f), p.tail = .5f;
        p.flame = 3.4f * breathe;
        attack.push_back(shape(p));
    }
    for (int i = 0; i < 14; ++i) {
        const float t = float(i) / 13.f, up = std::sin(3.1415927f * std::min(1.f, t / .45f)), down = ease((t - .3f) / .6f);
        Pose p;
        p.neck = .5f + .45f * up * (1.f - down) - .48f * down, p.jaw = .5f * up + .30f * down, p.wings = .15f + .8f * up * (1.f - down) + .35f * down, p.height = 1.55f - .85f * down, p.legs = 1.f - .55f * down;
        p.roll = .38f * down, p.side = .7f * down, p.tail = .5f * (1.f - down), p.eyes = t < .8f;
        die.push_back(shape(p));
    }
    Pose dream;
    dream.curl = 1.f, dream.height = 1.0f, dream.neck = .1f, dream.legs = .25f, dream.wings = 0.f, dream.eyes = false, dream.jaw = .04f;
    sleep.push_back(shape(dream));
    sleep.push_back(Kit{}.build().mesh); // aufgewacht: Der Platz ist leer
    std::vector<Model> all;
    all.push_back(Model{"dragon", std::move(walk), 2.6f});
    all.push_back(Model{"dragon-attack", std::move(attack), 0.f});
    all.push_back(Model{"dragon-death", std::move(die), 0.f});
    all.push_back(Model{"dragon-sleep", std::move(sleep), 0.f});
    all.push_back(Model{"dragon-hoard", {hoard(false), hoard(true)}, 0.f});
    all.push_back(Model{"dragon-bones", {bones(false), bones(true)}, 0.f});
    return all;
}

} // namespace towerdefense::dragon
