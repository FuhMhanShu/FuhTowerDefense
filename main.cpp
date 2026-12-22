// FuhTowerDefense: eigener Host mit dem Spielmodul "native.tower-defense".
// Aufruf wie beim Engine-Player, zusätzlich --editor. Grafik: ohne Angabe "high".
#include "slots.hpp"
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
    module.systems.push_back(towerdefense::waveSystem(4.0)); // alle 4 s ein Zombie
    module.systems.push_back(towerdefense::slotSystem());
    module.readout = [](const entity::Registry& registry) {
        return std::vector<std::string>{"Spielmodul M1", towerdefense::selectionText(registry),
                                        towerdefense::arrivedText(registry),
                                        towerdefense::defeatedText(registry)};
    };
    std::string error;
    if (!catalog.add(std::move(module), error)) {
        std::cerr << "Spielmodul ungültig: " << error << '\n';
        return 1;
    }

    std::vector<char*> args{argv[0]};
    bool editor = false, quality = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--editor") { editor = true; continue; }
        if (std::string_view(argv[i]) == "--quality") quality = true;
        args.push_back(argv[i]);
    }
    char flag[] = "--quality", high[] = "high";
    if (!editor && !quality) { args.push_back(flag); args.push_back(high); }
    const int count = int(args.size());
    args.push_back(nullptr);
    return editor ? host::runEditor(count, args.data(), std::move(catalog))
                  : host::runPlayer(count, args.data(), std::move(catalog));
}
