// Prolog und Tutorial in der Straße „Am Milmesgrund“ (Plauen, heute). Der Held kommt vom Mittelaltermarkt, als am Ende der
// Straße ein Riss aufgeht. Sechs kurze Schritte, danach führt der Riss nach Adorf; dort beginnt das Spiel frisch (TravelRequest::fresh),
// nur die Erfahrung des Helden kommt mit. Jeder Schritt gilt als erledigt, sobald sein Ziel erreicht ist, auch nach dem Laden.
#pragma once

#include <fuhgame/hud/comfort.hpp>
#include <fuhgame/runtime/game_sounds.hpp>
#include <fuhgame/runtime/leaving.hpp>
#include "daycycle.hpp"
#include "held.hpp"
#include "loot.hpp"
#include "slots.hpp"
#include "story.hpp"
#include "texts.hpp"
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
    bool going = false;                 ///< Wilma steht am Riss und will hinüber
    int folk = -1;                      ///< welche Nachbarn gerade dastehen: 0 Nachmittag, 1 Nacht, 2 Morgen
    fuhgl::math::Vec3 start{};
    bool placed = false;
};

struct TutorialText { const char* picture; Word title, text; const char* target; };
inline const TutorialText& tutorialText(int step) {
    static const std::array<TutorialText, Tutorial::Count> texts{{
        {"hero", "tutorial.walk", "tutorial.walk.text", "zeiger-1"},
        {"chest", "tutorial.chest", "tutorial.chest.text", "zeiger-2"},
        {"archer", "tutorial.tower", "tutorial.tower.text", "zeiger-3"},
        {"palisade", "tutorial.wall", "tutorial.wall.text", "zeiger-4"},
        {"moon", "tutorial.night", "tutorial.night.text", ""},
        {"sword", "tutorial.fight", "tutorial.fight.text", ""},
        {"star", "tutorial.leave", "tutorial.leave.text", "zeiger-5"},
    }};
    return texts[std::size_t(std::clamp(step, 0, int(Tutorial::Count) - 1))];
}

