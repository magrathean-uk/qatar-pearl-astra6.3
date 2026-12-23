// Writes every pedestrian that StreetLife keeps, at several times, for a comparison between two builds of the sweep
// (tests/check-walkersweep.sh), and checks its water and building queries against the map's own rings.
#include "Map.hpp"
#include "StreetLife.hpp"
#include "World.hpp"
#include <chrono>
#include <cstdio>
#include <vector>
using namespace pearl;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }  // owned by the Signs layer; no-op here only

int main(int argc, char** argv) {
  if (argc < 3) { std::fprintf(stderr, "usage: %s <map> <out.txt>\n", argv[0]); return 2; }
  const MapData map = loadMap(argv[1]);
  Scene scene;
  const auto from = std::chrono::steady_clock::now();
  const streetlife::Stats st = streetlife::buildStats(scene, map);
  std::printf("StreetLife built in %.0f ms: %zu people, %zu walkers\n",
              std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count(), st.people, st.walkers);
  FILE* f = std::fopen(argv[2], "w");
  if (!f) { std::fprintf(stderr, "cannot write %s\n", argv[2]); return 2; }
  std::fprintf(f, "people %zu walkers %zu routes %zu\n", st.people, st.walkers, st.routes);
  for (const auto& n : st.notes) std::fprintf(f, "note %s\n", n.c_str());
  for (float t : {0.f, 37.5f, 211.f, 900.f})
    for (const auto& b : streetlife::people(t))
      std::fprintf(f, "%a %d %d %a %a %a %a\n", t, b.route, b.outfit, b.pelvis.x, b.pelvis.y, b.pelvis.z, b.yaw);
  std::fclose(f);

  std::vector<const Way*> land, inland, buildings;
  for (const Way& w : map.ways) if (w.closed) {
    const std::string k = w.get("pearl");
    if (k == "land") land.push_back(&w); else if (k == "water") inland.push_back(&w);
    else if (k == "building" || k == "buildingpart") buildings.push_back(&w);
  }
  auto any = [](const std::vector<const Way*>& ways, float x, float z) {
    for (const Way* w : ways) if (pointInRing(w->pts, x, z)) return true;
    return false;
  };
  size_t wrong = 0; uint32_t r = 4711;
  auto rnd = [&] { r = r * 1664525u + 1013904223u; return float(r >> 8) / 16777216.f; };
  constexpr int kPoints = 20000;
  for (int k = 0; k < kPoints; ++k) {
    const float x = -2900.f + 5200.f * rnd(); const float z = -2100.f + 3700.f * rnd();
    const bool wet = !any(land, x, z) || any(inland, x, z);
    if (streetlife::water(x, z) != wet || streetlife::inBuilding(x, z) != any(buildings, x, z)) {
      if (!wrong++) std::printf("FAIL: ring index differs from the map at %.3f, %.3f\n", x, z);
    }
  }
  std::printf("%zu of %d points differ from the map's rings\n", wrong, kPoints);
  return wrong || st.people < 80 ? 1 : 0;
}
