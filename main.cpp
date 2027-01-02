// FuhTowerDefense: eigener Host mit dem Spielmodul "native.tower-defense".
// Aufruf wie beim Engine-Player, zusätzlich --editor. Grafik: ohne Angabe "high".
#include "itemshots.hpp"
#include "aspects.hpp"
#include "audio.hpp"
#include "balance.hpp"
#include "bau.hpp"
#include "cinema.hpp"
#include "comicfont.hpp"
#include "crypt.hpp"
#include "daycycle.hpp"
#include "endless.hpp"
#include "fire.hpp"
#include "held.hpp"
#include "ki.hpp"
#include "journeymap.hpp"
#include "hud.hpp"
#include "tips.hpp"
#include "lairs.hpp"
#include "land.hpp"
#include "loading.hpp"
#include "loot.hpp"
#include "models.hpp"
#include "placing.hpp"
#include "powers.hpp"
#include "quest_objectives.hpp"
#include "quests.hpp"
#include "skills.hpp"
#include "slots.hpp"
#include "state.hpp"
#include "storyline.hpp"
#include "traps.hpp"
#include "tutorial.hpp"
#include "walls.hpp"
#include "waves.hpp"
#include "startup/splash.hpp"

#ifdef TD_KONZEPT
#include "tools/konzept_modelle.hpp"
#endif

#include <fuhgame/host/desktop.hpp>
#include <fuhgame/hud/picture_cache.hpp>
#include <fuhgame/project/model_cache.hpp>
#include <fuhgame/project/project_export.hpp>
#include <fuhgame/runtime/save_game.hpp>

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

/// Bauen, Wellen und Kisten gibt es nur oben, nicht in einem Dungeon.
static fuhgame::project::NativeSystem outdoors(fuhgame::project::NativeSystem system) {
    system.callback = [run = std::move(system.callback)](fuhgame::entity::Registry& registry, const fuhgame::entity::SystemStep& step) {
        if (!towerdefense::currentLevel(registry).dungeon) run(registry, step);
    };
    return system;
}

/// Mehr als 120 Zeichen je Zeile lehnt die Engine ab, dann stünde das Spiel still.
static void shortened(std::vector<std::string>& lines) {
    for (auto& line : lines) {
        if (line.size() <= 120) continue;
        std::size_t end = 117;
        while (end > 0 && (static_cast<unsigned char>(line[end]) & 0xC0) == 0x80) --end;
        line = line.substr(0, end) + "...";
    }
}

int main(int argc, char** argv) {
    using namespace fuhgame;
    std::string error;
    // Die Spielwerte liegen im Projektordner; wie die Engine ihn findet: das erste Argument, das einer ist, sonst hier.
    // Im fertigen Paket liegt das Spiel im Ordner game/ neben dem Programm, dann genügt ein Doppelklick.
    std::filesystem::path folder = ".";
    if (std::error_code ignored; !std::filesystem::exists(folder / "project.json", ignored))
        if (const auto beside = project::executablePath(argv[0]).parent_path() / "game"; std::filesystem::exists(beside / "project.json", ignored)) folder = beside;
    for (int i = 1; i < argc; ++i)
        if (argv[i][0] != '-' && std::filesystem::exists(std::filesystem::path(argv[i]) / "project.json")) { folder = argv[i]; break; }
    if (runtime::loadTexts(folder, error) && runtime::languages().empty()) error = "texts/languages.json fehlt";
    if (!error.empty()) { std::cerr << "Texte ungültig: " << error << '\n'; return 1; }
    runtime::setLanguage(runtime::wantedLanguage(runtime::saveGameDirectory("fuh-tower-defense"))); // für den Startbildschirm, der Player wählt gleich selbst
    if (!towerdefense::loadBalance((folder / "balance.json").string(), error)) {
        std::cerr << "Spielwerte ungültig: " << error << '\n';
        return 1;
    }

    if (!towerdefense::loadLand(folder, error)) {
        std::cerr << "Offene Welt ungültig: " << error << '\n';
        return 1;
    }
    if (!towerdefense::ki::start(std::getenv("VOGT_KI"), std::getenv("VOGT_KI_SAAT"))) {
        std::cerr << "VOGT_KI: anfaenger, normal oder profi\n";
        return 1;
    }
    towerdefense::siedlung::file() = (folder / towerdefense::siedlung::file()).string();

    // Splash is a desktop-only presentation; editor and automated CLI runs
    // must not open another window or wait for the movie.
#ifndef TD_KONZEPT
    bool noSplash = false, splashOnly = false;
    const char* backend = std::getenv("FUHGL_BACKEND");
    const char* eglPlatform = std::getenv("EGL_PLATFORM");
    noSplash = (backend && std::string_view(backend) == "surfaceless") ||
               (eglPlatform && std::string_view(eglPlatform) == "surfaceless");
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--splash-preview" && i + 1 < argc)
            return towerdefense::startup::preview(folder, argv[i + 1]) ? 0 : 1;
        if (arg == "--splash-only") splashOnly = true;
        for (auto flag : {"--no-splash", "--editor", "--once", "--screenshot", "--benchmark",
                          "--benchmark-stages", "--ticks", "--pick", "--audio", "--menu",
                          "--effect", "--effect-replay", "--help", "--version"})
            if (arg == flag) noSplash = true;
    }
    if (!noSplash || splashOnly) {
        const auto settings = runtime::loadSoundSettings(runtime::saveGameDirectory("fuh-tower-defense"));
        if (towerdefense::startup::show(folder, settings.music / 10.f) == towerdefense::startup::Result::Quit ||
            splashOnly) return 0;
        towerdefense::rememberFilm(runtime::saveGameDirectory("fuh-tower-defense"));
    }
    const char* scenes = std::getenv("VOGT_SZENEN");
    towerdefense::cinema = !noSplash || scenes;
    if (scenes && std::string_view(scenes).rfind("szene-", 0) == 0) towerdefense::wantedScene = scenes;
    for (int i = 1; i < argc; ++i) if (std::string_view(argv[i]) == "--no-splash" && !(backend && std::string_view(backend) == "surfaceless")) towerdefense::cinema = true;
