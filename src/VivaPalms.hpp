#pragma once
// Viva Bahriya roundabout (OSM 151530026, garden 1037325235), Drive 23 eastCircle26 Q_8928..Q_8988.
// The inner grass island carries a 4 x 4 checkerboard of eight basins and eight date palms (basinPlan26.txt).
// This pass removes the generic kit planting rooted on the island (palms, broadleaves, kit lamps, hedge
// pieces, shrubs, beds, tufts) with their Motion solids, then seats the eight measured dates. Jets, water,
// paths, hedges and everything below the crowns belong to another pass. See docs/VivaPalms.md.
// Data half: portable C++20, public to tests. Placement half: only inside src/Landscape.cpp
// (PEARL_VIVAPALMS_PLACE), after eastdates_place::place. No new meshes: kit date stocks 4 and 1.
#include "Pearl.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>
namespace pearl::vivapalms {

// ---- registration: the fitted circle on the shipped map (lead registration on the Qatar satellite)
inline constexpr float kCx = 723.945f, kCz = -215.842f;          // fitted centre, pinned to OSM geometry
inline constexpr float kSiteDeg = 36.44f;                        // site u axis, from east towards south (+z)
inline constexpr float kPitch = 7.5f;                            // checkerboard cell
inline constexpr float kGrassR = 23.0f;                          // inner grass island (inner kerb 24.6 m)
inline constexpr float kKerbR = 24.6f;
// FNV-1a of the ordered centimetre x,z (as EastLawn.hpp), ring road, its area polygon and the garden.
struct Guard { int64_t id; const char* pearl; int n; uint32_t shape; float r0, r1; };
inline constexpr Guard kGuards[3] = {
    {151530026, "road", 25, 0x3cb8a544u, 29.6f, 30.3f},
    {151530026, "area", 25, 0xac0e7218u, 29.6f, 30.3f},
    {1037325235, "", 19, 0xcb1940f2u, 21.5f, 22.8f}};

// ---- the survey: cell index i = 4 * row + col; local u = (col - 1.5) * 7.5, v = (row - 1.5) * 7.5.
// Tips above world zero from the eastCircle26 stills (near-drive dates, about 9..10.6 m), two kit stocks.
struct Palm { int cell; float peak; int stock; float yawDeg, width; };
inline constexpr Palm kPalms[8] = {
    {1, 9.8f, 4, 20.f, 1.00f},  {3, 9.0f, 1, 140.f, .96f}, {4, 10.3f, 4, 250.f, 1.04f}, {6, 10.6f, 4, 75.f, 1.05f},
    {9, 9.5f, 1, 310.f, .98f}, {11, 8.8f, 1, 200.f, .95f}, {12, 9.3f, 1, 100.f, .97f}, {14, 10.0f, 4, 30.f, 1.02f}};
inline constexpr float kStemSeat = .08f;   // as EastDates: stems run 0.25 x sy deeper, under the +0.17 grass top

inline Vec3 foot(int cell, float y = kStemSeat) {
  const float a = kSiteDeg * 3.14159265f / 180.f, ca = std::cos(a), sa = std::sin(a);
  const float u = (float(cell % 4) - 1.5f) * kPitch, v = (float(cell / 4) - 1.5f) * kPitch;
  return {kCx + u * ca - v * sa, y, kCz + u * sa + v * ca};
}
inline bool inIsland(Vec3 p) { return std::hypot(p.x - kCx, p.z - kCz) < kGrassR; }

inline bool present(const MapData& map) {
  bool seen[3] = {false, false, false};
  for (const Way& w : map.ways)
    for (int k = 0; k < 3; ++k) {
      const Guard& g = kGuards[k];
      if (w.id != g.id || (g.pearl[0] && w.get("pearl") != g.pearl)) continue;
      if (seen[k] || !w.closed || int(w.pts.size()) != g.n) return false;
      if (k < 2 && (w.get("junction") != "roundabout" || w.get("highway") != "secondary" || w.get("lanes") != "3" ||
                    w.get("surface") != "asphalt")) return false;
      if (k == 0 && w.get("pearl:lane_width") != "3.4") return false;
      if (k == 2 && w.get("leisure") != "garden") return false;
      uint32_t h = 2166136261u;
      for (Vec3 p : w.pts) {
        const float r = std::hypot(p.x - kCx, p.z - kCz);
        if (p.y != 0 || r < g.r0 || r > g.r1) return false;
        for (float u : {p.x, p.z}) h = (h ^ uint32_t(std::lround(u * 100))) * 16777619u;
      }
      if (h != g.shape) return false;
      seen[k] = true;
    }
  return seen[0] && seen[1] && seen[2];
}

// What the pass did on the most recent buildLandscape (defined in Landscape.cpp).
struct Stats {
  bool registered = false;
  size_t removedInstances = 0, removedPalms = 0, removedTrees = 0, removedLamps = 0, removedLow = 0, removedSolids = 0;
  size_t addedInstances = 0, palms = 0;
  std::vector<int> vetoed;                       // indices into kPalms
  std::vector<Vec3> feet;                        // placed, in table order
  std::vector<float> scaleY;
};
const Stats& stats();
}  // namespace pearl::vivapalms

