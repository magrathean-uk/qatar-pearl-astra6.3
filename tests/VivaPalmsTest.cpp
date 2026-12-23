// Viva Bahriya roundabout island (docs/VivaPalms.md). Builds the Landscape layer on the shipped map and on a
// control map whose registration fails, then checks the eight measured dates, their feet, stems, solids and
// crowns, that no generic kit planting or orphaned solid is left on the island, and that nothing else changed
// (including the EastDates median rows). Portable C++23, Linux test lane.
#include "VivaPalms.hpp"
#include "EastDates.hpp"
#include "Landscape.hpp"
#include "Terrain.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <vector>

namespace {
using namespace pearl;
namespace vp = vivapalms;
int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s (%.3f, %.3f)\n", what, a, b);
  ++fails;
}
Vec3 place(const Instance& o, Vec3 v) {   // contract rigid yaw
  const float c = std::cos(o.yaw), s = std::sin(o.yaw), x = v.x * o.scale.x, z = v.z * o.scale.z;
  return {o.p.x + x * c - z * s, o.p.y + v.y * o.scale.y, o.p.z + x * s + z * c};
}
bool same(const Instance& a, const Instance& b) { return !std::memcmp(&a, &b, sizeof a); }
bool less(const Instance& a, const Instance& b) { return std::memcmp(&a, &b, sizeof a) < 0; }
float rad(Vec3 p) { return std::hypot(p.x - vp::kCx, p.z - vp::kCz); }
}  // namespace

