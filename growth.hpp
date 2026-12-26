// M5.4: Stufen, Können, Fähigkeiten und Ausrüstung des Helden im Spiel. Die Regeln stehen in gear.hpp.
// Erfahrung gibt es für Gegner, gegen die er selbst gekämpft hat, für Kisten und Fundorte.
#pragma once

#include "daycycle.hpp"
#include "gear.hpp"

#include <fuhgame/runtime/combat.hpp>
#include <fuhgame/runtime/hero.hpp>

#include <set>
#include <string>
#include <vector>

namespace towerdefense {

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
    for (int stat = 0; stat < gearStats; ++stat) out.obj["stat" + std::to_string(stat)] = json(double(piece.stats[std::size_t(stat)]));
    return out;
}
inline GearItem readGear(const Json& from) {
    GearItem piece;
    readNumber(from, "slot", piece.slot);
    readNumber(from, "rarity", piece.rarity);
    if (piece.slot < 0 || piece.slot >= gearSlots) return {};
    piece.rarity = std::clamp(piece.rarity, 0, int(rarities) - 1);
    for (int stat = 0; stat < gearStats; ++stat) readNumber(from, ("stat" + std::to_string(stat)).c_str(), piece.stats[std::size_t(stat)]);
    return piece;
}
inline Json writeKept(const Growth& growth) {
    Json out = jsonObject();
    out.obj["xp"] = json(double(growth.xp));
    out.obj["seed"] = json(double(growth.seed));
    for (int i = 0; i < heroAbilities; ++i) out.obj[std::string("left-") + abilityKinds[std::size_t(i)].id] = json(double(growth.left[std::size_t(i)]));
    out.obj["rose"] = json(growth.rose);
    for (int i = 0; i < heroBranches; ++i) out.obj["skill" + std::to_string(i)] = json(growth.learned[std::size_t(i)]);
    for (int i = 0; i < gearSlots; ++i) if (growth.worn[std::size_t(i)]) out.obj["worn" + std::to_string(i)] = gearJson(growth.worn[std::size_t(i)]);
    for (std::size_t i = 0; i < growth.bag.size(); ++i) out.obj["bag" + std::to_string(i)] = gearJson(growth.bag[i]);
    return out;
}
inline void readKept(const Json& from, Growth& growth) {
    readNumber(from, "xp", growth.xp);
    readNumber(from, "seed", growth.seed);
    for (int i = 0; i < heroAbilities; ++i) readNumber(from, (std::string("left-") + abilityKinds[std::size_t(i)].id).c_str(), growth.left[std::size_t(i)]);
    readNumber(from, "rose", growth.rose);
    for (int i = 0; i < heroBranches; ++i) {
        auto& steps = growth.learned[std::size_t(i)];
        readNumber(from, ("skill" + std::to_string(i)).c_str(), steps);
        steps = std::clamp(steps, 0, int(heroSkillLevels));
    }
    for (int i = 0; i < gearSlots; ++i)
        if (const std::string key = "worn" + std::to_string(i); from.contains(key))
            if (const GearItem piece = readGear(from.at(key)); piece.slot == i) growth.worn[std::size_t(i)] = piece;
    for (int i = 0; i < bagSize; ++i)
        if (const std::string key = "bag" + std::to_string(i); from.contains(key))
            if (const GearItem piece = readGear(from.at(key))) growth.bag.push_back(piece);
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

inline float currentHealth(const Growth& growth); ///< volle Leben, held.hpp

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
                if (fresh(Whirl) || fresh(Bolt) || growth.active[BladeStorm] > 0.f || growth.active[Thunder] > 0.f) // wer durch ihre Fähigkeiten fällt, zählt für sie
                    registry.each<runtime::Defeated>([&](entity::Entity, runtime::Defeated& event) { foes.struck.insert(event.id); });
                const int before = growth.level();
                std::vector<entity::Entity> done;
                std::vector<GearFind> finds;
                registry.each<Experience>([&](entity::Entity entity, Experience& gained) { growth.xp += gained.amount; done.push_back(entity); });
                registry.each<GearFind>([&](entity::Entity entity, GearFind& find) { finds.push_back(find); done.push_back(entity); });
                for (const auto entity : done) registry.destroy(entity);
                if (growth.level() > before) growth.message = "Stufe " + std::to_string(growth.level()) + "! Ein Punkt für deine Aspekte (K)";
                for (const auto& find : finds) {
                    growth.seed ^= std::uint32_t(hero.walked * 100.f); // jeder Weg ein anderer Fund
                    const GearItem piece = findGear(growth.seed, find.depth, find.least, missingSlot(growth));
                    growth.message = std::string("Gefunden: ") + piece.name() + " (" + rarityNames[std::size_t(piece.rarity)] + ")";
                    if (const int gold = takeGear(growth, piece); gold > 0) {
                        growth.message += ", Tasche voll: +" + std::to_string(gold) + " Gold";
                        registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{"game.gold", double(gold)});
                    }
                }

                // Ansichten: K und I auf und zu; ein Klick in die Welt schließt sie.
                const auto toggle = [&](Growth::View view) { growth.view = growth.view == view ? Growth::Plain : view; };
                if (clock.pushed("hero-skills")) toggle(Growth::SkillView);
                if (clock.pushed("gear")) toggle(Growth::GearView);
                registry.each<runtime::Picked>([&](entity::Entity, runtime::Picked&) { growth.view = Growth::Plain; });
                for (int branch = 0; branch < heroBranches; ++branch)
                    for (int rank = 1; rank <= heroSkillLevels; ++rank)
                        if (clock.pushed("aspect-" + std::to_string(branch) + "-" + std::to_string(rank))) growth.branch = branch, growth.rank = rank;
                for (int branch = 0; branch < heroBranches; ++branch)
                    if (auto& steps = growth.learned[std::size_t(branch)]; clock.pushed("learn-" + std::to_string(branch)) && growth.points() > 0 && steps < heroSkillLevels) {
                        ++steps;
                        growth.branch = branch;
                        growth.rank = std::min(steps + 1, heroSkillLevels);
                        growth.message = std::string(heroBranchNames[std::size_t(branch)]) + ", Rang " + std::to_string(steps);
                        for (const auto& kind : abilityKinds)
                            if (kind.branch == branch && kind.rank == steps) growth.message += std::string(": ") + kind.name + " (" + kind.key + ")";
                        if (steps == heroSkillLevels) growth.message += std::string(": ") + masteryNames[std::size_t(branch)];
                    }
                for (std::size_t i = 0; i < std::size_t(bagSize); ++i)
                    if (clock.pushed("wear-" + std::to_string(i))) wearGear(growth, i);

                // Fähigkeiten
                const float seconds = float(step.seconds);
                for (int i = 0; i < heroAbilities; ++i)
                    for (float* time : {&growth.left[std::size_t(i)], &growth.active[std::size_t(i)]}) *time = std::max(0.f, *time - seconds);
                const bool alive = hero.placed && hero.health > 0.f;
                if (!alive) growth.active = {};
                const auto blast = [&](fuhgl::math::Vec3 at, const AbilityValues& values, float power, const char* impact) {
                    runtime::Blast blow;
                    blow.point = at;
                    blow.radius = values.radius;
                    blow.damage = hero.damage * values.damage * power;
                    blow.push = values.push;
                    blow.impact = impact;
                    if (std::string(impact) == "hero-bolt") blow.flames.seconds = .2f, blow.flames.damage = 0.f; // zündet Öl an, sonst nichts
                    registry.emplace<runtime::Blast>(registry.create(), std::move(blow));
                };
                const auto picture = [&](fuhgl::math::Vec3 at, const char* impact) { blast(at, AbilityValues{}, 0.f, impact); };
                const auto strike = [&](const runtime::Hero::Seen& foe, float damage) {
                    registry.emplace<runtime::Strike>(registry.create(), runtime::Strike{foe.id, damage, {}});
                    foes.struck.insert(foe.id);
                };
                const auto use = [&](HeroAbility ability) {
                    if (!clock.pushed(abilityKinds[std::size_t(ability)].id) || !alive || growth.left[ability] > 0.f || !growth.knows(ability)) return false;
                    if ((ability == Bolt || ability == Thunder) && hero.seen.empty()) { growth.message = "Kein Untoter in Sicht"; return false; }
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
                if (use(Whirl)) blast(hero.feet, abilityValues[Whirl], growth.power(Whirl), "hero-whirl");
                use(BladeStorm);
                if (beats(BladeStorm)) blast(hero.feet, abilityValues[BladeStorm], growth.power(BladeStorm), "hero-whirl");
                if (use(Bolt)) {
                    const auto& values = abilityValues[Bolt];
                    for (std::size_t i = 0; i < std::min<std::size_t>(hero.seen.size(), std::size_t(values.targets)); ++i) {
                        strike(hero.seen[i], hero.damage * values.damage * growth.power(Bolt));
                        picture(hero.seen[i].feet, "hero-bolt");
                    }
                }
                use(Thunder);
                if (beats(Thunder))
                    for (int i = 0; i < abilityValues[Thunder].targets && !hero.seen.empty(); ++i) {
                        const auto& foe = hero.seen[std::min(hero.seen.size() - 1, std::size_t(roll(growth.seed) * float(hero.seen.size())))];
                        foes.struck.insert(foe.id);
                        blast(foe.feet, abilityValues[Thunder], growth.power(Thunder), "hero-bolt");
                    }
                if (use(Cry)) picture(hero.feet, "hero-cry");
                if (use(Circle)) {
                    picture(hero.feet, "hero-circle");
                    const float share = abilityValues[Circle].share * growth.power(Circle);
                    registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& value) { value.health = std::min(currentHealth(growth), value.health + share * currentHealth(growth)); });
                    registry.emplace<Mending>(registry.create(), Mending{share, hero.nearby});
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
                    if (growth.mastered(BladeAspect)) registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& value) { value.health = std::min(currentHealth(growth), value.health + leech); });
                }
                foes.cooldown = hero.cooldown;
                if (hero.placed && hero.health <= 0.f && hero.time > 1.5f && growth.mastered(GuardAspect) && growth.rose != clock.day) {
                    growth.rose = clock.day;
                    growth.message = "Die Walküre steht wieder auf!";
                    picture(hero.feet, "hero-circle");
                    registry.each<runtime::Hero>([&](entity::Entity, runtime::Hero& value) {
                        value.health = riseHealth * currentHealth(growth);
                        value.time = 0.f;
                    });
                }
                *registry.get<Growth>(state) = std::move(growth);
                *registry.get<Foes>(state) = std::move(foes);
            }};
}

} // namespace towerdefense
