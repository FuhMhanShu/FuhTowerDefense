#include "../sections.hpp"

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
    check(costText(repairCost(2, 120.f)).empty(), "heil: nichts zu zahlen");
    check(repairCost(2, 60.f).wood == 6 && repairCost(2, 119.f).wood == 1, "halbe und fast heile Palisade");
    check(costText(repairCost(3, 250.f)) == "5 Stein, 1 Eisen", "halbe Mauer");
    for (std::size_t stage = 2; stage < wallStages.size(); ++stage) check(wallStages[stage].health > 2.f * wallStages[stage - 1].health, "jede Stufe hält deutlich mehr");
    if (failures == 0) std::cout << "Bauabschnitte: ok\n";
    return failures == 0 ? 0 : 1;
}