#endif

    project::NativeModuleCatalog catalog;
    project::NativeModule module;
    module.id = "native.tower-defense";
    if (towerdefense::ki::active()) module.systems.push_back(outdoors(towerdefense::ki::system())); // Testläufe, drückt Knöpfe wie ein Mensch
    module.systems.push_back(outdoors(towerdefense::waveSystem()));
    module.systems.push_back(towerdefense::cinemaSystem());
    module.media = {{".parts", towerdefense::openFilm}};
    module.systems.push_back(towerdefense::endlessSystem());
    module.systems.push_back(towerdefense::daySystem());
    module.systems.push_back(towerdefense::cameraSystem());
    module.systems.push_back(towerdefense::growthSystem()); // gleich danach: liest dessen Knöpfe
    module.systems.push_back(outdoors(towerdefense::buildSystem()));
    module.systems.push_back(outdoors(towerdefense::siteSystem()));
    module.systems.push_back(outdoors(towerdefense::miniMapSystem()));
    module.systems.push_back(outdoors(towerdefense::decoSystem()));
    module.systems.push_back(outdoors(towerdefense::mendSystem()));
    module.systems.push_back(towerdefense::heroSystem()); // vor dem Plündern
    module.systems.push_back(outdoors(towerdefense::powerSystem())); // gleich danach: schickt sie zum Bonus
    module.systems.push_back(towerdefense::storySystem());
    module.systems.push_back(towerdefense::lairSystem());
    module.systems.push_back(towerdefense::cryptSystem());
    module.systems.push_back(towerdefense::landSystem());
    module.systems.push_back(towerdefense::tutorialSystem());
    module.systems.push_back(outdoors(towerdefense::journeySystem()));
    module.systems.push_back(towerdefense::questSystem());
    towerdefense::registerQuests(module);
    towerdefense::registerQuestObjectives(module);
    module.state = towerdefense::nativeState();
    module.openDoors = true;
    module.systems.push_back(outdoors(towerdefense::lootSystem())); // liest Klicks vor dem Bauplatz-System
    module.systems.push_back(outdoors(towerdefense::wallSystem())); // ebenso
    module.systems.push_back(outdoors(towerdefense::placingSystem())); // ebenso, vor Fallen und Bauplätzen
    module.systems.push_back(outdoors(towerdefense::trapSystem())); // ebenso
    module.systems.push_back(outdoors(towerdefense::fireSystem())); // ebenso, nach Mauern und Fallen
    module.systems.push_back(outdoors(towerdefense::skillSystem())); // ebenso
    module.systems.push_back(towerdefense::soundSystem()); // vor dem Bauplatz-System: liest Zahlungen
    module.systems.push_back(outdoors(towerdefense::slotSystem()));
#ifdef TD_KONZEPT
    module.models = towerdefense::konzept::models; // nur für Konzeptgrafiken
#else
    // Rund zehn Sekunden Rechenzeit: nur einmal je Programmstand, danach aus dem Datenordner.
    const auto store = runtime::cacheDirectory("fuh-tower-defense") / "models.bin";
    const auto key = project::fileStamp(project::executablePath(argv[0])) + ' ' + towerdefense::modelValues();
    module.models = [store, key] { return project::cachedModels(store, key, towerdefense::gameModels); };
