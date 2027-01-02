// Die Geschichte (story.hpp, assets/geschichte.json): Reihenfolge, Glockenteile, Moosmann, beide Enden, Speichern.
#include "../balance.hpp"

#include <iostream>

int main() {
    using namespace towerdefense;
    std::string error;
    if (!fuhgame::runtime::loadTexts(".", error) || !loadBalance("balance.json", error)) { std::cerr << "FEHLER: " << error << '\n'; return 1; }
    int failures = 0;
    const auto check = [&](bool ok, const std::string& what) { if (!ok) { std::cerr << "FEHLER: " << what << '\n'; ++failures; } };
    // Alles, was gerade dran ist, der Reihe nach erzählen.
    const auto tell = [&](const StoryMoment& now, Story& story) {
        std::string told;
        for (const Scene* scene = nextScene(now, story); scene; scene = nextScene(now, story)) {
            story.seen.insert(scene->id);
            if (!scene->part.empty()) story.parts.insert(scene->part);
            told += scene->id + ' ';
        }
        return told;
    };
    const auto at = [](const char* level, int places) { StoryMoment now; now.level = level; now.places = places; return now; };

    // Jede Szene hat Text, jeder Ort eine Begrüßung und einen Abschied, jedes Teil genau eine Szene.
    for (const auto& scene : scenes) {
        check(scene.lines.empty() == !scene.film.empty() && (scene.when.rfind("king-", 0) != 0 || scene.lines.size() == 1), scene.id + ": Zeilen");
        for (const auto& line : scene.lines) check(!line.text.empty() && line.text.words.size() < 190, scene.id + ": Zeile passt in die Sprechtafel");
    }
    const auto count = [](auto fits) { return std::count_if(scenes.begin(), scenes.end(), fits); };
    for (const auto& place : places) if (!place.level.empty() && scenes.size()) {
        const bool shipped = count([&](const Scene& scene) { return scene.place == place.level; }) > 0;
        if (shipped) check(count([&](const Scene& scene) { return scene.place == place.level && scene.when == "arrival"; }) == 1, place.level + ": Ankunft");
    }
    for (const auto& part : bellParts) check(count([&](const Scene& scene) { return scene.part == part.id; }) == 1, std::string(part.id) + ": eine Szene");
    check(count([](const Scene& scene) { return scene.choice; }) == 1, "eine Wahl");

    // Adorf: Ankunft, Gruft mit Klöppel, gehalten. Nachts redet niemand.
    Story story;
    auto now = at("adorf", 0);
    now.day = false;
    check(tell(now, story).empty(), "nachts schweigen alle");
    now.day = true;
    check(tell(now, story) == "adorf-ankunft ", "Ankunft in Adorf");
    auto below = at("gruft", 0);
    below.cellar = true;
    tell(below, story);
    check(story.parts.empty(), "der Klöppel liegt beim Gruftherrn");
    below.looted = true;
    tell(below, story);
    check(story.parts.count("kloeppel") == 1, "Klöppel gefunden");
    check(tell(now, story) == "adorf-gegenklang ", "Marga kennt den Gegenklang");
    now.dayNumber = 2;
    check(tell(now, story) == "adorf-marthe ", "am zweiten Tag zeigt Marthe ihre Kunst");
    auto road = at("land-0303", 0);
    road.road = true;
    check(tell(road, story).empty(), "vor dem ersten gehaltenen Ort lauert niemand");
    road.places = 1;
    Story elsewhere = story;
    check(tell(road, elsewhere).find("wegelagerer") != std::string::npos, "danach hält die Bande sie auf");
    for (const auto& kind : callingKinds) check(count([&](const Scene& scene) { return scene.teaches == kind.id; }) == 1, std::string(kind.id) + ": eine Lehrmeisterin");
    now.day = false;
    check(tell(now, story).empty(), "gewöhnliche Nacht");
    now.lastNight = true;
    check(tell(now, story) == "adorf-letzte-nacht ", "der gekrönte Tote kommt in der letzten Nacht");
    now.day = true, now.lastNight = false;
    now.held = true;
    now.places = 1;
    check(tell(now, story).find("moosmann-ruf") != std::string::npos, "danach ruft der Moosmann");

    // Die übrigen Teile, in anderer Reihenfolge als in der Chronik.
    Journey journey;
    journey.held.insert("adorf");
    for (const char* place : {"markneukirchen", "elsterberg", "osterburg"}) {
        auto there = at(place, 1);
        tell(there, story);
        const auto before = story.parts.size();
        there.held = true;
        tell(there, story);
        check(story.parts.size() == before + 1, std::string(place) + ": bringt ein Teil");
    }
    check(!story.complete() && storyGoal(story, journey) == bellParts[1].hint.str(), "es fehlt noch das Erz");
    check(tell(now, story).empty(), "Marga wartet auf das letzte Teil");
    auto cave = at("drachenhoehle", 1);
    cave.cellar = cave.looted = true;
    tell(cave, story);
    check(story.complete() && tell(now, story) == "teile-komplett ", "jetzt kann Marga gießen");
    check(story.stumps.empty() && !story.befriended(), "der Moosmann ist dafür nicht nötig");

    // Erst die gegossene Glocke lässt Plauen rufen.
    for (const auto& place : places) if (!place.level.empty() && place.level != "plauen") journey.held.insert(place.level);
    check(journey.status("plauen") != Journey::Called, "ohne Glocke kein Finale");
    journey.bell = true;
    check(journey.status("plauen") == Journey::Called, "mit Glocke ruft Plauen");
    now.bell = true;
    check(tell(now, story) == "nacht-der-glocke ", "die Nacht der Glocke wird erzählt");

    // Moosmann: drei Stümpfe, je eine Szene.
    for (const char* place : {"adorf", "syrau", "greiz"}) {
        story.stumps.insert(place);
        check(tell(now, story) == "stumpf-" + std::to_string(story.stumps.size()) + ' ', "Szene zum Stumpf");
    }
    check(story.befriended(), "drei Stümpfe: Freund");

    // Plauen: Zurufe des Königs, Enthüllung, Wahl, beide Enden.
    auto last = at("plauen", 9);
    last.bell = true;
    tell(last, story);
    last.lastDay = true;
    check(tell(last, story) == "letzte-nacht ", "der Abend davor");
    last.day = false;
    for (int phase = 0; phase < 3; ++phase) {
        last.king = phase;
        check(tell(last, story) == "koenig-" + std::to_string(phase) + ' ', "Zuruf des Königs");
    }
    last.day = last.held = true;
    last.king = -1;
    check(tell(last, story) == "enthuellung ", "die Enthüllung");
    for (const char* ending : {"release", "horn"}) {
        Story chosen = story;
        chosen.ending = ending;
        const std::string name = std::string(ending) == "horn" ? "horn" : "entlassen";
        check(tell(last, chosen) == "ende-" + name + " epilog-" + name + ' ', "Ende und Epilog: " + name);
        chosen.done = true;
        Story loaded;
        readKept(writeKept(chosen), loaded);
        check(loaded.ending == ending && loaded.done && loaded.seen == chosen.seen && loaded.parts == chosen.parts && loaded.stumps == chosen.stumps, "gespeichert: " + name);
    }

    // Mitten im Gespräch gespeichert: Es beginnt nach dem Laden von vorn. Unbekanntes fällt weg.
    Story talking = story, loaded;
    talking.scene = "enthuellung";
    talking.parts.insert("quatsch");
    talking.ending = "quatsch";
    readKept(writeKept(talking), loaded);
    check(!loaded.seen.count("enthuellung") && tell(last, loaded) == "enthuellung ", "Gespräch noch einmal");
    check(loaded.parts.size() == bellParts.size() && loaded.ending.empty(), "Unbekanntes fällt weg");

    std::cout << (failures ? "Fehler\n" : "Geschichte: Szenen, Glocke, Moosmann und beide Enden in Ordnung\n");
    return failures;
}
