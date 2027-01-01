// S6.1: Phasen, vorberechnete Figuren und Ausrüstungspositionen ohne GL-Kontext prüfen.
#include "../heromodel.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {
using towerdefense::held::MotionClip;
using towerdefense::zombie::sc::JointPose;
using fuhgl::math::dot;
using fuhgl::math::length;

// q und -q beschreiben dieselbe räumliche Drehung. Deshalb ist das Vorzeichen egal.
float poseDistance(const std::vector<JointPose>& before, const std::vector<JointPose>& after) {
    if (before.size() != after.size()) return 100.f;
    float largest = 0.f;
    for (std::size_t joint = 0; joint < before.size(); ++joint) {
        const float cosine = std::clamp(std::abs(dot(before[joint].rotation, after[joint].rotation)), 0.f, 1.f);
        largest = std::max(largest, 2.f * std::acos(cosine));
        largest = std::max(largest, length(before[joint].offset - after[joint].offset));
    }
    return largest;
}

float largestStep(const MotionClip& clip, int frames) {
    const float denominator = float(clip.looping ? frames : frames - 1);
    float largest = 0.f;
    for (int index = 0; index < frames - (clip.looping ? 0 : 1); ++index)
        largest = std::max(largest, poseDistance(clip.poseAt(float(index) / denominator),
                                                clip.poseAt(float(index + 1) / denominator)));
    return largest;
}
} // namespace

