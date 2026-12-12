// Run the actual Land Cruiser against both edges. Use no lamp or sign proxies
// here, so only the built wall can stop a run at the expected station.
#include "GewanSplitter.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace pearl;

int main() {
  auto map = loadMap("assets/pearl.map");
  Motion car;
  car.init(map);
  car.setTrafficDensity(0.f);
  {
    Scene scene;
    buildRoads(scene, map);
    const size_t active = car.setRoadBarriers(scene.barriers);
    std::printf("Road wall faces %zu of %zu\n", active, scene.barriers.size());
  }
  int closed = 0, open = 0, faults = 0;
  for (const auto& w : map.ways) {
    const bool qat = w.id == 256498981, straight = w.id == 151514601;
    if (!qat && !straight && w.id != kGewanEntry && w.id != kGewanDeck && w.id != kGewanExit) continue;
    const float len = wayLength(w), start = w.id == kGewanEntry ? splitter::railS : 0.f;
    for (int i = 0; i < 5; ++i) {
      const float station = start + (len - start) * (.1f + .2f * i);
      float remain = station;
      for (size_t j = 1; j < w.pts.size(); ++j) {
        Vec3 a = w.pts[j-1], d = w.pts[j] - a;
        d.y = 0;
        const float seg = length(d);
        if (seg <= .001f) continue;
        if (remain > seg) { remain -= seg; continue; }
        Vec3 p = a + d * (remain / seg);
        p.y = wayHeight(w, station, len);
        // The last exit station is in the open merge, beyond the wall ends.
        const bool walled = !straight && !(w.id == kGewanExit && i == 4);
        for (int side : {-1, 1}) for (bool reverse : {false, true}) {
          Vec3 across = Vec3{-d.z, 0, d.x} * (float(side) / seg);
          Vec3 nose = reverse ? -across : across;
          car.reset(p, std::atan2(nose.x, -nose.z));
          const float initial = car.player().p.y;
          Controls c;
          c.throttle = .76f;
          c.reverse = reverse;
          float travel = 0, drop = 0;
          for (int tick = 0; tick < 360; ++tick) {
            car.step(1.f / 120, c);
            Vec3 pos = car.player().p;
            if (!std::isfinite(pos.x + pos.y + pos.z)) return 2;
            travel = std::max(travel, dot(pos - p, across));
            drop = std::max(drop, initial - pos.y);
          }
          // The bumper projects 2.475 m from the centre. It should reach the
          // far edge of the footway, contact there and stay on the deck.
          const bool held = car.telemetry().hits && drop < .30f &&
                            travel > (qat ? 2.8f : 1.25f) && travel < (qat ? 3.75f : 2.35f);
          if (walled ? !held : travel < 7.5f) {
            std::fprintf(stderr, "way %lld at %.2f side %d %s: %.2f m across, %.2f m drop, %d impacts\n",
                         (long long)w.id, station, side, reverse ? "reverse" : "forward", travel, drop, car.telemetry().hits);
            ++faults;
          }
          if (walled) ++closed; else ++open;
        }
        break;
      }
    }
  }
  std::printf("Driven wall checks: %d contacts expected, %d open, %d failures\n", closed, open, faults);
  return closed != 76 || open != 24 || faults;
}
