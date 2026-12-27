// Endlosmodus „Hordensturm“, Teil 2: Schwierigkeit wählen, Nachschub, Belohnung nach jeder Fürstennacht, Ende und Rekorde.
// Ein eigener Modus im Hauptmenü (game.json, "modes") mit eigenem Spielstand. Die Nächte selbst: sturm.hpp.
#pragma once

#include "endlesskept.hpp"
#include "growth.hpp"
#include "waves.hpp"

#include <fuhgame/hud/game_hud.hpp>
#include <fuhgame/runtime/save_game.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace towerdefense {

struct SturmRecord { int nights = 0, defeated = 0; };
/// Beste Läufe je Ort und Schwierigkeit, eine Datei neben den Spielständen.
struct SturmRecords {
    std::map<std::string, SturmRecord> best;
    static std::string key(const std::string& level, int grade) { return level + "-" + std::to_string(grade); }
    static std::filesystem::path file() { return fuhgame::runtime::saveGameDirectory("fuh-tower-defense") / "sturm-rekorde.json"; }
    SturmRecord of(const std::string& level, int grade) const {
        const auto found = best.find(key(level, grade));
        return found == best.end() ? SturmRecord{} : found->second;
    }
    /// Zählt nur, was besser ist: erst die Nächte, dann die Besiegten.
    bool add(const std::string& level, int grade, SturmRecord run) {
        auto& old = best[key(level, grade)];
        if (run.nights < old.nights || (run.nights == old.nights && run.defeated <= old.defeated)) return false;
        old = run;
        return true;
    }
    void read(const std::filesystem::path& path) {
        std::ifstream in(path);
        const std::string text{std::istreambuf_iterator<char>(in), {}};
        Json root;
        if (!fuhglgraphics::io::parseJson(text, root) || !root.isObject()) return; // fehlt oder kaputt: von vorn
        for (const auto& [name, value] : root.obj) {
            SturmRecord run;
            readNumber(value, "nights", run.nights);
            readNumber(value, "defeated", run.defeated);
            if (run.nights >= 0 && run.defeated >= 0) best[name] = run;
        }
    }
    void write(const std::filesystem::path& path) const {
        Json root = jsonObject();
        for (const auto& [name, run] : best) {
            root.obj[name] = jsonObject();
            root.obj[name].obj["nights"] = json(run.nights);
            root.obj[name].obj["defeated"] = json(run.defeated);
        }
        std::error_code ignored;
        std::filesystem::create_directories(path.parent_path(), ignored);
        std::ofstream(path) << fuhglgraphics::io::writeJson(root) << '\n';
    }
};

inline void readKept(const Json& from, Endless& now) {
    double seed = 1.0;
    readNumber(from, "seed", seed);
    now.seed = std::uint32_t(std::clamp(seed, 1.0, 4294967295.0));
    readNumber(from, "grade", now.grade);
    now.grade = std::clamp(now.grade, -1, int(sturmGrades.size()) - 1);
    readNumber(from, "nights", now.nights);
    readNumber(from, "reward", now.reward);
}
inline Json writeKept(const Endless& now) {
    Json out = jsonObject();
    out.obj["seed"] = json(double(now.seed));
    out.obj["grade"] = json(now.grade);
    out.obj["nights"] = json(now.nights);
    out.obj["reward"] = json(now.reward);
    return out;
}

inline int sturmSupply(int nights) { return std::min(sturmGold + sturmGoldMore * nights, sturmGoldMost); }

