#include "../enemies.hpp"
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
    if (failures == 0) std::cout << "Türme: ok\n";
    return failures == 0 ? 0 : 1;
}
