#include "../enemies.hpp"
#include "../skillkinds.hpp"
#include "../towers.hpp"

#include <iostream>

int main() {
    using namespace towerdefense;
    int failures = 0;
    const auto check = [&](bool ok, const char* what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    for (const auto& type : towerTypes)
        for (int i = 1; i < towerLevels; ++i) {
            const auto &before = type.levels[std::size_t(i - 1)], &after = type.levels[std::size_t(i)];
            check(damagePerSecond(after) > damagePerSecond(before) && after.range > before.range, "jede Stufe ist besser");
            check(after.splash >= before.splash && after.slow >= before.slow && after.slowSeconds >= before.slowSeconds, "nichts wird schlechter");
            check(after.cost > 0 && after.slow < 1.f, "Preis, und niemand bleibt ganz stehen");
        }
    const auto &archer = towerTypes[0].levels[0], &catapult = towerTypes[1].levels[0], &frost = towerTypes[2].levels[0];
    // Jede Art hat ihre Rolle.
    check(damagePerSecond(archer) > damagePerSecond(catapult) && 2.f * damagePerSecond(catapult) > damagePerSecond(archer), "Katapult lohnt ab zwei Zielen");
    check(catapult.splash > 2.f && towerTypes[1].minRange > 3.f && catapult.range > archer.range, "Katapult: weit, Fläche, blind in der Nähe");
    check(damagePerSecond(frost) < .5f * damagePerSecond(archer) && frost.slow > .2f && frost.slowSeconds > frost.interval, "Frost hält auf, tötet kaum");
    check(archer.cost + frost.cost <= 200 && archer.cost * 2 <= 200, "zwei Türme vom Startgold");
    // Skillbaum: Jeder Zweig hilft jeder Turmart, mehr Stufen nie weniger, und niemand bleibt durch Frost ganz stehen.
    for (int type = 0; type < int(towerTypes.size()); ++type)
        for (const auto& plain : towerTypes[std::size_t(type)].levels)
            for (int branch = 0; branch < skillBranches; ++branch)
                for (int i = 1; i <= skillLevels; ++i) {
                    Skills less{}, more{};
                    less[std::size_t(branch)] = i - 1;
                    more[std::size_t(branch)] = i;
                    const auto a = withSkills(type, plain, less), b = withSkills(type, plain, more);
                    check(b.damage >= a.damage && b.range >= a.range && b.interval <= a.interval && b.splash >= a.splash && b.slow >= a.slow, "Skill schadet nicht");
                    check(b.damage > a.damage || b.range > a.range || b.interval < a.interval || b.splash > a.splash || b.slow > a.slow, "jede Skillstufe bringt etwas");
                    check(b.slow < .9f, "Frost hält nie ganz an");
                }
    for (int branch = 0; branch < skillBranches; ++branch)
        for (int level = 0; level <= skillLevels; ++level)
            check(skillLine({level, level, level}, branch, "Zu wenig Punkte. ").size() <= 120, "passt in eine HUD-Zeile");
    const auto same = withSkills(0, archer, Skills{});
    check(same.damage == archer.damage && same.range == archer.range && same.interval == archer.interval, "ungelernt ändert nichts");
    // Die Punkte reichen nicht für alles: Man muss sich entscheiden.
    int points = 2 * nightPoints, price = 0; // nach der dritten Nacht ist Schluss
    for (int day = 1; day <= 3; ++day)
        for (int i = 0; i < waveSize(day); ++i) points += enemyAt(day, i).points;
    for (const int cost : skillCost) price += skillBranches * cost;
    check(points < price && points >= price / skillBranches, "Punkte für mindestens einen Zweig, nicht für alle");
    std::cout << "Skillpunkte: " << points << " zu holen, " << price << " für alles\n";
    if (failures == 0) std::cout << "Türme: ok\n";
    return failures == 0 ? 0 : 1;
}
