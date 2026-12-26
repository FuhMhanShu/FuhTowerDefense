#include "../balance.hpp"

#include <iostream>

int main() {
    using namespace towerdefense;
    std::string error;
    if (!loadBalance("balance.json", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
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
    // Freies Bauen: Die ersten fünf kosten überall gleich viel, jeder weitere mehr, und irgendwann ist Schluss.
    check(towerPrice(0, 0) == archer.cost && towerPrice(0, towerSlots - 1) == archer.cost, "die üblichen Türme zum Grundpreis");
    check(towerPrice(0, towerSlots) > archer.cost && towerPrice(0, towerSlots + 1) > towerPrice(0, towerSlots), "jeder weitere wird teurer");
    check(moreTowers >= 1 && moreTowers <= 5 && isTowerPlace("tower-slot-12") && towerNumber("tower-slot-12") == "12", "Zahl der freien Türme");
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
                    check(b.damage >= a.damage && b.range >= a.range && b.interval <= a.interval && b.splash >= a.splash && b.slow >= a.slow && b.mana <= a.mana, "Skill schadet nicht");
                    check(b.damage > a.damage || b.range > a.range || b.interval < a.interval || b.splash > a.splash || b.slow > a.slow || b.mana < a.mana, "jede Skillstufe bringt etwas");
                    check(b.slow < .9f, "Frost hält nie ganz an");
                }
    for (int branch = 0; branch < skillBranches; ++branch)
        for (int level = 0; level <= skillLevels; ++level)
            check(skillLine({level, level, level}, branch, "Zu wenig Punkte. ").size() <= 120, "passt in eine HUD-Zeile");
    // Magie: im Dauerfeuer schwächer als ihr Gold wert ist, dafür schlägt sie hart zu.
    for (const auto& level : towerTypes[magicTower].levels) {
        check(level.mana / level.interval > manaPerSecond, "Dauerfeuer leert das Mana");
        check(level.damage > zombieType.health && level.mana * 3.f <= manaMax, "ein Treffer tötet einen Zombie, volles Mana reicht für drei");
    }
    {
        // Zwei Türme, Mana für drei Schüsse: Der vierte wartet, bis genug nachgeladen ist.
        const float cost = manaMax / 3.f;
        float mana = 3.f * cost;
        std::vector<ManaUser> users{{0.f, 0.f, cost}, {0.f, 0.f, cost}};
        const float dt = 1.f / 60.f;
        int shots = 0;
        const auto run = [&](float seconds) {
            for (float t = 0.f; t < seconds; t += dt) {
                stepMana(mana, users, dt);
                for (auto& user : users) // wie runAttacks(): herunterzählen, bei 0 schießen
                    if ((user.cooldown = std::max(0.f, user.cooldown - dt)) <= 0.f) user.cooldown = 1.f, ++shots;
                check(mana >= 0.f, "Mana nie negativ");
            }
        };
        run(3.f);
        check(shots == 3, "drei Schüsse, dann leer");
        run(cost / manaPerSecond);
        check(shots == 4, "nach dem Aufladen wieder einer");
    }
    // Nächte kommen in Pulks: in der richtigen Reihenfolge, dicht beieinander, dazwischen Luft; jede Nacht größer als die davor.
    for (int day = 1; day <= 3; ++day) {
        int gaps = 0;
        for (int i = 1; i < waveSize(day); ++i) {
            check(arrivalAt(day, i) >= arrivalAt(day, i - 1), "Ankunft der Reihe nach");
            gaps += arrivalAt(day, i) - arrivalAt(day, i - 1) > 5.0;
        }
        check(gaps >= 3 && gaps <= 12, "mehrere Pulks je Nacht");
        check(day == 1 || waveSize(day) > waveSize(day - 1), "jede Nacht mehr");
        std::cout << "Nacht " << day << ": " << waveSize(day) << " Gegner in " << gaps + 1 << " Pulks\n";
    }
    check(&enemyAt(3, waveSize(3) - 1) == &kingType, "der König kommt zuletzt");
    const auto same = withSkills(0, archer, Skills{});
    check(same.damage == archer.damage && same.range == archer.range && same.interval == archer.interval, "ungelernt ändert nichts");
    // Die Punkte reichen nicht für alles: Man muss sich entscheiden.
    int points = 2 * nightPoints, price = 0; // nach der dritten Nacht ist Schluss
    for (int day = 1; day <= 3; ++day)
        for (int i = 0; i < waveSize(day); ++i) points += enemyAt(day, i).points;
    for (const int cost : skillCost) price += skillBranches * cost;
    check(points < price && points >= price / skillBranches, "Punkte für mindestens einen Zweig, nicht für alle");
    std::cout << "Skillpunkte: " << points << " zu holen, " << price << " für alles\n";
    // Fehler in der Datei fallen auf und nennen die Stelle.
    std::ifstream file("balance.json", std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(file), {}};
    const auto rejects = [&](const std::string& old, const std::string& changed, const std::string& where) {
        auto broken = text;
        const auto at = broken.find(old);
        check(at != std::string::npos, "Stelle zum Verändern gefunden");
        if (at == std::string::npos) return;
        broken.replace(at, old.size(), changed);
        fuhglgraphics::io::Json root;
        std::string problem;
        const bool read = fuhglgraphics::io::parseJson(broken, root, &problem) && readBalance(root, problem);
        if (read || problem.find(where) == std::string::npos) { std::cerr << "  erwartet \"" << where << "\", gemeldet \"" << problem << "\"\n"; check(false, "Fehler in balance.json erkannt"); }
    };
    rejects("\"damage\": 3, \"interval\": 0.55", "\"damage\": -1, \"interval\": 0.55", "towers.archer.levels[1].damage");
    rejects("\"damage\": 3, \"interval\": 0.55", "\"dmg\": 3, \"interval\": 0.55", "towers.archer.levels[1].dmg");
    rejects("\"cost\": 100, ", "", "towers.archer.levels[0].cost");
    rejects("\"cost\": 100", "\"cost\": 99.5", "ganze Zahl");
    rejects("\"king\": 1}", "\"king\": 2}", "nights[2]");
    rejects("{\"at\": 0, \"zombie\": 14}", "{\"at\": 0, \"zombi\": 14}", "nights[1][0].zombi");
    rejects("\"health\": 240}", "\"health\": 0}", "walls.palisade.health");
    check(loadBalance("balance.json", error), "danach wieder die richtigen Werte");
    if (failures == 0) std::cout << "Türme: ok\n";
    return failures == 0 ? 0 : 1;
}
