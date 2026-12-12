// Short approaches to the six turns seen on the hands-free endurance drives.
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

namespace {
using namespace pearl;
struct Gate { float x, z, yaw; };
struct Approach {
  const char* name;
  Gate start;
  int seconds;
  std::vector<Gate> gates;
};

bool run(Motion& m, const Approach& test, int density) {
  constexpr float deg = std::numbers::pi_v<float> / 180;
  m.setTrafficDensity(float(density));
  auto start = m.spawnNear({test.start.x, 0, test.start.z}, test.start.yaw * deg);
  m.reset(start.p, start.yaw);
  size_t next = 0, peakCars = 0;
  bool onRoad = true;
  int outside = 0;
  for (int i = 0; i < test.seconds * 120 && next < test.gates.size(); ++i) {
    m.step(1.f / 120, m.autopilot());
    Pose p = m.player();
    peakCars = std::max(peakCars, m.traffic().size());
    const bool wasOnRoad = onRoad;
    onRoad = m.onRoad(p.p);
    if (!onRoad) {
      ++outside;
      if (wasOnRoad) std::printf("%s density %d left the road at %.2f %.2f, yaw %.1f\n",
                                 test.name, density, p.p.x, p.p.z, p.yaw / deg);
    }
    // Each apex must be followed by its own exit, in order and driving the right way.
    const auto& g = test.gates[next];
    if (std::hypot(p.p.x - g.x, p.p.z - g.z) < 1.5f &&
        dot(forward(p.yaw), forward(g.yaw * deg)) > 0.9f) ++next;
  }
  std::printf("%s density %d gates %zu/%zu, %.1f m, %d off-road ticks, %d hits, peak %zu cars\n",
              test.name, density, next, test.gates.size(), m.telemetry().odometer, outside,
              m.telemetry().hits, peakCars);
  return !outside && !m.telemetry().hits && next == test.gates.size() && (peakCars > 0) == (density > 0);
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  const Approach cases[] = {
    {"Abraj west", {-1557, -282, -170}, 25, {{-1563.61f, -251.1f, -144.32f}, {-1576, -250, -80}}},
    {"Abraj east", {-1590, -250, 100}, 30, {{-1550.09f, -291.32f, 35.66f}, {-1537, -292, 99}}},
    {"Gewan", {-2503, 227, 178}, 115, {{-2046.54f, 425.81f, 115.2f}, {-2043, 433, 170},
                                       {-2022.82f, 442.89f, 112.49f}, {-2014, 459, 94}}},
    {"Medina north", {-45, 335, -81}, 25, {{-71.97f, 327.39f, -39.14f}, {-70, 315, 25}}},
    {"Medina south", {32, 177, 100}, 25, {{84.2f, 187.52f, 127.41f}, {85, 200, 180}}},
  };
  bool ok = true;
  for (int density : {0, 1}) for (const auto& c : cases) ok &= run(m, c, density);
  return ok ? 0 : 1;
}
