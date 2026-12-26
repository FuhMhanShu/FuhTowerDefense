// Reisezustand (journey.hpp): Was mitreist, was im Ort wartet, was mit einem gefallenen Ort geschieht.
#include "../balance.hpp"

#include <fstream>
#include <iostream>
#include <iterator>

int main() {
    using namespace towerdefense;
    std::string error;
    if (!loadBalance("balance.json", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
    int failures = 0;
    const auto check = [&](bool ok, const char* what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    const auto at = [](const char* id, bool dungeon = false) { fuhgame::runtime::CurrentLevel level; level.id = id; level.dungeon = dungeon; return level; };
    const auto part = [](const char* name) { Json out = jsonObject(); out.obj["von"] = json(std::string(name)); return out; };
    const auto from = [](const Json& all, const char* name) { return all.contains(name) ? all.at(name).at("von").asString() : std::string("-"); };
    const auto journeyOf = [](const Json& all) { Journey journey; readKept(all.at("journey"), journey); return journey; };

    // Karte: jeder Ort ist über Straßen zu erreichen, jeder spielbare steht in project.json, und seine Leute schicken etwas.
    std::ifstream file("project.json");
    const std::string project{std::istreambuf_iterator<char>(file), {}};
    for (const auto& place : places) {
        check(place.x > 0.f && place.x < 1.f && place.y > 0.f && place.y < 1.f, "auf der Karte");
        check(!routeBetween(0, int(&place - places.data())).empty(), "über Straßen erreichbar");
        if (place.level.empty()) continue;
        check(project.find("levels/" + place.level + ".json") != std::string::npos, "Level in project.json");
        const auto& sent = place.supply;
        check(sent.gold + sent.stock.wood + sent.stock.stone + sent.stock.iron > 0, "Nachschub");
    }
    check(placeOf("adorf") == 0 && placeOf("gruft") < 0 && placeOf("") < 0, "spielbare Orte");

    // Ab hier zählt nur der Stand mit drei spielbaren Orten, damit neue Orte in reise.json diesen Test nicht ändern.
    std::ifstream journeyFile("assets/reise.json");
    const std::string text{std::istreambuf_iterator<char>(journeyFile), {}};
    Json map;
    check(fuhglgraphics::io::parseJson(text, map, &error), "reise.json lesbar");
    map.obj["places"].arr.resize(5);
    map.obj["roads"].arr.resize(4);
    map.obj["ways"].arr.resize(3);
    const auto level = [](const std::string& id) { return id != "syrau" && id != "plauen"; };
    check(readJourney(map, level, error), "Karte mit drei Orten");

    // Nach dem Tutorial kommt nur die Erfahrung an.
    Json all = jsonObject();
    all.obj["growth"] = part("tutorial");
    all = keepPlaces(all, at("adorf"));
    check(journeyOf(all).here == "adorf" && !journeyOf(all).gift && from(all, "growth") == "tutorial", "erster Ort ohne Geschenk");
    check(journeyOf(all).status("adorf") == Journey::Called && journeyOf(all).status("elsterberg") == Journey::Waiting, "zuerst ruft nur Adorf");

    // Gruft und zurück: nichts wird umgeräumt.
    for (const char* name : placeParts) all.obj[name] = part("adorf");
    all.obj["hero"] = part("adorf");
    const Json below = keepPlaces(all, at("gruft", true));
    check(from(below, "walls") == "adorf" && from(below, "hero") == "adorf" && journeyOf(below).here == "adorf", "die Gruft gehört zu Adorf");
    check(from(keepPlaces(below, at("adorf")), "towers") == "adorf", "und zurück");

    // Weiter nach Elsterberg: Dort beginnt alles neu, Adorf wartet.
    Journey journey = journeyOf(all);
    journey.held.insert("adorf");
    check(journey.status("adorf") == Journey::Held && journey.status("elsterberg") == Journey::Called && journey.status("osterburg") == Journey::Called, "danach rufen zwei Orte");
    all.obj["journey"] = writeKept(journey);
    Json second = keepPlaces(all, at("elsterberg"));
    for (const char* name : placeParts) check(!second.contains(name), "nichts aus Adorf in Elsterberg");
    check(!second.contains("free") && std::find(placeParts.begin(), placeParts.end(), std::string("free")) != placeParts.end(), "frei Gebautes bleibt am Ort");
    check(!second.contains("hero") && from(second, "growth") == "tutorial" && journeyOf(second).gift && journeyOf(second).held.count("adorf"), "Wilma ausgeruht, Können dabei, Geschenk zur Ankunft");
    second.obj["towers"] = part("elsterberg");
    journey = journeyOf(second);
    journey.gift = false;
    second.obj["journey"] = writeKept(journey);
    Json home = keepPlaces(second, at("adorf"));
    check(from(home, "towers") == "adorf" && from(home, "clock") == "adorf" && !journeyOf(home).gift, "Adorf steht noch, kein zweites Geschenk");
    Json again = keepPlaces(home, at("elsterberg"));
    check(from(again, "towers") == "elsterberg" && !again.contains("clock"), "Elsterberg auch");

    // Ein gefallener Ort ist leer, ob man bleibt oder erst weiterzieht.
    journey = journeyOf(again);
    journey.lost.insert("elsterberg");
    check(journey.status("elsterberg") == Journey::Lost, "verloren");
    again.obj["journey"] = writeKept(journey);
    const Json retake = keepPlaces(again, at("elsterberg"));
    check(!retake.contains("towers") && journeyOf(retake).lost.empty() && journeyOf(retake).gift, "gleich zurückerobern");
    const Json later = keepPlaces(keepPlaces(again, at("adorf")), at("elsterberg"));
    check(!later.contains("towers") && journeyOf(later).lost.empty() && journeyOf(later).gift && journeyOf(later).stored.count("adorf"), "später zurückerobern");

    // Dungeons liegen auf dem Weg, in der Reihenfolge der Reise.
    Journey walk;
    walk.held.insert("adorf");
    check(waysBetween(walk, "adorf", "elsterberg") == std::vector<int>{0, 1} && waysBetween(walk, "elsterberg", "adorf") == std::vector<int>{1, 0}, "Dungeons am Weg");
    check(waysBetween(walk, "elsterberg", "osterburg") == std::vector<int>{2}, "Stollen vor der Osterburg");

    // Ein neuer Ort braucht nur die Datei: Er ruft, zählt für das Ende der Reise und schickt Nachschub.
    const auto rejected = [&](Json changed, const std::string& reason) { error.clear(); return !readJourney(changed, level, error) && error.find(reason) != std::string::npos; };
    Json extra = map, place = map.at("places").arr[1];
    place.obj["id"] = json(std::string("neuort"));
    extra.obj["places"].arr.push_back(place);
    check(rejected(map, "?") == false, "unverändert gültig");
    Json twice = map;
    twice.obj["places"].arr.push_back(map.at("places").arr[1]);
    check(rejected(twice, "gibt es schon"), "doppelte id");
    Json far = map;
    far.obj["places"].arr[1].obj["lon"] = json(20.0);
    check(rejected(far, "places[1].lon"), "außerhalb der Karte");
    Json never = map;
    never.obj["places"].arr[1].obj["needs"] = json(3.0);
    check(rejected(never, "elsterberg.needs"), "Ruf, der nie kommt");
    Json lonely = map;
    lonely.obj["ways"].arr[0].obj["road"].arr[1] = json(std::string("nirgends"));
    check(rejected(lonely, "kein Ort"), "Straße ins Nichts");
    for (const char* name : {"elsterberg", "osterburg"}) walk.held.insert(name);
    check(allHeld(walk), "alle Orte gehalten");
    check(readJourney(extra, level, error) && placeOf("neuort") == 5, "neuer Ort");
    check(!allHeld(walk) && walk.status("neuort") == Journey::Called, "der neue Ort ruft, die Reise geht weiter");
    Json known = keepPlaces(all, at("neuort"));
    check(journeyOf(known).stored.count("adorf") && journeyOf(known).gift, "alter Stand läuft im neuen Ort weiter");

    std::cout << (failures ? "Fehler\n" : "Reise: Orte, Mitgebrachtes und Verlorenes in Ordnung\n");
    return failures;
}
