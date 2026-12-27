// Wilma, die Heldin: 19, aus Plauen, frisch vom Mittelaltermarkt, dort als Walküre verkleidet. Vorbild sind die Schildmaiden der
// nordischen Sagen: Reif mit Flügeln, Pelzkragen, Zöpfe, Flechtband am Umhang. Die Runen auf der Klinge heißen „Wilma“.
// Von heute sind Kragen und Saum aus Plauener Spitze, das Bandmaß am Gürtel und die Armbanduhr.
// Alle Flächen sind Gitter mit glatten Normalen und weichen Gelenken, kein Voxelnetz. Blick nach +Z, Skelett aus zombie.hpp.
#pragma once

#include "lighten.hpp"
#include "zombie.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>

namespace towerdefense::wilma {

using fuhgl::math::Vec3;
using fuhgl::math::cross;
using fuhgl::math::dot;
using fuhgl::math::length;
using fuhgl::math::normalize;
using zombie::Hips, zombie::Spine, zombie::Head, zombie::ArmL, zombie::ForeL, zombie::ArmR, zombie::ForeR, zombie::LegL, zombie::ShinL, zombie::LegR,
    zombie::ShinR;
namespace sc = fuhgl::render::sculpt;

constexpr float pi = 3.1415927f;
const Vec3 skin{.93f, .70f, .57f}, blush{.93f, .50f, .42f}, lip{.80f, .30f, .29f}, lipDark{.45f, .12f, .13f}, freckle{.74f, .45f, .31f}, white{.97f, .97f, .95f},
    iris{.16f, .55f, .36f}, irisRim{.05f, .22f, .16f}, irisGlow{.45f, .80f, .45f}, ink{.09f, .05f, .05f}, brow{.50f, .21f, .09f},
    hairLight{1.f, .66f, .30f}, hairMid{.88f, .44f, .15f}, hairDark{.58f, .23f, .07f}, blue{.13f, .33f, .66f}, blueDark{.08f, .21f, .46f}, lace{.96f, .93f, .84f},
    linen{.93f, .89f, .79f}, leather{.42f, .23f, .11f}, leatherDark{.24f, .13f, .07f}, leatherLight{.60f, .37f, .19f}, hose{.23f, .19f, .20f}, gold{.92f, .70f, .22f},
    steel{.72f, .75f, .80f}, steelDark{.45f, .48f, .54f}, crimson{.66f, .10f, .10f}, crimsonDark{.40f, .05f, .07f}, ruby{.88f, .08f, .12f}, fur{.80f, .76f, .69f}, furDark{.60f, .54f, .47f}, feather{.95f, .96f, .98f}, featherDark{.60f, .67f, .78f}, screen{.35f, .95f, .85f};

inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline Vec3 mix(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }
inline float ease(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3.f - 2.f * t); }
inline float bump(float x, float width) { return std::exp(-x * x / (width * width)); }

/// Weiche Kurve durch Stützpunkte (x aufsteigend), monotone Tangenten.
struct Curve {
    std::vector<std::pair<float, float>> p;
    float operator()(float x) const {
        if (x <= p.front().first) return p.front().second;
        if (x >= p.back().first) return p.back().second;
        std::size_t i = 0;
        while (x > p[i + 1].first) ++i;
        const auto slope = [&](std::size_t k) { return (p[k + 1].second - p[k].second) / (p[k + 1].first - p[k].first); };
        const auto tangent = [&](std::size_t k) {
            if (k == 0) return slope(0);
            if (k + 1 == p.size()) return slope(k - 1);
            const float a = slope(k - 1), b = slope(k);
            return a * b <= 0.f ? 0.f : 2.f * a * b / (a + b);
        };
        const float h = p[i + 1].first - p[i].first, t = (x - p[i].first) / h, a = tangent(i) * h, b = tangent(i + 1) * h;
        return p[i].second * (1 + 2 * t) * (1 - t) * (1 - t) + a * t * (1 - t) * (1 - t) + p[i + 1].second * t * t * (3 - 2 * t) - b * t * t * (1 - t);
    }
};
/// Linie im Raum durch Punkte (Catmull-Rom), t in 0..1.
struct Path {
    std::vector<Vec3> p;
    Vec3 operator()(float t) const {
        const float x = std::clamp(t, 0.f, 1.f) * float(p.size() - 1);
        const int i = std::min(int(x), int(p.size()) - 2);
        const auto at = [&](int k) { return p[std::size_t(std::clamp(k, 0, int(p.size()) - 1))]; };
        const float u = x - float(i);
        const Vec3 a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
        return (b * 2.f + (c - a) * u + (a * 2.f - b * 5.f + c * 4.f - d) * (u * u) + (b * 3.f - a - c * 3.f + d) * (u * u * u)) * .5f;
    }
};

/// Bis zu zwei Gelenke je Punkt.
struct Bind { int a = 0, b = 0; float share = 0.f; };
inline Bind to(int joint) { return {joint, joint, 0.f}; }

class Weaver {
public:
    sc::Model model;
    using At = std::function<Vec3(float, float)>;
    using Colour = std::function<Vec3(float, float, const Vec3&)>;
    using Skin = std::function<Bind(const Vec3&)>;

    /// Fläche aus nu × nv Feldern über (u, v) in 0..1. `ring`: u schließt sich. `turned` 1 dreht die Außenseite um, 0 nicht; ohne Angabe: runde Körper finden ihre Außenseite selbst.
    void grid(int nu, int nv, const At& at, const Colour& colour, const Skin& bind, bool ring = false, int turned = -1) {
        bool flip = turned == 1;
        const unsigned first = unsigned(model.mesh.vertexCount());
        const int columns = nu + 1;
        std::vector<Vec3> p(std::size_t(columns * (nv + 1))), n(p.size());
        for (int j = 0; j <= nv; ++j)
            for (int i = 0; i <= nu; ++i) p[std::size_t(j * columns + i)] = at(float(i) / float(nu), float(j) / float(nv));
        const auto id = [&](int i, int j) { return std::size_t(j * columns + i); };
        if (ring && turned < 0) { // Rauminhalt um den Schwerpunkt: Ist er negativ, zeigt die Fläche nach innen
            Vec3 middle{};
            for (const auto& q : p) middle = middle + q * (1.f / float(p.size()));
            float volume = 0.f;
            for (int j = 0; j < nv; ++j)
                for (int i = 0; i < nu; ++i) {
                    const Vec3 a = p[id(i, j)] - middle, across = cross(p[id(i + 1, j + 1)] - p[id(i, j)], p[id(i, j + 1)] - p[id(i + 1, j)]);
                    volume += dot(a, across);
                }
            flip = volume < 0.f;
        }
        for (int j = 0; j < nv; ++j)
            for (int i = 0; i < nu; ++i) {
                const Vec3 f = cross(p[id(i + 1, j)] - p[id(i, j)], p[id(i, j + 1)] - p[id(i, j)]) + cross(p[id(i, j + 1)] - p[id(i + 1, j + 1)], p[id(i + 1, j)] - p[id(i + 1, j + 1)]);
                for (const auto k : {id(i, j), id(i + 1, j), id(i, j + 1), id(i + 1, j + 1)}) n[k] = n[k] + f;
            }
        if (ring) for (int j = 0; j <= nv; ++j) n[id(0, j)] = n[id(nu, j)] = n[id(0, j)] + n[id(nu, j)];
        for (const int j : {0, nv}) { // zusammengezogener Rand: eine gemeinsame Normale
            Vec3 sum{};
            float wide = 0.f;
            for (int i = 0; i <= nu; ++i) sum = sum + n[id(i, j)], wide = std::max(wide, length(p[id(i, j)] - p[id(0, j)]));
            if (wide < 1e-4f) for (int i = 0; i <= nu; ++i) n[id(i, j)] = sum;
        }
        for (int j = 0; j <= nv; ++j)
            for (int i = 0; i <= nu; ++i) {
                const auto k = id(i, j);
                const float l = length(n[k]);
                const Vec3 m = l > 1e-12f ? n[k] * ((flip ? -1.f : 1.f) / l) : Vec3{0, 1, 0};
                put(p[k], m, colour(float(i) / float(nu), float(j) / float(nv), p[k]), bind(p[k]));
            }
        for (int j = 0; j < nv; ++j)
            for (int i = 0; i < nu; ++i) {
                const unsigned a = first + unsigned(id(i, j)), b = first + unsigned(id(i + 1, j)), c = first + unsigned(id(i + 1, j + 1)), d = first + unsigned(id(i, j + 1));
                for (const auto& t : {std::array<unsigned, 3>{a, b, c}, std::array<unsigned, 3>{a, c, d}}) {
                    const Vec3 q = point(t[0]), r = point(t[1]), s = point(t[2]);
                    if (length(cross(r - q, s - q)) < 1e-10f) continue;
                    model.mesh.indices.insert(model.mesh.indices.end(), {t[0], flip ? t[2] : t[1], flip ? t[1] : t[2]});
                }
            }
    }
    /// Schlauch entlang einer Linie; `size(t)` gibt halbe Breite und halbe Dicke, `up` die Richtung der Dicke.
    void tube(int around, int steps, const std::function<Vec3(float)>& line, const std::function<std::pair<float, float>(float)>& size, const Colour& colour, const Skin& bind,
              const Vec3& up = {0, 0, 1}, bool caps = true) {
        const int extra = caps ? 1 : 0;
        grid(around, steps + 2 * extra, [&](float u, float v) {
            const int j = int(std::lround(v * float(steps + 2 * extra)));
            const bool end = caps && (j == 0 || j == steps + 2);
            const float t = std::clamp(float(j - extra) / float(steps), 0.f, 1.f), e = .5f / float(steps);
            const Vec3 along = normalize(line(std::min(1.f, t + e)) - line(std::max(0.f, t - e)));
            const Vec3 side = normalize(cross(up, along)), top = cross(along, side);
            const auto s = size(t);
            const float a = -2.f * pi * u, k = end ? 0.f : 1.f;
            return line(t) + side * (std::cos(a) * s.first * k) + top * (std::sin(a) * s.second * k);
        }, colour, bind, true);
    }
    void ball(const Vec3& c, const Vec3& r, const Vec3& colour, int joint, int around = 12, int rings = 8) {
        grid(around, rings, [&](float u, float v) {
            const float a = 2.f * pi * u, b = pi * v;
            return Vec3{c.x + r.x * std::sin(b) * std::sin(a), c.y - r.y * std::cos(b), c.z + r.z * std::sin(b) * std::cos(a)};
        }, [&](float, float, const Vec3&) { return colour; }, [&](const Vec3&) { return to(joint); }, true);
    }
    /// Kasten mit scharfen Kanten, Achsen frei wählbar (halbe Längen).
    void box(const Vec3& c, const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& colour, int joint) {
        const Vec3 axes[3] = {x, y, z};
        for (int k = 0; k < 3; ++k)
            for (const float s : {-1.f, 1.f}) {
                const Vec3 n = axes[k] * s, a = axes[(k + 1) % 3], b = axes[(k + 2) % 3], m = normalize(n);
                const unsigned f = unsigned(model.mesh.vertexCount());
                for (const auto& [p, q] : {std::pair{-1.f, -1.f}, {1.f, -1.f}, {1.f, 1.f}, {-1.f, 1.f}}) put(c + n + a * p + b * q, m, colour, to(joint));
                const bool out = dot(cross(a, b), n) > 0;
                model.mesh.indices.insert(model.mesh.indices.end(), {f, out ? f + 1 : f + 2, out ? f + 2 : f + 1, f, out ? f + 2 : f + 3, out ? f + 3 : f + 2});
            }
    }
    void put(const Vec3& p, const Vec3& n, const Vec3& c, const Bind& b) {
        model.mesh.vertices.insert(model.mesh.vertices.end(), {p.x, p.y, p.z, n.x, n.y, n.z, c.x, c.y, c.z, std::atan2(p.x, p.z) * .16f, p.y});
        model.joints.insert(model.joints.end(), {std::uint8_t(b.a), std::uint8_t(b.b), 0, 0});
        model.weights.insert(model.weights.end(), {1.f - b.share, b.share, 0.f, 0.f});
    }

private:
    Vec3 point(unsigned i) const { const float* f = &model.mesh.vertices[std::size_t(i) * 11]; return {f[0], f[1], f[2]}; }
};

