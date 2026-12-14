#pragma once
// Street 201 over the Qanat, east side (right when travelling north), film 01 (Q_0876..Q_0915). Two missing plantings:
//  A. the clipped, waist-high dark hedge behind the park walk on the approach, running from the south end of the east
//     parapet back along the walk (Q_0882..Q_0900);
//  B. the soft, darker understorey and shrub masses under and between the crowns and the fan palm in garden
//     1035999942 beyond the water, which hide the white buildings further east (Q_0906..Q_0915).
// See docs/CanalVerge.md. The data half is portable C++20 and public to tests. The placement half compiles only inside
// src/Landscape.cpp (PEARL_CANALVERGE_PLACE), after canallamps_place::place, and uses that file's private context.
// No new meshes: the hedge reuses the kit's low island hedge (Kit::ab[8]), the shrubs the kit's rounded shrub stock.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <vector>
namespace pearl::canalverge {

// ---- A. hedge behind walk 771916787 / 772666886 (centreline nodes, world metres, north end first)
// North end: the parapet's south end (wallRight -355.88, 3.09, -834.39; hedge corner solved from Q_0888..Q_0900 at
// -354.85, -835.88, 0 px residual). South: the hedge runs behind the black bin (solved -360.22, -817.74 from Q_0876,
// Q_0882, Q_0885) past the walk's dogleg. The film puts the face 2.3 m east of the walk at the wall and 4.1..4.9 m at
// z -822..-826 (pixel height ratios in Q_0894, Q_0897), i.e. a straight run beside the bent walk.
struct Node { float x, z, top; };   // top: clipped top above the lawn
// The run stops 2.2 m short of the gated drive 771916795 and 5 m from its crossing (7206277082).
// The centreline keeps 9 m off the Street 201 axis (VergeTest keeps the verge strip inside 9 m open turf), 1.95 m
// east of the straight film line: inside the film's known lateral drift (1..1.5 m, docs/CanalLamps.md), on the bank
// below the walk, so the clipped top shows about half a metre over the walk as in Q_0894..Q_0900.
inline constexpr Node kHedge[] = {
    {-353.92f, -833.65f, .86f}, {-354.46f, -828.64f, .94f}, {-355.01f, -823.64f, 1.0f},
    {-355.56f, -818.59f, .97f}, {-355.78f, -816.41f, .95f}};
// Turf under the run (Terrain + Roads, Linux probe in tests/CanalVergeTest.cpp, CANALVERGE_PROBE=1): the bank the
// walk ramp climbs to the bridge. Per metre of s from the north end, ground 0.5 m east (back) and 0.5 m west (the
// walk side, front) of the centreline. The back stands on the falling bank, so the hedge rides up its slope (roll)
// and keeps a level clipped top above the walk side; the low back shows a little more stem, as on the film.
inline constexpr float kGround[][2] = {
    {1.03f, 1.38f}, {1.01f, 1.33f}, {1.06f, 1.33f}, {1.07f, 1.32f}, {1.14f, 1.34f}, {1.22f, 1.38f}, {1.30f, 1.43f},
    {1.37f, 1.48f}, {1.41f, 1.48f}, {1.43f, 1.48f}, {1.43f, 1.46f}, {1.43f, 1.44f}, {1.43f, 1.43f}, {1.41f, 1.40f},
    {1.34f, 1.32f}, {1.22f, 1.20f}, {1.06f, 1.04f}, {.85f, .84f}, {.70f, .70f}};
inline float ground(float s, int side) {   // side 0 back (east), 1 front (walk)
  const int n = int(std::size(kGround));
  const float f = std::clamp(s, 0.f, float(n - 1)); const int i = std::min(n - 2, int(f)); const float t = f - float(i);
  return kGround[i][side] + (kGround[i + 1][side] - kGround[i][side]) * t;
}
inline constexpr int64_t kWalk[2] = {771916787, 772666886};
// VergeTest keeps every low plant centre on the Street 201 park verge (z -765..-845) at least 9 m off the street axis
// (Street201Verge: future turf). The film hedge meets the parapet at about 6 m; the pieces that would stand inside
// 9 m are left out until that expectation is narrowed for this surveyed hedge (set kVergeLat to 0 then).
inline constexpr float kVergeLat = 9.1f, kVergeZ0 = -765.f, kVergeZ1 = -845.f;
inline constexpr int64_t kStreet[3] = {256499053, 256498981, 256499042};
inline constexpr float kHedgeW = 1.0f;          // depth; Q_0894 shows a dense clipped box about a metre deep
inline constexpr float kPiece = 2.55f;          // body pieces (8 for the run), each with its own clipped top
inline constexpr float kEndLen = 1.0f, kEndDrop = .12f, kEndNarrow = .85f, kOverlap = .04f;
inline constexpr float kTemplateL = 2.f, kTemplateH = .75f, kTemplateW = .9f;   // Kit::ab[8] makeAbrajHedge(2, .75, .9)
inline constexpr float kLawnY = -0.055f;        // Terrain garden lawn (Garden201, CanalLamps)
inline constexpr float kBury = .03f;            // hedge foot under the lowest turf it covers
inline constexpr Color kHedgeTint{.64f, .76f, .56f};   // dark clipped green, darker than the slip's olive

inline float wander(float s) {   // hand-clipped top, deterministic per station
  const uint32_t h = uint32_t(int(std::lround(s * 10.f))) * 2654435761u;
  return .025f * std::sin(s * .9f) + .04f * (float((h >> 13) & 1023u) / 1023.f - .5f);
}
struct HedgeAt { float x, z, top, dx, dz; };
inline float hedgeLength() {
  float L = 0;
  for (size_t i = 1; i < std::size(kHedge); ++i) L += std::hypot(kHedge[i].x - kHedge[i - 1].x, kHedge[i].z - kHedge[i - 1].z);
  return L;
}
inline HedgeAt hedgeAt(float s) {
  float acc = 0;
  for (size_t i = 1; i < std::size(kHedge); ++i) {
    const Node a = kHedge[i - 1], b = kHedge[i];
    const float L = std::hypot(b.x - a.x, b.z - a.z);
    if (s <= acc + L || i + 1 == std::size(kHedge)) {
      const float t = std::clamp((s - acc) / L, 0.f, 1.f);
      return {a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t, a.top + (b.top - a.top) * t, (b.x - a.x) / L, (b.z - a.z) / L};
    }
    acc += L;
  }
  return {kHedge[0].x, kHedge[0].z, kHedge[0].top, 0, 1};
}
struct Piece { float s0, s1; bool end; };
inline std::vector<Piece> pieces() {
  std::vector<Piece> v;
  const float L = hedgeLength(), in0 = kEndLen, in1 = L - kEndLen;
  const int n = std::max(1, int(std::lround((in1 - in0) / kPiece)));
  v.push_back({0, in0, true});
  for (int k = 0; k < n; ++k) v.push_back({in0 + (in1 - in0) * k / n, in0 + (in1 - in0) * (k + 1) / n, false});
  v.push_back({in1, L, true});
  return v;
}
// p.y: absolute seat at the centre; roll: positive lowers the +x (s1) end, following the walk side of the bank;
// top: absolute clipped top at the centre.
struct Box { Vec3 p; float yaw, roll; Vec3 scale; float len, width, top; };
inline Box box(const Piece& k) {
  const HedgeAt a = hedgeAt(k.s0), b = hedgeAt(k.s1), m = hedgeAt(.5f * (k.s0 + k.s1));
  const float w = k.end ? kHedgeW * kEndNarrow : kHedgeW;
  const float len = std::hypot(b.x - a.x, b.z - a.z) + 2 * kOverlap, sm = .5f * (k.s0 + k.s1);
  const float roll = std::atan2(ground(k.s0, 1) - ground(k.s1, 1), len), tn = std::tan(roll);
  float seat = 1e9f;   // lowest turf under the tilted foot (its bottom at along u is seat - u tan(roll))
  for (float f : {-.5f, -.25f, 0.f, .25f, .5f}) for (int side : {0, 1}) seat = std::min(seat, ground(sm + f * (k.s1 - k.s0), side) + f * len * tn);
  seat -= kBury;
  const float top = ground(sm, 1) + m.top + wander(sm) - (k.end ? kEndDrop : 0.f);
  // The kit hedge is long on local x: yaw = atan2(dz, dx) as SlipHedges.
  return {{.5f * (a.x + b.x), seat, .5f * (a.z + b.z)}, std::atan2(b.z - a.z, b.x - a.x), roll,
          {len / kTemplateL, (top - seat) / kTemplateH, w / kTemplateW}, len, w, top};
}

// ---- B. understorey and screen masses in garden 1035999942 beyond the water
inline constexpr int64_t kGarden = 1035999942, kGardenWalk = 772666895;
// Search window: the garden from the north bank to the driveway 772666892 (Q_0906..Q_0915 view cone).
inline constexpr float kX0 = -342.f, kX1 = -300.f, kZ0 = -903.f, kZ1 = -858.f;
inline constexpr float kGridStep = 2.1f;        // candidate lattice, jittered
inline constexpr float kTrunkAir = 1.6f;        // breathing space: shrub edge to any trunk or palm stem
inline constexpr float kPoleAir = 1.0f;         // shrub edge to lamps and benches
inline constexpr float kRoadM = 3.0f;           // shrub edge to any carriageway (keeps the crest lift zero too)
inline constexpr float kPathM = .6f;            // shrub edge to the walk edge
inline constexpr float kEdgeM = .8f;            // inside the garden ring
inline constexpr float kWaterM = 2.0f;          // from the canal edge
inline constexpr float kShrubR = .70f;          // rounded shrub template radius (makeShrub(0): ~1.4 m wide, ~0.9 m high)
inline constexpr float kNear = 45.f, kMid = 40.f, kFar = 560.f;   // shrub LOD bands (wider than generic so masses never pop)
inline constexpr float kScreenBand = 5.0f;      // within this of the garden's east edge: taller screen masses

// Deterministic smooth value noise (cell 6.5 m) for soft, irregular clumping.
inline float hash01(int x, int z, uint32_t salt) {
  uint32_t h = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + salt * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
  return float(h & 0xFFFFu) / 65535.f;
}
inline float noise(float x, float z, uint32_t salt = 7) {
  const float c = 6.5f, fx = x / c, fz = z / c; const int ix = int(std::floor(fx)), iz = int(std::floor(fz));
  const float tx = fx - ix, tz = fz - iz, sx = tx * tx * (3 - 2 * tx), sz = tz * tz * (3 - 2 * tz);
  const float a = hash01(ix, iz, salt), b = hash01(ix + 1, iz, salt), d = hash01(ix, iz + 1, salt), e = hash01(ix + 1, iz + 1, salt);
  return (a + (b - a) * sx) * (1 - sz) + (d + (e - d) * sx) * sz;
}

struct Item { Vec3 p; float yaw; Vec3 scale; Color tint; uint8_t variant; uint8_t role; float roll = 0; };   // role 0 hedge 1 under 2 screen 3 palm foot
struct Stats {
  int hedgePieces = 0, hedgeSkipped = 0, verge = 0, cleared = 0, under = 0, screen = 0, palmFoot = 0, rejected = 0;
  float hedgeLen = 0;
  std::vector<Item> items;
  std::vector<uint32_t> why;   // per planned hedge piece: 0 placed, else blocking reasons (car 1, land 2, parking or building 4, road 8, path 16, crossing 32, stem 128, verge strip 256)
};
inline Stats g_stats;
inline const Stats& stats() { return g_stats; }

inline bool ringHas(const std::vector<Vec3>& r, float x, float z) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if (((r[i].z > z) != (r[j].z > z)) && (x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x)) in = !in;
  return in;
}
inline float segDist(float px, float pz, Vec3 a, Vec3 b) {
  const float dx = b.x - a.x, dz = b.z - a.z, L2 = dx * dx + dz * dz;
  const float t = L2 > 1e-9f ? std::clamp(((px - a.x) * dx + (pz - a.z) * dz) / L2, 0.f, 1.f) : 0.f;
  return std::hypot(px - a.x - dx * t, pz - a.z - dz * t);
}
inline float ringEdge(const std::vector<Vec3>& r, float x, float z) {
  float best = 1e9f;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) best = std::min(best, segDist(x, z, r[j], r[i]));
  return best;
}
}  // namespace pearl::canalverge

