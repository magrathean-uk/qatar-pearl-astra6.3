// The road under the car is the road that is drawn (Motion::setRoadSurface with RoadFootprint::onCarriageway).
// 1. Beside every mapped lane end, asphalt that Roads draws counts as road for the car, rounded corners and tapers too.
// 2. The mapped lanes still count without the footprint, and bare ground beyond the kerb never does.
// 3. A car that cuts a corner on asphalt keeps its grip and feels no kerb.
#include "Map.hpp"
#include "Motion.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include <cmath>
#include <cstdio>
using namespace pearl;

int main() {
  const MapData map = loadMap("assets/pearl.map");
  const RoadFootprint roads(map);
  Motion plain, car;
  plain.setTrafficDensity(0); car.setTrafficDensity(0);
  plain.init(map); car.init(map);
  car.setRoadSurface([&](Vec3 p) { return roads.onCarriageway(p.x, p.z, p.y); });

  size_t drawn = 0, disagree = 0, gained = 0, off = 0, wrong = 0;
  Vec3 corner{};
  for (const Way& w : map.ways) {
    if (w.get("pearl") != "road" || w.pts.size() < 2 || w.get("area") == "yes" || isTunnel(w) || isBridge(w)) continue;
    for (const Vec3& end : {w.pts.front(), w.pts.back()})
      for (float dx = -14; dx <= 14; dx += 1.75f) for (float dz = -14; dz <= 14; dz += 1.75f) {
        Vec3 p{end.x + dx, 0, end.z + dz};
        p.y = car.groundHeight(p, 0);
        const bool lane = plain.onRoad(p), asphalt = roads.onCarriageway(p.x, p.z, p.y);
        if (asphalt) {
          ++drawn; disagree += !car.onRoad(p);
          if (!lane) { ++gained; if (std::fabs(p.y) < 0.01f) corner = p; }
        } else { ++off; wrong += car.onRoad(p) != lane; }
      }
  }
  std::printf("%zu samples on drawn asphalt, %zu of them outside every mapped lane; %zu beside it\n", drawn, gained, off);
  int bad = 0;
  auto check = [&](bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); bad += !ok; };
  check(drawn > 10000 && !disagree, "drawn asphalt counts as road");
  check(gained > 100, "corners and tapers were not road before");
  check(!wrong, "nothing changes off the asphalt");

  for (Motion* m : {&plain, &car}) {
    m->reset(corner, 0);
    m->step(1.f / 120, {});
  }
  check(!plain.telemetry().onRoad && car.telemetry().onRoad, "the car stands on the corner and has road grip");
  return bad ? 1 : 0;
}
