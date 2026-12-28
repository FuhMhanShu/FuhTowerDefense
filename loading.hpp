// Ladebildschirm: Bild, Name und ein Tipp je Level. Texte stehen in assets/laden.json, Bilder macht tools/make_loading_pictures.py.
#pragma once

#include "hud.hpp"
#include "texts.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace towerdefense {

struct LoadingScreens {
    std::map<std::string, std::pair<Told, Told>> levels; ///< Name und Unterzeile
    std::vector<Told> hints;
};

/// Fehlt etwas, lädt das Spiel trotzdem: dann steht nur der Balken da.
inline LoadingScreens readLoadingScreens(const std::filesystem::path& folder) {
    LoadingScreens out;
    std::ifstream file(folder / "assets" / "laden.json");
    const std::string text{std::istreambuf_iterator<char>(file), {}};
    fuhglgraphics::io::Json root;
    std::string error;
    if (!fuhglgraphics::io::parseJson(text, root, &error) || !root.contains("levels") || !root.contains("hints")) {
        std::cerr << "assets/laden.json: " << (error.empty() ? "levels oder hints fehlt" : error) << '\n';
        return out;
    }
    for (const auto& [id, words] : root.at("levels").obj)
        if (words.arr.size() == 2) out.levels[id] = {words.arr[0].asString(), words.arr[1].asString()};
    for (const auto& hint : root.at("hints").arr) out.hints.push_back(hint.asString());
    return out;
}

inline fuhgame::hud::HudLoading loadingScreen(const LoadingScreens& screens, const std::filesystem::path& folder, const std::string& level) {
    fuhgame::hud::HudLoading view;
    static std::string before;
    view.quiet = isLand(level) && isLand(before); // zu Fuß weiter: Das letzte Bild bleibt stehen
    before = level;
    if (view.quiet) return view;
    view.style = comicStyle();
    view.title = "Call of the Vogt";
    const std::string shown = isLand(level) ? "land" : level;
    if (const auto found = screens.levels.find(shown); found != screens.levels.end()) view.title = found->second.first, view.subtitle = found->second.second;
    static std::size_t next = std::size_t(std::chrono::system_clock::now().time_since_epoch() / std::chrono::seconds(1)); // jedes Mal ein anderer
    if (!screens.hints.empty()) view.hint = tr("loading.hint", {{"hint", screens.hints[next++ % screens.hints.size()].str()}});
    view.image = fuhgame::hud::loadHudPicture((folder / "assets/hud" / ("laden-" + shown + ".jpg")).string(), "laden");
    return view;
}

} // namespace towerdefense
