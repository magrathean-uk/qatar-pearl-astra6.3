// Street 100 park edge after the Viva Bahriya water garden (docs/ParkDates.md). Builds the Landscape layer on the
// shipped map and on a control map whose registration fails, then checks that the new paving clearance holds no
// generic kit planting, standard or solid, that moved standards stand on open ground with their solids, that the
// surveyed dates stand on the lawn clear of paths, standards and trunks, and that nothing else changed (EastDates
// and VivaPalms included). Portable C++20, Linux test lane.
#include "ParkDates.hpp"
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
namespace pd = parkdates;
int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s (%.3f, %.3f)\n", what, a, b);
  ++fails;
}
bool same(const Instance& a, const Instance& b) { return !std::memcmp(&a, &b, sizeof a); }
bool less(const Instance& a, const Instance& b) { return std::memcmp(&a, &b, sizeof a) < 0; }
float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
float segDist(Vec3 p, Vec3 a, Vec3 b) {
  const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
  const float t = l2 > 1e-9f ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / l2, 0.f, 1.f) : 0.f;
  return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t);
}
}  // namespace

int main(int argc, char** argv) {
  const std::string path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  check(pd::present(map), "registration on the shipped map");
  if (!pd::present(map)) {
    for (const Way& w : map.ways) if (w.id == pd::kRoad || w.id == pd::kPark)
      std::fprintf(stderr, "  way %lld n %zu shape %08x\n", (long long)w.id, w.pts.size(), pd::shape(w));
    return 1;
  }
  const pd::Frame f = pd::frame(map);

  // ---- guards: a moved node on the leg or the park, or a changed leg tag, must refuse the map
  for (int64_t id : {pd::kRoad, pd::kPark}) {
    MapData m = map;
    for (Way& w : m.ways) if (w.id == id) w.pts[2].x += .02f;
    check(!pd::present(m), "moved node must fail registration", double(id));
  }
  MapData ctl = map;
  for (Way& w : ctl.ways) if (w.id == pd::kRoad) w.tags["alt_name:en"] = "Street 1000";
  check(!pd::present(ctl), "control must fail registration");

  Scene before; buildLandscape(before, ctl);
  const LandscapeStats st0 = landscapeStats();
  const std::vector<LandscapeSolid> solids0 = landscapeSolids();
  const eastdates::Stats ed0 = eastdates::stats();
  const vivapalms::Stats vp0 = vivapalms::stats();
  check(!pd::stats().registered, "control placed dates");

  Scene planted; buildLandscape(planted, map);
  const LandscapeStats st = landscapeStats();
  const std::vector<LandscapeSolid> solids = landscapeSolids();
  const pd::Stats ps = pd::stats();
  const eastdates::Stats ed1 = eastdates::stats();
  const vivapalms::Stats vp1 = vivapalms::stats();
  check(ps.registered, "shipped map placed nothing");

  // ---- budgets: no new or changed mesh, 35 MiB mesh cap, instance cap
  check(st.meshBytes == st0.meshBytes && st.meshes == st0.meshes && planted.meshes.size() == before.meshes.size(), "mesh set changed");
  for (size_t i = 0; i < planted.meshes.size() && i < before.meshes.size(); ++i)
    if (planted.meshes[i].v.size() != before.meshes[i].v.size() || planted.meshes[i].i != before.meshes[i].i) { check(false, "mesh differs", double(i)); break; }
  check(st.meshBytes < 35u * 1048576u, "mesh byte cap", double(st.meshBytes));
  check(ps.addedInstances <= 21, "new instances", double(ps.addedInstances));
  check(st.instances < 64700 && st.instances == planted.objects.size(), "instance cap", double(st.instances));
  check(ed0.palms == ed1.palms && ed0.lamps == ed1.lamps && ed0.removedInstances == ed1.removedInstances &&
        ed0.addedInstances == ed1.addedInstances && ed1.palms == 47 && ed1.lamps == 21, "EastDates rows changed");
  check(vp0.palms == vp1.palms && vp1.palms == 8 && vp0.removedInstances == vp1.removedInstances, "VivaPalms changed");

  // ---- the touched set: rooted in the clearance (with a 1 m skirt), a date foot or a moved standard's new foot
  auto touched = [&](Vec3 p) {
    if (f.clearance(p, 1.f)) return true;
    for (Vec3 q : ps.feet) if (flat(p, q) < 1e-3f) return true;
    for (Vec3 q : ps.lampTo) if (flat(p, q) < 1e-3f) return true;
    return false;
  };
  std::vector<Instance> outA, outB, inA, inB;
  for (const auto& o : before.objects) (touched(o.p) ? inB : outB).push_back(o);
  for (const auto& o : planted.objects) (touched(o.p) ? inA : outA).push_back(o);
  check(outA.size() == outB.size() && std::equal(outA.begin(), outA.end(), outB.begin(), same), "placement elsewhere changed",
        double(outA.size()), double(outB.size()));
  std::sort(inA.begin(), inA.end(), less); std::sort(inB.begin(), inB.end(), less);
  std::vector<Instance> lost, gained;
  std::set_difference(inB.begin(), inB.end(), inA.begin(), inA.end(), std::back_inserter(lost), less);
  std::set_difference(inA.begin(), inA.end(), inB.begin(), inB.end(), std::back_inserter(gained), less);
  check(lost.size() == ps.removedInstances + ps.movedInstances && gained.size() == ps.addedInstances + ps.movedInstances,
        "touched diff is not ours", double(lost.size()), double(gained.size()));
  // no mesh seen leaving the clearance is still rooted in it (generic kit gone at every LOD)
  std::set<uint32_t> kitMeshes; for (const auto& o : lost) kitMeshes.insert(o.mesh);
  size_t leftovers = 0, keptInClear = 0;
  for (const auto& o : planted.objects) if (f.clearance(o.p)) {
    ++keptInClear;
    if (kitMeshes.count(o.mesh)) { ++leftovers; std::fprintf(stderr, "  left mesh %u at (%.2f, %.2f)\n", o.mesh, o.p.x, o.p.z); }
  }
  check(leftovers == 0, "generic kit left in the clearance", double(leftovers));

  // ---- solids: none in the clearance but benches; moved standards carry theirs; nothing left at a cleared foot
  size_t solInClear = 0;
  for (const auto& s : solids) if (s.kind != LandscapeSolidKind::Bench && f.clearance(s.p, s.radius)) {
    ++solInClear; std::fprintf(stderr, "  solid kind %d at (%.2f, %.2f)\n", int(s.kind), s.p.x, s.p.z);
  }
  check(solInClear == 0, "solid in the clearance", double(solInClear));
  for (size_t i = 0; i < ps.lampTo.size(); ++i) {
    size_t at = 0, from = 0;
    for (const auto& s : solids) { at += s.kind == LandscapeSolidKind::Lamp && flat(s.p, ps.lampTo[i]) < 1e-3f; from += flat(s.p, ps.lampFrom[i]) < 1e-3f; }
    check(at == 1 && from == 0, "moved standard solid", double(at), double(from));
    check(!f.clearance(ps.lampTo[i], .22f), "moved standard still in the clearance", double(i));
  }
  for (Vec3 g : ps.cleared) { size_t n = 0; for (const auto& s : solids) n += flat(s.p, g) < 1e-3f; check(n == 0, "solid remnant of a cleared stem", g.x, g.z); }
  size_t solOutA = 0, solOutB = 0;
  for (const auto& s : solids0) solOutB += !touched(s.p);
  for (const auto& s : solids) solOutA += !touched(s.p);
  check(solOutA == solOutB, "solids elsewhere changed", double(solOutA), double(solOutB));
  check(solids.size() + ps.removedSolids == solids0.size() + ps.palms, "solid ledger", double(solids.size()), double(solids0.size()));

  // ---- dates: feet, clearance, paths, trunks, tips, stems
  check(ps.palms + ps.vetoed.size() == 7 && ps.palms >= 5, "dates placed", double(ps.palms), double(ps.vetoed.size()));
  for (int i : ps.vetoed) std::fprintf(stderr, "  vetoed s %.1f\n", pd::kPalms[i].s);
  std::vector<const Way*> paths;
  for (const Way& w : map.ways) { const std::string h = w.get("highway"); if (h == "footway" || h == "path" || h == "pedestrian" || h == "cycleway") paths.push_back(&w); }
  TerrainField ground(map);
  float worstFoot = -1e9f, minSeat = 1e9f, hMin = 1e9f, hMax = -1e9f, minPath = 1e9f, minTrunk = 1e9f, minBack = 1e9f;
  std::set<float> yaws; std::set<uint32_t> stocks;
  size_t vi = 0, fi = 0;
  for (size_t i = 0; i < 7; ++i) {
    if (vi < ps.vetoed.size() && ps.vetoed[vi] == int(i)) { ++vi; continue; }
    const auto& t = pd::kPalms[i]; const Vec3 q = ps.feet[fi]; const float sy = ps.scaleY[fi]; ++fi;
    check(flat(q, f.at(t.s, t.d)) < .01f, "date off its survey", t.s);
    float s, d; f.local(q, s, d);
    check(!pd::inClearance(s, d, .4f), "date in the paving clearance", t.s, d);
    minBack = std::min(minBack, d - pd::outer(s) - pd::kMargin);
    for (const Way* w : paths) for (size_t k = 1; k < w->pts.size(); ++k) minPath = std::min(minPath, segDist(q, w->pts[k - 1], w->pts[k]));
    for (const auto& o : solids) if (flat(o.p, q) > 1e-3f) minTrunk = std::min(minTrunk, flat(o.p, q) - o.radius);
    const Instance* l0 = nullptr;
    for (const auto& g : gained) if (g.nearD == 0 && g.farD == 52 && flat(g.p, q) < 1e-4f) l0 = &g;
    check(l0 != nullptr, "date LOD0 instance", t.s);
    if (!l0) continue;
    size_t lods = 0; for (const auto& g : gained) lods += flat(g.p, q) < 1e-4f;
    check(lods == 3, "date LOD mates", t.s, double(lods));
    yaws.insert(l0->yaw); stocks.insert(l0->mesh);
    Vec3 lo, hi; Geo::bounds(planted.meshes[l0->mesh], lo, hi);
    const float top = q.y + hi.y * sy, foot = q.y + lo.y * sy, g = ground.height(q.x, q.z);
    hMin = std::min(hMin, top); hMax = std::max(hMax, top);
    check(std::fabs(top - t.peak) < .05f, "crown tip height", t.s, top);
    check(foot <= g + .01f, "date stem floats", t.s, foot - g);
    check(q.y >= g - .3f, "date seat buried", t.s, q.y - g);
    worstFoot = std::max(worstFoot, foot - g); minSeat = std::min(minSeat, q.y - g);
  }
  check(minPath > 1.0f, "date on a path", minPath);
  check(minTrunk > 1.0f, "date against a trunk or standard", minTrunk);
  check(stocks.size() >= 2 && yaws.size() >= 5, "variants", double(stocks.size()), double(yaws.size()));
  // trunks never overlap anywhere on the stretch (old and new)
  size_t overlaps = 0;
  for (size_t a = 0; a < solids.size(); ++a) {
    float s, d; if (!f.local(solids[a].p, s, d) || d < 0 || s < pd::kStart - 20 || s > pd::kEnd + 20) continue;
    for (size_t b = a + 1; b < solids.size(); ++b)
      if (solids[a].kind != LandscapeSolidKind::Bench && solids[b].kind != LandscapeSolidKind::Bench &&
          flat(solids[a].p, solids[b].p) < solids[a].radius + solids[b].radius) ++overlaps;
  }
  check(overlaps == 0, "overlapping trunks", double(overlaps));

  std::printf("ParkDates: %zu dates (%zu vetoed), removed %zu generic instances (%zu palms, %zu trees, %zu standards, %zu low) and %zu solids, moved %zu standards (%zu instances), added %zu\n",
              ps.palms, ps.vetoed.size(), ps.removedInstances, ps.removedPalms, ps.removedTrees, ps.removedLamps, ps.removedLow,
              ps.removedSolids, ps.movedLamps, ps.movedInstances, ps.addedInstances);
  std::printf("Landscape %zu -> %zu instances (cap <64700), meshes %zu bytes %zu unchanged (cap %u); other instances left in clearance %zu\n",
              st0.instances, st.instances, st.meshes, st.meshBytes, 35u * 1048576u, keptInClear);
  std::printf("tips %.2f..%.2f m, stem foot vs ground max %+.3f m, seat vs ground min %+.3f m, path >= %.2f m, trunk/standard >= %.2f m, behind clearance >= %.2f m, stocks %zu, yaws %zu\n",
              hMin, hMax, worstFoot, minSeat, minPath, minTrunk, minBack, stocks.size(), yaws.size());
  for (size_t i = 0; i < ps.feet.size(); ++i) {
    float s, d; f.local(ps.feet[i], s, d);
    std::printf("  date s %.1f d %+.2f (%.2f, %.2f) sy %.2f\n", s, d, ps.feet[i].x, ps.feet[i].z, ps.scaleY[i]);
  }
  for (size_t i = 0; i < ps.lampTo.size(); ++i) {
    float s0, d0, s1, d1; f.local(ps.lampFrom[i], s0, d0); f.local(ps.lampTo[i], s1, d1);
    std::printf("  standard s %.1f d %+.2f -> s %.1f d %+.2f\n", s0, d0, s1, d1);
  }
  for (Vec3 g : ps.cleared) { float s, d; f.local(g, s, d); std::printf("  cleared stem s %.1f d %+.2f\n", s, d); }
  for (int why : ps.lampWhy) std::printf("  culled standard, no open foot behind (mask %d)\n", why);
  if (fails) { std::fprintf(stderr, "%d failures\n", fails); return 1; }
  std::puts("ParkDates OK");
  return 0;
}