#endif
    module.readout = [](const entity::Registry& registry) {
        // Höchstens acht Zeilen über alle Module.
        std::vector<std::string> lines{towerdefense::clockText(registry)};
        if (towerdefense::ki::finished()) lines.front() = "KI fertig"; // Protokoll: darauf wartet tools/ki_spieler.py
        if (towerdefense::onLand(registry)) {
            lines.push_back(towerdefense::landText(registry));
            if (const auto task = towerdefense::landTask(registry); !task.empty()) lines.push_back(task);
            lines.push_back(towerdefense::heroText(registry));
            shortened(lines);
            return lines;
        }
        if (towerdefense::currentLevel(registry).dungeon) {
            lines.push_back(towerdefense::lairText(registry));
            lines.push_back(towerdefense::heroText(registry));
            return lines;
        }
        for (auto& line : towerdefense::selectionText(registry)) lines.push_back(std::move(line));
        // Skillbaum, gewählte Falle und Mauern teilen sich eine Zeile.
        const auto skill = towerdefense::skillText(registry), trap = towerdefense::trapText(registry);
        lines.push_back(!skill.empty() ? skill : !trap.empty() ? trap : towerdefense::wallText(registry));
        lines.push_back(towerdefense::defeatedText(registry) + ", " + towerdefense::arrivedText(registry));
        lines.back() += ", " + towerdefense::lairText(registry);
        lines.push_back(towerdefense::heroText(registry));
        if (const auto placing = towerdefense::placingText(registry); !placing.empty()) lines.push_back(placing);
        if (const auto fire = towerdefense::fireText(registry); !fire.empty()) lines.push_back(fire);
        if (const auto journey = towerdefense::journeyText(registry); !journey.empty()) lines.push_back(journey);
        if (const auto story = towerdefense::storyText(registry); !story.empty()) lines.push_back(story);
        if (const auto storm = towerdefense::endlessText(registry); !storm.empty()) lines.push_back(storm);
        auto loot = towerdefense::lootText(registry);
        if (const auto plans = towerdefense::currentPlans(registry).found.size(); plans > 0) loot.front() += ", Baupläne " + std::to_string(plans) + "/" + std::to_string(towerdefense::planKinds.size()); // Protokoll
        if (const auto rage = towerdefense::rageText(registry); !rage.empty()) loot.front() += ", " + rage;
        for (auto& line : loot) lines.push_back(std::move(line));
        shortened(lines);
        while (lines.size() > 8) lines.erase(lines.begin() + 1); // welcher Bauplatz gewählt ist, zeigt auch der grüne Kreis
        return lines;
    };
    module.hud = towerdefense::explainedHud; // die Textzeilen oben bleiben für Protokoll, Tests und Editor
    const auto drawings = runtime::cacheDirectory("fuh-tower-defense") / "pictures.bin"; // gezeichnet nur einmal je Programmstand
    module.hudPictures = [art = folder / "assets/hud", drawings, stamp = project::fileStamp(project::executablePath(argv[0]))] {
        auto all = hud::cachedPictures(drawings, stamp, [] {
            auto drawn = towerdefense::hudart::pictures();
            towerdefense::hudart::itemPictures(drawn);
            towerdefense::hudart::itemShots(drawn); // wo es ein Modell gibt, zeigt das Fach das Modell
            towerdefense::storyart::pictures(drawn);
            return drawn;
        });
        for (const char* name : {"reisekarte", "aspekte", "wilma", "tafel-chronik", "tafel-sturm", "tafel-glocke", "tafel-enthuellung", "tafel-wahl", "tafel-entlassen", "tafel-horn", "tafel-epilog"}) // Grund der Tafeln, von tools/make_map.py und tools/make_inventory_art.py
            if (auto picture = hud::loadHudPicture((art / (std::string(name) + ".png")).string(), name)) all.push_back(std::move(*picture));
            else std::cerr << "assets/hud/" << name << ".png fehlt, die Tafel bleibt leer\n";
        return all;
    };
    module.hudFont = towerdefense::comicfont::font;
    module.openStarts = [](const std::string&) { return project::OpenStarts{towerdefense::freedPlaces(), towerdefense::tr("storm.locked")}; };
    module.loading = [screens = towerdefense::readLoadingScreens(folder), folder](const project::LoadingLevel& level) { return towerdefense::loadingScreen(screens, folder, level.id); };
    if (!catalog.add(std::move(module), error)) {
        std::cerr << "Spielmodul ungültig: " << error << '\n';
        return 1;
    }

    std::vector<char*> args{argv[0]};
    bool editor = false, quality = false, style = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--no-splash" || std::string_view(argv[i]) == "--splash-only") continue;
        if (std::string_view(argv[i]) == "--editor") { editor = true; continue; }
        if (std::string_view(argv[i]) == "--quality") quality = true;
        if (std::string_view(argv[i]) == "--style" || std::string_view(argv[i]) == "--comic") style = true;
        args.push_back(argv[i]);
    }
    char flag[] = "--quality", high[] = "high";
    if (!editor && !quality) { args.push_back(flag); args.push_back(high); }
    char styleFlag[] = "--comic", comic[] = "40"; // Prozent, Stilblatt: docs/concepts/stil.md
    if (!editor && !style) { args.push_back(styleFlag); args.push_back(comic); }
    const int count = int(args.size());
    args.push_back(nullptr);
    return editor ? host::runEditor(count, args.data(), std::move(catalog))
                  : host::runPlayer(count, args.data(), std::move(catalog));
}
