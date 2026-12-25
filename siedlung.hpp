// Häuser der Straße „Am Milmesgrund“ in Plauen. Die Dachflächen kommen aus der Landesvermessung
// (assets/geo/milmesgrund_haeuser.json, gebaut von tools/make_milmesgrund.py); Wände, Fenster, Türen und Farben sind erfunden.
// Je Gruppe zwei Modelle: „siedlung-N“ (Putz als Textur, Fenster und Kleinteile) und „siedlung-N-dach“ (Ziegel als Textur).
#pragma once

#include "lighten.hpp"

#include <fuhglgraphics/io/json.hpp>
#include <fuhglgraphics/procedural/building_materials.hpp>
#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace towerdefense::siedlung {

using fuhgl::math::Vec3;
using Builder = fuhglgraphics::procedural::MeshBuilder;
using Json = fuhglgraphics::io::Json;

/// Wo die Hausdaten liegen; main.cpp setzt den Projektordner davor.
inline std::string& file() { static std::string path = "assets/geo/milmesgrund_haeuser.json"; return path; }

const Vec3 frame{.95f, .95f, .93f}, pane{.13f, .19f, .25f}, plinth{.46f, .44f, .41f}, zinc{.62f, .65f, .70f}, brick{.44f, .15f, .09f}, woodwork{.36f, .21f, .09f},
    shade{.80f, .80f, .77f}, solar{.05f, .08f, .16f}, step{.64f, .61f, .56f};

struct Face { std::vector<Vec3> points, eaves; Vec3 normal; std::vector<bool> open; }; // open: hier endet das Dach
struct Wall { Vec3 a, b; std::vector<Vec3> top; Vec3 out; bool hidden = false; };       // von a nach b am Boden, `out` zeigt nach draußen

