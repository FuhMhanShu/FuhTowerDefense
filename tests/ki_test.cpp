// Prüft die Entscheidungen des KI-Spielers (ki.hpp) ohne Spielwelt. Aufruf im Projektordner.
#include "../balance.hpp"
#include "../ki.hpp"

#include <iostream>

int main() {
    using namespace towerdefense;
    std::string error;
    if (!loadBalance("balance.json", error)) { std::cerr << error << '\n'; return 1; }
    bool ok = true;
    const auto check = [&](bool good, const char* what) { if (!good) { std::cerr << "Falsch: " << what << '\n'; ok = false; } };
    check(ki::start(nullptr, nullptr) && !ki::active() && !ki::finished(), "ohne VOGT_KI spielt der Mensch");
    check(!ki::start("weltmeister", nullptr), "unbekannter Name");
    for (const auto& profile : ki::profiles) check(ki::start(profile.id, "3") && ki::active() && !ki::player().taste.empty(), "jeder Spieler startet");

    const auto& beginner = *ki::profileNamed("anfaenger");
    const auto& normal = *ki::profileNamed("normal");
    const auto& expert = *ki::profileNamed("profi");
    const std::vector<int> taste{0, 1, 2, 0, 1};
    std::map<std::string, Tower> built;
    auto goals = ki::towerGoals(normal, built, {}, taste);
    check(goals.size() == 5 && goals[0].steps == std::vector<std::string>{"@tower-slot-1", "tower-0"} && goals[1].steps[1] == "tower-1", "erst auf jeden Platz einen Turm, gemischt");
    built["tower-slot-1"] = {0, 0};
    goals = ki::towerGoals(normal, built, {}, taste);
    check(goals.size() == 4 && goals[0].id == "tower-slot-2+", "ausgebaut wird erst, wenn alle stehen");
    for (int i = 2; i <= 5; ++i) built["tower-slot-" + std::to_string(i)] = {1, 1};
    goals = ki::towerGoals(normal, built, {}, taste);
    check(goals.size() == 5 && goals[0].id == "tower-slot-1^1" && goals[0].steps[1] == "upgrade", "die niedrigste Stufe zuerst");
    for (auto& [slot, tower] : built) tower.level = towerLevels - 1;
    check(ki::towerGoals(beginner, built, {}, taste).empty(), "ohne Bauplan ist bei Stufe 3 Schluss");
    Plans plans;
    plans.found.insert(towerTypes[0].paths[1].id);
    goals = ki::towerGoals(normal, built, plans, taste);
    check(goals.size() == 1 && goals[0].steps[1] == "upgrade-1", "mit Bauplan geht es in dessen Richtung weiter");

    built.clear();
    for (int i = 1; i <= 4; ++i) built["tower-slot-" + std::to_string(i)] = {magicTower, 0};
    for (const auto& goal : ki::towerGoals(expert, built, {}, taste)) check(goal.steps[1] != "tower-3", "der Profi baut nie mehr Magie, als das Mana trägt");
    built = {{"tower-slot-1", {0, 0}}};
    goals = ki::towerGoals(expert, built, {}, taste);
    check(!goals.empty() && goals[0].id.back() == '+', "der Profi stellt erst einen zweiten Turm, statt auf Stufe 2 zu sparen");
    for (int type = 0; type < int(towerTypes.size()); ++type)
        for (int level = 1; level < towerLevels; ++level) check(ki::worth(type, level, -1) > ki::worth(type, level - 1, -1), "jede Stufe ist mehr wert");

    check(ki::worth(magicTower, 2, -1, 2) < .6f * ki::worth(magicTower, 2, -1, 1), "zwei Magietürme teilen sich das Mana");

    ki::Player one;
    one.profile = &normal;
    check(ki::buy(one, {{"tower-slot-1+", {"a", "b"}}}, "vorher") && one.hands.size() == 2 && one.trying == "tower-slot-1+", "ein Kauf beginnt");
    one.hands.clear();
    one.later["tower-slot-1+"] = 10.0;
    check(!ki::buy(one, {{"tower-slot-1+", {"a"}}, {"tower-slot-2+", {"b"}}}, ""), "er spart auf das Beste");
    one.later["barrel-1"] = 10.0;
    check(ki::buy(one, {{"barrel-1", {"a"}}, {"wall-6/1", {"b"}}}, "") && one.trying == "wall-6/1", "bei Fallen und Mauern nimmt er das Nächste");
    if (ok) std::cout << "KI-Spieler: Kaufentscheidungen in Ordnung\n";
    return ok ? 0 : 1;
}
