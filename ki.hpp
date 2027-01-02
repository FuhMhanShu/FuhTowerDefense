// KI-Spieler für Testläufe: spielt einen Ort bis zum Ende und drückt dafür dieselben Knöpfe und klickt dieselben Plätze wie ein Mensch.
// Er entscheidet nur nach dem, was auch die Anzeige zeigt, und schummelt nicht: Preise, Wartezeiten und Regeln gelten für ihn genauso.
// Nur an, wenn VOGT_KI gesetzt ist (docs/concepts/ki-spieler.md, tools/ki_spieler.py).
#pragma once

#include "aspects.hpp"
#include "endless.hpp"
#include "growth.hpp"
#include "hud.hpp"
#include "story.hpp"

#include <fuhgame/runtime/pickup.hpp>
#include <fuhgame/runtime/quest_action_host.hpp>
#include <fuhgame/runtime/quest_screen.hpp>

#include <cmath>
#include <deque>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace towerdefense::ki {

/// So gut spielt er. `pause`: Sekunden zwischen zwei Handgriffen.
struct Profile {
    const char* id;
    float pause;
    int chests;          ///< so viele Kisten am Tag
    bool upgradesEarly;  ///< sonst erst, wenn alle fünf Plätze stehen
    bool learns, fights, mixes, weighs; ///< Können lernen; Wilma kämpfen lassen; Turmarten mischen; Kraft, Zweig und Angriff mit Bedacht wählen
    int walls, traps;    ///< so viele Abschnitte und Fallen will er haben
    int powerAt;         ///< Superkraft erst ab so vielen Untoten
    float powerDelay;    ///< Sekunden, bis er merkt, dass die Wut voll ist
    bool callsNight;     ///< ruft die Nacht, wenn nichts mehr zu tun ist
};
inline constexpr Profile profiles[] = {
    {"anfaenger", 3.5f, 1, false, false, false, false, false, 0, 0, 1, 12.f, false},
    {"normal", 1.4f, 3, false, true, true, true, false, 5, 2, 5, 2.f, true},
    {"profi", .6f, 3, true, true, true, true, true, 5, 6, 8, .5f, true}};
inline const Profile* profileNamed(const std::string& id) {
    for (const auto& profile : profiles) if (id == profile.id) return &profile;
    return nullptr;
}

/// Ein Kauf: diese Handgriffe der Reihe nach, zusammen ein Ziel.
struct Goal { std::string id; std::vector<std::string> steps; };

/// Nutzen eines Turms je Sekunde, grob wie ihn ein erfahrener Spieler schätzt: Fläche zählt gegen Gruppen, Bremsen hilft allen anderen.
/// Alle Magietürme (`mages`, dieser eingerechnet) teilen sich das Mana: Was nachwächst, begrenzt ihre Schüsse.
inline float worth(int type, int level, int path, int mages = 1) {
    const auto& values = levelOf(type, level, path);
    const float fed = values.mana > 0.f ? std::min(1.f, manaPerSecond * values.interval / (values.mana * float(std::max(1, mages)))) : 1.f;
    return fed * damagePerSecond(values) * (1.f + .55f * values.splash + .25f * float(values.pierce)) * (values.range / 22.f) + 9.f * values.slow + 3.f * values.fireSeconds;
}

/// Was er als Nächstes am liebsten hätte, das Beste zuerst. Reine Rechnung, damit Tests sie prüfen können.
inline std::vector<Goal> towerGoals(const Profile& profile, const std::map<std::string, Tower>& built, const Plans& plans, const std::vector<int>& taste) {
    struct Wish { Goal goal; float value; };
    std::vector<Wish> wishes;
    for (int i = 0; i < towerSlots; ++i) {
        const std::string slot = "tower-slot-" + std::to_string(i + 1);
        const auto found = built.find(slot);
        if (found == built.end()) {
            int type = taste[std::size_t(i) % taste.size()];
            float value = 1000.f - float(i);
            wishes.push_back({{slot + "+", {"@" + slot, "tower-" + std::to_string(type)}}, value});
            continue;
        }
        const Tower& tower = found->second;
        const int next = tower.level + 1;
        if (next >= topLevel(tower.type)) continue;
        int path = tower.path;
        std::string button = "upgrade";
        if (next == towerLevels) {
            path = -1;
            for (int way = 0; way < 2; ++way)
                if (plans.has(towerTypes[std::size_t(tower.type)].paths[std::size_t(way)].id) && (path < 0 || worth(tower.type, next, way) > worth(tower.type, next, path))) path = way;
            if (path < 0) continue; // der Bauplan fehlt noch
            button += "-" + std::to_string(path);
        }
        const float value = 100.f - 10.f * float(next) - float(i); // gleichmäßig ausbauen: gemessen besser als nach Schaden je Goldstück, das überschätzte die Magie
        if (!profile.upgradesEarly && int(built.size()) < towerSlots) continue;
        wishes.push_back({{slot + "^" + std::to_string(next), {"@" + slot, button}}, value});
    }
    std::stable_sort(wishes.begin(), wishes.end(), [](const Wish& a, const Wish& b) { return a.value > b.value; });
    std::vector<Goal> goals;
    for (auto& wish : wishes) goals.push_back(std::move(wish.goal));
    return goals;
}