inline fuhgame::project::NativeSystem endlessSystem() {
    using namespace fuhgame;
    return {{"tower-defense.endless", entity::Phase::Fixed, -3, {entity::ComponentAccess::write<Endless>(), entity::ComponentAccess::write<Waves>()}},
            [](entity::Registry& registry, const entity::SystemStep& step) {
                sturmNights = currentLevel(registry).mode == endlessMode;
                if (!sturmNights) return;
                const auto level = currentLevel(registry);
                entity::Entity state{};
                bool found = false;
                registry.each<Endless>([&](entity::Entity entity, Endless&) { state = entity; found = true; });
                if (!found) {
                    state = registry.create();
                    Endless begin = kept<Endless>(registry, "endless");
                    if (begin.grade < 0) begin.seed = std::uint32_t(std::chrono::system_clock::now().time_since_epoch() / std::chrono::milliseconds(1)) | 1u;
                    SturmRecords records;
                    records.read(SturmRecords::file());
                    for (std::size_t i = 0; i < sturmGrades.size(); ++i) begin.best[i] = records.of(level.id, int(i)).nights;
                    registry.emplace<Endless>(state, begin);
                }
                Endless& now = *registry.get<Endless>(state); // nichts hier legt einen weiteren Lauf an
                const Clock clock = currentClock(registry); // Knöpfe vom letzten Schritt
                if (now.grade < 0)
                    for (int i = 0; i < int(sturmGrades.size()); ++i) if (clock.pushed("sturm-grade-" + std::to_string(i))) now.grade = i, now.time = 0.0;
                sturmSeed = now.seed;
                sturmShare = sturmGrades[std::size_t(std::max(0, now.grade))].share;
                sturmGradeTough = sturmGrades[std::size_t(std::max(0, now.grade))].tough;
                now.time += step.seconds;
                if (now.over) {
                    if (clock.pushed("sturm-again")) registry.emplace<runtime::EndRunRequest>(registry.create(), runtime::EndRunRequest{false});
                    if (clock.pushed("sturm-title")) registry.emplace<runtime::EndRunRequest>(registry.create(), runtime::EndRunRequest{true});
                    return;
                }
                if (level.dungeon || now.grade < 0) return;
                Waves waves;
                registry.each<Waves>([&](entity::Entity, const Waves& value) { waves = value; });
                const auto pay = [&](const char* variable, int amount) { if (amount > 0) registry.emplace<runtime::VariableRequest>(registry.create(), runtime::VariableRequest{variable, double(amount)}); };
                const auto note = [&] { // nach jeder Nacht, dann geht auch bei einem Absturz nichts verloren
                    SturmRecords records;
                    records.read(SturmRecords::file());
                    if (!records.add(level.id, now.grade, {waves.nights, waves.defeated})) return;
                    now.record = waves.nights > now.best[std::size_t(now.grade)];
                    records.write(SturmRecords::file());
                };
                if (waves.nights > now.nights) { // ein neuer Morgen
                    now.nights = waves.nights;
                    now.time = 0.0;
                    pay("game.gold", sturmSupply(waves.nights));
                    pay("game.wood", 6);
                    pay("game.stone", 6);
                    pay("game.iron", 3);
                    if (sturmFeastNight(waves.nights)) now.reward = waves.nights;
                    note();
                }
                if (waves.fallen) {
                    now.over = true;
                    note();
                    return;
                }
                if (now.reward > 0) {
                    const int size = 1 + now.reward / sturmFeast;
                    if (clock.pushed("sturm-goods")) {
                        pay("game.gold", 100 * std::min(size, 6));
                        pay("game.wood", 12 * std::min(size, 6));
                        pay("game.stone", 12 * std::min(size, 6));
                        pay("game.iron", 6 * std::min(size, 6));
                    } else if (clock.pushed("sturm-gear")) registry.emplace<GearFind>(registry.create(), GearFind{5, int(Epic)});
                    else if (clock.pushed("sturm-lives")) {
                        registry.each<Waves>([&](entity::Entity, Waves& value) { value.lives = std::min(value.lives + sturmLives, 2 * placeLives); });
                        pay("game.skillpoints", 1);
                    } else return;
                    now.reward = 0;
                    now.time = 0.0;
                }
            }};
}

