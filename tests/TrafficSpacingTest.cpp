// Real starts and an unmodified fleet. Track by ID because cars can move
// between slots when a different car leaves the neighbourhood.
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

namespace {
using namespace pearl;
constexpr int hz = 120;
// Least distance of each drive. Without it a car that keeps moving but gets nowhere passes. Set below the measured
// distance, with room for the small differences between compilers.
constexpr float minKey2 = 1500, minKey4 = 2500, minKey3 = 4000;  // metres in 165, 510 and 580 s

// A slow corner touch can be below the impact counter's threshold.
// Compare the public body rectangles independently on all four axes.
float clearance(const Pose& a, const TrafficCar& b) {
  Vec3 f = forward(a.yaw), r = right(a.yaw);
  Vec3 g = forward(b.pose.yaw), s = right(b.pose.yaw);
  CarDims size = carDims(b.style);
  float gap = -100;
  for (Vec3 axis : {f, r, g, s}) {
    float player = 2.475f * std::abs(dot(f, axis)) + 0.99f * std::abs(dot(r, axis));
    float other = 0.5f * (size.length * std::abs(dot(g, axis)) + size.width * std::abs(dot(s, axis)));
    gap = std::max(gap, std::abs(dot(b.pose.p - a.p, axis)) - player - other);
  }
  return gap;
}

bool drive(Motion& m, int key, int seconds, float metres) {
  std::ifstream starts("assets/spawns.txt");
  Vec3 start;
  float yaw = 0;
  int row = 0;
  for (std::string line; std::getline(starts, line);)
    if ((std::istringstream(line) >> start.x >> start.z >> yaw) && ++row == key) break;
  if (row != key) return false;
  m.reset(start, yaw * (std::numbers::pi_v<float> / 180));

  struct Sample { Pose pose; int born = -1; };
  std::vector<Sample> last;
  int moving = 0, stopped = 0, longest = 0, arrivals = 0;
  float maxStep = 0, peak = 0, gap = 100;
  unsigned peakId = 0;
  int peakTick = 0, peakAge = 0;
  for (int tick = 0; tick <= seconds * hz; ++tick) {
    if (tick) {
      m.step(1.f / hz, m.autopilot());
      stopped = std::abs(m.player().speed) < 0.3f ? stopped + 1 : 0;
      longest = std::max(longest, stopped);
    }
    Pose player = m.player();
    for (const auto& car : m.traffic()) {
      Vec3 delta = car.pose.p - player.p;
      if (std::abs(delta.y) <= 1.3f && dot(delta, delta) <= 12 * 12)
        gap = std::min(gap, clearance(player, car));
      if (car.id >= last.size()) last.resize(car.id + 1);
      Sample& old = last[car.id];
      if (old.born < 0) {
        old.born = tick;
        if (tick) ++arrivals;
      } else {
        maxStep = std::max(maxStep, length(car.pose.p - old.pose.p));
        float decel = hz * (old.pose.speed - car.pose.speed);
        if (decel > peak) {
          peak = decel;
          peakId = car.id;
          peakTick = tick;
          peakAge = tick - old.born;
        }
      }
      old.pose = car.pose;
      if (tick && car.pose.speed > 0.3f) ++moving;
    }
  }
  float mean = float(moving) / (seconds * hz);
  const auto& t = m.telemetry();
  std::printf("Key %d %d s, %.1f m, %d arrivals, %.1f moving, %.3f m step, "
              "peak %.2f m/s² car %u at %.3f s age %.3f s, gap %.4f m, stop %.2f s, hits %d\n",
              key, seconds, t.odometer, arrivals, mean, maxStep, peak, peakId,
              float(peakTick) / hz, float(peakAge) / hz, gap, float(longest) / hz, t.hits);
  if (t.odometer < metres) std::printf("FAIL: key %d covered %.1f m, needs %.0f m\n", key, t.odometer, metres);
  return t.odometer >= metres && arrivals > 0 && mean >= 20 && maxStep < 0.3f && peak < 9.6f &&
         gap >= 0.01f && gap < 12 && !t.hits && longest <= 30 * hz;
}
} // namespace

int main() {
  pearl::Motion m;
  m.init(pearl::loadMap("assets/pearl.map"));
  // A fast arrival on the second approach to a shared exit ran out of
  // braking distance at 158.94 s. A stationary passer blocked its own
  // three-car queue on the service bend from 419 s, stopping us at 451 s.
  bool merge = drive(m, 2, 165, minKey2);
  bool queue = drive(m, 4, 510, minKey4);
  // At 571 s an opposing car's rear corner swung out while braking
  // into a tight turn selected on a link shorter than its own body.
  bool corner = drive(m, 3, 580, minKey3);
  return merge && queue && corner ? 0 : 1;
}
