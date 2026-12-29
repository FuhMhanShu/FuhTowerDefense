#pragma once

// S6.2: Die Namen und Laufparameter werden vom Spielerzustand und der
// Modellbibliothek gemeinsam verwendet. Das Spiel liefert nur fertige Clips.
#include <fuhgame/runtime/hero.hpp>

#include <array>

namespace towerdefense::held {
inline constexpr float walkStride = 2.6f;
inline constexpr float bridgeSeconds = .18f;
inline constexpr int bridgeFrames = 6;
inline constexpr std::array<const char*, 8> bridgeNames{{
    "hero-bridge-0", "hero-bridge-1", "hero-bridge-2", "hero-bridge-3",
    "hero-bridge-4", "hero-bridge-5", "hero-bridge-6", "hero-bridge-7"
}};

#if defined(FUHGAME_HERO_LOCOMOTION)
inline fuhgame::runtime::HeroLocomotion locomotion() {
    return {{bridgeNames.begin(), bridgeNames.end()}, walkStride, bridgeSeconds};
}
#endif
} // namespace towerdefense::held