int main(int argc, char** argv) {
  const std::string path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  check(vp::present(map), "registration on the shipped map");
  if (!vp::present(map)) return 1;

  // ---- guard: each of ring road, ring area and garden must refuse a changed footprint or tag
  for (int k = 0; k < 3; ++k) {
    MapData m = map;
    for (Way& w : m.ways) if (w.id == vp::kGuards[k].id && (!vp::kGuards[k].pearl[0] || w.get("pearl") == vp::kGuards[k].pearl)) w.pts[3].x += .02f;
    check(!vp::present(m), "moved node must fail registration", k);
  }
  // control: the ring area polygon's surface, a tag only this registration reads in Landscape
  MapData ctl = map;
  for (Way& w : ctl.ways) if (w.id == 151530026 && w.get("pearl") == "area") w.tags["surface"] = "paving_stones";
  check(!vp::present(ctl), "control must fail registration");
  Scene before; buildLandscape(before, ctl);
  const LandscapeStats st0 = landscapeStats();
  const std::vector<LandscapeSolid> solids0 = landscapeSolids();
  const eastdates::Stats ed0 = eastdates::stats();
  check(!vp::stats().registered, "control placed palms");

  Scene planted; buildLandscape(planted, map);
  const LandscapeStats st = landscapeStats();
  const std::vector<LandscapeSolid> solids = landscapeSolids();
  const vp::Stats vs = vp::stats();
  const eastdates::Stats ed1 = eastdates::stats();
  check(vs.registered, "shipped map placed nothing");

  // ---- budgets: no new or changed mesh, <= 24 new instances, cap < 64,700
  check(st.meshBytes == st0.meshBytes && st.meshes == st0.meshes && planted.meshes.size() == before.meshes.size(), "mesh set changed");
  for (size_t i = 0; i < planted.meshes.size() && i < before.meshes.size(); ++i)
    if (planted.meshes[i].v.size() != before.meshes[i].v.size() || planted.meshes[i].i != before.meshes[i].i) { check(false, "mesh differs", double(i)); break; }
  check(vs.addedInstances <= 24, "new instances", double(vs.addedInstances));
  check(st.instances < 64700, "instance cap", double(st.instances));

  // ---- other sites unchanged: every instance off the island identical and in order; median rows unchanged
  std::vector<Instance> outA, outB, inA, inB;
  for (const auto& o : before.objects) (vp::inIsland(o.p) ? inB : outB).push_back(o);
  for (const auto& o : planted.objects) (vp::inIsland(o.p) ? inA : outA).push_back(o);
  check(outA.size() == outB.size() && std::equal(outA.begin(), outA.end(), outB.begin(), same), "placement off the island changed",
        double(outA.size()), double(outB.size()));
  check(ed0.palms == ed1.palms && ed0.lamps == ed1.lamps && ed1.palms == 51 && ed1.lamps == 24 &&
        ed0.removedInstances == ed1.removedInstances && ed0.addedInstances == ed1.addedInstances, "EastDates rows changed");
  // on the island: control minus removed plus ours, as multisets (other passes' island work stays identical)
  std::sort(inA.begin(), inA.end(), less); std::sort(inB.begin(), inB.end(), less);
  std::vector<Instance> lost, gained;
  std::set_difference(inB.begin(), inB.end(), inA.begin(), inA.end(), std::back_inserter(lost), less);
  std::set_difference(inA.begin(), inA.end(), inB.begin(), inB.end(), std::back_inserter(gained), less);
  check(lost.size() == vs.removedInstances && gained.size() == vs.addedInstances, "island diff is not ours", double(lost.size()), double(gained.size()));
  std::set<uint32_t> palmMeshes;
  for (const auto& g : gained) palmMeshes.insert(g.mesh);
  // every generic plant or lamp mesh seen on the control island is gone from the planted island, unless it is a palm LOD of ours
  size_t leftovers = 0;
  std::set<uint32_t> lostMeshes; for (const auto& o : lost) lostMeshes.insert(o.mesh);
  for (const auto& o : inA) if (lostMeshes.count(o.mesh)) {
    bool ours = false; for (Vec3 f : vs.feet) ours |= length(o.p - f) < 1e-4f;
    leftovers += !ours;
  }
  check(leftovers == 0, "generic kit left on the island", double(leftovers));

  // ---- solids: on the island exactly one PalmTrunk per stem (benches as built), none orphaned; off it unchanged
  size_t solOutA = 0, solOutB = 0, trunks = 0, benchA = 0, benchB = 0, foreign = 0;
  for (const auto& s : solids0) { if (!vp::inIsland(s.p)) ++solOutB; else benchB += s.kind == LandscapeSolidKind::Bench; }
  for (const auto& s : solids) {
    if (!vp::inIsland(s.p)) { ++solOutA; continue; }
    if (s.kind == LandscapeSolidKind::Bench) { ++benchA; continue; }
    bool ours = false; for (Vec3 f : vs.feet) ours |= std::hypot(s.p.x - f.x, s.p.z - f.z) < 1e-3f;
    if (ours && s.kind == LandscapeSolidKind::PalmTrunk) ++trunks; else ++foreign;
  }
  check(solOutA == solOutB, "solids off the island changed", double(solOutA), double(solOutB));
  check(trunks == 8 && foreign == 0 && benchA == benchB, "island solids", double(trunks), double(foreign));

  // ---- the eight dates: cells, feet, stems on the ground, tips, variants, crowns clear of the ring
  check(vs.palms == 8 && vs.vetoed.empty() && vs.feet.size() == 8, "palms placed", double(vs.palms), double(vs.vetoed.size()));
  for (int i : vs.vetoed) std::fprintf(stderr, "  vetoed cell %d\n", vp::kPalms[i].cell);
  TerrainField ground(map);
  float worstFoot = -1e9f, minSeat = 1e9f, hMin = 1e9f, hMax = -1e9f, maxLowR = 0, maxFootErr = 0;
  std::set<float> yaws; std::set<uint32_t> stocks;
  for (size_t i = 0; i < vs.feet.size(); ++i) {
    const Vec3 q = vs.feet[i]; const auto& t = vp::kPalms[i];
    const float a = vp::kSiteDeg * 3.14159265f / 180.f, u = (float(t.cell % 4) - 1.5f) * 7.5f, v = (float(t.cell / 4) - 1.5f) * 7.5f;
    const float ex = vp::kCx + u * std::cos(a) - v * std::sin(a), ez = vp::kCz + u * std::sin(a) + v * std::cos(a);
    maxFootErr = std::max(maxFootErr, std::hypot(q.x - ex, q.z - ez));
    check((t.cell / 4 + t.cell % 4) % 2 == 1, "palm on a basin cell", t.cell);
    const Instance* l0 = nullptr;
    for (const auto& g : gained) if (g.nearD == 0 && g.farD == 52 && length(g.p - q) < 1e-4f) l0 = &g;
    check(l0 != nullptr, "palm LOD0 instance", t.cell);
    if (!l0) continue;
    yaws.insert(l0->yaw); stocks.insert(l0->mesh);
    const Mesh& m = planted.meshes[l0->mesh];
    Vec3 lo, hi; Geo::bounds(m, lo, hi);
    const float top = q.y + hi.y * l0->scale.y, foot = q.y + lo.y * l0->scale.y, g = ground.height(q.x, q.z);
    hMin = std::min(hMin, top); hMax = std::max(hMax, top);
    check(std::fabs(top - t.peak) < .05f, "crown tip height", t.cell, top);
    check(foot <= g + .01f, "palm stem floats", t.cell, foot - g);
    check(q.y >= g - .3f, "palm seat buried", t.cell, q.y - g);
    worstFoot = std::max(worstFoot, foot - g); minSeat = std::min(minSeat, q.y - g);
    for (const Vertex& vx : m.v) if (vx.p.y * l0->scale.y < 4.5f) maxLowR = std::max(maxLowR, rad(place(*l0, vx.p)));
  }
  check(maxFootErr < .01f, "feet off the measured cells", maxFootErr);
  check(stocks.size() >= 2 && yaws.size() >= 4, "variants", double(stocks.size()), double(yaws.size()));
  check(maxLowR < vp::kKerbR - .3f, "low fronds over the ring", maxLowR);

  std::printf("VivaPalms: %zu dates, removed %zu generic instances (%zu palms, %zu trees, %zu lamps, %zu low) and %zu solids, added %zu\n",
              vs.palms, vs.removedInstances, vs.removedPalms, vs.removedTrees, vs.removedLamps, vs.removedLow, vs.removedSolids, vs.addedInstances);
  std::printf("Landscape %zu -> %zu instances (cap <64700), meshes %zu bytes %zu unchanged; island benches %zu\n",
              st0.instances, st.instances, st.meshes, st.meshBytes, benchA);
  std::printf("tips %.2f..%.2f m, feet err %.4f m, stem foot vs ground max %+.3f m, seat vs ground min %+.3f m, low fronds r <= %.2f m (kerb %.1f), stocks %zu, yaws %zu\n",
              hMin, hMax, maxFootErr, worstFoot, minSeat, maxLowR, vp::kKerbR, stocks.size(), yaws.size());
  for (size_t i = 0; i < vs.feet.size(); ++i)
    std::printf("  cell %2d (%.2f, %.2f) r %.2f ground %+.3f sy %.2f\n", vp::kPalms[i].cell, vs.feet[i].x, vs.feet[i].z, rad(vs.feet[i]),
                ground.height(vs.feet[i].x, vs.feet[i].z), vs.scaleY[i]);
  if (fails) { std::fprintf(stderr, "%d failures\n", fails); return 1; }
  std::puts("VivaPalms OK");
  return 0;
}