inline Weaver::Colour one(const Vec3& c) { return [c](float, float, const Vec3&) { return c; }; }
inline Weaver::Skin rigid(int joint) { return [joint](const Vec3&) { return to(joint); }; }

// ---- Kopf ----
constexpr float chin = 1.572f, high = .266f, axis = .024f; ///< Kinnspitze, Kopfhöhe, Tiefe der Mittelachse
struct Skull {
    Curve wide{{{0, .016f}, {.04f, .036f}, {.12f, .058f}, {.25f, .0775f}, {.40f, .0905f}, {.55f, .0965f}, {.70f, .0955f}, {.84f, .079f}, {.94f, .050f}, {1.f, .001f}}};
    Curve front{{{0, .064f}, {.04f, .076f}, {.12f, .0815f}, {.25f, .085f}, {.40f, .0885f}, {.55f, .092f}, {.70f, .092f}, {.84f, .077f}, {.94f, .049f}, {1.f, .001f}}};
    Curve back{{{0, .004f}, {.04f, .010f}, {.12f, .030f}, {.25f, .066f}, {.40f, .094f}, {.55f, .108f}, {.70f, .106f}, {.84f, .086f}, {.94f, .053f}, {1.f, .001f}}};

    /// Kleine Formen im Gesicht: Nase, Augenhöhlen, Wangen, Mund, Kinn.
    float relief(float x, float y) const {
        const float a = std::fabs(x);
        float z = .0215f * bump(x, .0095f) * bump(y - 1.6555f, .0105f);                                      // Nasenspitze
        z += .0100f * bump(x, .0085f) * ease(1.650f, 1.664f, y) * (1.f - ease(1.676f, 1.712f, y));           // Nasenrücken
        z += .0060f * bump(a - .0105f, .0052f) * bump(y - 1.6510f, .0055f);                                  // Nasenflügel
        z -= .0075f * bump(a - .036f, .021f) * bump(y - 1.694f, .0155f);                                     // Augenhöhlen
        z += .0045f * bump(a - .046f, .020f) * bump(y - 1.660f, .018f);                                      // Wangen
        z += .0030f * bump(a - .032f, .022f) * bump(y - 1.722f, .008f);                                      // Brauenbogen
        z += .0048f * bump(x, .021f) * bump(y - 1.6175f, .0125f);                                            // Mund steht etwas vor
        z -= .0035f * bump(x, .024f) * bump(y - 1.5975f, .0065f);                                            // Mulde unter der Lippe
        z += .0040f * bump(x, .017f) * bump(y - 1.5830f, .0100f);                                            // Kinn
        z -= .0016f * bump(x, .0032f) * bump(y - 1.6355f, .0060f);                                           // Rinne über der Lippe
        return z;
    }
    Vec3 around(float theta, float y, float more = 0.f) const {
        const float t = (y - chin) / high, c = std::cos(theta), s = std::sin(theta);
        const float w = wide(t) + more, x = w * s;
        const float z = c >= 0.f ? (front(t) + more) * std::pow(c, .82f) : (back(t) + more) * c;
        return {x, y, axis + z + (c > 0.f ? relief(x, y) * ease(0.f, .35f, c) : 0.f)};
    }
    /// Punkt vorn auf dem Gesicht, `lift` Meter davor.
    Vec3 face(float x, float y, float lift = 0.f) const {
        const float t = (y - chin) / high;
        const auto at = [&](float px, float py) { return around(std::asin(std::clamp(px / wide((py - chin) / high), -.999f, .999f)), py); };
        (void)t;
        const Vec3 p = at(x, y);
        if (lift == 0.f) return p;
        const Vec3 n = normalize(cross(at(x + .002f, y) - at(x - .002f, y), at(x, y + .002f) - at(x, y - .002f)));
        return p + n * lift;
    }
};

/// Schmaler Streifen auf dem Gesicht: Linie in (x, y), Breite je Stelle.
inline void stroke(Weaver& w, const Skull& s, const Path& line, const std::function<float(float)>& half, const Vec3& colour, float lift, int steps, float arch = .0008f) {
    w.grid(2, steps, [&](float u, float v) {
        const float e = .02f;
        const Vec3 d = line(std::min(1.f, v + e)) - line(std::max(0.f, v - e));
        const float l = std::max(1e-6f, std::hypot(d.x, d.y)), k = (u - .5f) * 2.f * half(v);
        const Vec3 c = line(v);
        return s.face(c.x - d.y / l * k, c.y + d.x / l * k, lift + (std::fabs(u - .5f) < .1f ? arch : 0.f));
    }, one(colour), rigid(Head), false, true); // Linien laufen nach +x
}

