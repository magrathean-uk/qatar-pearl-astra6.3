#pragma once
// Floresta fountain, end of Pearl Boulevard: roundabout way 151530851 and its pool 1035280668 (Drive 23 isolaBend32
// Q_9208..Q_9231, Qatar aerial fasht32, basin33 point cloud). Four date palms on the planting drums at the pool
// diagonals, a clipped round hedge collar on each drum and four near-spherical topiary trees in the N/E/S/W planters.
// Removes the generic plants and their stems seeded on the island, adds no collision inside the water, no new mesh.
// Stone, water, drums and planters belong to FashtBasin. See docs/FashtPalms.md.
// Data half: portable C++20, public to tests. Placement half: only inside src/Landscape.cpp (PEARL_FASHTPALMS_PLACE).
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace pearl::fashtpalms {

inline constexpr float kCx = 1205.45f, kCz = 45.30f;            // authored centre from the pool, north = -z
inline constexpr float kIslandR = 23.0f;                          // inner kerb at about 23.1 m (ring 28.2..30.5, half width 5.1)
inline constexpr float kDrumOff = 7.35f, kDrumR = 2.65f, kDrumTop = 1.92f;
inline constexpr float kHedgeR = 2.15f, kHedgeH = .55f, kHedgeW = .60f;
inline constexpr float kPlanterR = 17.05f, kPlanterHalf = 1.45f, kPlinthTop = .85f, kBallD = 2.25f, kBallH = 2.55f;
// Ordered centimetre x,z FNV-1a, exact tag set FNV-1a (sorted key TAB value LF), node count and radius band.
struct Guard { int64_t id; const char* pearl; int n; uint32_t shape, tags; float r0, r1; };
inline constexpr Guard kGuards[2] = {
    {151530851, "road", 42, 0x2ec852cfu, 0xf1a692a5u, 28.1f, 30.6f},
    {1035280668, "water", 19, 0x36d93b1eu, 0x6de74ff9u, 16.5f, 17.0f}};

// Tips above the road (y 0) from the stills and point cloud, staggered; two kit date stocks, near-variant yaws.
struct Palm { int sx, sz; float peak; int stock; float yawDeg, width; };
inline constexpr Palm kPalms[4] = {{-1, -1, 11.9f, 4, 20.f, 1.04f}, {-1, 1, 11.55f, 4, 145.f, 1.02f},
                                    {1, -1, 9.95f, 1, 255.f, .98f}, {1, 1, 8.8f, 1, 320.f, .96f}};   // NW SW NE SE
inline constexpr int kCollarPieces = 10;

inline Vec3 drum(int i) { return {kCx + kDrumOff * float(kPalms[i].sx), kDrumTop, kCz + kDrumOff * float(kPalms[i].sz)}; }
inline Vec3 planter(int i) {   // N E S W
  constexpr float dx[4] = {0, 1, 0, -1}, dz[4] = {-1, 0, 1, 0};
  return {kCx + kPlanterR * dx[i], kPlinthTop, kCz + kPlanterR * dz[i]};
}
inline bool inIsland(Vec3 p) { return std::hypot(p.x - kCx, p.z - kCz) < kIslandR; }
// True for a point standing on one of the four drum tops or planter plinths (the only feet this pass uses in the pool).
inline bool onFixture(Vec3 p) {
  for (int i = 0; i < 4; ++i) {
    const Vec3 d = drum(i), q = planter(i);
    if (std::hypot(p.x - d.x, p.z - d.z) < kDrumR && p.y > kDrumTop - .01f) return true;
    if (std::fabs(p.x - q.x) < kPlanterHalf && std::fabs(p.z - q.z) < kPlanterHalf && p.y > kPlinthTop - .01f) return true;
  }
  return false;
}
inline uint32_t fnv(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
inline uint32_t tagHash(const Way& w) {
  std::vector<std::string> kv;
  for (const auto& [k, v] : w.tags) kv.push_back(k + '\t' + v);
  std::sort(kv.begin(), kv.end());
  uint32_t h = 2166136261u;
  for (const std::string& s : kv) { for (char ch : s) h = fnv(h, uint8_t(ch)); h = fnv(h, '\n'); }
  return h;
}
// Both layers must register: exactly one way each, closed, same nodes in the same order, same tags. Fail closed.
inline bool present(const MapData& map) {
  bool seen[2] = {false, false};
  for (const Way& w : map.ways)
    for (int k = 0; k < 2; ++k) {
      const Guard& g = kGuards[k];
      if (w.id != g.id || w.get("pearl") != g.pearl) continue;
      if (seen[k] || !w.closed || int(w.pts.size()) != g.n || tagHash(w) != g.tags) return false;
      uint32_t h = 2166136261u;
      for (Vec3 p : w.pts) {
        const float r = std::hypot(p.x - kCx, p.z - kCz);
        if (p.y != 0 || r < g.r0 || r > g.r1) return false;
        for (float u : {p.x, p.z}) h = fnv(h, uint32_t(std::lround(u * 100)));
      }
      if (h != g.shape) return false;
      seen[k] = true;
    }
  return seen[0] && seen[1];
}

// What the pass did on the most recent buildLandscape (defined in Landscape.cpp).
struct Stats {
  bool registered = false;
  size_t removedInstances = 0, removedPalms = 0, removedTrees = 0, removedLow = 0, removedSolids = 0, keptLamps = 0;
  size_t addedInstances = 0, palms = 0, collarPieces = 0, topiary = 0;
  std::vector<Vec3> palmFeet, topiaryFeet;
};
const Stats& stats();
}  // namespace pearl::fashtpalms

#ifdef PEARL_FASHTPALMS_PLACE
namespace pearl {
namespace {
namespace fashtpalms_place {
namespace fp = fashtpalms;
fp::Stats g_fp;

void place(Ctx& c, Scene& scene, size_t o0) {
  g_fp = {};
  if (!fp::present(c.w.map)) return;
  g_fp.registered = true;
  const Kit& k = c.kit;
  enum Cls : uint8_t { None, Palm0, Tree0, Lamp0, Hedge0, Shrub0, Bed0, Tuft0, Other };
  std::vector<uint8_t> cls(scene.meshes.size(), None);
  auto mark = [&](uint32_t id, Cls lod0, bool first) { if (id < cls.size()) cls[id] = first ? lod0 : Other; };
  for (int v = 0; v < Kit::kTreeV; ++v) for (int l = 0; l < 3; ++l) mark(k.tree[v][l], Tree0, l == 0);
  for (int v = 0; v < Kit::kPalmV; ++v) for (int l = 0; l < 3; ++l) mark(k.palm[v][l], Palm0, l == 0);
  for (int v = 0; v < Kit::kHedgeV; ++v) for (int l = 0; l < 2; ++l) mark(k.hedge[v][l], Hedge0, l == 0);
  for (int v = 0; v < Kit::kShrubV; ++v) for (int l = 0; l < 2; ++l) mark(k.shrub[v][l], Shrub0, l == 0);
  for (int v = 0; v < Kit::kBedV; ++v) for (int l = 0; l < 2; ++l) mark(k.bed[v][l], Bed0, l == 0);
  for (int v = 0; v < Kit::kTuftV; ++v) mark(k.tuft[v], Tuft0, true);
  for (int v = 0; v < Kit::kLampV; ++v) for (int l = 0; l < 2; ++l) if (k.lamp[v][l] < cls.size()) cls[k.lamp[v][l]] = Lamp0;
  // Generic plants rooted on the island go (every LOD); lamps, benches and other passes' work stay.
  isolagarden::Stats& iso = isolagarden::stats();
  eastdates::KeptRange isoRange(iso.firstInstance, iso.instances);
  size_t w = o0;
  for (size_t i = o0; i < scene.objects.size(); ++i) {
    const Instance& in = scene.objects[i];
    const uint8_t m = in.mesh < cls.size() ? cls[in.mesh] : uint8_t(None);
    const bool island = fp::inIsland(in.p);
    if (m == None || m == Lamp0 || !island) { g_fp.keptLamps += m == Lamp0 && island; scene.objects[w++] = in; continue; }
    isoRange.drop(i);
    ++g_fp.removedInstances;
    switch (m) {
      case Palm0: ++g_fp.removedPalms; --c.st.palms; break;
      case Tree0: ++g_fp.removedTrees; --c.st.trees; break;
      case Hedge0: ++g_fp.removedLow; --c.st.hedgeRuns; break;
      case Shrub0: ++g_fp.removedLow; --c.st.shrubs; break;
      case Bed0: ++g_fp.removedLow; --c.st.beds; break;
      case Tuft0: ++g_fp.removedLow; --c.st.tufts; break;
      default: break;
    }
  }
  scene.objects.resize(w);
  isoRange.apply(iso.firstInstance, iso.instances);
  g_fp.removedSolids = std::erase_if(c.solids, [](const LandscapeSolid& s) {
    return (s.kind == LandscapeSolidKind::Trunk || s.kind == LandscapeSolidKind::PalmTrunk) && fp::inIsland(s.p);
  });
  auto put = [&](uint32_t id, Vec3 p, float yaw, Vec3 s, Color t, float n, float f) { scene.objects.push_back({id, p, yaw, s, t, n, f}); ++g_fp.addedInstances; };
  // Dates on the drum tops: no stem solid (the stems stand in the pool; the perimeter turns the player).
  for (int i = 0; i < 4; ++i) {
    const auto& t = fp::kPalms[i];
    const Vec3 q = fp::drum(i);
    const auto& ids = k.palm[t.stock];
    Vec3 lo, hi; Geo::bounds(scene.meshes[ids[0]], lo, hi);
    const Vec3 s{t.width, (t.peak - q.y) / hi.y, t.width};
    const Color tint{.84f + .03f * hf(uint64_t(i) + 151530851, 1), .91f, .90f};   // dark, cool canopy
    const float yaw = t.yawDeg * PI / 180.f;
    put(ids[0], q, yaw, s, tint, 0, 52); put(ids[1], q, yaw, s, tint, 46, 175); put(ids[2], q, yaw, s, tint, 165, 680);
    c.take(xz(q), fp::kDrumR, 1); ++c.st.palms; ++g_fp.palms; g_fp.palmFeet.push_back(q);
    // Round clipped collar: kit hedge (length on local x) on a ring, outer face at kHedgeR, height kHedgeH.
    Geo::bounds(scene.meshes[k.hedge[0][0]], lo, hi);
    const float rc = fp::kHedgeR - fp::kHedgeW * .5f, chord = 2 * rc * std::sin(PI / fp::kCollarPieces);
    const Vec3 hs{chord * 1.12f / (hi.x - lo.x), fp::kHedgeH / hi.y, fp::kHedgeW / (hi.z - lo.z)};
    const float mx = .5f * (lo.x + hi.x) * hs.x, mz = .5f * (lo.z + hi.z) * hs.z;
    for (int j = 0; j < fp::kCollarPieces; ++j) {
      const float a = 2 * PI * (float(j) + .5f * float(i & 1)) / fp::kCollarPieces, yaw2 = a + PI * .5f, cy = std::cos(yaw2), sy = std::sin(yaw2);
      const Vec3 p{q.x + rc * std::cos(a) - (mx * cy - mz * sy), q.y, q.z + rc * std::sin(a) - (mx * sy + mz * cy)};
      put(k.hedge[0][0], p, yaw2, hs, {.92f, .98f, .92f}, 0, 46); put(k.hedge[0][1], p, yaw2, hs, {.92f, .98f, .92f}, 40, 420);
      ++c.st.hedgeRuns; ++g_fp.collarPieces;
    }
  }
  // Topiary trees in the N/E/S/W planters: kit clipped ball (shrub kind 1) at 2.25 m across, 2.55 m above the soil.
  for (int i = 0; i < 4; ++i) {
    const Vec3 q = fp::planter(i);
    const int v = 2 + (i & 1);
    Vec3 lo, hi; Geo::bounds(scene.meshes[k.shrub[v][0]], lo, hi);
    const float sxz = fp::kBallD / std::max(hi.x - lo.x, hi.z - lo.z), yaw = .7f + 1.9f * float(i);
    const Vec3 s{sxz, fp::kBallH / hi.y, sxz};
    put(k.shrub[v][0], q, yaw, s, {.90f, .97f, .90f}, 0, 40); put(k.shrub[v][1], q, yaw, s, {.90f, .97f, .90f}, 34, 420);
    c.take(xz(q), fp::kBallD * .5f, 4); ++c.st.shrubs; ++g_fp.topiary; g_fp.topiaryFeet.push_back(q);
  }
}
}  // namespace fashtpalms_place
}  // namespace
const fashtpalms::Stats& fashtpalms::stats() { return fashtpalms_place::g_fp; }
}  // namespace pearl
#endif