#ifdef PEARL_VIVAPALMS_PLACE
namespace pearl {
namespace {
namespace vivapalms_place {
namespace vp = vivapalms;
vp::Stats g_vp;

void place(Ctx& c, Scene& scene, size_t o0) {
  g_vp = {};
  if (!vp::present(c.w.map)) return;
  g_vp.registered = true;
  const Kit& k = c.kit;
  enum Cls : uint8_t { None, Palm0, Tree0, Lamp0, Hedge0, Shrub0, Bed0, Tuft0, Other };
  std::vector<uint8_t> cls(scene.meshes.size(), None);
  auto mark = [&](uint32_t id, Cls lod0, bool first) { if (id < cls.size()) cls[id] = first ? lod0 : Other; };
  for (int v = 0; v < Kit::kTreeV; ++v) for (int l = 0; l < 3; ++l) mark(k.tree[v][l], Tree0, l == 0);
  for (int v = 0; v < Kit::kPalmV; ++v) for (int l = 0; l < 3; ++l) mark(k.palm[v][l], Palm0, l == 0);
  for (int v = 0; v < Kit::kLampV; ++v) for (int l = 0; l < 2; ++l) mark(k.lamp[v][l], Lamp0, l == 0);
  for (int v = 0; v < Kit::kHedgeV; ++v) for (int l = 0; l < 2; ++l) mark(k.hedge[v][l], Hedge0, l == 0);
  for (int v = 0; v < Kit::kShrubV; ++v) for (int l = 0; l < 2; ++l) mark(k.shrub[v][l], Shrub0, l == 0);
  for (int v = 0; v < Kit::kBedV; ++v) for (int l = 0; l < 2; ++l) mark(k.bed[v][l], Bed0, l == 0);
  for (int v = 0; v < Kit::kTuftV; ++v) mark(k.tuft[v], Tuft0, true);
  // The island's west rim (s 2199.8) also lies in the EastDates median frame: that pass owns it. Built from the
  // way geometry alone, so the split holds even when EastDates' own tag registration refuses the map.
  eastdates::Frame ef; int seen = 0;
  for (const Way& wy : c.w.map.ways) {
    for (int i = 0; i < 3; ++i) if (wy.id == eastdates::kChain[i].id && ef.leg[i].empty()) { ef.leg[i] = wy.pts; ++seen; }
    for (int i = 0; i < 2; ++i) if (wy.id == eastdates::kOpposite[i].id && ef.opp[i].empty()) { ef.opp[i] = wy.pts; ++seen; }
  }
  ef.ok = seen == 5;
  std::vector<V2> gone;   // feet of removed trunks, palms and lamps
  isolagarden::Stats& iso = isolagarden::stats();   // its instance range sits inside the compacted span
  eastdates::KeptRange isoRange(iso.firstInstance, iso.instances);
  size_t w = o0;
  for (size_t i = o0; i < scene.objects.size(); ++i) {
    const Instance& in = scene.objects[i];
    const uint8_t m = in.mesh < cls.size() ? cls[in.mesh] : uint8_t(None);
    if (m == None || !vp::inIsland(in.p) || ef.inMedian(in.p)) { scene.objects[w++] = in; continue; }
    isoRange.drop(i);
    ++g_vp.removedInstances;
    switch (m) {
      case Palm0: ++g_vp.removedPalms; --c.st.palms; gone.push_back(xz(in.p)); break;
      case Tree0: ++g_vp.removedTrees; --c.st.trees; gone.push_back(xz(in.p)); break;
      case Lamp0: ++g_vp.removedLamps; --c.st.lamps; gone.push_back(xz(in.p)); break;
      case Hedge0: ++g_vp.removedLow; --c.st.hedgeRuns; break;
      case Shrub0: ++g_vp.removedLow; --c.st.shrubs; break;
      case Bed0: ++g_vp.removedLow; --c.st.beds; break;
      case Tuft0: ++g_vp.removedLow; --c.st.tufts; break;
      default: break;
    }
  }
  scene.objects.resize(w);
  isoRange.apply(iso.firstInstance, iso.instances);
  const size_t s0 = c.solids.size();
  std::erase_if(c.solids, [&](const LandscapeSolid& s) {
    if (s.kind == LandscapeSolidKind::Bench) return false;
    for (V2 g : gone) if (std::fabs(g.x - s.p.x) < 1e-3f && std::fabs(g.z - s.p.z) < 1e-3f) return true;
    return false;
  });
  g_vp.removedSolids = s0 - c.solids.size();

  for (size_t i = 0; i < std::size(vp::kPalms); ++i) {
    const auto& t = vp::kPalms[i];
    const Vec3 q = vp::foot(t.cell);
    const V2 p = xz(q);
    bool clear = true;
    for (const LandscapeSolid& o : c.solids) { const V2 d = p - xz(o.p); if (dot2(d, d) < (.9f + o.radius) * (.9f + o.radius)) clear = false; }
    const auto& ids = k.palm[t.stock];
    Vec3 lo, hi; Geo::bounds(scene.meshes[ids[0]], lo, hi);
    const float sy = (t.peak - q.y) / hi.y, yaw = t.yawDeg * PI / 180.f;
    if (!clear || !c.w.onLand(p) || c.w.inWater(p) || c.w.roadClearAny(p) < 6.f || c.w.buildings.clear(p, 3.f) < 2.f ||
        c.carNear(p) || !c.canopyClear(c.palmReach[size_t(t.stock)], p, yaw, t.width, sy)) { g_vp.vetoed.push_back(int(i)); continue; }
    const Vec3 scale{t.width, sy, t.width};
    const Color tint{.98f + .04f * hf(uint64_t(t.cell), 5), .97f + .03f * hf(uint64_t(t.cell), 6), .93f};
    scene.objects.push_back({ids[0], q, yaw, scale, tint, 0, 52});
    scene.objects.push_back({ids[1], q, yaw, scale, tint, 46, 175});
    scene.objects.push_back({ids[2], q, yaw, scale, tint, 165, 680});
    g_vp.addedInstances += 3;
    c.solids.push_back({q, .33f * t.width, LandscapeSolidKind::PalmTrunk});
    ++c.st.palms; ++g_vp.palms;
    g_vp.feet.push_back(q); g_vp.scaleY.push_back(sy);
  }
}
}  // namespace vivapalms_place
}  // namespace
const vivapalms::Stats& vivapalms::stats() { return vivapalms_place::g_vp; }
}  // namespace pearl
#endif
