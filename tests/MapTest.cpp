// Focused checks for the map reader and assets/pearl.map.
// Build: c++ -std=c++23 -O2 -Isrc tests/MapTest.cpp src/Map.cpp ; run from repo root.
#include "Map.hpp"
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
using namespace pearl;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)
static bool throws(const std::string& s) { try { parseMap(s); } catch (const std::runtime_error&) { return true; } return false; }

int main(int argc, char** argv) {
  // --- reader unit checks
  const char* tiny = "PEARLMAP 1\r\n# c\norigin 51.55 25.37\ncount 2\nW 7 1 3 2\nP 0 0 10 0 10 -5.5\npearl\tland\nname\ta\\tb\\\\c\nW -3 0 1 1\nP 1.25 -2\npearl\ttree\nEND\n";
  MapData t = parseMap(tiny);
  CHECK(t.ways.size() == 2);
  CHECK(t.ways[0].closed && t.ways[0].pts.size() == 3 && t.ways[0].pts[2].z == -5.5f);
  CHECK(t.ways[0].get("name") == "a\tb\\c");
  CHECK(t.ways[1].id == -3 && t.ways[1].pts[0].x == 1.25f && t.ways[1].get("missing").empty());
  CHECK(isLand(t, 8, -1) && !isLand(t, 8, 1));
  CHECK(throws("PEARLMAP 2\nEND\n"));
  CHECK(throws("PEARLMAP 1\nW 1 0 2 0\nP 1 2 3\nEND\n"));          // short points
  CHECK(throws("PEARLMAP 1\nW 1 0 1 1\nP 1 2\nnotab\nEND\n"));     // bad tag
  CHECK(throws("PEARLMAP 1\ncount 2\nW 1 0 1 0\nP 1 2\nEND\n"));   // count mismatch
  CHECK(throws("PEARLMAP 1\nW 1 0 1 0\nP 1 2\n"));                   // truncated
  CHECK(throws("PEARLMAP 1\nW 1 1 2 0\nP 1 2 3 4\nEND\n"));         // ring < 3
  CHECK(throws("PEARLMAP 1\nW 1 0 1 0\nP nan 2\nEND\n"));
  CHECK(throws("PEARLMAP 1\norigin 51.5 25.37\nEND\n"));
  bool missing = false; try { loadMap("/nonexistent/pearl.map"); } catch (const std::runtime_error&) { missing = true; }
  CHECK(missing);
  // projection round trip and contract axes
  Vec3 e = lonLatToWorld(51.56, 25.37), n = lonLatToWorld(51.55, 25.38);
  CHECK(e.x > 1000 && std::fabs(e.z) < 1e-3 && n.z < -1000 && std::fabs(n.x) < 1e-3);
  double lo, la; worldToLonLat({-1815.4f, 0, -243.8f}, lo, la);
  CHECK(std::fabs(lo - 51.53199) < 2e-4 && std::fabs(la - 25.3722) < 2e-4);

  // --- real asset
  std::string path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData m = loadMap(path);
  MapStats s = mapStats(m);
  auto errs = validateMap(m);
  for (auto& x : errs) std::printf("invalid: %s\n", x.c_str());
  CHECK(errs.empty());
  // Preserve the two published heights and the measured clear frontage on
  // Street 201. Keep original OSM tags separate from the rendered survey.
  int towers = 0, facades = 0;
  for (const auto& w : m.ways) {
    if (w.get("pearl") != "building") continue;
    if (w.id == 539858476 || w.id == 548147178) {
      CHECK(std::fabs(buildingHeight(w) - 201.f) < .1f);
      ++towers;
    } else if (w.id == 10711129 || w.id == 614021972) {
      CHECK(buildingHeight(w) >= 21.f && buildingHeight(w) <= 24.f);
      if (w.id == 10711129) CHECK(w.pts.at(1).x < -408.f);
      ++facades;
    }
  }
  CHECK(towers == 2 && facades == 2);
  std::printf("ways %zu points %zu closed %zu extent x %.0f..%.0f z %.0f..%.0f\n", s.ways, s.points, s.closed, s.minX, s.maxX, s.minZ, s.maxZ);
  for (const char* k : {"land", "water", "beach", "area", "road", "path", "barrier", "building", "buildingpart", "skyline", "tree", "signal", "lamp", "point", "place"})
    std::printf("  %-12s %zu\n", k, s.byKind.count(k) ? s.byKind.at(k) : size_t(0));
  CHECK(s.byKind["land"] >= 5 && s.byKind["road"] > 1000 && s.byKind["building"] > 500 && s.byKind["skyline"] > 20);
  CHECK(s.byKind["signal"] > 5 && s.byKind["place"] > 3 && s.byKind["path"] > 300);
  // Island centre, Porto Arabia, Abraj gateway are land; the open Gulf east is sea.
  CHECK(isLand(m, -1100, -300) && isLand(m, -700, -560) && isLand(m, 1000, 0));
  CHECK(!isLand(m, 2400, -500) && !isLand(m, -1000, 1500) && !isLand(m, -1500, 500));  // Gulf, bay, Katara lagoon
  // Spawn 03@53:20: Pearl Boulevard eastbound towards the Abraj gateway.
  WayHit a = nearestWay(m, -1815.4f, -243.8f, "road");
  CHECK(a.way >= 0 && a.dist < 3.0f);
  if (a.way >= 0) {
    auto& w = m.ways[size_t(a.way)];
    std::printf("spawn03 road %lld '%s' oneway=%s dist %.2f yaw %.3f\n", (long long)w.id, w.get("name:en").c_str(), w.get("oneway").c_str(), a.dist, a.yaw);
    CHECK(w.get("name:en") == "Pearl Boulevard" && w.get("oneway") == "yes" && std::fabs(a.yaw - 1.805f) < 0.1f);
  }
  WayHit q = nearestWay(m, -382.65f, -770.0f, "road");
  CHECK(q.way >= 0 && q.dist < 3.0f);
  if (q.way >= 0) {
    auto& w = m.ways[size_t(q.way)];
    std::printf("spawn01 road %lld '%s' dist %.2f\n", (long long)w.id, w.get("name:en").c_str(), q.dist);
    CHECK(w.get("name:en") == "Street 201" && w.id == 256499053);
  }
  // Junctions share exact nodes: Pearl Boulevard eastbound segments chain end to start.
  size_t chained = 0, ends = 0;
  for (auto& w : m.ways) {
    if (w.get("pearl") != "road" || w.pts.size() < 2) continue;
    Vec3 b = w.pts.back(); ++ends;
    for (auto& v : m.ways)
      if (&v != &w && v.get("pearl") == "road") {
        bool hit = false;
        for (auto& p : v.pts) if (p.x == b.x && p.z == b.z) { hit = true; break; }
        if (hit) { ++chained; break; }
      }
  }
  std::printf("road ends meeting another road exactly: %zu of %zu\n", chained, ends);
  CHECK(chained * 10 > ends * 7);
  std::printf(failures ? "map checks FAILED (%d)\n" : "map checks ok\n", failures);
  return failures ? 1 : 0;
}
