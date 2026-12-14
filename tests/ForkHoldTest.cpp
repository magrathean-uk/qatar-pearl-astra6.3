// Fork hold line withdrawal spacing rule (docs/ForkHold.md). Portable, no map.
#include "ForkHold.hpp"
#include "ShoulderLock.hpp"
#include <cmath>
#include <cstdio>
#include <string>

namespace {
using namespace pearl;
int failures = 0;
void expect(bool ok, const std::string& what) {
  if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
constexpr float kDeg = 3.14159265358979323846f / 180.0f;
// Engine convention: yaw 0 faces -z, positive to the right; +x east, +z south.
shoulderlock::Box box(float x, float z, float yawDeg, float hl, float hw) {
  const float y = yawDeg * kDeg;
  return {x, z, std::sin(y), -std::cos(y), std::cos(y), std::sin(y), hl, hw};
}
// Backing along the car's own heading (a straight lane): the centre moves
// against the forward axis.
shoulderlock::Box back(shoulderlock::Box b, float x) {
  b.cx -= b.fx * x;
  b.cz -= b.fz * x;
  return b;
}
}  // namespace

int main() {
  using namespace forkhold;
  // The witnessed queue (Linux, key 4, seed 2026, density 1, 560 s): car 681
  // stands on lane 1341 at 1217.17,463.98 facing -99.7 degrees after its
  // short withdrawal from the fork throat; car 699 stands behind it at
  // 1222.11,463.14 with the same heading. Both stood still from 537 s on.
  const shoulderlock::Box head = box(1217.17f, 463.98f, -99.7f, 2.45f, 0.93f);
  const shoulderlock::Box follower = box(1222.11f, 463.14f, -99.7f, 2.40f, 0.93f);
  const float now = shoulderlock::gap(head, follower);
  expect(now > 0.15f && now < 0.17f, "witnessed spacing is 0.16 m (got " + std::to_string(now) + ")");
  expect(tight(now), "the witnessed pair is inside the 0.3 m planning box");
  // The planning box refuses this pair at every distance: both back the same way.
  for (float x : {0.25f, 0.5f, 1.0f, 2.5f, 3.5f, 6.0f}) {
    const float after = shoulderlock::gap(back(head, x), back(follower, x));
    expect(after < kPlanBox, "the 0.3 m box refuses the co-moving pair at " + std::to_string(x));
    expect(memberClear(now, after), "spacing rule lets the co-moving pair go at " + std::to_string(x));
  }

  // Negative controls.
  // A member at or beyond the planning box is left to the planning box.
  expect(!tight(kPlanBox) && !tight(0.5f), "a member 0.3 m or more away keeps the planning box");
  // The follower closer than the per-step box plus one step: refused even unchanged.
  expect(!memberClear(0.10f, 0.10f), "spacing under the per-step box is refused");
  expect(!memberClear(kStepBox + kStep - 1e-3f, kStepBox + kStep - 1e-3f), "spacing a hair under box plus step is refused");
  expect(memberClear(kStepBox + kStep, kStepBox + kStep), "spacing exactly box plus step goes");
  // Spacing that shrinks by more than the polyline drift is refused.
  expect(!memberClear(0.20f, 0.20f - kDrift - 1e-3f), "a shrinking spacing is refused");
  expect(memberClear(0.20f, 0.20f - kDrift + 1e-4f), "sampling drift within 2 cm goes");
  // A member that would back into the car ahead (the line does not move rigidly).
  {
    const float after = shoulderlock::gap(back(head, 0.5f), follower);  // follower left standing
    expect(!memberClear(now, after), "a member that does not move with the line is refused");
  }
  // Overlap is never accepted.
  expect(!memberClear(0.16f, -0.01f), "overlap is refused");

  if (failures) { std::printf("forkhold: %d failures\n", failures); return 1; }
  std::printf("forkhold: spacing rule and witnessed queue ok (spacing %.3f m)\n", now);
  return 0;
}
