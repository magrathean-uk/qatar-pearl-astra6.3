// Drive towards the two visible gates of each Street 151 house on the real map.
#include "Map.hpp"
#include "Motion.hpp"
#include "RubbiPlots.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace pearl;

int main() {
  auto map = loadMap("assets/pearl.map");
  if (!rubbi::matches(map)) return 1;
  Motion m;
  m.setTrafficDensity(0);
  m.init(map);
  int blocked = 0;
  for (int i = 0; i < rubbi::kPlots; ++i) {
    auto ring = rubbi::compound(i);
    for (int k : {1, 3}) {
      auto a = ring[k], b = ring[k+1];
      float length = std::hypot(b.x-a.x, b.z-a.z);
      float x = (a.x+b.x)/2, z = (a.z+b.z)/2;
      float nx = (b.z-a.z)/length, nz = (a.x-b.x)/length;
      m.reset({x+6*nx, 0, z+6*nz}, std::atan2(-nx,nz));
      Controls c;
      c.throttle = .8f;
      float nearest = 6.f;
      for (int step = 0; step < 360; ++step) {
        m.step(1.f/120, c);
        Vec3 p = m.player().p;
        nearest = std::min(nearest, (p.x-x)*nx + (p.z-z)*nz);
      }
      if (m.telemetry().hits && nearest > 2.35f && nearest < 2.65f) ++blocked;
      else std::printf("plot %d gate %d closest centre %.3f m, %d hits\n", i+1, k, nearest, m.telemetry().hits);
    }
  }
  std::printf("Street 151 gates stopped the Cruiser at %d/%d approaches\n", blocked, rubbi::kPlots*2);
  return blocked != rubbi::kPlots*2;
}
