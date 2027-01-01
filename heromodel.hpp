// Bewegungen der Heldin und ihre Fähigkeiten im Bild. Die Figur selbst steht in wilma.hpp, das Skelett ist das des Zombies (zombie.hpp).
#pragma once

#include "hero_motion.hpp"
#include "undead.hpp"
#include "wilma.hpp"
#include "worn.hpp"

#include <string_view>

namespace towerdefense::held {

using namespace undead;
using zombie::Hips, zombie::Spine, zombie::Head, zombie::ArmL, zombie::ForeL, zombie::ArmR, zombie::ForeR, zombie::LegL, zombie::ShinL, zombie::LegR,
    zombie::ShinR;
using fuhgl::math::fromAxisAngle;

inline fuhgl::math::Quat turn(float x, float y = 0.f, float z = 0.f) {
    return fromAxisAngle(z, {0, 0, 1}) * fromAxisAngle(y, {0, 1, 0}) * fromAxisAngle(x, {1, 0, 0});
}
/// Laufen, ph in 0..1: federnd, das Schwert gesenkt zur Seite.
inline std::vector<sc::JointPose> run(float ph) {
    const float w = 6.2831853f * ph, s = std::sin(w), c = std::cos(w);
    std::vector<sc::JointPose> p(11);
    p[Hips].rotation = turn(.05f, .10f * s);
    p[Hips].offset = {0, .035f * std::cos(2.f * w) - .05f, 0};
    p[Spine].rotation = turn(.14f, -.18f * s);
    p[Head].rotation = turn(-.12f, .06f * s);
    p[ArmL].rotation = turn(.65f * s, 0, .10f);
    p[ForeL].rotation = turn(-1.1f - .2f * s);
    p[ArmR].rotation = turn(-.35f * s + .1f, 0, -.18f);
    p[ForeR].rotation = turn(-.45f);
    p[LegL].rotation = turn(-.75f * s);
    p[LegR].rotation = turn(.75f * s);
    p[ShinL].rotation = turn(.25f + .95f * std::max(0.f, c));
    p[ShinR].rotation = turn(.25f + .95f * std::max(0.f, -c));
    return p;
}
/// Stehen: ruhiger Atem, breiter Stand.
inline std::vector<sc::JointPose> stand(float ph) {
    const float s = std::sin(6.2831853f * ph);
    std::vector<sc::JointPose> p(11);
    p[Spine].rotation = turn(.015f * s);
    p[Head].rotation = turn(-.015f * s, .10f * std::sin(6.2831853f * ph + 1.f));
    p[ArmL].rotation = turn(.05f, 0, .12f + .015f * s);
    p[ForeL].rotation = turn(-.25f);
    p[ArmR].rotation = turn(.05f, 0, -.16f - .015f * s);
    p[ForeR].rotation = turn(-.30f);
    p[LegL].rotation = turn(-.04f, 0, .07f);
    p[LegR].rotation = turn(.08f, 0, -.07f);
    p[ShinR].rotation = turn(.04f);
    return p;
}
/// Der Host trifft zu Beginn einer Schlagrunde (Phase 0). Die erste und letzte
/// Haltung sind deshalb dieselbe Durchschlagpose. Dazwischen erholt sich Wilma,
/// nimmt die Bereitschaftshaltung ein, holt aus und führt den nächsten Hieb.
inline std::vector<sc::JointPose> strike(float phase) {
    phase = std::clamp(phase, 0.f, 1.f);
    const float windUp = wilma::ease(.50f, .82f, phase) * (1.f - wilma::ease(.82f, 1.f, phase));
    const float followThrough = 1.f - wilma::ease(0.f, .26f, phase) + wilma::ease(.82f, 1.f, phase);
    const float active = windUp + followThrough;
    auto p = stand(0.f);
    // Relative Bewegungen zur Bereitschaftspose: in Ruhe kehren auch Hände und Füße dorthin zurück.
    p[Hips].rotation = turn(.05f * active, .25f * (followThrough - windUp)) * p[Hips].rotation;
    p[Hips].offset = {0, -.05f * active, 0};
    p[Spine].rotation = turn(.18f * followThrough - .10f * windUp, .35f * (followThrough - windUp)) * p[Spine].rotation;
    p[Head].rotation = turn(-.1f * active, -.30f * (followThrough - windUp)) * p[Head].rotation;
    p[ArmL].rotation = turn(-.45f * followThrough - .75f * windUp, 0, .20f * active) * p[ArmL].rotation;
    p[ForeL].rotation = turn(-.75f * active) * p[ForeL].rotation;
    p[ArmR].rotation = turn(-.95f * followThrough - 2.45f * windUp, 0, .35f * followThrough - .15f * windUp) * p[ArmR].rotation;
    p[ForeR].rotation = turn(.15f * followThrough - .75f * windUp) * p[ForeR].rotation;
    p[LegL].rotation = turn(-.40f * active) * p[LegL].rotation;
    p[ShinL].rotation = turn(.40f * active) * p[ShinL].rotation;
    p[LegR].rotation = turn(.32f * active) * p[LegR].rotation;
    p[ShinR].rotation = turn(.16f * active) * p[ShinR].rotation;
    return p;
}
/// Einmaliger Sturz aus Wilmas eigener Ruhepose, nicht aus der Zombie-Haltung.
inline std::vector<sc::JointPose> fall(float phase) {
    phase = std::clamp(phase, 0.f, 1.f);
    const float descent = phase * phase, knees = std::sin(wilma::pi * phase);
    auto p = stand(0.f);
    p[Hips].rotation = turn(-1.5707963f * descent);
    p[Hips].offset = {0, -.78f * descent - .10f * knees, -.55f * descent};
    p[Spine].rotation = turn(.15f * knees - .10f * descent) * p[Spine].rotation;
    p[Head].rotation = turn(-.25f * knees, 0, .30f * descent) * p[Head].rotation;
    p[ArmL].rotation = turn(-.80f * knees, 0, .80f * descent) * p[ArmL].rotation;
    p[ArmR].rotation = turn(-.80f * knees, 0, -.80f * descent) * p[ArmR].rotation;
    p[LegL].rotation = turn(-.5f * knees, 0, .12f * descent) * p[LegL].rotation;
    p[LegR].rotation = turn(-.3f * knees, 0, -.14f * descent) * p[LegR].rotation;
    p[ShinL].rotation = turn(.9f * knees) * p[ShinL].rotation;
    p[ShinR].rotation = turn(.7f * knees) * p[ShinR].rotation;
    return p;
}
inline Vec3 plain(const Vec3&, const Vec3& colour) { return colour; }

/// Rundumschlag: drei Klingenbögen wirbeln nach außen.
inline Frames whirl() {
    Frames frames;
    for (int k = 0; k < 9; ++k) {
        const float ph = (float(k) + .5f) / 9.f, r = 3.3f * std::sqrt(ph), thick = .34f * (1.f - ph) + .02f;
        fuhglgraphics::procedural::MeshBuilder b;
        for (int arc = 0; arc < 3; ++arc)
            for (int i = 0; i < 9; ++i) {
                const auto at = [&](int step, float out, float up) {
                    const float a = 2.0943951f * float(arc) + 7.f * ph + .16f * float(step);
                    return Vec3{(r + out) * std::cos(a), 1.f + up, (r + out) * std::sin(a)};
                };
                const float w0 = thick * std::sin(3.1415927f * float(i) / 9.f), w1 = thick * std::sin(3.1415927f * float(i + 1) / 9.f);
                const Vec3 glow{1.f, .62f, .08f};
                b.quadOut(at(i, -w0, 0), at(i + 1, -w1, 0), at(i + 1, w1, .12f), at(i, w0, .12f), glow, {0, -5.f, 0}); // von oben sichtbar
                b.quadOut(at(i, 0, -w0), at(i + 1, 0, -w1), at(i + 1, 0, w1), at(i, 0, w0), glow, {0, 1.f, 0});
            }
        frames.push_back(std::move(b.data));
    }
    return frames;
}
/// Kriegsruf: zwei Ringe laufen über den Boden.
inline Frames cry() {
    Frames frames;
    for (int k = 0; k < 12; ++k) {
        fuhglgraphics::procedural::MeshBuilder b;
        for (int wave = 0; wave < 2; ++wave) {
            const float ph = (float(k) + .5f) / 12.f * 1.35f - .35f * float(wave);
            if (ph <= 0.f || ph >= 1.f) continue;
            const float r = .6f + 4.2f * ph, w = .22f * (1.f - ph) + .02f;
            b.cylinder({0, .25f + .9f * ph, 0}, {0, .25f + .9f * ph + w, 0}, r + w, r, 56, {1.f, .62f, .08f}, false);
        }
        if (b.data.vertices.empty()) b.box({0, -3.f, 0}, {.01f, .01f, .01f}, {1.f, .62f, .08f});
        frames.push_back(std::move(b.data));
    }
    return frames;
}

/// Blitz vom Himmel: gezackter Strahl, der nach unten breiter leuchtet, und ein Ring am Boden. `tall` = 0: nur Funken.
inline Frames bolt(float tall) {
    Frames frames;
    for (int k = 0; k < 6; ++k) {
        const float ph = (float(k) + .5f) / 6.f, fade = 1.f - ph;
        fuhglgraphics::procedural::MeshBuilder b;
        const Vec3 glow{.35f, .95f, .85f}, core{.95f, .96f, .98f};
        const int parts = tall > 0.f ? 9 : 0;
        const auto at = [&](int i, int salt) {
            const float y = tall * float(i) / float(std::max(1, parts)), jag = i == 0 ? 0.f : .42f;
            return Vec3{jag * std::sin(7.3f * float(i) + 2.1f * float(k / 2) + float(salt)), y, jag * std::cos(5.1f * float(i) + 1.7f * float(k / 2) + float(salt))};
        };
        for (int i = 0; i < parts; ++i) {
            b.cylinder(at(i, 0), at(i + 1, 0), .13f * fade + .02f, .13f * fade + .02f, 5, glow, false);
            b.cylinder(at(i, 0), at(i + 1, 0), .06f * fade + .01f, .06f * fade + .01f, 4, core, false);
            if (i % 3 == 1) b.cylinder(at(i, 0), at(i, 0) + Vec3{.9f * std::sin(3.f * float(i)), -.7f, .9f * std::cos(3.f * float(i))}, .05f * fade + .01f, .01f, 4, glow, false);
        }
        for (int i = 0; i < 7; ++i) { // Funken springen vom Boden
            const float a = .8976f * float(i) + float(k), r = (.3f + 1.3f * ph) * (tall > 0.f ? 1.f : .7f), y = .25f + 1.5f * ph * (1.f - .6f * ph) + .5f * float(i % 2);
            b.box({r * std::cos(a), y, r * std::sin(a)}, {.05f, .11f * fade + .02f, .05f}, i % 2 ? core : glow);
        }
        if (tall > 0.f) b.cylinder({0, .12f, 0}, {0, .12f + .12f * fade, 0}, .4f + 1.8f * ph, .3f + 1.8f * ph, 24, glow, false);
        frames.push_back(std::move(b.data));
    }
    return frames;
}
/// Runenkreis: ein Ring aus Runen steigt auf und dreht sich.
inline Frames circle() {
    Frames frames;
    for (int k = 0; k < 18; ++k) {
        const float ph = (float(k) + .5f) / 18.f, open = std::min(1.f, ph * 4.f), fade = std::min(1.f, (1.f - ph) * 3.f), r = 3.4f * open, y = .15f + 1.1f * ph;
        fuhglgraphics::procedural::MeshBuilder b;
        const Vec3 rune{.35f, .95f, .85f}, warm{1.f, .62f, .08f};
        b.cylinder({0, .1f, 0}, {0, .1f + .08f * fade, 0}, r + .08f, r, 48, rune, false);
        b.cylinder({0, .1f, 0}, {0, .1f + .08f * fade, 0}, r * .62f + .06f, r * .62f, 40, warm, false);
        for (int i = 0; i < 10; ++i) { // jede Rune ein Stab mit zwei schrägen Zweigen
            const float a = .6283f * float(i) + 1.1f * ph, h = .55f * fade + .02f;
            const Vec3 foot{r * std::cos(a), y, r * std::sin(a)}, side{-std::sin(a), 0, std::cos(a)}, up{0, h, 0};
            b.cylinder(foot, foot + up * 1.6f, .045f, .045f, 4, rune, false);
            b.cylinder(foot + up * 1.5f, foot + up * (i % 2 ? .9f : 1.1f) + side * .32f, .04f, .04f, 4, rune, false);
            b.cylinder(foot + up * (i % 3 ? .9f : .5f), foot + up * (i % 3 ? .4f : 1.f) + side * (i % 2 ? .32f : -.32f), .04f, .04f, 4, rune, false);
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}
/// Wirbel aus Bändern (Windschritt) oder steigende Münzen (Goldrausch).
inline Frames rising(bool coins) {
    Frames frames;
    for (int k = 0; k < 14; ++k) {
        const float ph = (float(k) + .5f) / 14.f, fade = 1.f - ph;
        fuhglgraphics::procedural::MeshBuilder b;
        for (int i = 0; i < (coins ? 14 : 5); ++i) {
            const float a = (coins ? 2.4f : 1.2566f) * float(i) + (coins ? 1.f : 7.f) * ph;
            if (coins) {
                const float r = .6f + .12f * float(i), y = .2f + (2.4f + .1f * float(i % 5)) * ph;
                const Vec3 m{r * std::cos(a), y, r * std::sin(a)}, axis{std::cos(9.f * ph + float(i)), .2f, std::sin(9.f * ph + float(i))};
                b.cylinder(m, m + axis * .05f, .16f * fade + .02f, .16f * fade + .02f, 10, {1.f, .62f, .08f});
            } else
                for (int s = 0; s < 7; ++s) { // ein Band, das nach oben enger wird
                    const auto at = [&](int n, float more) { const float t = float(n) / 7.f, r = 1.5f - .7f * t; return Vec3{r * std::cos(a + 1.3f * t), .15f + 2.f * t * std::min(1.f, 2.f * ph) + more, r * std::sin(a + 1.3f * t)}; };
                    const float w = .16f * fade + .01f;
                    b.quadOut(at(s, -w), at(s + 1, -w), at(s + 1, w), at(s, w), {.95f, .96f, .98f}, {0, 1.f, 0});
                }
        }
        frames.push_back(std::move(b.data));
    }
    return frames;
}

/// Eine Quelle für Clip-Sampling von Netz und Haltepunkten. Schleifen enthalten
/// kein doppeltes Endbild, einmalige Bewegungen schließen die Endpose ein.
struct MotionClip {
    const char* name;
    std::vector<sc::JointPose> (*poseAt)(float);
    int frames;
    float stride;
    bool looping;
    constexpr float denominator() const { return float(looping ? frames : frames - 1); }
};
inline constexpr std::array<MotionClip, 4> motionClips{{
    {"hero", run, 32, walkStride, true},
    {"hero-idle", stand, 20, 0.f, true},
    {"hero-attack", strike, 24, 0.f, true},
    {"hero-death", fall, 20, 0.f, false}
}};

/// Fest ausgearbeitete Brücke von der Bereitschaft zu einer Ganghaltung.
/// Die acht Ganganker sind Teil dieses Modells; beim Spielen wird nur ein
/// bereits vorhandenes Mesh-Bild ausgewählt. Netz und Ausrüstung nutzen die
/// gleiche vorab berechnete Gelenkpose wie bei den gewöhnlichen Clips.
template<std::size_t anchor>
inline std::vector<sc::JointPose> bridge(float phase) {
    static_assert(anchor < bridgeNames.size());
    const auto idle = stand(0.f);
    const auto walking = run(float(anchor) / float(bridgeNames.size()));
    const float weight = wilma::ease(0.f, 1.f, phase);
    auto pose = idle;
    for (std::size_t joint = 0; joint < pose.size(); ++joint) {
        pose[joint].rotation = fuhgl::math::slerp(idle[joint].rotation, walking[joint].rotation, weight);
        pose[joint].offset = fuhgl::math::lerp(idle[joint].offset, walking[joint].offset, weight);
    }
    return pose;
}
inline constexpr std::array<decltype(MotionClip::poseAt), bridgeNames.size()> bridgePoses{{
    bridge<0>, bridge<1>, bridge<2>, bridge<3>, bridge<4>, bridge<5>, bridge<6>, bridge<7>
}};

inline fuhgame::runtime::Model motionModel(const sc::Model& body, const std::vector<worn::SocketPlace>& places, const MotionClip& clip) {
    fuhgame::runtime::Model model{clip.name, zombie::posed(body, clip.frames, clip.poseAt, clip.denominator()), clip.stride};
    auto held = places;
    held.push_back({"blade", ForeR, {worn::fistX, worn::fistY, .46f}, {.060f, .060f, .060f}}); // vorn an der Waffe: dort hängt der Schwung
    model.sockets = worn::sockets(held, clip.frames, clip.poseAt, clip.denominator());
    // Der Hieb schlägt am Ende der Runde durch (siehe strike).
    if (std::string_view(clip.name) == "hero-attack") model.marks = {{.80, "hero-blade", "", "blade", {{0.0, 0.0, 0.0}}, true}};
    return model;
}

/// Nur Wilmas Bewegungen dichter abtasten; die Horde behält ihre vorhandenen Frames.
inline std::vector<fuhgame::runtime::Model> motionModels(const sc::Model& body, const std::vector<worn::SocketPlace>& places) {
    std::vector<fuhgame::runtime::Model> all;
    for (const auto& clip : motionClips) all.push_back(motionModel(body, places, clip));
    return all;
}
inline std::vector<fuhgame::runtime::Model> motionModels() {
    return motionModels(wilma::model(), worn::reference());
}
inline std::vector<fuhgame::runtime::Model> bridgeModels(const sc::Model& body, const std::vector<worn::SocketPlace>& places) {
    std::vector<fuhgame::runtime::Model> all;
    for (std::size_t anchor = 0; anchor < bridgeNames.size(); ++anchor)
        all.push_back(motionModel(body, places, {bridgeNames[anchor], bridgePoses[anchor], bridgeFrames, 0.f, false}));
    return all;
}
inline std::vector<fuhgame::runtime::Model> bridgeModels() {
    return bridgeModels(wilma::model(), worn::reference());
}

inline std::vector<fuhgame::runtime::Model> models() {
    using fuhgame::runtime::Model;
    const auto shining = [](const char* name, Frames frames, Vec3 light) {
        Model model{name, std::move(frames), 0.f};
        model.shine[0] = light.x; model.shine[1] = light.y; model.shine[2] = light.z;
        model.besideEffect = true; // der Strahl, der Kreis: dazu kommen Partikel (effects/)
        return model;
    };
    const auto body = wilma::model();
    const auto places = worn::reference();
    auto all = motionModels(body, places);
#if defined(FUHGAME_HERO_LOCOMOTION)
    for (auto& clip : bridgeModels(body, places)) all.push_back(std::move(clip));
#endif
    all.push_back(shining("hero-whirl", whirl(), {.35f, .20f, .02f}));
    all.push_back(shining("hero-cry", cry(), {.35f, .20f, .02f}));
    all.push_back(shining("hero-bolt", bolt(9.f), {.35f, .75f, .85f}));
    all.push_back(shining("hero-spark", bolt(0.f), {.35f, .75f, .85f}));
    all.push_back(shining("hero-circle", circle(), {.15f, .55f, .45f}));
    all.push_back(shining("hero-wind", rising(false), {.35f, .45f, .50f}));
    all.push_back(shining("hero-gold", rising(true), {.55f, .35f, .04f}));
    // Ausrüstung: eigene Modelle, die jede Figur mit Haltepunkten tragen kann.
    std::vector<std::string> names{"circlet"};
    for (const auto& kind : gearKinds) names.push_back(kind.id);
    for (const auto& name : names)
        for (auto& part : worn::partsOf(name)) all.push_back(std::move(part));
    return all;
}

} // namespace towerdefense::held