struct Player {
    const Profile* profile = nullptr;
    std::mt19937 dice;
    std::vector<int> taste;
    std::deque<std::string> hands; ///< was er gleich drückt: „@id“ ein Klick auf einen Platz, „>id“ auf einen Untoten, sonst ein Knopf
    double time = 0.0, next = 0.0;
    // Ein Kauf läuft: Danach vergleicht er, ob sich etwas getan hat.
    std::string trying, before;
    std::map<std::string, double> later;   ///< nicht bezahlbar: nicht vor dieser Zeit noch einmal
    int day = 0;
    bool looted = false, learned = false, skilled = false;
    double lootSince = 0.0, rageSince = -1.0, trapAt = 0.0, orderAt = 0.0, doneAt = -1.0;
    // Messwerte der laufenden Nacht und des Tages davor.
    int clicks = 0, bought = 0, refused = 0, falls = 0, powers = 0, lives = -1, defeated = 0;
    double idle = 0.0;
    double dusk = 0.0, stuck = 0.0; ///< Beginn der Nacht, nächste Meldung, falls sie nicht endet
    bool lying = false, night = false, finished = false;
};

inline Player& player() { static Player one; return one; }
inline bool active() { return player().profile != nullptr; }
inline bool finished() { return active() && player().finished; }

/// Aus der Umgebung: VOGT_KI=normal, VOGT_KI_SAAT=7. false: unbekannter Name.
inline bool start(const char* name, const char* seed) {
    if (!name || !*name) return true;
    Player& one = player();
    one = {};
    one.profile = profileNamed(name);
    if (!one.profile) return false;
    one.dice.seed(seed ? unsigned(std::strtoul(seed, nullptr, 10)) : 1u);
    if (one.profile->mixes) one.taste = {0, 1, 2, 0, 1};
    else one.taste = {int(one.dice() % 2u)}; // er mag eine Art und bleibt dabei
    return true;
}

inline constexpr double longNight = 400.0; ///< keine Nacht dauert so lange, wenn alle Untoten ankommen können

/// Woran er merkt, dass ein Kauf geklappt hat.
inline std::string standing(const fuhgame::entity::Registry& registry) {
    std::string text;
    for (const auto& [slot, tower] : hudState<BuildSelection>(registry).built) text += slot + ":" + std::to_string(tower.type) + "/" + std::to_string(tower.level) + " ";
    for (const auto& [id, stage] : hudState<Walls>(registry).stage) text += std::to_string(stage);
    for (const auto& id : hudState<Traps>(registry).armed) text += " " + id;
    return text;
}

inline void report(const char* kind, const fuhgame::entity::Registry& registry, Player& one, const std::string& more) {
    const auto waves = hudState<Waves>(registry);
    const auto towers = hudState<BuildSelection>(registry);
    const auto walls = hudState<Walls>(registry);
    int sections = 0;
    for (const auto& [id, stage] : walls.stage) sections += stage > 0;
    std::cout << kind << " {\"ort\":\"" << currentLevel(registry).id << "\",\"profil\":\"" << one.profile->id << "\",\"tag\":" << one.day << ",\"leben\":" << waves.lives
              << ",\"verloren\":" << std::max(0, one.lives - waves.lives) << ",\"besiegt\":" << waves.defeated - one.defeated << ",\"tuerme\":\"";
    bool first = true;
    for (const auto& [slot, tower] : towers.built) std::cout << (first ? "" : " ") << towerTypes[std::size_t(tower.type)].id << tower.level + 1, first = false;
    std::cout << "\",\"mauern\":" << sections << ",\"klicks\":" << one.clicks << ",\"gekauft\":" << one.bought << ",\"zu_teuer\":" << one.refused << ",\"leerlauf\":" << int(one.idle)
              << ",\"wilma_faellt\":" << one.falls << ",\"kraefte\":" << one.powers << ",\"stufe\":" << currentGrowth(registry).level() << more << "}" << std::endl;
}

