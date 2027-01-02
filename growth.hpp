// M5.4: Stufen, Können, Fähigkeiten und Ausrüstung des Helden im Spiel. Die Regeln stehen in gear.hpp.
// Erfahrung gibt es für Gegner, gegen die er selbst gekämpft hat, für Kisten und Fundorte.
#pragma once

#include "daycycle.hpp"
#include "gear.hpp"
#include "texts.hpp"

#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/hero.hpp>

#include <set>
#include <string>
#include <vector>

namespace towerdefense {

// S7.2: Stärke der rein optischen Reaktion (0..1), kein Spielwert.
// Wiederkehrende Zauberpulse bleiben ruhig; nur der Auftakt wird betont.
namespace combatFeedback {
inline constexpr float critical = .75f, hurt = .45f, whirl = .9f, bolt = .6f, thunder = 1.f;
// S7.3: Trefferpause in Sekunden, unabhängig von Kamera, Schaden und Zauberzeit.
inline constexpr float criticalHold = .065f, whirlHold = .060f, boltHold = .050f, thunderHold = .065f;
}


/// Der Ort, dessen Set man hier findet: oben wie unten derselbe.
inline std::string setPlace(const fuhgame::entity::Registry& registry) {
    const std::string id = currentLevel(registry).id;
    const int cellar = cellarOf(id);
    return cellar >= 0 ? cellars[std::size_t(cellar)].owner : id;
}

/// Von lootSystem, lairSystem und waveSystem; growthSystem nimmt sie im nächsten Schritt.
struct Experience { float amount = 0.f; };
struct GearFind { int depth = 0; int least = Common; };

/// Gegner, die er schon getroffen hat: Nur sie bringen Erfahrung.
struct Foes { std::set<std::string> struck; float cooldown = 0.f; };

/// Der Runenkreis: gleich danach heilen Türme und Mauern, die Wilma in der Nähe hat (mendSystem).
struct Mending { float share = 0.f; std::vector<std::string> places; };

inline Json gearJson(const GearItem& piece) {
    Json out = jsonObject();
    out.obj["slot"] = json(piece.slot);
    out.obj["rarity"] = json(piece.rarity);
    out.obj["kind"] = json(std::string(piece.type().id));
    out.obj["level"] = json(piece.level);
    if (piece.unique >= 0) out.obj["unique"] = json(std::string(uniqueKinds[std::size_t(piece.unique)].saved));
    if (piece.set >= 0) out.obj["set"] = json(std::string(gearSets[std::size_t(piece.set)].place));
    if (piece.x >= 0) out.obj["x"] = json(piece.x), out.obj["y"] = json(piece.y);
    if (piece.fresh) out.obj["fresh"] = json(1);
    for (int stat = 0; stat < gearStats; ++stat) out.obj["stat" + std::to_string(stat)] = json(double(piece.stats[std::size_t(stat)]));
    return out;
}
inline GearItem readGear(const Json& from) {
    GearItem piece;
    readNumber(from, "slot", piece.slot);
    readNumber(from, "rarity", piece.rarity);
    if (piece.slot < 0 || piece.slot >= gearSlots) return {};
    piece.rarity = std::clamp(piece.rarity, 0, int(rarities) - 1);
    piece.kind = firstKind(piece.slot); // ältere Spielstände kannten noch keine Grundtypen
    if (from.contains("kind")) if (const int kind = kindAt(from.at("kind").str.c_str()); kind >= 0 && gearKinds[std::size_t(kind)].slot == piece.slot) piece.kind = kind;
    if (from.contains("unique")) for (std::size_t i = 0; i < uniqueKinds.size(); ++i) if (from.at("unique").str == uniqueKinds[i].saved) piece.unique = int(i);
    if (from.contains("set")) for (std::size_t i = 0; i < gearSets.size(); ++i) if (from.at("set").str == gearSets[i].place) piece.set = int(i);
    readNumber(from, "level", piece.level);
    readNumber(from, "x", piece.x);
    readNumber(from, "y", piece.y);
    int fresh = 0;
    readNumber(from, "fresh", fresh);
    piece.fresh = fresh != 0;
    for (int stat = 0; stat < gearStats; ++stat) readNumber(from, ("stat" + std::to_string(stat)).c_str(), piece.stats[std::size_t(stat)]);
    return piece;
}
inline Json writeKept(const Growth& growth) {
    Json out = jsonObject();
    out.obj["xp"] = json(double(growth.xp));
    out.obj["seed"] = json(double(growth.seed));
    for (int i = 0; i < heroAbilities; ++i) out.obj[std::string("left-") + abilityKinds[std::size_t(i)].id] = json(double(growth.left[std::size_t(i)]));
    out.obj["rose"] = json(growth.rose);
    for (int i = 0; i < abilityPlaces; ++i) out.obj["place" + std::to_string(i)] = json(growth.places[std::size_t(i)]);
    out.obj["put"] = json(double(growth.put));
    for (int i = 0; i < heroBranches; ++i) out.obj["skill" + std::to_string(i)] = json(growth.learned[std::size_t(i)]);
    out.obj["class"] = json(growth.calling < 0 ? std::string() : std::string(callingKinds[std::size_t(growth.calling)].id));
    out.obj["relearned"] = json(growth.relearned);
    for (int i = 0; i < gearSlots; ++i) if (growth.worn[std::size_t(i)]) out.obj["worn" + std::to_string(i)] = gearJson(growth.worn[std::size_t(i)]);
    for (std::size_t i = 0; i < growth.bag.size(); ++i) out.obj["bag" + std::to_string(i)] = gearJson(growth.bag[i]);
    return out;
}
inline void readKept(const Json& from, Growth& growth) {
    readNumber(from, "xp", growth.xp);
    readNumber(from, "seed", growth.seed);
    for (int i = 0; i < heroAbilities; ++i) readNumber(from, (std::string("left-") + abilityKinds[std::size_t(i)].id).c_str(), growth.left[std::size_t(i)]);
    readNumber(from, "rose", growth.rose);
    for (int i = 0; i < abilityPlaces; ++i) readNumber(from, ("place" + std::to_string(i)).c_str(), growth.places[std::size_t(i)]);
    readNumber(from, "put", growth.put);
    for (int i = 0; i < heroBranches; ++i) {
        auto& steps = growth.learned[std::size_t(i)];
        readNumber(from, ("skill" + std::to_string(i)).c_str(), steps);
        steps = std::clamp(steps, 0, int(heroSkillLevels));
    }
    readNumber(from, "relearned", growth.relearned);
    if (from.contains("class")) growth.calling = callingOf(from.at("class").asString());
    else if (growth.learned[StormAspect] > 0 || growth.learned[ScoutAspect] > 0) growth.calling = growth.learned[StormAspect] >= growth.learned[ScoutAspect] ? Witch : Highwayman; // Spielstand mit vier Aspekten
    for (int i = 0; i < heroBranches; ++i) if (!growth.open(i)) growth.learned[std::size_t(i)] = 0; // diese Punkte sind wieder frei
    for (int i = 0; i < gearSlots; ++i)
        if (const std::string key = "worn" + std::to_string(i); from.contains(key))
            if (const GearItem piece = readGear(from.at(key)); piece.slot == i) growth.worn[std::size_t(i)] = piece;
    for (int i = 0; i < bagColumns * bagRows; ++i)
        if (const std::string key = "bag" + std::to_string(i); from.contains(key))
            if (GearItem piece = readGear(from.at(key))) {
                if (!bagFits(growth.bag, piece, piece.x, piece.y)) piece.x = piece.y = -1;
                if (piece.x < 0) stowGear(growth, piece); else growth.bag.push_back(piece);
            }
}

/// Welche Klassen sie kennt: Szenen mit `teaches`, die schon kamen. Im Hordensturm gibt es keine Geschichte, dort stehen alle offen.
inline unsigned taughtCallings(const fuhgame::entity::Registry& registry) {
    if (endlessGame(registry)) return (1u << heroCallings) - 1u;
    unsigned all = 0;
    const Story story = currentStory(registry);
    for (const auto& scene : scenes) if (!scene.teaches.empty() && story.seen.count(scene.id) && story.scene != scene.id) if (const int which = callingOf(scene.teaches); which >= 0) all |= 1u << which;
    return all;
}

inline Growth currentGrowth(const fuhgame::entity::Registry& registry) {
    Growth growth;
    bool found = false;
    registry.each<Growth>([&](fuhgame::entity::Entity, const Growth& value) { growth = value; found = true; });
    return found ? growth : kept<Growth>(registry, "growth"); // im allerersten Schritt
}
inline bool struckByHero(const fuhgame::entity::Registry& registry, const std::string& id) {
    bool struck = false;
    registry.each<Foes>([&](fuhgame::entity::Entity, const Foes& foes) { struck = foes.struck.count(id) > 0; });
    return struck;
}
inline void giveExperience(fuhgame::entity::Registry& registry, float amount) {
    if (amount > 0.f) registry.emplace<Experience>(registry.create(), Experience{amount});
}

inline HeroStats currentStats(const Growth& growth);  ///< held.hpp
inline float currentHealth(const Growth& growth); ///< volle Leben, held.hpp
/// Lohnt das Aufheben nicht: höchstens selten, kein Setteil und schwächer als das Getragene.
inline bool gearJunk(const Growth& growth, const GearItem& piece);

/// Gleich nach daySystem: liest dessen Knöpfe.
inline fuhgame::project::NativeSystem growthSystem() {
    using namespace fuhgame;
    return {{"tower-defense.growth", entity::Phase::Fixed, -2, {entity::ComponentAccess::write<Growth>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                entity::Entity state{};
                bool found = false;
                registry.each<Growth>([&](entity::Entity entity, Growth&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    registry.emplace<Growth>(state, kept<Growth>(registry, "growth"));
                    registry.emplace<Foes>(state, Foes{});
                    return;
                }
                Growth growth = *registry.get<Growth>(state);
                Foes foes = *registry.get<Foes>(state);
                const Clock clock = currentClock(registry);
                runtime::Hero hero;
                registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& value) { hero = value; });
                if (!hero.striking.empty()) foes.struck.insert(hero.striking);
                if (clock.phase == Phase::Day && clock.time < 1.0) foes.struck.clear();

                const auto fresh = [&](HeroAbility ability) { return growth.left[ability] > growth.wait(ability) - .1f; };
                if (fresh(Whirl) || fresh(Bolt) || fresh(Net) || growth.active[Flask] > 0.f || growth.active[Mist] > 0.f || growth.active[BladeStorm] > 0.f || growth.active[Thunder] > 0.f) // wer durch ihre Fähigkeiten fällt, zählt für sie
                    registry.each<runtime::Defeated>([&](entity::Entity, runtime::Defeated& event) { foes.struck.insert(event.id); });
                const auto earn = [&](int gold) { if (gold > 0) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{"game.gold", double(gold)}); };
                const int before = growth.level();
                std::vector<entity::Entity> done;
                std::vector<GearFind> finds;
                registry.each<Experience>([&](entity::Entity entity, Experience& gained) { growth.xp += gained.amount; done.push_back(entity); });
                registry.each<GearFind>([&](entity::Entity entity, GearFind& find) { finds.push_back(find); done.push_back(entity); });
                for (const auto entity : done) registry.destroy(entity);
                if (growth.level() > before) growth.message = tr("hero.level-up", {{"level", growth.level()}});
                for (const auto& find : finds) {
                    growth.seed ^= std::uint32_t(hero.walked * 100.f); // jeder Weg ein anderer Fund
                    const int slot = missingSlot(growth);
                    const GearItem piece = findGear(growth.seed, FindWish{find.depth, find.least, slot, growth.level(), setPlace(registry)});
                    growth.message = tr("gear.found", {{"item", gearName(piece)}, {"rarity", gearRarity(piece)}});
                    if (const int gold = takeGear(growth, piece); gold > 0) {
                        growth.message += tr("gear.found-full", {{"gold", gold}});
                        earn(gold);
                    }
                }

                if (const unsigned taught = taughtCallings(registry) | (growth.calling >= 0 ? 1u << growth.calling : 0u); taught != growth.taught) {
                    growth.taught = taught;
                }
                // Ansichten: K und I auf und zu; ein Klick in die Welt schließt sie.
                const auto lastView = growth.view;
                const auto toggle = [&](Growth::View view) { growth.view = growth.view == view ? Growth::Plain : view; };
                if (clock.pushed("hero-skills")) toggle(Growth::SkillView);
                if (clock.pushed("gear")) toggle(Growth::GearView);
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked&) { growth.view = Growth::Plain; });
                for (int i = 0; i < heroCallings; ++i) {
                    if (clock.pushed(std::string("class-") + callingKinds[std::size_t(i)].id)) growth.look = i;
                    if (!clock.pushed(std::string("choose-") + callingKinds[std::size_t(i)].id) || clock.phase != Phase::Day || !growth.mayChoose(i, clock.day)) continue;
                    if (growth.calling >= 0) growth.relearned = clock.day;
                    growth.choose(i);
                    growth.look = -1, growth.branch = callingKinds[std::size_t(i)].ways[0], growth.rank = 1;
                    growth.message = tr("class.chosen", {{"class", callingKinds[std::size_t(i)].name}});
                }
                if (clock.pushed("class-change")) growth.look = growth.look < 0 ? std::max(0, growth.calling) : -1;
                for (int branch = 0; branch < heroBranches; ++branch)
                    for (int rank = 1; rank <= heroSkillLevels; ++rank)
                        if (clock.pushed("aspect-" + std::to_string(branch) + "-" + std::to_string(rank)) && growth.open(branch)) growth.branch = branch, growth.rank = rank, growth.look = -1;
                for (int branch = 0; branch < heroBranches; ++branch)
                    if (auto& steps = growth.learned[std::size_t(branch)]; clock.pushed("learn-" + std::to_string(branch)) && growth.open(branch) && growth.points() > 0 && steps < heroSkillLevels) {
                        ++steps;
                        growth.branch = branch;
                        growth.rank = std::min(steps + 1, heroSkillLevels);
                        growth.message = tr("aspect.branch-rank", {{"aspect", heroBranchNames[std::size_t(branch)]}, {"rank", steps}});
                        for (const auto& kind : abilityKinds)
                            if (kind.branch == branch && kind.rank == steps) growth.message += ": " + kind.name.str() + (growth.settlePlaces(), growth.placeOf(HeroAbility(&kind - abilityKinds.data())) >= 0 ? " (" + std::to_string(growth.placeOf(HeroAbility(&kind - abilityKinds.data())) + 1) + ")" : " (" + shownKey(kind.key) + ")");
                        if (steps == heroSkillLevels) growth.message += ": " + masteryNames[std::size_t(branch)].str();
                    }
                for (int i = 0; i < heroAbilities; ++i) if (clock.pushed(std::string("place-") + abilityKinds[std::size_t(i)].id)) growth.movePlace(HeroAbility(i));
                growth.settlePlaces();
                // Inventar: Linksklick legt an oder ab, Rechtsklick verkauft.
                if (growth.view == Growth::GearView) {
                    const auto sold = [&](int gold, const std::string& what) { if (gold > 0) growth.message = tr("gear.sold", {{"what", what}, {"gold", gold}}), earn(gold); };
                    for (int slot = 0; slot < gearSlots; ++slot)
                        if (clock.pushed("worn-" + std::to_string(slot))) sold(dropGear(growth, slot), tr("gear.bag-full"));
                    for (std::size_t i = 0; i < growth.bag.size(); ++i) { // ein Klick je Schritt, die Nummern rücken nach
                        if (clock.pushed("bag-" + std::to_string(i))) { sold(wearGear(growth, i), tr("gear.bag-full")); break; }
                        if (clock.pushed("bag-" + std::to_string(i) + ".alt")) { const std::string name = gearName(growth.bag[i]); sold(sellGear(growth, i), tr("gear.one-sold", {{"item", name}})); break; }
                    }
                    if (clock.pushed("bag-tidy")) bagTidy(growth.bag);
                    if (clock.pushed("bag-clear")) { // Gewöhnliches und Seltenes, das sie nicht stärker macht
                        int gold = 0, count = 0;
                        for (std::size_t i = growth.bag.size(); i-- > 0;)
                            if (gearJunk(growth, growth.bag[i])) gold += sellGear(growth, i), ++count;
                        sold(gold, trn("gear.pieces-sold", count));
                    }
                }
                if (growth.view != Growth::GearView && lastView == Growth::GearView) { // angesehen
                    for (auto& piece : growth.bag) piece.fresh = false;
                    for (auto& piece : growth.worn) piece.fresh = false;
                }
                registry.each<Clock>([&](entity::Entity, Clock& value) { value.reading = growth.view != Growth::Plain; }); // am Tag steht dabei die Zeit

