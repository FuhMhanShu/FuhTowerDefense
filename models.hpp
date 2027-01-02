// Eigene Modelle aus CSG (M2, GE-03): Zombie, Turm und Schütze. Ursprung am Boden, Blick nach -Z.
#pragma once

#include "abgang.hpp"
#include "materials.hpp"
#include "cast.hpp"
#include "folk.hpp"
#include "dragon.hpp"
#include "heromodel.hpp"
#include "nachtvolk.hpp"
#include "npc_transitions.hpp"
#include "undead.hpp"
#include "barriers.hpp"
#include "bau.hpp"
#include "band.hpp"
#include "elsterberg.hpp"
#include "farm.hpp"
#include "wagon.hpp"
#include "wayside.hpp"
#include "horde.hpp"
#include "musikstadt.hpp"
#include "oberland.hpp"
#include "osterburg.hpp"
#include "powermodels.hpp"
#include "storyart.hpp"
#include "props.hpp"
#include "sagen.hpp"
#include "siedlung.hpp"
#include "siege.hpp"
#include "siegemodels.hpp"
#include "tower.hpp"
#include "towers.hpp"
#include "trapkinds.hpp"
#include "trapmodels.hpp"
#include "tutorial.hpp"
#include "vorstadt.hpp"
#include "weapons.hpp"
#include "zombie.hpp"

#include <functional>
#include <iterator>
#include <fstream>
#include <sstream>
#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/spawn.hpp>

#include <algorithm>
#include <future>