/// Ein Kauf, der gerade nicht geht, kommt später wieder dran. true: Er hat etwas vor.
inline bool buy(Player& one, const std::vector<Goal>& goals, const std::string& now) {
    for (const auto& goal : goals) {
        if (const auto wait = one.later.find(goal.id); wait != one.later.end() && wait->second > one.time) {
            if (goal.id.rfind("tower", 0) == 0) return false; // er spart auf das Beste
            continue;
        }
        one.hands.assign(goal.steps.begin(), goal.steps.end());
        one.trying = goal.id;
        one.before = now;
        return true;
    }
    return false;
}

/// Der nächste Plan. Nur, wenn die Hände frei sind.
inline void decide(const fuhgame::entity::Registry& registry, Player& one) {
    using namespace fuhgame;
    const Profile& profile = *one.profile;
    const Clock clock = currentClock(registry);
    const Story story = currentStory(registry);
    const auto press = [&](std::initializer_list<const char*> steps) { one.hands.assign(steps.begin(), steps.end()); };
    // Was den Weg versperrt: Tafeln, Gespräche, offene Fenster.
    if (story.choosing) return press({"ending-release"});
    if (story.credits) return press({"story-end"});
    if (storyOpen(registry)) return press({story.scene.empty() ? "chronicle" : "story-skip"});
    if (questTalk(registry)) {
        std::string answer = "quest.next";
        registry.each<runtime::QuestView>([&](entity::Entity, const runtime::QuestView& view) {
            if (view.quests) for (const auto& offer : view.quests->offers())
                if (offer.audience == "player" && !offer.options.empty()) answer = "quest." + offer.options.back().id; // er bleibt am Ort, also lieber nein
        });
        one.hands.assign(1, answer);
        return;
    }
    if (mapOpen(registry)) return press({"map"});
    if (clock.reading) return press({hudState<Growth>(registry).bag.empty() ? "hero-skills" : "gear"});

    const auto hero = hudState<runtime::Hero>(registry);
    const auto growth = currentGrowth(registry);
    const bool alive = hero.health > 0.f, day = clock.phase == Phase::Day;
    std::vector<runtime::Lookout::Seen> foes;
    fuhgl::math::Vec3 base{};
    registry.each<runtime::Lookout>([&](entity::Entity, const runtime::Lookout& lookout) { for (const auto& foe : lookout.seen) if (foe.id.rfind("wave-", 0) == 0) foes.push_back(foe); if (lookout.point) base = *lookout.point; });
    const auto away = [&](const fuhgl::math::Vec3& at) { return std::hypot(at.x - base.x, at.z - base.z); };

    if (!day && !foes.empty()) {
        // Superkraft, sobald er sieht, dass sie bereit ist.
        const Rage rage = currentRage(registry);
        if (!rage.full() || rage.power >= 0) one.rageSince = -1.0;
        else if (one.rageSince < 0.0) one.rageSince = one.time;
        else if (one.time - one.rageSince >= profile.powerDelay && int(foes.size()) >= profile.powerAt) {
            int which = ArrowHail;
            if (profile.weighs) which = alive && hero.health > .4f * currentStats(growth).health ? foes.size() > 25 ? int(FireRoller) : int(ArrowHail) : int(ValkyrieStorm);
            one.hands.assign(1, std::string("power-") + powerKinds[std::size_t(which)].id);
            one.rageSince = one.time;
            ++one.powers;
            return;
        }
        // Scharfe Fallen auslösen, wenn viele nah sind.
        const auto traps = hudState<Traps>(registry);
        const int near = int(std::count_if(foes.begin(), foes.end(), [&](const auto& foe) { return away(foe.feet) < 35.f; }));
        if (profile.traps > 0 && near >= 5 && one.time > one.trapAt && !traps.armed.empty()) {
            auto trap = traps.armed.begin();
            std::advance(trap, std::ptrdiff_t(one.dice() % traps.armed.size()));
            one.trapAt = one.time + 9.0;
            one.hands = {"@" + *trap, "trap"};
            return;
        }
        // Wilma: sich schonen, zuschlagen, was ihr Können hergibt, Boni holen.
        if (profile.fights && alive) {
            const float share = hero.health / std::max(1.f, currentStats(growth).health);
            const bool tired = share < .35f;
            if (tired && one.time > one.orderAt) { one.orderAt = one.time + 8.0; return press({"mode-hero", "home"}); }
            const int close = int(std::count_if(hero.seen.begin(), hero.seen.end(), [](const auto& foe) { return foe.distance < 5.f; }));
            if (close >= (profile.weighs ? 2 : 3))
                for (int i = 0; i < heroAbilities; ++i)
                    if (growth.knows(HeroAbility(i)) && growth.left[std::size_t(i)] <= 0.f) { one.hands = {"mode-hero", abilityKinds[std::size_t(i)].id}; return; }
            bool bonus = false;
            registry.each<runtime::Pickup>([&](entity::Entity, const runtime::Pickup&) { bonus = true; });
            if (!tired && one.time > one.orderAt && hero.striking.empty()) {
                one.orderAt = one.time + 5.0;
                if (bonus) return press({"mode-hero", "fetch"});
                const auto nearest = std::min_element(foes.begin(), foes.end(), [&](const auto& a, const auto& b) { return away(a.feet) < away(b.feet); });
                one.hands = {"mode-hero", ">" + nearest->id};
                return;
            }
        }
    }
    if (day && clock.time > .5) {
        if (!one.looted && alive) {
            one.looted = true;
            one.lootSince = one.time;
            if (profile.chests >= 3) return press({"mode-hero", "chests"});
            one.hands = {"mode-hero", "@chest-" + std::to_string(1 + one.dice() % 3u)};
            return;
        }
        if (profile.learns && !one.learned) {
            one.learned = true;
            const int branch = int((clock.day - 1) % skillBranches);
            one.hands = {"mode-build", "skills", "skill-" + std::to_string(branch), "skill-" + std::to_string(branch), "skills"};
            return;
        }
        if (profile.learns && growth.points() > 0 && !one.skilled) {
            one.skilled = growth.points() <= 1;
            if (growth.calling < 0 && growth.known() >= callingsToChoose) { // erst die Klasse, dann ihre Wege
                int which = profile.weighs ? int(Witch) : int(one.dice() % unsigned(heroCallings));
                while (!(growth.taught >> which & 1u)) which = (which + 1) % heroCallings;
                const std::string id = callingKinds[std::size_t(which)].id;
                one.hands = {"mode-hero", "hero-skills", "class-" + id, "choose-" + id, "hero-skills"};
                one.skilled = false;
                return;
            }
            std::vector<int> ways{BladeAspect};
            if (growth.calling >= 0) for (const int way : callingKinds[std::size_t(growth.calling)].ways) ways.push_back(way);
            ways.push_back(GuardAspect);
            std::size_t at = profile.weighs ? 0 : one.dice() % unsigned(ways.size());
            while (growth.learned[std::size_t(ways[at])] >= heroSkillLevels && at + 1 < ways.size()) ++at;
            const int branch = ways[at];
            one.hands = {"mode-hero", "hero-skills", "aspect-" + std::to_string(branch) + "-1", "learn-" + std::to_string(branch), "hero-skills"};
            return;
        }
    }
    const std::string now = standing(registry);
    if (!day && profile.mixes) return; // nachts fehlt ein Turm, solange er ausgebaut wird; das Gold wartet bis zum Morgen
    if (buy(one, towerGoals(profile, hudState<BuildSelection>(registry).built, currentPlans(registry), one.taste), now)) return;
    if (!day) return;
    std::vector<Goal> more; // kostet Holz, Stein und Eisen, kein Gold
    const auto walls = hudState<Walls>(registry);
    const auto traps = hudState<Traps>(registry);
    for (int i = 0; i < profile.traps; ++i) {
        const std::string id = i < 4 ? "barrel-" + std::to_string(i + 1) : "boulder-" + std::to_string(i - 3);
        if (!traps.armed.count(id)) more.push_back({id, {"@" + id, "trap"}});
    }
    for (int stage = 1; stage <= 2; ++stage)
        for (int i = 0; i < profile.walls; ++i) {
            const std::string id = "wall-" + std::to_string(i < 5 ? i + 6 : i - 4); // erst die Reihe vor der Basis
            if (const auto found = walls.stage.find(id); found != walls.stage.end() && found->second < stage && stage < stageCount(id)) more.push_back({id + "/" + std::to_string(stage), {"@" + id, "section"}});
        }
    if (buy(one, more, now)) return;
    // Nichts mehr zu tun.
    const bool emptied = hudState<Loot>(registry).empty.size() >= std::size_t(std::min(3, profile.chests)) || one.time - one.lootSince > 70.0 || !alive;
    if (!emptied || !hudState<Works>(registry).all.empty()) return; // wer die Nacht ruft, während noch gebaut wird, steht mit halben Türmen da
    if (one.doneAt < 0.0) one.doneAt = one.time;
    if (profile.callsNight && one.time - one.doneAt > 4.0 && !(clock.day == 1 && clock.time < 20.0)) press({"night"});
}

