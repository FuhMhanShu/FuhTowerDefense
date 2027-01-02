// Bauzeit (bau.hpp) und zweite Angriffsseite (enemies.hpp): reine Rechnung, ohne Spiel.
#include "../balance.hpp"
#include "../bau.hpp"
#include "../minimap.hpp"

#include <iostream>

int main() {
    using namespace towerdefense;
    int failures = 0;
    const auto check = [&](bool ok, const char* what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    std::string error;
    if (!loadBalance("balance.json", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }

    // Zwei Trupps, der Dritte wartet
    Works works;
    for (const char* id : {"tower-slot-1", "wall-1", "wall-2"}) works.all.push_back({id, 10.f, 0.f, 0.f, false});
    const auto nobody = [](const Work&) { return false; };
    check(stepWorks(works, 4.f, nobody).empty() && works.at("wall-1")->done == 4.f && works.at("wall-2")->done == 0.f, "nur zwei Trupps");
    check(worksLeft(works) == 16.f, "Restzeit mit zwei Trupps");
    const auto done = stepWorks(works, 3.f, [](const Work& work) { return work.id == "wall-1"; });
    check(done.size() == 1 && done[0].id == "wall-1" && works.all.size() == 2 && works.at("tower-slot-1")->done == 7.f, "Wilma hilft: doppelt so schnell");
    stepWorks(works, 1.f, nobody);
    check(works.at("wall-2")->done == 1.f, "der Nächste rückt nach");

    // Spielstand
    Works again;
    readKept(writeKept(works), again);
    check(again.all.size() == 2 && again.at("wall-2") && again.at("wall-2")->done == 1.f && again.at("wall-2")->total == 10.f, "Spielstand");
    Json broken = jsonObject();
    broken.obj["wall-9"] = jsonObject();
    Works none;
    readKept(broken, none);
    check(none.all.empty(), "kaputter Eintrag zählt nicht");

    // Bausatz: die vorderste Baustelle ist sofort fertig, die anderen bleiben
    Works kits;
    check(useKit(kits).empty(), "ohne Baustelle kein Bausatz");
    for (const char* id : {"tower-slot-1", "wall-1"}) kits.all.push_back({id, 10.f, 1.f, 0.f, false});
    check(useKit(kits) == "tower-slot-1", "der Bausatz nimmt die vorderste Baustelle");
    const auto ready = stepWorks(kits, .01f, nobody);
    check(ready.size() == 1 && ready[0].id == "tower-slot-1" && kits.all.size() == 1 && kits.at("wall-1")->done < 2.f, "nur diese ist fertig");

    // Minikarte: nur wer Kraft verliert, schlägt Alarm; er vergeht von selbst
    MiniMap map;
    map.look("wall-1", 10.f), map.look("wall-1", 12.f);
    check(map.alarm.empty(), "Bauen ist kein Alarm");
    map.look("wall-1", 11.f);
    check(map.alarm.count("wall-1") == 1, "ein Treffer schon");
    map.step(MiniMap::alarmSeconds + .1f);
    check(map.alarm.empty(), "der Alarm vergeht");
    map.size = 2;
    MiniMap seen;
    readKept(writeKept(map), seen);
    check(seen.size == 2, "die gewählte Größe bleibt");

    // Dauern steigen mit der Stufe
    check(buildSeconds("tower-slot-1", 0) > 0.f && buildSeconds("tower-slot-1", 4) > buildSeconds("tower-slot-1", 0) && buildSeconds("wall-1", 2) > buildSeconds("wall-1", 0), "höhere Stufen dauern länger");
    for (int level = 0; level < 3; ++level)
        check(buildSeconds("tower-slot-1", level, false, 0) < buildSeconds("tower-slot-1", level, false, 2) && buildSeconds("tower-slot-1", level, false, 2) < buildSeconds("tower-slot-1", level, false, 1) &&
              buildSeconds("tower-slot-1", level, false, 1) < buildSeconds("tower-slot-1", level, false, 3), "Armbrust vor Frost vor Katapult vor Magie");
    check(buildSeconds("wall-1", 2, true) == repairSeconds && buildSeconds("barrel-1", 0) == trapSeconds && buildSeconds("ditch-1", 0) == ditchBuildSeconds[0], "Reparatur, Falle, Graben");

    // Zweite Seite: erst ab der zweiten Nacht, der Anteil stimmt, Anführer und Katapulte bleiben auf der Straße
    nightPlace = "adorf";
    int first = 0;
    for (int i = 0; i < waveSize(1); ++i) first += fromSide(1, i, enemyAt(1, i));
    check(sideHere() && first == 0, "die erste Nacht kommt von einer Seite");
    for (int day = 2; day <= lastDay(); ++day) {
        int count = 0, wrong = 0;
        for (int i = 0; i < waveSize(day); ++i)
            if (const auto& type = enemyAt(day, i); fromSide(day, i, type)) ++count, wrong += isLeader(type) || &type == &siegeType;
        const float share = float(count) / float(waveSize(day));
        check(wrong == 0 && std::abs(share - sideShare(day)) < .04f, "Anteil der zweiten Seite");
    }
    tutorialNights = true;
    check(!sideHere() && sideShare(3) == 0.f, "nicht im Tutorial");
    tutorialNights = false;
    sturmNights = true;
    check(!sideHere(), "nicht im Hordensturm");
    sturmNights = false;
    nightPlace = "nirgends";
    check(sideShare(3) == 0.f, "andere Orte unverändert");
    std::cout << (failures ? "Bauzeit und Seiten: Fehler\n" : "Bauzeit und Seiten in Ordnung\n");
    return failures ? 1 : 0;
}
