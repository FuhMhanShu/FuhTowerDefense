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
struct Foes { std::set<std::string> struck; };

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
    out.obj["whirl"] = json(double(growth.whirlLeft));
    out.obj["cry"] = json(double(growth.cryLeft));
    for (int i = 0; i < heroBranches; ++i) out.obj["skill" + std::to_string(i)] = json(growth.learned[std::size_t(i)]);
    for (int i = 0; i < gearSlots; ++i) if (growth.worn[std::size_t(i)]) out.obj["worn" + std::to_string(i)] = gearJson(growth.worn[std::size_t(i)]);
    for (std::size_t i = 0; i < growth.bag.size(); ++i) out.obj["bag" + std::to_string(i)] = gearJson(growth.bag[i]);
    return out;
}
inline void readKept(const Json& from, Growth& growth) {
    readNumber(from, "xp", growth.xp);
    readNumber(from, "seed", growth.seed);
    readNumber(from, "whirl", growth.whirlLeft);
    readNumber(from, "cry", growth.cryLeft);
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

                if (growth.whirlLeft > whirlWait - .1f) // wer im Rundumschlag fällt, zählt für ihn
                    registry.each<runtime::Defeated>([&](entity::Entity, runtime::Defeated& event) { foes.struck.insert(event.id); });
                const int before = growth.level();
                std::vector<entity::Entity> done;
                std::vector<GearFind> finds;
                registry.each<Experience>([&](entity::Entity entity, Experience& gained) { growth.xp += gained.amount; done.push_back(entity); });
                registry.each<GearFind>([&](entity::Entity entity, GearFind& find) { finds.push_back(find); done.push_back(entity); });
                for (const auto entity : done) registry.destroy(entity);
                if (growth.level() > before) growth.message = "Stufe " + std::to_string(growth.level()) + "! Ein Punkt für dein Können";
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
                    if (auto& steps = growth.learned[std::size_t(branch)]; clock.pushed("learn-" + std::to_string(branch)) && growth.points() > 0 && steps < heroSkillLevels) {
                        ++steps;
                        growth.message = std::string(heroBranchNames[std::size_t(branch)]) + " " + std::to_string(steps) + " gelernt";
                    }
                for (std::size_t i = 0; i < std::size_t(bagSize); ++i)
                    if (clock.pushed("wear-" + std::to_string(i))) wearGear(growth, i);

                // Fähigkeiten
                const float seconds = float(step.seconds);
                for (float* left : {&growth.whirlLeft, &growth.cryLeft, &growth.cryActive}) *left = std::max(0.f, *left - seconds);
                const bool alive = hero.placed && hero.health > 0.f;
                if (clock.pushed("whirl") && alive && growth.whirlLeft <= 0.f && growth.level() >= whirlLevel) {
                    growth.whirlLeft = whirlWait;
                    runtime::Blast blow;
                    blow.point = hero.feet;
                    blow.radius = whirlRadius;
                    blow.damage = hero.damage * whirlDamage;
                    blow.push = whirlPush;
                    blow.impact = "hero-whirl";
                    registry.emplace<runtime::Blast>(registry.create(), std::move(blow));
                }
                if (clock.pushed("cry") && alive && growth.cryLeft <= 0.f && growth.level() >= cryLevel) {
                    growth.cryLeft = cryWait;
                    growth.cryActive = crySeconds;
                    runtime::Blast shout; // nur das Bild
                    shout.point = hero.feet;
                    shout.radius = shout.damage = 0.f;
                    shout.impact = "hero-cry";
                    registry.emplace<runtime::Blast>(registry.create(), std::move(shout));
                }
                *registry.get<Growth>(state) = std::move(growth);
                *registry.get<Foes>(state) = std::move(foes);
            }};
}

} // namespace towerdefense
