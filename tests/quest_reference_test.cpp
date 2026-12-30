// QE-03B.2b.3: echte Spawn-Anforderung des Vogtland-Spiels, echte Host-
// NPC-Verwaltung und QuestHost. Keine Grafik, keine Kampagnenänderung.
#include "../quest_objectives.hpp"
#include "../held.hpp" // growth.hpp nutzt die Heldenwerte
#include "../waves.hpp"

#include <fuhgame/project/level_world.hpp>
#include <fuhgame/runtime/module_scene.hpp>
#include <fuhgame/runtime/quest_native_adapter.hpp>

#include <fstream>
#include <iostream>
#include <sstream>

int main() {
    using namespace fuhgame;
    using namespace fuhgame::project;
    using namespace fuhgame::runtime;
    using fuhglgraphics::io::Json;
    std::string error;
#define CHECK(expression) do { if (!(expression)) { std::cerr << "FAIL " << __LINE__ << ": " << #expression << " (" << error << ")\n"; return 1; } } while (false)

    std::ifstream source("tests/quests/defeat-wave-npc.quest.json");
    CHECK(source);
    std::ostringstream document;
    document << source.rdbuf();
    QuestGraph graph;
    CHECK(decodeQuestGraph(document.str(), graph, error));

    Manifest manifest;
    manifest.modules = {"native.tower-defense"};
    manifest.assets.push_back({graph.id, "tests/quests/defeat-wave-npc.quest.json", {}, {}, {}});
    NativeModule module;
    module.id = manifest.modules.front();
    towerdefense::registerQuestObjectives(module);
    NativeModuleCatalog catalog;
    CHECK(catalog.add(std::move(module), error));
    QuestNodeRegistry nodes;
    CHECK(catalog.questNodes(manifest, nodes, error));
    NativeModuleRun modules;
    ComponentSchemas schemas;
    CHECK(catalog.activate(manifest, schemas, modules, error));
    QuestHost quests;
    CHECK(quests.configure({{graph.id, graph}}, manifest, error, nodes));

    fuhglgraphics::procedural::GeneratedWorld world;
    CHECK(generateFlatWorld(64.f, world, error));
    physics::CollisionWorld collision(world);
    NpcSpawnEpochs epochs;
    NpcAgents npcs;
    CHECK(npcs.build({}, collision, error, {{0.f, 0.f, 0.f}, {12.f, 0.f, 0.f}}, false, false, nullptr, &epochs));
    ModuleScene scene;
    entity::Registry registry;
    LevelInstance level;
    level.root = registry.create();
    GameLogic logic;
    logic.build({});
    const std::string activeLevel = "adorf";
    const std::set<std::string> knownLevels{activeLevel, "elsterberg"};
    const ModuleAnchors anchors{
        {towerdefense::horde::start, {{0.f, 0.f, 0.f}, 0.f}},
        {"waypoint-1", {{4.f, 0.f, 0.f}, 0.f}},
        {"waypoint-2", {{8.f, 0.f, 0.f}, 0.f}},
        {"base", {{12.f, 0.f, 0.f}, 0.f}}
    };
    // Spielseitiger SpawnRequest bleibt unverändert. Nur der Boden und das
    // NPC-Prefab sind neutrale Testdaten, damit kein Welt-/Grafikaufbau nötig ist.
    const auto request = towerdefense::spawnOf(towerdefense::runnerType, 17, 2.f);
    CHECK(request.health > 0.f && !request.id.empty());
    const ModuleScene::Blueprint blueprint = [&](const std::string& asset, PlacedNpc& output, std::string&) {
        if (asset != request.asset) return false;
        output = PlacedNpc{};
        return true;
    };
    const auto spawn = [&] {
        registry.emplace<SpawnRequest>(registry.create(), request);
        scene.step(registry, npcs, logic, anchors, blueprint, 1.f / 60.f, collision);
    };
    const auto despawn = [&] {
        registry.emplace<DespawnRequest>(registry.create(), DespawnRequest{request.id});
        scene.step(registry, npcs, logic, anchors, blueprint, 1.f / 60.f, collision);
    };
    const auto read = [&](const FactAddress& address) {
        return nativeWorldFactReader(modules, registry, logic, level, activeLevel, knownLevels, manifest, &npcs)(address);
    };
    const auto tick = [&](bool continues = true) {
        return quests.fixedTick(continues, error, nativeQuestObjectiveProbe(modules, registry, logic,
            nativeWorldFactReader(modules, registry, logic, level, activeLevel, knownLevels, manifest, &npcs)));
    };
    const FactAddress discover{"npc", "incarnation", {FactScopeKind::Level, activeLevel, {}, {}}, request.id};
    const auto binding = [&](bool accept, const std::string& identity) {
        Json choice, place, incarnation;
        choice.type = Json::Type::Bool; choice.boolean = accept;
        place.type = Json::Type::String; place.str = activeLevel;
        incarnation.type = Json::Type::String; incarnation.str = identity;
        return QuestBindings{{"accept", choice}, {"level", place}, {"incarnation", incarnation}};
    };
    spawn();
    CHECK(scene.spawned() == 1 && scene.problems().empty());
    const auto first = read(discover);
    CHECK(first.status == FactStatus::Value && !first.value.str.empty());
    const FactAddress firstHp{"npc", "health", {FactScopeKind::SpawnedNpc, first.value.str, activeLevel, {}}, "self"};
    CHECK(read(firstHp).status == FactStatus::Value && read(firstHp).value.number == request.health);
    std::uint64_t accepted = 0, declined = 0;
    CHECK(quests.start(graph.id, binding(true, first.value.str), accepted, error));
    CHECK(quests.start(graph.id, binding(false, first.value.str), declined, error));
    CHECK(tick() && quests.runtime().find(accepted)->status == QuestStatus::Waiting);
    CHECK(quests.runtime().find(declined)->status == QuestStatus::Cancelled);
    CHECK(tick() && quests.runtime().find(accepted)->status == QuestStatus::Waiting);
    CHECK(npcs.damage(request.id, request.health + 1.f));
    CHECK(tick(false) && quests.runtime().find(accepted)->status == QuestStatus::Waiting);
    CHECK(tick() && quests.runtime().find(accepted)->status == QuestStatus::Completed);
    despawn();
    CHECK(read(firstHp).status == FactStatus::Destroyed);

    // Gleicher Wellenname, gleiches Prefab, gleicher Slot: neue Inkarnation.
    spawn();
    const auto second = read(discover);
    CHECK(second.status == FactStatus::Value && second.value.str != first.value.str);
    CHECK(npcs.count() == 1 && read(firstHp).status == FactStatus::Destroyed);
    std::uint64_t lost = 0;
    CHECK(quests.start(graph.id, binding(true, second.value.str), lost, error) && tick());
    despawn();
    spawn(); // der alte Auftrag darf nicht den Ersatzgegner beobachten
    const auto third = read(discover);
    CHECK(third.status == FactStatus::Value && third.value.str != second.value.str);
    CHECK(tick() && quests.runtime().find(lost)->status == QuestStatus::Failed);
    CHECK(quests.runtime().find(accepted)->status == QuestStatus::Completed);

    // Level-Neuaufbau: dieselbe Epochquelle wie Player und PlaySession.
    NpcAgents nextLevel;
    CHECK(nextLevel.build({}, collision, error, {{0.f, 0.f, 0.f}}, false, false, nullptr, &epochs));
    PlacedNpc npc;
    npc.placement = request.id;
    std::size_t index = 0;
    CHECK(nextLevel.add(npc, index, error));
    CHECK(nextLevel.spawnIdentity(request.id) != third.value.str);
    auto elsewhere = firstHp; elsewhere.scope.level = "elsterberg";
    CHECK(read(elsewhere).status == FactStatus::Unloaded);
    auto elsewhereBindings = binding(true, third.value.str);
    elsewhereBindings.at("level").str = "elsterberg";
    std::uint64_t unloaded = 0;
    CHECK(quests.start(graph.id, elsewhereBindings, unloaded, error) && tick() && tick());
    CHECK(quests.runtime().find(unloaded)->status == QuestStatus::Waiting);

    std::cout << "Vogtland quest reference: decision, defeat, despawn and incarnation isolation OK\n";
    return 0;
}
