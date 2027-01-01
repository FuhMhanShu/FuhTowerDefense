// Bilder und Modelle zur Geschichte (story.hpp): Porträts und Glockenteile für die Anzeige, die geweihte Glocke im Gestühl,
// der Baumstumpf mit dem Moosmann und die Schallwelle.
#pragma once

#include "hudart.hpp"

#include <fuhgame/runtime/spawn.hpp>
#include <fuhglgraphics/procedural/mesh_builder.hpp>
#include <fuhgl/render/solid.hpp>

#include <cmath>
#include <string>
#include <vector>

namespace towerdefense::storyart {

using fuhgame::hud::HudPainter;
using fuhgl::math::Vec3;
using P = fuhgl::math::Vec2;
using namespace hudart;

struct Face {
    Vec3 fair{.96f, .78f, .62f}, hair{.42f, .26f, .14f}, cloth{.40f, .46f, .60f}, iris{.30f, .36f, .30f};
    float wide = 1.f, tilt = 0.f;       ///< Kopfbreite, Brauen: > 0 besorgt, < 0 streng
    int smile = 1;                      ///< -1 ernst, 0 neutral, 1 lächelt
    bool longHair = false, beard = false, old = false;
};
inline void shoulders(HudPainter& p, Vec3 cloth) { p.polygon({{.06f, .99f}, {.18f, .82f}, {.38f, .76f}, {.62f, .76f}, {.82f, .82f}, {.94f, .99f}}, cloth, .02f); }
inline void back(HudPainter& p, const Face& f) {
    if (f.longHair) p.capsule({.26f, .42f}, {.22f, .80f}, .10f, .07f, f.hair * .82f).capsule({.74f, .42f}, {.78f, .80f}, .10f, .07f, f.hair * .82f);
    p.ellipse({.5f, .44f}, {.29f * f.wide, .31f}, f.hair * .82f);
    p.polygon({{.43f, .90f}, {.44f, .70f}, {.56f, .70f}, {.57f, .90f}}, f.fair * .84f, .02f);
}
inline void head(HudPainter& p, const Face& f) {
    p.ellipse({.5f, .51f}, {.225f * f.wide, .265f}, f.fair);
    if (f.beard) {
        p.polygon({{.29f, .56f}, {.33f, .80f}, {.5f, .93f}, {.67f, .80f}, {.71f, .56f}, {.62f, .63f}, {.5f, .60f}, {.38f, .63f}}, f.hair, .02f);
        p.dot({.5f, .685f}, {.075f, .028f}, f.fair * .62f);
    }
    for (const float s : {-1.f, 1.f}) {
        const float x = .5f + s * .095f * f.wide;
        p.dot({x, .505f}, {.046f, .040f}, cream).dot({x, .508f}, {.026f, .033f}, f.iris).dot({x, .510f}, {.012f, .017f}, dark).dot({x + .010f, .495f}, {.009f, .010f}, {1.f, 1.f, 1.f});
        p.stroke({x - s * .045f, .485f}, {x + s * .050f, .478f}, .018f, dark);
        p.stroke({x - s * .045f, .425f - .05f * f.tilt}, {x + s * .060f, .425f + .03f * f.tilt}, .026f, f.hair * .7f);
        p.dot({.5f + s * .13f, .60f}, {.036f, .024f}, f.fair * Vec3{1.02f, .84f, .78f});
        if (f.old) p.stroke({x + s * .03f, .565f}, {x + s * .07f, .60f}, .010f, f.fair * .72f).stroke({.5f + s * .05f, .37f}, {.5f + s * .13f, .365f}, .010f, f.fair * .74f);
    }
    p.stroke({.505f, .56f}, {.485f, .60f}, .014f, f.fair * .74f);
    const float lift = f.smile > 0 ? .022f : f.smile < 0 ? -.018f : 0.f;
    if (!f.beard) p.stroke({.44f, .68f - lift * .4f}, {.5f, .68f + lift * .6f}, .020f, {.66f, .24f, .22f}).stroke({.5f, .68f + lift * .6f}, {.56f, .68f - lift * .4f}, .020f, {.66f, .24f, .22f});
}
inline void fringe(HudPainter& p, const Face& f) {
    p.polygon({{.27f, .50f}, {.27f, .30f}, {.40f, .18f}, {.62f, .18f}, {.74f, .30f}, {.74f, .50f}, {.68f, .36f}, {.52f, .33f}, {.35f, .37f}}, f.hair, .012f);
}
inline void bellShape(HudPainter& p, float x, float y, float s, Vec3 colour) {
    p.ellipse({x, y + .78f * s}, {.13f * s, .13f * s}, iron);
    p.polygon({{x - .20f * s, y - .62f * s}, {x + .20f * s, y - .62f * s}, {x + .36f * s, y - .25f * s}, {x + .44f * s, y + .32f * s}, {x + .70f * s, y + .66f * s}, {x - .70f * s, y + .66f * s}, {x - .44f * s, y + .32f * s},
               {x - .36f * s, y - .25f * s}}, colour, .02f);
    p.stroke({x - .38f * s, y + .10f * s}, {x + .38f * s, y + .10f * s}, .05f * s, colour * .72f).stroke({x - .52f * s, y + .46f * s}, {x + .52f * s, y + .46f * s}, .05f * s, colour * .72f);
    p.stroke({x - .18f * s, y - .40f * s}, {x - .26f * s, y + .02f * s}, .08f * s, {1.f, .95f, .70f});
}
inline void leaf(HudPainter& p, float x, float y, float dx, float dy, Vec3 colour) { p.capsule({x, y}, {x + dx, y + dy}, .034f, .010f, colour); }

inline void pictures(std::vector<fuhgame::hud::HudPicture>& all) {
    const auto add = [&](const char* name, const auto& paint) { HudPainter p(128, .024f); paint(p); all.push_back(p.picture(name)); };
    const Vec3 moss{.40f, .58f, .22f}, lichen{.70f, .76f, .42f}, grey{.62f, .62f, .60f}, bronze{.86f, .60f, .22f};
    add("face-jana", [&](auto& p) { // Freundin von heute: dunkler Bob, Kapuzenpulli
        const Face f{{.93f, .72f, .56f}, {.20f, .14f, .14f}, {.24f, .62f, .60f}, {.36f, .24f, .14f}};
        shoulders(p, f.cloth);
        back(p, f);
        p.capsule({.30f, .84f}, {.70f, .84f}, .06f, .06f, f.cloth * .8f);
        p.capsule({.25f, .40f}, {.26f, .62f}, .075f, .06f, f.hair).capsule({.75f, .40f}, {.74f, .62f}, .075f, .06f, f.hair);
        head(p, f);
        fringe(p, f);
        p.stroke({.46f, .88f}, {.45f, .97f}, .018f, cream).stroke({.54f, .88f}, {.55f, .97f}, .018f, cream);
    });
    add("face-marga", [&](auto& p) { // Glockengießerin: Kopftuch, Lederschürze, Ruß
        const Face f{{.94f, .74f, .58f}, {.62f, .34f, .18f}, plank * .8f, {.26f, .40f, .52f}, 1.06f, -.25f};
        shoulders(p, {.62f, .26f, .22f});
        p.polygon({{.30f, .99f}, {.34f, .82f}, {.66f, .82f}, {.70f, .99f}}, bark, .01f);
        back(p, f);
        head(p, f);
        fringe(p, f);
        p.polygon({{.23f, .42f}, {.26f, .22f}, {.5f, .10f}, {.74f, .22f}, {.77f, .42f}, {.62f, .29f}, {.38f, .29f}}, {.92f, .82f, .58f}, .015f);
        p.dot({.36f, .60f}, {.05f, .022f}, dark * 2.4f).dot({.62f, .40f}, {.030f, .016f}, dark * 2.4f);
    });
    add("face-heinrich", [&](auto& p) { // Vogt: Bart, Krone, schwarzer Mantel mit Gold
        const Face f{{.95f, .77f, .62f}, {.46f, .28f, .14f}, {.16f, .15f, .19f}, {.24f, .34f, .52f}, 1.04f, .35f, -1, true, true};
        shoulders(p, f.cloth);
        p.capsule({.24f, .86f}, {.76f, .86f}, .045f, .045f, gold);
        back(p, f);
        head(p, f);
        fringe(p, f);
        p.polygon({{.27f, .32f}, {.24f, .10f}, {.38f, .20f}, {.5f, .05f}, {.62f, .20f}, {.76f, .10f}, {.73f, .32f}}, gold, .012f).dot({.5f, .24f}, {.028f, .036f}, red);
    });
    add("face-dead", [&](auto& p) { // derselbe Mann, untot, der Helm liegt daneben
        const Face f{{.62f, .74f, .60f}, {.50f, .48f, .44f}, {.16f, .15f, .19f}, {.98f, .74f, .20f}, 1.02f, .7f, -1, true, true, true};
        shoulders(p, f.cloth);
        p.capsule({.24f, .86f}, {.76f, .86f}, .040f, .040f, gold * .6f);
        back(p, f);
        head(p, f);
        fringe(p, f);
        p.stroke({.60f, .40f}, {.66f, .58f}, .014f, {.34f, .46f, .34f}).stroke({.60f, .48f}, {.67f, .46f}, .010f, {.34f, .46f, .34f});
        p.polygon({{.29f, .29f}, {.26f, .10f}, {.38f, .19f}, {.44f, .11f}, {.5f, .20f}, {.57f, .16f}, {.60f, .23f}, {.72f, .29f}}, gold * .7f, .012f);
    });
    add("face-king", [&](auto& p) { // geschlossener Helm mit Krone
        shoulders(p, {.16f, .15f, .19f});
        p.polygon({{.26f, .80f}, {.24f, .40f}, {.34f, .24f}, {.66f, .24f}, {.76f, .40f}, {.74f, .80f}, {.5f, .90f}}, iron * .72f, .03f);
        p.polygon({{.29f, .52f}, {.47f, .55f}, {.47f, .60f}, {.29f, .57f}}, dark, .005f).polygon({{.71f, .52f}, {.53f, .55f}, {.53f, .60f}, {.71f, .57f}}, dark, .005f);
        p.dot({.39f, .555f}, {.030f, .015f}, fire).dot({.61f, .555f}, {.030f, .015f}, fire).stroke({.5f, .30f}, {.5f, .86f}, .030f, iron * .5f);
        for (int i = 0; i < 6; ++i) p.dot({i % 2 ? .60f : .40f, .67f + .05f * float(i / 2)}, {.012f, .012f}, dark);
        p.polygon({{.22f, .34f}, {.18f, .08f}, {.35f, .19f}, {.5f, .03f}, {.65f, .19f}, {.82f, .08f}, {.78f, .34f}}, gold, .012f).dot({.5f, .24f}, {.030f, .040f}, {.44f, .95f, .30f});
    });
    add("face-anselm", [&](auto& p) { // Mönch mit Tonsur, Kutte und Feder
        const Face f{{.97f, .80f, .66f}, {.55f, .42f, .28f}, {.42f, .28f, .17f}, {.32f, .42f, .30f}, 1.12f, .25f};
        shoulders(p, f.cloth);
        p.capsule({.28f, .82f}, {.72f, .82f}, .08f, .08f, f.cloth * 1.15f);
        p.ellipse({.5f, .44f}, {.29f, .27f}, f.hair);
        p.ellipse({.5f, .30f}, {.20f, .14f}, f.fair);
        head(p, f);
        p.capsule({.27f, .42f}, {.29f, .54f}, .040f, .030f, f.hair).capsule({.73f, .42f}, {.71f, .54f}, .040f, .030f, f.hair);
        p.capsule({.86f, .92f}, {.94f, .44f}, .018f, .040f, cream).stroke({.86f, .92f}, {.93f, .50f}, .010f, grey);
    });
    add("face-veit", [&](auto& p) { // Spielmann: Hut mit Feder, Schal
        const Face f{{.95f, .76f, .60f}, {.78f, .56f, .22f}, {.30f, .52f, .28f}, {.24f, .46f, .60f}, .96f, .15f, 1, true};
        shoulders(p, f.cloth);
        back(p, f);
        head(p, f);
        fringe(p, f);
        p.capsule({.34f, .80f}, {.66f, .80f}, .05f, .05f, red);
        p.ellipse({.5f, .28f}, {.40f, .075f}, {.32f, .22f, .42f}).polygon({{.30f, .28f}, {.34f, .10f}, {.62f, .07f}, {.70f, .28f}}, {.40f, .28f, .52f}, .02f);
        p.capsule({.66f, .24f}, {.92f, .06f}, .022f, .045f, cream);
    });
    add("face-leute", [&](auto& p) { // zwei Dorfbewohner
        for (const auto& [x, cloth, hair] : {std::tuple{.33f, Vec3{.50f, .40f, .24f}, Vec3{.34f, .22f, .14f}}, {.68f, Vec3{.36f, .46f, .56f}, Vec3{.72f, .50f, .28f}}}) {
            p.polygon({{x - .26f, .99f}, {x - .18f, .76f}, {x + .18f, .76f}, {x + .26f, .99f}}, cloth, .02f).ellipse({x, .48f}, {.19f, .21f}, hair).ellipse({x, .53f}, {.15f, .18f}, skin);
            for (const float s : {-1.f, 1.f}) p.dot({x + s * .06f, .52f}, {.022f, .026f}, dark).stroke({x + s * .03f, .46f}, {x + s * .09f, .465f}, .016f, hair * .7f);
            p.stroke({x - .04f, .63f}, {x + .04f, .63f}, .016f, {.66f, .24f, .22f});
        }
        p.ellipse({.33f, .32f}, {.24f, .06f}, straw).ellipse({.33f, .25f}, {.13f, .09f}, straw);
        p.polygon({{.49f, .50f}, {.52f, .30f}, {.68f, .22f}, {.84f, .30f}, {.87f, .50f}, {.78f, .38f}, {.58f, .38f}}, red * .9f, .012f);
    });
    add("face-ahnen", [&](auto& p) { // Lichtgestalten hintereinander
        for (const auto& [x, y, s, c] : {std::tuple{.24f, .40f, .8f, Vec3{.42f, .56f, .80f}}, {.76f, .40f, .8f, Vec3{.42f, .56f, .80f}}, {.5f, .48f, 1.1f, Vec3{.72f, .86f, 1.f}}}) {
            p.polygon({{x - .24f * s, .98f}, {x - .16f * s, y + .20f * s}, {x + .16f * s, y + .20f * s}, {x + .24f * s, .98f}}, c * .8f, .03f).ellipse({x, y}, {.15f * s, .19f * s}, c);
            for (const float e : {-1.f, 1.f}) p.dot({x + e * .055f * s, y}, {.020f * s, .012f * s}, {1.f, 1.f, .90f});
        }
        star(p, .5f, .14f, .10f, gold, 8, .4f);
    });
    add("face-moss", [&](auto& p) { // der Moosmann: alt, klein, ganz bewachsen
        p.polygon({{.10f, .99f}, {.22f, .70f}, {.78f, .70f}, {.90f, .99f}}, moss * .7f, .03f);
        p.ellipse({.5f, .46f}, {.36f, .36f}, moss);
        for (int i = 0; i < 13; ++i) { const float a = 3.5f + 2.5f * float(i) / 12.f; leaf(p, .5f + .32f * std::cos(a), .46f + .32f * std::sin(a), .13f * std::cos(a), .13f * std::sin(a), i % 3 ? moss : lichen); }
        p.ellipse({.5f, .53f}, {.23f, .22f}, {.66f, .50f, .33f});
        for (int i = 0; i < 9; ++i) { const float x = .27f + .0575f * float(i); leaf(p, x, .64f, .02f * (float(i) - 4.f), .24f - .02f * std::fabs(float(i) - 4.f), i % 2 ? lichen : moss * 1.1f); }
        for (const float s : {-1.f, 1.f}) {
            p.dot({.5f + s * .095f, .49f}, {.048f, .046f}, cream).dot({.5f + s * .095f, .495f}, {.026f, .032f}, {.80f, .48f, .10f}).dot({.5f + s * .095f, .497f}, {.012f, .017f}, dark);
            p.stroke({.5f + s * .04f, .425f}, {.5f + s * .17f, .405f}, .036f, lichen);
        }
        p.ellipse({.5f, .575f}, {.052f, .046f}, {.76f, .54f, .36f});
        p.ellipse({.68f, .16f}, {.075f, .045f}, red).capsule({.68f, .18f}, {.68f, .25f}, .020f, .024f, cream).dot({.655f, .15f}, {.012f, .010f}, cream).dot({.70f, .16f}, {.012f, .010f}, cream);
    });
    add("face-holz", [&](auto& p) { // Holzweibchen: klein, grau, Kopftuch aus Laub, Korb mit Zweigen
        const Face f{{.80f, .62f, .46f}, {.68f, .66f, .60f}, {.34f, .30f, .20f}, {.36f, .52f, .20f}, 1.06f, .3f, 1, false, false, true};
        shoulders(p, f.cloth);
        for (int i = 0; i < 4; ++i) p.stroke({.76f + .04f * float(i), .92f}, {.80f + .05f * float(i), .52f + .06f * float(i % 2)}, .018f, bark).ellipse({.80f + .05f * float(i), .50f + .06f * float(i % 2)}, {.030f, .045f}, i == 1 ? gold : moss);
        back(p, f);
        head(p, f);
        p.polygon({{.24f, .62f}, {.22f, .32f}, {.36f, .15f}, {.64f, .15f}, {.78f, .32f}, {.76f, .62f}, {.70f, .38f}, {.5f, .30f}, {.30f, .38f}}, moss * .85f, .02f);
        for (int i = 0; i < 8; ++i) { const float a = 3.6f + .33f * float(i); leaf(p, .5f + .27f * std::cos(a), .42f + .25f * std::sin(a), .10f * std::cos(a), .10f * std::sin(a), i % 2 ? moss : lichen); }
    });
    add("speaker.kraeuterfrau", [&](auto& p) { // Kräuterfrau: helles Kopftuch, Zopf, Bündel Kräuter vor der Brust
        const Face f{{.92f, .72f, .55f}, {.56f, .36f, .20f}, {.36f, .46f, .30f}, {.30f, .48f, .30f}, 1.f, .35f, 0, true, false, true};
        shoulders(p, f.cloth);
        back(p, f);
        head(p, f);
        fringe(p, f);
        p.polygon({{.22f, .50f}, {.22f, .30f}, {.36f, .13f}, {.64f, .13f}, {.78f, .30f}, {.78f, .50f}, {.68f, .31f}, {.5f, .25f}, {.32f, .31f}}, cream, .015f);
        for (int i = 0; i < 5; ++i) { const float x = .40f + .05f * float(i); p.stroke({.5f, .98f}, {x, .80f}, .012f, moss).ellipse({x, .785f}, {.022f, .028f}, i % 2 ? Vec3{.62f, .46f, .78f} : gold); }
    });
    add("face-hunter", [&](auto& p) { // Wilder Jäger: Schädel unter der Kapuze, Geweih, kaltes Licht
        const Vec3 coat{.13f, .22f, .16f}, pale{.86f, .84f, .72f}, cold{.45f, .95f, 1.f};
        for (const float s : {-1.f, 1.f}) p.capsule({.5f + s * .12f, .24f}, {.5f + s * .34f, .12f}, .030f, .026f, straw).capsule({.5f + s * .34f, .12f}, {.5f + s * .38f, .02f}, .024f, .012f, straw).capsule({.5f + s * .25f, .17f}, {.5f + s * .22f, .03f}, .022f, .012f, straw);
        shoulders(p, coat);
        p.polygon({{.18f, .90f}, {.20f, .40f}, {.36f, .18f}, {.64f, .18f}, {.80f, .40f}, {.82f, .90f}, {.5f, .97f}}, coat * .9f, .03f);
        p.ellipse({.5f, .50f}, {.21f, .24f}, dark).ellipse({.5f, .49f}, {.17f, .19f}, pale).polygon({{.40f, .60f}, {.60f, .60f}, {.57f, .78f}, {.43f, .78f}}, pale, .02f);
        for (const float s : {-1.f, 1.f}) p.dot({.5f + s * .075f, .49f}, {.055f, .050f}, dark).dot({.5f + s * .075f, .49f}, {.026f, .026f}, cold);
        p.polygon({{.48f, .58f}, {.52f, .58f}, {.53f, .63f}, {.47f, .63f}}, dark, .004f);
        for (int i = 0; i < 4; ++i) p.stroke({.445f + .037f * float(i), .69f}, {.445f + .037f * float(i), .76f}, .010f, dark);
    });
    add("face-nixe", [&](auto& p) { // drei Nixen im Topas
        const Vec3 topaz{1.f, .74f, .26f}, water{.30f, .66f, .74f};
        p.polygon({{.10f, .92f}, {.04f, .46f}, {.26f, .10f}, {.5f, .03f}, {.74f, .10f}, {.96f, .46f}, {.90f, .92f}, {.5f, .99f}}, topaz * .8f, .02f);
        p.polygon({{.18f, .86f}, {.13f, .46f}, {.31f, .17f}, {.5f, .11f}, {.69f, .17f}, {.87f, .46f}, {.82f, .86f}, {.5f, .92f}}, {1.f, .88f, .56f}, .02f);
        for (const auto& [x, y, s, hair] : {std::tuple{.28f, .52f, .72f, Vec3{.20f, .50f, .52f}}, {.72f, .52f, .72f, Vec3{.30f, .44f, .66f}}, {.5f, .50f, 1.f, Vec3{.18f, .58f, .48f}}}) {
            p.capsule({x - .13f * s, y}, {x - .18f * s, y + .34f * s}, .07f * s, .04f * s, hair).capsule({x + .13f * s, y}, {x + .18f * s, y + .34f * s}, .07f * s, .04f * s, hair);
            p.polygon({{x - .15f * s, y + .42f * s}, {x - .08f * s, y + .20f * s}, {x + .08f * s, y + .20f * s}, {x + .15f * s, y + .42f * s}}, water, .02f).ellipse({x, y - .03f * s}, {.17f * s, .19f * s}, hair).ellipse({x, y + .02f * s}, {.125f * s, .155f * s}, {.86f, .92f, .86f});
            for (const float e : {-1.f, 1.f}) p.dot({x + e * .050f * s, y}, {.024f * s, .028f * s}, {.12f, .34f, .40f}).dot({x + e * .050f * s + .006f, y - .008f}, {.008f * s, .008f * s}, cream).dot({x + e * .055f * s, y + .055f * s}, {.012f * s, .020f * s}, topaz);
            p.stroke({x - .03f * s, y + .095f * s}, {x + .03f * s, y + .095f * s}, .014f * s, {.70f, .34f, .36f});
        }
    });
    add("face-singer", [&](auto& p) { // der Sänger vom Hohen Stein: ein Geist mit Harfe
        const Face f{{.66f, .80f, .88f}, {.36f, .50f, .64f}, {.26f, .38f, .54f}, {.94f, .98f, 1.f}, .96f, .5f, 0, true};
        shoulders(p, f.cloth);
        back(p, f);
        head(p, f);
        fringe(p, f);
        p.stroke({.72f, .96f}, {.70f, .54f}, .040f, gold * .8f).stroke({.70f, .54f}, {.96f, .62f}, .040f, gold * .8f).stroke({.96f, .62f}, {.74f, .97f}, .034f, gold * .8f);
        for (int i = 0; i < 4; ++i) p.stroke({.755f + .045f * float(i), .58f + .012f * float(i)}, {.755f + .040f * float(i), .92f - .075f * float(i)}, .008f, cream);
    });
    add("bell", [&](auto& p) { bellShape(p, .5f, .46f, .56f, bronze); });
    add("horn", [&](auto& p) {
        p.capsule({.18f, .30f}, {.34f, .62f}, .05f, .08f, cream).capsule({.34f, .62f}, {.66f, .66f}, .08f, .13f, cream).capsule({.66f, .66f}, {.80f, .34f}, .13f, .17f, cream);
        p.ellipse({.82f, .28f}, {.17f, .10f}, dark).stroke({.26f, .50f}, {.36f, .46f}, .04f, gold).stroke({.56f, .54f}, {.56f, .78f}, .05f, gold);
    });
    add("chronicle", [&](auto& p) { // aufgeschlagenes Buch mit Feder
        p.polygon({{.06f, .82f}, {.06f, .28f}, {.5f, .36f}, {.94f, .28f}, {.94f, .82f}, {.5f, .90f}}, {.50f, .22f, .16f}, .02f);
        p.polygon({{.11f, .74f}, {.11f, .22f}, {.49f, .32f}, {.49f, .82f}}, cream).polygon({{.89f, .74f}, {.89f, .22f}, {.51f, .32f}, {.51f, .82f}}, cream);
        for (int i = 0; i < 4; ++i) p.stroke({.17f, .36f + .09f * float(i)}, {.42f, .425f + .09f * float(i)}, .016f, bark);
        p.dot({.70f, .50f}, {.10f, .09f}, {.80f, .52f, .24f}).stroke({.60f, .66f}, {.80f, .61f}, .016f, bark);
        p.capsule({.60f, .56f}, {.86f, .08f}, .014f, .05f, steel);
    });
    add("talk", [&](auto& p) {
        p.polygon({{.08f, .20f}, {.92f, .20f}, {.92f, .66f}, {.46f, .66f}, {.26f, .88f}, {.28f, .66f}, {.08f, .66f}}, cream, .04f);
        for (const float x : {.30f, .50f, .70f}) p.dot({x, .43f}, {.055f, .055f}, night);
    });
    add("part-kloeppel", [&](auto& p) { p.capsule({.40f, .10f}, {.54f, .66f}, .05f, .07f, iron).ellipse({.57f, .76f}, {.17f, .16f}, iron * .9f).ellipse({.39f, .12f}, {.08f, .08f}, iron * .8f); });
    add("part-erz", [&](auto& p) { rock(p, .44f, .56f, .36f); p.dot({.36f, .50f}, {.07f, .05f}, bronze).dot({.56f, .62f}, {.08f, .05f}, bronze).dot({.50f, .40f}, {.05f, .035f}, {.96f, .78f, .42f}); rock(p, .78f, .78f, .15f); });
    add("part-krone", [&](auto& p) { p.polygon({{.14f, .80f}, {.08f, .28f}, {.32f, .50f}, {.5f, .16f}, {.68f, .50f}, {.92f, .28f}, {.86f, .80f}}, gold, .015f).stroke({.17f, .70f}, {.83f, .70f}, .05f, gold * .7f).dot({.5f, .60f}, {.05f, .06f}, red).dot({.28f, .62f}, {.035f, .04f}, blue).dot({.72f, .62f}, {.035f, .04f}, blue); });
    add("part-form", [&](auto& p) { p.polygon({{.10f, .90f}, {.10f, .14f}, {.90f, .14f}, {.90f, .90f}}, {.70f, .42f, .28f}, .03f); bellShape(p, .5f, .50f, .46f, {.32f, .18f, .13f}); });
    add("part-ton", [&](auto& p) { p.stroke({.38f, .70f}, {.38f, .20f}, .05f, dark).stroke({.74f, .60f}, {.74f, .12f}, .05f, dark).stroke({.38f, .22f}, {.74f, .13f}, .10f, dark).ellipse({.30f, .72f}, {.12f, .09f}, violet).ellipse({.66f, .62f}, {.12f, .09f}, violet); });
}

using Builder = fuhglgraphics::procedural::MeshBuilder;
/// Glocke im Gestühl, 4,2 m hoch. Fünf Bilder: Sie schwingt, wenn geläutet wird.
inline std::vector<fuhgl::render::MeshData> bellModel() {
    std::vector<fuhgl::render::MeshData> frames;
    const Vec3 wood{.44f, .28f, .16f}, bronze{.78f, .52f, .20f}, bright{.96f, .74f, .34f}, iron{.26f, .26f, .29f};
    for (int k = 0; k < 8; ++k) {
        const float swing = .42f * std::sin(6.2831853f * float(k) / 8.f), c = std::cos(swing), s = std::sin(swing);
        Builder b;
        for (const float x : {-1.35f, 1.35f}) {
            b.cylinder({x, 0, -.95f}, {x * .82f, 3.55f, 0}, .13f, .11f, 6, wood, true);
            b.cylinder({x, 0, .95f}, {x * .82f, 3.55f, 0}, .13f, .11f, 6, wood, true);
            b.cylinder({x * .95f, 1.0f, -.68f}, {x * .95f, 1.0f, .68f}, .08f, .08f, 5, wood * .85f, true);
        }
        b.cylinder({-1.55f, 3.6f, 0}, {1.55f, 3.6f, 0}, .15f, .15f, 6, wood, true);
        b.cylinder({-1.6f, .12f, -.95f}, {1.6f, .12f, -.95f}, .10f, .10f, 5, wood * .85f, true);
        b.cylinder({-1.6f, .12f, .95f}, {1.6f, .12f, .95f}, .10f, .10f, 5, wood * .85f, true);
        const auto at = [&](float down) { return Vec3{0, 3.45f - down * c, down * s}; };
        const float rings[][2]{{.10f, .16f}, {.30f, .34f}, {.75f, .44f}, {1.25f, .56f}, {1.55f, .80f}, {1.66f, .86f}};
        for (int i = 0; i + 1 < 6; ++i) b.cylinder(at(rings[i][0]), at(rings[i + 1][0]), rings[i][1], rings[i + 1][1], 16, i == 4 || i == 2 ? bright : bronze, false);
        b.cylinder(at(1.64f), at(1.66f), .80f, .86f, 16, bronze * .5f, true);
        const Vec3 tongue{0, 3.45f - 1.86f * std::cos(swing * 1.7f), 1.86f * std::sin(swing * 1.7f)};
        b.cylinder(at(.6f), tongue, .05f, .07f, 6, iron, true);
        b.cylinder(tongue + Vec3{0, .12f, 0}, tongue - Vec3{0, .12f, 0}, .14f, .11f, 8, iron, true);
        frames.push_back(std::move(b.data));
    }
    return frames;
}
/// Bild 0: ein Baumstumpf. Bild 1: mit drei Kreuzen, Ranken ringsum, und der Moosmann sitzt darauf.
inline std::vector<fuhgl::render::MeshData> stumpModel() {
    std::vector<fuhgl::render::MeshData> frames;
    const Vec3 bark{.36f, .23f, .14f}, cut{.80f, .62f, .38f}, ring{.60f, .42f, .24f}, moss{.32f, .48f, .16f}, lichen{.62f, .68f, .34f}, face{.60f, .44f, .28f}, glow{.70f, 1.f, .42f}, eye{.95f, .72f, .20f}, cap{.78f, .16f, .10f};
    for (int k = 0; k < 2; ++k) {
        Builder b;
        b.cylinder({0, -.3f, 0}, {0, .72f, 0}, .66f, .54f, 14, bark, false);
        b.cylinder({0, .72f, 0}, {0, .74f, 0}, .54f, .52f, 14, cut, true);
        b.cylinder({0, .741f, 0}, {0, .746f, 0}, .34f, .34f, 12, ring, true);
        b.cylinder({0, .747f, 0}, {0, .752f, 0}, .28f, .28f, 12, cut, true);
        for (int i = 0; i < 6; ++i) { const float a = 1.05f * float(i) + .3f; b.cylinder({.5f * std::cos(a), .22f, .5f * std::sin(a)}, {1.15f * std::cos(a), -.1f, 1.15f * std::sin(a)}, .17f, .06f, 6, bark * .9f, true); }
        for (int i = 0; i < 5; ++i) { const float a = 2.1f + .5f * float(i); b.cylinder({.56f * std::cos(a), .40f + .05f * float(i % 2), .56f * std::sin(a)}, {.62f * std::cos(a), .62f, .62f * std::sin(a)}, .13f, .05f, 6, moss, true); }
        if (k == 1) {
            for (int i = 0; i < 3; ++i) { // drei Kreuze, der Kamera zugewandt
                const float a = 1.5708f + .55f * float(i - 1), r = .63f;
                const Vec3 out{std::cos(a), 0, std::sin(a)}, side{-out.z, 0, out.x}, m = out * r + Vec3{0, .40f, 0};
                b.cylinder(m - Vec3{0, .17f, 0}, m + Vec3{0, .17f, 0}, .032f, .032f, 4, glow, true);
                b.cylinder(m - side * .10f + Vec3{0, .05f, 0}, m + side * .10f + Vec3{0, .05f, 0}, .032f, .032f, 4, glow, true);
            }
            for (int i = 0; i < 9; ++i) { // Ranken kriechen nach außen
                Vec3 p{.75f * std::cos(.7f * float(i)), .06f, .75f * std::sin(.7f * float(i))};
                float a = .7f * float(i);
                for (int n = 0; n < 6; ++n) {
                    a += .45f * std::sin(float(i * 3 + n * 2));
                    const Vec3 q = p + Vec3{.42f * std::cos(a), 0, .42f * std::sin(a)} + Vec3{0, (n % 2 ? -.05f : .06f), 0};
                    b.cylinder(p, q, .065f - .008f * float(n), .057f - .008f * float(n), 5, moss * 1.15f, true);
                    b.cylinder(q, q + Vec3{.10f * std::sin(a), .14f, .10f * std::cos(a)}, .05f, .01f, 4, lichen, true);
                    p = q;
                }
            }
            // der Moosmann, einen Meter groß, sitzt oben und lässt die Beine baumeln
            b.cylinder({0, .74f, -.05f}, {0, 1.22f, -.04f}, .27f, .20f, 9, moss, true);
            for (const float s : {-1.f, 1.f}) {
                b.cylinder({s * .13f, .84f, .10f}, {s * .16f, .82f, .52f}, .10f, .08f, 7, moss * .85f, true);
                b.cylinder({s * .16f, .82f, .50f}, {s * .17f, .46f, .62f}, .08f, .07f, 7, moss * .85f, true);
                b.cylinder({s * .17f, .45f, .58f}, {s * .18f, .43f, .78f}, .08f, .05f, 6, bark, true);
                b.cylinder({s * .19f, 1.14f, 0}, {s * .32f, .88f, .20f}, .075f, .06f, 6, moss, true);
                b.cylinder({s * .08f, 1.47f, .175f}, {s * .08f, 1.47f, .215f}, .036f, .030f, 7, eye, true);
            }
            b.cylinder({0, 1.20f, 0}, {0, 1.38f, .02f}, .17f, .235f, 10, face, true);
            b.cylinder({0, 1.38f, .02f}, {0, 1.56f, .01f}, .235f, .20f, 10, face, true);
            b.cylinder({0, 1.55f, 0}, {0, 1.72f, -.02f}, .245f, .10f, 10, moss * 1.1f, true);
            b.cylinder({0, 1.41f, .20f}, {0, 1.39f, .31f}, .055f, .035f, 6, face * 1.15f, true);
            for (int i = 0; i < 7; ++i) { const float a = .55f + .34f * float(i); b.cylinder({.17f * std::cos(a), 1.30f, .19f * std::sin(a)}, {.16f * std::cos(a), 1.02f - .05f * float(i % 2), .27f * std::sin(a)}, .06f, .015f, 5, i % 2 ? lichen : moss * 1.25f, true); }
            for (int i = 0; i < 8; ++i) { const float a = .785f * float(i); b.cylinder({.20f * std::cos(a), 1.58f, .20f * std::sin(a)}, {.34f * std::cos(a), 1.68f, .34f * std::sin(a)}, .05f, .012f, 4, i % 2 ? lichen : moss * 1.2f, true); }
            b.cylinder({.10f, 1.66f, -.04f}, {.12f, 1.80f, -.05f}, .025f, .025f, 6, cut, true);
            b.cylinder({.12f, 1.78f, -.05f}, {.12f, 1.86f, -.05f}, .11f, .02f, 9, cap, true);
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}
/// Goldene Schallwelle, läuft flach über den Boden bis 60 m hinaus.
inline std::vector<fuhgl::render::MeshData> bellWave() {
    std::vector<fuhgl::render::MeshData> frames;
    constexpr int count = 20, parts = 72;
    for (int k = 0; k < count; ++k) {
        const float t = float(k + 1) / float(count), fade = 1.f - t;
        Builder b;
        for (int n = 0; n < 3; ++n) {
            const float r = std::max(.5f, 62.f * t - 4.f * float(n)), high = (1.1f - .3f * float(n)) * (.25f + fade), y = .35f + .5f * fade;
            const Vec3 colour = Vec3{1.f, .78f, .30f} * (1.f - .22f * float(n));
            for (int i = 0; i < parts; ++i) {
                const float a = 6.2831853f * float(i) / parts, c = 6.2831853f * float(i + 1) / parts;
                const Vec3 p{r * std::cos(a), y, r * std::sin(a)}, q{r * std::cos(c), y, r * std::sin(c)}, up{0, high, 0};
                b.quad(p, q, q + up, p + up, colour);
                b.quad(p + up, q + up, q, p, colour);
            }
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}
inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::runtime::Model;
    std::vector<Model> all;
    all.push_back(Model{"glocke", bellModel(), 0.f});
    all.push_back(Model{"stumpf", stumpModel(), 0.f});
    Model wave{"bell-wave", bellWave(), 0.f};
    wave.shine[0] = .55f; wave.shine[1] = .36f; wave.shine[2] = .10f;
    all.push_back(std::move(wave));
    all[0].shine[0] = .06f; all[0].shine[1] = .035f;
    return all;
}

} // namespace towerdefense::storyart
