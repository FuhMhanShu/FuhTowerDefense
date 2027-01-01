// QE-16: Was das Spiel den Quests der Engine anbietet. Die Quests selbst stehen als Graphen in quests/*.json und lassen sich im Editor
// bearbeiten (Reiter „Quests“, „Graph öffnen“). Übersicht: docs/concepts/quests.md.
#pragma once

#include "daycycle.hpp"
#include "growth.hpp"
#include "texts.hpp"
#include "waves.hpp"

#include <fuhgame/runtime/quest_action_host.hpp>

#include <algorithm>
#include <string>

namespace towerdefense {

namespace questnames {
constexpr const char* morning = "native.tower-defense.morning";     ///< eine Nacht ist überstanden
constexpr const char* dusk = "native.tower-defense.dusk";           ///< die Nacht beginnt
constexpr const char* reinforce = "native.tower-defense.wave-add";  ///< so viele Zombies kommen zusätzlich, heute oder in der nächsten Nacht
constexpr const char* heal = "native.tower-defense.lives-add";      ///< der Ort bekommt Leben zurück
constexpr const char* note = "native.tower-defense.note";           ///< kurze Meldung ohne Gespräch
constexpr int mostExtra = 40;
} // namespace questnames

struct QuestNews {
    std::string told;            ///< Ort und Nacht des letzten gemeldeten Morgens
    Phase phase = Phase::Day;
    std::string note;            ///< Textschlüssel der laufenden Meldung
    double left = 0.0;           ///< Sekunden, die sie noch steht
};
inline Json writeKept(const QuestNews& news) { Json out = jsonObject(); out.obj["told"] = json(news.told); return out; }
inline void readKept(const Json& from, QuestNews& news) { if (from.contains("told")) news.told = from.at("told").asString(); }

/// Meldet Morgen und Dämmerung. Der Morgen wartet, bis Geschichte, Karte und Belohnung zu sind, dann stört das Gespräch niemanden.
inline fuhgame::project::NativeSystem questSystem() {
    using namespace fuhgame;
    return {{"tower-defense.quests", entity::Phase::Fixed, 4, {entity::ComponentAccess::write<QuestNews>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<QuestNews>([&](entity::Entity entity, QuestNews&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    auto begin = kept<QuestNews>(registry, "quests");
                    begin.phase = currentClock(registry).phase;
                    registry.emplace<QuestNews>(state, std::move(begin));
                }
                QuestNews news = *registry.get<QuestNews>(state);
                news.left = std::max(0.0, news.left - step.seconds);
                const auto clock = currentClock(registry);
                const auto level = currentLevel(registry);
                const bool storm = endlessGame(registry);
                const auto report = [&](const char* id, project::QuestEventPayload payload) {
                    payload["level"] = json(level.id);
                    payload["storm"].type = Json::Type::Bool, payload["storm"].boolean = storm;
                    registry.emplace<runtime::QuestEventRequest>(registry.create(), runtime::QuestEventRequest{id, 1, std::move(payload)});
                };
                Waves waves;
                registry.each<Waves>([&](entity::Entity, const Waves& value) { waves = value; });
                if (!level.dungeon && !onTutorial(registry)) {
                    const std::string night = level.id + "-" + std::to_string(waves.nights);
                    const bool busy = storyOpen(registry) || !currentStory(registry).scene.empty() || mapOpen(registry) || endlessOpen(registry) || clock.reading;
                    if (waves.nights > 0 && news.told != night && clock.phase == Phase::Day && !busy && !waves.fallen) {
                        news.told = night;
                        report(questnames::morning, {{"day", json(clock.day)}});
                    }
                    if (clock.phase == Phase::Dusk && news.phase == Phase::Day) {
                        Json called;
                        called.type = Json::Type::Bool, called.boolean = clock.called;
                        report(questnames::dusk, {{"day", json(clock.day)}, {"early", called}});
                    }
                }
                news.phase = clock.phase;
                *registry.get<QuestNews>(state) = std::move(news);
            }};
}

inline void registerQuests(fuhgame::project::NativeModule& module) {
    using namespace fuhgame;
    using Kind = project::QuestValueKind;
    const auto done = project::ActionResult{project::ActionOutcome::Applied, {}};
    const auto refused = [](const char* why) { return project::ActionResult{project::ActionOutcome::Rejected, why}; };
    module.questEvents.push_back({questnames::morning, 1, {{"level", Kind::String}, {"day", Kind::Integer}, {"storm", Kind::Boolean}}});
    module.questEvents.push_back({questnames::dusk, 1, {{"level", Kind::String}, {"day", Kind::Integer}, {"storm", Kind::Boolean}, {"early", Kind::Boolean}}});
    // Ändert Wellen nur, wo es welche gibt: nicht unterwegs, nicht unter der Erde, nicht in einem gefallenen Ort.
    const auto changeWaves = [done, refused](entity::Registry& registry, const auto& change) {
        bool there = false;
        registry.each<Waves>([&](entity::Entity, Waves& waves) { if (!waves.fallen) change(waves), there = true; });
        return there && !currentLevel(registry).dungeon ? done : refused("No place is defended here"); // Protokoll
    };
    module.actions.push_back({{questnames::reinforce, 1, {{"count", Kind::Integer}}}, [=](entity::Registry& registry, const project::ActionArguments& arguments) {
        const int count = int(arguments.at("count").number);
        if (count < 1 || count > questnames::mostExtra || currentLevel(registry).dungeon) return refused("No horde comes here"); // Protokoll
        return changeWaves(registry, [&](Waves& waves) { waves.extra = std::min(waves.extra + count, questnames::mostExtra); });
    }});
    module.actions.push_back({{questnames::heal, 1, {{"count", Kind::Integer}}}, [=](entity::Registry& registry, const project::ActionArguments& arguments) {
        const int count = int(arguments.at("count").number);
        if (count < 1 || currentLevel(registry).dungeon) return refused("No place to heal"); // Protokoll
        return changeWaves(registry, [&](Waves& waves) { waves.lives = std::max(waves.lives, std::min(waves.lives + count, placeLives)); });
    }});
    module.actions.push_back({{questnames::note, 1, {{"text", Kind::String}}}, [=](entity::Registry& registry, const project::ActionArguments& arguments) {
        registry.each<QuestNews>([&](entity::Entity, QuestNews& news) { news.note = arguments.at("text").str, news.left = 7.0; });
        return done;
    }});
}

/// Die Meldung, was heute Nacht zusätzlich kommt, und das Tagebuch. Gespräche zeichnet die Engine.
inline void questHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    if (currentLevel(registry).dungeon || onTutorial(registry)) return;
    registry.each<QuestNews>([&](fuhgame::entity::Entity, const QuestNews& news) { if (news.left > 0.0) hud.notes.push_back(tr(news.note)); });
    const auto clock = currentClock(registry);
    if (clock.phase != Phase::Day) return;
    registry.each<Waves>([&](fuhgame::entity::Entity, const Waves& waves) { if (waves.extra > 0) hud.notes.push_back(trn("quest.more-tonight", waves.extra)); });
    bool diary = false;
    registry.each<fuhgame::runtime::QuestView>([&](fuhgame::entity::Entity, const fuhgame::runtime::QuestView& view) { diary = diary || (view.quests && !view.quests->journal().empty()); });
    if (diary && !hud.board) hud.corner.push_back({"quest.journal", "chronicle", tr("quest.journal")});
}

} // namespace towerdefense
