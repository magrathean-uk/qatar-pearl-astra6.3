#pragma once
// Lane taper (docs/LaneTaper.md): pure geometry for near-straight junction connectors that join lane ends with a
// lateral offset (a two-way way meeting a one-way at the same node). Diagnostic helpers for LaneTaperTest.cpp only: the
// engine has no lane taper. No world, no state.
#include <cmath>

namespace pearl::lanetaper {

constexpr float kPi = 3.14159265f;
constexpr float kWheelbase = 2.85f;      // Land Cruiser, as Motion's WB
constexpr float kReserveSteer = 0.425f;  // 0.85 x steerMax(0): the planner's steering reserve ceiling

// Curvature (1/m) a rigid chassis reaches at the reserve ceiling.
inline float reserveCurvature() { return std::tan(kReserveSteer) / kWheelbase; }

// Peak curvature of the gentlest smooth lateral shift (half-cosine: zero curvature at both ends, parallel tangents)
// moving step metres sideways over length metres along: pi^2 step / (2 length^2).
inline float cosineShiftCurvature(float step, float length) {
  return length > 1e-3f ? kPi * kPi * std::fabs(step) / (2 * length * length) : 1e9f;
}
// Shortest along-track length for that shift whose peak curvature stays at or under kMax.
inline float minShiftLength(float step, float kMax) {
  return kMax > 1e-6f ? kPi * std::sqrt(std::fabs(step) / (2 * kMax)) : 1e9f;
}
// Peak curvature of Motion's straight connector shape: a cubic Bezier between parallel lane ends a chord apart along
// track, step apart across, handles 0.4 of the chord length (makeConnector). Sampled densely, not at 13 points.
inline float bezierShiftCurvature(float step, float along) {
  float d = std::sqrt(along * along + step * step), k = std::fmax(0.3f, std::fmin(0.4f * d, 20.0f)), best = 0;
  // P0 (0,0), P1 (k,0), P2 (along-k, step), P3 (along, step)
  for (int i = 0; i <= 400; i++) {
    float t = i / 400.0f, u = 1 - t;
    float dx = 3 * u * u * k + 6 * u * t * (along - 2 * k) + 3 * t * t * k;
    float dy = 6 * u * t * step;
    float ddx = 6 * u * (along - 2 * k - k) + 6 * t * (k - (along - 2 * k));
    float ddy = 6 * u * step - 6 * t * step;
    float v = std::sqrt(dx * dx + dy * dy);
    if (v < 1e-6f) continue;
    best = std::fmax(best, std::fabs(dx * ddy - dy * ddx) / (v * v * v));
  }
  return best;
}
// Lateral room (m) a lane end has towards the step without leaving its own legal envelope, using fitLanes' bounds:
// the body stays on its own carriageway, and on a two-way way keeps 0.25 m out of the oncoming half.
// off: lane offset (+right of travel), half: carriageway half width, oneway, towardsLeft: direction of the step.
inline float legalRoom(float off, float half, bool oneway, bool towardsLeft, float hw = 0.99f) {
  float hi = std::fmax(half - hw - 0.1f, off), lo = oneway ? std::fmin(-hi, off) : std::fmin(hw + 0.25f, off);
  return towardsLeft ? off - lo : hi - off;
}

}  // namespace pearl::lanetaper