inline float cross2(float ax, float az, float bx, float bz) { return ax * bz - az * bx; }
inline float flat(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

inline bool inside(const std::vector<Vec3>& ring, float x, float z) {
    bool hit = false;
    for (std::size_t i = 0, k = ring.size() - 1; i < ring.size(); k = i++)
        if ((ring[i].z > z) != (ring[k].z > z) && x < (ring[k].x - ring[i].x) * (z - ring[i].z) / (ring[k].z - ring[i].z) + ring[i].x) hit = !hit;
    return hit;
}
/// Höhe der Dachebene über (x, z).
inline float level(const Face& f, float x, float z) { return f.points[0].y - (f.normal.x * (x - f.points[0].x) + f.normal.z * (z - f.points[0].z)) / f.normal.y; }

/// Newell-Normale nach oben; Punkte danach so gedreht, dass „außen“ rechts liegt.
inline bool finish(Face& f) {
    Vec3 n{0, 0, 0};
    const auto count = f.points.size();
    for (std::size_t i = 0; i < count; ++i) {
        const Vec3 &a = f.points[i], &b = f.points[(i + 1) % count];
        n = n + Vec3{(a.y - b.y) * (a.z + b.z), (a.z - b.z) * (a.x + b.x), (a.x - b.x) * (a.y + b.y)};
    }
    if (fuhgl::math::length(n) < .5f) return false;
    n = fuhgl::math::normalize(n);
    if (n.y < 0) { std::reverse(f.points.begin(), f.points.end()); n = n * -1.f; }
    f.normal = n;
    return n.y > .12f; // Wände im Datensatz auslassen
}

/// Dreiecke eines einfachen Vielecks (Ohren abschneiden), Reihenfolge wie `ring`.
inline std::vector<unsigned> triangles(const std::vector<Vec3>& ring) {
    std::vector<unsigned> left, out;
    for (unsigned i = 0; i < ring.size(); ++i) left.push_back(i);
    float area = 0.f;
    for (std::size_t i = 0, k = ring.size() - 1; i < ring.size(); k = i++) area += cross2(ring[k].x, ring[k].z, ring[i].x, ring[i].z);
    const float s = area < 0 ? -1.f : 1.f;
    int guard = 400;
    while (left.size() > 3 && guard-- > 0) {
        bool cut = false;
        for (std::size_t i = 0; i < left.size() && !cut; ++i) {
            const unsigned ia = left[(i + left.size() - 1) % left.size()], ib = left[i], ic = left[(i + 1) % left.size()];
            const Vec3 &a = ring[ia], &b = ring[ib], &c = ring[ic];
            if (s * cross2(b.x - a.x, b.z - a.z, c.x - b.x, c.z - b.z) <= 0.f) continue;
            bool empty = true;
            for (const unsigned i2 : left)
                if (i2 != ia && i2 != ib && i2 != ic && inside({a, b, c}, ring[i2].x, ring[i2].z)) empty = false;
            if (!empty) continue;
            out.insert(out.end(), {ia, ib, ic});
            left.erase(left.begin() + std::ptrdiff_t(i));
            cut = true;
        }
        if (!cut) left.erase(left.begin()); // drei Punkte auf einer Linie
    }
    if (left.size() == 3) out.insert(out.end(), {left[0], left[1], left[2]});
    return out;
}

/// Fläche mit eigener Normalen und Texturkoordinaten in Metern (u waagerecht, v den Hang hinauf).
inline void slab(Builder& to, const std::vector<Vec3>& ring, const Vec3& normal, const Vec3& colour, bool below = false) {
    Vec3 across = std::hypot(normal.x, normal.z) > .02f ? fuhgl::math::normalize(Vec3{normal.z, 0, -normal.x}) : Vec3{1, 0, 0};
    Vec3 up = fuhgl::math::cross(across, normal);
    if (up.y < 0) up = up * -1.f, across = across * -1.f;
    const Vec3 n = below ? normal * -1.f : normal;
    const unsigned first = to.vertexCount();
    for (const auto& p : ring) to.vertex(p, n, colour, fuhgl::math::dot(p, across), fuhgl::math::dot(p, up));
    const auto index = triangles(ring);
    for (std::size_t i = 0; i + 2 < index.size(); i += 3) {
        const Vec3 turn = fuhgl::math::cross(ring[index[i + 1]] - ring[index[i]], ring[index[i + 2]] - ring[index[i]]);
        const bool keep = fuhgl::math::dot(turn, n) > 0;
        to.data.indices.insert(to.data.indices.end(), {first + index[i], first + index[keep ? i + 1 : i + 2], first + index[keep ? i + 2 : i + 1]});
    }
}

/// Dachüberstand: jede offene Kante rückt nach außen, gemeinsame Kanten bleiben.
inline void overhang(Face& f, float reach) {
    const auto count = f.points.size();
    f.eaves = f.points;
    float area = 0.f;
    for (std::size_t i = 0, k = count - 1; i < count; k = i++) area += cross2(f.points[k].x, f.points[k].z, f.points[i].x, f.points[i].z);
    const float s = area > 0 ? 1.f : -1.f;
    const auto outward = [&](std::size_t i) {
        const Vec3 &a = f.points[i], &b = f.points[(i + 1) % count];
        const float l = std::max(1e-4f, flat(a, b));
        return Vec3{s * (b.z - a.z) / l, 0, -s * (b.x - a.x) / l};
    };
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t before = (i + count - 1) % count;
        const Vec3 n0 = outward(before), n1 = outward(i);
        const float d0 = f.open[before] ? reach : 0.f, d1 = f.open[i] ? reach : 0.f, det = n0.x * n1.z - n0.z * n1.x;
        Vec3 move = std::fabs(det) > .2f ? Vec3{(d0 * n1.z - d1 * n0.z) / det, 0, (n0.x * d1 - n1.x * d0) / det} : (d0 > d1 ? n0 * d0 : n1 * d1);
        if (const float l = fuhgl::math::length(move); l > reach * 2.f) move = move * (reach * 2.f / l);
        Vec3& p = f.eaves[i];
        p.x += move.x; p.z += move.z;
        p.y = level(f, p.x, p.z);
    }
}

inline Vec3 colour(const Json& j) { return {float(j[0].number), float(j[1].number), float(j[2].number)}; }

struct Look { int near = 0; Vec3 wall, roof; unsigned seed = 0; };

