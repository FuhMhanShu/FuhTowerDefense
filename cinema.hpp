// Zwischenszenen (docs/concepts/zwischenszenen.md): wann sie kommen, und der Decoder des Vorspanns als Bildquelle der Engine.
// Was zu sehen ist, steht in assets/szenen/, geschrieben von tools/make_scenes.py.
#pragma once

#include "endlesskept.hpp"
#include "startup/movie.hpp"
#include "state.hpp"
#include "tutorial.hpp"

#include <fuhgame/project/media.hpp>
#include <fuhgame/project/native_modules.hpp>
#include <fuhgame/runtime/cinematic.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

namespace towerdefense {

/// Testläufe ohne Fenster spielen ohne Szenen: Sie halten die Zeit an und verschöben jeden Ablauf. VOGT_SZENEN=1 schaltet sie dort ein.
inline bool cinema = false;
inline std::string wantedScene; ///< VOGT_SZENEN=szene-...: diese statt der üblichen, zum Ansehen und Prüfen

/// Einmal je Level, im ersten Schritt. Ob jemand sie schon kennt, weiß die Engine ("once").
inline fuhgame::project::NativeSystem cinemaSystem() {
    using namespace fuhgame;
    struct Asked {};
    return {{"tower-defense.cinema", entity::Phase::Fixed, -2, {entity::ComponentAccess::write<runtime::PlayCinematic>()}},
            [](entity::Registry& registry, const entity::SystemStep&) {
                bool asked = false;
                registry.each<Asked>([&](entity::Entity, Asked&) { asked = true; });
                if (asked || !cinema) return;
                registry.emplace<Asked>(registry.create());
                if (endlessGame(registry)) return; // dort wird nichts erzählt
                const auto level = currentLevel(registry);
                const char* scene = onTutorial(registry) ? "szene-milmesgrund" : level.id == "adorf" ? "szene-adorf" : nullptr;
                if (!wantedScene.empty()) scene = wantedScene.c_str();
                if (scene) registry.emplace<runtime::PlayCinematic>(registry.create(), runtime::PlayCinematic{scene});
            }};
}

/// Der Film vom Programmstart (assets/startup/trailer.parts) als Bildquelle für Zwischenszenen.
class FilmReader final : public fuhgame::project::MediaReader {
public:
    explicit FilmReader(std::filesystem::path folder) : folder_(std::move(folder)) {}
    bool start(std::string& error) {
        movie_ = std::make_unique<startup::Movie>();
        frame_ = 0;
        return movie_->open(folder_, error);
    }
    bool next(fuhgame::project::MediaPicture& out, std::string&) override {
        if (!movie_) return false;
        const double seconds = double(frame_) / movie_->fps();
        if (frame_ > 0) { // das erste Bild liegt nach dem Öffnen bereit; advanceTo geht je Aufruf höchstens zwei Sekunden weit
            while (!movie_->ended() && movie_->frames() <= frame_) movie_->advanceTo(seconds);
            if (movie_->frames() <= frame_) return false;
        }
        ++frame_;
        out.at = seconds * 1000.0, out.width = movie_->width(), out.height = movie_->height(), out.rgba = movie_->pixels();
        return true;
    }
    bool seek(double milliseconds) override { // der Decoder kann nur vorwärts
        const auto wanted = movie_ ? std::size_t(std::max(0.0, milliseconds) / 1000.0 * movie_->fps()) : 0;
        std::string ignored;
        if (!movie_ || wanted + 1 < movie_->frames()) if (!start(ignored)) return false;
        frame_ = wanted;
        return true;
    }
private:
    std::filesystem::path folder_;
    std::unique_ptr<startup::Movie> movie_;
    std::size_t frame_ = 0;
};
inline std::unique_ptr<fuhgame::project::MediaReader> openFilm(const std::filesystem::path& root, const std::string& path, std::string& error) {
    auto reader = std::make_unique<FilmReader>((root / std::filesystem::u8path(path)).parent_path());
    if (!reader->start(error)) return nullptr;
    return reader;
}

/// Wer den Vorspann beim Start gesehen hat, findet ihn im Pausemenü unter "Szenen" (die Liste der Engine, eine ID je Zeile).
inline void rememberFilm(const std::filesystem::path& saves) {
    const std::string id = "szene-vorspann";
    std::ifstream in(saves / "scenes.txt");
    for (std::string line; std::getline(in, line);) if (line == id) return;
    in.close();
    std::error_code ignored;
    std::filesystem::create_directories(saves, ignored);
    std::ofstream(saves / "scenes.txt", std::ios::app) << id << '\n';
}

} // namespace towerdefense
