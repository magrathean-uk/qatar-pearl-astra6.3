// Pool site in park 1033522181 (docs/PoolClear.md). Builds the Landscape layer on the shipped map and on a
// control map with one pool site control shifted 2 cm (registration fails closed), then checks that no generic kit
// footprint, LOD companion, solid or far crown is left within the outer ring + 0.35 m, that members moved out from
// the fence stand on open ground with their solids, that the Boulevard sightline to the front fence gains nothing,
// and that nothing else changed (ParkDates, EastDates and everything outside the site). Portable C++23, Linux lane.
#include "PoolClear.hpp"
#include "ParkDates.hpp"
#include "EastDates.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <vector>

namespace {
using namespace pearl;
namespace pc = poolclear;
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
bool chunk(const Instance& o) { return o.nearD == 640 && o.farD == 6500; }
}  // namespace

int main(int argc, char** argv) {
  const std::string path = argc > 1 ? argv[1] : "assets/pearl.map";
  MapData map = loadMap(path);
  check(poolsite::valid(map), "pool site controls on the shipped map");
  if (!poolsite::valid(map)) return 1;

  // ---- fail closed: every control moved 2 cm refuses the map; the build control shifts the back footway only
  for (const auto& ctl : poolsite::controls) {
    MapData m = map;
    for (Way& w : m.ways) if (w.id == ctl.id && w.pts.size() > 1) w.pts[1].x += .02f;
    check(!poolsite::valid(m), "shifted control must fail", double(ctl.id));
  }
  // Build control: one footway control node nudged across its centimetre fingerprint boundary by the smallest
  // amount (5 mm on the shipped map), so registration fails while generic placement sees the same map.
  MapData ctl = map;
  {
    Way* best = nullptr; size_t node = 0; bool onX = true; float delta = 1e9f;
    for (Way& w : ctl.ways) {
      bool path = false;
      for (const auto& c : poolsite::controls) path |= w.id == c.id && c.kind == "path" && w.get("pearl") == c.kind;
      if (!path) continue;
      for (size_t i = 0; i < w.pts.size(); ++i) for (bool x : {true, false}) {
        const float v = x ? w.pts[i].x : w.pts[i].z;
        const float r = float(std::lround(v * 100)) / 100;   // fingerprint cell centre; crossing needs |v - r| past 0.005
        const float to = v >= r ? r + .00502f : r - .00502f;
        if (std::fabs(to - v) < std::fabs(delta)) { best = &w; node = i; onX = x; delta = to - v; }
      }
    }
    if (best) (onX ? best->pts[node].x : best->pts[node].z) += delta;
    std::printf("control: way %lld node %zu %s nudged %+.5f m\n", best ? (long long)best->id : 0LL, node, onX ? "x" : "z", delta);
  }
  check(!poolsite::valid(ctl) && parkdates::present(ctl), "control map");

  Scene before; buildLandscape(before, ctl);
  const LandscapeStats st0 = landscapeStats();
  const std::vector<LandscapeSolid> solids0 = landscapeSolids();
  const parkdates::Stats pd0 = parkdates::stats();
  const eastdates::Stats ed0 = eastdates::stats();
  check(!pc::stats().registered, "control map cleared the site");

  Scene after; buildLandscape(after, map);
  const LandscapeStats st = landscapeStats();
  const std::vector<LandscapeSolid> solids = landscapeSolids();
  const pc::Stats ps = pc::stats();
  const parkdates::Stats pd1 = parkdates::stats();
  const eastdates::Stats ed1 = eastdates::stats();
  check(ps.registered, "shipped map cleared nothing");

  // ---- neighbours untouched: ParkDates (dates, moved standards) and EastDates
  check(pd0.palms == pd1.palms && pd1.palms == 7 && pd0.feet.size() == pd1.feet.size() && pd0.removedInstances == pd1.removedInstances &&
        pd0.movedLamps == pd1.movedLamps, "ParkDates changed", double(pd1.palms));
  for (size_t i = 0; i < pd0.feet.size() && i < pd1.feet.size(); ++i) check(flat(pd0.feet[i], pd1.feet[i]) < 1e-6f, "ParkDates foot moved", double(i));
  check(ed0.palms == ed1.palms && ed0.lamps == ed1.lamps && ed0.removedInstances == ed1.removedInstances, "EastDates changed");

  // ---- meshes: same set and ids; only far skyline cells lose or shift crown blocks
  check(after.meshes.size() == before.meshes.size() && st.meshes == st0.meshes, "mesh count changed");
  std::set<uint32_t> chunkIds; for (const auto& o : before.objects) if (chunk(o)) chunkIds.insert(o.mesh);
  size_t changedCells = 0, otherChanged = 0;
  for (size_t i = 0; i < after.meshes.size() && i < before.meshes.size(); ++i) {
    const Mesh &a = after.meshes[i], &b = before.meshes[i];
    const bool eq = a.v.size() == b.v.size() && a.i == b.i && !std::memcmp(a.v.data(), b.v.data(), a.v.size() * sizeof(Vertex));
    if (eq) continue;
    if (chunkIds.count(uint32_t(i))) { ++changedCells; check(!a.i.empty() && a.v.size() <= b.v.size(), "skyline cell emptied or grown", double(i)); }
    else ++otherChanged;
  }
  check(otherChanged == 0, "non-skyline mesh changed", double(otherChanged));
  check(st.meshBytes <= st0.meshBytes && st.meshBytes < 35u * 1048576u, "mesh byte cap", double(st.meshBytes), double(st0.meshBytes));
  check(st.instances == after.objects.size() && st.instances < 64700, "instance cap", double(st.instances));
  check(ps.chunkMissed == 0, "far crown not found", double(ps.chunkMissed));
  check(ps.chunkRemoved + ps.chunkKept == ps.removedTrees + ps.removedPalms, "far crowns removed", double(ps.chunkRemoved), double(ps.removedTrees + ps.removedPalms));

  // ---- layer counters follow the instances
  check(st0.trees - st.trees == ps.removedTrees && st0.palms - st.palms == ps.removedPalms && st0.lamps - st.lamps == ps.removedLamps &&
        st0.benches - st.benches == ps.removedBenches &&
        (st0.hedgeRuns + st0.shrubs + st0.beds + st0.tufts) - (st.hedgeRuns + st.shrubs + st.beds + st.tufts) == ps.removedLow, "layer counters");

  // ---- the touched set: rooted within 3 m of the ring (largest reach and hedge half-length inside that) or a new foot
  auto touched = [&](Vec3 p) {
    if (pc::ring(p) > -3.f) return true;
    for (Vec3 q : ps.movedTo) if (flat(p, q) < 1e-3f) return true;
    return false;
  };
  std::vector<Instance> outA, outB, inA, inB;
  for (const auto& o : before.objects) (touched(o.p) ? inB : outB).push_back(o);
  for (const auto& o : after.objects) (touched(o.p) ? inA : outA).push_back(o);
  check(outA.size() == outB.size() && std::equal(outA.begin(), outA.end(), outB.begin(), same), "placement outside the site changed",
        double(outA.size()), double(outB.size()));
  std::sort(inA.begin(), inA.end(), less); std::sort(inB.begin(), inB.end(), less);
  std::vector<Instance> lost, gained;
  std::set_difference(inB.begin(), inB.end(), inA.begin(), inA.end(), std::back_inserter(lost), less);
  std::set_difference(inA.begin(), inA.end(), inB.begin(), inB.end(), std::back_inserter(gained), less);
  check(lost.size() == ps.removedInstances + ps.movedInstances && gained.size() == ps.movedInstances, "touched diff is not ours",
        double(lost.size()), double(gained.size()));
  check(st0.instances - st.instances == ps.removedInstances, "instance ledger", double(st0.instances - st.instances));

  // ---- nothing generic left: no mesh seen leaving is rooted in the ring; every LOD of a cleared foot went with it
  std::set<uint32_t> kitMeshes; for (const auto& o : lost) kitMeshes.insert(o.mesh);
  size_t leftovers = 0, keptInRing = 0;
  for (const auto& o : after.objects) {
    if (chunk(o) || pc::ring(o.p) <= -.13f) continue;
    ++keptInRing;
    if (kitMeshes.count(o.mesh)) { ++leftovers; std::fprintf(stderr, "  left mesh %u at (%.2f, %.2f) ring %+.2f\n", o.mesh, o.p.x, o.p.z, pc::ring(o.p)); }
  }
  check(leftovers == 0, "generic kit left at the ring", double(leftovers));
  std::map<std::pair<float, float>, int> lostAt, keptAt;
  for (const auto& o : lost) lostAt[{o.p.x, o.p.z}]++;
  for (const auto& o : after.objects) if (lostAt.count({o.p.x, o.p.z})) keptAt[{o.p.x, o.p.z}]++;
  size_t orphans = 0; for (const auto& kv : keptAt) orphans += size_t(kv.second);
  check(orphans == 0, "LOD companion left at a cleared foot", double(orphans));
  for (size_t i = 0; i < ps.movedTo.size(); ++i) {
    size_t from = 0, to = 0;
    for (const auto& o : lost) from += flat(o.p, ps.movedFrom[i]) < 1e-4f;
    for (const auto& o : gained) to += flat(o.p, ps.movedTo[i]) < 1e-4f;
    check(from == to && to >= 2, "moved member LODs", double(from), double(to));
  }

  // ---- solids: none touching the ring; moved stems carry theirs; none at a cleared foot; ledger; elsewhere unchanged
  size_t solInRing = 0;
  for (const auto& s : solids) if (pc::ring(s.p) > -s.radius) { ++solInRing; std::fprintf(stderr, "  solid kind %d at (%.2f, %.2f)\n", int(s.kind), s.p.x, s.p.z); }
  check(solInRing == 0, "solid at the ring", double(solInRing));
  for (Vec3 g : ps.cleared) { size_t n = 0; for (const auto& s : solids) n += flat(s.p, g) < 1e-3f; check(n == 0, "solid remnant of a cleared stem", g.x, g.z); }
  for (size_t i = 0; i < ps.movedTo.size(); ++i) {
    size_t at = 0, from = 0;
    for (const auto& s : solids) { at += flat(s.p, ps.movedTo[i]) < 1e-3f; from += flat(s.p, ps.movedFrom[i]) < 1e-3f; }
    check(at == 1 && from == 0, "moved member solid", double(at), double(from));
  }
  check(solids.size() + ps.removedSolids == solids0.size(), "solid ledger", double(solids.size()), double(solids0.size()));
  size_t solOutA = 0, solOutB = 0;
  for (const auto& s : solids0) solOutB += !touched(s.p);
  for (const auto& s : solids) solOutA += !touched(s.p);
  check(solOutA == solOutB, "solids elsewhere changed", double(solOutA), double(solOutB));
  size_t overlaps = 0;
  for (size_t a = 0; a < solids.size(); ++a) if (pc::ring(solids[a].p) > -12.f)
    for (size_t b = 0; b < solids.size(); ++b) if (b != a && solids[a].kind != LandscapeSolidKind::Bench && solids[b].kind != LandscapeSolidKind::Bench &&
        flat(solids[a].p, solids[b].p) < solids[a].radius + solids[b].radius && (pc::ring(solids[b].p) > -12.f && b > a)) ++overlaps;
  check(overlaps == 0, "overlapping solids round the site", double(overlaps));

  // ---- moved feet: out of the ring with their reach, off the front, clear of mapped paths
  std::vector<const Way*> paths;
  for (const Way& w : map.ways) { const std::string h = w.get("highway"); if (h == "footway" || h == "path" || h == "pedestrian" || h == "cycleway") paths.push_back(&w); }
  float minPath = 1e9f;
  for (size_t i = 0; i < ps.movedTo.size(); ++i) {
    const Vec3 q = ps.movedTo[i];
    check(!pc::touches(q, ps.reach[i]), "moved member still reaches the fence", double(i), double(pc::ring(q)));
    check(poolsite::local(q).z >= pc::kFrontV, "moved into the Boulevard sightline", double(i));
    for (const Way* w : paths) for (size_t k = 1; k < w->pts.size(); ++k) minPath = std::min(minPath, segDist(q, w->pts[k - 1], w->pts[k]));
  }
  check(ps.movedTo.empty() || minPath > .6f, "moved member on a path", minPath);

  // ---- Boulevard sightline: u -64..30 between the road (v -33) and the front fence (v -12) gains nothing
  auto corridor = [](Vec3 p) { const Vec3 q = poolsite::local(p); return q.x >= -64 && q.x <= 30 && q.z >= poolsite::roadV && q.z <= pc::kFrontV; };
  size_t sightB = 0, sightA = 0;
  for (const auto& o : before.objects) sightB += !chunk(o) && corridor(o.p);
  for (const auto& o : after.objects) sightA += !chunk(o) && corridor(o.p);
  size_t sightGained = 0; for (const auto& o : gained) sightGained += corridor(o.p);
  check(sightGained == 0 && sightA <= sightB, "Boulevard sightline gained objects", double(sightA), double(sightB));

  std::printf("PoolClear: removed %zu instances (%zu trees, %zu palms, %zu standards, %zu low, %zu benches) and %zu solids; %zu culled outside the rim; moved %zu (%zu instances)\n",
              ps.removedInstances, ps.removedTrees, ps.removedPalms, ps.removedLamps, ps.removedLow, ps.removedBenches, ps.removedSolids,
              ps.culledOutside, ps.moved, ps.movedInstances);
  std::printf("far crowns removed %zu, moved %zu, kept %zu, missed %zu; skyline cells changed %zu\n", ps.chunkRemoved, ps.chunkMoved, ps.chunkKept, ps.chunkMissed, changedCells);
  std::printf("Landscape %zu -> %zu instances (cap <64700); meshes %zu, bytes %zu -> %zu (cap %u); solids %zu -> %zu\n",
              st0.instances, st.instances, st.meshes, st0.meshBytes, st.meshBytes, 35u * 1048576u, solids0.size(), solids.size());
  std::printf("sightline u -64..30 v -33..-12: %zu -> %zu instances; other instances within 0.13 m of the ring %zu; moved feet to path >= %.2f m\n",
              sightB, sightA, keptInRing, ps.movedTo.empty() ? 0.f : minPath);
  for (size_t i = 0; i < ps.movedTo.size(); ++i) {
    const Vec3 a = poolsite::local(ps.movedFrom[i]), b = poolsite::local(ps.movedTo[i]);
    std::printf("  moved u %+.2f v %+.2f -> u %+.2f v %+.2f (reach %.2f)\n", a.x, a.z, b.x, b.z, ps.reach[i]);
  }
  for (Vec3 g : ps.cleared) { const Vec3 q = poolsite::local(g); std::printf("  cleared u %+.2f v %+.2f ring %+.2f\n", q.x, q.z, pc::ring(g)); }
  for (int why : ps.cullWhy) std::printf("  culled outside the rim, no open foot (mask %d)\n", why);
  if (fails) { std::fprintf(stderr, "%d failures\n", fails); return 1; }
  std::puts("PoolClear OK");
  return 0;
}