/// Bauteil an einer Wand: Mitte `at` auf der Wand, `half` = halbe Breite, halbe Höhe, halbe Tiefe.
inline void onWall(Builder& to, const Wall& w, float t, float y, const Vec3& half, float out, const Vec3& colour) {
    const Vec3 along = fuhgl::math::normalize(w.b - w.a), m = w.a + along * t + w.out * out + Vec3{0, y - w.a.y, 0};
    Vec3 c[8];
    int i = 0;
    for (const float v : {-1.f, 1.f})
        for (const auto& [h, d] : {std::pair{-1.f, -1.f}, {1.f, -1.f}, {1.f, 1.f}, {-1.f, 1.f}}) c[i++] = m + along * (h * half.x) + w.out * (d * half.z) + Vec3{0, v * half.y, 0};
    to.hexa(c, colour);
}
inline void sheet(Builder& to, const Wall& w, float t, float y, float hw, float hh, float out, const Vec3& colour) {
    const Vec3 along = fuhgl::math::normalize(w.b - w.a), m = w.a + along * t + w.out * out + Vec3{0, y - w.a.y, 0}, r = along * hw, u{0, hh, 0};
    to.quadOut(m - r - u, m + r - u, m + r + u, m - r + u, colour, m - w.out);
}

inline void window(Builder& to, const Wall& w, float t, float y, float hw, float hh, const Look& look, bool shutter) {
    if (look.near == 2) { sheet(to, w, t, y, hw, hh, .03f, pane); return; }
    if (look.near == 1) { sheet(to, w, t, y, hw + .08f, hh + .08f, .02f, frame); sheet(to, w, t, y, hw, hh, .04f, pane); return; }
    // Laibung, Glas, Rahmen, Sprosse, Fensterbank
    sheet(to, w, t, y, hw + .09f, hh + .09f, .012f, shade);
    sheet(to, w, t, y, hw, hh, .03f, pane);
    for (const float s : {-1.f, 1.f}) {
        onWall(to, w, t + s * (hw - .03f), y, {.045f, hh, .03f}, .04f, frame);
        onWall(to, w, t, y + s * (hh - .03f), {hw, .045f, .03f}, .04f, frame);
    }
    if (hw > .5f) onWall(to, w, t, y, {.04f, hh, .03f}, .04f, frame);
    onWall(to, w, t, y - hh - .05f, {hw + .12f, .03f, .11f}, .08f, zinc);
    if (shutter) onWall(to, w, t, y + hh * .66f, {hw - .05f, hh * .33f, .015f}, .055f, shade); // halb geschlossener Rollladen
}

inline float topAt(const Wall& w, float t) {
    float best = -1e9f;
    for (std::size_t i = 0; i + 1 < w.top.size(); i += 2) {
        const float a = flat(w.a, w.top[i]), b = flat(w.a, w.top[i + 1]);
        if (t < std::min(a, b) - .01f || t > std::max(a, b) + .01f) continue;
        const float s = std::fabs(b - a) < .01f ? 0.f : (t - a) / (b - a);
        best = std::max(best, w.top[i].y + s * (w.top[i + 1].y - w.top[i].y));
    }
    return best;
}

