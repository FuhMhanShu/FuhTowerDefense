// Prolog und Tutorial in der Straße „Am Milmesgrund“ (Plauen, heute). Der Held kommt vom Mittelaltermarkt, als am Ende der
// Straße ein Riss aufgeht. Sechs kurze Schritte, danach führt der Riss nach Adorf; dort beginnt das Spiel frisch (TravelRequest::fresh),
// nur die Erfahrung des Helden kommt mit. Jeder Schritt gilt als erledigt, sobald sein Ziel erreicht ist, auch nach dem Laden.
#pragma once

#include "daycycle.hpp"
#include "held.hpp"
#include "loot.hpp"
#include "slots.hpp"
#include "walls.hpp"

#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

constexpr const char* afterTutorial = "adorf";
constexpr const char* rift = "riss"; ///< Platzierung des Risses, zugleich Modellname

struct Tutorial {
    enum Step { Walk, Chest, Tower, Wall, Night, Fight, Leave, Count };
    int step = Walk;
    double time = 0.0;
    bool leaving = false, opened = false;
    fuhgl::math::Vec3 start{};
    bool placed = false;
};

struct TutorialText { const char *picture, *title, *text, *target; };
inline const TutorialText& tutorialText(int step) {
    static const std::array<TutorialText, Tutorial::Count> texts{{
        {"hero", "Zurück vom Mittelaltermarkt", "Klicke auf die Straße, dann läuft dein Held dorthin. Kamera: W A S D schieben, Mausrad zoomen.", "zeiger-1"},
        {"chest", "Die Marktkiste", "Neben dem Wohnmobil steht noch die Kiste vom Markt. Klicke sie an, dein Held holt Gold und Holz heraus.", "zeiger-2"},
        {"archer", "Ein Riss in der Luft!", "Unten in der Straße leuchtet es giftgrün, und etwas stöhnt. Klicke auf den Bauplatz und baue die Armbrust.", "zeiger-3"},
        {"palisade", "Straße sperren", "Klicke auf die Absperrung und baue einen Zaun. Untote schlagen ihn ein oder suchen einen Umweg, beides kostet sie Zeit.", "zeiger-4"},
        {"moon", "Bereit?", "Hier hast du alle Zeit der Welt. Starte die Nacht mit N oder dem Knopf oben rechts.", ""},
        {"sword", "Sie kommen!", "Dein Turm schießt von allein. Schalte mit H auf den Held um und klicke einen Untoten an, dann hilft er mit.", ""},
        {"star", "Straße gerettet!", "Der Riss steht noch offen, dahinter liegt ein Vogtland aus alter Zeit. Klicke auf den Riss und schicke deinen Helden hindurch.", "zeiger-5"},
    }};
    return texts[std::size_t(std::clamp(step, 0, int(Tutorial::Count) - 1))];
}

