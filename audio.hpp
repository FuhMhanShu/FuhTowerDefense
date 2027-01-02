// Klänge und Musik: hört dem Spiel zu und nennt der Engine den passenden Namen aus audio.json.
// Schüsse, Treffer, Tode, Schritte und Klicks erkennt die Engine selbst (docs/concepts/audio.md).
#pragma once

#include "growth.hpp"
#include "lairs.hpp"
#include "loot.hpp"
#include "texts.hpp"
#include "traps.hpp"
#include "walls.hpp"
#include "waves.hpp"

#include <fuhgame/runtime/game_sounds.hpp>
#include <fuhgame/runtime/hero.hpp>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace towerdefense {

/// Abschnitte der offenen Welt sind für die Engine Dungeons ohne Horde, klingen aber nach draußen.
inline bool underground(const std::string& level, bool dungeon) { return dungeon && !isLand(level); }

/// Was die Umgebung klingen lässt. Aus Ort, Tageszeit und Wetter wird ein Name wie „day-greiz“ oder „cave-alter-stollen“;
/// fehlt er in audio.json, sucht die Engine das kürzere „day“. Ein neuer Ort klingt also ohne Eintrag schon richtig.
inline std::string surroundingsOf(const std::string& level, bool dungeon, Phase phase, WeatherKind weather) {
    const bool wet = weather == WeatherKind::Rain || weather == WeatherKind::Thunder;
    const std::string kind = dungeon ? "cave" : wet ? "rain" : weather == WeatherKind::Fog ? "fog" : phase == Phase::Day ? "day" : phase == Phase::Dusk ? "dusk" : "night";
    return kind + '-' + level;
}

/// Spielt überlappende Stücke statt einer Schleife und streut einzelne ferne Geräusche ein, in wechselnden Abständen.
/// Eigener Zufall, damit ein Lauf mit denselben Eingaben gleich klingt.
struct Surroundings {
    static constexpr float every = 11.f;                     ///< Sekunden bis zum nächsten Stück: 14 s lang, 3 s Überblendung (tools/audio/aufnahmen.py)
    static constexpr float detailLeast = 9.f, detailMost = 26.f;
    std::string kind;
    float next = 0.f, detail = 12.f;                         ///< Sekunden bis zum nächsten Stück und bis zum nächsten Einzelgeräusch
    std::uint32_t dice = 20354u;

    float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return float(dice % 10000u) / 10000.f; }
    /// Namen, die in diesem Schritt erklingen: „ambience.…“ überall, „detail.…“ irgendwo ringsum.
    std::vector<std::string> step(const std::string& now, float seconds) {
        std::vector<std::string> names;
        if (now != kind) kind = now, next = 0.f; // das alte Stück blendet von selbst aus
        next -= seconds, detail -= seconds;
        if (next <= 0.f) names.push_back("ambience." + kind), next = every;
        if (detail <= 0.f) names.push_back("detail." + kind), detail = detailLeast + (detailMost - detailLeast) * roll();
        return names;
    }
};

/// Schritte nach Untergrund und Hiebe nach Waffe. Die Engine kennt nur „hero.step“ und „hero.strike“; beide sind in audio.json
/// absichtlich stumm, hier kommen die genaueren Namen.
struct HeroSound {
    static constexpr float stride = 1.3f;                    ///< Meter je Schritt, wie in der Engine
    float walked = 0.f, cooldown = 0.f;
    std::vector<std::string> step(bool placed, float nowWalked, float nowCooldown, const std::string& ground, const std::string& weapon) {
        std::vector<std::string> names;
        if (!placed) { walked = nowWalked; cooldown = 0.f; return names; }
        if (nowCooldown > cooldown + .05f) names.push_back("swing." + weapon);
        cooldown = nowCooldown;
        if (nowWalked < walked) walked = nowWalked;
        if (nowWalked - walked >= stride) names.push_back("step." + ground), walked = nowWalked;
        return names;
    }
};
inline std::string groundOf(bool dungeon, WeatherKind weather) { return dungeon ? "stone" : weather == WeatherKind::Rain || weather == WeatherKind::Thunder ? "wet" : "earth"; }
inline std::string weaponOf(const Growth& growth) {
    const auto& piece = growth.worn[WeaponGear];
    return piece ? gearKinds[std::size_t(piece.kind)].id : "sword";
}

