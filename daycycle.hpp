// M1.8: Tag -> Dämmerung -> Nacht. Die Nacht endet, wenn die Welle vorbei ist.
#pragma once

#include "endlesskept.hpp"
#include "enemies.hpp"
#include "journey.hpp"
#include "story.hpp"
#include "sky.hpp"

#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/quest_action_host.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgame/runtime/strategy_view.hpp>

#include <algorithm>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace towerdefense {

struct Clock {
    int day = 1;
    Phase phase = Phase::Day;
    double time = 0.0; // seit Beginn der Phase
    int preview = -1;  // mit V gewähltes Wetter, -1 = nach Plan
    float hour = 7.f;  // gezeigte Uhrzeit
    int gateOrders = 0; // wie oft T gedrückt wurde, ausgeführt in walls.hpp
    int towerOrders = 0; // ebenso B: Turmart wechseln, slots.hpp
    int skillOrders = 0, learnOrders = 0; // ebenso K und L: Skillbaum, skills.hpp
    bool build = true; // Betriebsart: Bauen oder Held (hud.hpp)
    bool called = false; // die Nacht wurde mit N früh gerufen, als noch mehr als der halbe Tag übrig war
    bool reading = false; // Inventar oder Aspekte offen: am Tag steht die Zeit (growth.hpp)
    std::vector<std::string> pressed; // Knöpfe der Anzeige in diesem Schritt, ohne "hud."
    bool pushed(const std::string& id) const { return std::find(pressed.begin(), pressed.end(), id) != pressed.end(); }
};

inline Json writeKept(const Clock& clock) {
    Json out = jsonObject();
    out.obj["day"] = json(clock.day);
    out.obj["phase"] = json(double(clock.phase));
    out.obj["time"] = json(clock.time);
    out.obj["preview"] = json(clock.preview);
    out.obj["hour"] = json(clock.hour);
    return out;
}
inline void readKept(const Json& from, Clock& clock) {
    readNumber(from, "day", clock.day);
    int phase = 0;
    readNumber(from, "phase", phase);
    clock.phase = Phase(std::clamp(phase, 0, 2));
    readNumber(from, "time", clock.time);
    readNumber(from, "preview", clock.preview);
    readNumber(from, "hour", clock.hour);
}

inline Clock currentClock(const fuhgame::entity::Registry& registry) {
    Clock clock;
    registry.each<Clock>([&](fuhgame::entity::Entity, const Clock& value) { clock = value; });
    return clock;
}

/// Jemand wartet auf eine Antwort (Quests, quests.hpp).
inline bool questTalk(const fuhgame::entity::Registry& registry) {
    bool talking = false;
    registry.each<fuhgame::runtime::QuestView>([&](fuhgame::entity::Entity, const fuhgame::runtime::QuestView& view) {
        if (view.quests) for (const auto& offer : view.quests->offers()) talking = talking || offer.audience != "external";
    });
    return talking;
}

/// In einem Dungeon gibt es nur den Helden.
inline bool heroMode(const fuhgame::entity::Registry& registry) { return currentLevel(registry).dungeon || !currentClock(registry).build; }

