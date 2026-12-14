// Floresta fountain palms, collars and topiary (docs/FashtPalms.md). Fail-closed registration on both layers, then
// the Landscape layer on the shipped map against a control whose registration fails: placements, heights, feet,
// generic kit and stems gone from the island, nothing else changed, no new mesh, no solid in the pool.
#include "FashtPalms.hpp"
#include "Landscape.hpp"
#include "Terrain.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <vector>

namespace {
using namespace pearl;
namespace fp = fashtpalms;
int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s (%.3f, %.3f)\n", what, a, b);
  ++fails;
}
Vec3 place(const Instance& o, Vec3 v) {
  const float c = std::cos(o.yaw), s = std::sin(o.yaw), x = v.x * o.scale.x, z = v.z * o.scale.z;
  return {o.p.x + x * c - z * s, o.p.y + v.y * o.scale.y, o.p.z + x * s + z * c};
}
bool same(const Instance& a, const Instance& b) { return !std::memcmp(&a, &b, sizeof a); }
bool less(const Instance& a, const Instance& b) { return std::memcmp(&a, &b, sizeof a) < 0; }
Way* find(MapData& m, int k) {
  for (Way& w : m.ways) if (w.id == fp::kGuards[k].id && w.get("pearl") == fp::kGuards[k].pearl) return &w;
  return nullptr;
}
}  // namespace

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  check(fp::present(map), "registration on the shipped map");
  if (!fp::present(map)) { std::fprintf(stderr, "1 failure\n"); return 1; }

  // ---- adversarial registration: every perturbation of either layer must fail closed
  int refused = 0, tried = 0;
  for (int k = 0; k < 2; ++k)
    for (int t = 0; t < 10; ++t) {
      MapData m = map; Way* w = find(m, k);
      switch (t) {
        case 0: w->pts[5].x += .02f; break;                                           // moved node
        case 1: std::rotate(w->pts.begin(), w->pts.begin() + 1, w->pts.end()); break;   // same ring, other start
        case 2: std::reverse(w->pts.begin(), w->pts.end()); break;                     // order reversed
        case 3: w->pts.pop_back(); break;                                              // node dropped
        case 4: m.ways.push_back(*w); break;                                           // duplicate
        case 5: std::erase_if(m.ways, [&](const Way& x) { return x.id == fp::kGuards[k].id && x.get("pearl") == fp::kGuards[k].pearl; }); break;
        case 6: w->tags[k ? "water" : "lanes"] = k ? "fountain" : "2"; break;          // tag changed
        case 7: w->tags["note"] = "x"; break;                                          // tag added
        case 8: w->closed = false; break;
        case 9: for (Vec3& p : w->pts) p.x += 3.f; break;                              // whole shape shifted
      }
      ++tried; refused += !fp::present(m);
    }
  check(refused == tried, "perturbed registration accepted", refused, tried);

  MapData ctl = map; find(ctl, 1)->tags["water"] = "fountain";
  Scene before; buildLandscape(before, ctl);
  const LandscapeStats st0 = landscapeStats();
  const std::vector<LandscapeSolid> solids0 = landscapeSolids();
  check(!fp::stats().registered && fp::stats().addedInstances == 0, "control placed");
  Scene planted; buildLandscape(planted, map);
  const LandscapeStats st = landscapeStats();
  const std::vector<LandscapeSolid> solids = landscapeSolids();
  const fp::Stats fs = fp::stats();
  check(fs.registered, "shipped map placed nothing");

  // ---- budgets: no new or changed mesh, bounded instances
  check(planted.meshes.size() == before.meshes.size() && st.meshBytes == st0.meshBytes, "mesh set changed");
  check(fs.addedInstances == 4 * 3 + 4 * fp::kCollarPieces * 2 + 4 * 2, "added instances", double(fs.addedInstances));
  check(st.instances < 64700, "instance cap", double(st.instances));

  // ---- off the island: every instance identical and in order; solids identical
  std::vector<Instance> outA, outB, inA, inB;
  for (const auto& o : before.objects) (fp::inIsland(o.p) ? inB : outB).push_back(o);
  for (const auto& o : planted.objects) (fp::inIsland(o.p) ? inA : outA).push_back(o);
  check(outA.size() == outB.size() && std::equal(outA.begin(), outA.end(), outB.begin(), same), "placement off the island changed", double(outA.size()), double(outB.size()));
  size_t solOutA = 0, solOutB = 0, stems = 0;
  for (const auto& s : solids0) solOutB += !fp::inIsland(s.p);
  for (const auto& s : solids) { solOutA += !fp::inIsland(s.p); stems += fp::inIsland(s.p) && (s.kind == LandscapeSolidKind::Trunk || s.kind == LandscapeSolidKind::PalmTrunk); }
  check(solOutA == solOutB, "solids off the island changed", double(solOutA), double(solOutB));
  check(stems == 0, "stem solid left on the island or in the pool", double(stems));

  // ---- on the island: control minus removed plus ours; nothing generic left; all ours on a fixture
  std::sort(inA.begin(), inA.end(), less); std::sort(inB.begin(), inB.end(), less);
  std::vector<Instance> lost, gained;
  std::set_difference(inB.begin(), inB.end(), inA.begin(), inA.end(), std::back_inserter(lost), less);
  std::set_difference(inA.begin(), inA.end(), inB.begin(), inB.end(), std::back_inserter(gained), less);
  check(lost.size() == fs.removedInstances && gained.size() == fs.addedInstances, "island diff is not ours", double(lost.size()), double(gained.size()));
  size_t offFixture = 0, leftovers = 0;
  for (const auto& g : gained) offFixture += !fp::onFixture(g.p);
  for (const auto& o : inA) {
    const bool ours = std::any_of(gained.begin(), gained.end(), [&](const Instance& g) { return same(g, o); });
    if (!ours && std::any_of(lost.begin(), lost.end(), [&](const Instance& l) { return l.mesh == o.mesh; })) ++leftovers;
  }
  check(offFixture == 0, "placement off the drums and plinths", double(offFixture));
  check(leftovers == 0, "generic kit left on the island", double(leftovers));

  // ---- palms: feet on the drum centres, tips at the surveyed heights, LOD bands
  check(fs.palms == 4 && fs.palmFeet.size() == 4, "palms", double(fs.palms));
  float tipErr = 0, footErr = 0;
  for (size_t i = 0; i < fs.palmFeet.size(); ++i) {
    const Vec3 q = fs.palmFeet[i], d = fp::drum(int(i));
    footErr = std::max(footErr, length(q - d));
    const Instance* l0 = nullptr;
    for (const auto& g : gained) if (g.nearD == 0 && g.farD == 52 && length(g.p - q) < 1e-4f) l0 = &g;
    check(l0 != nullptr, "palm LOD0", double(i));
    if (!l0) continue;
    Vec3 lo, hi; Geo::bounds(planted.meshes[l0->mesh], lo, hi);
    tipErr = std::max(tipErr, std::fabs(q.y + hi.y * l0->scale.y - fp::kPalms[i].peak));
  }
  check(footErr < 1e-4f, "palm feet off the drums", footErr);
  check(tipErr < .05f, "palm tips", tipErr);
  // ---- collars: 10 pieces a drum, outer face within the hedge radius, top at the hedge height
  float rMax = 0, rMin = 1e9f, topMax = 0;
  size_t pieces = 0;
  for (const auto& g : gained) {
    if (g.nearD != 0 || g.farD != 46) continue;
    ++pieces;
    int best = 0; for (int i = 1; i < 4; ++i) if (length(g.p - fp::drum(i)) < length(g.p - fp::drum(best))) best = i;
    const Vec3 d = fp::drum(best);
    for (const Vertex& v : planted.meshes[g.mesh].v) {
      const Vec3 w = place(g, v.p); const float r = std::hypot(w.x - d.x, w.z - d.z);
      rMax = std::max(rMax, r); rMin = std::min(rMin, r); topMax = std::max(topMax, w.y);
    }
  }
  check(pieces == 4 * size_t(fp::kCollarPieces), "collar pieces", double(pieces));
  check(rMax < fp::kHedgeR + .12f && rMax > fp::kHedgeR - .05f && rMin > 1.3f, "collar radius", rMax, rMin);
  check(std::fabs(topMax - (fp::kDrumTop + fp::kHedgeH)) < .03f, "collar top", topMax);
  // ---- topiary: on the plinths, 2.25 m across, 2.55 m above the soil
  float dErr = 0, hErr = 0;
  for (size_t i = 0; i < fs.topiaryFeet.size(); ++i) {
    const Vec3 q = fs.topiaryFeet[i];
    check(length(q - fp::planter(int(i))) < 1e-4f, "topiary foot", double(i));
    for (const auto& g : gained) if (g.nearD == 0 && g.farD == 40 && length(g.p - q) < 1e-4f) {
      Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
      for (const Vertex& v : planted.meshes[g.mesh].v) { const Vec3 w = place(g, v.p); lo = {std::min(lo.x, w.x), std::min(lo.y, w.y), std::min(lo.z, w.z)}; hi = {std::max(hi.x, w.x), std::max(hi.y, w.y), std::max(hi.z, w.z)}; }
      dErr = std::max(dErr, std::fabs(std::max(hi.x - lo.x, hi.z - lo.z) - fp::kBallD));
      hErr = std::max(hErr, std::fabs(hi.y - q.y - fp::kBallH));
    }
  }
  check(fs.topiary == 4, "topiary", double(fs.topiary));
  check(dErr < .35f && hErr < .03f, "topiary size", dErr, hErr);

  std::printf("FashtPalms: registration refused %d/%d perturbations; removed %zu generic instances (%zu palms, %zu trees, %zu low), %zu stems; kept %zu lamps\n",
              refused, tried, fs.removedInstances, fs.removedPalms, fs.removedTrees, fs.removedLow, fs.removedSolids, fs.keptLamps);
  std::printf("added %zu instances: %zu dates, %zu collar pieces, %zu topiary; Landscape %zu -> %zu instances, meshes %zu unchanged\n",
              fs.addedInstances, fs.palms, fs.collarPieces, fs.topiary, st0.instances, st.instances, st.meshes);
  std::printf("palm tip err %.3f m, collar r %.2f..%.2f top %.2f, topiary span err %.2f height err %.3f\n", tipErr, rMin, rMax, topMax, dErr, hErr);
  if (fails) { std::fprintf(stderr, "%d failures\n", fails); return 1; }
  std::puts("FashtPalms OK");
  return 0;
}