namespace tutorialart {
using fuhgl::math::Vec3;
using Builder = fuhglgraphics::procedural::MeshBuilder;
constexpr int riftFrames = 12, arrowFrames = 12;

/// Gezackter Spalt, 8 m hoch: dunkle Mitte, glühender Rand, Splitter. Öffnung nach +Z und -Z.
inline std::vector<fuhgl::render::MeshData> riftModel() {
    std::vector<fuhgl::render::MeshData> frames;
    const Vec3 glow{.50f, 1.f, .20f}, deep{.10f, .03f, .16f}, violet{.34f, .10f, .48f};
    for (int k = 0; k < riftFrames; ++k) {
        const float phase = 6.2831853f * float(k) / float(riftFrames);
        Builder b;
        constexpr int rows = 13;
        const auto edge = [&](int i, float side, float more) {
            const float t = float(i) / float(rows - 1), wide = std::sin(3.1415927f * t) * 1.9f;
            const float jag = (i % 2 ? .42f : -.30f) * (.7f + .3f * std::sin(2.6f * float(i) + side)) + .07f * std::sin(phase + float(i) * 1.9f + side);
            return Vec3{side * (std::max(.02f, wide + (t > .01f && t < .99f ? 1.5f * jag : 0.f)) + more) + .25f * std::sin(1.3f * float(i)), .1f + 8.f * t, 0};
        };
        // Von außen nach innen heller, jede Lage etwas schmaler und davor.
        const std::array<std::pair<float, Vec3>, 5> layers{{{1.f, glow}, {.86f, deep}, {.62f, violet * .6f}, {.38f, violet * 1.3f}, {.14f, Vec3{.80f, 1.f, .62f}}}};
        for (const float face : {-1.f, 1.f})
            for (std::size_t n = 0; n < layers.size(); ++n) {
                const float share = layers[n].first * (1.f + (n > 1 ? .10f * std::sin(phase + float(n) * 1.7f) : 0.f));
                const Vec3 out{0, 0, face * (.03f + .03f * float(n))};
                const auto at = [&](int i, float side) {
                    const Vec3 a = edge(i, -1, 0), b = edge(i, 1, 0), m = (a + b) * .5f, p = side < 0 ? a : b;
                    return Vec3{m.x + (p.x - m.x) * share, 4.1f + (p.y - 4.1f) * (.5f + .5f * share), 0} + out;
                };
                for (int i = 0; i + 1 < rows; ++i) b.quadOut(at(i, -1), at(i, 1), at(i + 1, 1), at(i + 1, -1), layers[n].second, {0, 4.f, -face * 9.f});
            }
        for (int i = 0; i < 10; ++i) { // Splitter kreisen
            const float a = phase + .628f * float(i), r = 2.6f + .5f * std::sin(2.f * float(i)), y = .6f + .75f * float(i) + .12f * std::sin(phase * 2.f + float(i));
            b.box({r * std::cos(a), y, .7f * std::sin(a)}, {.05f + .03f * float(i % 3), .09f, .05f}, i % 2 ? glow : violet);
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

/// Hüpfender Pfeil über dem nächsten Ziel.
inline std::vector<fuhgl::render::MeshData> arrowModel() {
    std::vector<fuhgl::render::MeshData> frames;
    const Vec3 glow{1.f, .78f, .15f}, dark{.62f, .30f, .06f};
    for (int k = 0; k < arrowFrames; ++k) {
        const float phase = 6.2831853f * float(k) / float(arrowFrames), y = .6f + .35f * std::fabs(std::sin(phase * .5f));
        Builder b;
        b.cylinder({0, y, 0}, {0, y + .95f, 0}, .02f, .62f, 8, glow);
        b.cylinder({0, y + .95f, 0}, {0, y + 1.02f, 0}, .62f, .62f, 8, dark);
        b.cylinder({0, y + 1.02f, 0}, {0, y + 1.75f, 0}, .24f, .24f, 8, glow);
        frames.push_back(std::move(b.data));
    }
    return frames;
}
} // namespace tutorialart

/// Führt durch die Schritte; steht vor dem Bauplatz-System, das Klicks entfernt.
inline fuhgame::project::NativeSystem tutorialSystem() {
    using namespace fuhgame;
    struct Pointer { std::string at; };
    return {{"tower-defense.tutorial", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Tutorial>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                if (!onTutorial(registry)) return;
                entity::Entity state{}, pointer{};
                bool found = false, pointing = false;
                registry.each<Tutorial>([&](entity::Entity entity, Tutorial&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Tutorial>(state, Tutorial{});
                    return;
                }
                Tutorial now = *registry.get<Tutorial>(state);
                now.time += step.seconds;
                const Clock clock = currentClock(registry);
                Loot loot;
                Walls walls;
                BuildSelection towers;
                registry.each<Loot>([&](entity::Entity, const Loot& value) { loot = value; });
                registry.each<Walls>([&](entity::Entity, const Walls& value) { walls = value; });
                registry.each<BuildSelection>([&](entity::Entity, const BuildSelection& value) { towers = value; });
                bool walked = false;
                registry.each<runtime::Hero>([&](entity::Entity, const runtime::Hero& hero) {
                    if (!hero.placed) return;
                    if (!now.placed) now.start = hero.feet, now.placed = true;
                    walked = std::hypot(hero.feet.x - now.start.x, hero.feet.z - now.start.z) > 5.f;
                });
                const bool later = clock.day > 1, fighting = clock.phase != Phase::Day;
                const bool chest = later || !loot.empty.empty(), tower = later || !towers.built.empty();
                const bool wall = later || std::any_of(walls.stage.begin(), walls.stage.end(), [](const auto& one) { return one.second > 0; });
                const std::array<bool, Tutorial::Leave> done{walked || chest || tower, chest || tower, tower, wall || fighting, fighting || later, later};
                while (now.step < Tutorial::Leave && done[std::size_t(now.step)]) ++now.step;

                if (now.step >= Tutorial::Tower && !now.opened) { // der Riss geht auf
                    now.opened = true;
                    const auto tear = registry.create();
                    registry.emplace<runtime::Prop>(tear, runtime::Prop{rift, rift});
                    registry.emplace<runtime::PickTarget>(tear, runtime::PickTarget{rift, 4.f, false});
                    runtime::Lamp glow;
                    glow.at = rift;
                    glow.height = 4.f;
                    glow.color[0] = .40f; glow.color[1] = 1.f; glow.color[2] = .30f;
                    glow.intensity = 30.f;
                    glow.radius = 26.f;
                    glow.nightOnly = false;
                    registry.emplace<runtime::Lamp>(tear, glow);
                }
                registry.each<Pointer>([&](entity::Entity entity, Pointer& value) { pointer = entity; pointing = value.at == tutorialText(now.step).target; });
                if (!pointing) {
                    std::vector<entity::Entity> old;
                    registry.each<Pointer>([&](entity::Entity entity, Pointer&) { old.push_back(entity); });
                    for (const auto entity : old) registry.destroy(entity);
                    const std::string at = tutorialText(now.step).target;
                    pointer = registry.create();
                    registry.emplace<Pointer>(pointer, Pointer{at});
                    if (!at.empty()) registry.emplace<runtime::Prop>(pointer, runtime::Prop{at, "zeiger"});
                }
                registry.each<runtime::Prop>([&](entity::Entity, runtime::Prop& prop) {
                    if (prop.model == rift) prop.frame = std::size_t(now.time * 10.0) % std::size_t(tutorialart::riftFrames);
                    if (prop.model == "zeiger") prop.frame = std::size_t(now.time * 14.0) % std::size_t(tutorialart::arrowFrames);
                });

                bool go = clock.pushed("tutorial-skip");
                std::vector<entity::Entity> reached;
                registry.each<HeroAtDoor>([&](entity::Entity entity, HeroAtDoor& at) {
                    if (at.door != rift) return;
                    reached.push_back(entity);
                    go = go || now.step == Tutorial::Leave;
                });
                for (const auto entity : reached) registry.destroy(entity);
                if (go && !now.leaving) {
                    now.leaving = true;
                    registry.emplace<runtime::TravelRequest>(registry.create(), runtime::TravelRequest{afterTutorial, "", true});
                }
                *registry.get<Tutorial>(state) = now;
            }};
}

} // namespace towerdefense
