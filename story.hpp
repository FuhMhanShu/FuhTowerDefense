// Die Geschichte: Szenen, die fünf Teile der Glocke, die Glocke selbst und das Ende. Texte und Auslöser stehen in assets/geschichte.json,
// der Ablauf im Spiel in storyline.hpp, die Handlung in docs/concepts/story.md.
#pragma once

#include "journey.hpp"
#include "texts.hpp"

#include <array>
#include <set>
#include <string>
#include <vector>

namespace towerdefense {

struct Person { std::string id; Told name; std::string picture; };
struct StoryLine { int who = -1; Told text; };      ///< -1: Erzähler
struct Scene {
    std::string id, when, place;                            ///< `when`: siehe sceneTriggers; `place`: Level oder leer
    Told title;
    std::string picture;                                    ///< Bildtafel: Die Zeit steht. Ohne Bild läuft das Gespräch nebenher
    std::string film;                                       ///< Zwischenszene der Engine (scenes/*.cinematic.json) statt Tafel oder Gespräch
    std::string teaches;                                    ///< Klasse, die Wilma danach kennt (gear.hpp, callingKinds)
    std::string part;                                       ///< Teil der Glocke, den die Szene bringt
    bool choice = false;                                    ///< endet mit der Wahl
    std::vector<StoryLine> lines;
};
inline std::vector<Person> people;
inline std::vector<Scene> scenes;                           ///< in der Reihenfolge, in der sie dran sind
inline std::vector<Told> storyCredits;                      ///< Abspann, eine Zeile je Eintrag

/// Wann eine Szene kommen kann. "king-…" sind Zurufe in der letzten Nacht, je eine Zeile.
inline constexpr std::array<const char*, 25> sceneTriggers{"tutorial", "tutorial-night", "tutorial-end", "tutorial-go", "arrival", "held", "cellar", "cellar-done", "clapper", "second-day", "road", "parts", "bell", "last-day", "last-night",
                                                           "king-0", "king-1", "king-2", "finale", "release", "horn", "moss", "stump-1", "stump-2", "stump-3"};

struct BellPart { const char* id; Word name; const char* place; Word hint; };
inline constexpr std::array<BellPart, 5> bellParts{{{"kloeppel", "bell.kloeppel", "adorf", "bell.kloeppel.text"},
                                                    {"erz", "bell.erz", "syrau", "bell.erz.text"},
                                                    {"krone", "bell.krone", "osterburg", "bell.krone.text"},
                                                    {"form", "bell.form", "elsterberg", "bell.form.text"},
                                                    {"ton", "bell.ton", "markneukirchen", "bell.ton.text"}}};
/// Nebenaufgabe: Der Moosmann bittet um drei gezeichnete Baumstümpfe, in jedem Ort steht einer.
constexpr const char* stump = "stumpf";
constexpr int stumpsWanted = 3;
constexpr const char* foundry = "adorf";                    ///< hier wird die Glocke gegossen
constexpr const char* bellNight = "nacht-der-glocke";       ///< ihre Nacht in balance.json ("placeNights")

// Aus balance.json ("story")
inline float finalKingHealth = 1.f;                         ///< so viel mehr Leben hat der König im Finale
inline float bellDamage = 0.f, bellPush = 0.f;              ///< je Schlag, für alle Untoten des Ortes
inline int bellStrokes = 3;
inline float bellBeat = 1.4f;                               ///< Sekunden zwischen zwei Schlägen
inline float vineRadius = 10.f, vineSlow = 0.f;             ///< Ranken um einen gezeichneten Stumpf
inline float vineEvery = 20.f, vineSeconds = 0.f;           ///< der Moosmann hält in den großen Nächten alle fest

struct Story {
    std::set<std::string> parts, seen;
    std::set<std::string> stumps;       ///< Orte mit gezeichnetem Stumpf
    std::string ending;                 ///< "release" oder "horn"
    bool done = false;                  ///< Abspann gesehen
    // Nur für den Augenblick:
    std::string scene;                  ///< läuft gerade
    int line = 0;
    double shown = 0.0;                 ///< Sekunden, die diese Zeile schon steht
    bool choosing = false, credits = false, chronicle = false;
    int strokes = 0;                    ///< Schläge, die noch kommen
    float beat = 0.f;
    std::string rung;                   ///< Ort und Tag des letzten Läutens: einmal je Nacht
    int nights = -1;                    ///< überstandene Nächte vor der Nacht der Glocke
    int kingPhase = -1;
    std::string shout;                  ///< Zuruf mitten in der Nacht
    float shouting = 0.f;
    float swinging = 0.f;               ///< Sekunden, die die Glocke noch schwingt
    float vines = 0.f, grasp = 0.f;     ///< Sekunden bis zu den nächsten Ranken
    bool befriended() const { return int(stumps.size()) >= stumpsWanted; }