inline void head(Weaver& w) {
    const Skull s;
    // Haut: vorn dicht, hinten grob
    w.grid(60, 48, [&](float u, float v) {
        const float k = u * 2.f - 1.f, theta = pi * (k < 0 ? -1.f : 1.f) * std::pow(std::fabs(k), 1.45f);
        const float y = chin + high * (v < .02f ? 0.f : v);
        return v < .01f ? Vec3{0, chin + .002f, axis + .030f} : s.around(theta, y);
    }, [&](float, float, const Vec3& p) {
        const float a = std::fabs(p.x);
        Vec3 c = mix(skin, blush, .42f * bump(a - .050f, .021f) * bump(p.y - 1.658f, .017f) * ease(.02f, .06f, p.z));
        c = mix(c, blush, .25f * bump(p.x, .010f) * bump(p.y - 1.656f, .010f));
        return mix(c, skin * .80f, .5f * ease(1.592f, 1.574f, p.y) * ease(.08f, .02f, p.z)); // unter dem Kinn
    }, rigid(Head), true);
    // Ohren mit kleinen goldenen Ringen
    for (const float e : {-1.f, 1.f}) {
        w.grid(12, 8, [&](float u, float v) {
            const float a = 2.f * pi * u, r = std::sin(pi * v);
            const float hollow = .006f * bump(v - .5f, .25f);
            return Vec3{e * (.0955f + .010f * r - (std::cos(a) * e > .3f ? hollow : 0.f) + .007f * std::cos(a) * e), 1.683f + .028f * -std::cos(pi * v), .012f + .016f * r * std::sin(a) - .006f * (v - .5f)};
        }, one(mix(skin, blush, .25f)), rigid(Head), true);
        w.ball({e * .101f, 1.650f, .012f}, {.0045f, .0045f, .0045f}, gold, Head, 8, 5);
    }
    // Augen: leicht gewölbte Scheibe mit Ringen für Iris, Pupille und Glanz
    for (const float e : {-1.f, 1.f}) {
        const float cx = e * .0365f, cy = 1.6925f, rx = .0215f, ryUp = .0166f, ryLow = .0132f;
        const auto rim = [&](float a) { // Mandelform, außen etwas höher
            const float c = std::cos(a), n = std::sin(a);
            return Vec3{cx + rx * c, cy + (n > 0 ? ryUp : ryLow) * n * (1.f - .10f * c * c) + .0032f * c * e, 0.f};
        };
        const auto disc = [&](const std::vector<float>& rings, const std::vector<Vec3>& tones, float px, float py, float r, float lift, bool inEye) {
            for (std::size_t k = 0; k + 1 < rings.size(); ++k)
                w.grid(28, 1, [&](float u, float v) {
                    const float a = 2.f * pi * u, q = v < .5f ? rings[k] : rings[k + 1];
                    Vec3 p = inEye ? rim(a) : Vec3{px + r * q * std::cos(a), py + r * 1.08f * q * std::sin(a), 0};
                    if (inEye) p = Vec3{cx, cy, 0} + (p - Vec3{cx, cy, 0}) * q;
                    else { // Iris verschwindet unter dem Oberlid
                        const float t = std::clamp((p.x - cx) / rx, -.98f, .98f);
                        const float top = cy + ryUp * std::sqrt(1.f - t * t) * (1.f - .1f * t * t) + .0032f * t * e - .0012f;
                        const float low = cy - ryLow * std::sqrt(1.f - t * t) * (1.f - .1f * t * t) + .0032f * t * e + .0006f;
                        p.y = std::clamp(p.y, low, top);
                    }
                    const float d = std::hypot((p.x - cx) / rx, (p.y - cy) / ryUp);
                    return s.face(p.x, p.y, lift + .0052f * (1.f - .8f * d * d));
                }, [&](float, float v, const Vec3&) { return v < .5f ? tones[k * 2] : tones[k * 2 + 1]; }, rigid(Head), true, true);
        };
        const Vec3 shade{.74f, .76f, .80f};
        disc({0.001f, .55f, .85f, 1.f}, {white, white, white, white, white, shade}, 0, 0, 0, .0004f, true);
        const float ix = cx - e * .0012f, iy = cy + .0012f, ir = .0128f;
        disc({0.001f, .46f, .46001f, .72f, .90f, 1.f}, {ink, ink, irisGlow, irisGlow, irisGlow, iris, iris, irisRim, irisRim, irisRim}, ix, iy, ir, .0011f, false);
        disc({0.001f, 1.f}, {white, white}, ix + .0050f, iy + .0056f, .0035f, .0021f, false);
        disc({0.001f, 1.f}, {white, white}, ix - .0045f, iy - .0050f, .0016f, .0021f, false);
        // Wimpernkranz mit Schwung nach außen, Unterlid, Lidfalte, Braue. Linien laufen von innen nach außen.
        const auto lid = [&](float a) { return rim(e > 0 ? pi - a : a); };
        Path upper, lower, fold;
        for (int i = 0; i <= 10; ++i) upper.p.push_back(lid(pi * (.03f + .93f * float(i) / 10.f)) + Vec3{0, .0010f, 0});
        upper.p.push_back({cx + e * .0262f, cy + .0086f, 0});
        for (int i = 0; i <= 8; ++i) lower.p.push_back(lid(-pi * (.12f + .80f * float(i) / 8.f)) - Vec3{0, .0006f, 0});
        for (int i = 0; i <= 8; ++i) fold.p.push_back(lid(pi * (.14f + .74f * float(i) / 8.f)) + Vec3{0, .0062f, 0});
        const auto draw = [&](const Path& line, auto half, const Vec3& colour, float lift, int steps) {
            if (e > 0) { stroke(w, s, line, half, colour, lift, steps); return; }
            Path back = line;
            std::reverse(back.p.begin(), back.p.end());
            stroke(w, s, back, [half](float t) { return half(1.f - t); }, colour, lift, steps);
        };
        draw(upper, [](float t) { return mix(.0010f, .0030f, ease(0.f, .75f, t)) * (1.f - .85f * ease(.88f, 1.f, t)); }, ink, .0062f, 22);
        draw(lower, [](float t) { return .0007f + .0005f * t; }, mix(ink, skin, .35f), .0030f, 14);
        draw(fold, [](float t) { return .0008f * std::sin(pi * std::clamp(t, .05f, .95f)); }, skin * .66f, .0014f, 12);
        for (int i = 0; i < 4; ++i) { // einzelne Wimpern außen
            const float a = pi * (.72f + .07f * float(i));
            const Vec3 b = lid(a);
            Path lash{{b, b + Vec3{e * (.0030f + .0012f * float(i)), .0050f - .0004f * float(i), 0}}};
            draw(lash, [](float t) { return .0010f * (1.f - t) + .0001f; }, ink, .0068f, 2);
        }
        Path arch{{{e * .0170f, 1.7195f, 0}, {e * .0300f, 1.7260f, 0}, {e * .0450f, 1.7275f, 0}, {e * .0620f, 1.7185f, 0}}};
        draw(arch, [](float t) { return mix(.0036f, .0010f, ease(.25f, 1.f, t)); }, brow, .0016f, 12);
    }
    // Mund: zwei Lippen mit Glanz, dazwischen eine feine Linie, die Winkel lächeln
    const auto line = [](float x) { return 1.6150f + 9.5f * x * x - .0008f * bump(x, .004f); };
    constexpr float mouth = .0215f;
    const auto lips = [&](bool top) {
        w.grid(18, 4, [&](float u, float v) {
            const float x = mix(-mouth, mouth, u), k = std::sqrt(std::max(0.f, 1.f - (x / mouth) * (x / mouth)));
            const float full = top ? .0068f * k * (1.f - .22f * bump(x, .0035f)) : -.0083f * std::pow(k, 1.1f);
            return s.face(x, line(x) + full * (top ? v : 1.f - v), .0004f + (.0030f + (top ? 0.f : .0012f)) * std::sin(pi * v) * k);
        }, [&](float u, float v, const Vec3&) {
            const float shine = top ? 0.f : .55f * bump(u - .42f, .10f) * bump(v - .55f, .22f);
            return mix(top ? lip * .92f : lip, Vec3{1.f, .78f, .74f}, shine);
        }, rigid(Head));
    };
    lips(true);
    lips(false);
    Path smile;
    for (int i = 0; i <= 8; ++i) { const float x = mix(-mouth * 1.08f, mouth * 1.08f, float(i) / 8.f); smile.p.push_back({x, line(x), 0}); }
    stroke(w, s, smile, [](float t) { return .00075f + .0004f * bump(t - .5f, .3f); }, lipDark, .0022f, 16, .0002f);
    for (const float e : {-1.f, 1.f}) w.ball(s.face(e * .0062f, 1.6475f, -.0012f), {.0026f, .0014f, .0022f}, skin * .45f, Head, 8, 4); // Nasenlöcher
    for (int i = 0; i < 2; ++i) { // zwei blaue Striche auf der linken Wange
        const float x = .0500f + .0085f * float(i), y = 1.6470f + .0040f * float(i);
        stroke(w, s, {{{x - .0040f, y - .0100f, 0}, {x + .0040f, y + .0100f, 0}}}, [](float t) { return .0020f * std::sin(pi * mix(.12f, .88f, t)) + .0006f; }, blue * 1.1f, .0011f, 5, .0001f);
    }
    // Sommersprossen
    const float spots[][3] = {{.020f, 1.6690f, 1.3f}, {.027f, 1.6640f, 1.0f}, {.034f, 1.6705f, 1.5f}, {.041f, 1.6640f, 1.1f}, {.030f, 1.6570f, 1.2f}, {.047f, 1.6700f, 1.0f}, {.0375f, 1.6560f, .9f},
                              {.023f, 1.6585f, .9f}, {.052f, 1.6625f, 1.2f}, {.0445f, 1.6555f, .8f}, {.010f, 1.6690f, .9f}, {.004f, 1.6735f, 1.0f}};
    for (const float e : {-1.f, 1.f})
        for (const auto& f : spots)
            w.grid(6, 1, [&](float u, float v) {
                const float a = 2.f * pi * u, r = v * .00135f * f[2];
                return s.face(e * (f[0] + (e < 0 ? .0016f : 0.f)) + r * std::cos(a), f[1] + (e < 0 ? .0014f : 0.f) + r * std::sin(a), .0007f);
            }, one(freckle), rigid(Head), true, true);
}

// ---- Haar ----
inline Vec3 strand(float k) { // helle und dunkle Strähnen
    const float a = .5f + .5f * std::sin(k), b = .5f + .5f * std::sin(k * 2.7f + 1.3f);
    return mix(mix(hairDark, hairMid, .35f + .65f * a), hairLight, .75f * a * b);
}
/// Flache Haarsträhne, am Ende spitz.
inline void lock(Weaver& w, const Path& line, float wide, float thick, float phase, const Weaver::Skin& bind, int steps = 12, const Vec3& up = {0, 0, 1}) {
    w.tube(8, steps, line, [&](float t) { const float k = std::pow(std::max(0.f, 1.f - std::pow(t, 2.6f)), .8f) * (.55f + .45f * ease(0.f, .25f, t)) + .02f; return std::pair{wide * k, thick * k}; },
           [&](float u, float v, const Vec3&) { return strand(phase + 9.f * u + 1.2f * v); }, bind, up);
}

