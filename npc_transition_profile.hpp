#pragma once

// Die optionale Engine-Schnittstelle ist vom Modellbau getrennt, damit die
// Wellenlogik nicht zusätzlich die gesamte Geometrie einbinden muss.
#if __has_include(<fuhgame/runtime/npc_motion.hpp>)
#define TD_HAS_NPC_MOTION 1
#include <fuhgame/runtime/npc_motion.hpp>
#include <memory>

namespace towerdefense::npc_transitions {
using fuhgame::runtime::NpcMotionProfile;
constexpr int walkAnchors = 4, strikeAnchors = 3;
constexpr float stride = 1.1f, recoverySeconds = .2f;
/// Namen werden an einer Stelle erzeugt, damit Registrierung und Spawn
/// dieselben Varianten benutzen. Alle NPCs teilen die unveränderlichen Daten.
inline const std::shared_ptr<const NpcMotionProfile>& zombieProfile() {
    static const std::shared_ptr<const NpcMotionProfile> profile = [] {
        auto made = std::make_shared<NpcMotionProfile>();
        made->walkStride = stride;
        made->recoverySeconds = recoverySeconds;
        for (int i = 0; i < walkAnchors; ++i) {
            made->attacksFromWalk.push_back("zombie-transition-attack-" + std::to_string(i));
            made->deathsFromWalk.push_back("zombie-transition-death-walk-" + std::to_string(i));
        }
        for (int i = 0; i < strikeAnchors; ++i) {
            made->recoveryFromAttack.push_back("zombie-transition-recovery-" + std::to_string(i));
            made->deathsFromAttack.push_back("zombie-transition-death-attack-" + std::to_string(i));
        }
        return made;
    }();
    return profile;
}

} // namespace towerdefense::npc_transitions
#else
#define TD_HAS_NPC_MOTION 0
#endif
