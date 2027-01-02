// Bilder der Anzeige, im Code gezeichnet: kräftige Farben, dicke Tusche, Licht von links oben. Maße 0..1, (0,0) oben links.
#pragma once

#include <fuhgame/hud/game_hud.hpp>

#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace towerdefense::hudart {

using fuhgame::hud::HudPainter;
using fuhgl::math::Vec3;
using P = fuhgl::math::Vec2;

const Vec3 bark{.52f, .31f, .16f}, cut{.96f, .78f, .48f}, ring{.74f, .50f, .26f}, plank{.74f, .49f, .26f}, gold{1.f, .78f, .16f}, stone{.68f, .69f, .72f}, iron{.55f, .62f, .72f},
    steel{.80f, .85f, .90f}, red{.90f, .20f, .16f}, green{.42f, .74f, .26f}, night{.24f, .28f, .52f}, skin{.96f, .76f, .58f}, blue{.24f, .50f, .88f}, ice{.60f, .88f, 1.f},
    violet{.66f, .36f, .90f}, cream{.98f, .95f, .86f}, dark{.14f, .10f, .11f}, straw{.95f, .78f, .36f}, fire{1.f, .56f, .12f};

/// Liegendes Stämmchen mit Schnittfläche rechts und Jahresringen.
inline void log(HudPainter& p, float x, float y, float r, float length) {
    p.capsule({x, y}, {x + length, y - .12f * length}, r, r, bark);
    p.stroke({x + .1f * length, y - .35f * r}, {x + .6f * length, y - .35f * r - .06f * length}, .018f, bark * .6f);
    p.stroke({x + .25f * length, y + .4f * r}, {x + .7f * length, y + .4f * r - .05f * length}, .018f, bark * .6f);
    const P end{x + length, y - .12f * length};
    p.ellipse(end, {r * .82f, r}, cut);
    p.dot(end, {r * .50f, r * .62f}, ring).dot(end, {r * .34f, r * .43f}, cut).dot(end, {r * .14f, r * .17f}, ring);
}
inline void coin(HudPainter& p, float x, float y, float r) {
    p.ellipse({x + .02f, y + .035f}, {r, r}, gold * .75f).ellipse({x, y}, {r, r}, gold);
    p.dot({x, y}, {r * .70f, r * .70f}, gold * .82f).dot({x, y}, {r * .58f, r * .58f}, {1.f, .88f, .36f});
    p.stroke({x, y - .3f * r}, {x, y + .3f * r}, r * .28f, gold * .66f);
}
inline void rock(HudPainter& p, float x, float y, float s) {
    p.polygon({{x - s, y + .55f * s}, {x - .85f * s, y - .25f * s}, {x - .2f * s, y - .8f * s}, {x + .6f * s, y - .6f * s}, {x + s, y + .1f * s}, {x + .8f * s, y + .6f * s}}, stone, .02f);
    p.stroke({x - .1f * s, y - .5f * s}, {x + .1f * s, y - .05f * s}, .02f, stone * .6f).stroke({x + .1f * s, y - .05f * s}, {x - .15f * s, y + .25f * s}, .02f, stone * .6f);
}
inline void bar(HudPainter& p, float x, float y, float s) { // Eisenbarren
    p.polygon({{x - s, y + .4f * s}, {x - .72f * s, y - .3f * s}, {x + .72f * s, y - .3f * s}, {x + s, y + .4f * s}}, iron, .015f);
    p.stroke({x - .45f * s, y - .02f}, {x + .3f * s, y - .02f}, .03f, {.86f, .91f, .97f});
}
inline void star(HudPainter& p, float x, float y, float r, Vec3 colour, int points = 5, float inner = .46f) {
    std::vector<P> all;
    for (int i = 0; i < 2 * points; ++i) {
        const float a = 3.1415927f * (float(i) / float(points)) - 1.5707963f, k = i % 2 ? inner * r : r;
        all.push_back({x + k * std::cos(a), y + k * std::sin(a)});
    }
    p.polygon(all, colour, .015f);
}
inline void sword(HudPainter& p, float x0, float y0, float x1, float y1) { // Griff bei 0, Spitze bei 1
    const float dx = x1 - x0, dy = y1 - y0, n = std::hypot(dx, dy), ux = dx / n, uy = dy / n, w = .055f;
    const auto at = [&](float along, float across) { return P{x0 + dx * along - uy * across, y0 + dy * along + ux * across}; };
    p.polygon({at(.28f, -w), at(.86f, -w), at(1.f, 0.f), at(.86f, w), at(.28f, w)}, steel, .004f);
    p.stroke(at(.34f, 0.f), at(.86f, 0.f), .018f, steel * .72f);
    p.capsule(at(.02f, 0.f), at(.24f, 0.f), .035f, .035f, bark).capsule(at(.28f, -.15f), at(.28f, .15f), .038f, .038f, gold).ellipse(at(-.02f, 0.f), {.05f, .05f}, gold);
}
inline void cloud(HudPainter& p, float x, float y, float s, Vec3 colour) {
    // Erst alle Umrisse, dann ohne Umriss gefüllt: so entsteht eine einzige Wolke.
    const std::pair<P, float> puffs[] = {{{x - .55f * s, y + .1f * s}, .36f * s}, {{x - .1f * s, y - .2f * s}, .48f * s}, {{x + .45f * s, y + .02f * s}, .40f * s}};
    for (const auto& [at, r] : puffs) p.ellipse(at, {r, r}, colour);
    p.capsule({x - .5f * s, y + .26f * s}, {x + .5f * s, y + .26f * s}, .2f * s, .2f * s, colour);
    for (const auto& [at, r] : puffs) p.dot(at, {r * .93f, r * .93f}, colour);
    p.stroke({x - .5f * s, y + .22f * s}, {x + .5f * s, y + .22f * s}, .30f * s, colour);
    p.dot({x - .2f * s, y - .32f * s}, {.2f * s, .13f * s}, colour * .5f + Vec3{.5f, .5f, .5f});
}
inline void merlons(HudPainter& p, float left, float right, float top, float bottom, Vec3 colour) { // Mauerstück mit drei Zinnen
    const float w = (right - left) / 5.f, notch = .11f;
    p.polygon({{left, bottom}, {left, top}, {left + w, top}, {left + w, top + notch}, {left + 2 * w, top + notch}, {left + 2 * w, top}, {left + 3 * w, top}, {left + 3 * w, top + notch},
               {left + 4 * w, top + notch}, {left + 4 * w, top}, {right, top}, {right, bottom}}, colour);
}
inline void bricks(HudPainter& p, float left, float right, float top, float bottom, Vec3 colour) {
    int row = 0;
    for (float y = top; y < bottom - .02f; y += .13f, ++row) {
        p.stroke({left + .02f, y}, {right - .02f, y}, .016f, colour);
        for (float x = left + (row % 2 ? .10f : .20f); x < right - .03f; x += .2f) p.stroke({x, y}, {x, std::min(bottom - .02f, y + .13f)}, .016f, colour);
    }
}
inline void stake(HudPainter& p, float x, float top, float bottom, float w, Vec3 colour) {
    p.polygon({{x - w, bottom}, {x - w, top + 1.4f * w}, {x, top}, {x + w, top + 1.4f * w}, {x + w, bottom}}, colour);
}

