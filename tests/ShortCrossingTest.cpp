// Short crossing release geometry (docs/ShortCrossing.md). Pure, no map.
#include "ShortCrossing.hpp"
#include <cmath>
#include <cstdio>
#include <vector>

using namespace pearl::shortcrossing;

static int failures = 0;
static void expect(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}
static Box box(float x, float z, float yawDeg, float hl, float hw) {
  const float y = yawDeg * 3.14159265f / 180.0f;
  return {x, z, std::sin(y), -std::cos(y), hl, hw};  // yaw 0 faces -z, positive to the right
}
// Straight sweep of the driver along its heading, 0.25 m apart.
static std::vector<Box> straight(Box b, float metres, float turnDegPerMetre = 0) {
  std::vector<Box> out;
  float yaw = std::atan2(b.fx, -b.fz) * 180.0f / 3.14159265f;
  for (float d = 0; d <= metres + 1e-4f; d += 0.25f) {
    out.push_back(box(b.x, b.z, yaw, b.hl, b.hw));
    b.x += b.fx * 0.25f; b.z += b.fz * 0.25f;
    yaw += turnDegPerMetre * 0.25f;
    const Box n = box(b.x, b.z, yaw, b.hl, b.hw);
    b.fx = n.fx; b.fz = n.fz;
  }
  return out;
}

int main() {
  // gap: axis aligned boxes one metre apart, and overlapping ones.
  expect(std::fabs(gap(box(0, 0, 0, 2, 1), box(3, 0, 0, 2, 1)) - 1.0f) < 1e-4f, "gap side by side");
  expect(gap(box(0, 0, 0, 2, 1), box(1, 0, 0, 2, 1)) < 0, "gap overlap");
  expect(std::fabs(gap(box(0, 0, 0, 2, 1), box(0, 5, 0, 2, 1)) - 1.0f) < 1e-4f, "gap nose to tail");

  // The recorded lock (key 6, seed 12345, 759 s): the Cruiser stands on its
  // southbound lane; the car stopped 1.8 m into its right turn with its tail
  // 0.225 m off the Cruiser's left flank.
  const Box cruiser = box(-2501.28f, 179.71f, -178.09f, 2.475f, 0.99f);
  const Box car = box(-2497.19f, 177.96f, 70.7f, 2.65f, 0.98f);
  const float now = gap(cruiser, car);
  std::printf("recorded separation %.3f m\n", now);
  expect(now > 0.2f && now < 0.25f, "recorded tail inside the 0.25 m bubble but apart");  // 0.225 m unrounded
  expect(crossing(cruiser, car), "recorded pair crosses");
  expect(tailBeside(cruiser, car), "recorded tail beside the flank");
  const auto ahead = straight(cruiser, 10);
  expect(departs(ahead.data(), ahead.size(), car), "straight on departs");
  // Measured predicted sweep drifts 0.06 degrees and closes by 1 mm.
  const auto drift = straight(cruiser, 10, 0.12f);
  expect(departs(drift.data(), drift.size(), car), "settling heading departs");
  // Drifting sideways into the tail by 2 cm per footprint: refused.
  std::vector<Box> crab = ahead;
  for (size_t i = 0; i < crab.size(); ++i) crab[i].x += 0.02f * float(i);
  expect(!departs(crab.data(), crab.size(), car), "drift towards the tail refused");
  // Reversing towards the tail: refused.
  Box back = cruiser; back.fx = -back.fx; back.fz = -back.fz;
  const auto rev = straight(back, 3);
  std::vector<Box> revSweep;
  for (const Box& b : rev) revSweep.push_back({b.x, b.z, cruiser.fx, cruiser.fz, b.hl, b.hw});
  expect(!departs(revSweep.data(), revSweep.size(), box(-2501.28f, 174.0f, -178.09f, 2.475f, 0.99f)), "approach from behind refused");

  // Separation floor: a tail already 0.15 m away is not released.
  const Box close = box(-2497.25f, 177.96f, 70.7f, 2.65f, 0.98f);
  const float closeGap = gap(cruiser, close);
  std::printf("near separation %.3f m\n", closeGap);
  expect(closeGap < 0.2f && closeGap > 0, "near tail is under the floor");
  expect(!departs(ahead.data(), ahead.size(), close), "under the floor refused");
  // Touching: refused.
  const Box touching = box(-2499.4f, 177.96f, 70.7f, 2.65f, 0.98f);
  expect(!departs(ahead.data(), ahead.size(), touching), "contact refused");

  // Pattern limits.
  expect(!crossing(cruiser, box(-2498.2f, 179.7f, 0.0f, 2.4f, 0.95f)), "opposing lane is not a crossing");
  expect(!crossing(cruiser, box(-2501.3f, 186.0f, -178.0f, 2.4f, 0.95f)), "follower is not a crossing");
  expect(!tailBeside(cruiser, box(-2497.19f, 177.96f, -109.3f, 2.65f, 0.98f)), "nose towards the flank refused");
  expect(!tailBeside(cruiser, box(-2501.3f, 186.5f, 90.0f, 2.4f, 0.95f)), "car across the lane ahead refused");
  expect(!tailBeside(cruiser, box(-2499.0f, 180.0f, 70.7f, 2.65f, 0.98f)), "car straddling the flank refused");
  // A car ahead and beside: the sweep would close on it.
  const Box aheadCar = box(-2497.4f, 184.5f, 70.7f, 2.65f, 0.98f);
  expect(tailBeside(cruiser, aheadCar) && !departs(ahead.data(), ahead.size(), aheadCar), "tail beside but ahead refused");

  if (failures) { std::printf("shortcrossing: %d failures\n", failures); return 1; }
  std::printf("shortcrossing: ok\n");
  return 0;
}