inline void hair(Weaver& w) {
    const Skull s;
    // Kappe vom Scheitel bis zum Haaransatz: vorn hoch, um die Ohren, hinten bis in den Nacken
    const auto edge = [](float a) { // a = |Winkel| / pi
        static const Curve c{{{0, 1.802f}, {.10f, 1.800f}, {.22f, 1.780f}, {.33f, 1.728f}, {.42f, 1.690f}, {.52f, 1.664f}, {.70f, 1.618f}, {1.f, 1.596f}}};
        return c(a);
    };
    w.grid(72, 18, [&](float u, float v) {
        const float k = u * 2.f - 1.f, low = edge(std::fabs(k)), top = chin + high * .9995f;
        const float y = mix(low, top, 1.f - std::pow(1.f - v, 1.55f));
        const float theta = pi * k, part = bump(theta - .42f, .16f) * ease(.55f, .95f, v); // Scheitel links
        const float thick = .0035f + .0185f * ease(0.f, .30f, v) + .0045f * ease(.5f, 1.f, std::fabs(k)) * std::sin(pi * std::min(1.f, v * 1.2f));
        const float comb = .0017f * std::sin(34.f * theta + 5.f * v) + .0010f * std::sin(57.f * theta - 3.f * v);
        Vec3 p = s.around(theta, std::min(y, top), thick + comb * ease(0.f, .2f, v) * (1.f - ease(.8f, 1.f, v)));
        p.y += .018f * ease(.35f, 1.f, v) - .0025f * part;
        return v > .99f ? Vec3{0, p.y + .0015f, axis} : p; // die letzte Reihe schließt den Wirbel
    }, [&](float u, float v, const Vec3&) {
        const float theta = pi * (u * 2.f - 1.f);
        return mix(strand(34.f * theta + 5.f * v), hairLight, .30f * bump(v - .55f, .13f)) * (.80f + .20f * ease(0.f, .25f, v)); // Glanzband
    }, rigid(Head), true);
    // Pony: Strähnen vom Scheitel schräg über die Stirn
    const auto front = [&](float x, float y, float lift) { return s.face(x, y, lift); };
    const float fringe[][5] = {{.030f, -.010f, 1.758f, 1.f, 0.f}, {.026f, -.030f, 1.748f, 1.05f, 1.f}, {.020f, -.050f, 1.735f, 1.1f, 2.1f}, {.014f, -.068f, 1.715f, 1.05f, 3.f}, {.034f, .012f, 1.760f, .85f, 4.2f},
                               {.040f, .046f, 1.748f, .95f, 5.f}, {.046f, .066f, 1.722f, 1.f, 6.3f}};
    for (const auto& f : fringe) {
        const Vec3 a{f[0], 1.842f, .050f}, b = front(mix(f[0], f[1], .35f), 1.806f, .024f), c = front(mix(f[0], f[1], .78f), mix(1.80f, f[2], .60f), .017f), d = front(f[1], f[2], .006f);
        lock(w, {{a, b, c, d}}, .0145f * f[3], .0060f, f[4], rigid(Head), 12);
    }
    // Lange Strähnen neben dem Gesicht, die rechte frei, die linke läuft in den Zopf
    const auto hang = [](const Vec3& p) { return Bind{Head, Spine, .55f * ease(1.62f, 1.46f, p.y)}; };
    lock(w, {{{-.062f, 1.812f, .070f}, {-.098f, 1.745f, .062f}, {-.103f, 1.670f, .062f}, {-.090f, 1.600f, .074f}, {-.098f, 1.525f, .080f}, {-.086f, 1.470f, .098f}}}, .0135f, .0075f, .7f, hang, 18);
    lock(w, {{{-.075f, 1.800f, .045f}, {-.108f, 1.730f, .035f}, {-.112f, 1.655f, .034f}, {-.104f, 1.590f, .046f}, {-.112f, 1.530f, .052f}}}, .0125f, .0080f, 2.7f, hang, 16);
    lock(w, {{{.070f, 1.810f, .066f}, {.101f, 1.742f, .056f}, {.104f, 1.672f, .058f}, {.094f, 1.612f, .070f}, {.101f, 1.560f, .074f}}}, .0120f, .0070f, 1.9f, hang, 15);
    // Zöpfe: drei Strähnen, wirklich verflochten
    const auto braid = [&](const Path& way, float turns, const std::function<float(float)>& thickness, const Vec3& outside, const Weaver::Skin& bind, int around, int steps) {
        for (int k = 0; k < 3; ++k)
            w.tube(around, steps, [&](float t) {
                const float e = .01f;
                const Vec3 along = normalize(way(std::min(1.f, t + e)) - way(std::max(0.f, t - e)));
                const Vec3 outward = normalize(outside - along * dot(outside, along)), side = cross(along, outward);
                const float a = 2.f * pi * (turns * t + float(k) / 3.f), r = thickness(t);
                return way(t) + side * (r * .82f * std::sin(a)) + outward * (r * .42f * std::sin(2.f * a));
            }, [&](float t) { const float r = thickness(t); return std::pair{r * .62f, r * .50f}; },
            [&, k](float u, float v, const Vec3&) { return strand(2.1f * float(k) + 12.f * u + 14.f * v); }, bind, outside);
    };
    // Der dicke läuft über die linke Schulter nach vorn
    const Path plait{{{.020f, 1.640f, -.098f}, {.070f, 1.585f, -.090f}, {.132f, 1.548f, -.022f}, {.146f, 1.497f, .066f}, {.116f, 1.410f, .134f}, {.098f, 1.320f, .160f}, {.100f, 1.230f, .152f}, {.108f, 1.130f, .136f}}};
    const auto braidBind = [](const Vec3& p) { return Bind{Spine, Head, .85f * ease(1.50f, 1.62f, p.y)}; };
    const auto thickness = [](float t) { return mix(.0270f, .0165f, t) * (.80f + .20f * ease(0.f, .15f, t)); };
    braid(plait, 6.2f, thickness, {.35f, .15f, 1.f}, braidBind, 8, 56);
    for (const float at : {.60f, .80f}) { // goldene Ringe im Zopf
        const Vec3 a = plait(at - .012f), b = plait(at + .012f);
        w.tube(12, 2, [&](float q) { return mix(a, b, q); }, [&](float) { const float r = thickness(at); return std::pair{r * 1.42f, r * 1.02f}; }, one(gold), rigid(Spine), {.35f, .15f, 1.f});
    }
    // Zwei schmale von den Schläfen nach hinten
    for (const float e : {-1.f, 1.f})
        braid({{{e * .060f, 1.812f, .080f}, {e * .098f, 1.785f, .050f}, {e * .120f, 1.755f, .000f}, {e * .112f, 1.722f, -.060f}, {e * .060f, 1.700f, -.112f}, {e * .010f, 1.688f, -.128f}}}, 4.6f,
              [](float) { return .0105f; }, {e, .2f, 0.f}, rigid(Head), 6, 34);
    // Offenes Haar in Wellen über den Rücken
    const auto flow = [](const Vec3& p) { return Bind{Spine, Head, .9f * ease(1.44f, 1.64f, p.y)}; };
    for (int i = 0; i < 13; ++i) {
        const float x = (float(i) - 6.f) / 6.f, wave = .013f * std::sin(2.3f * float(i)), end = 1.115f + .055f * std::fabs(x) + .030f * std::sin(5.1f * float(i));
        lock(w, {{{.080f * x, 1.690f, -.092f + .030f * x * x}, {.100f * x + wave, 1.580f, -.118f + .040f * x * x}, {.118f * x - wave, 1.470f, -.150f + .045f * x * x}, {.128f * x + wave, 1.350f, -.172f + .035f * x * x},
                  {.120f * x - wave, 1.235f, -.186f + .025f * x * x}, {.108f * x + wave, end, -.180f + .020f * x * x}}}, .0245f, .0115f, 1.9f * float(i), flow, 14, {0, 0, -1});
    }
    const Vec3 tip = plait(1.f);
    w.tube(12, 3, [&](float t) { return tip + Vec3{.0f, .012f - .022f * t, 0}; }, [](float) { return std::pair{.0215f, .0185f}; }, one(blue), rigid(Spine)); // Band
    for (const float e : {-1.f, 1.f}) // Schleife
        w.grid(8, 5, [&](float u, float v) {
            const float a = 2.f * pi * u, r = std::sin(pi * mix(.08f, .92f, v));
            return tip + Vec3{e * (.010f + .030f * v), .001f + .012f * r * std::sin(a) - .010f * v, .020f + .006f * r * std::cos(a)};
        }, one(blue), rigid(Spine), true);
    for (int i = 0; i < 5; ++i) { // Pinselende
        const float a = 1.2566f * float(i);
        lock(w, {{tip + Vec3{.008f * std::cos(a), -.004f, .007f * std::sin(a)}, tip + Vec3{.017f * std::cos(a), -.040f, .013f * std::sin(a)}, tip + Vec3{.008f * std::cos(a) + .006f, -.085f, .006f * std::sin(a)}}}, .0100f, .0080f, 1.7f * float(i), rigid(Spine), 7);
    }
}