inline std::vector<fuhgame::hud::HudPicture> pictures() {
    std::vector<fuhgame::hud::HudPicture> all;
    const auto add = [&](const char* name, const auto& paint) { HudPainter p(128, .024f); paint(p); all.push_back(p.picture(name)); };

    // Vorräte: Der Haufen wächst mit der Menge.
    add("wood-1", [](auto& p) { log(p, .20f, .60f, .15f, .54f); });
    add("wood-2", [](auto& p) { log(p, .22f, .40f, .125f, .46f); log(p, .10f, .68f, .125f, .46f); log(p, .36f, .72f, .125f, .46f); });
    add("wood-3", [](auto& p) {
        log(p, .24f, .26f, .10f, .44f);
        log(p, .15f, .48f, .10f, .44f); log(p, .36f, .50f, .10f, .44f);
        log(p, .06f, .72f, .10f, .44f); log(p, .26f, .75f, .10f, .44f); log(p, .46f, .78f, .10f, .42f);
    });
    add("gold-1", [](auto& p) { coin(p, .5f, .52f, .27f); });
    add("gold-2", [](auto& p) { coin(p, .34f, .36f, .20f); coin(p, .66f, .44f, .20f); coin(p, .46f, .68f, .22f); });
    add("gold-3", [](auto& p) { // Beutel
        coin(p, .22f, .78f, .13f); coin(p, .82f, .80f, .12f);
        p.polygon({{.36f, .30f}, {.24f, .10f}, {.42f, .17f}, {.52f, .08f}, {.62f, .17f}, {.78f, .11f}, {.64f, .30f}}, plank, .01f);
        p.ellipse({.51f, .60f}, {.30f, .28f}, plank).capsule({.36f, .32f}, {.65f, .32f}, .035f, .035f, red);
        coin(p, .51f, .61f, .13f);
    });
    add("stone-1", [](auto& p) { rock(p, .5f, .55f, .30f); });
    add("stone-2", [](auto& p) { rock(p, .48f, .34f, .22f); rock(p, .28f, .66f, .22f); rock(p, .70f, .68f, .23f); });
    add("stone-3", [](auto& p) { rock(p, .50f, .22f, .17f); rock(p, .33f, .47f, .19f); rock(p, .68f, .48f, .19f); rock(p, .19f, .76f, .18f); rock(p, .52f, .77f, .20f); rock(p, .82f, .77f, .17f); });
    add("iron-1", [](auto& p) { bar(p, .5f, .55f, .34f); });
    add("iron-2", [](auto& p) { bar(p, .5f, .38f, .25f); bar(p, .28f, .66f, .25f); bar(p, .72f, .66f, .25f); });
    add("iron-3", [](auto& p) { bar(p, .5f, .24f, .19f); bar(p, .33f, .47f, .19f); bar(p, .67f, .47f, .19f); bar(p, .2f, .71f, .18f); bar(p, .5f, .71f, .18f); bar(p, .8f, .71f, .18f); });
    add("heart", [](auto& p) {
        std::vector<P> line;
        for (int i = 0; i < 40; ++i) {
            const float t = 6.2831853f * float(i) / 40.f, s = std::sin(t);
            line.push_back({.5f + .355f * s * s * s, .47f - (13.f * std::cos(t) - 5.f * std::cos(2 * t) - 2.f * std::cos(3 * t) - std::cos(4 * t)) * .0225f});
        }
        p.polygon(line, red).dot({.33f, .32f}, {.07f, .05f}, {1.f, .72f, .68f});
    });
    // Leute im Land
    add("villager", [](auto& p) {
        p.ellipse({.5f, .98f}, {.36f, .24f}, {.36f, .48f, .30f}).ellipse({.5f, .56f}, {.23f, .27f}, {.92f, .70f, .54f});
        p.ellipse({.5f, .76f}, {.17f, .11f}, {.48f, .30f, .16f}).ellipse({.5f, .36f}, {.42f, .10f}, gold).ellipse({.5f, .26f}, {.23f, .15f}, gold);
        p.dot({.42f, .54f}, {.028f, .04f}, {.12f, .08f, .06f}).dot({.58f, .54f}, {.028f, .04f}, {.12f, .08f, .06f}).ellipse({.5f, .62f}, {.045f, .05f}, {.90f, .58f, .44f});
    });
    add("villager-woman", [](auto& p) {
        p.ellipse({.5f, .98f}, {.35f, .25f}, {.62f, .24f, .22f}).ellipse({.5f, .50f}, {.33f, .36f}, cream).ellipse({.5f, .55f}, {.22f, .26f}, {.96f, .76f, .62f});
        p.dot({.42f, .53f}, {.028f, .04f}, {.12f, .08f, .06f}).dot({.58f, .53f}, {.028f, .04f}, {.12f, .08f, .06f});
        p.dot({.37f, .63f}, {.045f, .03f}, {.95f, .52f, .46f}).dot({.63f, .63f}, {.045f, .03f}, {.95f, .52f, .46f}).capsule({.45f, .70f}, {.55f, .70f}, .016f, .016f, red);
    });
    add("star", [](auto& p) { star(p, .5f, .53f, .40f, gold); });
    add("mana", [](auto& p) { p.polygon({{.5f, .08f}, {.76f, .48f}, {.5f, .92f}, {.24f, .48f}}, violet, .01f).polygon({{.5f, .12f}, {.6f, .48f}, {.5f, .84f}, {.4f, .48f}}, {.84f, .62f, 1.f}); });

    // Wetter und Uhr
    const auto sun = [](HudPainter& p, float x, float y, float r) { star(p, x, y, r * 1.6f, fire, 10, .68f); p.ellipse({x, y}, {r, r}, gold); };
    add("sun", [&](auto& p) { sun(p, .5f, .5f, .25f); });
    add("cloudy", [&](auto& p) { sun(p, .36f, .36f, .19f); cloud(p, .56f, .62f, .32f, cream); });
    add("overcast", [&](auto& p) { cloud(p, .38f, .38f, .28f, {.70f, .73f, .80f}); cloud(p, .56f, .62f, .32f, {.86f, .88f, .92f}); });
    const auto drops = [](HudPainter& p) { for (const float x : {.28f, .5f, .72f}) p.capsule({x, .70f}, {x - .06f, .86f}, .018f, .035f, {.36f, .66f, 1.f}); };
    add("rain", [&](auto& p) { drops(p); cloud(p, .5f, .42f, .36f, {.70f, .74f, .82f}); });
    add("storm", [&](auto& p) { cloud(p, .5f, .36f, .36f, {.50f, .52f, .62f}); p.polygon({{.52f, .46f}, {.34f, .74f}, {.48f, .74f}, {.40f, .97f}, {.68f, .64f}, {.54f, .64f}, {.64f, .46f}}, gold); });
    add("fog", [&](auto& p) {
        cloud(p, .5f, .34f, .30f, {.80f, .84f, .88f});
        for (const auto& [x, y, r] : {std::array{.20f, .62f, .80f}, {.10f, .75f, .64f}, {.32f, .88f, .90f}}) p.capsule({x, y}, {r, y}, .038f, .038f, {.72f, .80f, .84f});
    });
    add("moon", [](auto& p) {
        std::vector<P> line;
        for (int i = 0; i <= 24; ++i) { const float a = -1.15f - 4.0f * float(i) / 24.f; line.push_back({.48f + .36f * std::cos(a), .5f + .36f * std::sin(a)}); }
        for (int i = 0; i <= 24; ++i) { const float a = 1.95f + 2.3f * float(i) / 24.f - .0f; line.push_back({.72f + .30f * std::cos(a), .48f + .30f * std::sin(a)}); }
        p.polygon(line, {1.f, .93f, .62f});
        star(p, .76f, .30f, .10f, cream, 4, .4f);
    });

    // Betriebsarten
    add("hammer", [](auto& p) {
        p.capsule({.24f, .84f}, {.60f, .40f}, .05f, .05f, plank);
        p.polygon({{.36f, .24f}, {.52f, .08f}, {.90f, .42f}, {.74f, .58f}}, iron, .02f).stroke({.52f, .17f}, {.80f, .42f}, .035f, {.84f, .90f, .97f});
    });
    add("kit", [](auto& p) { // Bausatz: Werkzeugkiste mit Hammerstiel und Winkel
        p.capsule({.34f, .46f}, {.24f, .12f}, .045f, .045f, plank);
        p.polygon({{.10f, .10f}, {.36f, .04f}, {.39f, .16f}, {.13f, .22f}}, iron, .015f);
        p.polygon({{.58f, .46f}, {.58f, .14f}, {.86f, .14f}, {.86f, .22f}, {.67f, .22f}, {.67f, .46f}}, iron, .01f);
        p.polygon({{.08f, .44f}, {.92f, .44f}, {.88f, .90f}, {.12f, .90f}}, plank, .03f);
        p.capsule({.11f, .58f}, {.89f, .58f}, .03f, .03f, gold);
        p.ellipse({.5f, .70f}, {.07f, .08f}, gold);
    });
    add("sword", [](auto& p) { sword(p, .20f, .82f, .86f, .12f); });
    add("hero", [](auto& p) { // Wilma: Flügelreif, rotes Haar mit Zopf, Pelzkragen
        const Vec3 hair{.96f, .53f, .20f}, shade{.74f, .34f, .11f}, fur{.84f, .80f, .74f}, fair{.99f, .82f, .69f}, iris{.16f, .56f, .38f};
        p.polygon({{.08f, .99f}, {.20f, .80f}, {.80f, .80f}, {.92f, .99f}}, red, .02f);
        for (const float s : {-1.f, 1.f}) // Flügel am Reif
            for (int i = 0; i < 4; ++i) {
                const float k = float(i);
                p.capsule({.5f + s * .31f, .34f}, {.5f + s * (.37f + .035f * k), .06f + .055f * k}, .045f, .018f, i % 2 ? cream : steel);
            }
        p.ellipse({.5f, .45f}, {.32f, .34f}, shade).capsule({.24f, .44f}, {.23f, .80f}, .075f, .04f, hair).capsule({.76f, .44f}, {.76f, .66f}, .075f, .06f, hair);
        p.polygon({{.43f, .92f}, {.44f, .72f}, {.56f, .72f}, {.57f, .92f}}, fair * .86f, .02f);
        for (int i = 0; i < 6; ++i) p.ellipse({.21f + .116f * float(i), .90f + .02f * std::fabs(float(i) - 2.5f)}, {.075f, .06f}, fur);
        for (int i = 0; i < 4; ++i) p.ellipse({.76f + (i % 2 ? .012f : -.012f), .70f + .075f * float(i)}, {.055f, .048f}, i % 2 ? shade : hair); // Zopf
        p.ellipse({.5f, .52f}, {.225f, .27f}, fair);
        p.polygon({{.27f, .50f}, {.28f, .30f}, {.40f, .20f}, {.62f, .20f}, {.73f, .32f}, {.74f, .50f}, {.67f, .38f}, {.58f, .33f}, {.44f, .42f}, {.34f, .38f}}, hair, .01f);
        for (const float s : {-1.f, 1.f}) {
            const float x = .5f + s * .100f;
            p.dot({x, .53f}, {.056f, .050f}, cream).dot({x, .535f}, {.034f, .043f}, iris).dot({x, .54f}, {.016f, .022f}, dark).dot({x + .013f, .518f}, {.011f, .012f}, {1.f, 1.f, 1.f});
            p.stroke({x - s * .052f, .505f}, {x, .480f}, .020f, dark).stroke({x, .480f}, {x + s * .068f, .500f}, .020f, dark);
            p.stroke({x - s * .045f, .440f}, {x + s * .055f, .432f}, .018f, shade).dot({.5f + s * .135f, .625f}, {.040f, .026f}, {.98f, .64f, .55f});
        }
        p.stroke({.655f, .585f}, {.630f, .640f}, .016f, blue).stroke({.690f, .580f}, {.665f, .635f}, .016f, blue); // die beiden Striche auf der Wange
        p.stroke({.505f, .60f}, {.488f, .625f}, .012f, fair * .76f).stroke({.445f, .695f}, {.5f, .713f}, .022f, {.80f, .26f, .26f}).stroke({.5f, .713f}, {.555f, .695f}, .022f, {.80f, .26f, .26f});
        p.polygon({{.20f, .33f}, {.5f, .385f}, {.80f, .33f}, {.80f, .28f}, {.5f, .325f}, {.20f, .28f}}, gold, .006f).ellipse({.5f, .345f}, {.045f, .055f}, gold).dot({.5f, .345f}, {.024f, .032f}, {.25f, .66f, .98f});
    });
    add("fallen", [](auto& p) { // Grabstein
        p.polygon({{.24f, .86f}, {.24f, .38f}, {.32f, .20f}, {.5f, .12f}, {.68f, .20f}, {.76f, .38f}, {.76f, .86f}}, stone, .02f);
        p.stroke({.5f, .28f}, {.5f, .62f}, .06f, stone * .55f).stroke({.38f, .40f}, {.62f, .40f}, .06f, stone * .55f);
        p.capsule({.14f, .88f}, {.86f, .88f}, .06f, .06f, green);
    });

    // Türme und Zubehör
    add("archer", [](auto& p) {
        p.capsule({.22f, .80f}, {.72f, .30f}, .055f, .055f, plank);
        p.stroke({.26f, .16f}, {.40f, .62f}, .022f, cream).stroke({.84f, .74f}, {.40f, .62f}, .022f, cream);
        p.capsule({.26f, .16f}, {.60f, .20f}, .04f, .05f, bark).capsule({.60f, .20f}, {.80f, .40f}, .05f, .05f, bark).capsule({.80f, .40f}, {.84f, .74f}, .05f, .04f, bark);
        p.polygon({{.90f, .10f}, {.84f, .32f}, {.68f, .16f}}, steel, .005f);
    });
    add("catapult", [](auto& p) {
        p.capsule({.14f, .74f}, {.84f, .74f}, .055f, .055f, plank).capsule({.36f, .72f}, {.50f, .46f}, .045f, .045f, plank).capsule({.64f, .72f}, {.50f, .46f}, .045f, .045f, plank);
        p.capsule({.76f, .62f}, {.26f, .28f}, .04f, .04f, bark); rock(p, .22f, .22f, .15f);
        for (const float x : {.26f, .72f}) p.ellipse({x, .84f}, {.11f, .11f}, plank * .8f).dot({x, .84f}, {.035f, .035f}, dark);
    });
    add("frost", [](auto& p) {
        for (int i = 0; i < 3; ++i) {
            const float a = 1.0471976f * float(i) + .5235988f, c = std::cos(a), s = std::sin(a);
            p.capsule({.5f - .36f * c, .5f - .36f * s}, {.5f + .36f * c, .5f + .36f * s}, .035f, .035f, ice);
        }
        p.capsule({.5f, .5f}, {.5f, .5f}, .10f, .10f, cream);
        for (int i = 0; i < 6; ++i) { const float a = 1.0471976f * float(i) + .5235988f; p.ellipse({.5f + .37f * std::cos(a), .5f + .37f * std::sin(a)}, {.06f, .06f}, cream); }
    });
    add("magic", [](auto& p) {
        p.capsule({.24f, .90f}, {.52f, .46f}, .045f, .045f, bark).ellipse({.60f, .32f}, {.21f, .21f}, violet).dot({.54f, .25f}, {.06f, .045f}, {.92f, .80f, 1.f});
        star(p, .20f, .30f, .11f, gold, 4, .38f); star(p, .84f, .66f, .10f, gold, 4, .38f);
    });
    add("tower", [](auto& p) {
        p.polygon({{.30f, .92f}, {.34f, .40f}, {.66f, .40f}, {.70f, .92f}}, stone); bricks(p, .33f, .67f, .52f, .92f, stone * .68f);
        merlons(p, .24f, .76f, .20f, .44f, stone);
        p.polygon({{.44f, .92f}, {.44f, .74f}, {.5f, .68f}, {.56f, .74f}, {.56f, .92f}}, bark);
    });
    add("plot", [](auto& p) { // leerer, abgesteckter Platz
        p.ellipse({.5f, .66f}, {.40f, .20f}, {.80f, .62f, .38f});
        for (const float x : {.16f, .5f, .84f}) stake(p, x, x == .5f ? .50f : .36f, x == .5f ? .90f : .72f, .035f, plank);
        p.stroke({.16f, .46f}, {.5f, .62f}, .025f, red).stroke({.5f, .62f}, {.84f, .46f}, .025f, red);
    });
    // Richtungen der Türme ab Stufe 4 (towers.hpp)
    const auto dart = [](auto& p, float x, float y, float dx, float dy, Vec3 colour) {
        p.capsule({x, y}, {x + dx, y + dy}, .035f, .035f, plank);
        const float n = std::hypot(dx, dy), ux = dx / n, uy = dy / n;
        p.polygon({{x + dx + .17f * ux, y + dy + .17f * uy}, {x + dx - .08f * uy, y + dy + .08f * ux}, {x + dx + .08f * uy, y + dy - .08f * ux}}, colour, .005f);
        p.stroke({x - .06f * uy, y + .06f * ux}, {x + .10f * ux, y + .10f * uy}, .035f, red).stroke({x + .06f * uy, y - .06f * ux}, {x + .10f * ux, y + .10f * uy}, .035f, red);
    };
    add("path-volley", [dart](auto& p) { for (int i = 0; i < 5; ++i) { const float a = -2.36f + .39f * float(i); dart(p, .5f + .16f * std::cos(a), .90f + .16f * std::sin(a), .48f * std::cos(a), .48f * std::sin(a), steel); } });
    add("path-sniper", [dart](auto& p) {
        for (const float x : {.36f, .60f}) p.ellipse({x, .42f}, {.10f, .11f}, green).capsule({x, .56f}, {x, .76f}, .10f, .12f, green);
        dart(p, .06f, .54f, .72f, 0.f, steel);
    });
    add("path-firebomb", [](auto& p) {
        p.polygon({{.12f, .66f}, {.10f, .30f}, {.28f, .40f}, {.36f, .08f}, {.54f, .30f}, {.70f, .06f}, {.76f, .36f}, {.92f, .32f}, {.86f, .68f}}, fire, .02f);
        p.ellipse({.5f, .66f}, {.30f, .28f}, dark).dot({.40f, .56f}, {.06f, .05f}, fire).stroke({.42f, .78f}, {.62f, .70f}, .04f, red);
    });
    add("path-hail", [](auto& p) { rock(p, .5f, .44f, .24f); for (const auto& [x, y] : {std::pair{.14f, .28f}, {.86f, .26f}, {.16f, .74f}, {.84f, .74f}, {.5f, .88f}}) rock(p, x, y, .10f); });
    add("up", [](auto& p) { p.polygon({{.5f, .10f}, {.86f, .48f}, {.65f, .48f}, {.65f, .88f}, {.35f, .88f}, {.35f, .48f}, {.14f, .48f}}, green, .015f); });

    // Mauern
    add("fence", [](auto& p) {
        for (const float y : {.46f, .68f}) p.capsule({.08f, y}, {.92f, y}, .035f, .035f, plank * .85f);
        for (const float x : {.2f, .5f, .8f}) stake(p, x, .24f, .88f, .055f, plank);
    });
    add("palisade", [](auto& p) {
        for (const float x : {.17f, .335f, .5f, .665f, .83f}) stake(p, x, .14f, .90f, .078f, bark * 1.15f);
        p.capsule({.08f, .56f}, {.92f, .56f}, .035f, .035f, straw);
    });
    add("stone-wall", [](auto& p) { merlons(p, .10f, .90f, .24f, .86f, stone); bricks(p, .10f, .90f, .42f, .86f, stone * .68f); });
    const auto gate = [](HudPainter& p, Vec3 door, Vec3 band) {
        merlons(p, .08f, .92f, .12f, .90f, stone);
        p.polygon({{.26f, .90f}, {.26f, .50f}, {.36f, .36f}, {.5f, .31f}, {.64f, .36f}, {.74f, .50f}, {.74f, .90f}}, door);
        p.stroke({.5f, .36f}, {.5f, .88f}, .022f, door * .5f);
        for (const float y : {.52f, .74f}) p.stroke({.28f, y}, {.72f, y}, .045f, band);
        p.dot({.45f, .64f}, {.025f, .025f}, gold).dot({.55f, .64f}, {.025f, .025f}, gold);
    };
    add("gate", [&](auto& p) { gate(p, plank, dark); });
    add("iron-gate", [&](auto& p) { gate(p, iron, dark); });
    add("gate-open", [](auto& p) {
        merlons(p, .08f, .92f, .12f, .90f, stone);
        p.polygon({{.30f, .90f}, {.30f, .50f}, {.38f, .36f}, {.5f, .31f}, {.62f, .36f}, {.70f, .50f}, {.70f, .90f}}, {.28f, .22f, .26f});
        p.polygon({{.30f, .90f}, {.30f, .46f}, {.12f, .54f}, {.12f, .98f}}, plank).polygon({{.70f, .90f}, {.70f, .46f}, {.88f, .54f}, {.88f, .98f}}, plank);
    });
    add("ditch", [](auto& p) {
        p.ellipse({.5f, .68f}, {.44f, .22f}, {.40f, .27f, .17f});
        for (const float x : {.24f, .42f, .60f, .78f}) p.polygon({{x - .06f, .80f}, {x + .05f, .24f + .1f * std::fabs(x - .5f)}, {x + .06f, .80f}}, plank);
    });

    add("oil-ditch", [](auto& p) {
        p.ellipse({.5f, .74f}, {.44f, .20f}, {.40f, .27f, .17f}).ellipse({.5f, .74f}, {.34f, .12f}, {.12f, .08f, .10f});
        p.polygon({{.30f, .74f}, {.24f, .50f}, {.34f, .34f}, {.38f, .46f}, {.50f, .10f}, {.60f, .42f}, {.68f, .30f}, {.76f, .54f}, {.70f, .74f}}, fire, .01f);
        p.polygon({{.40f, .74f}, {.38f, .60f}, {.50f, .36f}, {.60f, .58f}, {.58f, .74f}}, gold, .0f);
    });

    // Fallen
    add("boulder", [](auto& p) {
        p.polygon({{.06f, .92f}, {.94f, .92f}, {.94f, .60f}}, plank, .01f);
        p.ellipse({.44f, .40f}, {.31f, .31f}, stone).stroke({.34f, .26f}, {.44f, .40f}, .024f, stone * .6f).stroke({.44f, .40f}, {.38f, .54f}, .024f, stone * .6f).dot({.58f, .32f}, {.05f, .04f}, stone * .7f);
    });
    add("barrel", [](auto& p) {
        p.polygon({{.30f, .88f}, {.22f, .56f}, {.30f, .26f}, {.70f, .26f}, {.78f, .56f}, {.70f, .88f}}, plank, .02f);
        for (const float x : {.40f, .5f, .60f}) p.stroke({x, .28f}, {x, .86f}, .018f, plank * .6f);
        for (const float y : {.38f, .74f}) p.stroke({.25f, y}, {.75f, y}, .05f, {.30f, .32f, .38f});
        p.stroke({.56f, .24f}, {.66f, .12f}, .03f, cream); star(p, .70f, .11f, .12f, fire, 7, .5f);
    });
    add("beam", [](auto& p) {
        p.capsule({.5f, .52f}, {.5f, .90f}, .06f, .07f, bark).capsule({.08f, .52f}, {.92f, .38f}, .06f, .06f, plank).ellipse({.5f, .45f}, {.09f, .09f}, iron);
        for (const float x : {.18f, .80f}) p.polygon({{x - .05f, .47f - .16f * (x - .18f)}, {x, .22f - .16f * (x - .18f)}, {x + .05f, .46f - .16f * (x - .18f)}}, steel);
    });
    add("fire", [](auto& p) { star(p, .5f, .5f, .43f, red, 9, .58f); star(p, .5f, .5f, .28f, gold, 9, .58f); });

    // Held
    add("chest", [](auto& p) {
        p.polygon({{.12f, .46f}, {.16f, .28f}, {.28f, .20f}, {.72f, .20f}, {.84f, .28f}, {.88f, .46f}}, plank * 1.1f, .015f).polygon({{.12f, .48f}, {.88f, .48f}, {.88f, .84f}, {.12f, .84f}}, plank, .015f);
        for (const float x : {.26f, .74f}) p.stroke({x, .22f}, {x, .84f}, .055f, gold * .85f);
        p.polygon({{.42f, .40f}, {.58f, .40f}, {.58f, .60f}, {.42f, .60f}}, gold, .01f).dot({.5f, .50f}, {.03f, .04f}, dark);
    });
    add("grave", [](auto& p) {
        p.polygon({{.28f, .78f}, {.28f, .36f}, {.38f, .20f}, {.5f, .15f}, {.62f, .20f}, {.72f, .36f}, {.72f, .78f}}, stone, .015f);
        p.dot({.42f, .44f}, {.055f, .065f}, dark).dot({.58f, .44f}, {.055f, .065f}, dark).stroke({.42f, .62f}, {.58f, .62f}, .035f, dark);
        p.ellipse({.5f, .84f}, {.40f, .10f}, {.46f, .32f, .20f});
    });
    add("map", [](auto& p) { // gefaltete Karte mit Weg und Ziel
        p.polygon({{.08f, .24f}, {.36f, .14f}, {.36f, .78f}, {.08f, .88f}}, cream).polygon({{.36f, .14f}, {.64f, .24f}, {.64f, .88f}, {.36f, .78f}}, straw * 1.02f).polygon({{.64f, .24f}, {.92f, .14f}, {.92f, .78f}, {.64f, .88f}}, cream);
        for (const auto& [a, b] : {std::pair{P{.17f, .72f}, P{.27f, .62f}}, {P{.36f, .58f}, P{.46f, .60f}}, {P{.56f, .56f}, P{.64f, .48f}}}) p.stroke(a, b, .045f, red);
        p.capsule({.74f, .30f}, {.74f, .46f}, .10f, .02f, red).dot({.74f, .29f}, {.04f, .04f}, cream);
    });
    add("castle", [](auto& p) {
        merlons(p, .10f, .90f, .46f, .88f, stone * .92f);
        merlons(p, .32f, .68f, .12f, .60f, stone);
        p.polygon({{.40f, .88f}, {.40f, .70f}, {.5f, .61f}, {.60f, .70f}, {.60f, .88f}}, bark).polygon({{.46f, .28f}, {.54f, .28f}, {.54f, .42f}, {.46f, .42f}}, dark);
    });
    add("cave", [](auto& p) {
        p.polygon({{.06f, .86f}, {.14f, .46f}, {.34f, .20f}, {.60f, .16f}, {.84f, .40f}, {.94f, .86f}}, stone * .85f, .015f);
        p.polygon({{.28f, .86f}, {.30f, .58f}, {.5f, .40f}, {.70f, .58f}, {.72f, .86f}}, dark).dot({.43f, .62f}, {.045f, .03f}, fire).dot({.57f, .62f}, {.045f, .03f}, fire);
    });
    add("legend-hunter", [](auto& p) { // Geweih über drei Kreuzen
        for (const float s : {-1.f, 1.f}) p.capsule({.5f, .42f}, {.5f + s * .26f, .28f}, .045f, .035f, straw).capsule({.5f + s * .26f, .28f}, {.5f + s * .34f, .06f}, .035f, .016f, straw).capsule({.5f + s * .18f, .32f}, {.5f + s * .14f, .10f}, .030f, .014f, straw);
        for (int i = 0; i < 3; ++i) { const float x = .24f + .26f * float(i), y = i == 1 ? .52f : .60f; p.stroke({x, y}, {x, .95f}, .055f, bark).stroke({x - .09f, y + .13f}, {x + .09f, y + .13f}, .055f, bark); }
    });
    add("legend-topaz", [](auto& p) {
        const Vec3 topaz{1.f, .74f, .26f};
        p.polygon({{.06f, .94f}, {.18f, .60f}, {.40f, .70f}, {.62f, .58f}, {.94f, .94f}}, stone * .8f, .02f);
        p.polygon({{.36f, .80f}, {.30f, .32f}, {.46f, .06f}, {.62f, .30f}, {.60f, .80f}}, topaz, .012f).polygon({{.46f, .12f}, {.58f, .32f}, {.56f, .76f}, {.48f, .76f}}, {1.f, .90f, .62f}, .006f);
        p.polygon({{.66f, .82f}, {.68f, .54f}, {.78f, .40f}, {.86f, .56f}, {.80f, .84f}}, topaz * .9f, .01f).polygon({{.16f, .84f}, {.12f, .60f}, {.20f, .48f}, {.28f, .62f}, {.28f, .84f}}, topaz * .85f, .01f);
    });
    add("legend-harp", [](auto& p) {
        p.stroke({.24f, .92f}, {.20f, .16f}, .09f, gold).stroke({.20f, .16f}, {.84f, .30f}, .09f, gold).stroke({.84f, .30f}, {.26f, .92f}, .08f, gold * .8f);
        for (int i = 0; i < 5; ++i) p.stroke({.32f + .09f * float(i), .24f + .02f * float(i)}, {.32f + .085f * float(i), .82f - .095f * float(i)}, .016f, cream);
    });
    add("legend-spring", [](auto& p) { // Brunnenhaus
        p.polygon({{.06f, .42f}, {.5f, .06f}, {.94f, .42f}}, bark, .02f).stroke({.18f, .42f}, {.18f, .90f}, .06f, bark).stroke({.82f, .42f}, {.82f, .90f}, .06f, bark);
        p.polygon({{.28f, .94f}, {.24f, .66f}, {.76f, .66f}, {.72f, .94f}}, stone, .015f).ellipse({.5f, .66f}, {.24f, .06f}, {.45f, .85f, .95f}).stroke({.5f, .64f}, {.5f, .48f}, .05f, {.60f, .92f, 1.f});
        p.stroke({.5f, .48f}, {.40f, .60f}, .03f, {.60f, .92f, 1.f}).stroke({.5f, .48f}, {.60f, .60f}, .03f, {.60f, .92f, 1.f});
    });
    add("legend-hut", [](auto& p) { // Hütte vor einem Berg
        p.polygon({{.30f, .80f}, {.66f, .08f}, {.98f, .80f}}, stone * .8f, .01f).polygon({{.56f, .28f}, {.66f, .08f}, {.75f, .28f}, {.66f, .34f}}, cream, .005f);
        p.polygon({{.14f, .92f}, {.14f, .60f}, {.58f, .60f}, {.58f, .92f}}, bark, .01f).polygon({{.05f, .64f}, {.36f, .36f}, {.67f, .64f}}, red * .8f, .015f).polygon({{.29f, .92f}, {.29f, .70f}, {.43f, .70f}, {.43f, .92f}}, straw, .006f);
    });
    add("violin", [](auto& p) {
        const Vec3 varnish{.80f, .36f, .12f};
        p.stroke({.62f, .38f}, {.90f, .10f}, .07f, dark).ellipse({.36f, .64f}, {.25f, .25f}, varnish).ellipse({.56f, .44f}, {.18f, .18f}, varnish).dot({.45f, .55f}, {.17f, .17f}, varnish);
        p.stroke({.28f, .72f}, {.84f, .16f}, .022f, cream).stroke({.30f, .52f}, {.40f, .58f}, .03f, dark).stroke({.48f, .70f}, {.42f, .60f}, .03f, dark);
        p.stroke({.14f, .30f}, {.78f, .88f}, .035f, bark).stroke({.17f, .27f}, {.81f, .85f}, .014f, cream);
    });
    add("rift", [](auto& p) {
        p.polygon({{.52f, .04f}, {.62f, .30f}, {.56f, .44f}, {.70f, .62f}, {.48f, .96f}, {.42f, .68f}, {.30f, .52f}, {.46f, .34f}}, {.50f, 1.f, .20f}, .01f);
        p.stroke({.52f, .16f}, {.50f, .46f}, .06f, night).stroke({.50f, .46f}, {.55f, .62f}, .07f, night).stroke({.55f, .62f}, {.49f, .84f}, .05f, night);
    });
    add("home", [](auto& p) {
        p.polygon({{.18f, .90f}, {.18f, .46f}, {.82f, .46f}, {.82f, .90f}}, stone).polygon({{.08f, .50f}, {.5f, .14f}, {.92f, .50f}}, red, .01f);
        p.polygon({{.41f, .90f}, {.41f, .66f}, {.5f, .59f}, {.59f, .66f}, {.59f, .90f}}, bark).stroke({.5f, .16f}, {.5f, .03f}, .025f, dark);
    });
    add("halt", [](auto& p) { // Schild
        p.polygon({{.16f, .16f}, {.5f, .10f}, {.84f, .16f}, {.82f, .52f}, {.68f, .76f}, {.5f, .92f}, {.32f, .76f}, {.18f, .52f}}, blue, .015f);
        p.stroke({.5f, .18f}, {.5f, .82f}, .09f, gold).stroke({.24f, .42f}, {.76f, .42f}, .09f, gold);
    });
    add("follow", [](auto& p) {
        p.polygon({{.06f, .5f}, {.26f, .28f}, {.5f, .20f}, {.74f, .28f}, {.94f, .5f}, {.74f, .72f}, {.5f, .80f}, {.26f, .72f}}, cream, .01f);
        p.ellipse({.5f, .5f}, {.17f, .19f}, blue).dot({.5f, .5f}, {.09f, .10f}, dark).dot({.45f, .43f}, {.035f, .035f}, cream);
    });

    // Fähigkeiten, Können und Ausrüstung des Helden
    add("whirl", [](auto& p) {
        std::vector<P> arc;
        for (int i = 0; i <= 20; ++i) { const float a = -.5f + 4.6f * float(i) / 20.f; arc.push_back({.5f + .42f * std::cos(a), .5f + .42f * std::sin(a)}); }
        for (int i = 20; i >= 0; --i) { const float a = -.5f + 4.6f * float(i) / 20.f, r = .24f + .16f * float(i) / 20.f; arc.push_back({.5f + r * std::cos(a), .5f + r * std::sin(a)}); }
        p.polygon(arc, ice, .005f);
        sword(p, .42f, .62f, .86f, .16f);
    });
    add("cry", [](auto& p) { // Horn mit Schallwellen
        p.polygon({{.10f, .52f}, {.20f, .44f}, {.46f, .40f}, {.70f, .16f}, {.86f, .52f}, {.62f, .66f}, {.30f, .64f}, {.16f, .62f}}, straw, .02f);
        p.ellipse({.77f, .34f}, {.09f, .20f}, bark).stroke({.36f, .43f}, {.40f, .63f}, .05f, red).stroke({.52f, .37f}, {.58f, .64f}, .05f, red);
        for (const float y : {.10f, .74f}) p.stroke({.84f, y < .5f ? .14f : .62f}, {.95f, y}, .035f, fire);
    });
    add("bladestorm", [](auto& p) {
        for (int i = 0; i < 3; ++i) { const float a = 2.0944f * float(i) - .6f; sword(p, .5f + .08f * std::cos(a), .5f + .08f * std::sin(a), .5f + .46f * std::cos(a), .5f + .46f * std::sin(a)); }
        for (int i = 0; i < 3; ++i) { const float a = 2.0944f * float(i) + .35f; p.stroke({.5f + .40f * std::cos(a), .5f + .40f * std::sin(a)}, {.5f + .40f * std::cos(a + .5f), .5f + .40f * std::sin(a + .5f)}, .05f, ice); }
    });
    add("bolt", [](auto& p) { p.polygon({{.60f, .04f}, {.22f, .56f}, {.46f, .56f}, {.34f, .96f}, {.80f, .38f}, {.54f, .38f}}, {.55f, .92f, 1.f}, .012f); });
    add("thunder", [](auto& p) {
        cloud(p, .5f, .30f, .40f, {.42f, .46f, .62f});
        for (const float x : {.30f, .56f, .80f}) p.polygon({{x + .05f, .44f}, {x - .10f, .70f}, {x, .70f}, {x - .06f, .94f}, {x + .13f, .62f}, {x + .02f, .62f}}, {1.f, .86f, .26f}, .006f);
    });
    add("circle", [](auto& p) {
        p.ellipse({.5f, .5f}, {.44f, .44f}, {.16f, .42f, .44f}).dot({.5f, .5f}, {.34f, .34f}, {.10f, .28f, .32f});
        const Vec3 rune{.55f, 1.f, .86f};
        p.stroke({.42f, .24f}, {.42f, .76f}, .055f, rune).stroke({.42f, .26f}, {.64f, .40f}, .055f, rune).stroke({.64f, .40f}, {.42f, .52f}, .055f, rune).stroke({.42f, .52f}, {.64f, .76f}, .055f, rune);
        for (int i = 0; i < 8; ++i) { const float a = .7854f * float(i) + .39f; p.dot({.5f + .39f * std::cos(a), .5f + .39f * std::sin(a)}, {.03f, .03f}, rune); }
    });
    add("dash", [](auto& p) {
        for (const auto& [y, x] : {std::pair{.28f, .10f}, {.50f, .04f}, {.72f, .14f}}) p.stroke({x, y}, {.46f, y}, .05f, ice);
        p.polygon({{.44f, .14f}, {.90f, .50f}, {.44f, .86f}, {.56f, .50f}}, green, .015f);
    });
    // Wut, Superkräfte und Boni (rage.hpp)
    add("rage", [](auto& p) {
        p.polygon({{.50f, .03f}, {.62f, .24f}, {.76f, .14f}, {.80f, .38f}, {.94f, .52f}, {.84f, .78f}, {.62f, .95f}, {.36f, .95f}, {.14f, .78f}, {.07f, .52f}, {.20f, .40f}, {.24f, .18f}, {.38f, .26f}}, red, .02f);
        p.polygon({{.50f, .30f}, {.62f, .48f}, {.74f, .54f}, {.70f, .78f}, {.50f, .90f}, {.30f, .78f}, {.27f, .56f}, {.40f, .48f}}, fire, .02f);
        p.stroke({.36f, .58f}, {.46f, .64f}, .045f, dark).stroke({.64f, .58f}, {.54f, .64f}, .045f, dark).stroke({.42f, .79f}, {.58f, .79f}, .05f, dark);
    });
    add("power-arrows", [](auto& p) {
        for (const auto& [x, y] : {std::pair{.22f, .30f}, {.52f, .16f}, {.80f, .34f}}) {
            p.stroke({x + .12f, y - .12f}, {x - .06f, y + .42f}, .05f, plank);
            p.polygon({{x - .15f, y + .36f}, {x + .05f, y + .43f}, {x - .11f, y + .62f}}, steel, .008f);
            p.polygon({{x + .02f, y - .10f}, {x + .10f, y - .22f}, {x + .22f, y - .16f}, {x + .15f, y + .02f}}, red, .008f);
        }
    });
    add("power-roller", [](auto& p) {
        p.polygon({{.10f, .50f}, {.16f, .16f}, {.32f, .32f}, {.48f, .04f}, {.62f, .28f}, {.80f, .12f}, {.92f, .50f}, {.86f, .80f}, {.14f, .80f}}, fire, .02f);
        p.capsule({.20f, .74f}, {.80f, .74f}, .17f, .17f, bark).ellipse({.80f, .74f}, {.11f, .17f}, plank).dot({.80f, .74f}, {.05f, .08f}, bark);
        p.stroke({.24f, .68f}, {.64f, .68f}, .03f, red).stroke({.28f, .80f}, {.60f, .80f}, .03f, fire);
    });
    add("power-valkyries", [](auto& p) {
        for (const float s : {-1.f, 1.f})
            for (int i = 0; i < 4; ++i) p.polygon({{.5f + s * .08f, .34f + .08f * float(i)}, {.5f + s * (.46f - .04f * float(i)), .10f + .17f * float(i)}, {.5f + s * (.40f - .05f * float(i)), .30f + .15f * float(i)}, {.5f + s * .08f, .50f + .06f * float(i)}}, cream, .012f);
        p.polygon({{.5f, .40f}, {.62f, .52f}, {.68f, .94f}, {.32f, .94f}, {.38f, .52f}}, blue, .02f).ellipse({.5f, .30f}, {.13f, .14f}, {.98f, .80f, .64f});
        p.polygon({{.35f, .27f}, {.40f, .13f}, {.5f, .09f}, {.60f, .13f}, {.65f, .27f}}, fire, .015f);
    });
    add("bonus-double", [](auto& p) { star(p, .5f, .5f, .48f, red, 9, .72f); sword(p, .24f, .78f, .76f, .20f); sword(p, .76f, .78f, .24f, .20f); });
    add("bonus-frost", [](auto& p) {
        p.ellipse({.5f, .5f}, {.44f, .44f}, {.20f, .46f, .78f});
        for (int i = 0; i < 6; ++i) {
            const float a = 1.0472f * float(i) + .5236f;
            const auto at = [&](float r, float turn = 0.f) { return P{.5f + r * std::cos(a + turn), .5f + r * std::sin(a + turn)}; };
            p.stroke({.5f, .5f}, at(.37f), .045f, cream).stroke(at(.20f), at(.31f, .38f), .035f, cream).stroke(at(.20f), at(.31f, -.38f), .035f, cream);
        }
    });
    add("bonus-gold", [](auto& p) {
        p.ellipse({.46f, .60f}, {.35f, .32f}, plank).polygon({{.32f, .30f}, {.24f, .08f}, {.46f, .17f}, {.68f, .08f}, {.60f, .30f}}, plank, .01f).stroke({.32f, .31f}, {.60f, .31f}, .055f, straw);
        coin(p, .46f, .60f, .17f); coin(p, .80f, .80f, .15f);
    });
    const auto bottle = [](auto& p, float x, float y, float s, Vec3 brew) {
        p.ellipse({x, y}, {.27f * s, .27f * s}, {.80f, .90f, .92f}).dot({x, y + .04f * s}, {.22f * s, .20f * s}, brew);
        p.polygon({{x - .09f * s, y - .22f * s}, {x - .09f * s, y - .46f * s}, {x + .09f * s, y - .46f * s}, {x + .09f * s, y - .22f * s}}, {.80f, .90f, .92f}, .008f).stroke({x - .10f * s, y - .50f * s}, {x + .10f * s, y - .50f * s}, .10f * s, plank);
        p.dot({x - .09f * s, y - .05f * s}, {.05f * s, .07f * s}, cream);
    };
    add("flask", [bottle](auto& p) {
        p.polygon({{.14f, .52f}, {.24f, .24f}, {.36f, .40f}, {.50f, .08f}, {.64f, .36f}, {.80f, .20f}, {.90f, .56f}, {.78f, .90f}, {.22f, .90f}}, fire, .015f);
        bottle(p, .5f, .66f, .92f, {.96f, .36f, .10f});
    });
    add("mist", [](auto& p) {
        cloud(p, .50f, .62f, .44f, {.34f, .52f, .22f}); cloud(p, .36f, .42f, .28f, {.48f, .70f, .28f}); cloud(p, .68f, .40f, .26f, {.56f, .78f, .34f});
        for (const float x : {.38f, .60f}) p.dot({x, .62f}, {.055f, .07f}, dark);
        p.dot({.49f, .74f}, {.03f, .04f}, dark);
    });
    add("ambush", [](auto& p) { // Kapuze im Dunkeln, davor die Klinge
        p.polygon({{.5f, .04f}, {.78f, .22f}, {.86f, .62f}, {.94f, .94f}, {.06f, .94f}, {.14f, .62f}, {.22f, .22f}}, {.24f, .26f, .34f}, .02f);
        p.ellipse({.5f, .46f}, {.22f, .27f}, dark);
        for (const float x : {.41f, .59f}) p.dot({x, .44f}, {.05f, .03f}, {1.f, .84f, .30f});
        sword(p, .16f, .92f, .86f, .62f);
    });
    add("net", [](auto& p) {
        for (int i = 0; i < 5; ++i) { const float t = .14f + .18f * float(i); p.stroke({t, .12f + .10f * std::abs(t - .5f)}, {.5f + 1.05f * (t - .5f), .88f}, .035f, straw).stroke({.10f, t}, {.90f, t + .04f}, .035f, straw); }
        for (const float x : {.10f, .36f, .64f, .90f}) p.dot({x, .90f}, {.055f, .055f}, steel);
    });
    add("class-witch", [bottle](auto& p) { // Spitzhut über dem Kolben
        bottle(p, .5f, .72f, .80f, {.50f, .84f, .34f});
        p.polygon({{.5f, .02f}, {.68f, .36f}, {.94f, .44f}, {.5f, .52f}, {.06f, .44f}, {.32f, .36f}}, {.40f, .24f, .52f}, .018f).stroke({.33f, .36f}, {.67f, .36f}, .05f, straw);
    });
    add("class-highwayman", [](auto& p) { // Schlapphut mit Feder und Halstuch
        p.ellipse({.5f, .58f}, {.24f, .28f}, {.94f, .74f, .58f}).polygon({{.24f, .58f}, {.76f, .58f}, {.70f, .84f}, {.5f, .96f}, {.30f, .84f}}, red, .012f);
        for (const float x : {.41f, .59f}) p.dot({x, .49f}, {.035f, .04f}, dark);
        p.ellipse({.5f, .36f}, {.46f, .10f}, bark).polygon({{.28f, .36f}, {.32f, .12f}, {.5f, .07f}, {.68f, .12f}, {.72f, .36f}}, bark, .012f).stroke({.28f, .32f}, {.72f, .32f}, .05f, plank);
        p.polygon({{.64f, .30f}, {.84f, .04f}, {.96f, .06f}, {.90f, .20f}, {.72f, .34f}}, cream, .01f);
    });
    add("lock", [](auto& p) {
        p.stroke({.34f, .48f}, {.34f, .28f}, .09f, steel).stroke({.34f, .28f}, {.66f, .28f}, .09f, steel).stroke({.66f, .28f}, {.66f, .48f}, .09f, steel);
        p.polygon({{.22f, .46f}, {.78f, .46f}, {.78f, .90f}, {.22f, .90f}}, straw, .02f).dot({.5f, .62f}, {.06f, .07f}, dark).stroke({.5f, .64f}, {.5f, .78f}, .05f, dark);
    });
    add("haul", [](auto& p) { star(p, .5f, .5f, .46f, fire, 10, .72f); coin(p, .5f, .5f, .27f); });
    add("learn-0", [](auto& p) { sword(p, .16f, .84f, .84f, .14f); sword(p, .84f, .84f, .16f, .14f); });
    add("learn-1", [](auto& p) { // Stiefel mit Flügel
        p.polygon({{.34f, .12f}, {.62f, .12f}, {.62f, .56f}, {.86f, .66f}, {.88f, .84f}, {.34f, .84f}}, plank, .02f).capsule({.34f, .86f}, {.88f, .86f}, .03f, .03f, bark).stroke({.34f, .24f}, {.62f, .24f}, .06f, straw);
        p.polygon({{.36f, .50f}, {.06f, .26f}, {.10f, .42f}, {.04f, .44f}, {.14f, .56f}, {.12f, .62f}, {.36f, .64f}}, cream, .01f);
    });
    add("learn-2", [](auto& p) { coin(p, .24f, .78f, .13f); p.ellipse({.54f, .60f}, {.31f, .29f}, plank).polygon({{.40f, .32f}, {.30f, .12f}, {.54f, .20f}, {.78f, .12f}, {.68f, .32f}}, plank, .01f).capsule({.40f, .33f}, {.68f, .33f}, .035f, .035f, gold); star(p, .55f, .62f, .15f, gold); });
    // Skillbaum
    add("skill-0", [](auto& p) { star(p, .5f, .5f, .45f, fire, 8, .62f); sword(p, .30f, .74f, .76f, .22f); });
    add("skill-1", [](auto& p) {
        p.ellipse({.5f, .5f}, {.40f, .40f}, red).dot({.5f, .5f}, {.31f, .31f}, cream).dot({.5f, .5f}, {.21f, .21f}, red).dot({.5f, .5f}, {.10f, .10f}, cream);
        p.capsule({.5f, .5f}, {.88f, .12f}, .025f, .025f, bark).polygon({{.80f, .12f}, {.95f, .04f}, {.90f, .20f}}, green);
    });
    add("skill-2", [](auto& p) { star(p, .44f, .56f, .36f, violet, 4, .36f); star(p, .78f, .24f, .18f, gold, 4, .36f); star(p, .20f, .18f, .12f, ice, 4, .36f); });
    add("turn", [](auto& p) { // Pfeil im Kreis
        for (int i = 0; i < 9; ++i) {
            const float a = -.6f + .55f * float(i), b = a + .55f;
            p.capsule({.5f + .30f * std::cos(a), .5f + .30f * std::sin(a)}, {.5f + .30f * std::cos(b), .5f + .30f * std::sin(b)}, .07f, .07f, red);
        }
        p.polygon({{.62f, .12f}, {.94f, .22f}, {.76f, .48f}}, red);
    });
    add("close", [](auto& p) { p.capsule({.24f, .24f}, {.76f, .76f}, .09f, .09f, red).capsule({.76f, .24f}, {.24f, .76f}, .09f, .09f, red).stroke({.28f, .28f}, {.72f, .72f}, .12f, red); });
    return all;
}

} // namespace towerdefense::hudart
