// Stufen, Können und Ausrüstung des Helden (gear.hpp) mit den Zahlen aus balance.json.
#include "../balance.hpp"

#include <iostream>
#include <map>
#include <set>
#include <string>

int main() {
    using namespace towerdefense;
    std::string error;
    if (!loadBalance("balance.json", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
    int failures = 0;
    const auto check = [&](bool ok, const char* what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    const HeroStats base{heroHealth, heroDamage, heroInterval, heroSpeed, heroRest, 0.f, 1.f};
    Growth growth;
    check(growth.level() == 1 && growth.points() == 0 && growth.progress() == 0.f && heroStats(base, growth).damage == heroDamage, "Anfang");
    growth.xp = levelXp[0];
    check(growth.level() == 2 && growth.points() == 1, "erster Aufstieg");
    growth.xp = 1e6f;
    check(growth.level() == heroTopLevel && growth.points() == heroTopLevel - 1 && growth.progress() == 1.f, "Höchststufe");
    check(heroTopLevel - 1 < heroBranches * heroSkillLevels && heroTopLevel - 1 >= 3 * heroSkillLevels, "eine Wahl bleibt bis zum Schluss");
    // Jede Stufe jedes Zweigs bringt etwas und schadet nie.
    for (int branch = 0; branch < heroBranches; ++branch)
        for (int level = 1; level <= heroSkillLevels; ++level) {
            Growth less, more;
            less.learned[std::size_t(branch)] = level - 1;
            more.learned[std::size_t(branch)] = level;
            const auto a = heroStats(base, less), b = heroStats(base, more);
            check(b.damage >= a.damage && b.health >= a.health && b.speed >= a.speed && b.rest >= a.rest && b.loot >= a.loot && b.armour >= a.armour, "Können schadet nicht");
            check(b.damage > a.damage || b.speed > a.speed || b.health > a.health || skillSpark[std::size_t(level)] > skillSpark[std::size_t(level - 1)], "jeder Rang bringt etwas");
        }
    // Fähigkeiten: Rang 1 und 3, jeder weitere Rang macht sie stärker; Tasten und Namen kommen nur einmal vor.
    std::set<std::string> keys, names;
    for (int i = 0; i < heroAbilities; ++i) {
        const auto& kind = abilityKinds[std::size_t(i)];
        const auto ability = HeroAbility(i);
        check(keys.insert(kind.key).second && names.insert(kind.id).second && std::string("NTBKLIHVMRWASDCE").find(kind.key) == std::string::npos, "eigene, freie Taste");
        Growth now;
        auto& rank = now.learned[std::size_t(kind.branch)];
        rank = kind.rank - 1;
        check(!now.knows(ability), "noch nicht gelernt");
        rank = kind.rank;
        check(now.knows(ability) && now.power(ability) == 1.f && now.wait(ability) > 0.f, "gelernt");
        rank = heroSkillLevels;
        check(now.power(ability) > 1.f && now.mastered(kind.branch), "stärker mit jedem Rang");
        check(abilityValues[std::size_t(i)].seconds < now.wait(ability), "wirkt nicht ohne Pause");
        Growth quick = now;
        quick.learned[StormAspect] = heroSkillLevels;
        now.learned[StormAspect] = std::min(now.learned[StormAspect], heroSkillLevels - 1);
        check(quick.wait(ability) < now.wait(ability), "Gewitterherz lädt schneller nach");
    }
    // Funde: gleiche Saat, gleiches Stück; weiter draußen seltener; jede Seltenheit hat ihre Zahl an Eigenschaften.
    std::uint32_t one = 7, two = 7;
    check(findGear(one, 2).stats == findGear(two, 2).stats && one == two, "gleiche Saat, gleicher Fund");
    std::array<std::array<int, rarities>, 6> count{};
    std::map<int, int> slots;
    std::array<double, rarities> worth{};
    std::array<int, rarities> pieces{};
    std::uint32_t seed = 99;
    for (int depth = 0; depth < 6; ++depth)
        for (int i = 0; i < 4000; ++i) {
            const GearItem piece = findGear(seed, depth);
            ++count[std::size_t(depth)][std::size_t(piece.rarity)];
            ++slots[piece.slot];
            worth[std::size_t(piece.rarity)] += gearWorth(piece);
            ++pieces[std::size_t(piece.rarity)];
            const int stats = int(std::count_if(piece.stats.begin(), piece.stats.end(), [](float v) { return v > 0.f; }));
            check(stats == std::min(int(gearStats), 1 + piece.rarity + (piece.slot == ArmourGear)), "Zahl der Eigenschaften");
            if (failures) return 1;
        }
    check(count[0][Common] > 2200 && count[0][Unique] > 20 && count[0][Unique] < 160, "nah: meist gewöhnlich");
    check(count[5][Rare] + count[5][Epic] + count[5][Unique] > count[0][Rare] + count[0][Epic] + count[0][Unique] + 800, "weit draußen seltener");
    check(slots[WeaponGear] > 6000 && slots[ArmourGear] > 6000 && slots[BagGear] > 6000, "alle drei Plätze");
    for (int r = 1; r < rarities; ++r) check(worth[std::size_t(r)] / pieces[std::size_t(r)] > 1.3 * worth[std::size_t(r - 1)] / pieces[std::size_t(r - 1)], "seltener ist im Schnitt deutlich besser");
    std::cout << "gewöhnlich/selten/episch/einzigartig nah " << count[0][0] << '/' << count[0][1] << '/' << count[0][2] << '/' << count[0][3]
              << ", weit " << count[5][0] << '/' << count[5][1] << '/' << count[5][2] << '/' << count[5][3] << '\n';
    check(findGear(seed, 0, Epic).rarity >= Epic, "Mindestseltenheit");
    int together = 0; // nach fünf Funden hat er meist Waffe, Rüstung und Tasche
    for (int i = 0; i < 1000; ++i) {
        Growth fresh;
        fresh.seed = std::uint32_t(i) * 7919u + 1u;
        for (int k = 0; k < 5; ++k) { const int slot = missingSlot(fresh); takeGear(fresh, findGear(fresh.seed, k % 3, Common, slot)); }
        together += fresh.worn[0] && fresh.worn[1] && fresh.worn[2];
    }
    check(together > 850, "bald alles beisammen");
    // Tragen, tauschen, volle Tasche.
    Growth hero;
    GearItem plain{WeaponGear, Common, {.1f, 0, 0, 0, 0}}, fine{WeaponGear, Epic, {.3f, 0, 0, .06f, 0}};
    check(takeGear(hero, plain) == 0 && hero.worn[WeaponGear] && hero.bag.empty(), "leerer Platz: gleich angelegt");
    check(takeGear(hero, fine) == 0 && hero.bag.size() == 1, "sonst in die Tasche");
    wearGear(hero, 0);
    check(hero.worn[WeaponGear].rarity == Epic && hero.bag.size() == 1 && hero.bag[0].rarity == Common, "getauscht");
    int gold = 0;
    for (int i = 0; i < bagSize; ++i) gold += takeGear(hero, fine);
    check(int(hero.bag.size()) == bagSize && gold == gearWorth(plain), "volle Tasche: das Wertloseste wird verkauft");
    wearGear(hero, 99);
    // Auch mit allem zusammen bleibt er verwundbar.
    for (int i = 0; i < heroBranches; ++i) hero.learned[std::size_t(i)] = heroSkillLevels;
    for (int slot = 0; slot < gearSlots; ++slot) hero.worn[std::size_t(slot)] = GearItem{slot, Unique, {.5f, 25.f, .4f, .2f, .5f}};
    hero.active[Cry] = hero.active[Dash] = 1.f;
    const auto best = heroStats(base, hero);
    check(best.armour <= mostArmour && best.armour < 1.f && best.interval < base.interval, "Schutz ist begrenzt");
    check(gearText(hero.worn[0]).size() + 40 <= 120, "passt in eine Zeile");
    std::cout << "Bester Held: " << best.health << " Leben, " << best.damage / best.interval << " Schaden je s (Anfang " << base.damage / base.interval << ")\n";
    std::cout << (failures ? "Fehler\n" : "Held: Stufen, Können und Ausrüstung in Ordnung\n");
    // Wut (rage.hpp): Eine Serie bringt mehr als Einzelne, eine Pause bricht sie ab, und eine Nacht 1 reicht für eine Superkraft.
    Rage rage;
    for (int i = 0; i < 5; ++i) rage.defeat();
    check(rage.series == 5 && rage.value == 5.f && !rage.full(), "Wut wächst mit jedem Besiegten");
    rage.rest(seriesSeconds * .5f);
    rage.defeat();
    check(rage.series == 6, "kurze Pause");
    rage.rest(seriesSeconds + .1f);
    check(rage.series == 0 && rage.best == 6 && rage.value == 6.f, "die Serie reißt, die Wut bleibt");
    check(Rage::gain(1) == 1.f && Rage::gain(seriesStep) > 1.f && Rage::gain(10000) == Rage::gain(seriesStep * seriesMost), "Serien lohnen sich, aber begrenzt");
    for (int i = 0; i < waveSize(1); ++i) rage.defeat();
    check(rage.full() && rage.value == rageNeed && rage.share() == 1.f, "Nacht 1 füllt die Leiste");
    rage.value = 0.f;
    rage.power = ArrowHail;
    rage.defeat();
    check(rage.value == 0.f, "eine Superkraft füllt sich nicht selbst");
    rage.doubled = 1.f;
    check(rage.boost() == doubleFactor && Rage{}.boost() == 1.f, "doppelter Schaden");
    rage.value = 12.f;
    rage.chosen = 2;
    Rage loaded;
    readKept(writeKept(rage), loaded);
    check(loaded.value == 12.f && loaded.chosen == 2 && loaded.series == 0, "Wut im Spielstand");
    for (const auto& power : powerValues) check(power.damage > 0.f && power.seconds > 0.f && power.radius > 0.f, "jede Superkraft wirkt");

    return failures;
}
