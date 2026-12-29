// Kleine Gesichtsdetails für Figuren und Tiere: vier Dreiecke je Auge statt Kugeln.
// Eigene Farben bleiben im Standardprofil sichtbar; im High-Profil sind sie glatt (materials.hpp).
#pragma once

#include <fuhglgraphics/procedural/mesh_builder.hpp>

namespace towerdefense::npcdetail {

using fuhgl::math::Vec3;
using fuhglgraphics::procedural::MeshBuilder;

inline const Vec3 pupil{.03f, .025f, .02f}, catchlight{.95f, .90f, .80f};

/// Ein flaches, mandelförmiges Auge mit Glanzpunkt auf der Oberfläche.
/// horizontal und vertical sind Halb-Achsen der Augenfläche (in Metern),
/// outward zeigt aus dem Kopf. Der Aufrufer setzt den Mittelpunkt relativ zur animierten Kopfpose.
inline void eye(MeshBuilder& mesh, const Vec3& center, const Vec3& horizontal, const Vec3& vertical,
                const Vec3& outward) {
    mesh.quadOut(center - horizontal, center + vertical, center + horizontal, center - vertical,
                 pupil, center - outward);
    // Ein kleiner versetzter Glanzpunkt, knapp vor der dunklen Fläche.
    const Vec3 glint = center + vertical * .25f - horizontal * .23f + outward * .001f;
    mesh.quadOut(glint - horizontal * .23f, glint + vertical * .29f, glint + horizontal * .23f,
                 glint - vertical * .29f, catchlight, center - outward);
}

} // namespace towerdefense::npcdetail
