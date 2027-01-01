#include "../balance.hpp"
#include "../plans.hpp"
#include "../slots.hpp"

#include <fstream>
#include <iterator>

#include <iostream>
#include <utility>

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
    // Stufe 4 und 5: Jede Richtung schlägt Stufe 3, Stufe 5 schlägt Stufe 4, und zu jeder gibt es genau einen Bauplan an einem Ort, den es gibt.
    for (int type = 0; type < int(towerTypes.size()); ++type) {
        check(topLevel(type) == (towerTypes[std::size_t(type)].splits() ? 5 : 3), "Zahl der Stufen");
        for (int path = 0; path < 2 && towerTypes[std::size_t(type)].splits(); ++path) {
            const auto& way = towerTypes[std::size_t(type)].paths[std::size_t(path)];
            for (int level = towerLevels; level < topLevel(type); ++level) {
                const auto &before = levelOf(type, level - 1, path), &after = levelOf(type, level, path);
                check(damagePerSecond(after) * float(1 + after.pierce) > damagePerSecond(before) * float(1 + before.pierce) && after.range > before.range && after.splash >= before.splash, "jede Stufe einer Richtung ist besser");
                check(after.cost > towerTypes[std::size_t(type)].levels[2].cost && after.iron > before.iron, "und kostet mehr, dazu Eisen");
                check(after.crew > 1 || after.pierce > 0 || after.pieces > 0 || after.fireSeconds > 0.f, "mit einer eigenen Fähigkeit");
            }
            int plans = 0;
            for (const auto& kind : planKinds) plans += std::string(kind.id) == way.id && std::ifstream(std::string("levels/") + kind.level + ".json").good();
            check(plans == 1 && planName(way.id).find(way.name) != std::string::npos, "ein Bauplan mit Fundort");
        }
    }
    check(towerHealth[4] > towerHealth[3] && towerHealth[3] > towerHealth[2], "hohe Stufen halten mehr aus");
    check(crewPlaces(1).empty() && crewPlaces(3).size() == 3 && towerTypes[0].levels[1].crew == 2, "Schützen auf der Plattform");
    {
        // Spielstand: Richtung und Pläne bleiben, ein alter ohne Richtung behält Stufe 3.
        BuildSelection built;
        built.built["tower-slot-1"].level = 4, built.built["tower-slot-1"].path = 1;
        built.built["tower-slot-2"].level = 2;
        BuildSelection loaded;
        readKept(writeKept(built), loaded);
        check(loaded.built["tower-slot-1"].level == 4 && loaded.built["tower-slot-1"].path == 1 && loaded.built["tower-slot-2"].level == 2 && loaded.built["tower-slot-2"].path == -1, "Stufen im Spielstand");
        built.built["tower-slot-2"].level = 4; // kaputt: Stufe 5 ohne Richtung
        readKept(writeKept(built), loaded);
        check(loaded.built["tower-slot-2"].level == 2, "ohne Richtung höchstens Stufe 3");
        Plans plans, back;
        plans.found.insert("hail");
        readKept(writeKept(plans), back);
        check(back.has("hail") && !back.has("volley"), "Baupläne im Spielstand");
        check(attackerOf("tower-slot-1", loaded.built["tower-slot-1"], 0.f, {}).pierce > 0, "Scharfschütze durchschlägt");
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
        check(2.f * level.mana / level.interval > manaPerSecond, "Dauerfeuer von zwei Türmen leert das Mana");
        check(level.damage > zombieType.health && level.mana * 3.f <= manaMax, "ein Treffer tötet einen Zombie, volles Mana reicht für drei");
    }
    // Magie ergänzt die Dauerschützen gegen starke Einzelziele. Ein Ausbau
    // muss zudem mehr Schaden aus dem begrenzten, gemeinsamen Mana herausholen.
    const auto& magic = towerTypes[magicTower].levels;
    for (int i = 0; i < towerLevels; ++i) {
        const auto& mage = magic[std::size_t(i)];
        const auto& stone = towerTypes[1].levels[std::size_t(i)];
        check(mage.damage > 2.f * stone.damage, "Magie: Schwerpunkt auf starken Einzeltreffern");
        if (i > 0) {
            const auto& before = magic[std::size_t(i - 1)];
            check(mage.damage / mage.mana > before.damage / before.mana, "Magie-Ausbau steigert Manaeffizienz");
        }
    }
    {
        // Zwei Türme, Mana für drei Schüsse: Der vierte wartet, bis genug nachgeladen ist.
        const float real = std::exchange(manaPerSecond, 7.f); // eigener Wert: Hier geht es um den Ablauf, nicht um die Spielwerte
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
        manaPerSecond = real;
    }
    // Nächte kommen in Pulks: in der richtigen Reihenfolge, dicht beieinander, dazwischen Luft; jede Nacht größer als die davor.
    for (int day = 1; day <= lastDay(); ++day) {
        int gaps = 0;
        for (int i = 1; i < waveSize(day); ++i) {
            check(arrivalAt(day, i) >= arrivalAt(day, i - 1), "Ankunft der Reihe nach");
            gaps += arrivalAt(day, i) - arrivalAt(day, i - 1) > 5.0;
        }
        check(gaps >= 3 && gaps <= 12, "mehrere Pulks je Nacht");
        check(day == 1 || waveSize(day) > waveSize(day - 1), "jede Nacht mehr");
        std::cout << "Nacht " << day << ": " << waveSize(day) << " Gegner in " << gaps + 1 << " Pulks\n";
    }
    check(&enemyAt(lastDay(), waveSize(lastDay()) - 1) == &kingType, "der König kommt zuletzt");
    const auto same = withSkills(0, archer, Skills{});
    check(same.damage == archer.damage && same.range == archer.range && same.interval == archer.interval, "ungelernt ändert nichts");
    // Die Punkte reichen nicht für alles: Man muss sich entscheiden.
    int points = (lastDay() - 1) * nightPoints, price = 0; // nach der letzten Nacht ist Schluss
    for (int day = 1; day <= lastDay(); ++day)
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
    rejects("\"damage\": 2.2, \"interval\": 0.8", "\"damage\": -1, \"interval\": 0.8", "towers.archer.levels[1].damage");
    rejects("\"damage\": 2.2, \"interval\": 0.8", "\"dmg\": 2.2, \"interval\": 0.8", "towers.archer.levels[1].dmg");
    rejects("\"cost\": 100, ", "", "towers.archer.levels[0].cost");
    rejects("\"cost\": 100", "\"cost\": 99.5", "ganze Zahl");
    rejects("\"king\": 1}", "\"king\": 2}", "nights[4]");
    rejects("{\"at\": 0, \"zombie\": 17}", "{\"at\": 0, \"zombi\": 17}", "nights[1][0].zombi");
    rejects("\"health\": 240}", "\"health\": 0}", "walls.palisade.health");
    check(loadBalance("balance.json", error), "danach wieder die richtigen Werte");
    if (failures == 0) std::cout << "Türme: ok\n";
    return failures == 0 ? 0 : 1;
}
