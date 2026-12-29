// Reale vorgefertigte Netzbilder und Haltepunkte des Standardzombies.
#include "../npc_transitions.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

#if TD_HAS_NPC_MOTION
namespace {
using namespace towerdefense;
using npc_transitions::Pose;
float distance(const Pose& a, const Pose& b) {
    float maximum = 0.f;
    for (std::size_t joint = 0; joint < a.size(); ++joint) {
        const float cosine = std::clamp(std::abs(fuhgl::math::dot(a[joint].rotation, b[joint].rotation)), 0.f, 1.f);
        maximum = std::max(maximum, 2.f * std::acos(cosine));
        maximum = std::max(maximum, fuhgl::math::length(a[joint].offset - b[joint].offset));
    }
    return maximum;
}
}
#endif

int main() {
#if TD_HAS_NPC_MOTION
    using namespace towerdefense;
    using namespace npc_transitions;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "FAIL " << __LINE__ << ": " << #condition << '\n'; return 1; } } while (false)
    constexpr float tolerance = .002f;
    for (int i = 0; i < walkAnchors; ++i) {
        const auto anchor = float(i) / float(walkAnchors);
        CHECK(distance(attackFromWalk(anchor, 0), zombie::walk(anchor)) < tolerance);
        CHECK(distance(attackFromWalk(anchor, .68f / .95f), zombie::attack(.68f / .95f)) < tolerance);
        CHECK(distance(deathFrom(zombie::walk(anchor), 0), zombie::walk(anchor)) < tolerance);
        CHECK(distance(deathFrom(zombie::walk(anchor), 1), zombie::die(1)) < tolerance);
    }
    for (int i = 0; i < strikeAnchors; ++i) {
        const auto anchor = float(i) / float(strikeAnchors - 1);
        CHECK(distance(recoveryFromAttack(anchor, 0), zombie::attack(anchor)) < tolerance);
        CHECK(distance(recoveryFromAttack(anchor, 1), zombie::walk(0)) < tolerance);
        CHECK(distance(deathFrom(zombie::attack(anchor), 0), zombie::attack(anchor)) < tolerance);
        CHECK(distance(deathFrom(zombie::attack(anchor), 1), zombie::die(1)) < tolerance);
    }
    const auto clips = models();
    CHECK(clips.size() == 2 * (walkAnchors + strikeAnchors));
    const auto original = zombie::walkFrames(1, zombie::voxel).front();
    std::size_t totalFrames = 0;
    for (const auto& clip : clips) {
        CHECK(!clip.frames.empty() && clip.sockets.size() == 11);
        totalFrames += clip.frames.size();
        for (const auto& frame : clip.frames) {
            CHECK(frame.indices == original.indices && frame.vertices.size() == original.vertices.size());
            CHECK(std::all_of(frame.vertices.begin(), frame.vertices.end(), [](float v) { return std::isfinite(v); }));
        }
        for (const auto& socket : clip.sockets) CHECK(socket.frames.size() == clip.frames.size());
    }
    CHECK(totalFrames == 136);
    std::cout << clips.size() << " Uebergangsclips, " << totalFrames << " Netzbilder, "
              << original.indices.size() / 3 << " Dreiecke pro Bild und 11 Haltepunkte: OK\n";
#else
    std::cout << "Alter Engine-Pin: Uebergaenge nicht aktiviert.\n";
#endif
    return 0;
}
