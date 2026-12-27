// Bilder der Gegenstände (items.hpp), im selben Tuschestil wie hudart.hpp. Name: item-<Grundtyp>.
#pragma once

#include "hudart.hpp"

namespace towerdefense::hudart {

/// Klinge von a (Griff) nach b (Spitze) mit eigener Breite.
inline void blade(HudPainter& p, P a, P b, float wide, Vec3 colour, float grip = .26f) {
    const float dx = b.x - a.x, dy = b.y - a.y, n = std::hypot(dx, dy), ux = dx / n, uy = dy / n;
    const auto at = [&](float along, float across) { return P{a.x + dx * along - uy * across, a.y + dy * along + ux * across}; };
    p.polygon({at(grip, -wide), at(.80f, -wide), at(1.f, 0.f), at(.80f, wide), at(grip, wide)}, colour, .004f);
    p.stroke(at(grip + .06f, 0.f), at(.82f, 0.f), wide * .35f, colour * .7f);
}
inline void shaft(HudPainter& p, P a, P b, float r = .035f) { p.capsule(a, b, r, r, bark); }
inline void glove(HudPainter& p, Vec3 colour, Vec3 cuff) {
    p.polygon({{.30f, .56f}, {.26f, .24f}, {.36f, .20f}, {.40f, .14f}, {.50f, .12f}, {.60f, .15f}, {.70f, .22f}, {.72f, .56f}}, colour, .035f);
    p.capsule({.30f, .56f}, {.14f, .38f}, .07f, .06f, colour);
    p.stroke({.42f, .20f}, {.43f, .38f}, .018f, colour * .62f).stroke({.52f, .18f}, {.52f, .38f}, .018f, colour * .62f).stroke({.62f, .22f}, {.61f, .38f}, .018f, colour * .62f);
    p.polygon({{.26f, .56f}, {.76f, .56f}, {.84f, .88f}, {.20f, .88f}}, cuff, .02f);
    p.stroke({.28f, .66f}, {.76f, .66f}, .025f, cuff * .65f);
}
inline void boot(HudPainter& p, Vec3 colour, Vec3 trim) {
    p.polygon({{.30f, .10f}, {.62f, .10f}, {.62f, .58f}, {.88f, .68f}, {.90f, .86f}, {.30f, .86f}}, colour, .025f);
    p.capsule({.31f, .89f}, {.89f, .89f}, .03f, .03f, dark * 2.f).stroke({.31f, .20f}, {.61f, .20f}, .06f, trim).stroke({.32f, .60f}, {.60f, .60f}, .025f, colour * .6f);
}
inline void torso(HudPainter& p, Vec3 colour) {
    p.polygon({{.20f, .18f}, {.37f, .12f}, {.5f, .22f}, {.63f, .12f}, {.80f, .18f}, {.92f, .42f}, {.76f, .50f}, {.74f, .90f}, {.26f, .90f}, {.24f, .50f}, {.08f, .42f}}, colour, .02f);
}
inline void gem(HudPainter& p, float x, float y, float r, Vec3 colour) {
    p.polygon({{x, y - r}, {x + .85f * r, y - .35f * r}, {x + .85f * r, y + .45f * r}, {x, y + r}, {x - .85f * r, y + .45f * r}, {x - .85f * r, y - .35f * r}}, colour, .02f);
    p.stroke({x - .4f * r, y - .3f * r}, {x - .1f * r, y - .55f * r}, r * .18f, cream);
}
inline void cord(HudPainter& p, float x, float y) { p.capsule({x, y}, {.20f, .10f}, .018f, .018f, bark).capsule({x, y}, {.80f, .10f}, .018f, .018f, bark); }

inline void itemPictures(std::vector<fuhgame::hud::HudPicture>& all) {
    const auto add = [&](const char* name, const auto& draw) {
        HudPainter painter(128, .028f);
        draw(painter);
        all.push_back(painter.picture(std::string("item-") + name));
    };
    const Vec3 leather{.62f, .38f, .20f}, fur{.56f, .50f, .46f};
    add("sword", [](auto& p) { sword(p, .14f, .88f, .90f, .08f); });
    add("axe", [](auto& p) {
        shaft(p, {.22f, .92f}, {.62f, .16f});
        p.polygon({{.52f, .22f}, {.40f, .06f}, {.70f, .02f}, {.94f, .20f}, {.94f, .52f}, {.72f, .44f}, {.62f, .36f}}, steel, .02f);
        p.stroke({.74f, .07f}, {.90f, .24f}, .03f, cream).stroke({.90f, .24f}, {.90f, .45f}, .03f, cream);
        p.stroke({.27f, .82f}, {.33f, .71f}, .085f, red * .8f);
    });
    add("dagger", [](auto& p) {
        blade(p, {.20f, .88f}, {.84f, .10f}, .065f, steel, .36f);
        p.capsule({.18f, .90f}, {.36f, .68f}, .045f, .045f, violet * .7f).capsule({.29f, .58f}, {.50f, .75f}, .035f, .035f, gold).ellipse({.17f, .91f}, {.055f, .055f}, gold);
    });
    add("hammer", [](auto& p) {
        shaft(p, {.18f, .94f}, {.60f, .26f}, .04f);
        p.polygon({{.36f, .14f}, {.52f, .02f}, {.96f, .32f}, {.84f, .50f}}, iron, .02f);
        p.stroke({.50f, .10f}, {.88f, .37f}, .03f, {.80f, .86f, .92f}).stroke({.52f, .04f}, {.39f, .15f}, .03f, gold).stroke({.93f, .33f}, {.83f, .47f}, .03f, gold);
    });
    add("staff", [](auto& p) {
        shaft(p, {.34f, .97f}, {.56f, .30f}, .032f);
        p.capsule({.56f, .32f}, {.40f, .16f}, .028f, .022f, bark).capsule({.56f, .32f}, {.76f, .20f}, .028f, .022f, bark);
        gem(p, .58f, .16f, .14f, ice);
        p.stroke({.42f, .76f}, {.48f, .74f}, .03f, gold).stroke({.45f, .66f}, {.51f, .64f}, .03f, gold);
    });
    add("round-shield", [](auto& p) {
        p.ellipse({.5f, .5f}, {.45f, .45f}, iron).ellipse({.5f, .5f}, {.37f, .37f}, blue);
        p.polygon({{.5f, .14f}, {.5f, .5f}, {.14f, .5f}, {.22f, .27f}}, cream, .01f).polygon({{.5f, .5f}, {.86f, .5f}, {.78f, .73f}, {.5f, .86f}}, cream, .01f);
        p.ellipse({.5f, .5f}, {.12f, .12f}, gold).dot({.46f, .46f}, {.035f, .035f}, cream);
    });
    add("tower-shield", [](auto& p) {
        p.polygon({{.16f, .06f}, {.84f, .06f}, {.86f, .62f}, {.5f, .97f}, {.14f, .62f}}, iron, .02f).polygon({{.23f, .13f}, {.77f, .13f}, {.78f, .59f}, {.5f, .87f}, {.22f, .59f}}, red * .85f, .015f);
        p.stroke({.5f, .15f}, {.5f, .82f}, .07f, gold).stroke({.25f, .38f}, {.75f, .38f}, .07f, gold);
    });
    add("parry", [](auto& p) {
        blade(p, {.82f, .90f}, {.20f, .08f}, .05f, steel, .34f);
        p.capsule({.84f, .92f}, {.66f, .70f}, .04f, .04f, bark).capsule({.78f, .54f}, {.48f, .74f}, .03f, .03f, gold).capsule({.78f, .54f}, {.70f, .40f}, .022f, .022f, gold).capsule({.48f, .74f}, {.36f, .64f}, .022f, .022f, gold);
    });
    add("cap", [=](auto& p) {
        p.polygon({{.14f, .62f}, {.20f, .34f}, {.40f, .17f}, {.62f, .17f}, {.80f, .34f}, {.86f, .62f}}, leather, .04f).capsule({.10f, .66f}, {.90f, .66f}, .055f, .055f, leather * .75f);
        p.capsule({.72f, .30f}, {.92f, .06f}, .035f, .012f, green).stroke({.5f, .20f}, {.5f, .60f}, .02f, leather * .6f);
    });
    add("helm", [](auto& p) {
        p.polygon({{.18f, .92f}, {.16f, .30f}, {.30f, .12f}, {.70f, .12f}, {.84f, .30f}, {.82f, .92f}}, steel, .03f);
        p.stroke({.24f, .44f}, {.46f, .44f}, .07f, dark).stroke({.54f, .44f}, {.76f, .44f}, .07f, dark).stroke({.5f, .16f}, {.5f, .88f}, .05f, gold).stroke({.22f, .34f}, {.78f, .34f}, .035f, gold);
        for (const float y : {.62f, .72f, .82f}) p.dot({.34f, y}, {.02f, .02f}, dark).dot({.66f, y}, {.02f, .02f}, dark);
    });
    add("wings", [](auto& p) {
        for (const float side : {-1.f, 1.f}) {
            const auto x = [&](float v) { return .5f + side * v; };
            p.polygon({{x(.22f), .56f}, {x(.48f), .06f}, {x(.46f), .26f}, {x(.49f), .30f}, {x(.42f), .44f}, {x(.44f), .50f}, {x(.30f), .66f}}, cream, .01f);
            p.stroke({x(.29f), .52f}, {x(.44f), .22f}, .015f, cream * .7f);
        }
        p.polygon({{.22f, .78f}, {.24f, .48f}, {.38f, .28f}, {.62f, .28f}, {.76f, .48f}, {.78f, .78f}}, steel, .035f).capsule({.22f, .78f}, {.78f, .78f}, .05f, .05f, gold).stroke({.5f, .32f}, {.5f, .94f}, .075f, gold);
    });
    add("mail", [](auto& p) {
        torso(p, iron);
        for (int row = 0; row < 7; ++row) for (int k = 0; k < 7; ++k) p.dot({.27f + .075f * float(k) + (row % 2 ? .035f : 0.f), .34f + .078f * float(row)}, {.02f, .014f}, iron * .6f);
        p.stroke({.27f, .72f}, {.73f, .72f}, .06f, bark).dot({.5f, .72f}, {.05f, .05f}, gold);
    });
    add("plate", [](auto& p) {
        torso(p, steel);
        p.ellipse({.16f, .32f}, {.14f, .13f}, steel).ellipse({.84f, .32f}, {.14f, .13f}, steel);
        p.stroke({.5f, .28f}, {.5f, .86f}, .025f, steel * .65f).stroke({.29f, .62f}, {.71f, .62f}, .025f, steel * .65f).stroke({.28f, .75f}, {.72f, .75f}, .025f, steel * .65f);
        p.stroke({.36f, .34f}, {.30f, .52f}, .035f, cream).dot({.5f, .44f}, {.06f, .06f}, gold);
    });
    add("fur", [=](auto& p) {
        torso(p, fur);
        for (int i = 0; i < 9; ++i) p.polygon({{.16f + .075f * float(i), .24f}, {.24f + .075f * float(i), .24f}, {.20f + .075f * float(i), .40f}}, cream * .86f, .01f);
        for (const auto& [x, y] : {std::pair{.36f, .54f}, {.60f, .58f}, {.44f, .72f}, {.64f, .78f}, {.34f, .82f}}) p.stroke({x, y}, {x + .02f, y + .06f}, .018f, fur * .6f);
        p.ellipse({.5f, .30f}, {.07f, .07f}, gold);
    });
    add("gloves", [=](auto& p) { glove(p, leather, leather * .75f); });
    add("gauntlets", [](auto& p) { glove(p, steel, iron); p.stroke({.33f, .48f}, {.68f, .48f}, .03f, gold).stroke({.24f, .78f}, {.80f, .78f}, .03f, gold); });
    add("thief", [](auto& p) { glove(p, night * 1.1f, violet * .7f); coin(p, .74f, .20f, .13f); });
    add("boots", [=](auto& p) { boot(p, leather, straw); p.polygon({{.34f, .46f}, {.04f, .20f}, {.08f, .36f}, {.02f, .38f}, {.12f, .50f}, {.10f, .56f}, {.34f, .60f}}, cream, .01f); });
    add("greaves", [](auto& p) { boot(p, steel, gold); p.stroke({.46f, .28f}, {.46f, .54f}, .03f, cream).stroke({.64f, .70f}, {.84f, .77f}, .025f, steel * .6f); });
    add("rune", [](auto& p) {
        cord(p, .5f, .34f);
        p.polygon({{.32f, .34f}, {.62f, .28f}, {.78f, .50f}, {.70f, .86f}, {.40f, .92f}, {.22f, .64f}}, stone, .03f);
        p.stroke({.44f, .44f}, {.46f, .80f}, .045f, ice).stroke({.45f, .52f}, {.62f, .44f}, .045f, ice).stroke({.45f, .66f}, {.62f, .58f}, .045f, ice);
    });
    add("amber", [](auto& p) { cord(p, .5f, .34f); p.ellipse({.5f, .62f}, {.27f, .30f}, fire).dot({.42f, .50f}, {.08f, .06f}, {1.f, .92f, .66f}).stroke({.48f, .66f}, {.60f, .74f}, .03f, bark).stroke({.52f, .62f}, {.50f, .78f}, .02f, bark); });
    add("fang", [](auto& p) { cord(p, .5f, .30f); p.polygon({{.34f, .32f}, {.66f, .32f}, {.66f, .56f}, {.46f, .95f}, {.44f, .62f}}, cream, .025f).capsule({.34f, .32f}, {.66f, .32f}, .06f, .06f, gold).stroke({.56f, .44f}, {.52f, .70f}, .02f, cream * .72f); });
    add("eye", [](auto& p) { cord(p, .5f, .36f); p.ellipse({.5f, .62f}, {.33f, .29f}, gold).ellipse({.5f, .62f}, {.24f, .21f}, red).dot({.5f, .62f}, {.055f, .17f}, dark).dot({.42f, .53f}, {.045f, .035f}, cream); });
    add("pouch", [=](auto& p) { p.ellipse({.5f, .62f}, {.37f, .33f}, leather).polygon({{.36f, .32f}, {.24f, .08f}, {.42f, .14f}, {.5f, .06f}, {.58f, .14f}, {.76f, .08f}, {.64f, .32f}}, leather, .01f).capsule({.35f, .33f}, {.65f, .33f}, .035f, .035f, gold); coin(p, .5f, .64f, .15f); });
    add("flask", [=](auto& p) {
        p.capsule({.04f, .44f}, {.96f, .44f}, .07f, .07f, leather).polygon({{.42f, .34f}, {.58f, .34f}, {.58f, .54f}, {.42f, .54f}}, gold, .01f);
        for (const auto& [x, colour] : {std::pair{.22f, red}, {.78f, green}}) {
            p.polygon({{x - .05f, .42f}, {x + .05f, .42f}, {x + .05f, .56f}, {x - .05f, .56f}}, cream, .01f).ellipse({x, .70f}, {.15f, .16f}, colour).capsule({x - .04f, .40f}, {x + .04f, .40f}, .025f, .025f, bark);
            p.dot({x - .05f, .64f}, {.03f, .04f}, cream);
        }
    });
}

} // namespace towerdefense::hudart
