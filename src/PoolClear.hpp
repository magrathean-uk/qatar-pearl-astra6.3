#pragma once
// Drive 23 outdoor pool and slides behind the green fence, OSM park 1033522181, right of eastbound Pearl
// Boulevard. The generic Landscape pass still plants random park kit (broadleaves, palms, lamp standards,
// hedges, shrubs, beds, tufts and benches) over what is now a 4,158 m2 pool deck. This pass clears every
// generic kit footprint within the outer property ring (poolsite::rim) plus 0.35 m, at every LOD, with its
// Motion solid, its layer counter and its far skyline crown; a trunk or standard rooted just outside whose stem
// (with its lean) would reach through the fence is moved out on open ground or culled. Outer park planting,
// the surveyed ParkDates, EastWalk and every street object stay as built. See docs/PoolClear.md.
// Data half: portable C++20, public to tests. Placement half: only inside src/Landscape.cpp
// (PEARL_POOLCLEAR_PLACE), after parkdates_place::place. No new meshes.
#include "PoolSite.hpp"
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace pearl::poolclear {

inline constexpr float kRing = .35f;        // clearance kept beyond the outer property edge
inline constexpr float kFenceH = 2.5f;      // a stem leaning further than this height reaches over the fence anyway
inline constexpr float kMoveSpare = .25f;   // a moved stem stands this far beyond the ring with its reach
inline constexpr float kFrontV = -12.f;     // front fence line: no member is moved into the Boulevard sightline

// Local (u, v) of a world point and its signed distance to the ring (positive inside ring + kRing).
inline float ring(Vec3 p) { const Vec3 q = poolsite::local(p); return poolsite::clearance(q.x, q.z) + kRing; }
// A footprint of horizontal reach r rooted at p touches the ring.
inline bool touches(Vec3 p, float r) { return ring(p) > -r; }

// What the pass did on the most recent buildLandscape (defined in Landscape.cpp).
struct Stats {
  bool registered = false;
  size_t removedInstances = 0, removedTrees = 0, removedPalms = 0, removedLamps = 0, removedLow = 0, removedBenches = 0;
  size_t removedSolids = 0, culledOutside = 0;          // culledOutside: members rooted outside the rim with no open foot
  size_t moved = 0, movedInstances = 0;                  // members (all LODs) moved out from the fence
  size_t chunkRemoved = 0, chunkMoved = 0, chunkMissed = 0, chunkKept = 0;   // far skyline crowns
  std::vector<Vec3> cleared;                             // feet of removed trunks, palms, standards and benches
  std::vector<Vec3> movedFrom, movedTo;
  std::vector<float> reach;                              // per moved member: stem reach used
  std::vector<int> cullWhy;                              // per culled outside member: 1 front, 2 water/off land, 4 path,
                                                         // 8 road/building/car, 16 solid, 32 ParkDates, 64 moved member
};
const Stats& stats();
}  // namespace pearl::poolclear