namespace towerdefense {

// Alle Modelle des Spiels. Player und Editor holen sie hier ab (NativeModule::models), der Editor
// zeigt sie im Reiter „Meshes“. Änderungen von dort stehen in project.json unter "meshes".
// Was von der Kulisse fest ist und was sich an den Hang legt. Kronen, Beete und Wäsche halten niemanden auf.
inline void standing(fuhgame::project::ModelMesh& model) {
    using fuhgame::project::ModelSolid;
    using fuhgame::project::ModelStand;
    const auto is = [&](std::initializer_list<const char*> names) {
        return std::any_of(names.begin(), names.end(), [&](const char* name) { return model.name.rfind(name, 0) == 0; });
    };
    if (is({"farmhouse", "barn", "stable", "siedlung-", "castle-", "ruin-", "hunger-tower", "land-gate"})) model.solid = ModelSolid::Mesh; // die Wände, nicht das Dach mit Überstand als Klotz
    else if (is({"hedge", "hay-cart", "planwagen", "kobelwagen", "zaun-", "mauer-niedrig", "hecke", "auto-", "gewaechshaus", "pool", "trampolin", "tonnen", "paddock", "sitzgruppe"})) {
        model.solid = ModelSolid::Box;
        model.stand = ModelStand::Lean;
    } else if (is({"haystack", "wohnmobil", "glocke"})) model.solid = ModelSolid::Box;
    else if (is({"windmill", "water-mill"})) model.solid = ModelSolid::Mesh;
    else if (is({"field-tools", "beet", "sandkasten", "garden", "waescheleine", "schaukel", "wall-site", "fence", "palisade", "stone-wall", "gate", "iron-gate", "ditch", "oil-ditch",
             "stumpf", "boulder-site", "boulder-armed", "barrel-site", "barrel-armed", "graves", "chest"})) model.stand = ModelStand::Lean;
    else if (model.name == "lantern") model.stand = ModelStand::Follow; // steht neben dem Weg
}

/// Woran die Modelle außer am Programm hängen: Größen aus balance.json und die Häuser von Milmesgrund. Wer in gameModels()
/// einen weiteren Spielwert benutzt, trägt ihn hier ein, sonst zeigt das Spiel Modelle von gestern.
inline std::string modelValues() {
    std::ostringstream out;
    for (const auto& type : towerTypes) for (const auto& level : type.levels) out << level.splash << ' ';
    for (const auto& kind : trapKinds) out << kind.radius << ' ';
    std::ifstream houses(siedlung::file(), std::ios::binary);
    out << std::hash<std::string>{}(std::string{std::istreambuf_iterator<char>(houses), {}});
    return out.str();
}

inline std::vector<fuhgame::runtime::Model> gameModels() {
    using fuhgame::runtime::Model;
    // Zombie: 16 Bilder Schlurfgang, ein Zyklus je 1,1 m Weg. Schütze: 12 Bilder je Schuss.
    // Turm und Burg: Mauerwerk als eigener Teil mit Steintextur und Relief.
    // Das Teure rechnet nebenher, je Figur ein Auftrag; das Ergebnis legt die Engine ab (cachedModels in main.cpp).
    const auto job = [](auto build) { return std::async(std::launch::async, build); };
    auto frames0 = job([] { return zombie::walkFrames(16, zombie::voxel); });
    auto frames1 = job([] { return zombie::dieFrames(10, zombie::voxel); });
    auto frames2 = job([] { return zombie::attackFrames(12, zombie::voxel); });
    auto frames3 = job([] { return horde_models::throwerWalk(); });
    auto frames4 = job([] { return horde_models::throwerDie(); });
    auto frames5 = job([] { return horde_models::throwerThrow(); });
    auto frames6 = job([] { return horde_models::kingWalk(); });
    auto frames7 = job([] { return horde_models::kingDie(); });
    auto frames8 = job([] { return horde_models::kingAttack(); });
    auto distant = job([] { // dieselben Haltungen mit wenigen Dreiecken, für die große Menge in der Ferne
        const auto body = zombie::body(true);
        return std::array{zombie::posed(body, 16, zombie::walk, 16.f), zombie::posed(body, 10, zombie::die, 9.f), zombie::posed(body, 12, zombie::attack, 11.f),
                          horde_models::throwerWalk(14, true), horde_models::throwerDie(10, true), horde_models::throwerThrow(16, true)};
    });
    auto frames9 = job([] { return tower::shootFrames(12); });
    auto frames10 = job([] { return weapons::catapultFrames(10); });
    auto snipers = job([] { return tower::shootFrames(12, .016f, true); });
    auto burners = job([] { return weapons::catapultFrames(10, true); });
    auto frames11 = job([] { return weapons::frostFrames(10); });
    auto frames12 = job([] { return weapons::magicFrames(12); });
    auto frames13 = job([] { return props::chestFrames(); });
    struct Siege { siege::Frames walk, die, attack, fly; };
    auto engine = job([] { const auto crew = siege::crewBody(); return Siege{siege::walkFrames(crew), siege::dieFrames(crew), siege::throwFrames(crew), siege::flyFrames(crew)}; });
    auto figures = job(undead::models), others = job(nachtvolk::models), legends = job(sagen::models), players = job(band::models), heroes = job(held::models), folk = job(folk::models), actors = job(cast::models);
    auto homes = job(siedlung::groups);
    const auto keep = tower::mesh(), keep2 = tower::mesh(1), keep3 = tower::mesh(2), keep4 = tower::mesh(3), keep5 = tower::mesh(4);
    const auto castle = props::baseParts();
    const auto bergfried = osterburg::bergfried(), ring = osterburg::ringWall(), turret = osterburg::wallTower();
    const auto oldPalace = osterburg::oldPalace(), newPalace = osterburg::newPalace();
    const auto ruinHigh = elsterberg::ruinWall(false), ruinLow = elsterberg::ruinWall(true), hunger = elsterberg::hungerTower();
    const auto tall = elsterberg::ruinTower(9.5f, 3.f, 1), stump = elsterberg::ruinTower(5.6f, 2.8f, 4), rebuilt = elsterberg::ruinTower(7.f, 1.4f, 2, true);
    const auto palas = elsterberg::palas(), chapel = elsterberg::chapel(), well = elsterberg::well();
    const auto house = farm::farmhouse(0), house2 = farm::farmhouse(1), house3 = farm::farmhouse(2), barn = farm::barn(), stable = farm::stable(), mill = farm::millBody(), landGate = wayside::gate();
    const auto wall = barriers::stoneWall(), ruin = barriers::stoneWall(true);
    const auto glowing = [](const char* name, std::vector<fuhgl::render::MeshData> frames, fuhgl::math::Vec3 light, bool beside = false) {
        Model model{name, std::move(frames), 0.f};
        model.shine[0] = light.x, model.shine[1] = light.y, model.shine[2] = light.z;
        model.besideEffect = beside;
        return model;
    };
    const auto halved = [](std::vector<fuhgl::render::MeshData> frames) {
        for (auto& frame : frames)
            for (std::size_t v = 0; v < frame.vertexCount(); ++v)
                for (int k = 0; k < 3; ++k) frame.vertices[v * fuhgl::render::MeshData::kFloatsPerVertex + std::size_t(k)] *= .6f;
        return frames;
    };
    std::vector<Model> models{Model{"zombie", frames0.get(), 1.1f},
            Model{"zombie-death", frames1.get(), 0.f},
            Model{"zombie-attack", frames2.get(), 0.f},
            Model{"thrower", frames3.get(), 1.1f},
            Model{"thrower-death", frames4.get(), 0.f},
            Model{"thrower-attack", frames5.get(), 0.f},
            Model{"king", frames6.get(), 1.1f * horde_models::kingScale},
            Model{"king-death", frames7.get(), 0.f},
            Model{"king-attack", frames8.get(), 0.f},
            Model{"plopp", puffModel({1.f, .97f, .86f}, 1.1f), 0.f},
            Model{"sternchen", puffModel({1.f, .78f, .15f}, .9f), 0.f},
            Model{"erdpuff", puffModel({.42f, .32f, .22f}, .8f), 0.f},
            Model{"erd-auf", puffModel({.42f, .32f, .22f}, 2.2f), 0.f},
            Model{"hero-hurt", puffModel({.80f, .08f, .05f}, .45f), 0.f},
            // Ohne Partikel (Schalter im Menü oder zu viele auf einmal) zeigt eine kleine Wolke denselben Einschlag.
            Model{"hail-hit", puffModel({.95f, .55f, .14f}, .5f), 0.f},
            Model{"roller-hit", puffModel({1.f, .42f, .08f}, 1.6f), 0.f},
            Model{"roller-fire", puffModel({1.f, .50f, .10f}, 1.3f), 0.f},
            Model{"valkyrie-hit", puffModel({.55f, .82f, 1.f}, 2.f), 0.f},
            Model{"bonus-glanz", puffModel({1.f, .86f, .40f}, 1.2f), 0.f},
            Model{"stone-hit", weapons::rockHit(1.1f), 0.f},
            Model{"tower-bau-1", {unfinished(keep.rest, .2f * tower::platform)}, 0.f, unfinished(keep.surface, .2f * tower::platform), "stone"},
            Model{"tower-bau-2", {unfinished(keep.rest, .5f * tower::platform)}, 0.f, unfinished(keep.surface, .5f * tower::platform), "stone"},
            Model{"tower-bau-3", {unfinished(keep.rest, .8f * tower::platform)}, 0.f, unfinished(keep.surface, .8f * tower::platform), "stone"},
            Model{"bau-turm", towerScaffold(1.9f, tower::platform), 0.f},
            Model{"bau-mauer", wallScaffold(.5f * sectionLength), 0.f},
            Model{"bau-falle", wallScaffold(1.6f), 0.f},
            Model{"tower", {keep.rest}, 0.f, keep.surface, "stone"},
            Model{"tower-2", {keep2.rest}, 0.f, keep2.surface, "stone"},
            Model{"tower-3", {keep3.rest}, 0.f, keep3.surface, "stone"},
            Model{"tower-4", {keep4.rest}, 0.f, keep4.surface, "stone"},
            Model{"tower-5", {keep5.rest}, 0.f, keep5.surface, "stone"},
            Model{"sniper", snipers.get(), 0.f},
            Model{"sniper-shot", weapons::longBolt(), 0.f},
            Model{"catapult-fire", burners.get(), 0.f},
            glowing("fire-shot", weapons::fireBall(), {.5f, .2f, .03f}),
            Model{"fire-hit", puffModel({1.f, .45f, .08f}, 2.4f), 0.f},
            Model{"hail-piece", halved(weapons::boulder()), 0.f},
            Model{"archer", frames9.get(), 0.f},
            Model{"archer-shot", weapons::bolt(), 0.f},
            Model{"archer-hit", weapons::boltHit(), 0.f},
            Model{"catapult", frames10.get(), 0.f},
            Model{"catapult-shot", weapons::boulder(), 0.f},
            Model{"catapult-hit", weapons::rockHit(towerTypes[1].levels[0].splash), 0.f},
            Model{"frost", frames11.get(), 0.f},
            glowing("frost-shot", weapons::iceShard(), {.05f, .16f, .30f}, false),
            glowing("frost-hit", weapons::iceHit(towerTypes[2].levels[0].splash), {.02f, .07f, .13f}, true),
            Model{"chest", frames13.get(), 0.f},
            Model{"base", props::baseFrames(castle.rest), 0.f, castle.surface, "stone"},
            Model{"lantern", props::lanternFrames(), 0.f, {}, {}, 0.f, props::flame(1.15f, 1.75f, 5.f, 16.f)},
            Model{"torch", props::torchFrames(), 0.f, {}, {}, 0.f, props::flame(.05f, 2.1f, 6.f, 18.f)},
            Model{"build-site", {props::buildSite()}, 0.f},
            Model{"tower-footing", {props::towerFooting()}, 0.f},
            Model{"graves", {props::graves()}, 0.f},
            Model{"lair-grave", {props::lairGrave(false), props::lairGrave(true)}, 0.f},
            Model{"crypt-door", {props::cryptDoor()}, 0.f}, Model{"cave-door", {props::caveDoor()}, 0.f},
            Model{"crypt-coffin", {props::cryptCoffin(false), props::cryptCoffin(true)}, 0.f},
            Model{"crypt-altar", {props::cryptAltar(false), props::cryptAltar(true)}, 0.f},
            Model{"lair-treasure", {props::lairTreasure(false), props::lairTreasure(true)}, 0.f},
            Model{"lair-cave", {props::lairCave(false), props::lairCave(true)}, 0.f},
            Model{"magic", frames12.get(), 0.f},
            glowing("magic-shot", weapons::magicOrb(), {.16f, .03f, .32f}, false),
            glowing("magic-hit", weapons::magicHit(), {.10f, .02f, .20f}, true),
            Model{"boulder-site", {trapmodels::boulderSite()}, 0.f},
            Model{"boulder-armed", {trapmodels::boulderArmed(trapKinds[0].radius)}, 0.f},
            Model{"boulder-stone", {trapmodels::boulderStone(trapKinds[0].radius)}, 0.f},
            Model{"barrel-site", {trapmodels::barrelSite()}, 0.f},
            Model{"barrel-armed", {trapmodels::barrelArmed()}, 0.f},
            Model{"barrel-blast", trapmodels::blast(trapKinds[1].radius), 0.f},
            Model{"beam-site", {trapmodels::beamSite(trapKinds[2].radius)}, 0.f},
            Model{"beam-armed", {trapmodels::beamArmed(trapKinds[2].radius)}, 0.f},
            Model{"beam-post", {trapmodels::beamPost()}, 0.f},
            Model{"beam-log", {trapmodels::beamLog(trapKinds[2].radius)}, 0.f},
            Model{"wall-site", {barriers::site()}, 0.f},
            Model{"fence", {barriers::fence()}, 0.f},
            Model{"palisade", {barriers::palisade()}, 0.f},
            Model{"stone-wall", {wall.rest}, 0.f, wall.surface, "stone"},
            Model{"gate", {barriers::gate(false, false)}, 0.f},
            Model{"gate-open", {barriers::gate(false, true)}, 0.f},
            Model{"gate-damaged", {barriers::gate(false, false, true)}, 0.f},
            Model{"iron-gate", {barriers::gate(true, false)}, 0.f},
            Model{"iron-gate-open", {barriers::gate(true, true)}, 0.f},
            Model{"iron-gate-damaged", {barriers::gate(true, false, true)}, 0.f},
            Model{"ditch-site", {barriers::ditchSite()}, 0.f},
            Model{"ditch", {barriers::ditch()}, 0.f},
            Model{"oil-ditch", {barriers::oilDitch()}, 0.f},
            Model{"oil-ditch-burnt", {barriers::oilDitch(true)}, 0.f},
            Model{"flames", trapmodels::bodyFlames(), 0.f},
            Model{"oil-puddle-fire", trapmodels::burningGround(barrelPuddle * .8f, 0.f, 15, 1.35f), 0.f},
            Model{"fence-damaged", {barriers::fence(true)}, 0.f},
            Model{"palisade-damaged", {barriers::palisade(true)}, 0.f},
            Model{"stone-wall-damaged", {ruin.rest}, 0.f, ruin.surface, "stone"},
            Model{"castle-keep", {bergfried.rest}, 0.f, bergfried.surface, "stone"},
            Model{"castle-wall", {ring.rest}, 0.f, ring.surface, "stone"},
            Model{"castle-tower", {turret.rest}, 0.f, turret.surface, "stone"},
            Model{"castle-old-palace", {oldPalace.rest}, 0.f, oldPalace.surface, "plaster"},
            Model{"castle-new-palace", {newPalace.rest}, 0.f, newPalace.surface, "plaster"},
            Model{"ruin-wall", {ruinHigh.rest}, 0.f, ruinHigh.surface, "stone"},
            Model{"ruin-wall-low", {ruinLow.rest}, 0.f, ruinLow.surface, "stone"},
            Model{"ruin-tower", {tall.rest}, 0.f, tall.surface, "stone"},
            Model{"ruin-tower-low", {stump.rest}, 0.f, stump.surface, "stone"},
            Model{"ruin-tower-rebuilt", {rebuilt.rest}, 0.f, rebuilt.surface, "stone"},
            Model{"hunger-tower", {hunger.rest}, 0.f, hunger.surface, "stone"},
            Model{"ruin-palas", {palas.rest}, 0.f, palas.surface, "stone"},
            Model{"ruin-chapel", {chapel.rest}, 0.f, chapel.surface, "stone"},
            Model{"ruin-well", {well.rest}, 0.f, well.surface, "stone"},
            Model{"farmhouse", {house.rest}, 0.f, house.surface, "plaster"}, // Kulisse, siehe farm.hpp
            Model{"farmhouse-2", {house2.rest}, 0.f, house2.surface, "plaster"},
            Model{"farmhouse-3", {house3.rest}, 0.f, house3.surface, "plaster"},
            Model{"barn", {barn.rest}, 0.f, barn.surface, "wood"},
            Model{"stable", {stable.rest}, 0.f, stable.surface, "wood"},
            Model{"windmill", farm::millFrames(mill.rest), 0.f, mill.surface, "wood"},
            Model{"water-mill", {farm::waterMillBody()}, 0.f}, Model{"mill-wheel", farm::millWheelFrames(), 0.f},
            Model{"way-out", {wayside::signpost()}, 0.f, {}, "stone"}, // am Straßenende der Orte
            Model{"land-gate", {landGate.rest}, 0.f, landGate.surface, "stone"}, // offene Welt, siehe wayside.hpp
            glowing("sign-errand", wayside::sign(false), {.30f, .20f, .02f}, false),
            glowing("sign-deliver", wayside::sign(true), {.30f, .20f, .02f}, false),
            glowing("lost-thing", wayside::lostThing(), {.10f, .07f, .02f}, false),
            Model{"haystack", {farm::haystack()}, 0.f},
            Model{"hay-cart", {farm::cart()}, 0.f},
            Model{"planwagen", {wagon::covered()}, 0.f}, Model{"kobelwagen", {wagon::coach()}, 0.f},
            Model{"horse", wagon::horse({.46f, .27f, .15f}, {.12f, .09f, .07f}, false), 0.f}, Model{"horse-walk", wagon::horse({.46f, .27f, .15f}, {.12f, .09f, .07f}, false, true), 1.5f},
            Model{"horse-grey", wagon::horse({.70f, .69f, .66f}, {.36f, .35f, .34f}, false), 0.f}, Model{"horse-grey-walk", wagon::horse({.70f, .69f, .66f}, {.36f, .35f, .34f}, false, true), 1.5f},
            Model{"horse-team", wagon::horse({.46f, .27f, .15f}, {.12f, .09f, .07f}, true), 0.f}, Model{"horse-team-2", wagon::horse({.24f, .16f, .11f}, {.70f, .62f, .46f}, true), 0.f},
            Model{"field-tools", {farm::tools()}, 0.f},
            Model{"paddock", {farm::paddock()}, 0.f},
            Model{"garden", {farm::garden()}, 0.f},
            Model{"scarecrow", {farm::scarecrow()}, 0.f},
            Model{"apple-tree", {farm::fruitTree(false)}, 0.f},
            Model{"blossom-tree", {farm::fruitTree(true)}, 0.f},
            Model{"hedge", {farm::hedge(0)}, 0.f},
            Model{"hedge-2", {farm::hedge(1)}, 0.f},
            Model{"cow", farm::cow(false), 0.f},
            Model{"cow-brown", farm::cow(true), 0.f},
            Model{"sheep", farm::sheep(), 0.f},
            Model{"chickens", farm::chickens(), 0.f}};
    auto sparse = distant.get();
    for (std::size_t i = 0; i < sparse.size(); ++i) models[i].distant = std::move(sparse[i]); // Zombie und Werfer: Gang, Sterben, Angriff
    { // Auch der einfache Zombie kann etwas tragen (worn.hpp), gemessen an einem groben Abdruck
        const auto places = worn::measured(zombie::sculpt().build(.03f, zombie::paint));
        models[0].sockets = worn::sockets(places, 16, zombie::walk, 16.f);
        models[1].sockets = worn::sockets(places, 10, zombie::die, 9.f);
        models[2].sockets = worn::sockets(places, 12, zombie::attack, 11.f);
    }
#if TD_HAS_NPC_MOTION
    for (auto& model : npc_transitions::models()) models.push_back(std::move(model));
#endif
    auto siegeParts = engine.get();
    models.push_back(Model{"siege", std::move(siegeParts.walk), siege::stride});
    models.push_back(Model{"siege-death", std::move(siegeParts.die), 0.f});
    models.push_back(Model{"siege-attack", std::move(siegeParts.attack), 0.f});
    models.push_back(Model{"siege-zombie", std::move(siegeParts.fly), 0.f});
    for (auto& model : figures.get()) models.push_back(std::move(model));
    for (auto& model : others.get()) models.push_back(std::move(model));
    for (auto& model : oberland::models()) models.push_back(std::move(model));
    for (auto& model : legends.get()) models.push_back(std::move(model));
    Model blaze{"oil-ditch-fire", trapmodels::burningGround(3.3f, .6f, 21, 1.9f), 0.f}; // der verkohlte Graben mit Flammen darin
    for (auto& frame : blaze.frames) fuhgl::render::sculpt::append(frame, barriers::oilDitch(true));
    models.push_back(std::move(blaze));
    for (auto& model : models) if (model.name == "flames") model.shine[0] = .12f, model.shine[1] = .02f, model.shine[2] = 0.f, model.besideEffect = true;
    for (auto& model : musikstadt::models()) models.push_back(std::move(model));
    for (auto& model : players.get()) models.push_back(std::move(model));
    for (auto& model : heroes.get()) models.push_back(std::move(model));
    for (auto& model : siegemodels::models()) models.push_back(std::move(model));
    for (auto& model : powermodels::models()) models.push_back(std::move(model));
    for (auto& model : storyart::models()) models.push_back(std::move(model));
    for (auto& model : folk.get()) models.push_back(std::move(model));
    for (auto& model : actors.get()) models.push_back(std::move(model));
    // Siedlung von heute (Level „Am Milmesgrund“), siehe siedlung.hpp und vorstadt.hpp
    for (auto& group : homes.get()) {
        models.push_back(Model{group.name, {std::move(group.rest)}, 0.f, std::move(group.plaster), group.name.rfind("pflaster-", 0) == 0 ? "brick" : "plaster"});
        if (!group.tiles.vertices.empty()) models.push_back(Model{group.name + "-dach", {fuhgl::render::MeshData{}}, 0.f, std::move(group.tiles), "clay-tiles"});
    }
    models.push_back(Model{rift, tutorialart::riftModel(tutorialart::RiftBody), 0.f});
    for (const auto& [name, part, light] : {std::tuple{"riss-licht", tutorialart::RiftLight, std::array<float, 3>{.05f, .26f, .015f}}, std::tuple{"riss-strudel", tutorialart::RiftVortex, std::array<float, 3>{.045f, .004f, .085f}}}) {
        Model glow{name, tutorialart::riftModel(part), 0.f};
        std::copy(light.begin(), light.end(), glow.shine);
        models.push_back(std::move(glow));
    }
    { // Schein aus dem Eingang der Gruft, siehe crypt.hpp
        Model glow{"crypt-light", {props::cryptLight()}, 0.f};
        for (const auto [i, value] : {std::pair{0, .10f}, {1, .42f}, {2, .05f}}) glow.shine[i] = value;
        models.push_back(std::move(glow));
    }
    for (auto& model : dragon::models()) models.push_back(std::move(model));
    { // Glut aus dem Eingang der Drachenhöhle
        Model glow{"cave-light", {props::caveLight()}, 0.f};
        for (const auto [i, value] : {std::pair{0, .55f}, {1, .20f}, {2, .03f}}) glow.shine[i] = value;
        models.push_back(std::move(glow));
    }
    models.push_back(Model{"zeiger", tutorialart::arrowModel(), 0.f});
    const auto street = [&](const char* name, fuhgl::render::MeshData mesh) { models.push_back(Model{name, {std::move(mesh)}, 0.f}); };
    models.push_back(Model{"strassenlaterne", {vorstadt::lantern()}, 0.f, {}, {}, 0.f, {{0.f, 4.9f, .9f}, {1.f, .84f, .62f}, 12.f, 17.f}});
    models.push_back(Model{"wohnmobil", {vorstadt::camper()}, 0.f, {}, {}, 0.f, props::flame(-.6f, 2.f, 9.f, 14.f)});
    street("zaun-latten", vorstadt::fence(0)); street("zaun-metall", vorstadt::fence(1)); street("mauer-niedrig", vorstadt::fence(2));
    street("hecke", vorstadt::hedge()); street("fichte", vorstadt::spruce()); street("laubbaum", vorstadt::broadleaf());
    street("auto-rot", vorstadt::car(0, {.62f, .07f, .06f})); street("auto-weiss", vorstadt::car(1, {.88f, .89f, .90f}));
    street("auto-blau", vorstadt::car(2, {.10f, .20f, .42f})); street("auto-grau", vorstadt::car(1, {.34f, .36f, .39f}));
    street("tonnen", vorstadt::bins()); street("briefkasten", vorstadt::mailbox()); street("pool", vorstadt::pool()); street("trampolin", vorstadt::trampoline());
    street("gewaechshaus", vorstadt::greenhouse()); street("schaukel", vorstadt::swing()); street("beet", vorstadt::bed()); street("sitzgruppe", vorstadt::seats());
    street("waescheleine", vorstadt::washing()); street("sandkasten", vorstadt::sandpit());
    for (auto& model : models) {
        model.materials = materials(model.name);
        standing(model);
    }
    return models;
}

// Kulisse an den Platzierungen des Levels; Fahne und Laternen bewegen sich (Bilder je Sekunde).
inline fuhgame::project::NativeSystem decoSystem() {
    using namespace fuhgame;
    struct Loop { double time = 0.0; int frames = 1; double rate = 0.0; };
    return {{"tower-defense.deco", entity::Phase::Fixed, -2, {entity::ComponentAccess::write<runtime::Prop>(), entity::ComponentAccess::write<runtime::Lamp>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                bool found = false;
                registry.each<Loop>([&](entity::Entity entity, Loop& loop) {
                    found = true;
                    loop.time += step.seconds;
                    registry.get<runtime::Prop>(entity)->frame = std::size_t(loop.time * loop.rate) % std::size_t(loop.frames);
                });
                if (found) return;
                const auto add = [&](const std::string& at, const char* model, int frames, double rate, double start, float light = 0.f) {
                    const auto entity = registry.create();
                    registry.emplace<Loop>(entity, Loop{start, frames, rate});
                    registry.emplace<runtime::Prop>(entity, runtime::Prop{at, model});
                    if (light > 0.f) {
                        runtime::Lamp lamp;
                        lamp.at = at;
                        lamp.intensity = light;
                        lamp.height = 7.f;
                        lamp.radius = 26.f;
                        registry.emplace<runtime::Lamp>(entity, lamp);
                    }
                };
                if (onTutorial(registry)) { // eine Straße von heute: keine Gräber und Fackeln, Riss und Pfeil stellt tutorial.hpp auf
                    add("base", "wohnmobil", 1, 0.0, 0.0);
                    for (int i = 1; i <= 5; ++i) add("tower-slot-" + std::to_string(i), "build-site", 1, 0.0, 0.0);
                    return;
                }
                // Jedes Level hat nur einen Teil dieser Orte; was fehlt, lässt die Engine weg.
                add("burg", "base", props::flagSteps, 10.0, 0.0, 16.f); // Adorf: kleine Burg mit Feuerschein
                add("bergfried", "castle-keep", 1, 0.0, 0.0);           // Osterburg
                add("altes-schloss", "castle-old-palace", 1, 0.0, 0.0);
                add("neues-schloss", "castle-new-palace", 1, 0.0, 0.0);
                for (int i = 1; i <= osterburg::wallPieces; ++i) add("ringmauer-" + std::to_string(i), "castle-wall", 1, 0.0, 0.0);
                for (int i = 1; i <= osterburg::wallTowers; ++i) add("mauerturm-" + std::to_string(i), "castle-tower", 1, 0.0, 0.0);
                for (int i = 1; i <= elsterberg::ruinWalls; ++i) // Burgruine Elsterberg, jede dritte Mauer weit ausgebrochen
                    add("ruinenmauer-" + std::to_string(i), i % 3 == 0 ? "ruin-wall-low" : "ruin-wall", 1, 0.0, 0.0);
                const char* towers[elsterberg::ruinTowers] = {"ruin-tower", "ruin-tower-rebuilt", "ruin-tower", "ruin-tower-low"};
                for (int i = 0; i < elsterberg::ruinTowers; ++i) add("ruinenturm-" + std::to_string(i + 1), towers[i], 1, 0.0, 0.0);
                add("hungerturm", "hunger-tower", 1, 0.0, 0.0);
                add("palas", "ruin-palas", 1, 0.0, 0.0);
                add("kapelle", "ruin-chapel", 1, 0.0, 0.0);
                add("brunnen", "ruin-well", 1, 0.0, 0.0);
                for (const char* at : {"fackel-1", "fackel-2"}) add(at, "torch", props::lanternSteps, 8.0, 0.0);
                int n = 0; // versetzt, damit die Laternen nicht im Takt flackern
                for (const char* at : {"waypoint-1", "waypoint-2", "waypoint-3", "waypoint-4"})
                    add(at, "lantern", props::lanternSteps, 8.0, .2 * ++n);
                for (const char* at : {"tower-slot-1", "tower-slot-2", "tower-slot-3", "tower-slot-4", "tower-slot-5"}) add(at, "build-site", 1, 0.0, 0.0);
                add("zombie-spawn", "graves", 1, 0.0, 0.0);
                // Das Tor glimmt giftig: Hier brechen die Zombies durch.
                const auto gate = registry.create();
                runtime::Lamp glow;
                glow.at = "zombie-spawn";
                glow.height = 1.2f;
                glow.color[0] = .35f; glow.color[1] = 1.f; glow.color[2] = .30f;
                glow.intensity = 14.f;
                glow.radius = 18.f;
                registry.emplace<runtime::Lamp>(gate, glow);
                if (const auto side = sides.find(currentLevel(registry).id); side != sides.end() && !onTutorial(registry) && !endlessGame(registry)) { // die zweite Seite
                    add(side->second.from.c_str(), "graves", 1, 0.0, 0.0);
                    glow.at = side->second.from;
                    registry.emplace<runtime::Lamp>(registry.create(), glow);
                }
            }};
}

} // namespace towerdefense
