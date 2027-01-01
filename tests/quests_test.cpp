// QE-16: Die Quests des Spiels ohne Fenster. Erst die Graphen mit allen Wegen, dann die Bausteine aus quests.hpp auf einer echten Welle.
#include "../balance.hpp"
#include "../held.hpp"
#include "../quests.hpp"
#include "../quest_objectives.hpp"
#include "../endless.hpp"

#include <fuhgame/editor/quest_simulator.hpp>
#include <fuhgame/project/game_definition.hpp>
#include <fuhgame/runtime/quest_runtime.hpp>

#include <iostream>

using namespace fuhgame;
using namespace towerdefense;

namespace {
std::string error;
int failures = 0;
void check(bool good, const char* what) { if (!good) { ++failures; std::cerr << "FEHLER: " << what << " (" << error << ")\n"; error.clear(); } }
std::map<std::string, int> count(const editor::QuestSimulator& sim) { // Aktionen nach ihrem Anfang
    std::map<std::string, int> out;
    for (const auto& action : sim.actions()) ++out[action.text.substr(0, action.text.find_first_of(" {("))];
    return out;
}
} // namespace

int main() {
    check(loadBalance("balance.json", error), "Spielwerte");
    project::Manifest manifest;
    project::NativeModuleCatalog catalog;
    project::NativeModule module;
    module.id = "native.tower-defense";
    registerQuests(module);
    registerQuestObjectives(module);
    const auto actions = module.actions;
    check(catalog.add(std::move(module), error), "Modul");
    check(project::loadManifest(".", manifest, error), "Projekt");
    project::QuestNodeRegistry nodes;
    project::QuestCatalog quests;
    project::GameDefinition game;
    check(catalog.questNodes(manifest, nodes, error), "Bausteine");
    check(project::loadQuestCatalog(".", manifest, quests, error, nodes), "Quests laden");
    check(project::loadGameDefinition(".", manifest, game, error), "Spielregeln");
    check(quests.count("kraeuterfrau") && quests.count("mutprobe"), "beide Quests sind angemeldet");
    if (failures) return failures;

    editor::QuestSimulator sim;
    runtime::ConditionRegistry predicates;
    check(sim.configure(quests, nodes, predicates, game, {}, std::nullopt, error), "Testlauf");
    for (const char* id : {"kraeuterfrau", "mutprobe"}) {
        const auto ways = sim.explore(id, {}, error);
        check(ways.complete && ways.unvisited.empty(), "jeder Knoten ist erreichbar");
        for (const auto& way : ways.paths) check(way.end == "completed" || way.end == "cancelled" || way.end == "repeats", "jeder Weg hat ein Ende");
    }

    const auto morning = [&](const char* level, int day, bool storm) {
        Json stormy; stormy.type = Json::Type::Bool; stormy.boolean = storm;
        return sim.post({questnames::morning, 1, {{"level", json(std::string(level))}, {"day", json(day)}, {"storm", stormy}}}, error) && sim.advance(3, error) >= 0;
    };
    const auto offered = [&](const std::string& text) { const auto& offers = sim.run().offers(); return !offers.empty() && offers.front().text == text; };
    const auto answer = [&](const char* option) { return sim.decide(option, error) && sim.advance(4, error) >= 0; };

    // Aufnehmen kostet in Adorf und hilft erst im nächsten Ort; Morgen dazwischen zählen nicht.
    sim.reset();
    check(morning("adorf", 2, false) && sim.run().offers().empty() && morning("adorf", 3, true) && sim.run().offers().empty(), "nicht zu früh und nicht im Hordensturm");
    check(morning("adorf", 3, false) && offered("kraeuter.plea") && answer("") && offered("kraeuter.ask") && answer("shelter") && offered("kraeuter.stays") && answer(""), "aufgenommen");
    check(count(sim)[questnames::heal] == 0 && morning("adorf", 4, false) && count(sim)[questnames::heal] == 0, "noch keine Folge");
    check(morning("osterburg", 2, false) && count(sim)[questnames::heal] == 1 && offered("kraeuter.returns") && answer(""), "sie kommt nach");
    check(sim.run().journal().at("kraeuterfrau").state == project::QuestJournalState::Done && count(sim)[questnames::reinforce] == 0, "erledigt, keine Horde mehr");

    // Verjagen bringt Gold und später mehr Gegner.
    sim.reset();
    check(morning("adorf", 3, false) && answer("") && answer("drive") && answer("") && morning("elsterberg", 2, false), "verjagt");
    check(count(sim)[questnames::reinforce] == 1 && count(sim)[questnames::heal] == 0 && offered("kraeuter.revenge"), "ihre Laterne ruft die Toten");

    // Hordensturm: Nur wer die Nacht früh ruft, bekommt die Mutprobe, ohne ein Gespräch.
    sim.reset();
    const auto dusk = [&](bool storm, bool early) {
        Json a, b; a.type = b.type = Json::Type::Bool; a.boolean = storm, b.boolean = early;
        return sim.post({questnames::dusk, 1, {{"level", json(std::string("adorf"))}, {"day", json(2)}, {"storm", a}, {"early", b}}}, error) && sim.advance(4, error) >= 0;
    };
    check(dusk(true, false) && dusk(false, true) && sim.actions().empty(), "sonst bleibt alles beim Alten");
    check(dusk(true, true) && count(sim)[questnames::reinforce] == 1 && count(sim)["engine.legacy.variable.add"] == 0 && sim.run().offers().empty(), "mehr Gegner");
    check(morning("adorf", 3, true) && count(sim)["engine.legacy.variable.add"] == 1, "Lohn am Morgen");
    check(dusk(true, true) && count(sim)[questnames::reinforce] == 2, "jede Nacht von neuem");

    // Die Bausteine auf einer echten Welle: Der Nachschub folgt der Horde, und die Nacht endet erst danach.
    entity::Registry registry;
    registry.emplace<runtime::CurrentLevel>(registry.create(), runtime::CurrentLevel{"adorf"});
    const auto act = [&](const char* id, int number) {
        for (const auto& action : actions) if (action.descriptor.id == id) return action.callback(registry, {{"count", json(number)}}).outcome == project::ActionOutcome::Applied;
        return false;
    };
    check(!act(questnames::reinforce, 3), "ohne Wellen keine Verstärkung");
    Clock clock;
    clock.phase = Phase::Night;
    const auto time = registry.create();
    registry.emplace<Clock>(time, clock);
    const auto place = registry.create();
    Waves waves;
    waves.lives = placeLives - 4;
    registry.emplace<Waves>(place, waves);
    check(act(questnames::heal, 10) && registry.get<Waves>(place)->lives == placeLives, "Leben höchstens bis zum vollen Ort");
    check(act(questnames::reinforce, 5) && registry.get<Waves>(place)->extra == 5 && !act(questnames::reinforce, 0), "fünf mehr");
    const auto wave = waveSystem();
    int spawned = 0;
    for (int tick = 0; tick < 60 * 600 && registry.get<Clock>(time)->phase != Phase::Day; ++tick) {
        wave.callback(registry, {std::uint64_t(tick), 1.0 / 60.0});
        std::vector<std::pair<entity::Entity, std::string>> came;
        registry.each<runtime::SpawnRequest>([&](entity::Entity entity, const runtime::SpawnRequest& request) { came.emplace_back(entity, request.id); });
        for (const auto& [entity, name] : came) { // sofort besiegt
            ++spawned;
            registry.destroy(entity);
            registry.emplace<runtime::Defeated>(registry.create(), runtime::Defeated{name});
        }
        std::vector<entity::Entity> rest;
        registry.each<runtime::DespawnRequest>([&](entity::Entity entity, const runtime::DespawnRequest&) { rest.push_back(entity); });
        for (const auto entity : rest) registry.destroy(entity);
    }
    check(spawned == waveSize(1) + 5 && registry.get<Clock>(time)->day == 2 && registry.get<Waves>(place)->extra == 0, "Horde und Nachschub, dann Morgen");
    Waves back;
    registry.get<Waves>(place)->extra = 3;
    readKept(writeKept(*registry.get<Waves>(place)), back);
    check(back.extra == 3, "Nachschub übersteht Speichern");

    std::cout << (failures ? "Fehler\n" : "Quests: Kräuterfrau mit allen Folgen, Mutprobe und Nachschub in Ordnung\n");
    return failures;
}