/// Reif der Walküre: liegt über dem Haar, Stirnschild mit Stein, an den Schläfen Flügel aus einzelnen Federn.
inline void circlet(Weaver& w) {
    const Skull s;
    const auto band = [&](float a, float y, float more) { return s.around(a, 1.772f + .020f * (1.f - std::cos(a)) * .5f + y - .012f * bump(a, .35f), .0265f + more); };
    w.grid(56, 6, [&](float u, float v) {
        const float a = 2.f * pi * u, b = 2.f * pi * v;
        return band(a > pi ? a - 2.f * pi : a, .0095f * std::sin(b), .0040f * std::cos(b));
    }, [](float u, float v, const Vec3&) { return mix(gold * 1.05f, gold * .62f, .5f + .5f * std::sin(28.f * 2.f * pi * u) * (std::cos(2.f * pi * v) > .3f ? 1.f : 0.f)); }, rigid(Head), true);
    // Stirnschild
    const auto shield = [&](float u, float v, float size, float lift) {
        const float a = 2.f * pi * u, r = v * size;
        return band(0, 0, .0005f + lift) + Vec3{r * .80f * std::sin(a), r * (std::cos(a) > 0 ? 1.15f : 1.35f) * std::cos(a) + .004f, .004f * (1.f - v * v)};
    };
    w.grid(20, 3, [&](float u, float v) { return shield(u, v, .0230f, 0.f); }, [](float, float v, const Vec3&) { return v > .8f ? gold * .7f : gold * 1.08f; }, rigid(Head), true);
    w.ball(shield(0, 0, 0, .0045f), {.0090f, .0125f, .0070f}, {.18f, .62f, .95f}, Head, 14, 8);
    // Flügel: drei Lagen, die langen Schwungfedern hinten oben
    for (const float e : {-1.f, 1.f}) {
        const Vec3 root = band(e * 1.38f, .004f, .006f);
        const auto plume = [&](float angle, float len, float wide, float out, float start, const Vec3& tone) {
            const Vec3 along{e * .26f * std::cos(angle), std::sin(angle), -std::cos(angle)}, dir = normalize(along), away{e, 0, .15f};
            const Vec3 across = normalize(cross(dir, away)) * -1.f;
            for (const bool back : {false, true})
                w.grid(4, 9, [&](float u, float v) {
                    const float k = std::pow(std::sin(pi * std::pow(mix(.03f, .985f, v), .62f)), .75f), x = (u - .5f) * 2.f;
                    const Vec3 c = root + dir * (start + len * v) + away * (out + .012f * std::sin(pi * v) + .022f * v * v) - Vec3{0, .018f * v * v, .018f * v * v};
                    return c + across * (x * wide * k) + away * ((.0022f * (1.f - x * x) + .0004f) * (back ? -1.f : 1.f));
                }, [&](float u, float v, const Vec3&) { return std::fabs(u - .5f) < .1f ? tone * .72f : mix(featherDark, tone, ease(.0f, .45f, v)); }, rigid(Head), false, back != (e > 0));
        };
        for (int i = 0; i < 7; ++i) plume(mix(.42f, 1.42f, float(i) / 6.f), mix(.150f, .215f, std::sin(pi * float(i) / 7.f + .3f)), .0170f, .000f + .0012f * float(i), .010f, feather);
        for (int i = 0; i < 6; ++i) plume(mix(.36f, 1.30f, float(i) / 5.f), .108f, .0150f, .0090f + .0010f * float(i), .008f, mix(feather, featherDark, .22f));
        for (int i = 0; i < 5; ++i) plume(mix(.30f, 1.18f, float(i) / 4.f), .064f, .0130f, .0160f + .0008f * float(i), .004f, mix(gold, feather, .35f));
        w.ball(root + Vec3{e * .012f, .002f, 0}, {.0100f, .0190f, .0190f}, gold, Head, 14, 8);
        w.ball(root + Vec3{e * .021f, .002f, 0}, {.0060f, .0095f, .0095f}, {.18f, .62f, .95f}, Head, 10, 6);
    }
}

// ---- Rumpf ----
struct Trunk {
    Curve wide{{{.84f, .158f}, {.92f, .156f}, {1.00f, .134f}, {1.08f, .1130f}, {1.16f, .120f}, {1.26f, .1420f}, {1.35f, .1540f}, {1.41f, .1500f}, {1.445f, .118f}, {1.475f, .066f}, {1.50f, .046f}}};
    Curve front{{{.84f, .100f}, {.92f, .100f}, {1.00f, .092f}, {1.08f, .084f}, {1.16f, .095f}, {1.24f, .1180f}, {1.30f, .1240f}, {1.37f, .1040f}, {1.43f, .0730f}, {1.475f, .050f}, {1.50f, .043f}}};
    Curve back{{{.84f, .118f}, {.92f, .118f}, {1.00f, .098f}, {1.08f, .080f}, {1.16f, .084f}, {1.26f, .094f}, {1.35f, .098f}, {1.42f, .083f}, {1.475f, .052f}, {1.50f, .042f}}};
    Vec3 at(float theta, float y, float more = 0.f) const {
        const float c = std::cos(theta), s = std::sin(theta);
        return {(wide(y) + more) * (s < 0 ? -1.f : 1.f) * std::pow(std::fabs(s), .92f), y, .004f + ((c > 0 ? front(y) : back(y)) + more) * (c < 0 ? -1.f : 1.f) * std::pow(std::fabs(c), .92f)};
    }
};
inline Bind trunkBind(const Vec3& p) {
    if (p.y > 1.46f) return {Spine, Head, .55f * ease(1.50f, 1.60f, p.y)};
    return {Hips, Spine, ease(.98f, 1.12f, p.y)};
}

/// Gewebte Spitze: Bogenkante mit Löchern als Farbe.
inline Vec3 laceTone(float a, float v) {
    const float dots = std::sin(a) * std::sin(a), row = std::sin(v * pi * 2.f);
    return mix(lace, lace * .72f, .8f * dots * row * row);
}

inline void trunk(Weaver& w) {
    const Trunk t;
    // Hals und Ausschnitt
    w.grid(24, 8, [&](float u, float v) {
        const float a = 2.f * pi * u, y = mix(1.400f, 1.590f, v), r = mix(.0405f, .0365f, ease(.45f, .8f, v)) + .075f * std::pow(1.f - ease(0.f, .42f, v), 2.f);
        return Vec3{r * 1.02f * std::sin(a), y, mix(.012f, .020f, v) + r * (.95f + .2f * (1.f - ease(0.f, .4f, v))) * std::cos(a)};
    }, [&](float u, float v, const Vec3& p) { return mix(skin, skin * .80f, .7f * ease(.72f, 1.f, v)) * (1.f - .10f * bump(std::fabs(p.x) - .02f, .008f) * bump(v - .42f, .10f) * (std::cos(2.f * pi * u) > 0 ? 1.f : 0.f)); }, trunkBind, true);
    // Wams aus blauem Stoff, vorn eine Mittelnaht mit Goldpaspel
    w.grid(44, 26, [&](float u, float v) {
        const float a = 2.f * pi * u, y = mix(.900f, 1.452f, v);
        const float dip = .050f * bump(a > pi ? a - 2.f * pi : a, .55f) * ease(.80f, 1.f, v); // runder Ausschnitt
        return t.at(a, y - dip, .007f + .0016f * std::sin(9.f * a) * ease(.35f, .15f, v));
    }, [&](float u, float v, const Vec3& p) {
        const float a = u > .5f ? u - 1.f : u;
        (void)v;
        return mix(blue, blueDark, .55f * ease(.05f, .12f, std::fabs(a)) * ease(1.40f, 1.05f, p.y) + .25f * bump(std::fabs(p.x) - .075f, .012f));
    }, trunkBind, true);
    const auto trim = [&](float theta0, float y0, float theta1, float y1, float wide, const Vec3& c, float more) { // Borte auf dem Wams
        w.tube(6, 10, [&](float s) { return t.at(mix(theta0, theta1, s), mix(y0, y1, s), more); }, [&](float) { return std::pair{wide, wide * .45f}; }, one(c), trunkBind, {0, 0, 1});
    };
    for (const float e : {-1.f, 1.f}) trim(e * .10f, 1.395f, e * .055f, 1.195f, .0042f, gold, .0105f);
    for (int i = 0; i < 4; ++i) w.ball(t.at(0, 1.375f - .046f * float(i), .012f), {.0072f, .0072f, .0050f}, gold * 1.05f, Spine, 8, 5); // Knöpfe
    // Kragen aus Plauener Spitze: liegt auf, Bogenkante
    w.grid(72, 4, [&](float u, float v) {
        const float a = 2.f * pi * u, s = a > pi ? a - 2.f * pi : a, y = mix(1.4600f, 1.4010f, v) - .052f * bump(s, .55f) - (v > .9f ? .0065f * std::fabs(std::sin(9.f * a)) : 0.f);
        return t.at(a, y, .0125f + .0100f * std::sin(pi * .8f * v) + .0015f * std::sin(18.f * a) * v);
    }, [&](float u, float v, const Vec3&) { return laceTone(18.f * pi * u * 2.f, v); }, trunkBind, true);
    // Ledermieder mit Schnürung
    w.grid(44, 10, [&](float u, float v) {
        const float a = 2.f * pi * u, s = a > pi ? a - 2.f * pi : a;
        const float low = 1.004f - .030f * bump(s, .40f), top = 1.180f + .022f * bump(s, .35f) - .010f * bump(std::fabs(s) - 1.3f, .5f);
        return t.at(a, mix(low, top, v), .0150f + .0022f * (v < .05f || v > .95f ? -.6f : 0.f));
    }, [&](float u, float v, const Vec3&) {
        const float a = 2.f * pi * u, seam = std::pow(std::fabs(std::cos(5.f * a)), 24.f);
        return mix(mix(leather, leatherLight, .35f * std::sin(pi * v)), leatherDark, std::max(.75f * seam, v < .12f || v > .88f ? .75f : 0.f));
    }, trunkBind, true);
    for (int i = 0; i < 5; ++i)
        for (const float e : {-1.f, 1.f}) {
            const float y = 1.028f + .030f * float(i);
            w.tube(5, 4, [&](float s) { return t.at(e * mix(-.17f, .17f, s), y + .030f * s, .0190f + .0035f * std::sin(pi * s)); }, [](float) { return std::pair{.0026f, .0022f}; }, one(linen), trunkBind);
            w.ball(t.at(e * .175f, y, .0170f), {.0042f, .0042f, .0030f}, gold, Spine, 6, 4);
        }
}