#ifdef PEARL_CANALVERGE_PLACE
namespace pearl {
namespace {
namespace canalverge_place {
using namespace pearl::canalverge;
inline const Way* wayById(const Ctx& c, int64_t id) {
  for (const Way& w : c.w.map.ways) if (w.id == id) return &w;
  return nullptr;
}
// Clear of solids, roads, paths, parking, water, buildings and crossings with the given margins.
inline bool solidsClear(const Ctx& c, V2 p, float r, float trunkAir, float poleAir) {
  for (const LandscapeSolid& s : c.solids) {
    const float need = r + s.radius + ((s.kind == LandscapeSolidKind::Trunk || s.kind == LandscapeSolidKind::PalmTrunk) ? trunkAir : poleAir);
    if (len2(xz(s.p) - p) < need) return false;
  }
  return true;
}
inline float streetLat(const Ctx& c, V2 p) {
  float best = 1e9f;
  for (int64_t id : kStreet) if (const Way* w = wayById(c, id))
    for (size_t i = 1; i < w->pts.size(); ++i) best = std::min(best, distSeg(p, xz(w->pts[i - 1]), xz(w->pts[i])));
  return best;
}
inline void placeHedge(Ctx& c) {
  const Way* w0 = wayById(c, kWalk[0]); const Way* w1 = wayById(c, kWalk[1]);
  if (!w0 || !w1 || w1->get("pearl") != "path") return;
  std::vector<Piece> plan = pieces();
  std::vector<bool> verge(plan.size());
  for (size_t i = 0; i < plan.size(); ++i) {
    const Box b = box(plan[i]); const V2 p{b.p.x, b.p.z};
    verge[i] = p.z < kVergeZ0 && p.z > kVergeZ1 && streetLat(c, p) < kVergeLat;
  }
  for (size_t i = 0; i < plan.size(); ++i) {
    if (verge[i]) { ++g_stats.verge; g_stats.why.push_back(256); continue; }
    Piece k = plan[i];
    if ((i > 0 && verge[i - 1]) || (i + 1 < plan.size() && verge[i + 1])) k.end = true;   // a cut run keeps the chamfered end
    const Box b = box(k);
    const V2 p{b.p.x, b.p.z}, d{std::cos(b.yaw), std::sin(b.yaw)};
    uint32_t why = 0;   // the crest lift near the parapet is taken off below: the seat is absolute
    for (float u : {-.5f, -.25f, 0.f, .25f, .5f}) for (float v : {-.5f, .5f, 0.f}) {
      const V2 q = p + d * (u * b.len) + rightOf(d) * (v * b.width);
      if (c.carNear(q)) why |= 1;
      if (!c.w.onLand(q) || c.w.inWater(q)) why |= 2;
      if (c.w.parking.containing(q) >= 0 || c.w.buildings.clear(q, 2.f) <= .45f) why |= 4;
      if (c.w.roadClearAny(q) <= 1.5f) why |= 8;   // the generic hedge rule (half width + 1.6 m from the centre)
      if (c.w.pathClear(q) <= .35f) why |= 16;
      if (c.w.crossDist(q) <= 3.f) why |= 32;
    }
    for (float u : {-.5f, 0.f, .5f}) if (!solidsClear(c, p + d * (u * b.len), .5f * b.width, .3f, .3f)) why |= 128;
    g_stats.why.push_back(why);
    if (why) { ++g_stats.hedgeSkipped; continue; }
    // Generic low planting standing in the new hedge's footprint gives way (trees, palms and poles never do).
    auto under = [&](Vec3 q) {
      const V2 r = xz(q) - p; const float u = dot2(r, d), v = dot2(r, rightOf(d));
      return std::fabs(u) < .5f * b.len + .6f && std::fabs(v) < .5f * b.width + .6f;
    };
    std::erase_if(c.out, [&](const Plc& a) {
      if ((a.kind != KShrub && a.kind != KTuft && a.kind != KBed && a.kind != KHedge) || !under(a.p)) return false;
      if (a.kind == KShrub) --c.st.shrubs; else if (a.kind == KTuft) --c.st.tufts; else if (a.kind == KBed) --c.st.beds; else --c.st.hedgeRuns;
      ++g_stats.cleared; return true;
    });
    c.add(KAbraj, 8, p, b.p.y - c.crestLift(p), b.yaw, b.scale, kHedgeTint);
    c.out.back().roll = b.roll;
    for (float u : {-.35f, 0.f, .35f}) c.take(p + d * (u * b.len), .55f, 4);
    g_stats.items.push_back({{b.p.x, b.p.y, b.p.z}, b.yaw, b.scale, kHedgeTint, 8, 0, b.roll});
    ++g_stats.hedgePieces; g_stats.hedgeLen += b.len - 2 * kOverlap;
  }
}
inline void placeGarden(Ctx& c, Scene& sc) {
  const Way* g = wayById(c, kGarden); const Way* walk = wayById(c, kGardenWalk);
  if (!g || !g->closed || g->get("leisure") != "garden" || !walk) return;
  Vec3 lo[2], hi[2];
  for (int v = 0; v < 2; ++v) Geo::bounds(sc.meshes[c.kit.shrub[v][0]], lo[v], hi[v]);
  // crowns already standing here: (centre, radius, crown base)
  struct Crown { V2 p; float r, base; bool palm; };
  std::vector<Crown> crowns;
  for (const Plc& a : c.out) {
    if (a.p.x < kX0 - 8 || a.p.x > kX1 + 8 || a.p.z < kZ0 - 8 || a.p.z > kZ1 + 8) continue;
    if (a.kind == KTree) { const TreeSpec& t = c.kit.treeSpec[a.variant]; crowns.push_back({xz(a.p), t.crownR * a.scale.x, t.trunkH * a.scale.y, false}); }
    else if (a.kind == KPalm) crowns.push_back({xz(a.p), 2.6f * a.scale.x, c.kit.palmSpec[a.variant].height * a.scale.y * .7f, true});
  }
  std::vector<std::pair<V2, float>> mine;
  int ix = 0;
  for (float x = kX0; x <= kX1; x += kGridStep, ++ix) {
    int iz = 0;
    for (float z = kZ1; z >= kZ0; z -= kGridStep, ++iz) {
      const float jx = (hash01(ix, iz, 11) - .5f) * kGridStep * .8f, jz = (hash01(ix, iz, 13) - .5f) * kGridStep * .8f;
      const V2 p{x + jx, z + jz};
      if (!ringHas(g->pts, p.x, p.z)) continue;
      const float edge = ringEdge(g->pts, p.x, p.z);
      // role: under a crown, at a palm foot, in the east screen band, or open lawn
      const Crown* over = nullptr; float overD = 1e9f;
      for (const Crown& k : crowns) { float dd = len2(p - k.p); if (dd < k.r && dd < overD) { over = &k; overD = dd; } }
      const bool palmFoot = over && over->palm && overD < 3.8f;
      // the east edge of the ring faces the white buildings: segment (-324.1,-858.87)..(-294.81,-904.64)
      const float east = segDist(p.x, p.z, g->pts[0], g->pts[1]);
      const bool screen = east < kScreenBand;
      const float n = noise(p.x, p.z);
      float prob = palmFoot ? 1.f : screen ? .9f : over ? .62f : .16f;
      prob *= .45f + 1.1f * n;   // soft clumps and clearings
      if (hash01(ix, iz, 17) > prob) continue;
      uint8_t role = palmFoot ? 3 : screen ? 2 : 1;
      float s = role == 2 ? 1.9f + 1.1f * hash01(ix, iz, 19) : role == 3 ? 1.05f + .3f * hash01(ix, iz, 19) : 1.25f + .6f * hash01(ix, iz, 19);
      float sy = s * (.85f + .35f * hash01(ix, iz, 23));
      if (role == 2) sy *= 1.25f;   // the screen is taller than wide: a dense bank up to about 3.5 m
      const uint8_t var = uint8_t(hash01(ix, iz, 31) < .5f ? 0 : 1);   // both rounded shrub seeds
      if (over && !over->palm) sy = std::min(sy, std::max(.6f, (over->base - .35f) / hi[var].y));   // keep under the crown base
      const float r = kShrubR * s;
      if (edge < kEdgeM + r * .6f || c.w.water.clear(p, 6.f) < kWaterM + r * .5f || c.w.inWater(p)) { ++g_stats.rejected; continue; }
      if (c.w.roadClearAny(p) < kRoadM + r || c.w.pathClear(p) < kPathM + r || c.w.parking.containing(p) >= 0 ||
          c.w.buildings.clear(p, 4.f) < 1.f || c.w.crossDist(p) < 5.f || c.carNear(p) || c.crestLift(p) != 0.f ||
          !c.w.onLand(p) || !solidsClear(c, p, r, kTrunkAir, kPoleAir)) { ++g_stats.rejected; continue; }
      bool spaced = c.spacingOk(p, r, 4);
      for (const auto& [q, qr] : mine) if (len2(p - q) < (r + qr) * .62f) spaced = false;
      if (!spaced) { ++g_stats.rejected; continue; }
      const float k = .86f + .14f * hash01(ix, iz, 29);
      const Color tint = role == 2 ? Color{.74f * k, .84f * k, .70f * k} : Color{.80f * k, .88f * k, .74f * k};
      const float yaw = 6.2831853f * hash01(ix, iz, 37);
      const Vec3 scale{s, sy, s * (.85f + .3f * hash01(ix, iz, 41))};
      const Vec3 at{p.x, kLawnY - lo[var].y * sy - .04f, p.z};
      const uint32_t* ids = c.kit.shrub[var];
      sc.objects.push_back({ids[0], at, yaw, scale, tint, 0, kNear});
      sc.objects.push_back({ids[1], at, yaw, scale, tint, kMid, kFar});
      c.take(p, r, 4); mine.push_back({p, r});
      g_stats.items.push_back({at, yaw, scale, tint, var, role});
      ++c.st.shrubs;
      if (role == 2) ++g_stats.screen; else if (role == 3) ++g_stats.palmFoot; else ++g_stats.under;
    }
  }
}
inline void place(Ctx& c, Scene& sc) {
  g_stats = {};
  placeHedge(c);
  placeGarden(c, sc);
}
}  // namespace canalverge_place
}  // namespace
}  // namespace pearl
#endif