inline void build(const Json& house, Builder& plaster, Builder& rest, Builder& tiles) {
    Look look;
    look.near = int(house.at("near").number);
    look.wall = colour(house.at("wall"));
    look.roof = colour(house.at("roof"));
    look.seed = unsigned(house.at("seed").number);
    const auto dice = [&](unsigned k) { unsigned v = (look.seed ^ (k * 2654435761u)) * 2246822519u; v ^= v >> 15; return float(v % 1000u) / 1000.f; };
    const std::string kind = house.at("kind").str;
    const float bottom = float(house.at("ground")[0].number), ground = float(house.at("ground")[1].number);
    const Vec3 front{float(house.at("front")[0].number), 0, float(house.at("front")[1].number)};
    std::vector<Face> faces;
    for (const auto& ring : house.at("roofs").arr) {
        Face f;
        for (const auto& p : ring.arr) {
            const Vec3 q = colour(p);
            if (f.points.empty() || flat(f.points.back(), q) > .05f) f.points.push_back(q);
        }
        while (f.points.size() > 3 && flat(f.points.front(), f.points.back()) < .05f) f.points.pop_back();
        if (f.points.size() >= 3 && finish(f)) faces.push_back(std::move(f));
    }
    if (faces.empty()) return;

    // Welche Kanten sind frei? Dort hängt das Dach über, darunter steht eine Wand.
    std::vector<Wall> walls;
    Vec3 middle{0, 0, 0};
    float highest = -1e9f, count = 0;
    for (const auto& f : faces) for (const auto& p : f.points) { middle = middle + p; ++count; highest = std::max(highest, p.y); }
    middle = middle * (1.f / count);
    for (auto& f : faces) {
        float area = 0.f;
        for (std::size_t i = 0, k = f.points.size() - 1; i < f.points.size(); k = i++) area += cross2(f.points[k].x, f.points[k].z, f.points[i].x, f.points[i].z);
        const float s = area > 0 ? 1.f : -1.f;
        for (std::size_t i = 0; i < f.points.size(); ++i) {
            const Vec3 &a = f.points[i], &b = f.points[(i + 1) % f.points.size()];
            const float l = std::max(1e-4f, flat(a, b));
            const Vec3 out{s * (b.z - a.z) / l, 0, -s * (b.x - a.x) / l}, m = (a + b) * .5f;
            bool shared = false, buried = false, wall = true;
            for (const auto& other : faces) {
                if (&other == &f || !inside(other.points, m.x + out.x * .12f, m.z + out.z * .12f)) continue;
                const float h = level(other, m.x, m.z) - m.y;
                if (std::fabs(h) < .25f) shared = true;
                else if (h > 0) buried = true, wall = false; // stößt an eine höhere Wand
                else buried = true;                          // steht über einem tieferen Dach
            }
            f.open.push_back(!shared && !buried && l > .25f);
            if (shared || !wall || l < .05f) continue;
            Wall w{a, b, {a, b}, out, buried};
            if (fuhgl::math::dot(fuhgl::math::cross(b - a, Vec3{0, 1, 0}), out) < 0) std::swap(w.a, w.b);
            walls.push_back(w);
        }
    }
    for (bool again = true; again;) { // Giebel: zwei schräge Kanten ergeben eine Wand
        again = false;
        for (std::size_t i = 0; i < walls.size() && !again; ++i)
            for (std::size_t k = 0; k < walls.size() && !again; ++k)
                if (i != k && walls[i].hidden == walls[k].hidden && flat(walls[i].b, walls[k].a) < .12f && fuhgl::math::dot(walls[i].out, walls[k].out) > .995f) {
                    walls[i].b = walls[k].b;
                    walls[i].top.insert(walls[i].top.end(), walls[k].top.begin(), walls[k].top.end());
                    walls.erase(walls.begin() + std::ptrdiff_t(k));
                    again = true;
                }
    }

    // Dach
    const bool red = house.at("red").boolean, home = kind == "haus";
    const Vec3 average = fuhglgraphics::procedural::roofAverageColor(fuhglgraphics::procedural::RoofMaterial::ClayTiles);
    Vec3 tint{look.roof.x / average.x, look.roof.y / average.y, look.roof.z / average.z};
    if (const float most = std::max({tint.x, tint.y, tint.z}); most > 2.6f) tint = tint * (2.6f / most); // graue Dächer: das Rot der Ziegeltextur ausgleichen
    const float thick = home ? .2f : .1f;
    for (auto& f : faces) {
        overhang(f, f.normal.y > .995f ? .12f : home ? .42f : .2f);
        const bool tiled = f.normal.y < .985f && (red || home || f.normal.y < .93f);
        slab(tiled ? tiles : rest, f.eaves, f.normal, tiled ? tint : look.roof);
        if (look.near == 2) continue;
        auto under = f.eaves;
        for (auto& p : under) p.y -= thick;
        slab(rest, under, f.normal, woodwork * 1.3f, true);
        for (std::size_t i = 0; i < f.eaves.size(); ++i) {
            if (!f.open[i]) continue;
            const Vec3 &a = f.eaves[i], &b = f.eaves[(i + 1) % f.eaves.size()], down{0, thick, 0};
            rest.quadOut(a - down, b - down, b, a, home ? frame * .9f : look.roof * .7f, middle);
            const Vec3 lift = f.normal * -.0f;
            (void)lift;
            const float l = flat(a, b);
            const bool eave = std::fabs(a.y - b.y) < .05f * l && f.normal.y < .985f && l > 1.5f;
            if (!eave || look.near == 2) continue;
            const Vec3 out = fuhgl::math::normalize(Vec3{f.normal.x, 0, f.normal.z}) * .07f, drop{0, -.08f, 0}; // Regenrinne
            rest.cylinder(a + out + drop, b + out + drop, .075f, .075f, look.near == 0 ? 6 : 4, zinc, false);
            if (look.near == 0 && home && dice(unsigned(i) + 90u) < .8f) { // Fallrohr an die Wand und hinunter
                const Vec3 way = fuhgl::math::normalize(b - a), top = a + way * .55f + out + drop, back = out * (-.38f / .07f);
                rest.cylinder(top, top + back + Vec3{0, -.35f, 0}, .045f, .045f, 5, zinc, false);
                rest.cylinder(top + back + Vec3{0, -.35f, 0}, {top.x + back.x, ground, top.z + back.z}, .045f, .045f, 5, zinc, false);
            }
        }
    }

    // Wände
    const float floor = ground + (home ? .55f : .05f);
    std::size_t entrance = walls.size();
    float best = 0.f;
    for (std::size_t i = 0; i < walls.size(); ++i) {
        const float l = flat(walls[i].a, walls[i].b), score = (fuhgl::math::dot(walls[i].out, front) + 1.1f) * std::min(l, 9.f);
        if (!walls[i].hidden && l > 2.4f && score > best && topAt(walls[i], l * .5f) > floor + 2.1f) best = score, entrance = i;
    }
    for (std::size_t i = 0; i < walls.size(); ++i) {
        const auto& w = walls[i];
        const float l = flat(w.a, w.b);
        const Vec3 along = fuhgl::math::normalize(Vec3{w.b.x - w.a.x, 0, w.b.z - w.a.z});
        const Vec3 paint = home || kind == "garage" ? look.wall : dice(3) < .5f ? Vec3{.66f, .45f, .27f} : look.wall * .92f;
        auto& skin = home || kind == "garage" ? plaster : dice(3) < .5f ? rest : plaster;
        for (std::size_t k = 0; k + 1 < w.top.size(); k += 2) {
            Vec3 a = w.top[k], b = w.top[k + 1];
            if (fuhgl::math::dot(b - a, along) < 0) std::swap(a, b);
            const float low = bottom - .6f, ua = flat(w.a, a), ub = flat(w.a, b);
            const unsigned first = skin.vertexCount();
            skin.vertex({a.x, low, a.z}, w.out, paint, ua, low);
            skin.vertex({b.x, low, b.z}, w.out, paint, ub, low);
            skin.vertex({b.x, b.y - .02f, b.z}, w.out, paint, ub, b.y);
            skin.vertex({a.x, a.y - .02f, a.z}, w.out, paint, ua, a.y);
            const bool turn = fuhgl::math::dot(fuhgl::math::cross(b - a, Vec3{0, 1, 0}), w.out) > 0;
            if (turn) skin.data.indices.insert(skin.data.indices.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
            else skin.data.indices.insert(skin.data.indices.end(), {first, first + 2, first + 1, first, first + 3, first + 2});
        }
        if (w.hidden || l < 1.2f) continue;
        const Wall at{{w.a.x, 0, w.a.z}, {w.b.x, 0, w.b.z}, w.top, w.out, false};
        if (home && look.near < 2) onWall(rest, at, l * .5f, (bottom - .6f + floor - .12f) * .5f, {l * .5f + .03f, (floor - .12f - bottom + .6f) * .5f, .03f}, 0.f, plinth); // Sockel
        if (kind == "garage" || (kind == "schuppen" && i == entrance)) {
            if (i != entrance) continue;
            const float high = std::min(2.15f, topAt(at, l * .5f) - ground - .25f);
            if (kind == "garage" || l > 4.5f) {
                const int gates = std::max(1, int(l / 2.9f));
                for (int g = 0; g < gates; ++g) {
                    const float t = l * (float(g) + .5f) / float(gates), hw = std::min(1.2f, l / float(gates) * .42f);
                    onWall(rest, at, t, ground + high * .5f, {hw, high * .5f, .03f}, .02f, dice(7) < .5f ? frame * .9f : Vec3{.40f, .30f, .22f});
                    if (look.near < 2) for (int r = 1; r < 4; ++r) onWall(rest, at, t, ground + high * float(r) / 4.f, {hw, .012f, .015f}, .05f, plinth);
                }
            } else if (high > 1.4f) onWall(rest, at, l * .5f, ground + high * .5f, {.45f, high * .5f, .03f}, .02f, woodwork);
            continue;
        }
        if (!home) {
            if (look.near == 0 && l > 2.2f && dice(unsigned(i) + 11u) < .5f && topAt(at, l * .5f) > ground + 2.1f) window(rest, at, l * .5f, ground + 1.45f, .4f, .32f, look, false);
            continue;
        }
        for (int row = 0; row < 5; ++row) {
            const float sill = floor + .95f + 2.75f * float(row);
            float from = l, to = 0.f; // hier reicht die Wand hoch genug
            for (float t = .3f; t < l - .29f; t += .1f)
                if (topAt(at, t) > sill + 1.5f) from = std::min(from, t), to = std::max(to, t);
            if (row > 0 && to - from < .9f) break;
            if (row == 0) from = 0.f, to = l;
            const int columns = std::max(1, int(std::lround((to - from - .3f) / (row == 0 ? 2.6f : 2.3f))));
            for (int c = 0; c < columns; ++c) {
                const float t = from + (to - from) * (float(c) + .5f) / float(columns);
                const bool door = i == entrance && row == 0 && c == columns / 2;
                const float hw = to - from < 1.6f ? .35f : dice(unsigned(i * 7 + std::size_t(c)) + 20u) < .3f ? .9f : .58f;
                if (door) {
                    onWall(rest, at, t, floor + 1.03f, {.62f, 1.08f, .05f}, .02f, frame);
                    onWall(rest, at, t, floor + 1.f, {.5f, 1.f, .05f}, .05f, dice(5) < .4f ? woodwork : dice(5) < .7f ? Vec3{.20f, .28f, .22f} : Vec3{.30f, .32f, .36f});
                    if (look.near == 2) continue;
                    sheet(rest, at, t, floor + 1.45f, .22f, .35f, .11f, pane);
                    onWall(rest, at, t + .4f, floor + 1.f, {.02f, .1f, .03f}, .13f, zinc);
                    for (int s = 0; s < 3; ++s) onWall(rest, at, t, floor - .16f - .18f * float(s), {.9f + .12f * float(s), .1f + .0f, .5f + .16f * float(s)}, .5f, step);
                    onWall(rest, at, t, floor + 2.4f, {1.05f, .05f, .55f}, .55f, zinc); // Vordach
                    if (look.near == 0) {
                        onWall(rest, at, t + .95f, floor + 1.9f, {.09f, .14f, .08f}, .1f, {1.f, .78f, .15f}); // Hauslampe
                        for (const float s : {-1.f, 1.f}) onWall(rest, at, t + s * 1.2f, ground + .2f, {.2f, .22f, .2f}, .55f, brick * 1.4f);
                        for (const float s : {-1.f, 1.f}) onWall(rest, at, t + s * 1.2f, ground + .62f, {.24f, .24f, .24f}, .55f, {.36f, .62f, .16f});
                    }
                    continue;
                }
                const float roof = std::min(topAt(at, t - hw), topAt(at, t + hw));
                if (sill + 1.25f > roof - .25f) continue;
                if (columns > 3 && dice(unsigned(i * 31 + std::size_t(row * 5 + c)) + 40u) < .15f) continue;
                window(rest, at, t, sill + .62f, hw, .62f, look, dice(unsigned(i * 17 + std::size_t(row * 9 + c)) + 60u) < .22f);
            }
        }
    }
    if (!home || look.near == 2) return;

    // Schornstein am First, Dachfenster, Solarplatten, Schüssel
    const Face* steep = nullptr;
    for (const auto& f : faces) {
        if (f.normal.y > .97f) continue;
        Vec3 low = f.points[0], high = f.points[0], centre{0, 0, 0};
        for (const auto& p : f.points) { if (p.y < low.y) low = p; if (p.y > high.y) high = p; centre = centre + p; }
        centre = centre * (1.f / float(f.points.size()));
        if (high.y > highest - .3f && !steep) {
            steep = &f;
            const Vec3 c{centre.x + (high.x - centre.x) * .45f, 0, centre.z + (high.z - centre.z) * .45f};
            if (inside(f.points, c.x, c.z)) {
                const float y = level(f, c.x, c.z);
                rest.post(c.x, c.z, y - 1.f, highest + .75f, .3f, .3f, brick);
                rest.post(c.x, c.z, highest + .75f, highest + .85f, .37f, .37f, step);
                rest.post(c.x, c.z, highest + .85f, highest + 1.1f, .12f, .12f, plinth);
            }
        }
        const Vec3 across = fuhgl::math::normalize(Vec3{f.normal.z, 0, -f.normal.x}), up = fuhgl::math::normalize(fuhgl::math::cross(f.normal, across));
        const Vec3 rise = up.y < 0 ? up * -1.f : up;
        const auto fits = [&](const Vec3& p) { return inside(f.points, p.x, p.z); };
        const auto plate = [&](const Vec3& m, float hw, float hh, float lift, const Vec3& tone) {
            const Vec3 at = m + f.normal * lift;
            rest.quadOut(at - across * hw - rise * hh, at + across * hw - rise * hh, at + across * hw + rise * hh, at - across * hw + rise * hh, tone, at - f.normal);
        };
        centre.y = level(f, centre.x, centre.z);
        if (f.normal.z > .3f && dice(71) < .38f) { // Süddach: Solarstrom
            for (int r = -1; r <= 1; ++r)
                for (int c = -4; c <= 4; ++c) {
                    const Vec3 m = centre + across * (1.08f * float(c)) + rise * (1.72f * float(r));
                    if (!fits(m + across * .9f + rise) || !fits(m - across * .9f + rise) || !fits(m + across * .9f - rise * 1.2f) || !fits(m - across * .9f - rise * 1.2f)) continue;
                    plate(m, .52f, .84f, .10f, zinc);
                    plate(m, .49f, .81f, .115f, solar);
                }
        } else if (look.near == 0)
            for (int c = -2; c <= 2; c += 2) {
                const Vec3 m = centre + across * (1.5f * float(c));
                if (dice(unsigned(c + 80)) < .45f || !fits(m + across) || !fits(m - across) || !fits(m + rise * 1.2f) || !fits(m - rise * 1.2f)) continue;
                plate(m, .47f, .68f, .08f, plinth * .6f);
                plate(m, .39f, .60f, .095f, pane * 1.5f);
            }
    }
}

struct Group { std::string name; fuhgl::render::MeshData rest, plaster, tiles; };

/// Gehwege, Einfahrten und Wege zum Haus: Bänder aus Punktpaaren (links, rechts), an das Gelände angelegt.
inline std::vector<Group> pavements(const Json& all) {
    std::vector<Group> out;
    const Vec3 average = fuhglgraphics::procedural::facadeAverageColor(fuhglgraphics::procedural::FacadeMaterial::Brick); // graues Pflaster aus Ziegeltextur
    for (const auto& part : all.at("paving").arr) {
        Builder top;
        for (const auto& band : part.at("bands").arr) {
            const Vec3 tone = colour(band.at("colour")), tint{tone.x / average.x, tone.y / average.y, tone.z / average.z};
            const auto& p = band.at("points").arr;
            for (std::size_t i = 0; i + 3 < p.size(); i += 2) {
                const Vec3 a = colour(p[i]), b = colour(p[i + 1]), c = colour(p[i + 3]), d = colour(p[i + 2]), deep{0, .35f, 0};
                const unsigned f = top.vertexCount();
                for (const auto& v : {a, b, c, d}) top.vertex(v, {0, 1, 0}, tint, v.x, v.z);
                const bool up = fuhgl::math::cross(b - a, c - a).y > 0;
                if (up) top.data.indices.insert(top.data.indices.end(), {f, f + 1, f + 2, f, f + 2, f + 3});
                else top.data.indices.insert(top.data.indices.end(), {f, f + 2, f + 1, f, f + 3, f + 2});
                const Vec3 m = (a + c) * .5f - Vec3{0, .3f, 0};
                top.quadOut(a, d, d - deep, a - deep, tint * .8f, m);
                top.quadOut(b, c, c - deep, b - deep, tint * .8f, m);
            }
        }
        out.push_back({part.at("model").str, {}, std::move(top.data), {}});
    }
    return out;
}

inline std::vector<Group> groups() {
    std::ifstream in(file(), std::ios::binary);
    if (!in) return {};
    const std::string text{std::istreambuf_iterator<char>(in), {}};
    std::string error;
    Json all;
    if (!fuhglgraphics::io::parseJson(text, all, &error)) return {};
    std::vector<Group> out;
    for (const auto& group : all.at("groups").arr) {
        Builder plaster, rest, tiles;
        for (const auto& house : group.at("houses").arr) build(house, plaster, rest, tiles);
        out.push_back({group.at("model").str, std::move(rest.data), std::move(plaster.data), std::move(tiles.data)});
    }
    for (auto& part : pavements(all)) out.push_back(std::move(part));
    return out;
}

} // namespace towerdefense::siedlung
