// CPU-Test für S6.3: Phasen und vorgefertigte Posen (ohne Grafik-Kontext).
#include "../horde.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>

namespace {
namespace motion = towerdefense::enemy_motion;
namespace zombie = towerdefense::zombie;
using motion::Pose;
using PoseFunction = Pose (*)(float);

// Vorzeichenunabhängiger Abstand: q und -q beschreiben dieselbe Drehung.
float distance(const Pose& a, const Pose& b) {
    if (a.size() != b.size()) return 100.f;
    float largest = 0.f;
    for (std::size_t joint = 0; joint < a.size(); ++joint) {
        const float cosine = std::clamp(std::abs(fuhgl::math::dot(a[joint].rotation, b[joint].rotation)), 0.f, 1.f);
        largest = std::max(largest, 2.f * std::acos(cosine));
        largest = std::max(largest, fuhgl::math::length(a[joint].offset - b[joint].offset));
    }
    return largest;
}

bool valid(const Pose& pose) {
    if (pose.size() != zombie::walk(0.f).size()) return false;
    for (const auto& joint : pose) {
        const auto& offset = joint.offset;
        const float lengthSquared = fuhgl::math::dot(joint.rotation, joint.rotation);
        if (!std::isfinite(offset.x) || !std::isfinite(offset.y) || !std::isfinite(offset.z) ||
            !std::isfinite(lengthSquared) || std::abs(lengthSquared - 1.f) > .001f) return false;
    }
    return true;
}
struct Profile { const char* name; PoseFunction walk, strike; float ready; };
constexpr std::array<Profile, 7> profiles{{
    {"Wächter", motion::guardWalk, motion::guardStrike, .52f},
    {"Seuchenträger", motion::plagueWalk, motion::plagueStrike, .50f},
    {"Ritter", motion::knightWalk, motion::knightStrike, .55f},
    {"Totengräber", motion::diggerWalk, motion::diggerStrike, .54f},
    {"Fackelträger", motion::torchWalk, motion::torchStrike, .51f},
    {"König", motion::kingWalk, motion::kingStrike, .56f},
    {"Fürst", motion::princeWalk, motion::princeStrike, .48f},
}};
}

int main() {
    bool passed = true;
    const auto check = [&](bool condition, const char* rule, const char* name) {
        if (!condition) { std::cerr << name << ": " << rule << '\n'; passed = false; }
    };
    constexpr float tolerance = .002f;
    for (const auto& profile : profiles) {
        check(distance(profile.walk(0.f), profile.walk(1.f)) < tolerance, "Gang schließt zyklisch", profile.name);
        for (const float endpoint : {0.f, 1.f})
            check(distance(profile.strike(endpoint), profile.walk(0.f)) < tolerance, "Schlag endet/beginnt im eigenen Gang", profile.name);
        check(distance(profile.strike(profile.ready), profile.strike(.72f)) > .45f, "Ausholen unterscheidet sich sichtbar vom Treffer", profile.name);
        check(distance(profile.walk(.25f), zombie::walk(.25f)) > .25f, "Eigene Ganghaltung", profile.name);
        check(distance(profile.strike(.72f), zombie::attack(.72f)) > .25f, "Eigene Trefferhaltung", profile.name);
        check(motion::strikePhase(.68f / .95f, profile.ready).contact > .98f, "Trefferpose passt zum Host-Zeitfenster", profile.name);
        for (int step = 0; step <= 100; ++step) {
            const float phase = float(step) / 100.f;
            check(valid(profile.walk(phase)) && valid(profile.strike(phase)), "Endliche, normierte Posen", profile.name);
        }
        // Unterscheidbarkeit auch zwischen den neuen Profilen sicherstellen.
        for (const auto& other : profiles)
            if (&profile != &other)
                check(distance(profile.strike(.72f), other.strike(.72f)) > .15f, "Individuelle Trefferpose", profile.name);
    }
    using towerdefense::horde_models::throwStone;
    check(distance(motion::throwerWalk(0.f), motion::throwerWalk(1.f)) < tolerance, "Gang schließt zyklisch", "Werfer");
    check(distance(throwStone(0.f), throwStone(1.f)) < tolerance, "Wurf schließt zyklisch", "Werfer");
    for (int step = 0; step <= 100; ++step) {
        const float phase = float(step) / 100.f;
        check(valid(motion::throwerWalk(phase)) && valid(throwStone(phase)), "Endliche, normierte Posen", "Werfer");
    }
    if (passed) std::cout << "Acht Gegnerprofile: Gang, Trefferphasen, Wurf und Zyklusgrenzen geprüft.\n";
    return passed ? 0 : 1;
}
