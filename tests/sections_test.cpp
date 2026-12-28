#include "../balance.hpp"

#include <iostream>

int main() {
    using namespace towerdefense;
    std::string error;
    if (!fuhgame::runtime::loadTexts(".", error) || !loadBalance("balance.json", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
    // Der Anfangsbestand steht in game.json.
    std::ifstream file("game.json", std::ios::binary);
    fuhglgraphics::io::Json game;
    Materials startMaterials;
    if (fuhglgraphics::io::parseJson({std::istreambuf_iterator<char>(file), {}}, game))
        for (const auto& variable : game.at("variables").arr)
            if (variable.at("id").asString() == "wood") startMaterials.wood = variable.at("initial").asInt();
    int failures = 0;
    const auto check = [&](bool ok, const char* what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    check(costText({0, 10, 2}) == "10 Stein, 2 Eisen", "Kostentext");
    check(costText({}).empty(), "leere Kosten");
    // Balance: Am ersten Tag sind zwei Palisaden drin, alles zu Mauern auszubauen reicht das Material nie.
    const int chests = 3, days = 3, palisade = wallStages[1].cost.wood + wallStages[2].cost.wood;
    check(startMaterials.wood + chests * chestMaterials.wood >= 2 * palisade, "zwei Palisaden an Tag 1");
    check(chests * chestMaterials.stone >= wallStages[3].cost.stone && chests * chestMaterials.iron >= wallStages[3].cost.iron, "Stein für eine Mauer an Tag 1");
    check(startMaterials.wood + days * chests * chestMaterials.wood < wallCount * palisade, "nie alles ausgebaut");
    // Reparatur kostet nie mehr als neu bauen, ist bei voller Mauer umsonst und sonst nie.
    check(costText(repairCost(wallStages[2], wallStages[2].health)).empty(), "heil: nichts zu zahlen");
    check(repairCost({"", "", {12, 0, 0}, 120.f}, 60.f).wood == 6 && repairCost({"", "", {12, 0, 0}, 120.f}, 119.f).wood == 1, "halb und fast heil");
    check(costText(repairCost({"", "", {0, 10, 2}, 500.f}, 250.f)) == "5 Stein, 1 Eisen", "halbe Mauer");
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
        const float hits = kind && std::string(kind->id) == "beam" ? beamTurns : 1.f; // der Balken trifft je Umdrehung
        check(kind && hits * kind->damage >= zombieType.health && !isSection(id), "Falle mit genug Schaden");
        if (!kind) continue;
        all.wood += kind->cost.wood; all.stone += kind->cost.stone; all.iron += kind->cost.iron;
    }
    check(trapIds().size() == 8 && !trapKind("wall-1") && !trapKind("chest-1"), "acht Fallenplätze");
    check(all.stone > chests * chestMaterials.stone || all.iron > chests * chestMaterials.iron, "nicht alle Fallen an Tag 1");
    check(beamReload > beamTurns * 6.2831853f / beamSpeed + 2.f, "der Balken steht, bevor er wieder bereit ist");
    // Frei gezogene Abschnitte zählen weiter und haben eigene Tore.
    check(!isGate(std::string("wall-13")) && isFreeSection("wall-13") && isWall("gate-11") && isGate(std::string("gate-11")) && isFreeSection("gate-11") && !isFreeSection("wall-10") &&
          std::string(stageOf("gate-11", 1).model) == "gate" && std::string(stageOf("ditch-13", 1).model) == "ditch" && stageOf("wall-13", 1).health > 0.f, "freie Nummern");
    check(ditchFill > wallStages[2].health && ditchDetour > acceptedDetour && moreSections >= 10, "ein Graben ist der letzte Ausweg der Horde");
    // Freies Bauen: acht Fallen zum Grundpreis, jede weitere teurer.
    check(trapPrice(trapKinds[0], usualTraps() - 1).stone == trapKinds[0].cost.stone && trapPrice(trapKinds[0], usualTraps()).stone > trapKinds[0].cost.stone &&
          usualTraps() == 8 && mostTraps() > 8, "mehr Fallen kosten mehr");
    // Feuer: Ein Brand tötet einen einfachen Zombie, reicht bis in den Pulk und ist im Regen schwächer. Der Ölgraben ist ein Ausbau des Spießgrabens.
    check(burnDamage * burnSeconds >= zombieType.health && burnSpread >= 1.2f && burnChain >= 1, "Feuer tötet und springt über");
    check(fireInRain < 1.f && ditchReach > 0.f && std::string(ditchStages[2].model) == "oil-ditch" && ditchStages[2].cost.iron > 0, "Ölgraben");
    check(trapKinds[1].radius + .6f > 4.6f, "ein Fass zündet das nächste");
    if (failures == 0) std::cout << "Bauabschnitte: ok\n";
    return failures == 0 ? 0 : 1;
}
