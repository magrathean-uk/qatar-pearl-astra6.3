#include "CaptureOptions.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
int main() {
  using namespace pearl;
  MapData map = loadMap("assets/pearl.map");
  if (map.ways.empty())
    return 2;
  Motion m;
  m.init(map);
  constexpr float dt = 1.f / 120.f;
  Pose first{};
  float angle = 0, bridge = 1e6f, turn = 1e6f;
  for (int run = 0; run < 2; ++run) {
    m.reset({-389.f, 0, -744.f}, 11.5f * capture::pi / 180.f);
    angle = 0;
    for (int i = 0; i < 60 * 120; ++i) {
      Controls c = m.autopilot();
      angle = capture::advanceGlance(
          angle, capture::tourTarget(m.player(), c.turn), dt);
      m.step(dt, c);
      Pose p = m.player();
      if (run == 0) {
        bridge = std::min(bridge, std::hypot(p.p.x + 352, p.p.z + 855));
        turn = std::min(turn, std::hypot(p.p.x + 292, p.p.z + 950));
      }
      if (run == 0 && (i + 1) % 1200 == 0)
        std::printf(
            "%ds x=%.1f z=%.1f yaw=%.1f glance=%.2f hits=%d metres=%.1f\n",
            (i + 1) / 120, p.p.x, p.p.z, p.yaw * 180 / capture::pi,
            angle * 180 / capture::pi, m.telemetry().hits,
            m.telemetry().odometer);
    }
    if (run == 0)
      first = m.player();
    else {
      Pose p = m.player();
      if (std::abs(p.p.x - first.p.x) > 1e-4f ||
          std::abs(p.p.z - first.p.z) > 1e-4f ||
          std::abs(p.yaw - first.yaw) > 1e-5f)
        return 3;
    }
    if (m.telemetry().hits)
      return 4;
  }
  std::printf("closest bridge=%.1fm public-turn=%.1fm\n", bridge, turn);
  return 0;
}