/// Rock des Wamses mit Falten, vorn geschlitzt, unten Spitze. Er folgt den Beinen halb.
inline void skirt(Weaver& w) {
    const auto bind = [](const Vec3& p) {
        const float side = ease(.0f, .07f, std::fabs(p.x));
        return Bind{Hips, p.x > 0 ? LegL : LegR, .62f * side * ease(.92f, .64f, p.y)};
    };
    const auto cloth = [&](float u, float v, float more) {
        const float slit = .30f * ease(0.f, .5f, v) + .05f, a = mix(slit, 2.f * pi - slit, u);
        const float r = mix(0.f, .078f, std::pow(v, .85f)) + .0135f * v * std::cos(13.f * a) + .005f * v * std::cos(29.f * a + 1.f);
        const Trunk t;
        const float y = mix(1.045f, .635f, v);
        const Vec3 waist = t.at(a, std::max(.93f, y), .0090f + .0060f * ease(0.f, .3f, v) + more);
        const float push = length(Vec3{waist.x, 0, waist.z});
        return Vec3{waist.x * (1.f + r / push), y + .012f * v * std::cos(a), waist.z * (1.f + r / push)};
    };
    const auto tone = [](float u, float v, const Vec3&) { return mix(blue, blueDark, .30f + .35f * std::cos(13.f * 2.f * pi * u) * v); };
    w.grid(84, 9, [&](float u, float v) { return cloth(u, v, 0.f); }, [&](float u, float v, const Vec3& p) { return v > .90f ? gold : tone(u, v, p); }, bind, false, true);
    w.grid(56, 6, [&](float u, float v) { return cloth(u, v, -.004f); }, one(blueDark * .7f), bind);
    w.grid(120, 3, [&](float u, float v) { // Spitzenkante
        Vec3 p = cloth(u, 1.f, .001f);
        p.y += .004f - .040f * v - (v > .9f ? .009f * std::fabs(std::sin(30.f * pi * u)) : 0.f);
        p.x *= 1.f + .025f * v; p.z *= 1.f + .025f * v;
        return p;
    }, [](float u, float v, const Vec3&) { return laceTone(60.f * pi * u, v); }, bind, false, true);
}

// ---- Arme ----
/// Finger als kleiner gekrümmter Schlauch.
inline void finger(Weaver& w, const std::vector<Vec3>& line, float r, const Vec3& colour, int joint) {
    w.tube(6, 7, Path{line}, [r](float t) { const float k = t > .9f ? .75f : 1.f; return std::pair{r * k * (1.f - .18f * t), r * k * (1.f - .18f * t)}; }, one(colour), rigid(joint));
}
inline void arm(Weaver& w, Weaver& detail, float e) {
    const int upper = e > 0 ? ArmL : ArmR, fore = e > 0 ? ForeL : ForeR;
    const Vec3 shoulder{e * .172f, 1.408f, -.002f}, elbow{e * .318f, 1.145f, -.004f}, wrist{e * .348f, .905f, .004f};
    const auto bind = [&](const Vec3& p) {
        if (p.y > 1.23f) return Bind{upper, Spine, .85f * ease(.205f, .125f, std::fabs(p.x))};
        return Bind{upper, fore, ease(1.185f, 1.085f, p.y)};
    };
    // Hemdärmel aus Leinen: oben gebauscht, Falten, Bündchen
    const Path sleeve{{shoulder, {e * .225f, 1.345f, -.004f}, {e * .278f, 1.235f, -.005f}, elbow, {e * .330f, 1.050f, -.002f}}};
    w.grid(26, 16, [&](float u, float v) {
        const float a = -2.f * pi * u * e, d = .02f;
        const Vec3 along = normalize(sleeve(std::min(1.f, v + d)) - sleeve(std::max(0.f, v - d))), side = normalize(cross(Vec3{0, 0, 1}, along)), top = cross(along, side);
        static const Curve r{{{0, .060f}, {.12f, .0725f}, {.30f, .0685f}, {.50f, .0575f}, {.68f, .0560f}, {.80f, .0635f}, {.88f, .0590f}, {.95f, .0420f}, {1.f, .0360f}}};
        const float fold = 1.f + .055f * std::sin(9.f * a + 2.f * v) * std::sin(pi * v) + .035f * std::sin(22.f * v + 2.f * a) * ease(.4f, .7f, v);
        return sleeve(v) + side * (r(v) * fold * std::cos(a)) + top * (r(v) * fold * std::sin(a));
    }, [&](float u, float v, const Vec3&) { return mix(linen, linen * .80f, .35f + .35f * std::sin(18.f * pi * u + 2.f * v) * std::sin(pi * v)); }, bind, true);
    // Armschiene aus Leder mit Riemen
    const auto lower = [&](float s) { return mix(elbow, wrist, mix(.24f, 1.f, s)); };
    w.tube(16, 9, lower, [](float s) { const float r = mix(.0510f, .0310f, ease(0.f, 1.f, s)) + (s < .03f || s > .97f ? .0030f : 0.f); return std::pair{r, r * .94f}; },
           [&](float, float v, const Vec3&) { return v < .18f || v > .82f ? leatherDark : mix(leather, leatherLight, .3f); }, rigid(fore));
    for (const float s : {.30f, .55f, .80f}) {
        const float r = mix(.0510f, .0310f, ease(0.f, 1.f, s)) + .0055f;
        detail.tube(14, 2, [&](float t) { return lower(s - .030f + .060f * t); }, [&](float) { return std::pair{r, r * .94f}; }, one(leatherDark), rigid(fore), {0, 0, 1}, false);
        detail.box(lower(s) + Vec3{e * (r + .001f), 0, 0}, {.0025f, 0, 0}, {0, .0080f, 0}, {0, 0, .0070f}, gold, fore);
    }
    w.ball(lower(.02f), {.0470f, .0240f, .0445f}, linen * .80f, fore, 16, 8); // füllt die Armschiene, wenn der Arm sich krümmt
    // Hand: Handschuh ohne Finger, rechts um den Schwertgriff geschlossen
    const Vec3 palm{e * .356f, .838f, .008f};
    w.tube(14, 7, [&](float s) { return mix(wrist + Vec3{0, .012f, 0}, palm + Vec3{e * .002f, -.034f, .002f}, s); },
           [](float s) { static const Curve a{{{0, .0225f}, {.25f, .0235f}, {.6f, .0355f}, {1.f, .0330f}}}, b{{{0, .0225f}, {.3f, .0195f}, {.7f, .0185f}, {1.f, .0150f}}}; return std::pair{b(s), a(s)}; },
           [&](float, float v, const Vec3&) { return v > .62f ? mix(leather, leatherDark, .3f) : leather; }, rigid(fore), {0, 0, 1});
    for (int i = 0; i < 4; ++i) {
        const float z = .030f - .0165f * float(i), y = .800f - .0020f * std::fabs(float(i) - 1.f), len = i == 3 ? .82f : i == 1 ? 1.05f : 1.f, in = -e;
        const Vec3 a{e * .360f, y + .012f, z + .004f};
        if (e < 0) finger(w, {a, a + Vec3{in * -.006f, -.026f * len, 0}, a + Vec3{in * .012f, -.044f * len, 0}, a + Vec3{in * .030f, -.034f * len, 0}, a + Vec3{in * .030f, -.012f * len, 0}}, .0092f, skin, fore);
        else finger(w, {a, a + Vec3{in * -.002f, -.030f * len, .001f}, a + Vec3{in * .006f, -.056f * len, .003f}, a + Vec3{in * .020f, -.074f * len, .006f}}, .0088f, skin, fore);
    }
    const Vec3 b{e * .346f, .858f, .030f};
    if (e < 0) finger(w, {b, b + Vec3{-e * .018f, -.022f, .016f}, b + Vec3{-e * .030f, -.050f, .010f}, b + Vec3{-e * .018f, -.074f, .002f}}, .0100f, skin, fore);
    else finger(w, {b, b + Vec3{-e * .010f, -.020f, .020f}, b + Vec3{-e * .014f, -.046f, .028f}, b + Vec3{-e * .014f, -.062f, .028f}}, .0098f, skin, fore);
    if (e > 0) { // Armbanduhr von heute
        detail.tube(14, 2, [&](float t) { return wrist + Vec3{0, .016f - .018f * t, 0}; }, [](float) { return std::pair{.0270f, .0262f}; }, one({.10f, .10f, .12f}), rigid(fore), {0, 0, 1}, false);
        detail.box(wrist + Vec3{.0290f, .007f, 0}, {.0045f, 0, 0}, {0, .0135f, 0}, {0, 0, .0120f}, {.12f, .12f, .14f}, fore);
        detail.box(wrist + Vec3{.0337f, .007f, 0}, {.0008f, 0, 0}, {0, .0110f, 0}, {0, 0, .0095f}, screen, fore);
    }
}