/// Beim Bauen eine freie Kamera, mit Wilma bleibt sie immer bei ihr und weicht Häusern aus.
inline fuhgame::project::NativeSystem cameraSystem() {
    using namespace fuhgame;
    return {{"tower-defense.camera", entity::Phase::Fixed, 5, {entity::ComponentAccess::write<runtime::StrategyView>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                const bool follow = heroMode(registry);
                registry.each<runtime::StrategyView>([&](entity::Entity, runtime::StrategyView& view) { view.follow = follow; });
            }};
}

inline bool startsWith(const std::string& id, std::initializer_list<const char*> parts) {
    return std::any_of(parts.begin(), parts.end(), [&](const char* part) { return id.rfind(part, 0) == 0; });
}
inline bool isBuildPlace(const std::string& id) { return startsWith(id, {"tower-slot-", "wall-", "gate-", "ditch-", "boulder-", "barrel-", "beam-"}); }
inline bool isHeroPlace(const std::string& id) { return startsWith(id, {"chest-", "lair-", "gruft", "treppe", "riss", "stumpf"}); }

inline int weatherPlace = -1; ///< Ort des laufenden Levels, entscheidet über Nebelnächte

inline WeatherKind currentWeather(const Clock& clock) {
    return clock.preview >= 0 ? WeatherKind(clock.preview) : plannedWeather(clock.day, clock.phase, clock.time, weatherPlace);
}

inline fuhgame::project::NativeSystem daySystem() {
    using namespace fuhgame;
    return {{"tower-defense.day", entity::Phase::Fixed, -2, {entity::ComponentAccess::write<Clock>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Clock>([&](entity::Entity entity, Clock&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    Clock begin = kept<Clock>(registry, "clock");
                    if (currentLevel(registry).at == "zombie-spawn") begin.build = false; // zu Fuß gekommen: Die Kamera bleibt bei Wilma
                    const Weather look = weatherLook(currentWeather(begin));
                    runtime::Daylight sky;
                    if (begin.time > 0.0) sky.clouds = look.clouds, sky.rain = look.rain, sky.storm = look.storm, sky.fog = look.fog;
                    registry.emplace<Clock>(state, begin);
                    registry.emplace<runtime::Daylight>(state, sky);
                }
                Clock clock = *registry.get<Clock>(state);
                const bool resting = heldHere(registry), reading = endlessOpen(registry) || mapOpen(registry) || storyOpen(registry) || onTheWay(registry) || questTalk(registry) || clock.reading;
                if (!(clock.phase == Phase::Day && (resting || reading))) clock.time += step.seconds; // über der Karte und in Sicherheit steht die Zeit

                // Taste N: „Nacht jetzt starten“, V: Wetter durchschalten, T: Tore, B: Turmart, K und L: Skillbaum.
                std::vector<entity::Entity> done;
                bool startNow = false;
                clock.pressed.clear();
                registry.each<runtime::Command>([&](entity::Entity entity, runtime::Command& command) {
                    const auto is = [&](const char* key, const char* button) { return command.name == key || command.name == button; };
                    startNow = startNow || is("key.n", "hud.night");
                    clock.gateOrders += is("key.t", "hud.gates");
                    if (is("key.b", "hud.mode-build") && !clock.build) clock.build = true; // sonst nächste Turmart
                    else clock.towerOrders += command.name == "key.b";
                    if (is("key.h", "hud.mode-hero")) clock.build = false;
                    clock.skillOrders += command.name == "key.k" && clock.build && !currentLevel(registry).dungeon; // beim Helden: sein Können, growth.hpp
                    if (command.name == "key.k" && (!clock.build || currentLevel(registry).dungeon)) clock.pressed.push_back("hero-skills");
                    for (const auto& [key, button] : {std::pair{"key.i", "gear"}, {"key.f", "whirl"}, {"key.x", "bladestorm"}, {"key.q", "ability-Q"}, {"key.j", "ability-J"}, {"key.g", "cry"}, {"key.p", "circle"},
                                                     {"key.r", "place-turn"}, {"key.u", "ability-U"}, {"key.o", "ability-O"}, {"key.m", "map"}, {"key.y", "power"}, {"key.z", "power"}, {"key.c", "story-next"}})
                        if (command.name == key) clock.pressed.push_back(button);
                    if (command.name == "key.i") clock.build = false;
                    if (command.name.size() == 5 && command.name.rfind("key.", 0) == 0 && command.name[4] >= '1' && command.name[4] <= '6' && !questTalk(registry)) clock.pressed.push_back(std::string("slot-") + command.name[4]);
                    if (command.name.rfind("hud.", 0) == 0) clock.pressed.push_back(command.name.substr(4));
                    clock.learnOrders += command.name == "key.l";
                    if (command.name == "key.v") clock.preview = clock.preview + 1 < weatherCount ? clock.preview + 1 : -1;
                    done.push_back(entity);
                });
                for (const auto entity : done) registry.destroy(entity);
                // Ein Klick auf Bauplatz oder Kiste wechselt von selbst; beim Steuern des Helden sind Bauplätze nicht im Weg.
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked& picked) {
                    if (isBuildPlace(picked.id)) clock.build = true;
                    else if (isHeroPlace(picked.id)) clock.build = false;
                });
                const bool marked = currentStory(registry).stumps.count(currentLevel(registry).id) > 0;
                registry.each<runtime::PickTarget>([&](entity::Entity, runtime::PickTarget& target) {
                    target.active = target.id == stump ? !marked : clock.build || !isBuildPlace(target.id); // ein gezeichneter Stumpf braucht keinen Klick mehr
                });

                tutorialNights = onTutorial(registry);
                if (!currentLevel(registry).dungeon) {
                    nightPlace = currentLevel(registry).id;
                    weatherPlace = tutorialNights ? -1 : placeOf(currentLevel(registry).id);
                    registry.each<Journey>([&](entity::Entity, const Journey& journey) { if (journey.calling) nightPlace = bellNight; });
                }
                if (tutorialNights) { // schönes Wetter; der Tag wartet, bis der Spieler so weit ist
                    clock.preview = int(WeatherKind::Sunny);
                    if (clock.phase == Phase::Day) clock.time = std::min(clock.time, daySeconds * .35);
                    startNow = startNow && clock.day == 1; // eine Nacht genügt
                }
                startNow = startNow && !resting && !reading;
                if (clock.phase == Phase::Day && (startNow || clock.time >= daySeconds))
                    clock.called = startNow && clock.time < .5 * daySeconds, clock.phase = Phase::Dusk, clock.time = 0.0;
                else if (clock.phase == Phase::Dusk && clock.time >= duskSeconds)
                    clock.phase = Phase::Night, clock.time = 0.0;

                auto& light = registry.get<runtime::Daylight>(state)->level;
                const float target = clock.phase == Phase::Day ? 1.f : clock.phase == Phase::Dusk ? (tutorialNights ? 0.f : 0.45f) : 0.f; // im Prolog ist es schon dunkel, wenn der Riss aufbricht
                const float change = float(step.seconds) / 4.f; // fließender Wechsel
                light += std::clamp(target - light, -change, change);
                auto& sky = *registry.get<runtime::Daylight>(state);
                clock.hour = nextHour(clock.hour, hourAt(clock.phase, clock.time), float(step.seconds));
                sky.hour = clock.hour;
                const Weather goal = weatherLook(currentWeather(clock));
                const float drift = float(step.seconds) / 8.f; // Wolken ziehen langsam auf
                sky.clouds += std::clamp(goal.clouds - sky.clouds, -drift, drift);
                sky.rain += std::clamp(goal.rain - sky.rain, -drift, drift);
                sky.storm += std::clamp(goal.storm - sky.storm, -drift, drift);
                sky.fog += std::clamp(goal.fog * (clock.phase == Phase::Day ? 0.6f : 1.f) - sky.fog, -drift, drift);
                *registry.get<Clock>(state) = clock;
            }};
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
inline std::string clockText(const fuhgame::entity::Registry& registry) {
    const Clock clock = currentClock(registry);
    const std::string when = std::to_string(clock.day) + " (" + std::to_string(int(clock.hour) % 24) + " Uhr, " +
                             (clock.phase == Phase::Night && currentWeather(clock) == WeatherKind::Sunny
                                  ? "klar" : weatherLook(currentWeather(clock)).name) + ")";
    if (onLand(registry)) return "Unterwegs im Vogtland, die Zeit steht. M: Karte";
    if (const int way = wayOf(currentLevel(registry).id); way >= 0) return std::string(ways[std::size_t(way)].name) + ", die Zeit steht";
    if (currentLevel(registry).dungeon)
        return std::string(cellars[std::size_t(std::max(0, cellarOf(currentLevel(registry).id)))].name) + ", Tag " + when + ", Dämmerung in " + std::to_string(int(std::max(0.0, daySeconds - clock.time))) + " s";
    if (clock.phase == Phase::Day) return "Tag " + when + " N: Nacht V: Wetter M: Karte";
    return (clock.phase == Phase::Dusk ? "Dämmerung, Tag " : "Nacht ") + when;
}

} // namespace towerdefense
