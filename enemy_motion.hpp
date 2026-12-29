#pragma once

// Eigene Bewegungsregie (S6.3) auf dem vorhandenen Zombie-Skelett.
// Alle Posen werden wie bisher beim Start zu Einzelbildern und Haltepunkten
// berechnet. Es wird weder das Skelett noch das Renderverfahren verändert.
#include "zombie.hpp"

#include <fuhgl/math/func.hpp>
#include <cmath>

namespace towerdefense::enemy_motion {
using namespace zombie;
using Pose = std::vector<sc::JointPose>;
using fuhgl::math::smoothstep;
using fuhgl::math::kPi;

inline fuhgl::math::Quat turn(float pitch, float yaw = 0.f, float roll = 0.f) {
    using fuhgl::math::fromAxisAngle;
    return fromAxisAngle(roll, {0, 0, 1}) * fromAxisAngle(yaw, {0, 1, 0}) * fromAxisAngle(pitch, {1, 0, 0});
}

// Zeitfenster des vorhandenen Nahkampfs. Der Host löst den Treffer bei
// 0,68/0,95 ≈ 72 % aus; keine zusätzlichen Treffer durch die Animation.
struct StrikePhase { float windup, contact; };
inline StrikePhase strikePhase(float phase, float ready = .50f) {
    return {smoothstep(0.f, ready, phase) * (1.f - smoothstep(ready, .72f, phase)),
            smoothstep(ready, .72f, phase) * (1.f - smoothstep(.72f, 1.f, phase))};
}
inline void bend(Pose& pose, Joint joint, float pitch, float yaw = 0.f, float roll = 0.f) {
    pose[joint].rotation = turn(pitch, yaw, roll) * pose[joint].rotation;
}

/// Speerwächter: kurze kontrollierte Schritte, Speer vor dem Körper.
inline Pose guardWalk(float phase) {
    auto pose = zombie::walk(phase);
    const float swing = std::sin(2.f * kPi * phase);
    pose[Spine].rotation = turn(.10f, -.07f * swing);
    pose[Head].rotation = turn(-.08f, .06f * swing);
    pose[ArmL].rotation = turn(-.38f + .18f * swing, 0, .13f);
    pose[ForeL].rotation = turn(-.60f);
    pose[ArmR].rotation = turn(-.65f + .07f * swing, -.06f, -.13f);
    pose[ForeR].rotation = turn(-.10f);
    return pose;
}
inline Pose guardStrike(float phase) {
    auto pose = guardWalk(0.f);
    const auto [windup, contact] = strikePhase(phase, .52f);
    bend(pose, Spine, -.14f * windup + .27f * contact, -.22f * windup + .12f * contact);
    bend(pose, ArmR, .45f * windup - .55f * contact, 0, -.10f * windup);
    bend(pose, ForeR, -.55f * windup + .18f * contact);
    bend(pose, ArmL, -.50f * contact);
    bend(pose, LegL, -.25f * contact);
    pose[Hips].offset += Vec3{0, -.025f * contact, .08f * contact};
    return pose;
}

/// Seuchenträger: der schwere Bauch schwankt mit jedem Schritt.
inline Pose plagueWalk(float phase) {
    auto pose = zombie::walk(phase);
    const float swing = std::sin(2.f * kPi * phase), lift = std::cos(2.f * kPi * phase);
    pose[Hips].offset = {.065f * swing, -.045f + .025f * std::abs(lift), 0};
    pose[Hips].rotation = turn(.10f, .06f * swing, .12f * swing);
    pose[Spine].rotation = turn(.27f, 0, -.12f * swing);
    pose[Head].rotation = turn(-.22f, 0, -.05f * swing);
    pose[ArmL].rotation = turn(-.52f + .12f * swing, 0, .38f);
    pose[ArmR].rotation = turn(-.52f - .12f * swing, 0, -.38f);
    pose[ForeL].rotation = pose[ForeR].rotation = turn(-.63f);
    bend(pose, LegL, .17f * swing);
    bend(pose, LegR, -.17f * swing);
    return pose;
}
inline Pose plagueStrike(float phase) {
    auto pose = plagueWalk(0.f);
    const auto [windup, contact] = strikePhase(phase);
    bend(pose, Spine, -.30f * windup + .58f * contact);
    bend(pose, Head, .12f * windup - .25f * contact);
    bend(pose, ArmL, .20f * windup - .82f * contact, 0, .28f * windup - .30f * contact);
    bend(pose, ArmR, .20f * windup - .82f * contact, 0, -.28f * windup + .30f * contact);
    bend(pose, ForeL, -.18f * windup + .35f * contact);
    bend(pose, ForeR, -.18f * windup + .35f * contact);
    pose[Hips].offset += Vec3{0, -.10f * contact, .08f * contact};
    return pose;
}

/// Ritter mit Schild links, Schwert rechts; der Schild bleibt auch beim Hieb oben.
inline Pose knightWalk(float phase) {
    auto pose = zombie::walk(phase);
    const float swing = std::sin(2.f * kPi * phase);
    pose[Spine].rotation = turn(.08f, -.12f * swing);
    pose[Head].rotation = turn(-.05f, .08f * swing);
    pose[ArmL].rotation = turn(-.83f + .08f * swing, -.10f, .24f);
    pose[ForeL].rotation = turn(-.72f);
    pose[ArmR].rotation = turn(-.32f - .16f * swing, .10f, -.18f);
    pose[ForeR].rotation = turn(-.65f);
    return pose;
}
inline Pose knightStrike(float phase) {
    auto pose = knightWalk(0.f);
    const auto [windup, contact] = strikePhase(phase, .55f);
    bend(pose, Spine, -.14f * windup + .27f * contact, -.46f * windup + .40f * contact);
    bend(pose, ArmR, -1.38f * windup - .64f * contact, .22f * windup - .25f * contact, -.19f * windup);
    bend(pose, ForeR, -.35f * windup + .52f * contact);
    bend(pose, ArmL, -.15f * contact, .12f * windup);
    bend(pose, LegL, -.26f * contact);
    bend(pose, ShinL, .22f * contact);
    pose[Hips].offset += Vec3{0, -.035f * contact, .045f * contact};
    return pose;
}

/// Totengräber: gebückter Gang mit tief getragener Schaufel und freier linker Hand.
inline Pose diggerWalk(float phase) {
    auto pose = zombie::walk(phase);
    const float swing = std::sin(2.f * kPi * phase);
    pose[Spine].rotation = turn(.39f, -.09f * swing);
    pose[Head].rotation = turn(-.32f, .12f * swing, .08f);
    pose[ArmL].rotation = turn(-.60f + .35f * swing, 0, .18f);
    pose[ForeL].rotation = turn(-.40f);
    pose[ArmR].rotation = turn(-.26f - .12f * swing, .09f, -.27f);
    pose[ForeR].rotation = turn(-.35f);
    return pose;
}
inline Pose diggerStrike(float phase) {
    auto pose = diggerWalk(0.f);
    const auto [windup, contact] = strikePhase(phase, .54f);
    bend(pose, Spine, -.45f * windup + .49f * contact, -.22f * windup + .20f * contact);
    bend(pose, ArmR, -1.92f * windup - .35f * contact, 0, -.30f * windup);
    bend(pose, ForeR, -.35f * windup + .24f * contact);
    bend(pose, ArmL, -.62f * windup - .18f * contact, .08f * contact);
    bend(pose, Head, .24f * windup - .20f * contact);
    bend(pose, LegL, -.34f * contact);
    bend(pose, ShinL, .28f * contact);
    pose[Hips].offset += Vec3{0, -.09f * contact, .05f * contact};
    return pose;
}

/// Fackelträger: die zwei Flammen bleiben beim Gehen oben und auseinander.
inline Pose torchWalk(float phase) {
    auto pose = zombie::walk(phase);
    const float swing = std::sin(2.f * kPi * phase);
    pose[ArmL].rotation = turn(-.85f + .09f * swing, 0, .32f);
    pose[ArmR].rotation = turn(-1.10f - .09f * swing, 0, -.32f);
    pose[ForeL].rotation = turn(-.55f);
    pose[ForeR].rotation = turn(-.48f);
    return pose;
}
inline Pose torchStrike(float phase) {
    auto pose = torchWalk(0.f);
    const auto [windup, contact] = strikePhase(phase, .51f);
    bend(pose, Spine, -.12f * windup + .26f * contact, -.32f * windup + .35f * contact);
    bend(pose, ArmR, -.85f * windup + .20f * contact, .20f * windup, -.26f * windup + .13f * contact);
    bend(pose, ForeR, -.20f * windup + .48f * contact);
    bend(pose, ArmL, .22f * windup - .68f * contact, 0, .16f * windup);
    bend(pose, ForeL, .30f * contact);
    return pose;
}

/// Werfer: schützt den Stein mit der rechten Hand; der eigentliche Wurf
/// bleibt in horde.hpp, weil dort auch das Modell ohne Stein gewählt wird.
inline Pose throwerWalk(float phase) {
    auto pose = zombie::walk(phase);
    const float swing = std::sin(2.f * kPi * phase);
    pose[Spine].rotation = turn(.24f, -.10f * swing);
    pose[ArmR].rotation = turn(-.63f - .12f * swing, .14f, -.13f);
    pose[ForeR].rotation = turn(-.90f);
    pose[ArmL].rotation = turn(-.42f + .38f * swing, 0, .15f);
    pose[ForeL].rotation = turn(-.35f);
    return pose;
}

/// König: aufrechte, schwere Haltung und ein breiter beidhändiger Angriff.
inline Pose kingWalk(float phase) {
    auto pose = zombie::walk(phase);
    const float swing = std::sin(2.f * kPi * phase);
    pose[Hips].rotation = turn(0, .10f * swing, .03f * swing);
    pose[Spine].rotation = turn(.03f, -.10f * swing);
    pose[Head].rotation = turn(-.04f, .05f * swing);
    pose[ArmL].rotation = turn(-.34f + .25f * swing, 0, .28f);
    pose[ArmR].rotation = turn(-.34f - .25f * swing, 0, -.28f);
    pose[ForeL].rotation = pose[ForeR].rotation = turn(-.42f);
    return pose;
}
inline Pose kingStrike(float phase) {
    auto pose = kingWalk(0.f);
    const auto [windup, contact] = strikePhase(phase, .56f);
    bend(pose, Spine, -.22f * windup + .46f * contact);
    bend(pose, Head, .10f * windup - .12f * contact);
    bend(pose, ArmL, -1.17f * windup - .83f * contact, -.35f * windup + .32f * contact, .70f * windup);
    bend(pose, ArmR, -1.17f * windup - .83f * contact, .35f * windup - .32f * contact, -.70f * windup);
    bend(pose, ForeL, -.25f * windup + .22f * contact);
    bend(pose, ForeR, -.25f * windup + .22f * contact);
    bend(pose, LegL, -.28f * contact);
    bend(pose, LegR, .18f * contact);
    pose[Hips].offset += Vec3{0, -.12f * contact, .08f * contact};
    return pose;
}

/// Eisfürst: steifer Gang, Schwert rechts; die freie Hand begleitet den Hieb.
inline Pose princeWalk(float phase) {
    auto pose = kingWalk(phase);
    const float swing = std::sin(2.f * kPi * phase);
    pose[ArmR].rotation = turn(-.25f - .13f * swing, .10f, -.23f);
    pose[ForeR].rotation = turn(-.54f);
    pose[ArmL].rotation = turn(-.55f + .14f * swing, 0, .18f);
    pose[ForeL].rotation = turn(-.68f);
    bend(pose, LegL, .15f * swing);
    bend(pose, LegR, -.15f * swing);
    return pose;
}
inline Pose princeStrike(float phase) {
    auto pose = princeWalk(0.f);
    const auto [windup, contact] = strikePhase(phase, .48f);
    bend(pose, Spine, -.12f * windup + .20f * contact, -.58f * windup + .54f * contact);
    bend(pose, ArmR, -.84f * windup - 1.05f * contact, .45f * windup - .38f * contact, -.60f * windup + .45f * contact);
    bend(pose, ForeR, -.45f * windup + .45f * contact);
    bend(pose, ArmL, -.30f * windup + .30f * contact, -.18f * contact, .45f * contact);
    bend(pose, Head, 0, .30f * windup - .23f * contact);
    pose[Hips].offset += Vec3{0, -.04f * contact, .05f * contact};
    return pose;
}
} // namespace towerdefense::enemy_motion