inline void endlessHud(const fuhgame::entity::Registry& registry, fuhgame::hud::GameHud& hud) {
    using namespace fuhgame::hud;
    if (!endlessGame(registry)) return;
    const Endless now = currentEndless(registry);
    const Clock clock = currentClock(registry);
    Waves waves;
    registry.each<Waves>([&](fuhgame::entity::Entity, const Waves& value) { waves = value; });
    const auto level = currentLevel(registry);
    const int at = placeOf(level.id);
    const std::string place = at >= 0 ? places[std::size_t(at)].name : level.id;
    const auto nights = [](int count) { return std::to_string(count) + (count == 1 ? " Nacht" : " Nächte"); };
    hud.corner.erase(std::remove_if(hud.corner.begin(), hud.corner.end(), [](const HudButton& button) { return button.id == "map"; }), hud.corner.end());
    if (hud.warning.rfind("König", 0) == 0) hud.warning.replace(0, std::string("König").size(), "Untotenfürst");
    HudBoard board;
    board.picture = "tafel-sturm";
    if (now.grade < 0) {
        board.title = "Hordensturm – " + place;
        board.info = HudInfo{"face-king", "Wie lange hältst du?", "Jede Nacht kommen mehr. Es gibt keine letzte Welle, nur deine Rekorde. Gebaut und geplündert wird am Tag, gespeichert auch.", -1.f, ""};
        for (std::size_t i = 0; i < sturmGrades.size(); ++i) {
            board.details.push_back(std::string(sturmGrades[i].name) + ": " + (now.best[i] > 0 ? "Rekord " + nights(now.best[i]) : "noch kein Rekord"));
            board.buttons.push_back({"sturm-grade-" + std::to_string(i), i == 0 ? "home" : i == 1 ? "sword" : "face-dead", sturmGrades[i].name});
        }
        board.buttons.front().chosen = true;
        hud.board = std::move(board);
    } else if (now.over) {
        board.title = place + " ist gefallen";
        board.info = HudInfo{"face-king", now.record ? "Neuer Rekord!" : "Der Sturm ist vorbei", "Du hast " + nights(waves.nights) + " überstanden und " + std::to_string(waves.defeated) + " Untote besiegt.", -1.f, ""};
        board.details = {"Schwierigkeit: " + std::string(sturmGrades[std::size_t(now.grade)].name), "Bester Lauf: " + nights(std::max(now.best[std::size_t(now.grade)], waves.nights))};
        board.buttons = {{"sturm-again", "sword", "Noch einmal"}, {"sturm-title", "home", "Hauptmenü"}};
        board.buttons.front().chosen = true;
        hud.board = std::move(board);
    } else if (now.reward > 0 && !level.dungeon) {
        const int size = std::min(1 + now.reward / sturmFeast, 6);
        board.title = "Die Fürstennacht ist überstanden";
        board.info = HudInfo{"star", "Such dir etwas aus", nights(waves.nights) + " überstanden. Die Leute von " + place + " danken dir.", -1.f, ""};
        board.details = {"Vorräte: +" + std::to_string(100 * size) + " Gold, +" + std::to_string(12 * size) + " Holz,", "    +" + std::to_string(12 * size) + " Stein, +" + std::to_string(6 * size) + " Eisen", "Ausrüstung: ein episches Stück für Wilma",
                         "Festung: +" + std::to_string(sturmLives) + " Leben, ein Skillpunkt"};
        board.buttons = {{"sturm-goods", "chest", "Vorräte"}, {"sturm-gear", "sword", "Ausrüstung"}, {"sturm-lives", "heart", "Festung stärken"}};
        hud.board = std::move(board);
    } else if (clock.phase == Phase::Day && !level.dungeon && now.time < 12.0) {
        const auto& theme = sturmThemes()[std::size_t(sturmTheme(now.seed, clock.day))];
        const bool feast = sturmFeastNight(clock.day);
        hud.guide = HudGuide{feast ? "face-king" : "moon", "Nacht " + std::to_string(clock.day) + ": " + (feast ? "Der Untotenfürst" : theme.name), feast ? "Er führt die Horde selbst an. Danach darfst du dir etwas aussuchen." : theme.hint, 0, 0};
    }
}

/// Für Protokoll und Tests.
inline std::string endlessText(const fuhgame::entity::Registry& registry) {
    if (!endlessGame(registry)) return {};
    const Endless now = currentEndless(registry);
    std::string text = "Hordensturm: ";
    if (now.grade < 0) return text + "Schwierigkeit wählen";
    text += std::string(sturmGrades[std::size_t(now.grade)].name) + ", überstanden " + std::to_string(now.nights) + ", heute " + sturmThemes()[std::size_t(sturmTheme(now.seed, currentClock(registry).day))].name + " mit " +
            std::to_string(waveSize(currentClock(registry).day));
    if (now.reward > 0) text += ", Belohnung";
    if (now.over) text += now.record ? ", vorbei, neuer Rekord" : ", vorbei";
    return text;
}

} // namespace towerdefense
