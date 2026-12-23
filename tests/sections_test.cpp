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
    // Die letzte Lücke einer Reihe bleibt offen, Ausbau bestehender Abschnitte geht immer.
    int stages[wallCount + 1] = {0, 1, 1, 0, 1, 1, 0, 0, 0, 0, 0};
    const auto stage = [&](int n) { return stages[n]; };
    check(lastGap(3, stage), "letzte Lücke der ersten Reihe");
    check(!lastGap(1, stage), "Ausbau erlaubt");
    check(!lastGap(6, stage), "zweite Reihe ist offen");
    if (failures == 0) std::cout << "Bauabschnitte: ok\n";
    return failures == 0 ? 0 : 1;
}