/// Der letzte Stand; ein Klang entsteht aus dem Unterschied.
struct Heard {
    Clock clock;
    Growth growth;
    Lairs lairs;
    std::set<std::string> chests, gates;
    int arrived = 0, defeated = 0, kingPhase = 0, sieges = 0;
    bool king = false, map = false;
    const EnemyType* leader = &kingType;
    std::size_t held = 0, lost = 0; ///< Orte
    std::size_t plans = 0;
    Surroundings around;
    HeroSound hero;
};

inline Heard listen(const fuhgame::entity::Registry& registry) {
    using fuhgame::entity::Entity;
    Heard now;
    now.clock = currentClock(registry);
    now.growth = currentGrowth(registry);
    registry.each<Lairs>([&](Entity, const Lairs& lairs) { now.lairs = lairs; });
    registry.each<Loot>([&](Entity, const Loot& loot) { now.chests = loot.empty; });
    registry.each<Walls>([&](Entity, const Walls& walls) { now.gates = walls.open; });
    registry.each<Waves>([&](Entity, const Waves& waves) {
        now.arrived = waves.arrived;
        now.defeated = waves.defeated;
        now.king = waves.king >= 0.f;
        now.leader = waves.leader;
        now.kingPhase = waves.kingPhase;
        now.sieges = waves.sieges;
    });
    registry.each<Plans>([&](Entity, const Plans& plans) { now.plans = plans.found.size(); });
    registry.each<Journey>([&](Entity, const Journey& journey) { now.map = journey.open; now.held = journey.held.size(); now.lost = journey.lost.size(); });
    return now;
}

inline std::string trackOf(const fuhgame::entity::Registry& registry, const Heard& now) {
    if (onLand(registry)) return "tag";
    if (currentLevel(registry).dungeon) return "gruft";
    if (now.king) return "koenig";
    if (const int at = placeOf(currentLevel(registry).id); now.clock.phase == Phase::Night && at >= 0 && !places[std::size_t(at)].music.empty()) return places[std::size_t(at)].music;
    return now.clock.phase == Phase::Day ? "tag" : now.clock.phase == Phase::Dusk ? "daemmerung" : "nacht";
}

