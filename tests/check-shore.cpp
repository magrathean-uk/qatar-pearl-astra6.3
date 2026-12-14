// Coastal water guide checks (docs/Shore.md): format, bounds, determinism and real-map properties.
// usage: check-shore <pearl.map> <bake-a> <bake-b> [committed.rg8]
#include "Shore.hpp"
#include "Terrain.hpp"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using namespace pearl;
static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { failures++; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static std::vector<uint8_t> slurp(const char* p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
struct Guide {
  std::vector<uint8_t> b;
  const uint8_t* at(int x, int y) const { return b.data() + 32 + (size_t(y) * shore::kWidth + x) * 2; }
  bool texel(float wx, float wz, int& x, int& y) const {
    x = int(std::floor((wx - shore::kX0) / shore::kCell)); y = int(std::floor((wz - shore::kZ0) / shore::kCell));
    return x >= 0 && y >= 0 && x < int(shore::kWidth) && y < int(shore::kHeight);
  }
};
static void properties(const char* name, const Guide& g, const TerrainField& f) {
  shore::Header h; std::memcpy(&h, g.b.data(), 32);
  CHECK(shore::valid(h, g.b.size()), "%s header or size invalid (%zu bytes)", name, g.b.size());
  if (!shore::valid(h, g.b.size())) return;
  // Open Gulf north-east of the island and far south-east: low shelf, open.
  for (auto [wx, wz] : {std::pair{1200.f, -1900.f}, std::pair{-200.f, -2500.f}}) {
    int x, y; g.texel(wx, wz, x, y);
    CHECK(f.kind(wx, wz) == Ground::Sea, "%s probe %.0f,%.0f is not sea", name, wx, wz);
    CHECK(g.at(x, y)[0] < 70 && g.at(x, y)[1] < 40, "%s open water %.0f,%.0f shelf %d shelter %d", name, wx, wz, g.at(x, y)[0], g.at(x, y)[1]);
  }
  // Project the two colour breaks on the eastern side of the Isola Dana channel.
  // These compare continuous mapped water, well clear of any sandy shoreline.
  auto shelf = [&](float wx, float wz) {
    int x, y;
    if (!g.texel(wx, wz, x, y) || f.kind(wx, wz) != Ground::Sea) {
      CHECK(false, "%s missing sea at %.0f,%.0f", name, wx, wz);
      return -1;
    }
    return int(g.at(x, y)[0]);
  };
  for (auto [wx, wz] : {std::pair{3195.f, 1010.f}, std::pair{3060.f, 1280.f}, std::pair{2955.f, 1500.f}}) {
    int dredged = shelf(wx - 120.f, wz), flat = shelf(wx + 155.f, wz);
    CHECK(dredged >= 0 && dredged < 95 && flat > dredged + 80,
          "%s Isola channel too pale at %.0f,%.0f (deep %d, flat %d)", name, wx, wz, dredged, flat);
  }
  CHECK(shelf(2530.f, 1960.f) > shelf(2530.f, 1720.f) + 80, "%s southern channel shelf absent", name);
  // Deterministic sample: sheltered canals, pale water at beaches, shelf falling with distance from land.
  uint32_t s = 12345; auto rnd = [&] { s = s * 1664525u + 1013904223u; return float(s >> 8) / 16777216.f; };
  double band[4] = {}; int bandN[4] = {}, canalN = 0, canalLow = 0, beachN = 0, seaN = 0; double beachShelf = 0;
  for (int k = 0; k < 40000; k++) {
    float wx = -3600 + rnd() * 6800, wz = -3000 + rnd() * 5000;
    int x, y; g.texel(wx, wz, x, y);
    float cx = shore::kX0 + (x + .5f) * shore::kCell, cz = shore::kZ0 + (y + .5f) * shore::kCell;
    Ground kd = f.kind(cx, cz);
    const uint8_t* v = g.at(x, y);
    if (kd == Ground::Canal) {
      bool inner = true;   // all 5x5 neighbours canal or land
      for (int j = -3; j <= 3 && inner; j++) for (int i = -3; i <= 3; i++)
        if (f.kind(cx + i * shore::kCell, cz + j * shore::kCell) == Ground::Sea) { inner = false; break; }
      if (inner) { canalN++; canalLow += v[1] < 250; }
    }
    if (kd != Ground::Sea) continue;
    auto landAt = [&](float px, float pz) { Ground q = f.kind(px, pz); return q == Ground::Beach || q == Ground::Land || q == Ground::Paved || q == Ground::Grass; };
    bool beachEdge = false;   // cheap: beach within 6 m
    for (int r = 0; r < 8 && !beachEdge; r++)
      for (float t = 2; t <= 6; t += 2) { float a = r * .785398f; if (f.kind(cx + std::cos(a) * t, cz + std::sin(a) * t) == Ground::Beach) { beachEdge = true; break; } }
    if (beachEdge) { beachN++; beachShelf += v[0]; }
    if (++seaN > 5000 || v[1] > 60) continue;   // distance bands over open water, on a smaller sample
    float near = 1e9f;
    for (int r = 0; r < 12; r++) {
      float a = r * 6.2831853f / 12, dx = std::cos(a), dz = std::sin(a);
      for (float t = 2; t < 1200 && t < near; t += t < 40 ? 2.f : 12.f) if (landAt(cx + dx * t, cz + dz * t)) { near = t; break; }
    }
    int b = near < 30 ? 0 : near < 150 ? 1 : near < 500 ? 2 : near >= 1200 ? 3 : -1;
    if (b >= 0) { band[b] += v[0]; bandN[b]++; }
  }
  for (int b = 0; b < 4; b++) band[b] /= std::max(bandN[b], 1);
  std::printf("%s: canal %d (low %d) beach-edge %d mean shelf %.0f; open bands <30 m %.0f (%d), <150 m %.0f (%d), <500 m %.0f (%d), >1.2 km %.0f (%d)\n",
              name, canalN, canalLow, beachN, beachN ? beachShelf / beachN : 0., band[0], bandN[0], band[1], bandN[1], band[2], bandN[2], band[3], bandN[3]);
  CHECK(canalN > 10 && canalLow == 0, "%s canal interior not fully enclosed (%d of %d)", name, canalLow, canalN);
  CHECK(beachN > 10 && beachShelf / beachN > 175, "%s beach edge not pale enough", name);
  CHECK(bandN[0] > 10 && bandN[3] > 10 && band[0] > band[1] && band[1] > band[2] && band[2] > band[3] && band[3] < 70,
        "%s shelf does not fall with distance from land", name);
}
int main(int argc, char** argv) {
  if (argc < 4) { std::fprintf(stderr, "usage: %s <map> <bake-a> <bake-b> [committed]\n", argv[0]); return 2; }
  Guide a{slurp(argv[2])}, b{slurp(argv[3])};
  CHECK(a.b.size() == shore::kBytes && a.b == b.b, "two bakes differ or have the wrong size (%zu)", a.b.size());
  // Bounds and format rejection.
  shore::Header h = shore::makeHeader();
  CHECK(shore::valid(h, shore::kBytes), "reference header rejected");
  CHECK(!shore::valid(h, shore::kBytes - 1) && !shore::valid(h, shore::kBytes + 2), "wrong length accepted");
  shore::Header bad = h; bad.magic[7] = '2'; CHECK(!shore::valid(bad, shore::kBytes), "wrong magic accepted");
  bad = h; bad.width = 3071; CHECK(!shore::valid(bad, shore::kBytes), "wrong width accepted");
  bad = h; bad.cell = 2.5f; CHECK(!shore::valid(bad, shore::kBytes), "wrong cell accepted");
  CHECK(shore::kX0 + shore::kWidth * shore::kCell > 3600.f && shore::kZ0 + shore::kHeight * shore::kCell > 2300.f &&
        shore::kX0 <= -4200.f && shore::kZ0 <= -3400.f, "grid does not cover the street field and terrain box");
  MapData map = loadMap(argv[1]);
  TerrainField f(map);
  properties("fresh bake", a, f);
  if (argc > 4) {
    Guide c{slurp(argv[4])};
    CHECK(!c.b.empty(), "committed guide %s missing", argv[4]);
    if (!c.b.empty()) properties("committed asset", c, f);
  }
  std::printf(failures ? "shore checks FAILED (%d)\n" : "shore checks passed\n", failures);
  return failures ? 1 : 0;
}