int main() {
    namespace held = towerdefense::held;
    namespace zombie = towerdefense::zombie;
    namespace worn = towerdefense::worn;
    using fuhgl::render::MeshData;
    bool ok = true;
    const auto check = [&](bool passed, const std::string& what) {
        if (!passed) { std::cerr << "FEHLER: " << what << '\n'; ok = false; }
    };
    constexpr float poseTolerance = .002f;
    const auto standing = held::stand(0.f);
    check(poseDistance(held::run(0.f), held::run(1.f)) < poseTolerance, "Wilmas Gang ist zyklisch");
    check(poseDistance(standing, held::stand(1.f)) < poseTolerance, "Wilmas Atem ist zyklisch");
    check(poseDistance(held::strike(0.f), held::strike(1.f)) < poseTolerance, "Schlag hat keinen Sprung an der Zyklusgrenze");
    check(poseDistance(standing, held::strike(.4f)) < poseTolerance, "Bereitschaftspose nach dem Schlag");
    check(poseDistance(held::strike(.82f), held::strike(0.f)) > .5f, "Ausholen und Durchschlag sind sichtbar verschieden");
    check(poseDistance(standing, held::fall(0.f)) < poseTolerance, "Sterben beginnt in Wilmas eigener Ruhepose");
    check(poseDistance(held::fall(0.f), held::fall(1.f)) > .8f, "Sturz endet in einer anderen Haltung");
    check(poseDistance(zombie::walk(0.f), zombie::attack(0.f)) < poseTolerance &&
          poseDistance(zombie::walk(0.f), zombie::attack(1.f)) < poseTolerance, "Standardangriff der Untoten beginnt und endet in der Ausgangshaltung");
    check(poseDistance(zombie::attack(.56f), zombie::attack(.72f)) > .8f, "Ausholen und Treffer der Untoten sind sichtbar verschieden");

    const int oldCounts[] = {16, 10, 12, 10};
    const auto figures = held::motionModels();
    check(figures.size() == held::motionClips.size(), "alle vier Bewegungen vorhanden");
    for (std::size_t i = 0; i < figures.size(); ++i) {
        const auto& model = figures[i];
        const auto& clip = held::motionClips[i];
        check(model.name == clip.name && model.stride == clip.stride && model.frames.size() == std::size_t(clip.frames), "Clip-Metadaten: " + model.name);
        const float coarse = largestStep(clip, oldCounts[i]), dense = largestStep(clip, clip.frames);
        check(dense < coarse, "dichtere Abtastung verringert den größten Gelenksprung: " + model.name);
        std::cout << model.name << ": " << oldCounts[i] << " -> " << clip.frames << " Bilder, größter Gelenksprung " << coarse << " -> " << dense << " rad bzw. m\n";
        if (model.frames.empty()) { check(false, "keine Netzbilder: " + model.name); continue; }
        const auto& first = model.frames.front();
        for (const auto& frame : model.frames) {
            check(!frame.vertices.empty() && frame.vertices.size() == first.vertices.size() && frame.indices == first.indices && frame.indices.size() / 3 <= 32000,
                  "identische Topologie und Dreiecksbudget: " + model.name);
            check(std::all_of(frame.vertices.begin(), frame.vertices.end(), [](float value) { return std::isfinite(value); }) &&
                  std::all_of(frame.indices.begin(), frame.indices.end(), [&](unsigned index) { return index < frame.vertexCount(); }), "gültiges Netz: " + model.name);
        }
        check(model.sockets.size() == 12, "alle elf Haltepunkte und die Klinge: " + model.name);
        for (const auto& socket : model.sockets) {
            check(socket.frames.size() == model.frames.size(), "ein Haltepunkt je Netzbild: " + model.name + "/" + socket.name);
            for (const auto& frame : socket.frames) {
                float squared = 0.f;
                for (float value : frame.turn) squared += value * value;
                check(std::abs(squared - 1.f) < .001f && std::all_of(std::begin(frame.at), std::end(frame.at), [](float value) { return std::isfinite(value); }),
                      "gültige Haltepunkttransformation: " + model.name + "/" + socket.name);
            }
        }
    }
    // S6.2: vorberechnete Brücken und Endpunkte müssen den normalen
    // Gangbildern entsprechen. Insbesondere darf die Ausrüstung nicht springen.
    const auto bridges = held::bridgeModels();
    check(bridges.size() == held::bridgeNames.size(), "alle Gangbrücken vorhanden");
    const auto corresponding = [](const MeshData& a, const MeshData& b) {
        return a.indices == b.indices && a.vertices.size() == b.vertices.size() &&
            std::equal(a.vertices.begin(), a.vertices.end(), b.vertices.begin(), [](float x, float y) {
                return std::abs(x - y) < .0001f;
            });
    };
    for (std::size_t anchor = 0; anchor < bridges.size(); ++anchor) {
        const auto& bridge = bridges[anchor];
        const std::size_t walkFrame = anchor * figures[0].frames.size() / bridges.size();
        check(bridge.name == held::bridgeNames[anchor] && bridge.frames.size() == held::bridgeFrames,
              "Brückenname und Bildzahl: " + bridge.name);
        check(corresponding(bridge.frames.front(), figures[1].frames.front()) &&
              corresponding(bridge.frames.back(), figures[0].frames[walkFrame]), "Netz-Endpunkte: " + bridge.name);
        check(bridge.sockets.size() == figures[0].sockets.size(), "Haltepunkte: " + bridge.name);
        for (std::size_t socket = 0; socket < bridge.sockets.size(); ++socket) {
            const auto& b = bridge.sockets[socket];
            const auto sameSocket = [](const auto& a, const auto& c) {
                return std::equal(std::begin(a.at), std::end(a.at), std::begin(c.at), [](float x, float y) { return std::abs(x-y) < .0001f; }) &&
                    std::abs(std::abs(a.turn[0]*c.turn[0] + a.turn[1]*c.turn[1] + a.turn[2]*c.turn[2] + a.turn[3]*c.turn[3]) - 1.f) < .0001f;
            };
            check(b.frames.size() == bridge.frames.size() &&
                  sameSocket(b.frames.front(), figures[1].sockets[socket].frames.front()) &&
                  sameSocket(b.frames.back(), figures[0].sockets[socket].frames[walkFrame]), "Haltepunkt-Endpunkte: " + bridge.name + "/" + b.name);
        }
        check(std::all_of(bridge.frames.begin(), bridge.frames.end(), [&](const MeshData& frame) {
            return frame.indices == bridge.frames.front().indices && frame.indices.size() / 3 <= 32000;
        }), "Brücken-Topologie und Dreiecksbudget: " + bridge.name);
    }
    // Horde: bestehende Bildzahl und Polygonbudget, keine neue Rendertechnik.
    const auto undead = zombie::attackFrames(12, zombie::voxel);
    check(undead.size() == 12 && std::all_of(undead.begin(), undead.end(), [&](const MeshData& frame) {
        return frame.indices == undead.front().indices && frame.indices.size() / 3 <= 4500;
    }), "Zombie-Angriff bleibt beim bisherigen Bild- und Dreiecksbudget");
    return ok ? 0 : 1;
}