    bool complete() const { return parts.size() >= bellParts.size(); }
};

inline Json writeKept(const Story& story) {
    Json out = jsonObject();
    out.obj["parts"] = json(story.parts);
    auto seen = story.seen;
    if (!story.scene.empty()) seen.erase(story.scene); // mitten im Gespräch gespeichert: nach dem Laden von vorn
    out.obj["seen"] = json(seen);
    out.obj["stumps"] = json(story.stumps);
    out.obj["ending"] = json(story.ending);
    out.obj["done"] = json(story.done ? 1.0 : 0.0);
    return out;
}
inline void readKept(const Json& from, Story& story) {
    std::set<std::string> parts;
    readNames(from, "parts", parts);
    for (const auto& part : bellParts) if (parts.count(part.id)) story.parts.insert(part.id);
    readNames(from, "seen", story.seen);
    readNames(from, "stumps", story.stumps);
    if (from.contains("ending")) story.ending = from.at("ending").asString();
    if (story.ending != "release" && story.ending != "horn") story.ending.clear();
    int done = 0;
    readNumber(from, "done", done);
    story.done = done != 0;
}

inline Story currentStory(const fuhgame::entity::Registry& registry) {
    Story story;
    registry.each<Story>([&](fuhgame::entity::Entity, const Story& value) { story = value; });
    return story;
}
inline const Scene* sceneNamed(const std::string& id) {
    for (const auto& scene : scenes) if (scene.id == id) return &scene;
    return nullptr;
}
/// Eine Bildtafel, die Wahl, die Chronik oder der Abspann: Die Zeit steht, kein Klick erreicht die Welt.
inline bool storyBoard(const Story& story) {
    const Scene* scene = sceneNamed(story.scene);
    return story.choosing || story.credits || story.chronicle || (scene && !scene->picture.empty());
}
inline bool storyOpen(const fuhgame::entity::Registry& registry) { return storyBoard(currentStory(registry)); }

/// Was gerade gilt; daraus folgt, welche Szene dran ist.
struct StoryMoment {
    std::string level;
    bool tutorial = false, tutorialNight = false, tutorialEnd = false, tutorialGo = false, day = true;
    bool held = false, cellar = false, looted = false;
    bool lastDay = false;               ///< Tag vor der letzten Nacht
    bool lastNight = false;             ///< die letzte Nacht hat begonnen
    bool road = false;                  ///< unterwegs im Land oder an einem anderen Ort als Adorf
    int dayNumber = 1;
    bool bell = false;
    int places = 0;                     ///< gehaltene Orte
    int king = -1;                      ///< Phase des Königs im Finale
};
inline bool sceneFits(const Scene& scene, const StoryMoment& now, const Story& story) {
    if (story.seen.count(scene.id) || (!scene.place.empty() && scene.place != now.level)) return false;
    const auto& when = scene.when;
    if (when.rfind("king-", 0) == 0) return !now.day && now.king == when.back() - '0';
    if (when == "tutorial") return now.tutorial && !now.tutorialEnd && !now.tutorialNight;
    if (when == "tutorial-night") return now.tutorialNight;
    if (when == "tutorial-go") return now.tutorialGo;
    if (when == "tutorial-end") return now.tutorial && now.tutorialEnd;
    if (when == "last-night") return now.lastNight && !now.held;
    if (now.tutorial || !now.day) return false; // nachts hört niemand zu
    if (when == "arrival") return !now.held && !now.cellar;
    if (when == "held") return now.held;
    if (when == "cellar") return now.cellar && !now.looted;
    if (when == "cellar-done") return now.cellar && now.looted;
    if (when == "clapper") return !now.cellar && story.parts.count("kloeppel") > 0; // zurück aus der Gruft
    if (when == "second-day") return !now.cellar && (now.dayNumber >= 2 || now.held);
    if (when == "road") return now.road && now.places > 0;
    if (when == "parts") return now.held && story.complete() && !now.bell;
    if (when == "bell") return now.bell;
    if (when == "last-day") return now.lastDay && !now.held;
    if (when == "moss") return now.places > 0 && !now.cellar && story.stumps.empty();
    if (when.rfind("stump-", 0) == 0) return int(story.stumps.size()) >= when.back() - '0';
    if (when == "finale") return now.held && story.ending.empty();
    return when == story.ending; // "release", "horn"
}
inline const Scene* nextScene(const StoryMoment& now, const Story& story) {
    for (const auto& scene : scenes) if (sceneFits(scene, now, story)) return &scene;
    return nullptr;
}
/// Alle Szenen zu diesem Auslöser sind vorbei (oder es gibt keine).
inline bool told(const Story& story, const char* when) {
    for (const auto& scene : scenes) if (scene.when == when && (!story.seen.count(scene.id) || story.scene == scene.id)) return false;
    return true;
}
/// So lange steht eine Zeile, wenn niemand weiterklickt.
inline double lineSeconds(const std::string& text) { return 2.5 + double(text.size()) / 15.0; }

/// Das nächste Ziel, für die Chronik.
inline std::string storyGoal(const Story& story, const Journey& journey) {
    if (story.done) return tr("goal.done");
    if (journey.bell) return tr("goal.finale");
    if (journey.held.empty()) return tr("goal.first");
    for (const auto& part : bellParts) if (!story.parts.count(part.id)) return part.hint;
    return tr("goal.cast");
}

} // namespace towerdefense
