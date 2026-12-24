// FuhTowerDefense: eigener Host mit dem Spielmodul "native.tower-defense".
// Aufruf wie beim Engine-Player, zusätzlich --editor. Grafik: ohne Angabe "high".
#include "daycycle.hpp"
#include "loot.hpp"
#include "models.hpp"
#include "skills.hpp"
#include "slots.hpp"
#include "traps.hpp"
#include "walls.hpp"
#include "waves.hpp"

#include <fuhgame/host/desktop.hpp>

#include <iostream>
#include <string>
#include <string_view>
#include <vector>

int main(int argc, char** argv) {
    using namespace fuhgame;
    project::NativeModuleCatalog catalog;
    project::NativeModule module;
    module.id = "native.tower-defense";
    module.systems.push_back(towerdefense::waveSystem(3.0)); // in der Welle alle 3 s ein Gegner
    module.systems.push_back(towerdefense::daySystem());
    module.systems.push_back(towerdefense::decoSystem());
    module.systems.push_back(towerdefense::lootSystem()); // liest Klicks vor dem Bauplatz-System
    module.systems.push_back(towerdefense::wallSystem()); // ebenso
    module.systems.push_back(towerdefense::trapSystem()); // ebenso
    module.systems.push_back(towerdefense::skillSystem()); // ebenso
    module.systems.push_back(towerdefense::slotSystem());
    module.models = towerdefense::gameModels;
    module.readout = [](const entity::Registry& registry) {
        // Höchstens acht Zeilen über alle Module.
        std::vector<std::string> lines{towerdefense::clockText(registry)};
        for (auto& line : towerdefense::selectionText(registry)) lines.push_back(std::move(line));
        // Skillbaum, gewählte Falle und Mauern teilen sich eine Zeile.
        const auto skill = towerdefense::skillText(registry), trap = towerdefense::trapText(registry);
        lines.push_back(!skill.empty() ? skill : !trap.empty() ? trap : towerdefense::wallText(registry));
        lines.push_back(towerdefense::defeatedText(registry) + ", " + towerdefense::arrivedText(registry));
        for (auto& line : towerdefense::lootText(registry)) lines.push_back(std::move(line));
        return lines;
    };
    std::string error;
    if (!catalog.add(std::move(module), error)) {
        std::cerr << "Spielmodul ungültig: " << error << '\n';
        return 1;
    }

    std::vector<char*> args{argv[0]};
    bool editor = false, quality = false, style = false;
    for (int i = 1; i < argc; ++i) {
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
