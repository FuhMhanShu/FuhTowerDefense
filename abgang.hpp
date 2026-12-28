// Wie Besiegte verschwinden: kurz liegen, dann ein Abgang mit Witz. Die Bewegungen kennt die Engine (runtime::Leave), hier steht, wer welchen bekommt.
#pragma once

#include "enemies.hpp"

#include <fuhgame/runtime/leaving.hpp>
#include <fuhglgraphics/procedural/mesh_builder.hpp>

#include <array>
#include <cmath>
#include <vector>

namespace towerdefense {

inline fuhgame::runtime::Leave leaveOf(const EnemyType& type, int number) {
    using Way = fuhgame::runtime::Leave::Way;
    constexpr std::array<Way, 5> any{Way::Sink, Way::Balloon, Way::Pancake, Way::Shrink, Way::Rocket}; // einfache Zombies: immer wieder anders
    Way way = any[std::size_t(number) % any.size()];
    float rest = 1.5f + .22f * float(number % 4), seconds = 1.1f; // nicht alle im Takt
    if (&type == &runnerType || &type == &tubistType) way = Way::Rocket; // wer rennt, der fliegt
    else if (&type == &tankType || &type == &drummerType) way = Way::Balloon, seconds = 1.6f; // die Dicken blähen sich auf
    else if (&type == &knightType) way = Way::Pancake;                   // Blech wird platt
    else if (&type == &fiddlerType || &type == &maestroType) way = Way::Shrink, seconds = 1.4f; // eine letzte Pirouette
    else if (&type == &crawlerType || &type == &siegeType || &type == &ramType || &type == &houndType || &type == &diggerType || &type == &plagueType) way = Way::Sink;
    else if (&type == &kingType) way = Way::Balloon, rest = 2.6f, seconds = 2.8f;
    const char* end = way == Way::Rocket ? "sternchen" : way == Way::Sink ? "erdpuff" : "plopp";
    return {way, rest, seconds, end};
}

/// Kleine Wolke aus Sternzacken: Ersatz, wenn für Partikel kein Platz mehr ist.
inline std::vector<fuhgl::render::MeshData> puffModel(fuhgl::math::Vec3 colour, float size) {
    std::vector<fuhgl::render::MeshData> frames;
    for (int k = 0; k < 7; ++k) {
        const float t = float(k) / 6.f, r = size * (.35f + t), thick = .16f * size * (1.f - t) + .005f;
        fuhglgraphics::procedural::MeshBuilder b;
        for (int i = 0; i < 9; ++i) {
            const float a = .698f * float(i), up = .5f * std::sin(2.4f * float(i));
            const fuhgl::math::Vec3 way{std::cos(a), .55f + up, std::sin(a)};
            b.cylinder(way * (r * .6f), way * r, thick, .002f, 5, colour);
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

} // namespace towerdefense