#ifdef PEARL_POOLCLEAR_PLACE
namespace pearl {
namespace {
namespace poolclear_place {
namespace pc = poolclear;
pc::Stats g_pc;

void place(Ctx& c, Scene& scene, size_t o0) {
  g_pc = {};
  if (!poolsite::valid(c.w.map)) return;
  g_pc.registered = true;
  const Kit& k = c.kit;
  enum Fam : uint8_t { None, Tree, Palm, Lamp, Hedge, Shrub, Bed, Tuft, Bench };
  struct Cls { uint8_t fam = None, variant = 0, lod = 0; };
  std::vector<Cls> cls(scene.meshes.size());
  auto mark = [&](uint32_t id, Fam f, int v, int l) { if (id < cls.size()) cls[id] = {f, uint8_t(v), uint8_t(l)}; };
  for (int v = 0; v < Kit::kTreeV; ++v) for (int l = 0; l < 3; ++l) mark(k.tree[v][l], Tree, v, l);
  for (int v = 0; v < Kit::kPalmV; ++v) for (int l = 0; l < 3; ++l) mark(k.palm[v][l], Palm, v, l);
  for (int v = 0; v < Kit::kLampV; ++v) for (int l = 0; l < 2; ++l) mark(k.lamp[v][l], Lamp, v, l);   // generic standards only
  for (int v = 0; v < Kit::kHedgeV; ++v) for (int l = 0; l < 2; ++l) mark(k.hedge[v][l], Hedge, v, l);
  for (int v = 0; v < Kit::kShrubV; ++v) for (int l = 0; l < 2; ++l) mark(k.shrub[v][l], Shrub, v, l);
  for (int v = 0; v < Kit::kBedV; ++v) for (int l = 0; l < 2; ++l) mark(k.bed[v][l], Bed, v, l);
  for (int v = 0; v < Kit::kTuftV; ++v) mark(k.tuft[v], Tuft, v, 0);
  for (int v = 0; v < 2; ++v) mark(k.bench[v], Bench, v, 0);
  auto tall = [](uint8_t f) { return f == Tree || f == Palm || f == Lamp; };

  // Stem reach: radius at the foot plus the lean up to fence height, both scaled.
  auto stemReach = [&](const Cls& m, Vec3 sc) {
    const float sx = std::max(std::fabs(sc.x), std::fabs(sc.z)), sy = std::fabs(sc.y);
    if (m.fam == Tree) { const TreeSpec& s = k.treeSpec[m.variant]; return s.trunkR * sx + s.lean * std::min(pc::kFenceH, s.trunkH * sy); }
    if (m.fam == Palm) { const PalmSpec& s = k.palmSpec[m.variant]; const float h = std::max(s.height * sy, 1.f), t = std::min(1.f, pc::kFenceH / h);
      return s.baseR * sx + s.bend * sx * t * t; }
    return .3f;   // standard post and base
  };
  // Low pieces and benches: the mesh's footprint rectangle (LOD0 bounds, scaled and turned) touches the ring.
  std::vector<std::pair<Vec3, Vec3>> box(scene.meshes.size(), {{0, 0, 0}, {0, 0, 0}});
  std::vector<uint8_t> boxed(scene.meshes.size(), 0);
  auto lowTouches = [&](uint32_t mesh, const Instance& in) {
    if (!boxed[mesh]) { Geo::bounds(scene.meshes[mesh], box[mesh].first, box[mesh].second); boxed[mesh] = 1; }
    const Vec3 lo = box[mesh].first, hi = box[mesh].second;
    if (pc::touches(in.p, 0)) return true;
    geo_detail::Rot R(in.yaw, in.pitch, in.roll);
    for (float a : {0.f, .25f, .5f, .75f, 1.f}) for (float b : {0.f, .25f, .5f, .75f, 1.f}) {
      if (a > 0 && a < 1 && b > 0 && b < 1) continue;   // the rectangle's edge only
      const Vec3 q = R({(lo.x + (hi.x - lo.x) * a) * in.scale.x, 0, (lo.z + (hi.z - lo.z) * b) * in.scale.z}) + in.p;
      if (pc::touches(q, 0)) return true;
    }
    return false;
  };

  // Protected feet: the surveyed ParkDates dates and the standards it moved behind the new paving.
  const parkdates::Stats& pds = parkdates::stats();
  auto sameFoot = [](Vec3 a, Vec3 b) { return std::fabs(a.x - b.x) < 1e-3f && std::fabs(a.z - b.z) < 1e-3f; };
  auto isProtected = [&](Vec3 p) {
    for (Vec3 q : pds.feet) if (sameFoot(p, q)) return true;
    for (Vec3 q : pds.lampTo) if (sameFoot(p, q)) return true;
    return false;
  };
  const parkdates::Frame pdf = parkdates::frame(c.w.map);

  // 1. Decide per LOD0 member: keep, remove, or move to a new foot.
  struct Decision { uint8_t fam, variant; Vec3 foot; bool remove; Vec3 to; };
  std::vector<Decision> dec;
  auto find = [&](uint8_t fam, uint8_t variant, Vec3 p) -> const Decision* {
    for (const Decision& d : dec) if (d.fam == fam && d.variant == variant && sameFoot(d.foot, p)) return &d;
    return nullptr;
  };
  for (size_t i = o0; i < scene.objects.size(); ++i) {
    const Instance& in = scene.objects[i];
    if (in.mesh >= cls.size()) continue;
    const Cls m = cls[in.mesh];
    if (m.fam == None || m.lod != 0 || isProtected(in.p) || find(m.fam, m.variant, in.p)) continue;
    if (!tall(m.fam)) {
      if (lowTouches(in.mesh, in)) dec.push_back({m.fam, m.variant, in.p, true, {}});
      continue;
    }
    const float r = stemReach(m, in.scale);
    if (!pc::touches(in.p, r)) continue;
    const Vec3 lp = poolsite::local(in.p);
    if (poolsite::clearance(lp.x, lp.z) >= 0) { dec.push_back({m.fam, m.variant, in.p, true, {}}); continue; }
    // Rooted outside the rim: straight out from the nearest fence, just past the ring with its reach.
    float gu = poolsite::clearance(lp.x + .05f, lp.z) - poolsite::clearance(lp.x - .05f, lp.z);
    float gv = poolsite::clearance(lp.x, lp.z + .05f) - poolsite::clearance(lp.x, lp.z - .05f);
    const float gl = std::hypot(gu, gv);
    if (gl < 1e-6f) { gu = 0; gv = -1; } else { gu = -gu / gl; gv = -gv / gl; }   // outward
    const float now = -poolsite::clearance(lp.x, lp.z);
    int why = 0; bool ok = false; Vec3 to{};
    for (float extra : {0.f, .5f, 1.f, 1.5f}) {
      const float step = pc::kRing + r + pc::kMoveSpare + extra - now;
      const Vec3 w = poolsite::world(lp.x + gu * step, in.p.y, lp.z + gv * step);
      to = {w.x, in.p.y, w.z};
      const V2 q = xz(to);
      const float trunk = m.fam == Lamp ? .22f : r;
      int bad = 0;
      if (poolsite::local(to).z < pc::kFrontV || lp.z < pc::kFrontV) bad |= 1;
      if (pc::touches(to, r)) bad |= 1;
      if (!c.w.onLand(q) || c.w.inWater(q)) bad |= 2;
      if (c.w.pathClear(q, 8.f) <= trunk + .5f) bad |= 4;
      if (c.w.buildings.clear(q, 3.f) <= 1.f || c.w.roadClearAny(q) <= 3.f || c.carNear(q)) bad |= 8;
      for (const LandscapeSolid& o : c.solids)
        if (!sameFoot(o.p, in.p) && len2(q - xz(o.p)) < (o.radius + trunk + .5f) * (o.radius + trunk + .5f)) bad |= 16;
      if (pdf.clearance(to, trunk + .5f)) bad |= 32;
      for (Vec3 f : pds.feet) if (len2(q - xz(f)) < 2.5f * 2.5f) bad |= 32;
      for (const Decision& d : dec) if (!d.remove && len2(q - xz(d.to)) < 4.f) bad |= 64;
      why |= bad;
      if (!bad) { ok = true; break; }
    }
    if (ok) { dec.push_back({m.fam, m.variant, in.p, false, to}); g_pc.reach.push_back(r); }
    else { dec.push_back({m.fam, m.variant, in.p, true, {}}); ++g_pc.culledOutside; g_pc.cullWhy.push_back(why); }
  }

  // 2. Apply to every LOD of each member; companions without a LOD0 decision go when their own footprint touches.
  isolagarden::Stats& iso = isolagarden::stats();
  eastdates::KeptRange isoRange(iso.firstInstance, iso.instances);
  std::vector<Decision> tallGone, tallMoved;
  std::vector<std::pair<Decision, Instance>> crowns;   // LOD0 tree and palm instances removed or moved, as built
  size_t w = o0;
  for (size_t i = o0; i < scene.objects.size(); ++i) {
    Instance in = scene.objects[i];
    const Instance orig = in;
    const Cls m = in.mesh < cls.size() ? cls[in.mesh] : Cls{};
    const Decision* d = m.fam == None || isProtected(in.p) ? nullptr : find(m.fam, m.variant, in.p);
    bool gone = d && d->remove;
    if (!d && m.fam != None && !isProtected(in.p))
      gone = tall(m.fam) ? pc::touches(in.p, stemReach(m, in.scale)) : lowTouches(in.mesh, in);
    if (d && !d->remove) {
      in.p.x = d->to.x; in.p.z = d->to.z;
      scene.objects[w++] = in; ++g_pc.movedInstances;
      if (m.lod == 0) { tallMoved.push_back(*d); if (m.fam == Tree || m.fam == Palm) crowns.push_back({*d, orig}); }
      continue;
    }
    if (!gone) { scene.objects[w++] = in; continue; }
    isoRange.drop(i);
    ++g_pc.removedInstances;
    if (m.lod != 0) continue;
    switch (m.fam) {
      case Tree: ++g_pc.removedTrees; --c.st.trees; break;
      case Palm: ++g_pc.removedPalms; --c.st.palms; break;
      case Lamp: ++g_pc.removedLamps; --c.st.lamps; break;
      case Hedge: ++g_pc.removedLow; --c.st.hedgeRuns; break;
      case Shrub: ++g_pc.removedLow; --c.st.shrubs; break;
      case Bed: ++g_pc.removedLow; --c.st.beds; break;
      case Tuft: ++g_pc.removedLow; --c.st.tufts; break;
      case Bench: ++g_pc.removedBenches; --c.st.benches; break;
      default: break;
    }
    if (tall(m.fam) || m.fam == Bench) { g_pc.cleared.push_back(in.p); tallGone.push_back({m.fam, m.variant, in.p, true, {}}); }
    if (m.fam == Tree || m.fam == Palm) crowns.push_back({{m.fam, m.variant, in.p, true, {}}, in});
  }
  scene.objects.resize(w);
  isoRange.apply(iso.firstInstance, iso.instances);

  // 3. Solids: moved stems carry theirs, removed stems and benches lose theirs.
  for (LandscapeSolid& s : c.solids)
    for (const Decision& d : tallMoved) if (sameFoot(s.p, d.foot)) { s.p.x = d.to.x; s.p.z = d.to.z; }
  const size_t s0 = c.solids.size();
  std::erase_if(c.solids, [&](const LandscapeSolid& s) {
    for (const Decision& d : tallGone) if (sameFoot(s.p, d.foot)) return true;
    return false;
  });
  g_pc.removedSolids = s0 - c.solids.size();
  for (const Decision& d : tallMoved) { g_pc.movedFrom.push_back(d.foot); g_pc.movedTo.push_back(d.to); }
  g_pc.moved = tallMoved.size();

  // 4. Far skyline crowns (emit appends one block per tree or palm to its 150 m cell): rebuild the block the
  // same way, find it in the cell mesh, then drop it (removed) or shift it (moved). A cell is never emptied.
  auto skyline = [&](Vec3 p, const Decision& d, const Instance& lod0, bool drop, Vec3 to) {
    const float cs = 150.f;
    const V2 centre{(std::floor(p.x / cs) + .5f) * cs, (std::floor(p.z / cs) + .5f) * cs};
    Mesh* cell = nullptr;
    for (size_t i = o0; i < scene.objects.size() && !cell; ++i) {
      const Instance& o = scene.objects[i];
      if (o.nearD == 640 && o.farD == 6500 && o.mesh < scene.meshes.size() && o.p.x == centre.x && o.p.z == centre.z) cell = &scene.meshes[o.mesh];
    }
    if (!cell) { ++g_pc.chunkMissed; return; }
    Mesh block;
    const Vec3 at{p.x - centre.x, 0, p.z - centre.z};
    if (d.fam == Tree) {
      const TreeSpec& s = k.treeSpec[d.variant];
      appendFarTree(block, at, s.crownR * lod0.scale.x, s.crownH * lod0.scale.y, s.trunkH * lod0.scale.y, lod0.yaw,
                    {lod0.tint.x * s.tintR, lod0.tint.y * s.tintG, lod0.tint.z * s.tintB}, s.leaf);
    } else appendFarPalm(block, at, k.palmSpec[d.variant].height * lod0.scale.y, lod0.yaw, lod0.tint);
    const size_t n = block.v.size(), ni = block.i.size();
    auto near = [](float a, float b) { return std::fabs(a - b) < 2e-3f; };
    size_t vs = SIZE_MAX;
    for (size_t s = 0; s + n <= cell->v.size() && vs == SIZE_MAX; ++s) {
      const float dy = cell->v[s].p.y - block.v[0].p.y;
      bool ok = true;
      for (size_t q = 0; q < n && ok; ++q) {
        const Vertex &a = cell->v[s + q], &b = block.v[q];
        ok = near(a.p.x, b.p.x) && near(a.p.z, b.p.z) && near(a.p.y - dy, b.p.y) && near(a.c.x, b.c.x) && near(a.c.y, b.c.y);
      }
      if (ok) vs = s;
    }
    size_t is = SIZE_MAX;
    if (vs != SIZE_MAX)
      for (size_t s = 0; s + ni <= cell->i.size() && is == SIZE_MAX; ++s) {
        bool ok = true;
        for (size_t q = 0; q < ni && ok; ++q) ok = cell->i[s + q] == block.i[q] + uint32_t(vs);
        if (ok) is = s;
      }
    if (is == SIZE_MAX) { ++g_pc.chunkMissed; return; }
    if (!drop) {
      for (size_t q = vs; q < vs + n; ++q) { cell->v[q].p.x += to.x - p.x; cell->v[q].p.z += to.z - p.z; }
      ++g_pc.chunkMoved; return;
    }
    if (cell->i.size() == ni) { ++g_pc.chunkKept; return; }
    cell->v.erase(cell->v.begin() + std::ptrdiff_t(vs), cell->v.begin() + std::ptrdiff_t(vs + n));
    cell->i.erase(cell->i.begin() + std::ptrdiff_t(is), cell->i.begin() + std::ptrdiff_t(is + ni));
    for (uint32_t& x : cell->i) if (x >= vs + n) x -= uint32_t(n);
    ++g_pc.chunkRemoved;
  };
  for (const auto& [d, lod0] : crowns) skyline(d.foot, d, lod0, d.remove, d.to);
}
}  // namespace poolclear_place
}  // namespace
const poolclear::Stats& poolclear::stats() { return poolclear_place::g_pc; }
}  // namespace pearl
#endif
