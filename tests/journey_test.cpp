// Reisezustand (journey.hpp): Was mitreist, was im Ort wartet, was mit einem gefallenen Ort geschieht.
#include "../balance.hpp"

#include <iostream>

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

    // Karte und Spielwerte passen zusammen.
    int playable = 0;
    for (const auto& place : places) {
        check(place.x > 0.f && place.x < 1.f && place.y > 0.f && place.y < 1.f, "auf der Karte");
        if (!*place.level) continue;
        ++playable;
        check(supplies.count(place.level) && *place.call && *place.thanks, "Nachschub, Hilferuf und Dank");
    }
    check(playable == playablePlaces && placeOf("adorf") == 0 && placeOf("gruft") < 0 && placeOf("") < 0, "spielbare Orte");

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

    std::cout << (failures ? "Fehler\n" : "Reise: Orte, Mitgebrachtes und Verlorenes in Ordnung\n");
    return failures;
}