// ---- Beine ----
inline void leg(Weaver& w, Weaver& detail, float e) {
    const int thigh = e > 0 ? LegL : LegR, shin = e > 0 ? ShinL : ShinR;
    const auto bind = [&](const Vec3& p) {
        if (p.y > .70f) return Bind{thigh, Hips, ease(.80f, .95f, p.y)};
        return Bind{thigh, shin, ease(.545f, .435f, p.y)};
    };
    const Path line{{{e * .076f, .955f, .002f}, {e * .092f, .80f, .010f}, {e * .108f, .64f, .010f}, {e * .120f, .50f, .006f}, {e * .126f, .36f, -.006f}, {e * .130f, .22f, -.008f}, {e * .132f, .10f, .000f}}};
    static const Curve r{{{.10f, .040f}, {.20f, .043f}, {.33f, .0565f}, {.42f, .0520f}, {.50f, .0530f}, {.64f, .0680f}, {.80f, .0850f}, {.955f, .0880f}}};
    w.grid(20, 16, [&](float u, float v) {
        const float a = 2.f * pi * u;
        const Vec3 c = line(v * .72f);
        const float k = r(c.y) * (1.f + .022f * std::sin(26.f * v + 2.f * a) * ease(.62f, .85f, v));
        return c + Vec3{k * std::sin(a), 0, k * 1.04f * std::cos(a)};
    }, [&](float u, float, const Vec3&) { return mix(hose, hose * 1.45f, .5f * bump(std::fabs(u - .5f) - .25f, .03f)); }, bind, true);
    // Stiefel: Schaft mit Umschlag, zwei Riemen, Fuß mit Absatz
    const auto centre = [&](float y) { return line(std::clamp((.955f - y) / .855f, 0.f, 1.f)); };
    const auto boot = [&](Weaver& to, float y0, float y1, float more, const Vec3& tone, int rows, float creases) {
        to.grid(20, rows, [&](float u, float v) {
            const float a = 2.f * pi * u, y = mix(y0, y1, v);
            const float k = r(y) + more + creases * std::sin(70.f * y + 2.f * a) * ease(.26f, .14f, y);
            const Vec3 c = centre(y);
            return Vec3{c.x + k * std::sin(a), y, c.z + k * 1.06f * std::cos(a)};
        }, [&](float u, float, const Vec3& p) { return mix(tone, leatherLight, .25f * bump(u < .5f ? u : u - 1.f, .10f) * ease(.1f, .4f, p.y)); }, bind, true);
    };
    boot(w, .075f, .455f, .0085f, leather, 14, .0022f);
    boot(w, .405f, .478f, .0170f, leatherLight, 4, 0.f); // Umschlag
    w.grid(20, 2, [&](float u, float v) { const float a = 2.f * pi * u, k = r(.478f) + mix(.0170f, -.002f, v); const Vec3 c = centre(.478f); return Vec3{c.x + k * std::sin(a), .478f - .006f * v, c.z + k * 1.06f * std::cos(a)}; }, one(leatherLight * .8f), bind, true);
    w.grid(20, 2, [&](float u, float v) { const float a = 2.f * pi * u, k = r(.405f) + mix(.0080f, .0170f, v); const Vec3 c = centre(.405f); return Vec3{c.x + k * std::sin(a), .405f, c.z + k * 1.06f * std::cos(a)}; }, one(leatherDark), bind, true, false);
    for (const float y : {.165f, .300f}) {
        boot(detail, y, y + .024f, .0145f, leatherDark, 2, 0.f);
        const Vec3 c = centre(y);
        detail.box({c.x + e * (r(y) + .0160f), y + .012f, c.z}, {.0028f, 0, 0}, {0, .0145f, 0}, {0, 0, .0125f}, gold, shin);
    }
    const auto foot = [&](float y0, float y1, const Vec3& tone, float more, bool sole) { // Querschnitte von der Ferse zur Spitze
        w.grid(16, 14, [&](float u, float v) {
            const float z = mix(-.062f, .172f, v), k = std::sqrt(std::max(0.f, 1.f - std::pow(std::fabs(v * 2.f - 1.f), 5.f)));
            static const Curve half{{{0, .034f}, {.35f, .036f}, {.70f, .046f}, {1.f, .036f}}}, top{{{0, .105f}, {.30f, .112f}, {.52f, .088f}, {.75f, .062f}, {1.f, .044f}}};
            const float a = 2.f * pi * u, hx = (half(v) + more) * (k + .02f), ty = sole ? y1 : mix(y0, top(v), k);
            const float c = std::cos(a), n = std::sin(a);
            return Vec3{e * .133f + e * .012f * v + hx * (c < 0 ? -1.f : 1.f) * std::pow(std::fabs(c), .75f), n > 0 ? mix(y0 + .4f * (ty - y0), ty, std::pow(n, .8f)) : mix(y0 + .4f * (ty - y0), y0, std::pow(-n, .5f)), z};
        }, one(tone), rigid(shin), true);
    };
    foot(.018f, .11f, leather, 0.f, false);
    foot(.000f, .024f, leatherDark * .7f, .0050f, true);
    w.box({e * .134f, .016f, -.036f}, {.032f, 0, 0}, {0, .016f, 0}, {0, 0, .026f}, leatherDark * .7f, shin); // Absatz
}

// ---- Umhang, Gürtel, Schulterplatte, Schwert ----
inline void gear(Weaver& w, Weaver& detail) {
    const auto capeBind = [](const Vec3& p) { return Bind{Spine, p.x > 0 ? LegL : LegR, .55f * ease(1.05f, .55f, p.y) * ease(0.f, .07f, std::fabs(p.x))}; }; // hängt am Rücken, das hintere Bein schiebt ihn hinaus
    const auto cape = [](float u, float v, float in) {
        const float x = (u - .5f) * 2.f, a = x * mix(1.42f, 1.02f, ease(0.f, .3f, v)); // um den Rücken herum
        const float y = mix(1.462f, .300f, v) - .020f * v * std::cos(3.f * x);
        const float reach = mix(.092f, .335f, std::pow(v, .75f)) + .090f * ease(0.f, .07f, v) * (1.f - ease(.12f, .5f, v)) * std::fabs(std::sin(a)) - in;
        const float fold = .017f * std::sin(17.f * x + .6f * std::sin(3.f * v)) * ease(.04f, .6f, v);
        return Vec3{(reach + fold) * std::sin(a) * mix(1.42f, 1.10f, v), y + .030f * (1.f - ease(0.f, .10f, v)) * std::cos(a), -.018f - (reach + fold) * std::cos(a) * mix(.92f, 1.f, v)};
    };
    w.grid(56, 22, [&](float u, float v) { return cape(u, v, 0.f); }, [](float u, float v, const Vec3&) {
        const float x = (u - .5f) * 2.f;
        return v > .945f || std::fabs(x) > .965f ? gold : mix(crimson, crimsonDark, .40f - .40f * std::sin(17.f * x + .6f * std::sin(3.f * v)) * ease(.04f, .5f, v));
    }, capeBind);
    w.grid(40, 14, [&](float u, float v) { return cape(u, v, .006f); }, one(crimsonDark * .8f), capeBind, false, true);
    // Flechtband aus Gold über dem Saum
    for (int k = 0; k < 2; ++k)
        w.tube(4, 96, [&](float s) {
            const float v = .905f + .021f * std::sin(2.f * pi * 11.f * s + pi * float(k));
            const Vec3 p = cape(mix(.03f, .97f, s), v, 0.f), out = normalize(Vec3{p.x, 0, p.z + .018f});
            return p + out * (.0045f + .0022f * std::cos(2.f * pi * 11.f * s + pi * float(k)));
        }, [](float) { return std::pair{.0048f, .0030f}; }, one(gold), capeBind, {0, 1, 0}, false);
    // Pelzkragen: Büschel in drei Lagen um Schultern und Nacken
    for (int row = 0; row < 3; ++row)
        for (int i = 0; i < 34; ++i) {
            const float s = (float(i) + .5f * float(row % 2)) / 33.5f, a = mix(-2.30f, 2.30f, s), n = std::sin(17.3f * float(i) + 5.1f * float(row)), m = std::sin(9.7f * float(i) + 2.f * float(row));
            const float r = mix(.088f, .150f, float(row) / 2.f), y = mix(1.500f, 1.438f, float(row) / 2.f) - .030f * bump(std::fabs(a) - 2.3f, .6f);
            const Vec3 out{std::sin(a), 0, -std::cos(a)}, c{r * 1.30f * out.x, y, -.012f + r * .82f * out.z}, side{std::cos(a), 0, std::sin(a)};
            const Vec3 tone = mix(furDark, fur, std::clamp(.55f + .35f * n + .12f * float(2 - row), 0.f, 1.f));
            w.tube(5, 3, Path{{c - out * .012f, c + out * .022f + Vec3{0, .012f, 0} + side * (.006f * m), c + out * (.046f + .008f * n) + Vec3{0, -.010f, 0} + side * (.012f * m), c + out * (.058f + .010f * n) + Vec3{0, -.040f, 0} + side * (.018f * m)}},
                   [](float t) { const float k = 1.f - .92f * t * t; return std::pair{.0200f * k, .0135f * k}; }, [&](float, float v, const Vec3&) { return mix(tone * .84f, tone * 1.12f, v); },
                   [](const Vec3& p) { return Bind{Spine, p.x > 0 ? ArmL : ArmR, .30f * ease(.15f, .24f, std::fabs(p.x))}; }, {0, 1, 0});
        }
    const Trunk t;
    // Kordel mit zwei Spangen
    w.tube(6, 12, [&](float s) { const float a = mix(-1.05f, 1.05f, s); return t.at(a, 1.418f - .030f * std::cos(a), .026f); }, [](float) { return std::pair{.0042f, .0042f}; }, one(gold), rigid(Spine));
    for (const float e : {-1.f, 1.f}) {
        w.ball(t.at(e * 1.05f, 1.408f, .026f), {.0165f, .0165f, .0110f}, gold, Spine, 12, 6);
        w.ball(t.at(e * 1.05f, 1.408f, .036f), {.0085f, .0085f, .0070f}, ruby, Spine, 8, 5);
    }
    // Eine Schulterplatte rechts, drei Lagen Stahl mit Goldrand
    for (int k = 0; k < 3; ++k)
        w.grid(16, 6, [&](float u, float v) {
            const float a = mix(-1.45f, 1.45f, u), b = mix(.10f, 1.12f, v), r = .083f + .0045f * float(k);
            const Vec3 c{-.176f - .034f * float(k), 1.412f - .042f * float(k), -.002f};
            return c + Vec3{-r * std::sin(b) * std::cos(a) * .95f, r * std::cos(b) * .90f, r * std::sin(b) * std::sin(a) * 1.05f};
        }, [](float, float v, const Vec3&) { return v > .85f ? gold : mix(steel, steelDark, .25f * v); }, k == 0 ? Weaver::Skin([](const Vec3&) { return Bind{Spine, ArmR, .45f}; }) : rigid(ArmR), false, true);
    // Gürtel mit Schnalle, Taschen, Hammer und Bandmaß
    w.grid(40, 3, [&](float u, float v) { const float a = 2.f * pi * u; return t.at(a, mix(.978f, 1.016f, v) - .010f * std::cos(a - .5f), .0330f + .0020f * std::sin(pi * v)); }, one(leatherDark), rigid(Hips), true);
    w.box(t.at(0, .988f, .0370f), {.022f, 0, 0}, {0, .020f, 0}, {0, 0, .0035f}, gold, Hips);
    w.box(t.at(0, .988f, .0395f), {.013f, 0, 0}, {0, .011f, 0}, {0, 0, .0030f}, leatherDark, Hips);
    const auto pouch = [&](float a, float wide, const Vec3& c) {
        const Vec3 m = t.at(a, .955f, .056f), out = normalize(Vec3{std::sin(a), 0, std::cos(a)}), side{out.z, 0, -out.x};
        w.box(m, side * wide, {0, .033f, 0}, out * .019f, c, Hips);
        w.box(m + Vec3{0, .017f, 0} + out * .004f, side * (wide + .003f), {0, .019f, 0}, out * .0185f, c * .78f, Hips);
        w.ball(m + Vec3{0, .002f, 0} + out * .024f, {.0052f, .0052f, .0052f}, gold, Hips, 6, 4);
    };
    pouch(-.95f, .029f, leather);
    pouch(2.35f, .034f, leatherLight);
    const Vec3 tape = t.at(.80f, .950f, .054f); // Bandmaß
    w.box(tape, {.016f, 0, -.014f}, {0, .021f, 0}, {.0095f, 0, .0105f}, {.95f, .78f, .10f}, Hips);
    w.box(tape + Vec3{.0098f, 0, .0108f}, {.010f, 0, -.0088f}, {0, .012f, 0}, {.0006f, 0, .0006f}, {.15f, .15f, .17f}, Hips);
    const Vec3 loop = t.at(1.45f, .985f, .050f); // Hammer
    w.tube(8, 4, [&](float s) { return loop + Vec3{.004f + .020f * s, .040f - .270f * s, .004f}; }, [](float s) { return std::pair{.0085f + .003f * s, .0085f + .003f * s}; }, one(leatherLight * 1.1f), rigid(Hips));
    w.box(loop + Vec3{.004f, .052f, .004f}, {.017f, 0, 0}, {0, .017f, 0}, {0, 0, .040f}, steelDark, Hips);
    w.box(loop + Vec3{.004f, .052f, .050f}, {.021f, 0, 0}, {0, .021f, 0}, {0, 0, .010f}, steel, Hips);
}

