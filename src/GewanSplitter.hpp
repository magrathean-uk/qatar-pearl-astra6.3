#pragma once
// Video 03. Station zero runs across the two measured guardrail ends.
// Positive station is towards the deck, positive offset towards the water.
#include "Pearl.hpp"
#include <algorithm>

namespace pearl::splitter {
inline constexpr Vec3 blue{-1995.72f,0,-269.75f}, speed{-1993.09f,0,-260.98f};
inline constexpr Vec3 land{-1979.85f,0,-265.07f}, sea{-1982.08f,0,-256.82f};
inline constexpr Vec3 junction{-2038.92f,0,-287.77f};
inline const Vec3 origin = (land+sea)*.5f, normal = unit(sea-land), tangent{normal.z,0,-normal.x};
inline float station(Vec3 p) { return dot(p-origin,tangent); }
inline Vec3 at(float s, float offset) { return origin+tangent*s+normal*offset; }
// The broad rounded end carries the post. The straight taper begins 0.74 m
// beyond it. Keep the measured points, including their non-zero lateral offset.
inline constexpr float taper = 15.8f, cap = -17.30f, half = 2.65f;
inline constexpr float railS = 64.34f;  // arc length to the rail section on 1034237764
inline constexpr float railY = .93f, railGrade = .058f;
inline float smooth(float t) {
  t = std::clamp(t,0.f,1.f);
  return t*t*(3-2*t);
}
// Landward edge of the branch asphalt, valid from the nose to station zero.
inline float innerOffset(float s) {
  return -half - 1.20f*std::clamp(-s/taper,0.f,1.f) - .34f*smooth((cap+.75f-s)/.75f);
}
// Keep one 3.30 m travel lane. The hard shoulders and walk return to the
// existing bridge section before the abutment. Wall axes include half the coping.
inline float shoulder(float x) { return 1.f - smooth((x+1964.f)/60.f); }
inline float wall(float x) { return 4.45f + (.5f*length(sea-land)-4.45f)*shoulder(x); }
inline float walk(float x) { return wall(x) - .16f - .24f - (1.65f+shoulder(x)); }
} // namespace pearl::splitter
