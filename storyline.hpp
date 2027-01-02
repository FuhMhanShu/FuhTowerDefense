// Die Geschichte im Spiel (Zustand und Regeln: story.hpp): Gespräche nebenher, Bildtafeln, die Nacht der Glocke, das Läuten,
// der Moosmann mit seinen Baumstümpfen, das Finale mit der Wahl und der Abspann.
#pragma once

#include "held.hpp"
#include "lairs.hpp"
#include "powers.hpp"
#include "story.hpp"
#include "texts.hpp"
#include "tutorial.hpp"
#include "waves.hpp"

#include <fuhgame/runtime/cinematic.hpp>
#include <fuhgame/hud/game_hud.hpp>
#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/game_sounds.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace towerdefense {

/// Vor den Wellen (die räumen die Besiegten weg) und nach der Uhr, die die Knöpfe sammelt.
inline fuhgame::project::NativeSystem storySystem() {
    using namespace fuhgame;
    using fuhgl::math::Vec3;
    struct StoryProps {};
    return {{"tower-defense.story", entity::Phase::Fixed, -1, {entity::ComponentAccess::write<Story>(), entity::ComponentAccess::write<Clock>(), entity::ComponentAccess::write<Waves>(), entity::ComponentAccess::write<Journey>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                if (endlessGame(registry)) return; // dort wird nichts erzählt und nichts verraten
                entity::Entity state{};
                bool found = false;
                registry.each<Story>([&](entity::Entity entity, Story&) { state = entity; found = true; });
                const auto level = currentLevel(registry);
                const bool tutorial = onTutorial(registry);
                const auto marked = [&](const Story& story) { return story.stumps.count(level.id) > 0; };
                if (!found) {
                    state = registry.create();
                    Story begin = kept<Story>(registry, "story");
                    if (!level.dungeon && !tutorial && placeOf(level.id) >= 0) {
                        registry.emplace<StoryProps>(state, StoryProps{});
                        registry.emplace<runtime::Prop>(state, runtime::Prop{stump, "stumpf", marked(begin) ? std::size_t(1) : std::size_t(0)});
                        registry.emplace<runtime::PickTarget>(state, runtime::PickTarget{stump, 1.8f, false});
                    }
                    registry.emplace<Story>(state, std::move(begin));
                    return;
                }
                Story now = *registry.get<Story>(state);
                const Clock clock = currentClock(registry);
                const Journey journey = currentJourney(registry);
                const float seconds = float(step.seconds);
                const auto sound = [&](std::string name) { registry.emplace<runtime::PlaySound>(registry.create(), runtime::PlaySound{std::move(name), {}, {}}); };
                Waves waves;
                registry.each<Waves>([&](entity::Entity, const Waves& value) { waves = value; });
                Vec3 base{};
                registry.each<runtime::Lookout>([&](entity::Entity, const runtime::Lookout& lookout) { base = lookout.point.value_or(base); });
                const bool day = clock.phase == Phase::Day || (level.dungeon && !tutorial), night = !level.dungeon && clock.phase == Phase::Night;
                const auto wave = [&](Vec3 at, float radius, float damage, float push, const char* impact) {
                    runtime::Blast blow;
                    blow.point = at;
                    blow.radius = radius;
                    blow.damage = damage;
                    blow.push = push;
                    blow.impact = impact;
                    return blow;
                };
                const auto send = [&](runtime::Blast blow) { registry.emplace<runtime::Blast>(registry.create(), std::move(blow)); };

                // Der Baumstumpf: Wilma schlägt drei Kreuze hinein.
                std::vector<entity::Entity> reached;
                registry.each<HeroAtDoor>([&](entity::Entity entity, HeroAtDoor& at) { if (at.door == stump) reached.push_back(entity); });
                for (const auto entity : reached) {
                    registry.destroy(entity);
                    if (now.stumps.insert(level.id).second) {
                        sound("moss.mark");
                        if (int(now.stumps.size()) == stumpsWanted) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{"game.skillpoints", 2.0});
                    }
                }
                if (auto* prop = registry.get<runtime::Prop>(state)) {
                    prop->frame = marked(now) ? 1 : 0;
                    Vec3 there{};
                    if (night && marked(now) && (now.vines -= seconds) <= 0.f) { // Ranken halten fest, wer am Stumpf vorbei will
                        now.vines = 1.5f;
                        runtime::Blast hold = wave(there, vineRadius, 0.f, 0.f, "");
                        hold.at = stump;
                        hold.point.reset();
                        hold.slow = vineSlow;
                        hold.slowSeconds = 1.8f;
                        send(std::move(hold));
                    }
                }
                const bool great = night && (journey.calling || (finaleHere(registry) && clock.day == lastDay() && !journey.held.count(level.id)));
                if (great && now.befriended() && waves.alive() > 0 && (now.grasp -= seconds) <= 0.f) { // versprochen ist versprochen
                    now.grasp = vineEvery;
                    runtime::Blast hold = wave(base, 1000.f, 0.f, 0.f, "");
                    hold.slow = .9f;
                    hold.slowSeconds = vineSeconds;
                    send(std::move(hold));
                    now.shout = tr("story.moss-shout");
                    now.shouting = 5.f;
                    sound("moss.vines");
                }

                // Die Glocke läuten: einmal je Nacht. In ihrer eigenen Nacht klingt sie, sobald der König da ist oder der Ort zu fallen droht.
                const std::string tonight = level.id + "-" + std::to_string(clock.day);
                bool ring = false;
                if (journey.calling && night && now.rung.empty() && waves.left == 0 && waves.king >= 0.f && waves.time - waves.begun > arrivalAt(clock.day, waveSize(clock.day) - 1) + 14.0) ring = true;
                if (journey.calling && night && now.rung.empty() && waves.lives <= placeLives * 2 / 5) ring = true;
                if (journey.bell && night && !journey.calling && now.rung != tonight && clock.pushed("bell")) ring = true;
                if (ring) {
                    now.rung = tonight;
                    now.strokes = journey.calling ? 1 : bellStrokes;
                    now.beat = 0.f;
                    if (journey.calling) now.shout = tr("story.bell-shout"), now.shouting = 6.f;
                }
                if (now.strokes > 0 && (now.beat -= seconds) <= 0.f) {
                    --now.strokes;
                    now.beat = bellBeat;
                    now.swinging = 5.f;
                    sound("bell.ring");
                    send(wave(base, 1000.f, journey.calling ? 999.f : bellDamage * waves.tough, bellPush, "bell-wave"));
                    if (journey.calling) { // alle fallen um, nur er dreht sich um und geht
                        if (waves.king >= 0.f) registry.emplace<runtime::DespawnRequest>(registry.create(), runtime::DespawnRequest{enemyName(*waves.leader, waves.kingNumber)});
                        registry.each<Waves>([&](entity::Entity, Waves& value) {
                            value.left = 0;
                            if (value.king < 0.f) return;
                            value.king = -1.f;
                            ++value.defeated;
                        });
                    }
                }
                if (journey.calling && now.nights >= 0 && waves.nights > now.nights) { // überstanden
                    now.nights = -1;
                    now.rung.clear();
                    registry.each<Journey>([&](entity::Entity, Journey& value) { value.calling = false; value.bell = true; });
                    registry.emplace<runtime::Prop>(registry.create(), runtime::Prop{"glocke", "glocke"});
                    *registry.get<Story>(state) = std::move(now);
                    return;
                }
                if (journey.bell && !tutorial && !level.dungeon && (level.id == foundry || finaleHere(registry))) {
                    bool hangs = false;
                    registry.each<runtime::Prop>([&](entity::Entity, const runtime::Prop& prop) { hangs = hangs || prop.at == "glocke"; });
                    if (!hangs) registry.emplace<runtime::Prop>(registry.create(), runtime::Prop{"glocke", "glocke"});
                }

                registry.each<runtime::Prop>([&](entity::Entity, runtime::Prop& prop) { // sie schwingt, solange sie läutet, und pendelt aus
                    if (prop.at == "glocke") prop.frame = now.swinging > 0.f ? std::size_t(now.swinging * 6.f) % 8 : 0;
                });
                now.swinging = std::max(0.f, now.swinging - seconds);

                // Was gilt gerade, welche Szene ist dran?
                StoryMoment moment;
                moment.level = level.id;
                moment.tutorial = tutorial;
                registry.each<Tutorial>([&](entity::Entity, const Tutorial& value) { moment.tutorialEnd = value.step == Tutorial::Leave; moment.tutorialGo = value.going; });
                moment.tutorialNight = tutorial && clock.phase == Phase::Night;
                moment.day = day;
                moment.cellar = level.dungeon && !onLand(registry);
                moment.held = !level.dungeon && journey.held.count(level.id) > 0;
                moment.bell = journey.bell;
                moment.dayNumber = clock.day;
                moment.road = !moment.cellar && !tutorial && level.id != foundry;
                moment.places = int(journey.held.size());
                moment.lastDay = !level.dungeon && clock.day == lastDay(); // welche Orte dazu etwas sagen, steht bei der Szene ("place")
                moment.lastNight = night && !tutorial && !journey.calling && clock.day == lastDay();
                registry.each<Lairs>([&](entity::Entity, const Lairs& lairs) { moment.looted = level.dungeon && lairs.places.back().looted; });
                if (finaleHere(registry) && waves.king >= 0.f && waves.crown > 1.f) moment.king = waves.kingPhase;

                now.shouting = std::max(0.f, now.shouting - seconds);
                if (now.shouting <= 0.f) now.shout.clear();
                const auto start = [&](const Scene& scene) {
                    now.seen.insert(scene.id);
                    if (!scene.part.empty() && now.parts.insert(scene.part).second) sound("story.part");
                    now.scene = scene.id;
                    now.line = 0;
                    now.shown = 0.0;
                    if (!scene.picture.empty()) sound("story.board");
                    if (!scene.film.empty()) registry.emplace<runtime::PlayCinematic>(registry.create(), runtime::PlayCinematic{scene.film});
                };
                const Scene* scene = sceneNamed(now.scene);
                bool danger = false; // solange Wächter kämpfen, redet niemand dazwischen
                registry.each<Lairs>([&](entity::Entity, const Lairs& lairs) { for (const auto& place : lairs.places) danger = danger || !place.alive.empty(); });
                if (!scene && !now.choosing && !now.credits && !now.chronicle && !journey.open && !danger)
                    if (const Scene* next = nextScene(moment, now)) {
                        if (next->when.rfind("king-", 0) == 0) { // mitten im Kampf: nur ein Zuruf
                            now.seen.insert(next->id);
                            const auto& line = next->lines.front();
                            now.shout = (line.who >= 0 ? people[std::size_t(line.who)].name.str() + ": " : std::string()) + line.text.str();
                            now.shouting = 7.f;
                        } else start(*next);
                        scene = sceneNamed(now.scene);
                    }
                if (scene && !day && scene->picture.empty() && scene->film.empty()) scene = nullptr, now.scene.clear(); // die Nacht unterbricht jedes Gespräch
                std::vector<entity::Entity> over; // ein Film ist vorbei, ob gesehen, übersprungen oder nicht gefunden
                registry.each<runtime::CinematicEnded>([&](entity::Entity entity, const runtime::CinematicEnded& ended) {
                    over.push_back(entity);
                    if (scene && scene->film == ended.cinematic) now.scene.clear();
                });
                for (const auto entity : over) registry.destroy(entity);
                if (scene && !scene->film.empty()) scene = nullptr; // die Engine führt Regie
                else if (scene && (journey.open || now.chronicle) && scene->picture.empty()) scene = nullptr; // über Karte und Chronik wartet das Gespräch
                else if (scene) {
                    now.shown += step.seconds;
                    const bool board = !scene->picture.empty(), last = now.line + 1 >= int(scene->lines.size());
                    const bool skip = clock.pushed("story-skip"), next = clock.pushed("story-next") || (!board && now.shown >= lineSeconds(scene->lines[std::size_t(now.line)].text));
                    if (skip || (next && last)) {
                        now.scene.clear();
                        now.choosing = scene->choice;
                    } else if (next) ++now.line, now.shown = 0.0;
                } else if (now.choosing) {
                    for (const char* ending : {"release", "horn"})
                        if (clock.pushed(std::string("ending-") + ending)) now.ending = ending, now.choosing = false;
                } else if (now.credits) {
                    if (clock.pushed("story-on") || clock.pushed("story-end")) now.credits = false, now.done = true;
                    if (clock.pushed("story-end")) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{"game.journey", 1.0}); // Regel "win"
                }
                if (day && !tutorial && now.scene.empty() && !nextScene(moment, now)) { // auch nach dem Laden mitten in Wahl oder Epilog
                    const bool chosen = !now.ending.empty();
                    if (!chosen) for (const auto& each : scenes) now.choosing = now.choosing || (each.choice && moment.held && each.place == level.id && now.seen.count(each.id));
                    else if (!now.done) now.credits = true, now.choosing = false;
                }
                if (clock.pushed("chronicle") && !tutorial && !level.dungeon && (!storyBoard(now) || now.chronicle)) {
                    now.chronicle = !now.chronicle;
                    registry.each<Journey>([&](entity::Entity, Journey& value) { value.open = false; });
                } else if (now.chronicle && clock.pushed("map")) now.chronicle = false; // journeymap.hpp öffnet sie wieder

                // Marga gießt: Die größte Horde kommt noch einmal nach Adorf.
                if (clock.pushed("cast") && level.id == foundry && moment.held && now.complete() && !journey.bell && !journey.calling && clock.phase == Phase::Day && !storyBoard(now)) {
                    now.scene.clear();
                    now.nights = waves.nights;
                    now.rung.clear();
                    now.grasp = 25.f;
                    nightPlace = bellNight; // die Wellen lesen es noch in diesem Schritt
                    registry.each<Journey>([&](entity::Entity, Journey& value) { value.calling = true; value.open = false; });
                    registry.each<Waves>([&](entity::Entity, Waves& value) { value.day = 0; value.lives = std::max(value.lives, placeLives); });
                    registry.each<Clock>([&](entity::Entity, Clock& value) { value.phase = Phase::Dusk; value.time = 0.0; });
                }
                *registry.get<Story>(state) = std::move(now);
            }};
}

