// Hands-free queue flow (docs/QueueFlow.md): the drives that locked after 184b2fe, default seed and density, real
// map. Each start drives on autopilot; fails on any player hit or a standstill over the limit. Portable C++23.
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

int main(int argc, char** argv) {
  using namespace pearl;
  const int seconds = argc > 1 ? std::atoi(argv[1]) : 240;
  auto map = loadMap("assets/pearl.map");
  constexpr float deg = 3.14159265358979323846f / 180.f;
  // Gated: key 4 roundabouts, key 2 Abraj ramp, key 0 Al Safliya ring (every ring link waiting for room on the next).
  // Reported only: key 7 Marsa Malaz and key 8 at 1880,1240, where two lanes overlap at a node and the bodies lock
  // nose to nose with no room to back off (route geometry, docs/QueueFlow.md).
  const int keys[] = {4, 2, 0, 7, 8};
  int fails = 0;
  for (int key : keys) {
    std::ifstream sp("assets/spawns.txt"); int row = 0; float x = 0, z = 0, yaw = 0; const int want = key ? key : 10;
    for (std::string l; std::getline(sp, l);) { if (l.empty() || l[0] == '#') continue; if (++row == want) { std::istringstream(l) >> x >> z >> yaw; break; } }
    Motion m; m.init(map); m.reset({x, 0, z}, yaw * deg);
    int held = 0, longest = 0;
    for (int i = 0; i < seconds * 120; i++) {
      m.step(1.f / 120.f, m.autopilot());
      held = std::abs(m.player().speed) < .3f ? held + 1 : 0; longest = std::max(longest, held);
    }
    const auto& t = m.telemetry();
    const float limit = 30.0f;
    bool ok = t.hits == 0 && longest < limit * 120;
    std::printf("Key %d %ds: %.1f m, %d hits, longest standstill %.1f s %s\n", key, seconds, t.odometer, t.hits, longest / 120.f, ok ? "ok" : (key != 7 && key != 8) ? "FAIL" : "open (not gated)");
    const bool gated = key != 7 && key != 8;
    if (!ok && gated) { ++fails; std::fputs(m.debugState().c_str(), stdout); }
  }
  return fails ? 1 : 0;
}
