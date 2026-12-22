// FuhTowerDefense: Tower Defense im Vogtland auf Basis der FuhGameEngine.
// Startet den Engine-Player mit dem Projektordner.
#include <fuhgame/core/version.hpp>
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    auto info = fuhgame::buildInfo();
    std::cout << "FuhTowerDefense - Zombies im Vogtland\n";
    std::cout << "FuhGameEngine " << info.engineVersion
              << ", FuhGlGraphics " << info.graphicsVersion << "\n\n";

    std::string projectDir = ".";
    if (argc > 1) projectDir = argv[1];

    std::string cmd = "./fuhgame_player \"" + projectDir + "\"";
    for (int i = 2; i < argc; ++i) {
        cmd += " ";
        cmd += argv[i];
    }

    std::cout << "Starte: " << cmd << "\n";
    return std::system(cmd.c_str());
}
