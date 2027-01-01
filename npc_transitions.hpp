#pragma once

// S6.4: vorgefertigte Übergangsclips aus den bestehenden Gelenkposen.
// Der alte Engine-Pin erhält weiterhin exakt die ursprünglichen Modelle.
#include "npc_transition_profile.hpp"
#if TD_HAS_NPC_MOTION

#include "worn.hpp"
#include <fuhgame/runtime/npc_motion.hpp>
#include <fuhgame/runtime/spawn.hpp>
#include <fuhgl/math/func.hpp>
#include <fuhgl/math/quat.hpp>

namespace towerdefense::npc_transitions {
using Pose = std::vector<zombie::sc::JointPose>;
constexpr float entryEnd = .3f, deathEntryEnd = .35f;

/// Dieselben vorberechneten Quaternionen wie bei den übrigen Gelenkposen:
/// zu Beginn die Quellpose, zum Ende des Zeitfensters die normale Zielpose.
/// Keine Interpolation an laufenden NPCs oder an deren Meshes.
inline Pose blend(const Pose& source, Pose target, float weight) {
    for (std::size_t joint = 0; joint < target.size(); ++joint) {
        target[joint].rotation = fuhgl::math::slerp(source[joint].rotation, target[joint].rotation, weight);
        target[joint].offset = source[joint].offset * (1.f - weight) + target[joint].offset * weight;
    }
    return target;
}
inline Pose attackFromWalk(float sourcePhase, float phase) {
    return blend(zombie::walk(sourcePhase), zombie::attack(phase), fuhgl::math::smoothstep(0.f, entryEnd, phase));
}
inline Pose recoveryFromAttack(float sourcePhase, float phase) {
    return blend(zombie::attack(sourcePhase), zombie::walk(0.f), fuhgl::math::smoothstep(0.f, 1.f, phase));
}
inline Pose deathFrom(const Pose& source, float phase) {
    return blend(source, zombie::die(phase), fuhgl::math::smoothstep(0.f, deathEntryEnd, phase));
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::runtime::Model;
    const auto& profile = *zombieProfile();
    // Gleicher Körper, gleiche Auflösung und Haltepunkte wie die Basismodelle.
    const auto body = zombie::body(), farBody = zombie::body(true);
    const auto places = worn::measured(zombie::sculpt().build(.03f, zombie::paint));
    const auto skeleton = zombie::bones();
    std::vector<Model> variants;
    const auto add = [&](const std::string& name, int count, const auto& poseAt) {
        std::vector<Pose> poses;
        std::vector<fuhgl::render::MeshData> frames, distant;
        for (int frame = 0; frame < count; ++frame) {
            poses.push_back(poseAt(float(frame) / float(count - 1)));
            for (const bool far : {false, true}) {
                auto mesh = zombie::sc::pose(far ? farBody : body, skeleton, poses.back());
                // Wie zombie::posed: Blickrichtung der Engine ist -Z.
                for (std::size_t vertex = 0; vertex < mesh.vertexCount(); ++vertex) {
                    float* values = &mesh.vertices[vertex * fuhgl::render::MeshData::kFloatsPerVertex];
                    values[0] = -values[0]; values[2] = -values[2];
                    values[3] = -values[3]; values[5] = -values[5];
                }
                (far ? distant : frames).push_back(std::move(mesh));
            }
        }
        variants.push_back(Model{name, std::move(frames), 0.f});
        variants.back().distant = std::move(distant);
        variants.back().sockets = fuhgame::project::modelSockets(places, skeleton, poses);
    };

    for (int i = 0; i < walkAnchors; ++i) {
        const float anchor = float(i) / float(walkAnchors);
        add(profile.attacksFromWalk[i], 12, [&](float phase) { return attackFromWalk(anchor, phase); });
        add(profile.deathsFromWalk[i], 10, [&](float phase) { return deathFrom(zombie::walk(anchor), phase); });
    }
    for (int i = 0; i < strikeAnchors; ++i) {
        const float anchor = float(i) / float(strikeAnchors - 1);
        add(profile.recoveryFromAttack[i], 6, [&](float phase) { return recoveryFromAttack(anchor, phase); });
        add(profile.deathsFromAttack[i], 10, [&](float phase) { return deathFrom(zombie::attack(anchor), phase); });
    }
    return variants;
}
} // namespace towerdefense::npc_transitions
#endif