                // Fähigkeiten
                const float seconds = float(step.seconds);
                for (int i = 0; i < heroAbilities; ++i)
                    for (float* time : {&growth.left[std::size_t(i)], &growth.active[std::size_t(i)]}) *time = std::max(0.f, *time - seconds);
                const bool alive = hero.placed && hero.health > 0.f;
                if (!alive) growth.active = {};
                const auto blast = [&](fuhgl::math::Vec3 at, const AbilityValues& values, float power, const char* impact, float cameraKick = 0.f, float hitstopSeconds = 0.f) {
                    runtime::Blast blow;
                    blow.point = at;
                    blow.radius = values.radius;
                    blow.damage = hero.damage * values.damage * power;
                    blow.push = values.push;
                    blow.impact = impact;
                    blow.cameraKick = cameraKick;
                    blow.hitstopSeconds = hitstopSeconds;
                    if (std::string(impact) == "hero-bolt") blow.flames.seconds = .2f, blow.flames.damage = 0.f; // zündet Öl an, sonst nichts
                    registry.emplace<runtime::Blast>(registry.create(), std::move(blow));
                };
                const auto picture = [&](fuhgl::math::Vec3 at, const char* impact) { blast(at, AbilityValues{}, 0.f, impact); };
                const auto strike = [&](const runtime::Hero::Seen& foe, float damage, float cameraKick = 0.f, float hitstopSeconds = 0.f) {
                    registry.emplace<runtime::Strike>(registry.create(), runtime::Strike{foe.id, damage, {}, false, cameraKick, hitstopSeconds});
                    foes.struck.insert(foe.id);
                };
                const auto use = [&](HeroAbility ability) {
                    const int place = growth.placeOf(ability);
                    if (!(clock.pushed(abilityKinds[std::size_t(ability)].id) || clock.pushed(std::string("ability-") + abilityKinds[std::size_t(ability)].key) || (place >= 0 && clock.pushed("slot-" + std::to_string(place + 1)))) || !alive || growth.left[ability] > 0.f || !growth.knows(ability)) return false;
                    if ((ability == Bolt || ability == Thunder || ability == Flask) && hero.seen.empty()) { growth.message = tr("hero.no-undead"); return false; }
                    growth.left[ability] = growth.wait(ability);
                    growth.active[ability] = abilityValues[ability].seconds;
                    growth.beat[ability] = 0.f;
                    return true;
                };
                const auto beats = [&](HeroAbility ability) { // alle paar Zehntel ein Schlag, solange sie wirkt
                    if (growth.active[ability] <= 0.f) return false;
                    if ((growth.beat[ability] -= seconds) > 0.f) return false;
                    growth.beat[ability] += abilityValues[ability].beat;
                    return true;
                };
                if (use(Whirl)) blast(hero.feet, abilityValues[Whirl], growth.power(Whirl), "hero-whirl", combatFeedback::whirl, combatFeedback::whirlHold);
                use(BladeStorm);
                if (beats(BladeStorm)) blast(hero.feet, abilityValues[BladeStorm], growth.power(BladeStorm), "hero-whirl");
                if (use(Bolt)) {
                    const auto& values = abilityValues[Bolt];
                    for (std::size_t i = 0; i < std::min<std::size_t>(hero.seen.size(), std::size_t(values.targets)); ++i) {
                        strike(hero.seen[i], hero.damage * values.damage * growth.power(Bolt), combatFeedback::bolt, combatFeedback::boltHold);
                        picture(hero.seen[i].feet, "hero-bolt");
                    }
                }
                const bool thunderStarted = use(Thunder);
                if (beats(Thunder))
                    for (int i = 0; i < abilityValues[Thunder].targets && !hero.seen.empty(); ++i) {
                        const auto& foe = hero.seen[std::min(hero.seen.size() - 1, std::size_t(roll(growth.seed) * float(hero.seen.size())))];
                        foes.struck.insert(foe.id);
                        blast(foe.feet, abilityValues[Thunder], growth.power(Thunder), "hero-bolt", thunderStarted ? combatFeedback::thunder : 0.f,
                              thunderStarted ? combatFeedback::thunderHold : 0.f);
                    }
                if (use(Cry)) picture(hero.feet, "hero-cry");
                if (use(Circle)) {
                    picture(hero.feet, "hero-circle");
                    const float share = abilityValues[Circle].share * growth.power(Circle);
                    registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& value) { value.health = std::min(currentHealth(growth), value.health + share * currentHealth(growth)); });
                    registry.emplace<Mending>(registry.create(), Mending{share, hero.nearby});
                }
                if (use(Flask)) { // Glas zerspringt, der Boden brennt
                    const auto& values = abilityValues[Flask];
                    const std::size_t throws = std::size_t(growth.mastered(BrewAspect) ? masterFlasks : values.targets);
                    std::vector<fuhgl::math::Vec3> spots; // nicht alle auf denselben Fleck
                    for (const auto& foe : hero.seen) {
                        if (spots.size() >= throws || foe.distance > values.reach) break;
                        if (std::any_of(spots.begin(), spots.end(), [&](const auto& spot) { return length(spot - foe.feet) < values.radius; })) continue;
                        spots.push_back(foe.feet);
                        foes.struck.insert(foe.id);
                        blast(foe.feet, values, growth.power(Flask), "fire-hit", combatFeedback::bolt, combatFeedback::boltHold);
                        runtime::Fire fire;
                        fire.point = foe.feet;
                        fire.radius = values.radius;
                        fire.seconds = values.seconds;
                        fire.flames.seconds = 2.f;
                        fire.flames.damage = hero.damage * values.share * growth.power(Flask);
                        fire.model = "roller-fire";
                        registry.emplace<runtime::Fire>(registry.create(), std::move(fire));
                    }
                }
                use(Mist);
                if (beats(Mist)) {
                    const auto& values = abilityValues[Mist];
                    runtime::Blast cloud;
                    cloud.point = hero.feet;
                    cloud.radius = values.radius;
                    cloud.damage = hero.damage * values.damage * growth.power(Mist);
                    cloud.slow = values.share;
                    cloud.slowSeconds = values.beat + .6f;
                    cloud.impact = "hero-mist";
                    registry.emplace<runtime::Blast>(registry.create(), std::move(cloud));
                }
                if (use(Ambush)) picture(hero.feet, "hero-wind");
                if (use(Net)) {
                    const auto& values = abilityValues[Net];
                    runtime::Blast net;
                    net.point = hero.feet;
                    net.radius = values.radius;
                    net.damage = hero.damage * values.damage * growth.power(Net);
                    net.slow = values.share;
                    net.slowSeconds = values.seconds * growth.power(Net);
                    net.impact = "hero-net";
                    registry.emplace<runtime::Blast>(registry.create(), std::move(net));
                }
                if (use(Dash)) picture(hero.feet, "hero-wind");
                if (use(Haul)) picture(hero.feet, "hero-gold");

                // Jeder ihrer Hiebe: Funken springen über, die Meisterin der Klinge heilt sich.
                if (alive && !hero.striking.empty() && hero.cooldown > foes.cooldown + .05f) {
                    const float spark = skillSpark[std::size_t(growth.learned[StormAspect])];
                    int jumps = spark > 0.f ? 1 + growth.learned[StormAspect] / 3 : 0;
                    for (const auto& foe : hero.seen) {
                        if (jumps <= 0 || foe.distance > 6.f) break;
                        if (foe.id == hero.striking) continue;
                        strike(foe, hero.damage * spark);
                        picture(foe.feet, "hero-spark");
                        --jumps;
                    }
                    const auto& special = gearPowerValues;
                    ++growth.hits;
                    if (growth.has(SparkPower)) // zum nächsten Nachbarn
                        for (const auto& foe : hero.seen) {
                            if (foe.distance > 6.f) break;
                            if (foe.id == hero.striking) continue;
                            strike(foe, hero.damage * special.spark);
                            picture(foe.feet, "hero-spark");
                            break;
                        }
                    if (growth.has(WhirlPower) && growth.hits % special.whirlEvery == 0) blast(hero.feet, abilityValues[Whirl], 1.f, "hero-whirl");
                    if (growth.has(FlamePower) && growth.hits % special.flameEvery == 0)
                        for (const auto& foe : hero.seen)
                            if (foe.id == hero.striking) {
                                runtime::Blast fire;
                                fire.point = foe.feet;
                                fire.radius = 2.5f;
                                fire.damage = hero.damage * .5f;
                                fire.impact = "fire-hit";
                                fire.flames.seconds = 3.f;
                                fire.flames.damage = hero.damage * .3f;
                                registry.emplace<runtime::Blast>(registry.create(), std::move(fire));
                                break;
                            }
                    if (const float healed = currentStats(growth).leech; healed > 0.f) registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& value) { value.health = std::min(currentHealth(growth), value.health + healed); });
                }
                foes.cooldown = hero.cooldown;
                if (alive && growth.has(StormPower) && (growth.storm -= seconds) <= 0.f) // nur, wenn jemand nah genug ist
                    if (!hero.seen.empty() && hero.seen.front().distance < 10.f) {
                        growth.storm = gearPowerValues.stormSeconds;
                        strike(hero.seen.front(), hero.damage * abilityValues[Bolt].damage);
                        picture(hero.seen.front().feet, "hero-bolt");
                    }
                if (hero.placed && hero.health <= 0.f && hero.time > 1.5f && (growth.mastered(GuardAspect) || growth.has(RisePower)) && growth.rose != clock.day) {
                    growth.rose = clock.day;
                    growth.message = tr("hero.rises");
                    picture(hero.feet, "hero-circle");
                    registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& value) {
                        value.health = std::max(growth.mastered(GuardAspect) ? riseHealth : 0.f, growth.has(RisePower) ? gearPowerValues.rise : 0.f) * currentHealth(growth);
                        value.time = 0.f;
                    });
                }
                *registry.get<Growth>(state) = std::move(growth);
                *registry.get<Foes>(state) = std::move(foes);
            }};
}

} // namespace towerdefense
