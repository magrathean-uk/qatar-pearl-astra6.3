// Shoulder lock reverse step decision (docs/ShoulderLock.md). Portable, no map.
#include "ShoulderLock.hpp"
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace {
using namespace pearl::shoulderlock;
int failures = 0;
void expect(bool ok, const std::string& what) {
  if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
constexpr float kDeg = 3.14159265358979323846f / 180.0f;
// Engine convention: yaw 0 faces -z, positive to the right; +x east, +z south.
Box box(float x, float z, float yawDeg, float hl, float hw) {
  const float y = yawDeg * kDeg;
  return {x, z, std::sin(y), -std::cos(y), std::cos(y), std::sin(y), hl, hw};
}
// The witnessed lock (Linux, key 5, seed 3201, density 1, 1491.5 s): the
// Cruiser stands on lane 661 at 1838.47,1227.94 facing 111.5 degrees; car 1939
// stands 0.87 m into tight connector 6977 at 1840.070,1225.374 facing -94.1
// degrees, alongside and facing the other way. Its planned 0.25 m withdrawal
// starts with a 0.0083 m step to 1840.078,1225.373 at the same heading.
const Box kPilot = box(1838.47f, 1227.94f, 111.5f, 2.475f, 0.99f);
const Box kCar = box(1840.070f, 1225.374f, -94.1f, 2.47f, 0.99f);
const Box kBack = box(1840.078f, 1225.373f, -94.1f, 2.47f, 0.99f);
Facts lock() {
  Facts f;
  f.sweep = true; f.speed = 0.0f; f.waitsOnCar = true;
  f.onConn = true; f.waitsOnCruiser = true; f.alongside = true; f.otherInBox = false;
  f.gapNow = gap(kCar, kPilot);
  f.gapAfter = gap(kBack, kPilot);
  return f;
}
}  // namespace

int main() {
  // Geometry of the witnessed stop: apart, but inside the step's 0.1 m box.
  const float now = gap(kCar, kPilot), after = gap(kBack, kPilot);
  const Box inflated = box(1840.078f, 1225.373f, -94.1f, 2.57f, 1.09f);
  expect(now > 0.0f && now < 0.1f, "bodies stand apart, closer than the 0.1 m reverse box");
  expect(gap(inflated, kPilot) < 0.0f, "the reverse step's 0.1 m box meets the Cruiser");
  expect(after > now, "the reverse step opens the gap");
  expect(gap(box(1840.062f, 1225.375f, -94.1f, 2.47f, 0.99f), kPilot) < now, "a forward step would close it");
  // gap() is symmetric and exact for aligned boxes.
  expect(std::fabs(gap(kCar, kPilot) - gap(kPilot, kCar)) < 1e-5f, "gap is symmetric");
  expect(std::fabs(gap(box(0, 0, 0, 2, 1), box(3, 0, 0, 2, 1)) - 1.0f) < 1e-5f, "side by side 1 m apart");
  expect(std::fabs(gap(box(0, 0, 0, 2, 1), box(0, -5, 0, 2, 1)) - 1.0f) < 1e-5f, "nose to tail 1 m apart");
  expect(gap(box(0, 0, 0, 2, 1), box(1.5f, 0, 90, 2, 1)) < 0.0f, "crossing boxes overlap");

  expect(step(lock()), "witnessed reverse step is let through");

  // Each condition is necessary on its own.
  const std::vector<std::pair<const char*, std::function<void(Facts&)>>> breaks = {
      {"manual driving (no sweep)", [](Facts& f) { f.sweep = false; }},
      {"Cruiser rolling", [](Facts& f) { f.speed = 0.05f; }},
      {"Cruiser waits on another", [](Facts& f) { f.waitsOnCar = false; }},
      {"car on a lane", [](Facts& f) { f.onConn = false; }},
      {"car waits on another", [](Facts& f) { f.waitsOnCruiser = false; }},
      {"Cruiser not alongside", [](Facts& f) { f.alongside = false; }},
      {"another car in the box", [](Facts& f) { f.otherInBox = true; }},
      {"step closes the gap", [](Facts& f) { f.gapAfter = f.gapNow - 0.001f; }},
      {"bodies touch after the step", [](Facts& f) { f.gapNow = -0.01f; f.gapAfter = 0.0f; }},
  };
  for (const auto& [name, change] : breaks) {
    Facts f = lock();
    change(f);
    expect(!step(f), std::string("no step when ") + name);
  }
  Facts same = lock();
  same.gapAfter = same.gapNow - 0.5f * kNoise;
  expect(step(same), "float noise on an unchanged gap is tolerated");
  Facts cheap = lock();
  cheap.alongside = false; cheap.otherInBox = true;
  expect(candidate(cheap), "the cheap facts gate before geometry");

  if (failures) return 1;
  std::printf("shoulderlock: ok\n");
  return 0;
}