namespace tutorialart {
using fuhgl::math::Vec3;
using Builder = fuhglgraphics::procedural::MeshBuilder;
constexpr int riftFrames = 24, arrowFrames = 12;

/// Riss in der Luft, 8 m hoch: glühender Rand, dahinter ein Strudel, Blitze am Rand, Risse im Asphalt, kreisende Brocken.
/// Funken, Nebel und Wirbel kommen als Partikel dazu (effects/riss*.vfx.json). Öffnung nach +Z und -Z.
constexpr Vec3 riftGlow{.50f, 1.f, .20f}, riftCore{.80f, 1.f, .62f}, riftBright{.55f, .20f, .72f}, riftViolet{.34f, .10f, .48f}, riftDeep{.16f, .04f, .26f};
/// Drei Modelle an einer Stelle, weil jedes anders leuchtet: dunkler Grund mit Brocken, giftgrünes Licht, violetter Strudel.
enum RiftPart { RiftBody, RiftLight, RiftVortex };
inline std::vector<fuhgl::render::MeshData> riftModel(RiftPart wanted) {
    std::vector<fuhgl::render::MeshData> frames;
    const Vec3 rock{.17f, .16f, .18f};
    constexpr float whole = 6.2831853f, middle = 4.1f;
    const auto chance = [](int n) { const float v = std::sin(float(n) * 127.1f) * 43758.547f; return v - std::floor(v); }; // 0..1, immer gleich
    for (int k = 0; k < riftFrames; ++k) {
        const float phase = whole * float(k) / float(riftFrames);
        std::array<Builder, 3> parts;
        constexpr int rows = 27;
        const auto bend = [&](float t) { return .34f * std::sin(7.f * t + .6f) + .12f * std::sin(17.f * t); };
        const auto wide = [&](int i, int side) { // halbe Breite: große Form, Zacken, Zittern
            const float t = float(i) / float(rows - 1), form = std::pow(std::max(0.f, std::sin(3.1415927f * t)), .8f);
            const float jag = .62f * (chance(i * 2 + side) - .42f) + .16f * std::sin(float(i) * 1.1f + float(side) * 2.f), shiver = .05f * std::sin(phase * 2.f + float(i) * 1.9f + float(side) * 2.f);
            return form * (1.45f + jag + shiver) + .02f;
        };
        struct Layer { float share; Vec3 colour; };
        const std::array<Layer, 6> layers{{{1.f, riftGlow}, {.93f, riftDeep}, {.70f, riftViolet}, {.46f, riftBright}, {.20f, riftGlow}, {.09f, riftCore}}};
        for (const float face : {-1.f, 1.f})
            for (std::size_t n = 0; n < layers.size(); ++n) {
                Builder& b = parts[n == 1 ? RiftBody : n == 2 || n == 3 ? RiftVortex : RiftLight];
                const float share = layers[n].share * (n > 1 ? 1.f + .10f * std::sin(phase + float(n) * 1.7f) : 1.f);
                const auto at = [&](int i, int side) {
                    const float t = float(i) / float(rows - 1), high = middle + (8.f * t - 4.f) * (.45f + .55f * share);
                    return Vec3{bend(t) + (side ? 1.f : -1.f) * wide(i, side) * share, high, face * (.02f + .02f * float(n))};
                };
                for (int i = 0; i + 1 < rows; ++i) b.quadOut(at(i, 0), at(i, 1), at(i + 1, 1), at(i + 1, 0), layers[n].colour, {0, middle, -face * 9.f});
                if (n != 2) continue;
                for (int arm = 0; arm < 3; ++arm) // Strudel: drei Arme, nach einem Drittel sieht alles wieder gleich aus
                    for (int i = 1; i < 12; ++i) {
                        const float r = float(i) / 12.f, a = whole * float(arm) / 3.f - phase / 3.f + 3.6f * (1.f - r), size = .05f + .10f * r;
                        const Vec3 p{.95f * r * std::cos(a) + bend(.5f + .3f * r * std::sin(a)), middle + 2.7f * r * std::sin(a), face * .13f};
                        b.quadOut(p + Vec3{-size, -size * .6f, 0}, p + Vec3{size, -size * .6f, 0}, p + Vec3{size, size * .6f, 0}, p + Vec3{-size, size * .6f, 0}, i % 3 ? riftBright : riftCore, {0, middle, -face * 9.f});
                    }
            }
        Builder& b = parts[RiftLight];
        for (int bolt = 0; bolt < 7; ++bolt) { // Blitze springen vom Rand weg, jeder nur kurz
            const int since = (k + riftFrames - bolt * riftFrames / 7) % riftFrames;
            if (since > 3) continue;
            const int side = bolt % 2, row = 4 + int(chance(bolt + 50) * float(rows - 8));
            const float t = float(row) / float(rows - 1), out = side ? 1.f : -1.f;
            Vec3 p{bend(t) + out * wide(row, side), .1f + 8.f * t, 0};
            for (int part = 0; part < 5; ++part) {
                const int seed = bolt * 31 + part * 7 + since * 3;
                const Vec3 next = p + Vec3{out * (.22f + .30f * chance(seed)), .75f * (chance(seed + 1) - .5f), .8f * (chance(seed + 2) - .5f)};
                b.cylinder(p, next, .06f - .009f * float(part), .05f - .009f * float(part), 4, part < 3 ? riftCore : riftGlow);
                p = next;
            }
        }
        for (int crack = 0; crack < 11; ++crack) { // der Boden reißt mit auf
            const float a = whole * (float(crack) + .6f * chance(crack + 200)) / 11.f;
            float width = .13f + .05f * std::sin(phase + float(crack));
            Vec3 p{.25f * std::cos(a), .24f, .15f * std::sin(a)};
            const int parts = 3 + int(chance(crack + 220) * 3.f);
            for (int part = 0; part < parts; ++part) {
                const float turn = a + 1.1f * (chance(crack * 9 + part) - .5f), far = .55f + .5f * chance(crack * 5 + part), thin = width * (1.f - float(part + 1) / float(parts));
                const Vec3 next{p.x + far * std::cos(turn), .24f, p.z + far * std::sin(turn)}, across{-std::sin(turn), 0, std::cos(turn)};
                b.quadOut(p - across * width, p + across * width, next + across * thin, next - across * thin, part ? riftGlow : riftCore, {0, -9.f, 0});
                p = next, width = thin;
            }
        }
        for (int i = 0; i < 12; ++i) { // Asphaltbrocken kreisen, unten glüht der Bruch
            const float a = phase / 12.f + whole * float(i) / 12.f, r = 2.9f + .5f * std::sin(3.f * a), y = 1.1f + 5.4f * std::pow(std::sin(.5f * a), 2.f);
            const float size = .11f + .10f * std::pow(std::sin(a * 3.f), 2.f);
            const Vec3 p{r * std::cos(a), y, .9f * std::sin(a)};
            parts[RiftBody].box(p, {size, size * .6f, size * .8f}, rock);
            b.box(p - Vec3{0, size * .62f, 0}, {size * .7f, .02f, size * .55f}, riftGlow);
        }
        frames.push_back(std::move(parts[wanted].data));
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
    struct RiftSwirl { float phase = 0.f; };
    struct Neighbour { double speed = 5.0; }; // Bilder je Sekunde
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

                const Story story = currentStory(registry);
                const int folk = later ? 2 : fighting ? 1 : 0;
                if (now.folk != folk && (folk == 0 ? told(story, "tutorial") : folk == 1 || told(story, "tutorial-end"))) { // wer draußen ist, solange kein Film läuft
                    now.folk = folk;
                    std::vector<entity::Entity> gone;
                    registry.each<Neighbour>([&](entity::Entity entity, const Neighbour&) { gone.push_back(entity); });
                    for (const auto entity : gone) registry.destroy(entity);
                    const auto stands = [&](const char* at, const char* model, double speed) {
                        const auto one = registry.create();
                        registry.emplace<Neighbour>(one, Neighbour{speed});
                        registry.emplace<runtime::Prop>(one, runtime::Prop{at, model});
                    };
                    if (folk == 0) stands("nachbarin", "jana", 5.0), stands("freundin", "elsbeth", 5.0), stands("zaun", "pfund-hammer", 17.0);
                    if (folk == 2) stands("abschied", "jana", 5.0);
                }
                registry.each<Neighbour>([&](entity::Entity entity, const Neighbour& who) {
                    if (auto* prop = registry.get<runtime::Prop>(entity)) prop->frame = std::size_t(now.time * who.speed) % 16;
                });
                if (now.step >= Tutorial::Fight && !now.opened && told(story, "tutorial-night")) { // der Riss ist offen; wie er aufbricht, zeigt der Film
                    now.opened = true;
                    const auto tear = registry.create();
                    registry.emplace<runtime::Prop>(tear, runtime::Prop{rift, rift});
                    for (const char* part : {"licht", "strudel"}) registry.emplace<runtime::Prop>(registry.create(), runtime::Prop{std::string(rift) + "#" + part, std::string(rift) + "-" + part});
                    registry.emplace<runtime::PickTarget>(tear, runtime::PickTarget{rift, 4.f, false});
                    runtime::Lamp glow;
                    glow.at = rift;
                    glow.height = 4.f;
                    glow.color[0] = .40f; glow.color[1] = 1.f; glow.color[2] = .30f;
                    glow.intensity = 30.f;
                    glow.radius = 26.f;
                    glow.nightOnly = false;
                    registry.emplace<runtime::Lamp>(tear, glow);
                    // Nebel und Funken bleiben, zwei Wirbel umkreisen den Riss und ziehen Spuren, ein Stoß zum Auftakt.
                    registry.emplace<runtime::LastingEffect>(tear, runtime::LastingEffect{rift, "riss", {}, false});
                    for (int i = 0; i < 2; ++i) {
                        const auto swirl = registry.create();
                        registry.emplace<runtime::LastingEffect>(swirl, runtime::LastingEffect{rift, i ? "riss-wirbel-violett" : "riss-wirbel", {}, false});
                        registry.emplace<RiftSwirl>(swirl, RiftSwirl{float(i) * 3.1415927f});
                    }
                }
                registry.each<RiftSwirl>([&](entity::Entity entity, RiftSwirl& swirl) {
                    const float a = float(now.time) * 2.1f + swirl.phase, up = .5f + .5f * std::sin(float(now.time) * .55f + swirl.phase);
                    if (auto* effect = registry.get<runtime::LastingEffect>(entity)) effect->offset = {(1.5f + 1.1f * std::sin(3.1415927f * up)) * std::cos(a), .6f + 6.8f * up, 1.5f * std::sin(a)};
                });
                registry.each<runtime::Lamp>([&](entity::Entity, runtime::Lamp& lamp) { // flackert wie ein Gewitter
                    if (lamp.at == rift) lamp.intensity = (clock.phase == Phase::Night ? .4f : 1.f) * (27.f + 5.f * float(std::sin(now.time * 9.0)) + 4.f * float(std::sin(now.time * 23.7)) + (hud::comfort().flashes && std::fmod(now.time, 2.7) < .09 ? 26.f : 0.f));
                });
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
                    if (prop.model.rfind(rift, 0) == 0) prop.frame = std::size_t(now.time * 14.0) % std::size_t(tutorialart::riftFrames);
                    if (prop.model == "zeiger") prop.frame = std::size_t(now.time * 14.0) % std::size_t(tutorialart::arrowFrames);
                });

                bool go = clock.pushed("tutorial-skip");
                std::vector<entity::Entity> reached;
                registry.each<HeroAtDoor>([&](entity::Entity entity, HeroAtDoor& at) {
                    if (at.door != rift) return;
                    reached.push_back(entity);
                    now.going = now.going || now.step == Tutorial::Leave;
                });
                for (const auto entity : reached) registry.destroy(entity);
                go = go || (now.going && told(story, "tutorial-go"));
                if (go && !now.leaving) {
                    now.leaving = true;
                    registry.emplace<runtime::TravelRequest>(registry.create(), runtime::TravelRequest{afterTutorial, "", true});
                }
                *registry.get<Tutorial>(state) = now;
            }};
}

} // namespace towerdefense
