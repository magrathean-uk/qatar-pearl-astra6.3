#pragma once
// Fork hold (docs/ForkHold.md). Pure spacing decision, no engine types, so the
// rule can be checked on its own. Motion's Impl gathers the facts in
// src/ForkHold.inl.
//
// easeBack withdraws a stopped queue together, judging every member's backed
// pose with a 0.3 m planning box, the members of the line included. The
// per-step reverse check in stepTraffic only keeps a 0.1 m box, so a
// withdrawal can legitimately end 0.1 to 0.3 m from the car queued behind.
// From then on the line can never move again: the two members shift by the
// same distance, their spacing stays under 0.3 m, and every withdrawal
// distance is refused at its first 0.25 m. Judge a member of the same line by
// its real spacing instead: no closer than now, and clear of the per-step box
// plus one step. Everything outside the line keeps the 0.3 m planning box.
#include <algorithm>

namespace pearl::forkhold {

constexpr float kPlanBox = 0.3f;         // m: easeBack's box around each backed body
constexpr float kStepBox = 0.1f;         // m: stepTraffic's per-step reverse box
constexpr float kStep = 1.0f / 120.0f;   // m: one 120 Hz reverse step at 1 m/s
constexpr float kDrift = 0.02f;          // m: spacing drift of two poses sampled along a polyline lane

// The planning box already decides a member standing at least kPlanBox away.
inline bool tight(float gapNow) { return gapNow < kPlanBox; }

// A tight member of the same withdrawal line: both back by the same distance,
// so the pair may go when their spacing stays as it is (up to the drift of
// sampling two poses along a polyline) and still clears the per-step box after
// the front car's step.
inline bool memberClear(float gapNow, float gapAfter) {
  return gapAfter >= kStepBox + kStep && gapAfter >= gapNow - kDrift;
}

}  // namespace pearl::forkhold
