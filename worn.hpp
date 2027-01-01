// Ausrüstung als eigene 3D-Modelle, für jede Figur mit Haltepunkten (fuhgame::project::ModelSocket): heute Wilma und Untote, morgen
// andere Helden. Modelliert ist jedes Stück am ruhenden Körper von Wilma, das ist das Grundmaß. partsOf() zerlegt es in Teile je
// Körperteil ("gear-mail.chest", "gear-mail.arm.l"), die Engine setzt sie an die Figur und streckt sie auf deren Maß.
#pragma once

#include "items.hpp"
#include "wilma.hpp"

#include <array>
#include <fuhgame/project/model_sockets.hpp>

#include <map>
#include <string>

namespace towerdefense::worn {

using namespace wilma;

constexpr float fistX = -.352f, fistY = .778f; ///< Mitte der rechten Faust, Griff längs nach vorn (+Z)
const Vec3 violet{.30f, .14f, .42f}, glassRed{.80f, .10f, .10f}, glassGreen{.20f, .56f, .16f}, bone{.96f, .93f, .84f}, links{.47f, .52f, .56f}, amber{.88f, .44f, .15f};

inline Weaver::Colour wrapped() { return [](float, float v, const Vec3&) { return mix(leatherDark, leather, .5f + .5f * std::sin(v * 40.f)); }; }
/// Stiel längs durch die Faust.
inline void haft(Weaver& w, float back, float front, float r, const Vec3& tone) {
    w.tube(8, 6, [=](float s) { return Vec3{fistX, fistY, mix(back, front, s)}; }, [=](float) { return std::pair{r, r}; }, one(tone), rigid(ForeR), {1, 0, 0});
    w.tube(8, 10, [=](float s) { return Vec3{fistX, fistY, mix(-.075f, .085f, s)}; }, [=](float) { return std::pair{r + .003f, r + .003f}; }, wrapped(), rigid(ForeR), {1, 0, 0});
}
inline void ringOn(Weaver& w, float z, float r, float half, const Vec3& tone) {
    w.tube(10, 2, [=](float s) { return Vec3{fistX, fistY, z + (s - .5f) * 2.f * half}; }, [=](float) { return std::pair{r, r}; }, one(tone), rigid(ForeR), {1, 0, 0});
}
/// Gerade Klinge ab z0 nach vorn, in der Hand mit Mitte (x, y).
inline void knife(Weaver& w, float x, float y, float z0, float z1, float wide, int joint, const Vec3& hilt) {
    w.grid(8, 7, [=](float u, float v) {
        static const std::array<std::pair<float, float>, 9> form{{{0, 1.f}, {.0055f, .3f}, {.0030f, 0}, {.0055f, -.3f}, {0, -1.f}, {-.0055f, -.3f}, {-.0030f, 0}, {-.0055f, .3f}, {0, 1.f}}};
        const auto& f = form[std::size_t(std::lround(u * 8.f))];
        const float k = std::max(.02f, 1.f - std::pow(std::max(0.f, v - .35f) / .65f, 1.7f));
        return Vec3{x + f.first * k, y + f.second * wide * k, mix(z0, z1, v)};
    }, [](float u, float, const Vec3&) { const int k = int(std::lround(u * 8.f)); return k % 4 == 2 ? steelDark : k % 4 == 0 ? Vec3{.92f, .94f, .97f} : steel; }, rigid(joint), true, true);
    w.tube(8, 6, [=](float s) { const float a = (s - .5f) * 2.f; return Vec3{x, y + .070f * a, z0 - .008f + .018f * a * a}; }, [](float) { return std::pair{.0090f, .0090f}; }, one(hilt), rigid(joint), {1, 0, 0});
    w.tube(8, 8, [=](float s) { return Vec3{x, y, mix(z0 - .012f, -.070f, s)}; }, [](float) { return std::pair{.0125f, .0125f}; }, wrapped(), rigid(joint), {1, 0, 0});
    w.ball({x, y, -.080f}, {.0165f, .0165f, .0150f}, hilt, joint, 10, 6);
}

// ---- Waffen ----
inline void axe(Weaver& w) {
    haft(w, -.22f, .60f, .0140f, leatherLight);
    for (const float side : {-1.f, 1.f}) { // Blatt mit Bart, die Schneide nach unten
        w.grid(10, 5, [=](float u, float v) {
            const float a = (u - .5f) * 2.f, half = mix(.034f, .135f, std::pow(v, 1.4f)), low = -.004f - .180f * v + .034f * a * a * v;
            return Vec3{fistX + side * mix(.0170f, .0012f, std::pow(v, .8f)), fistY + low, .505f + half * a - .020f * v};
        }, [](float, float v, const Vec3&) { return v > .85f ? Vec3{.92f, .94f, .97f} : mix(steelDark, steel, v); }, rigid(ForeR), false, side > 0);
        w.grid(4, 3, [=](float u, float v) { return Vec3{fistX + side * mix(.0165f, .0060f, v), fistY + .075f * v, .505f + (u - .5f) * mix(.066f, .050f, v)}; }, one(steelDark), rigid(ForeR), false, side < 0);
    }
    ringOn(w, .555f, .0195f, .008f, gold);
    ringOn(w, .455f, .0195f, .008f, gold);
}
inline void hammer(Weaver& w) {
    haft(w, -.24f, .60f, .0155f, leather);
    w.box({fistX, fistY - .010f, .545f}, {.052f, 0, 0}, {0, .098f, 0}, {0, 0, .056f}, steelDark, ForeR);
    for (const float y : {-.108f, .088f}) w.box({fistX, fistY + y, .545f}, {.058f, 0, 0}, {0, .017f, 0}, {0, 0, .062f}, steel, ForeR);
    w.box({fistX, fistY - .010f, .545f}, {.055f, 0, 0}, {0, .014f, 0}, {0, 0, .059f}, gold, ForeR);
    for (const float side : {-1.f, 1.f}) w.ball({fistX + side * .054f, fistY - .010f, .545f}, {.010f, .020f, .020f}, screen, ForeR, 10, 6);
    ringOn(w, .475f, .0230f, .012f, gold);
}
inline void staff(Weaver& w) {
    haft(w, -.52f, .56f, .0130f, leather);
    for (int i = 0; i < 4; ++i) { // Zinken um den Stein
        const float a = .5f * pi * float(i) + .785f, x = std::cos(a), y = std::sin(a);
        w.tube(6, 7, Path{{{fistX, fistY, .54f}, {fistX + .040f * x, fistY + .040f * y, .59f}, {fistX + .052f * x, fistY + .052f * y, .65f}, {fistX + .022f * x, fistY + .022f * y, .72f}}},
               [](float t) { const float k = .0095f * (1.f - .6f * t); return std::pair{k, k}; }, one(gold), rigid(ForeR));
    }
    w.ball({fistX, fistY, .645f}, {.036f, .036f, .046f}, screen, ForeR, 12, 8);
    ringOn(w, .530f, .0210f, .012f, gold);
    ringOn(w, -.510f, .0185f, .014f, gold);
}

// ---- Zweite Hand: Schild am linken Unterarm, Blick nach außen ----
const Vec3 strapped{.418f, 1.010f, .015f};
inline void roundShield(Weaver& w) {
    const float r = .265f;
    for (const bool back : {false, true})
        w.grid(32, 5, [=](float u, float v) {
            const float a = 2.f * pi * u, k = back ? v * .97f : v;
            return strapped + Vec3{.050f * (1.f - k * k) - (back ? .014f : 0.f), r * k * std::cos(a), r * k * std::sin(a)};
        }, [=](float u, float, const Vec3&) { return back ? leatherDark : int(u * 4.f - 1e-4f) % 2 ? bone : blue; }, rigid(ForeL), false, back ? 0 : 1);
    w.tube(8, 36, [=](float s) { const float a = 2.f * pi * s; return strapped + Vec3{-.004f, r * std::cos(a), r * std::sin(a)}; }, [](float) { return std::pair{.0150f, .0150f}; }, one(steel), rigid(ForeL), {1, 0, 0}, false);
    w.ball(strapped + Vec3{.050f, 0, 0}, {.036f, .060f, .060f}, gold, ForeL, 14, 8);
    for (int i = 0; i < 8; ++i) { const float a = .25f * pi * float(i) + .39f; w.ball(strapped + Vec3{.016f, .218f * std::cos(a), .218f * std::sin(a)}, {.010f, .011f, .011f}, gold, ForeL, 6, 4); }
}
inline void towerShield(Weaver& w) {
    const auto at = [](float across, float down, float lift) { // unten spitz, quer gewölbt
        const float half = .215f * std::sqrt(std::max(0.f, 1.f - std::pow(std::max(0.f, down - .42f) / .58f, 1.9f)));
        return strapped + Vec3{.060f * (1.f - across * across) + lift, .330f - .800f * down, half * across};
    };
    const auto rim = [](float across, float down) { return std::fabs(across) > .87f || down < .035f || down > .955f; };
    w.grid(16, 18, [&](float u, float v) { return at((u - .5f) * 2.f, v, 0.f); }, [&](float u, float v, const Vec3&) {
        const float a = (u - .5f) * 2.f;
        return rim(a, v) ? steel : std::fabs(a) < .15f || std::fabs(v - .34f) < .045f ? gold : crimson;
    }, rigid(ForeL), false, false);
    w.grid(8, 9, [&](float u, float v) { return at((u - .5f) * 1.96f, v, -.016f); }, one(leatherDark), rigid(ForeL), false, true);
    w.ball(at(0, .34f, .004f), {.020f, .038f, .038f}, steel, ForeL, 12, 7);
}

// ---- Kopf ----
/// Glocke über dem Haar; `low(a)` ist der untere Rand je Richtung (0 = vorn).
inline void bell(Weaver& w, float more, const std::function<float(float)>& low, const Weaver::Colour& colour) {
    w.grid(36, 14, [&](float u, float v) {
        const float a = 2.f * pi * u, s = a > pi ? a - 2.f * pi : a, b = std::min(1.f, v / .6f) * .5f * pi, y = 1.758f + (.131f + more) * std::cos(b);
        const float x = (.133f + more) * std::sin(b) * std::sin(s), z = .016f + ((std::cos(s) > 0 ? .131f : .140f) + more) * std::sin(b) * std::cos(s);
        return Vec3{x, v <= .6f ? y : mix(1.758f, low(s), (v - .6f) / .4f), z};
    }, colour, rigid(Head), true);
}
inline void brim(Weaver& w, float more, float r, const std::function<float(float)>& low, const Vec3& tone) {
    w.tube(6, 40, [&](float t) { const float a = 2.f * pi * t; const float s = a > pi ? a - 2.f * pi : a; return Vec3{(.133f + more) * std::sin(s), low(s), .016f + ((std::cos(s) > 0 ? .131f : .140f) + more) * std::cos(s)}; },
           [=](float) { return std::pair{r, r}; }, one(tone), rigid(Head), {0, 1, 0}, false);
}
inline void cap(Weaver& w) {
    const auto low = [](float a) { return 1.752f - .030f * (1.f - std::cos(a)) * .5f; };
    bell(w, .002f, low, [](float u, float v, const Vec3&) { return mix(leatherLight, leatherDark, std::pow(std::fabs(std::cos(3.f * 2.f * pi * u)), 20.f) * (v > .1f ? .8f : 0.f)); });
    brim(w, .006f, .0150f, low, leatherDark);
    w.tube(5, 8, Path{{{.120f, 1.750f, .040f}, {.150f, 1.830f, .000f}, {.165f, 1.910f, -.060f}, {.160f, 1.950f, -.140f}}}, [](float t) { const float k = std::sin(pi * mix(.12f, .97f, t)); return std::pair{.026f * k, .004f}; }, one(glassGreen), rigid(Head));
}
inline void helm(Weaver& w) {
    const auto low = [](float a) { return mix(1.755f, 1.632f, ease(.55f, 1.05f, std::fabs(a))); };
    bell(w, .006f, low, [](float u, float, const Vec3&) { const float a = std::fabs(u > .5f ? u - 1.f : u); return a < .022f || std::fabs(a - .25f) < .012f ? gold : steel; });
    brim(w, .007f, .0085f, low, gold);
    w.box({0, 1.722f, .150f}, {.010f, 0, 0}, {0, .040f, 0}, {0, 0, .006f}, gold, Head); // Nasenschiene
    w.ball({0, 1.888f, .012f}, {.016f, .024f, .016f}, gold, Head, 10, 6);
}
inline void wingHelm(Weaver& w) {
    const auto low = [](float a) { return 1.768f - .012f * (1.f - std::cos(a)); };
    bell(w, -.004f, low, [](float u, float, const Vec3&) { const float a = std::fabs(u > .5f ? u - 1.f : u); return a < .022f || std::fabs(a - .25f) < .012f ? gold : steel; });
    circlet(w); // Reif und Flügel sitzen als Rand darauf
}

// ---- Rumpf ----
/// Ärmel über dem Hemd, von der Schulter an.
inline void sleeve(Weaver& w, float e, float until, float more, const Weaver::Colour& colour) {
    const int upper = e > 0 ? ArmL : ArmR;
    const Path line{{{e * .172f, 1.408f, -.002f}, {e * .225f, 1.345f, -.004f}, {e * .278f, 1.235f, -.005f}, {e * .318f, 1.145f, -.004f}, {e * .330f, 1.050f, -.002f}}};
    w.grid(16, 6, [&](float u, float v) {
        const float a = -2.f * pi * u * e, t = v * until;
        static const Curve r{{{0, .060f}, {.12f, .0725f}, {.30f, .0685f}, {.50f, .0575f}, {1.f, .0560f}}};
        const Vec3 along = normalize(line(t + .02f) - line(std::max(0.f, t - .02f))), side = normalize(cross(Vec3{0, 0, 1}, along)), top = cross(along, side);
        const float k = r(t) * 1.05f + more;
        return line(t) + side * (k * std::cos(a)) + top * (k * std::sin(a));
    }, colour, rigid(upper), true);
}
inline void shell(Weaver& w, int around, int rows, float y0, float y1, float more, const Weaver::Colour& colour, float dip = .050f) {
    const Trunk t;
    w.grid(around, rows, [=](float u, float v) {
        const float a = 2.f * pi * u, s = a > pi ? a - 2.f * pi : a;
        return t.at(a, mix(y0, y1, v) - dip * bump(s, .55f) * ease(.80f, 1.f, v), more);
    }, colour, rigid(Spine), true);
}
inline void mail(Weaver& w) {
    const auto rings = [](int, int rows) { return [=](float, float v, const Vec3&) { return links * (int(std::lround(v * float(rows))) % 2 ? 1.12f : .90f); }; }; // das Geflecht kommt vom Material
    shell(w, 44, 22, .905f, 1.425f, .0245f, rings(44, 22));
    shell(w, 44, 1, .880f, .908f, .0260f, one(gold), 0.f);
    for (const float e : {-1.f, 1.f}) sleeve(w, e, .46f, .006f, rings(16, 6));
}
inline void pauldron(Weaver& w, float e, float size) {
    for (int k = 0; k < 3; ++k)
        w.grid(14, 6, [=](float u, float v) {
            const float a = mix(-1.45f, 1.45f, u), b = mix(.10f, 1.15f, v), r = size + .005f * float(k);
            const Vec3 c{e * (.176f + .034f * float(k)), 1.414f - .042f * float(k), -.002f};
            return c + Vec3{e * r * std::sin(b) * std::cos(a) * .95f, r * std::cos(b) * .90f, r * std::sin(b) * std::sin(a) * 1.05f};
        }, [](float, float v, const Vec3&) { return v > .82f ? gold : mix(steel, steelDark, .25f * v); }, rigid(e > 0 ? ArmL : ArmR), false, e < 0);
}
inline void plate(Weaver& w) {
    shell(w, 40, 14, 1.020f, 1.415f, .0290f, [](float u, float v, const Vec3&) { const float a = std::fabs(u > .5f ? u - 1.f : u); return v > .93f || v < .05f || a < .014f ? gold : mix(steelDark, steel, .4f + .6f * v); });
    const Trunk t;
    for (int k = 0; k < 3; ++k) // Schoß aus drei Reifen
        w.grid(40, 2, [=](float u, float v) { return t.at(2.f * pi * u, mix(.975f - .044f * float(k), .925f - .044f * float(k), v), .036f + .010f * float(k) + .010f * v); },
               [](float, float v, const Vec3&) { return v > .7f ? gold : steel; }, rigid(Hips), true);
    for (const float e : {-1.f, 1.f}) pauldron(w, e, .092f), sleeve(w, e, .5f, .008f, [](float, float v, const Vec3&) { return v > .85f ? gold : steelDark; });
}
inline void pelt(Weaver& w) {
    const Trunk t;
    shell(w, 32, 8, .930f, 1.420f, .0220f, one(furDark * .8f));
    for (int row = 0; row < 7; ++row) // Zotteln, von unten nach oben gelegt
        for (int i = 0; i < 20; ++i) {
            const float a = 2.f * pi * (float(i) + .5f * float(row % 2)) / 20.f, y = .985f + .068f * float(row), n = std::sin(12.9f * float(i) + 7.7f * float(row));
            const Vec3 tone = mix(furDark * .72f, fur * .85f, std::clamp(.5f + .5f * n, 0.f, 1.f));
            w.tube(4, 3, [=](float s) { return t.at(a + .05f * n * s, y - .088f * s, .024f + .012f * std::sin(pi * s)); }, [](float s) { const float k = 1.f - .9f * s * s; return std::pair{.034f * k, .010f * k}; }, one(tone), rigid(Spine), {0, 0, 1});
        }
    w.ball(t.at(0, 1.355f, .036f), {.024f, .024f, .012f}, gold, Spine, 12, 6);
}

// ---- Hände ----
/// Stulpe am Unterarm und Rücken der Hand; `flare` weitet den Rand am Ellenbogen.
inline void cuffs(Weaver& w, float more, float flare, float from, const Weaver::Colour& cuff, const Vec3& back) {
    for (const float e : {-1.f, 1.f}) {
        const int fore = e > 0 ? ForeL : ForeR;
        const Vec3 elbow{e * .318f, 1.145f, -.004f}, wrist{e * .348f, .905f, .004f}, palm{e * .356f, .838f, .008f};
        w.tube(16, 7, [=](float s) { return mix(elbow, wrist, mix(.24f, 1.f, mix(from, 1.f, s))); }, [=](float s) { const float r = mix(.0510f, .0310f, ease(0.f, 1.f, mix(from, 1.f, s))) + more + flare * (1.f - s) * (1.f - s); return std::pair{r, r * .94f}; }, cuff, rigid(fore), {0, 0, 1}, false);
        w.tube(12, 5, [=](float s) { return mix(wrist + Vec3{0, .012f, 0}, palm + Vec3{e * .002f, -.026f, .002f}, s); }, [=](float s) { return std::pair{.0205f + .4f * more, .0245f + .0130f * s + .4f * more}; }, one(back), rigid(fore), {0, 0, 1});
    }
}
inline void gloves(Weaver& w) { cuffs(w, .0075f, .006f, .1f, [](float, float v, const Vec3&) { return v < .16f || (v > .45f && v < .60f) ? leatherDark : leatherLight; }, leatherLight); }
inline void gauntlets(Weaver& w) {
    cuffs(w, .0095f, .024f, 0.f, [](float, float v, const Vec3&) { return v < .16f ? gold : (v > .45f && v < .60f) ? steelDark : steel; }, steel);
    for (const float e : {-1.f, 1.f})
        for (int i = 0; i < 4; ++i) w.ball({e * .372f, .812f, .034f - .0165f * float(i)}, {.012f, .013f, .0085f}, steel, e > 0 ? ForeL : ForeR, 8, 5);
}
inline void claws(Weaver& w) {
    cuffs(w, .0070f, .004f, .2f, [](float, float v, const Vec3&) { return int(v * 7.f) % 2 ? violet : leatherDark; }, violet);
    for (const float e : {-1.f, 1.f})
        for (int i = 0; i < 3; ++i) {
            const float z = .028f - .020f * float(i);
            w.tube(5, 5, Path{{{e * .374f, .835f, z}, {e * .386f, .790f, z + .010f}, {e * .384f, .740f, z + .026f}}}, [](float t) { const float k = .0062f * (1.f - .9f * t); return std::pair{k, k}; }, one(steel), rigid(e > 0 ? ForeL : ForeR));
        }
}

// ---- Füße ----
struct Shank { ///< Verlauf des Beins wie in wilma.hpp
    float e;
    Vec3 centre(float y) const {
        const Path line{{{e * .076f, .955f, .002f}, {e * .092f, .80f, .010f}, {e * .108f, .64f, .010f}, {e * .120f, .50f, .006f}, {e * .126f, .36f, -.006f}, {e * .130f, .22f, -.008f}, {e * .132f, .10f, .000f}}};
        return line(std::clamp((.955f - y) / .855f, 0.f, 1.f));
    }
    float r(float y) const { static const Curve c{{{.10f, .040f}, {.20f, .043f}, {.33f, .0565f}, {.42f, .0520f}, {.50f, .0530f}, {.64f, .0680f}}}; return c(y); }
    int shin() const { return e > 0 ? ShinL : ShinR; }
    void tube(Weaver& w, float y0, float y1, float more, int rows, const Weaver::Colour& colour) const {
        const Shank leg = *this;
        w.grid(18, rows, [=](float u, float v) { const float a = 2.f * pi * u, y = mix(y0, y1, v), k = leg.r(y) + more; const Vec3 c = leg.centre(y); return Vec3{c.x + k * std::sin(a), y, c.z + k * 1.06f * std::cos(a)}; }, colour, rigid(shin()), true);
    }
    void shoe(Weaver& w, float more, const Weaver::Colour& colour) const {
        const float e = this->e;
        w.grid(14, 10, [=](float u, float v) {
            const float z = mix(-.066f, .178f, v), k = std::sqrt(std::max(0.f, 1.f - std::pow(std::fabs(v * 2.f - 1.f), 5.f)));
            static const Curve half{{{0, .034f}, {.35f, .036f}, {.70f, .046f}, {1.f, .036f}}}, top{{{0, .105f}, {.30f, .112f}, {.52f, .088f}, {.75f, .062f}, {1.f, .044f}}};
            const float a = 2.f * pi * u, hx = (half(v) + more) * (k + .02f), ty = mix(.022f, top(v) + more, k), c = std::cos(a), n = std::sin(a);
            return Vec3{e * .133f + e * .012f * v + hx * (c < 0 ? -1.f : 1.f) * std::pow(std::fabs(c), .75f), n > 0 ? mix(.022f + .4f * (ty - .022f), ty, std::pow(n, .8f)) : mix(.022f + .4f * (ty - .022f), .022f, std::pow(-n, .5f)), z};
        }, colour, rigid(shin()), true);
    }
};
inline void boots(Weaver& w) { // Botenstiefel: Goldborten und kleine Flügel an den Knöcheln
    for (const float e : {-1.f, 1.f}) {
        const Shank leg{e};
        leg.tube(w, .400f, .490f, .0225f, 3, [](float, float v, const Vec3&) { return v < .2f || v > .8f ? gold : blue; });
        leg.tube(w, .085f, .110f, .0165f, 1, one(gold));
        for (int i = 0; i < 5; ++i) {
            const float up = mix(.35f, 1.25f, float(i) / 4.f), len = .100f + .016f * float(i);
            const Vec3 root{e * .184f, .150f, -.012f}, dir{e * .30f, std::sin(up), -std::cos(up)};
            w.tube(4, 5, [=](float t) { return root + dir * (len * t); }, [](float t) { const float k = std::sin(pi * mix(.15f, .97f, t)); return std::pair{.0130f * k, .0035f}; }, one(i % 2 ? feather : bone), rigid(leg.shin()), {e, 0, 0});
        }
        w.ball({e * .184f, .150f, -.010f}, {.010f, .016f, .016f}, gold, leg.shin(), 8, 6);
    }
}
inline void greaves(Weaver& w) {
    for (const float e : {-1.f, 1.f}) {
        const Shank leg{e};
        leg.tube(w, .110f, .440f, .0190f, 8, [](float u, float v, const Vec3&) { const float a = std::fabs(u > .5f ? u - 1.f : u); return v < .05f || v > .95f || a < .03f ? gold : mix(steelDark, steel, .4f + .6f * v); });
        const Vec3 knee = leg.centre(.490f);
        w.ball(knee + Vec3{0, 0, .034f}, {.056f, .062f, .050f}, steel, leg.shin(), 14, 9);
        w.ball(knee + Vec3{0, 0, .084f}, {.014f, .018f, .010f}, gold, leg.shin(), 8, 5);
        leg.shoe(w, .0060f, [](float, float v, const Vec3&) { return int(v * 7.f) % 2 ? steelDark : steel; });
    }
}

// ---- Amulett ----
inline Vec3 pendant(Weaver& w) { // Kette um den Hals, Rückgabe: Mitte des Anhängers
    const Trunk t;
    w.tube(5, 26, [=](float s) { const float a = mix(-2.1f, 2.1f, s); return t.at(a, 1.452f - .112f * std::pow(std::max(0.f, std::cos(a * .75f)), 1.5f), .034f); }, [](float) { return std::pair{.0038f, .0038f}; }, one(gold), rigid(Spine), {0, 0, 1});
    return t.at(0, 1.318f, .044f);
}
inline void rune(Weaver& w) {
    const Vec3 c = pendant(w);
    w.ball(c, {.028f, .036f, .013f}, steelDark, Spine, 7, 6);
    w.box(c + Vec3{-.004f, 0, .0125f}, {.0028f, 0, 0}, {0, .021f, 0}, {0, 0, .0020f}, screen, Spine);
    for (const float y : {.013f, .000f}) w.box(c + Vec3{.005f, y, .0125f}, {.0095f, .0060f, 0}, {-.0016f, .0024f, 0}, {0, 0, .0020f}, screen, Spine);
}
inline void amberStone(Weaver& w) { const Vec3 c = pendant(w); w.ball(c, {.032f, .036f, .014f}, gold, Spine, 14, 6); w.ball(c + Vec3{0, 0, .008f}, {.025f, .029f, .015f}, amber, Spine, 12, 7); }
inline void fang(Weaver& w) {
    const Vec3 c = pendant(w);
    for (int i = -1; i <= 1; ++i) {
        const float x = .030f * float(i), len = i ? .046f : .072f;
        w.tube(7, 6, Path{{c + Vec3{x, .024f, 0}, c + Vec3{x * 1.05f, .024f - .5f * len, .008f}, c + Vec3{x * .9f, .024f - len, .002f}}}, [=](float t) { const float k = (i ? .0085f : .0125f) * (1.f - .92f * t * t); return std::pair{k, k}; }, one(bone), rigid(Spine));
        w.ball(c + Vec3{x, .026f, 0}, {.0125f, .0085f, .0110f}, gold, Spine, 8, 5);
    }
}
inline void eye(Weaver& w) {
    const Vec3 c = pendant(w);
    w.ball(c, {.038f, .032f, .012f}, gold, Spine, 14, 6);
    w.ball(c + Vec3{0, 0, .007f}, {.027f, .022f, .012f}, ruby, Spine, 12, 6);
    w.ball(c + Vec3{0, 0, .0165f}, {.0050f, .0170f, .0035f}, ink, Spine, 8, 5);
}

// ---- Tasche ----
inline void strap(Weaver& w) { // quer über die Brust
    const Trunk t;
    w.tube(6, 18, [=](float s) { return t.at(mix(-1.55f, 1.05f, s), mix(.965f, 1.430f, s), .034f); }, [](float) { return std::pair{.0170f, .0040f}; }, one(leatherDark), rigid(Spine), {0, 0, 1});
    w.tube(6, 14, [=](float s) { return t.at(mix(4.73f, 2.30f, s), mix(.965f, 1.430f, s), .034f); }, [](float) { return std::pair{.0170f, .0040f}; }, one(leatherDark), rigid(Spine), {0, 0, 1});
}
inline void satchel(Weaver& w) {
    strap(w);
    const Trunk t;
    const Vec3 m = t.at(-1.62f, .895f, .088f), out{-1, 0, 0}, side{0, 0, 1};
    w.box(m, side * .090f, {0, .068f, 0}, out * .036f, leatherLight, Hips);
    w.box(m + Vec3{-.004f, .030f, 0}, side * .094f, {0, .042f, 0}, out * .036f, leather, Hips);
    w.box(m + Vec3{-.042f, -.004f, 0}, side * .014f, {0, .018f, 0}, out * .004f, gold, Hips);
}
inline void flasks(Weaver& w) {
    strap(w);
    const Trunk t;
    int k = 0;
    for (const auto& [a, tone] : {std::pair{-1.42f, glassRed}, {-1.86f, glassGreen}, {.42f, glassRed}}) {
        const Vec3 c = t.at(a, .925f - (k++ == 2 ? .010f : 0.f), .068f);
        w.ball(c, {.034f, .037f, .034f}, tone, Hips, 12, 8);
        w.tube(8, 2, [=](float s) { return c + Vec3{0, .030f + .034f * s, 0}; }, [](float) { return std::pair{.0110f, .0110f}; }, one(bone), rigid(Hips), {0, 0, 1});
        w.ball(c + Vec3{0, .070f, 0}, {.0130f, .0090f, .0130f}, leather, Hips, 8, 5);
    }
}

// ---- Haltepunkte ----
using fuhgame::project::SocketPlace;
/// Das Grundmaß: Wilma ohne Haar, Kleid und Umhang. Dieselben Namen hat jede Figur am Skelett aus zombie.hpp.
inline const std::vector<SocketPlace>& reference() {
    static const std::vector<SocketPlace> places{
        {"hips", Hips, {0, .95f, 0}, {.316f, .260f, .218f}}, {"chest", Spine, {0, 1.25f, .010f}, {.308f, .460f, .210f}}, {"head", Head, {0, 1.700f, .020f}, {.210f, .290f, .218f}},
        {"arm.l", ArmL, {.265f, 1.285f, -.004f}, {.135f, .290f, .135f}}, {"arm.r", ArmR, {-.265f, 1.285f, -.004f}, {.135f, .290f, .135f}},
        {"fore.l", ForeL, {.335f, 1.010f, 0}, {.100f, .270f, .095f}}, {"fore.r", ForeR, {-.335f, 1.010f, 0}, {.100f, .270f, .095f}},
        {"hand.l", ForeL, {.352f, .778f, 0}, {.075f, .110f, .080f}}, {"hand.r", ForeR, {fistX, fistY, 0}, {.075f, .110f, .080f}},
        {"shin.l", ShinL, {.130f, .250f, .010f}, {.115f, .480f, .120f}}, {"shin.r", ShinR, {-.130f, .250f, .010f}, {.115f, .480f, .120f}}};
    return places;
}
/// Haltepunkte einer anderen Figur am selben Skelett, aus ihrem Netz gemessen. Hände wachsen gleichmäßig mit dem Unterarm.
inline std::vector<SocketPlace> measured(const sc::Model& figure) {
    auto places = reference();
    for (auto& place : places) {
        Vec3 low{9, 9, 9}, high{-9, -9, -9};
        for (std::size_t v = 0; v < figure.mesh.vertexCount(); ++v) {
            int best = 0;
            for (int k = 1; k < 4; ++k) if (figure.weights[v * 4 + std::size_t(k)] > figure.weights[v * 4 + std::size_t(best)]) best = k;
            if (figure.joints[v * 4 + std::size_t(best)] != place.joint) continue;
            const float* f = &figure.mesh.vertices[v * 11];
            low = {std::min(low.x, f[0]), std::min(low.y, f[1]), std::min(low.z, f[2])};
            high = {std::max(high.x, f[0]), std::max(high.y, f[1]), std::max(high.z, f[2])};
        }
        if (low.x > high.x) continue;
        const Vec3 size = high - low, middle = (low + high) * .5f;
        if (place.name.rfind("hand", 0) == 0) { // die Faust ist das untere Ende
            const float grown = std::clamp(size.y / .36f, .8f, 1.6f);
            place.size = place.size * grown;
            place.middle = {middle.x, low.y + .075f * grown, middle.z};
        } else if (place.name.rfind("shin", 0) == 0) { // der Fuß zählt nicht zur Dicke
            if (size.y > .5f * place.size.y) place.middle = {middle.x, low.y + .52f * size.y, place.middle.z}; // sonst steckt das Bein im Kittel
            place.size = {std::min(size.x, place.size.x * 1.6f), std::clamp(size.y, .8f * place.size.y, 1.35f * place.size.y), std::min(size.z, place.size.z * 1.5f)};
        } else { // Kapuzen, Ohren und Kittel zählen nur ein Stück weit
            const float most = place.name == "head" ? 1.18f : 1.35f;
            const auto fit = [&](float own, float usual) { return std::clamp(own, .8f * usual, most * usual); };
            const Vec3 usual = place.size;
            place.size = {fit(size.x, usual.x), fit(size.y, usual.y), fit(size.z, usual.z)};
            place.middle = {middle.x, place.name == "head" ? high.y - .5f * std::min(size.y, place.size.y) - .3f * std::max(0.f, size.y - place.size.y) : middle.y, middle.z};
        }
    }
    return places;
}
inline std::vector<fuhgame::project::ModelSocket> sockets(const std::vector<SocketPlace>& places, int count, std::vector<sc::JointPose> (*at)(float), float last) {
    std::vector<std::vector<sc::JointPose>> frames;
    for (int k = 0; k < count; ++k) frames.push_back(at(float(k) / last));
    return fuhgame::project::modelSockets(places, zombie::bones(), frames);
}

/// Ein Stück am ruhenden Grundkörper. `circlet` trägt Wilma, solange sie keinen Helm hat.
inline sc::Model part(const std::string& name) {
    Weaver w, detail;
    static const std::map<std::string, void (*)(Weaver&)> all{
        {"axe", axe}, {"hammer", hammer}, {"staff", staff}, {"round-shield", roundShield}, {"tower-shield", towerShield}, {"cap", cap}, {"helm", helm}, {"wings", wingHelm}, {"mail", mail}, {"plate", plate},
        {"fur", pelt}, {"gloves", gloves}, {"gauntlets", gauntlets}, {"thief", claws}, {"boots", boots}, {"greaves", greaves}, {"rune", rune}, {"amber", amberStone}, {"fang", fang}, {"eye", eye}, {"pouch", satchel},
        {"flask", flasks}, {"circlet", wilma::circlet}, {"dagger", [](Weaver& to) { knife(to, fistX, fistY, .085f, .430f, .0240f, ForeR, violet); }}, {"parry", [](Weaver& to) { knife(to, .352f, .778f, .085f, .450f, .0190f, ForeL, gold); }}};
    if (name == "sword") wilma::sword(w, detail);
    else if (const auto found = all.find(name); found != all.end()) found->second(w);
    if (name == "cap" || name == "helm" || name == "wings" || name == "circlet") settleHead(w);
    auto out = lighten(w.model, .0009f, true);
    if (detail.model.mesh.vertices.empty()) return out;
    sc::append(out.mesh, detail.model.mesh);
    out.joints.insert(out.joints.end(), detail.model.joints.begin(), detail.model.joints.end());
    out.weights.insert(out.weights.end(), detail.model.weights.begin(), detail.model.weights.end());
    return out;
}

/// Das Stück als Modelle, eines je Körperteil: gear-<name>.<Haltepunkt>.
inline std::vector<fuhgame::project::ModelMesh> partsOf(const std::string& name) {
    const auto whole = part(name);
    const bool held = [&] { const int kind = kindAt(name.c_str()); return name == "parry" || (kind >= 0 && gearKinds[std::size_t(kind)].slot == WeaponGear); }();
    std::vector<fuhgame::project::ModelMesh> parts;
    for (const auto& place : reference()) {
        if ((place.joint == ForeL || place.joint == ForeR) && (place.name.rfind("hand", 0) == 0) != held) continue;
        fuhgl::render::MeshData mesh;
        std::map<unsigned, unsigned> moved;
        for (std::size_t i = 0; i + 2 < whole.mesh.indices.size(); i += 3) {
            if (whole.joints[whole.mesh.indices[i] * 4] != place.joint) continue;
            for (std::size_t k = 0; k < 3; ++k) {
                const unsigned v = whole.mesh.indices[i + k];
                const auto [known, fresh] = moved.emplace(v, unsigned(mesh.vertexCount()));
                if (fresh) mesh.vertices.insert(mesh.vertices.end(), whole.mesh.vertices.begin() + std::ptrdiff_t(v * 11), whole.mesh.vertices.begin() + std::ptrdiff_t(v * 11 + 11));
                mesh.indices.push_back(known->second);
            }
        }
        if (!mesh.indices.empty()) parts.push_back(fuhgame::project::socketPiece("gear-" + name + "." + place.name, std::move(mesh), place));
    }
    return parts;
}

} // namespace towerdefense::worn
