#include "../sections.hpp"
#include "../trapkinds.hpp"

#include <iostream>

int main() {
    using namespace towerdefense;
    int failures = 0;
    const auto check = [&](bool ok, const char* what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    check(costText(wallStages[3].cost) == "10 Stein, 2 Eisen", "Kostentext");
    check(costText({}).empty(), "leere Kosten");
    // Balance: Am ersten Tag sind zwei Palisaden drin, alles zu Mauern auszubauen reicht das Material nie.
    const int chests = 3, days = 3, palisade = wallStages[1].cost.wood + wallStages[2].cost.wood;
    check(startMaterials.wood + chests * chestMaterials.wood >= 2 * palisade, "zwei Palisaden an Tag 1");
    check(chests * chestMaterials.stone >= wallStages[3].cost.stone && chests * chestMaterials.iron >= wallStages[3].cost.iron, "Stein für eine Mauer an Tag 1");
    check(startMaterials.wood + days * chests * chestMaterials.wood < wallCount * palisade, "nie alles ausgebaut");
    // Reparatur kostet nie mehr als neu bauen, ist bei voller Mauer umsonst und sonst nie.
    check(costText(repairCost(wallStages[2], 120.f)).empty(), "heil: nichts zu zahlen");
    check(repairCost(wallStages[2], 60.f).wood == 6 && repairCost(wallStages[2], 119.f).wood == 1, "halbe und fast heile Palisade");
    check(costText(repairCost(wallStages[3], 250.f)) == "5 Stein, 1 Eisen", "halbe Mauer");
    for (std::size_t stage = 2; stage < wallStages.size(); ++stage) check(wallStages[stage].health > 2.f * wallStages[stage - 1].health, "jede Stufe hält deutlich mehr");
    // Nie ganz dicht: Vor dem Tor jeder Reihe liegt kein Graben, und jede Mauer und jedes Tor lässt sich einschlagen.
    int ditches = 0;
    for (const auto& id : sectionIds()) {
        ditches += isDitch(id);
        check(!isDitch(id) || !isGate(numberOf(id)), "kein Graben vor dem Tor");
        for (int stage = 1; stage < stageCount(id); ++stage) check((stageOf(id, stage).health > 0.f) == isWall(id), "nur Gräben sind unzerstörbar");
    }
    check(ditches == wallCount - 2 && isGate(std::string("wall-3")) && isGate(std::string("wall-8")) && !isGate(std::string("wall-4")), "ein Tor je Reihe");
    // Das Tor ist stärker als ein Zaun und schwächer als eine Mauer; eine ganze Reihe ist an Tag 1 drin.
    check(gateStages[1].health > wallStages[1].health && gateStages[2].health < wallStages[3].health, "Tor zwischen Zaun und Mauer");
    check(startMaterials.wood + 2 * chestMaterials.wood >= 4 * wallStages[1].cost.wood + gateStages[1].cost.wood &&
          2 * chestMaterials.iron >= gateStages[1].cost.iron, "eine Reihe mit zwei Kisten");
    // Fallen: Namen passen zu den Plätzen, sie töten einfache Zombies, und alle zusammen sind an Tag 1 zu teuer.
    Materials all;
    for (const auto& id : trapIds()) {
        const auto* kind = trapKind(id);
        check(kind && kind->damage >= 6.f && !isSection(id), "Falle mit genug Schaden");
        if (!kind) continue;
        all.wood += kind->cost.wood; all.stone += kind->cost.stone; all.iron += kind->cost.iron;
    }
    check(trapIds().size() == 6 && !trapKind("wall-1") && !trapKind("chest-1"), "sechs Fallenplätze");
    check(all.stone > chests * chestMaterials.stone || all.iron > chests * chestMaterials.iron, "nicht alle Fallen an Tag 1");
    check(trapKinds[1].radius > 4.6f - .6f, "ein Fass zündet das nächste");
    if (failures == 0) std::cout << "Bauabschnitte: ok\n";
    return failures == 0 ? 0 : 1;
}