inline fuhgame::project::NativeSystem system() {
    using namespace fuhgame;
    return {{"tower-defense.ki", entity::Phase::Fixed, -4, {entity::ComponentAccess::write<runtime::Command>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                Player& one = player();
                if (!active() || one.finished) return;
                one.time += step.seconds;
                const Clock clock = currentClock(registry);
                const auto waves = hudState<Waves>(registry);
                const auto hero = hudState<runtime::Hero>(registry);
                if (one.lives < 0) one.lives = waves.lives, one.day = clock.day;
                const bool lying = hero.placed && hero.health <= 0.f;
                one.falls += lying && !one.lying;
                one.lying = lying;
                if (clock.phase != Phase::Day && !one.night) one.night = true, one.dusk = one.time, one.stuck = one.time + longNight;
                const bool held = heldHere(registry), over = held || waves.fallen;
                if (over || (one.night && clock.phase == Phase::Day)) { // der Morgen nach einer Nacht
                    report("KI-Nacht", registry, one, "");
                    if (over) {
                        one.finished = true;
                        report("KI-Ende", registry, one, std::string(",\"ergebnis\":\"") + (held ? "gehalten" : "gefallen") + "\"");
                        return;
                    }
                    one.lives = waves.lives, one.defeated = waves.defeated, one.day = clock.day;
                    one.clicks = one.bought = one.refused = one.falls = one.powers = 0;
                    one.idle = 0.0, one.doneAt = -1.0, one.night = one.looted = one.learned = one.skilled = false;
                    one.later.clear();
                }
                if (one.night && one.time >= one.stuck) { // jemand steht fest: wer und wo
                    one.stuck = one.time + 60.0;
                    std::ostringstream where;
                    registry.each<runtime::Lookout>([&](entity::Entity, const runtime::Lookout& lookout) {
                        for (const auto& foe : lookout.seen) where << ' ' << foe.id << '@' << std::lround(foe.feet.x) << '/' << std::lround(foe.feet.z);
                    });
                    std::cout << "KI-Haenger {\"ort\":\"" << currentLevel(registry).id << "\",\"tag\":" << clock.day << ",\"sekunden\":" << int(one.time - one.dusk) << ",\"wer\":\"" << where.str() << "\"}" << std::endl;
                    if (one.time - one.dusk > 2.0 * longNight) {
                        one.finished = true;
                        report("KI-Ende", registry, one, ",\"ergebnis\":\"haengt\"");
                        return;
                    }
                }
                if (one.doneAt >= 0.0 && clock.phase == Phase::Day) one.idle += step.seconds;
                if (one.time < one.next) return;
                one.next = one.time + double(one.profile->pause) * (.7 + .6 * double(one.dice() % 1000u) / 1000.0);
                if (one.hands.empty() && !one.trying.empty()) { // hat der Kauf geklappt?
                    const bool done = standing(registry) != one.before;
                    (done ? one.bought : one.refused) += 1;
                    if (!done) one.later[one.trying] = one.time + (clock.phase == Phase::Day ? 12.0 : 6.0);
                    else one.doneAt = -1.0;
                    one.trying.clear();
                }
                if (one.hands.empty()) decide(registry, one);
                if (one.hands.empty()) return;
                const std::string hand = one.hands.front();
                one.hands.pop_front();
                ++one.clicks;
                if (hand[0] == '@' || hand[0] == '>') {
                    runtime::Picked picked;
                    (hand[0] == '@' ? picked.id : picked.npc) = hand.substr(1);
                    registry.emplace<runtime::Picked>(registry.create(), std::move(picked));
                } else if (hand.rfind("quest.", 0) == 0) { // Gespräche zeichnet und beantwortet die Engine
                    std::optional<runtime::QuestDecision> answer;
                    registry.each<runtime::QuestView>([&](entity::Entity, const runtime::QuestView& view) {
                        if (view.quests) for (const auto& offer : view.quests->offers()) if (!answer) answer = runtime::questAnswer(offer, hand);
                    });
                    if (answer) registry.emplace<runtime::QuestDecisionRequest>(registry.create(), runtime::QuestDecisionRequest{*answer});
                } else registry.emplace<runtime::Command>(registry.create(), runtime::Command{"hud." + hand});
            }};
}

} // namespace towerdefense::ki