/// Gespräch unter der Uhr, Bildtafel, Wahl, Chronik oder Abspann.
inline void storyHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    using namespace fuhgame::hud;
    if (endlessGame(registry)) return;
    const Story now = currentStory(registry);
    const Journey journey = currentJourney(registry);
    const Clock clock = currentClock(registry);
    const auto level = currentLevel(registry);
    if (!now.shout.empty()) hud.notes.push_back(now.shout);
    const bool night = clock.phase == Phase::Night && !level.dungeon;
    if (journey.bell && night) {
        const std::string tonight = level.id + "-" + std::to_string(clock.day);
        HudButton bell{"bell", "bell", tr(now.rung == tonight ? "story.bell-rests" : "story.bell-ring"), ""};
        bell.enabled = now.rung != tonight;
        bell.chosen = bell.enabled;
        hud.corner.push_back(std::move(bell));
    }
    if (level.id == foundry && journey.held.count(foundry) && now.complete() && !journey.bell && !journey.calling && clock.phase == Phase::Day) {
        HudButton cast{"cast", "bell", tr("story.bell-cast")};
        cast.chosen = true;
        hud.corner.push_back(std::move(cast));
    }
    const auto speaker = [](const StoryLine& line) { return line.who >= 0 ? people[std::size_t(line.who)] : Person{"", {}, "chronicle"}; };
    const Scene* scene = now.chronicle ? nullptr : sceneNamed(now.scene);
    if (scene && !scene->film.empty()) scene = nullptr; // Untertitel zeigt die Engine
    if (hud.board && !storyBoard(now)) { // die Reisekarte kennt den Weg zur Chronik
        if (!journey.forced && hud.board->buttons.size() < 4)
            hud.board->buttons.insert(hud.board->buttons.end() - (hud.board->buttons.empty() ? 0 : 1), HudButton{"chronicle", "chronicle", tr("story.chronicle")});
        return;
    }
    if (scene && scene->picture.empty()) {
        const auto& line = scene->lines[std::size_t(now.line)];
        const Person who = speaker(line);
        HudDialog talk{who.picture, who.name, line.text, {{"story-next", "talk", tr("story.next"), "C"}}}; // unten über den Karten, das Spiel geht weiter
        if (!onTutorial(registry)) talk.options.push_back({"story-skip", "close", tr("story.skip")}); // dort überspringt ein Knopf schon alles
        talk.row = true;
        talk.step = now.line + 1;
        talk.steps = int(scene->lines.size());
        hud.dialog = std::move(talk);
        return;
    }
    if (!storyBoard(now)) return;
    HudBoard board;
    if (scene) {
        const auto& line = scene->lines[std::size_t(now.line)];
        const Person who = speaker(line);
        board.title = scene->title;
        board.picture = scene->picture;
        std::vector<int> cast; // wer hier spricht, steht unten im Bild
        for (const auto& each : scene->lines) if (each.who >= 0 && std::find(cast.begin(), cast.end(), each.who) == cast.end()) cast.push_back(each.who);
        for (std::size_t i = 0; i < cast.size(); ++i) {
            const auto& person = people[std::size_t(cast[i])];
            HudBoard::Mark mark;
            mark.button = {"story-next", person.picture, person.name};
            mark.button.chosen = cast[i] == line.who;
            mark.button.tint = mark.button.chosen ? fuhgl::math::Vec3{1.f, .78f, .28f} : fuhgl::math::Vec3{.78f, .74f, .66f};
            mark.x = (float(i) + .5f) / float(cast.size()) - .06f;
            mark.y = .90f;
            board.marks.push_back(std::move(mark));
        }
        board.info = HudInfo{who.picture, who.name.empty() ? tr("story.teller") : who.name.str(), line.text, float(now.line + 1) / float(scene->lines.size()), std::to_string(now.line + 1) + " / " + std::to_string(scene->lines.size())};
        board.buttons = {{"story-next", "talk", tr("story.next"), "C"}, {"story-skip", "close", tr("story.skip")}};
        board.buttons.front().chosen = true;
    } else if (now.choosing) {
        board.title = tr("story.oath");
        board.picture = "tafel-wahl";
        board.info = HudInfo{"hero", tr("story.decides"), tr("story.oath-text"), -1.f, ""};
        board.details = {tr("story.oath-places", {{"count", journey.held.size()}}), tr("story.oath-anselm"), tr("story.oath-veit")};
        if (now.befriended()) board.details.push_back(tr("story.oath-moss"));
        board.buttons = {{"ending-release", "face-dead", tr("story.release")}, {"ending-horn", "horn", tr("story.horn")}};
    } else if (now.credits) {
        board.title = tr("story.end");
        board.picture = "tafel-epilog";
        for (std::size_t i = 0; i < storyCredits.size(); ++i) board.labels.push_back({storyCredits[i], .5f, .14f + .72f * float(i) / float(std::max<std::size_t>(1, storyCredits.size() - 1)), i ? 17.f : 34.f});
        board.info = HudInfo{"hero", now.ending == "horn" ? tr("story.vogt") : std::string("Wilma"), tr("story.end-text"), -1.f, ""};
        board.buttons = {{"story-on", "map", tr("story.go-on")}, {"story-end", "star", tr("story.finish")}};
        board.buttons.front().chosen = true;
    } else {
        board.title = tr("story.chronicle");
        board.picture = "tafel-chronik";
        for (std::size_t i = 0; i < bellParts.size(); ++i) {
            const auto& part = bellParts[i];
            const bool here = now.parts.count(part.id) > 0;
            HudBoard::Mark mark;
            mark.button = {std::string("part-") + part.id, std::string("part-") + part.id, part.name};
            mark.button.tint = here ? fuhgl::math::Vec3{1.f, .78f, .28f} : fuhgl::math::Vec3{.70f, .67f, .60f};
            mark.text = here ? tr("story.part-found") : places[std::size_t(std::max(0, placeOf(part.place)))].name;
            mark.x = .12f + .19f * float(i % 3) + (i > 2 ? .10f : 0.f);
            mark.y = i > 2 ? .66f : .30f;
            board.marks.push_back(std::move(mark));
        }
        HudBoard::Mark moss;
        moss.button = {"part-moss", "face-moss", tr("story.moss")};
        moss.button.tint = now.befriended() ? fuhgl::math::Vec3{.45f, .76f, .34f} : fuhgl::math::Vec3{.70f, .67f, .60f};
        moss.text = tr("story.stumps", {{"count", std::min<std::size_t>(now.stumps.size(), stumpsWanted)}, {"all", stumpsWanted}});
        moss.x = .74f;
        moss.y = .48f;
        board.marks.push_back(std::move(moss));
        board.info = HudInfo{journey.bell ? "bell" : "chronicle", tr(journey.bell ? "story.bell-holy" : "story.bell"), storyGoal(now, journey), float(now.parts.size()) / float(bellParts.size()),
                             tr("story.parts", {{"count", now.parts.size()}, {"all", bellParts.size()}})};
        board.details = {tr(now.befriended() ? "story.moss-friend" : "story.moss-task"), tr("story.moss-vines")};
        board.buttons = {{"map", "map", tr("story.to-map"), "M"}, {"chronicle", "close", tr("common.close")}};
    }
    hud.board = std::move(board);
}

/// Protokoll (NativeModule::readout), nicht für den Spieler.
/// Für Protokoll und Tests.
inline std::string storyText(const fuhgame::entity::Registry& registry) {
    const Story now = currentStory(registry);
    const Journey journey = currentJourney(registry);
    std::string text = "Teile " + std::to_string(now.parts.size()) + "/5, Stümpfe " + std::to_string(now.stumps.size());
    if (journey.calling) text += ", Nacht der Glocke";
    if (journey.bell) text += ", Glocke gegossen";
    if (!now.scene.empty()) text += ", Szene " + now.scene;
    if (now.choosing) text += ", Wahl";
    if (now.credits) text += ", Abspann";
    if (now.chronicle) text += ", Chronik";
    if (!now.ending.empty()) text += ", Ende " + now.ending;
    return now.parts.empty() && now.stumps.empty() && now.scene.empty() && !now.chronicle ? std::string() : "Geschichte: " + text;
}

} // namespace towerdefense
