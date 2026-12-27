// Single road graph per roundabout and no reversal round a central island (docs/TrafficGraph.md).
// Portable C++26; lane: test (Linux). bash tests/check-trafficgraph.sh
#include "Motion.hpp"
#include "TrafficGraph.hpp"
#include <cmath>
#include <cstdio>
#include <string>
#include <unordered_set>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL " __VA_ARGS__); std::printf("\n"); fails++; } } while (0)

static Way way(int64_t id, std::vector<Vec3> pts, bool oneway, const char* hw = "residential") {
  Way w; w.id = id; w.pts = std::move(pts); w.tags["highway"] = hw; if (oneway) w.tags["oneway"] = "yes"; return w;
}

int main() {
  constexpr float PI = 3.14159265358979f;
  // 1. Shipped map: every drivable OSM way is laid once; the pearl=area twins are not lanes.
  {
    MapData m = loadMap("assets/pearl.map");
    std::unordered_set<int64_t> ids; int lanes = 0, twins = 0, dup = 0, rings = 0;
    for (const Way& w : m.ways) {
      if (isDrivable(w) && w.get("pearl") == "area") twins++;
      if (!trafficgraph::laneWay(w)) continue;
      lanes++; if (!ids.insert(w.id).second) dup++;
      if (isRoundabout(w)) rings++;
    }
    std::printf("map lane ways %d unique %zu duplicates %d roundabout ways %d area twins skipped %d\n", lanes, ids.size(), dup, rings, twins);
    CHECK(dup == 0, "duplicate lane ways %d", dup);
    CHECK(lanes >= 1700, "lane ways %d", lanes);
    CHECK(twins > 0, "map no longer carries area twins: revisit docs/TrafficGraph.md");
    for (const Way& w : m.ways) if (trafficgraph::laneWay(w)) CHECK(w.get("pearl") != "area", "area way %lld laid", (long long)w.id);
  }
  // 2. The reversal rule.
  CHECK(trafficgraph::islandReversal(true, false, true, false, -2.53f), "145 deg twin carriageway reversal kept");
  CHECK(!trafficgraph::islandReversal(true, false, true, false, 1.97f), "113 deg hairpin cut");
  CHECK(!trafficgraph::islandReversal(true, true, true, false, 2.46f), "polygonal ring exit cut");
  CHECK(!trafficgraph::islandReversal(false, false, true, false, 2.6f), "two-way inbound treated as island");
  // 3. Untagged synthetic ways: a two-way street splits round a 16 m island into two one-way carriageways. A driver
  // coming west on the north carriageway goes on west; it never swings round the nose into the south carriageway.
  {
    MapData m;
    m.ways.push_back(way(1, {{-700, 0, 0}, {-300, 0, 0}, {0, 0, 0}}, false));
    m.ways.push_back(way(2, {{130, 0, 0}, {120, 0, -8}, {60, 0, -8}, {10, 0, -3}, {0, 0, 0}}, true));   // westbound, north
    m.ways.push_back(way(3, {{0, 0, 0}, {10, 0, 3}, {60, 0, 8}, {120, 0, 8}, {130, 0, 0}}, true));     // eastbound, south
    m.ways.push_back(way(4, {{130, 0, 0}, {400, 0, 0}, {800, 0, 0}}, false));
    for (const Way& w : m.ways) CHECK(trafficgraph::laneWay(w), "untagged way %lld not drivable", (long long)w.id);
    for (uint32_t seed : {1u, 7u, 451u, 3201u, 12345u}) {
      Motion mo; mo.setSeed(seed); mo.setTrafficDensity(0); mo.init(m);
      Pose s = mo.spawnNear({90, 0, -8}, -PI / 2); mo.reset(s.p, s.yaw);
      bool reversed = false; float minX = 1e9f;
      for (int i = 0; i < 120 * 40; i++) {
        mo.step(1.0f / 120, mo.autopilot());
        Pose p = mo.player();
        if (p.p.x > 2 && p.p.x < 125 && p.p.z > 2.5f) reversed = true;
        minX = std::min(minX, p.p.x);
      }
      std::string d = mo.debugState(); size_t k = d.find("island=");
      std::printf("synthetic seed %u minX %.1f reversed %d %s\n", seed, minX, int(reversed), k == std::string::npos ? "" : d.substr(k, 9).c_str());
      CHECK(!reversed, "seed %u: rig reversed round the island nose", seed);
      CHECK(minX < -100, "seed %u: rig did not carry on west (minX %.1f)", seed, minX);
    }
  }
  std::printf(fails ? "check-trafficgraph: %d failures\n" : "check-trafficgraph: ok\n", fails);
  return fails ? 1 : 0;
}