/// Ihr Schwert, quer in der rechten Faust: Klinge mit Hohlkehle, Parierstange, Griff, Knauf. Ein eigenes Teil (worn.hpp).
inline void sword(Weaver& w, Weaver& detail) {
    const float sx = -.352f, sy = .778f;
    w.grid(8, 8, [&](float u, float v) {
        static const std::array<std::pair<float, float>, 9> form{{{0, .0285f}, {.0052f, .010f}, {.0022f, 0}, {.0052f, -.010f}, {0, -.0285f}, {-.0052f, -.010f}, {-.0022f, 0}, {-.0052f, .010f}, {0, .0285f}}};
        const auto& f = form[std::size_t(std::lround(u * 8.f))];
        const float z = mix(.105f, .985f, v), k = v > .85f ? std::max(.02f, 1.f - std::pow((v - .85f) / .15f, 1.5f)) : mix(1.f, .80f, v / .85f);
        return Vec3{sx + f.first * k, sy + f.second * k, z};
    }, [](float u, float v, const Vec3&) { const int k = int(std::lround(u * 8.f)); return k % 4 == 2 ? steelDark : k % 4 == 0 ? Vec3{.92f, .94f, .97f} : steel * (.95f + .1f * v); }, rigid(ForeR), true, true);
    // Runen W I L M A, auf beiden Seiten der Klinge
    const std::vector<std::vector<std::array<float, 4>>> runes{{{0, -1, 0, 1}, {0, 1, .55f, .55f}, {.55f, .55f, 0, .1f}}, {{0, -1, 0, 1}}, {{0, -1, 0, 1}, {0, 1, .5f, .35f}},
                                                               {{-.45f, -1, -.45f, 1}, {.45f, -1, .45f, 1}, {-.45f, 1, .45f, .1f}, {.45f, 1, -.45f, .1f}}, {{0, -1, 0, 1}, {0, 1, .5f, .45f}, {0, .45f, .5f, -.1f}}};
    for (const float side : {-1.f, 1.f})
        for (std::size_t k = 0; k < runes.size(); ++k)
            for (const auto& b : runes[k]) { // Schrift läuft zur Spitze, die Balken stehen quer
                const float z0 = .200f + .052f * float(k), h = .0115f, x = sx + side * .0058f;
                const Vec3 p{x, sy + b[1] * h, z0 + b[0] * h * 1.6f}, q{x, sy + b[3] * h, z0 + b[2] * h * 1.6f}, d = q - p;
                detail.box((p + q) * .5f, {.0012f, 0, 0}, d * .5f, normalize(cross(d, Vec3{1, 0, 0})) * .0019f, screen, ForeR);
            }
    w.tube(8, 8, [&](float s) { const float a = (s - .5f) * 2.f; return Vec3{sx, sy + .105f * a, .094f + .022f * a * a}; }, [](float s) { const float k = .0095f + .0045f * std::pow(std::fabs(s - .5f) * 2.f, 3.f); return std::pair{k, k}; }, one(gold), rigid(ForeR), {1, 0, 0});
    w.ball({sx, sy, .094f}, {.0150f, .0170f, .0130f}, gold, ForeR, 10, 6);
    w.ball({sx - .013f, sy, .096f}, {.0060f, .0080f, .0080f}, ruby, ForeR, 8, 5);
    w.tube(8, 14, [&](float s) { return Vec3{sx, sy, mix(.086f, -.082f, s)}; }, [](float s) { const float k = .0125f + .0016f * std::sin(s * 40.f); return std::pair{k, k}; },
           [](float, float v, const Vec3&) { return mix(leatherDark, leather, .5f + .5f * std::sin(v * 40.f)); }, rigid(ForeR), {1, 0, 0});
    w.ball({sx, sy, -.098f}, {.0185f, .0185f, .0165f}, gold, ForeR, 12, 7);
}

/// Kopf etwas größer und tiefer: gebaut ist er für sich, der Hals bleibt so kurz. Gilt auch für alles, was sie auf dem Kopf trägt.
inline void settleHead(Weaver& part) {
    for (std::size_t i = 0; i + 10 < part.model.mesh.vertices.size(); i += 11) {
        float* f = &part.model.mesh.vertices[i];
        const float k = ease(1.50f, 1.60f, f[1]);
        const Vec3 c{0, 1.575f, .015f}, q = c + (Vec3{f[0], f[1], f[2]} - c) * 1.09f - Vec3{0, .034f, 0};
        f[0] = mix(f[0], q.x, k); f[1] = mix(f[1], q.y, k); f[2] = mix(f[2], q.z, k);
    }
}

/// Fertige Figur ohne Schwert und Reif, die trägt sie als Teile (worn.hpp). Gesicht, Riemen und Runen bleiben fein, der Rest wird sparsamer; mit `rough` darf er so viele Meter abweichen.
inline sc::Model model(float rough = .0006f, float fine = .00022f) {
    Weaver face, rest;
    head(face);
    hair(rest);
    for (auto* part : {&face, &rest}) settleHead(*part);
    trunk(rest);
    skirt(rest);
    for (const float e : {1.f, -1.f}) arm(rest, face, e), leg(rest, face, e);
    gear(rest, face);
    auto all = lighten(rest.model, rough, true);
    const auto fineFace = lighten(face.model, fine, true);
    sc::append(all.mesh, fineFace.mesh);
    all.joints.insert(all.joints.end(), fineFace.joints.begin(), fineFace.joints.end());
    all.weights.insert(all.weights.end(), fineFace.weights.begin(), fineFace.weights.end());
    return all;
}

} // namespace towerdefense::wilma
