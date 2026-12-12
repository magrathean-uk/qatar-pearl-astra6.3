#pragma once
// Street 201 opening (key 1), east verge: the measured fan palm stems, sapling and lanterns (docs/VergeTrees.md,
// docs/VergeSurvey.md). Private to src/Landscape.cpp and tests/VergeTest.cpp. World metres, +x east, +z south.
#include "Pearl.hpp"
#include <cmath>
namespace pearl::verge {

// One surveyed stem. top: crown top above the foot (m); var: Landscape palm variant (2, 3: fan stock, 6: fan with a
// whitewashed foot); widen: horizontal crown scale relative to the height scale, so the trunks differ in slenderness.
struct Stem { float x, z, top, widen; int var; };
inline constexpr Stem kStems[4] = {
    {-372.98f, -785.25f, 8.85f, 1.05f, 2},   // nearest fan palm, 8.77..8.89 m in Q_0870..Q_0876, junction about 7.2 m
    {-369.51f, -798.03f, 7.95f, 1.204f, 3},   // fan palm behind the amber beacon (Q_0882), slender
    {-366.77f, -807.22f, 8.20f, 1.01f, 6},   // palm with the pale (whitewashed) base
    {-361.98f, -820.27f, 9.30f, 1.08f, 3},   // far trunk, mostly hidden behind the third
};
inline constexpr float kSapling[2] = {-375.11f, -776.63f};        // staked young tree
inline constexpr float kStreetLantern[2] = {-372.66f, -794.43f};  // single street lantern on the verge
inline constexpr float kPathLantern[2] = {-364.57f, -794.50f};    // park lantern beside walk 771916787
inline constexpr float kBeacon[2] = {-374.26f, -789.39f};         // crossing beacon post (StreetLife), kept clear
inline constexpr float kKerbTop = 0.12f;                          // Roads kKerbH: raised verge and pavement top
inline constexpr float kLanternStep = 18.f;                       // street lantern rhythm along the verge
inline constexpr float kWhitewashH = 1.45f;                       // template metres (about 1.0 m on the placed stem)

// Lime wash on the foot of a palm template: trunk (Bark) vertices below h turn chalk white with a ragged top edge.
inline void whitewashFoot(Mesh& m, float h) {
  for (Vertex& v : m.v) {
    if (v.mat != Bark || v.p.y > h + 0.12f) continue;
    float a = std::atan2(v.p.z, v.p.x), edge = h + 0.07f * std::sin(5.f * a) + 0.04f * std::sin(11.f * a + 1.3f);
    if (std::hypot(v.p.x, v.p.z) > 0.7f || v.p.y > edge) continue;
    float k = 0.96f - 0.05f * std::fabs(std::sin(7.f * a + 3.f * v.p.y));   // brush streaks
    v.c = Color{0.90f * k, 0.89f * k, 0.84f * k};
  }
}
}  // namespace pearl::verge
