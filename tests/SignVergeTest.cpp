// Pearl Boulevard right verge on the Floresta approach (docs/SignVerge.md). Fail-closed registration of the road, its
// continuation and the park path, then the Landscape layer on the shipped map against a control whose registration
// fails: exact preservation outside the reach, independent removal counts, clearance on the placed mesh geometry,
// standards kept and moved with their solids, every plant and lamp solid matched in the window.
#include "SignVerge.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {
using namespace pearl;
namespace sv = signverge;
int fails = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
  if (ok) return;
  std::fprintf(stderr, "FAIL %s (%.3f, %.3f)\n", what, a, b);
  ++fails;
}
Vec3 world(const Instance& o, Vec3 v) {
  const float c = std::cos(o.yaw), s = std::sin(o.yaw), x = v.x * o.scale.x, z = v.z * o.scale.z;
  return {o.p.x + x * c - z * s, o.p.y + v.y * o.scale.y, o.p.z + x * s + z * c};
}
bool same(const Instance& a, const Instance& b) { return !std::memcmp(&a, &b, sizeof a); }
bool sameSolid(const LandscapeSolid& a, const LandscapeSolid& b) { return a.p.x == b.p.x && a.p.y == b.p.y && a.p.z == b.p.z && a.radius == b.radius && a.kind == b.kind; }
bool foot(Vec3 a, Vec3 b) { return std::fabs(a.x - b.x) < 1e-3f && std::fabs(a.z - b.z) < 1e-3f; }
Way* find(MapData& m, int k) {
  for (Way& w : m.ways) if (w.id == sv::kGuards[k].id) return &w;
  return nullptr;
}
enum Cls { None, CPalm, CTree, CLamp, CLow };
}  // namespace

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const sv::Frame f = sv::frame(map);
  check(f.ok, "registration on the shipped map");
  if (!f.ok) { std::fprintf(stderr, "1 failure\n"); return 1; }
  for (int k = 0; k < 3; ++k) {
    const Way& w = *find(const_cast<MapData&>(map), k);
    std::printf("way %lld n %zu shape %08x tags %08x\n", (long long)w.id, w.pts.size(), sv::shapeHash(w), sv::tagHash(w));
  }

  // ---- registration negatives: every perturbation of any of the three ways fails closed
  int refused = 0, tried = 0;
  for (int k = 0; k < 3; ++k)
    for (int t = 0; t < 12; ++t) {
      MapData m = map; Way* w = find(m, k);
      switch (t) {
        case 0: w->pts[2].x += .01f; break;                                    // one centimetre
        case 1: w->pts[3].z -= .02f; break;
        case 2: std::reverse(w->pts.begin(), w->pts.end()); break;
        case 3: w->pts.pop_back(); break;
        case 4: m.ways.push_back(*w); break;                                   // duplicate
        case 5: std::erase_if(m.ways, [&](const Way& x) { return x.id == sv::kGuards[k].id; }); break;
        case 6: w->tags["pearl:width"] = "7.0"; break;                         // tag changed
        case 7: w->tags["note"] = "x"; break;                                  // tag added
        case 8: w->closed = true; break;
        case 9: for (Vec3& p : w->pts) p.x += 3.f; break;                      // whole shape shifted
        case 10: w->pts[1].y = .5f; break;
        case 11: w->tags.erase("pearl"); break;
      }
      ++tried; refused += !sv::present(m);
    }
  check(refused == tried, "perturbed registration accepted", refused, tried);

  // ---- zone geometry on the frame: walk, band, bend lane on the path, lane past the arch, fringe
  float li = 0, lo = 0;
  check(f.lane(2717.6f, li, lo) && li >= sv::kSignClear - .01f && lo <= 18.11f, "lane past the arch", li, lo);
  check(f.lane(2690.f, li, lo) && std::fabs(li - sv::kBedIn) < .01f && std::fabs(lo - sv::kBedOut) < .01f, "lane leaves the band", li, lo);
  check(!f.lane(2731.f, li, lo), "lane past its end");

  MapData ctl = map; find(ctl, 2)->tags["note"] = "control";   // a tag no other layer reads: only this pass changes
  Scene before; buildLandscape(before, ctl);
  const std::vector<LandscapeSolid> solids0 = landscapeSolids();
  check(!sv::stats().registered && sv::stats().removedInstances == 0, "control placed");
  Scene planted; buildLandscape(planted, map);
  const std::vector<LandscapeSolid> solids = landscapeSolids();
  const sv::Stats st = sv::stats();
  check(st.registered, "shipped map placed nothing");
  check(planted.meshes.size() == before.meshes.size(), "mesh set changed");

  std::vector<int> cls(planted.meshes.size(), None), lod0(planted.meshes.size(), 0);
  const std::vector<uint32_t>* ids[4] = {&st.palmMesh, &st.treeMesh, &st.lampMesh, &st.lowMesh};
  for (int c = 0; c < 4; ++c) for (uint32_t id : *ids[c]) cls[id] = c + 1;
  for (const auto& o : before.objects) if (cls[o.mesh] != None && o.nearD == 0) lod0[o.mesh] = 1;
  const bool dump = std::getenv("SIGNVERGE_DUMP");

  // ---- independent expectation on the control scene, then a lockstep walk: everything else identical, in order;
  // standards that moved are set aside on both sides and paired by their recorded feet
  auto at = [](const std::vector<Vec3>& v, Vec3 p) { for (size_t m = 0; m < v.size(); ++m) if (foot(v[m], p)) return int(m); return -1; };
  size_t expRemoved = 0, expPalms = 0, expTrees = 0, expLow = 0, laneLamps = 0, j = 0, mismatch = 0, paired = 0;
  std::vector<Instance> mvB, mvA;
  auto skipMoved = [&] { while (j < planted.objects.size() && cls[planted.objects[j].mesh] == CLamp && at(st.lampTo, planted.objects[j].p) >= 0) mvA.push_back(planted.objects[j++]); };
  for (const Instance& o : before.objects) {
    const int c = cls[o.mesh];
    float s = 0, d = 0;
    if (dump && c != None && f.local(o.p, s, d) && s > 2600 && s < 2760 && d > -1 && d < 30)
      std::printf("inv cls %d lod0 %d s %.1f d %.2f y %.2f sy %.2f mesh %u\n", c, lod0[o.mesh], s, d, o.p.y, o.scale.y, o.mesh);
    const int z = c == None ? 0 : f.zone(o.p, c == CLamp ? .3f : c == CLow ? .6f : .45f);
    if ((c == CPalm && z) || ((c == CTree || c == CLow) && (z & (sv::Walk | sv::Lane)))) {
      ++expRemoved; if (lod0[o.mesh]) { expPalms += c == CPalm; expTrees += c == CTree; expLow += c == CLow; }
      continue;
    }
    laneLamps += c == CLamp && (z & sv::Lane);
    if (c == CLamp && at(st.lampFrom, o.p) >= 0) { mvB.push_back(o); continue; }
    skipMoved();
    if (j >= planted.objects.size()) { ++mismatch; continue; }
    mismatch += !same(planted.objects[j++], o);
  }
  skipMoved();
  mismatch += planted.objects.size() - j;
  for (const Instance& o : mvB) {
    const int m = at(st.lampFrom, o.p);
    for (Instance a : mvA) {
      if (!foot(a.p, st.lampTo[m])) continue;
      float s = 0, d = 0, s2 = 0, d2 = 0; f.local(o.p, s, d); f.local(a.p, s2, d2);
      check(!(f.zone(a.p, .3f) & sv::Lane) && std::fabs(s2 - s) < .05f && a.p.y == o.p.y, "moved standard", s2 - s, d2);
      a.p = o.p; paired += same(a, o);
    }
  }
  check(mismatch == 0, "instance outside the reach changed or reordered", double(mismatch));
  check(expRemoved == st.removedInstances && expPalms == st.removedPalms && expTrees == st.removedTrees && expLow == st.removedLow,
        "removal counts", double(expRemoved), double(st.removedInstances));
  check(laneLamps == st.movedInstances && mvB.size() == laneLamps && mvA.size() == laneLamps && paired == laneLamps && st.lampStuck.empty(),
        "standards in the band or lane all moved", double(laneLamps), double(paired));
  check(planted.objects.size() + st.removedInstances == before.objects.size(), "instance arithmetic");
  check(st.removedPalms > 0, "no invented palm found in the reach");

  // ---- solids: lockstep again; only stems in the reach go, only moved standards' move (paired by feet)
  size_t k = 0, solidMismatch = 0, expSolids = 0, mvSolidB = 0, mvSolidA = 0;
  auto skipMovedSolid = [&] { while (k < solids.size() && solids[k].kind == LandscapeSolidKind::Lamp && at(st.lampTo, solids[k].p) >= 0) ++mvSolidA, ++k; };
  for (const LandscapeSolid& s : solids0) {
    const bool stem = s.kind == LandscapeSolidKind::Trunk || s.kind == LandscapeSolidKind::PalmTrunk;
    if (stem && ((f.zone(s.p, s.radius) & (sv::Walk | sv::Lane)) || at(st.cleared, s.p) >= 0)) { ++expSolids; continue; }
    if (s.kind == LandscapeSolidKind::Lamp && at(st.lampFrom, s.p) >= 0) { ++mvSolidB; continue; }
    skipMovedSolid();
    if (k >= solids.size()) { ++solidMismatch; continue; }
    solidMismatch += !sameSolid(solids[k++], s);
  }
  skipMovedSolid();
  solidMismatch += solids.size() - k;
  check(solidMismatch == 0 && expSolids == st.removedSolids, "solids outside the reach", double(solidMismatch), double(expSolids));
  check(mvSolidA == mvSolidB && mvSolidB == st.movedSolids && st.movedSolids == st.lampFrom.size(), "moved standard solids", double(mvSolidA), double(mvSolidB));

  // ---- clearance on the placed geometry: no kit vertex below 2.4 m on the walk or lane (lamps: lane only),
  // no stem solid on either, no kit palm left in the fringe; every LOD0 plant and lamp matched by its solid
  size_t hits = 0, fringe = 0, unmatched = 0, unmatched0 = 0, real = 0, real0 = 0;
  auto exact = [&](Vec3 p) { return f.zone(p, -sv::kMargin); };
  for (const Instance& o : planted.objects) {
    const int c = cls[o.mesh];
    if (c == None) continue;
    for (const Vertex& v : planted.meshes[o.mesh].v) {
      const Vec3 w = world(o, v.p);
      if (w.y - o.p.y < 2.4f && (exact(w) & (c == CLamp ? sv::Lane : sv::Walk | sv::Lane))) { ++hits; break; }
    }
    fringe += c == CPalm && (exact(o.p) & sv::Fringe);
  }
  for (const LandscapeSolid& s : solids)
    hits += (s.kind == LandscapeSolidKind::Lamp ? f.zone(s.p, s.radius - sv::kMargin) & sv::Lane
                                                : s.kind != LandscapeSolidKind::Bench && (f.zone(s.p, s.radius - sv::kMargin) & (sv::Walk | sv::Lane))) != 0;
  auto match = [&](const Scene& sc, const std::vector<LandscapeSolid>& so, size_t& bad, size_t& trees) {
    for (const Instance& o : sc.objects) {
      float s = 0, d = 0;
      const int c = cls[o.mesh];
      if (c == None || c == CLow || !lod0[o.mesh] || o.nearD != 0 || !f.local(o.p, s, d) || s < 2600 || s > 2760 || d < 0 || d > 30) continue;
      const LandscapeSolidKind want = c == CLamp ? LandscapeSolidKind::Lamp : c == CPalm ? LandscapeSolidKind::PalmTrunk : LandscapeSolidKind::Trunk;
      bad += std::none_of(so.begin(), so.end(), [&](const LandscapeSolid& x) { return x.kind == want && foot(x.p, o.p); });
      trees += c == CTree && !(f.zone(o.p, .45f) & (sv::Walk | sv::Lane));
    }
    for (const LandscapeSolid& x : so) {
      float s = 0, d = 0;
      if (x.kind == LandscapeSolidKind::Bench || !f.local(x.p, s, d) || s < 2600 || s > 2760 || d < 0 || d > 30) continue;
      bad += std::none_of(sc.objects.begin(), sc.objects.end(), [&](const Instance& o) { return cls[o.mesh] != None && cls[o.mesh] != CLow && foot(x.p, o.p); });
    }
  };
  match(planted, solids, unmatched, real);
  match(before, solids0, unmatched0, real0);
  check(hits == 0, "kit geometry or solid on the walk or lane", double(hits));
  check(fringe == 0, "kit palm left in the fringe", double(fringe));
  check(unmatched == 0, "plant or lamp without its solid (or the reverse)", double(unmatched), double(unmatched0));
  check(real == real0, "low tree off the walk lost", double(real), double(real0));

  std::printf("SignVerge: registration refused %d/%d; removed %zu instances (%zu palms, %zu trees, %zu low LOD0), %zu stem solids\n",
              refused, tried, st.removedInstances, st.removedPalms, st.removedTrees, st.removedLow, st.removedSolids);
  std::printf("standards: %zu moved (%zu instances, %zu solids), %zu left; low trees off the walk kept %zu/%zu; control unmatched %zu\n",
              st.lampFrom.size(), st.movedInstances, st.movedSolids, st.lampStuck.size(), real, real0, unmatched0);
  for (Vec3 p : st.lampStuck) {
    float s = 0, d = 0; f.local(p, s, d); f.lane(s, li, lo);
    std::printf("  standard left s %.1f d %.2f lane %.2f..%.2f\n", s, d, li, lo);
  }
  for (size_t m = 0; m < st.lampFrom.size(); ++m) {
    float s, d, s2, d2; f.local(st.lampFrom[m], s, d); f.local(st.lampTo[m], s2, d2);
    std::printf("  standard s %.1f d %.2f -> d %.2f\n", s, d, d2);
  }
  if (fails) { std::fprintf(stderr, "%d failures\n", fails); return 1; }
  std::puts("SignVerge OK");
  return 0;
}