/// Nach Mauern, Fallen und Kisten, vor dem Bauplatz-System: Das räumt die Zahlungen weg.
inline fuhgame::project::NativeSystem soundSystem() {
    using namespace fuhgame;
    return {{"tower-defense.sounds", entity::Phase::Fixed, 0, {entity::ComponentAccess::write<Heard>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Heard>([&](entity::Entity entity, Heard&) { state = entity; found = true; });
                Heard now = listen(registry);
                if (!found) { // was beim Laden schon so war, macht kein Geräusch
                    state = registry.create();
                    registry.emplace<Heard>(state, now);
                    registry.emplace<runtime::Music>(state, runtime::Music{trackOf(registry, now)});
                    return;
                }
                const Heard before = *registry.get<Heard>(state);
                std::vector<runtime::PlaySound> sounds;
                const auto play = [&](std::string name, std::string at = {}) { sounds.push_back({std::move(name), std::move(at), {}}); };

                // Zahlungen: gebaut, gespannt, gelernt oder abgelehnt.
                registry.each<runtime::Spent>([&](entity::Entity, const runtime::Spent& spent) {
                    if (!spent.paid) play("ui.denied");
                    else if (isSection(spent.id))
                        registry.each<Walls>([&](entity::Entity, const Walls& walls) { play(std::string("build.") + stageOf(spent.id, walls.stage.at(spent.id)).model, spent.id); });
                    else if (trapKind(spent.id)) play("build.trap", spent.id);
                    else if (spent.id == "skill") play("hero.learned");
                });
                for (const auto& chest : now.chests) if (!before.chests.count(chest)) play("chest.open", chest);
                for (const auto& gate : now.gates) if (!before.gates.count(gate)) play("gate.open", gate);
                for (const auto& gate : before.gates) if (!now.gates.count(gate)) play("gate.close", gate);
                for (std::size_t i = 0; i < now.lairs.places.size(); ++i) {
                    const std::string at = "lair-" + std::to_string(i + 1);
                    if (now.lairs.places[i].awake && !before.lairs.places[i].awake) play("lair.wake", at);
                    if (now.lairs.places[i].looted && !before.lairs.places[i].looted) play("chest.open", at);
                }

                // Der Held
                const auto& grown = now.growth;
                if (grown.level() > before.growth.level()) play("hero.level");
                else if (grown.message != before.growth.message && says(grown.message, "gear.found")) play("gear.found");
                if (grown.calling != before.growth.calling) play("hero.level");
                else if (grown.learned != before.growth.learned) play("hero.learned");
                if (now.plans > before.plans) play("gear.found"), play("hero.learned");
                const auto worn = [](const Growth& growth) { std::string all; for (const auto& piece : growth.worn) all += gearName(piece) + std::to_string(gearWorth(piece)) + ' '; return all; };
                if (worn(grown) != worn(before.growth)) play("gear.worn");

                // Uhr, Horde, Betriebsart
                if (now.clock.phase != before.clock.phase && now.clock.phase != Phase::Night) play(now.clock.phase == Phase::Dusk ? "time.dusk" : "time.morning");
                const bool foggy = !currentLevel(registry).dungeon && currentWeather(now.clock) == WeatherKind::Fog;
                if (foggy && currentWeather(before.clock) != WeatherKind::Fog) play("weather.fog");
                if (now.clock.build != before.clock.build) play("ui.mode");
                if (now.held > before.held) play("journey.held");
                if (now.lost > before.lost) play("journey.lost");
                else if (now.map && !before.map) play("journey.map");
                if (now.arrived > before.arrived) play("base.hit", "base");
                if (now.defeated > before.defeated) play("coins");
                if (now.sieges > before.sieges) play("siege.comes", "zombie-spawn");
                if (now.king && !before.king) play(std::string(now.leader->id) + ".comes");
                else if (now.king && now.kingPhase > before.kingPhase) play(std::string(now.leader->id) + ".rage");

                // Fähigkeiten, die eine Weile wirken: Auftakt und Ausklang; ihre Schläge melden sich selbst als hit.hero-…
                for (std::size_t i = 0; i < heroAbilities; ++i) {
                    const bool on = grown.active[i] > 0.f, was = before.growth.active[i] > 0.f;
                    if (on && !was && (i == BladeStorm || i == Thunder)) play(std::string("skill.") + abilityKinds[i].id);
                    if (!on && was && i != Whirl && i != Bolt && i != Flask && i != Net) play("skill.fades");
                }

                // Wilmas Schritte und Hiebe, dann die Umgebung
                now.around = before.around, now.hero = before.hero;
                const auto level = currentLevel(registry);
                const bool below = underground(level.id, level.dungeon);
                const WeatherKind weather = below ? WeatherKind::Sunny : currentWeather(now.clock);
                std::optional<fuhgl::math::Vec3> feet;
                registry.each<runtime::Hero>([&](entity::Entity, const runtime::Hero& hero) {
                    if (hero.placed && !now.clock.build) feet = hero.feet;
                    for (auto& name : now.hero.step(hero.placed && hero.health > 0.f, hero.walked, hero.cooldown, groundOf(below, weather), weaponOf(grown))) sounds.push_back({std::move(name), {}, hero.feet});
                });
                for (auto& name : now.around.step(surroundingsOf(level.id, below, now.clock.phase, weather), float(step.seconds))) {
                    std::optional<fuhgl::math::Vec3> at;
                    if (feet && name.rfind("detail.", 0) == 0) { // irgendwo ringsum, damit man hinhört
                        const float angle = 6.2832f * now.around.roll();
                        at = fuhgl::math::Vec3{feet->x + 26.f * std::cos(angle), feet->y + 3.f, feet->z + 26.f * std::sin(angle)};
                    }
                    sounds.push_back({std::move(name), {}, at});
                }

                for (auto& sound : sounds) registry.emplace<runtime::PlaySound>(registry.create(), std::move(sound));
                registry.get<runtime::Music>(state)->track = trackOf(registry, now);
                *registry.get<Heard>(state) = now;
            }};
}

} // namespace towerdefense
