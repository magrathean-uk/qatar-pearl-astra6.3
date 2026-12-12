#pragma once
// Isola Dana gardens: lawns, perimeter and drive planting, entry piers, gate walls, shade sails and private slips on the
// four occupied islets east of the Ras Saihan causeway (x > 2300). Bare plots stay sand. Private to the Landscape layer
// and tests/IsolaGardenTest.cpp; called once from buildLandscape after the older placement is emitted. docs/IsolaGarden.md.
#include "Landscape.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace pearl::isolagarden {

inline constexpr float kX0 = 2300.f;                  // nothing is placed west of this line
inline constexpr float kLawnY = -0.05f;               // turf top: above bare land (-0.105) and beach (-0.075), below paths and roads
inline constexpr float kPlantY = -0.06f;              // plant and pier bases
inline constexpr int64_t kMainRoad = 151514601, kBridge = 251205915, kLand = 18;
inline constexpr float kMainClear = 12.f;             // keep every object this far off the Ras Saihan carriageway edge
inline constexpr size_t kInstanceBudget = 2400;       // share of the 65000 landscape instances (61888 before this layer)
inline constexpr size_t kByteBudget = 2u * 1048576u;  // share of the 35 MB landscape mesh data (32.0 MB before this layer)
inline constexpr float kCell = 2.0f;                  // lawn contour grid

// One occupied islet. Centre and radius bound the plot (the arm and the causeway fall outside or are excluded);
// rich = the two large homes with sculpted grounds (georef south.jpg, middle.jpg), else a modest finished garden around
// homes delivered after the imagery. slip = a point in the islet's own basin water, 0 for none.
struct Plot { const char* key; float cx, cz, r; bool rich; int64_t bld[5]; int64_t pool, beach; float slipX, slipZ; };
inline const Plot kPlots[4] = {
  {"west",      2480.f,  880.f, 112.f, true,  {876260670, 876260671, 876260672, 0, 0}, 0, 151514600, 2425.f, 898.f},
  {"middle",    2694.f,  575.f, 108.f, true,  {876260667, 876260668, 876260669, 0, 0}, 876260666, 151523715, 2636.f, 603.f},
  {"pavilions", 3240.f,  225.f, 100.f, false, {876260660, 876260661, 876260662, 876260663, 876260664}, 876260659, 151523717, 0, 0},
  {"north",     2945.f, -118.f, 102.f, false, {876260658, 0, 0, 0, 0}, 0, 151523716, 0, 0},
};

enum class Kind : uint8_t { Tree, Palm, Shrub, Bed, Hedge, Pier, Wall, Post, Sail, Slip, Lawn, Far };
struct Item { Kind kind; uint8_t variant; Vec3 p; float yaw; Vec3 scale; Color tint; uint8_t plot; };
struct Stats {
  size_t instances = 0, meshes = 0, bytes = 0, triangles = 0, firstInstance = 0, firstMesh = 0;
  size_t trees = 0, palms = 0, shrubs = 0, beds = 0, hedges = 0, piers = 0, walls = 0, sails = 0, slips = 0, gates = 0, dropped = 0;
  float lawnArea = 0;
  std::vector<Item> items;                       // every placement (lawns and far chunks at the plot centre)
  std::vector<LandscapeSolid> solids;            // what this layer added to landscapeSolids()
  std::vector<Vec3> gateAt;                      // gate centre on the drive per gate
  std::vector<std::vector<Vec3>> lawnWorld;      // lawn vertices in world space, per plot (tests)
};
inline Stats& stats() { static Stats s; return s; }

namespace detail {
struct P2 { float x = 0, z = 0; };
inline P2 operator+(P2 a, P2 b) { return {a.x + b.x, a.z + b.z}; }
inline P2 operator-(P2 a, P2 b) { return {a.x - b.x, a.z - b.z}; }
inline P2 operator*(P2 a, float s) { return {a.x * s, a.z * s}; }
inline float dot(P2 a, P2 b) { return a.x * b.x + a.z * b.z; }
inline float len(P2 a) { return std::sqrt(dot(a, a)); }
inline P2 unit2(P2 a) { float l = len(a); return l > 1e-9f ? a * (1 / l) : P2{1, 0}; }
inline float segDist(P2 p, P2 a, P2 b) {
  P2 ab = b - a; float l2 = dot(ab, ab); float t = l2 > 1e-12f ? std::clamp(dot(p - a, ab) / l2, 0.f, 1.f) : 0.f;
  return len(p - (a + ab * t));
}
inline uint32_t hash(uint64_t a, uint64_t b = 0) {
  uint64_t z = a * 0x9E3779B97F4A7C15ull ^ (b + 0x632BE59BD9B4E019ull) * 0xBF58476D1CE4E5B9ull;
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return uint32_t((z ^ (z >> 31)) >> 16);
}
inline float hf(uint64_t a, uint64_t b = 0) { return float(hash(a, b) & 0xFFFF) / 65536.f; }
inline uint64_t cellId(float x, float z) { return uint64_t(int64_t(std::floor(x)) + 100000) * 1000003ull + uint64_t(int64_t(std::floor(z)) + 100000); }
inline float vnoise(float x, float z, uint64_t seed) {   // smooth value noise in [0,1]
  float fx = std::floor(x), fz = std::floor(z); float tx = x - fx, tz = z - fz;
  auto at = [&](float a, float b) { return hf(cellId(a, b), seed); };
  float sx = tx * tx * (3 - 2 * tx), sz = tz * tz * (3 - 2 * tz);
  float a = at(fx, fz), b = at(fx + 1, fz), c = at(fx, fz + 1), d = at(fx + 1, fz + 1);
  return (a + (b - a) * sx) * (1 - sz) + (c + (d - c) * sx) * sz;
}
inline bool inRing(const std::vector<P2>& r, P2 q) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if (((r[i].z > q.z) != (r[j].z > q.z)) && (q.x < (r[j].x - r[i].x) * (q.z - r[i].z) / (r[j].z - r[i].z) + r[i].x)) in = !in;
  return in;
}
inline float ringDist(const std::vector<P2>& r, P2 q) {
  float d = 1e9f; for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) d = std::min(d, segDist(q, r[j], r[i])); return d;
}
struct RoadSeg { P2 a, b; float half; int64_t way; bool main, arm; };

// Everything one plot is measured against: rings and road segments within reach of the plot circle.
struct Site {
  const Plot* plot = nullptr; P2 c;
  std::vector<std::vector<P2>> land, beach, bld, pool, water, others;   // others: buildings of other plots (never)
  std::vector<std::pair<P2, P2>> landEdges;
  std::vector<RoadSeg> roads;
  float landClear(P2 q) const {      // + inside land, - outside, metres to the nearest land edge
    float d = 1e9f; for (auto& e : landEdges) d = std::min(d, segDist(q, e.first, e.second));
    bool in = false; for (auto& r : land) if (inRing(r, q)) in = !in;
    return in ? d : -d;
  }
  static float outside(const std::vector<std::vector<P2>>& rs, P2 q) {   // + outside every ring, - inside one
    float best = 1e9f; for (auto& r : rs) { float d = ringDist(r, q); if (inRing(r, q)) return -d; best = std::min(best, d); } return best;
  }
  float roadClear(P2 q, bool* arm = nullptr) const {   // metres from the nearest carriageway edge (any road, private drives too)
    float best = 1e9f; bool a = false;
    for (auto& s : roads) { float d = segDist(q, s.a, s.b) - s.half; if (d < best) { best = d; a = s.arm; } }
    if (arm) *arm = a;
    return best;
  }
  float mainClear(P2 q) const { float best = 1e9f; for (auto& s : roads) if (s.main) best = std::min(best, segDist(q, s.a, s.b) - s.half); return best; }
  float armClear(P2 q) const { float best = 1e9f; for (auto& s : roads) if (s.arm && !s.main) best = std::min(best, segDist(q, s.a, s.b) - s.half); return best; }
  // Hard limits shared by turf and planting. Positive where ground may be dressed.
  float limit(P2 q) const {
    float v = plot->r - len(q - c);
    v = std::min(v, landClear(q) - 3.0f);
    v = std::min(v, outside(beach, q) - 1.5f);
    v = std::min(v, outside(bld, q) - 2.5f);
    v = std::min(v, outside(pool, q) - 2.0f);
    v = std::min(v, outside(water, q) - 2.0f);
    v = std::min(v, roadClear(q) - 2.0f);
    v = std::min(v, mainClear(q) - kMainClear);
    v = std::min(v, armClear(q) - 9.0f);
    return v;
  }
  float shape(P2 q) const {
    if (plot->rich) {   // sinuous lawns parted by meandering paths (sculpted grounds of the two large homes)
      float n1 = 0.65f * vnoise(q.x / 34.f, q.z / 34.f, 11) + 0.35f * vnoise(q.x / 15.f, q.z / 15.f, 12);
      float n2 = vnoise(q.x / 52.f + 17.f, q.z / 52.f, 13);
      return std::min((n1 - 0.36f) * 30.f, (std::fabs(n2 - 0.5f) - 0.035f) * 70.f);
    }
    float d = outside(bld, q);   // modest: a turf band around the homes with a soft edge
    return 15.f - d + (vnoise(q.x / 9.f, q.z / 9.f, 14) - 0.5f) * 7.f;
  }
  float lawn(P2 q) const { return std::min(shape(q), limit(q)); }
};

inline std::vector<P2> ring2(const Way& w) { std::vector<P2> r; for (Vec3 v : w.pts) r.push_back({v.x, v.z}); return r; }
inline bool near(const Way& w, P2 c, float r) {
  for (Vec3 v : w.pts) if (std::fabs(v.x - c.x) < r && std::fabs(v.z - c.z) < r) return true;
  return false;
}

inline Site site(const MapData& map, const Plot& pl) {
  Site s; s.plot = &pl; s.c = {pl.cx, pl.cz}; float reach = pl.r + 60.f;
  for (const Way& w : map.ways) {
    std::string k = w.get("pearl");
    if (k == "road") {
      if (!near(w, s.c, reach + 40.f) || w.pts.size() < 2) continue;
      float half = roadHalfWidth(w);
      for (size_t i = 0; i + 1 < w.pts.size(); i++) s.roads.push_back({{w.pts[i].x, w.pts[i].z}, {w.pts[i + 1].x, w.pts[i + 1].z}, half, w.id, w.id == kMainRoad || w.id == kBridge, false});
      continue;
    }
    if (!w.closed || w.pts.size() < 3 || !near(w, s.c, reach)) continue;
    if (k == "land") { s.land.push_back(ring2(w)); auto& r = s.land.back(); for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if (len(r[i] - s.c) < reach || len(r[j] - s.c) < reach) s.landEdges.push_back({r[j], r[i]}); }
    else if (k == "beach") s.beach.push_back(ring2(w));
    else if (k == "building") s.bld.push_back(ring2(w));
    else if (k == "water") (w.get("leisure") == "swimming_pool" ? s.pool : s.water).push_back(ring2(w));
  }
  // The arm is the thin run of drive from the Ras Saihan junction out to the islet: thin-ground segments chained to the main road.
  std::vector<char> thin(s.roads.size(), 0), arm(s.roads.size(), 0);
  for (size_t i = 0; i < s.roads.size(); i++) if (!s.roads[i].main) {   // ground on neither side 12 m out: a causeway arm, not a rim drive
    const RoadSeg& r = s.roads[i]; P2 m = (r.a + r.b) * 0.5f, d = unit2(r.b - r.a), n{-d.z, d.x};
    thin[i] = s.landClear(m + n * 12.f) < 3.f && s.landClear(m - n * 12.f) < 3.f;
  }
  auto touchesMain = [&](P2 p) { for (auto& m : s.roads) if (m.main && segDist(p, m.a, m.b) < m.half + 1.0f) return true; return false; };
  for (size_t i = 0; i < s.roads.size(); i++) if (!s.roads[i].main && (touchesMain(s.roads[i].a) || touchesMain(s.roads[i].b))) arm[i] = 1;   // the junction fillet seeds the arm
  for (bool grew = true; grew;) {
    grew = false;
    for (size_t i = 0; i < s.roads.size(); i++) if (thin[i] && !arm[i])
      for (size_t j = 0; j < s.roads.size() && !arm[i]; j++) if (arm[j]) for (P2 e : {s.roads[i].a, s.roads[i].b}) if (len(e - s.roads[j].a) < 0.05f || len(e - s.roads[j].b) < 0.05f) { arm[i] = 1; grew = true; }
  }
  for (size_t i = 0; i < s.roads.size(); i++) s.roads[i].arm = arm[i];
  return s;
}

// ------------------------------------------------------------------ templates (original geometry, metres)
const Color kWarmStone{0.86f, 0.75f, 0.58f}, kStoneDark{0.66f, 0.55f, 0.42f}, kCream{0.91f, 0.87f, 0.78f}, kCanvas{0.95f, 0.94f, 0.90f};

// Gate pier: plinth, warm stone shaft with sunk panels, moulded cornice, cap and lantern. Origin at the ground, 3.05 m.
inline Mesh tidy(Mesh m) { for (Vertex& v : m.v) { float l = length(v.n); v.n = l > 1e-6f ? v.n / l : Vec3{0, 1, 0}; } return m; }
inline Mesh makePier() {
  Geo g;
  g.box({0, 0.15f, 0}, {1.08f, 0.42f, 1.08f}, kStoneDark, Stone);
  g.box({0, 1.30f, 0}, {0.86f, 1.90f, 0.86f}, kWarmStone, Stone);
  for (int f = 0; f < 4; f++) { float a = f * 1.5707963f; Vec3 o{std::sin(a) * 0.44f, 1.32f, -std::cos(a) * 0.44f}; g.box(o, {0.50f, 1.30f, 0.03f}, kStoneDark, Stone, a); }   // darker inset panels
  g.box({0, 2.30f, 0}, {1.00f, 0.12f, 1.00f}, kCream, Stone);
  g.box({0, 2.42f, 0}, {1.10f, 0.14f, 1.10f}, kCream, Stone);
  g.box({0, 2.55f, 0}, {0.78f, 0.14f, 0.78f}, kWarmStone, Stone);
  g.box({0, 2.70f, 0}, {0.30f, 0.18f, 0.30f}, {0.18f, 0.16f, 0.14f}, Metal);
  g.box({0, 2.88f, 0}, {0.24f, 0.22f, 0.24f}, {1.0f, 0.93f, 0.78f}, Lamp);
  g.cone({0, 2.99f, 0}, {0, 3.05f, 0}, 0.19f, 0.02f, {0.18f, 0.16f, 0.14f}, Metal, 4);
  return std::move(g.m);
}
// Garden wall bay along local +x from 0 to L: footing, cream wall with a stone coping and a small pier at x = 0.
inline Mesh makeWall(float L) {
  Geo g;
  g.box({L * 0.5f, 0.05f, 0}, {L, 0.30f, 0.46f}, kStoneDark, Stone);
  g.box({L * 0.5f, 0.62f, 0}, {L, 0.95f, 0.34f}, kCream, Stucco);
  g.box({L * 0.5f, 1.14f, 0}, {L + 0.02f, 0.10f, 0.44f}, kWarmStone, Stone);
  g.box({0, 0.72f, 0}, {0.56f, 1.44f, 0.56f}, kWarmStone, Stone);
  g.box({0, 1.49f, 0}, {0.64f, 0.10f, 0.64f}, kCream, Stone);
  return std::move(g.m);
}
inline Mesh makePost() { Geo g; g.box({0, 0.72f, 0}, {0.56f, 1.44f, 0.56f}, kWarmStone, Stone); g.box({0, 1.49f, 0}, {0.64f, 0.10f, 0.64f}, kCream, Stone); return std::move(g.m); }
// Tensioned shade sail on three steel masts (white triangles over the lawns in the imagery). Masts at local footprint below.
inline const Vec3 kSailMast[3] = {{-3.3f, 0, 2.1f}, {3.5f, 0, 1.5f}, {0.2f, 0, -3.5f}};
inline const float kSailH[3] = {3.0f, 4.4f, 3.5f};
inline Mesh makeSail() {
  Geo g;
  for (int k = 0; k < 3; k++) {
    Vec3 b = kSailMast[k]; g.cone({b.x, -0.10f, b.z}, {b.x, 0.10f, b.z}, 0.22f, 0.20f, {0.74f, 0.72f, 0.68f}, Concrete, 8);
    g.cone({b.x, 0.10f, b.z}, {b.x, kSailH[k] + 0.25f, b.z}, 0.075f, 0.06f, {0.80f, 0.80f, 0.78f}, Metal, 8);
  }
  Vec3 A{kSailMast[0].x, kSailH[0], kSailMast[0].z}, B{kSailMast[1].x, kSailH[1], kSailMast[1].z}, C{kSailMast[2].x, kSailH[2], kSailMast[2].z};
  Vec3 ctr = (A + B + C) / 3.f; A = A + (ctr - A) * 0.04f; B = B + (ctr - B) * 0.04f; C = C + (ctr - C) * 0.04f;
  const int N = 8; uint32_t base = uint32_t(g.m.v.size());
  auto P = [&](int i, int j) {   // barycentric grid with a catenary-like sag towards the middle
    float a = float(i) / N, b = float(j) / N, c = 1 - a - b; Vec3 p = A * c + B * a + C * b; p.y -= 1.6f * a * b * c * 0.9f * 3.f; return p;
  };
  for (int i = 0; i <= N; i++) for (int j = 0; j <= N - i; j++) {
    Vec3 p = P(i, j), du = P(std::min(i + 1, N - j), j) - P(std::max(i - 1, 0), j), dv = P(i, std::min(j + 1, N - i)) - P(i, std::max(j - 1, 0));
    Vec3 n = unit(cross(dv, du)); if (n.y < 0) n = -n;
    g.vtx(p, n, 0.05f + 0.9f * float(i) / N, 0.05f + 0.9f * float(j) / N, kCanvas, Cloth);
  }
  auto id = [&](int i, int j) { int k = 0; for (int r = 0; r < i; r++) k += N - r + 1; return base + uint32_t(k + j); };
  auto tri = [&](uint32_t a, uint32_t b, uint32_t c) {
    Vec3 n = cross(g.m.v[b].p - g.m.v[a].p, g.m.v[c].p - g.m.v[a].p); if (n.y >= 0) g.tri3(a, b, c); else g.tri3(a, c, b);
  };
  for (int i = 0; i < N; i++) for (int j = 0; j < N - i; j++) { tri(id(i, j), id(i + 1, j), id(i, j + 1)); if (j + 1 <= N - i - 1) tri(id(i + 1, j), id(i + 1, j + 1), id(i, j + 1)); }
  for (int k = 0; k < 3; k++) { Vec3 t{kSailMast[k].x, kSailH[k] + 0.02f, kSailMast[k].z}; g.beam(t, t + (ctr - t) * 0.05f, 0.03f, 0.03f, {0.6f, 0.6f, 0.6f}, Metal); }
  return std::move(g.m);
}
// Private slip: a concrete launching ramp from the shore (x = 0) into the basin along local +x, with an apron on land and
// a narrow timber finger jetty on local +z. Deck and ramp never dip under the land surface on the shore side.
inline constexpr float kSlipBack = 1.5f;   // the slip origin sits this far inland of the shore line
inline Mesh makeSlip() {
  Geo g;
  const Color con{0.76f, 0.73f, 0.66f}, wet{0.52f, 0.50f, 0.45f}, wood{0.56f, 0.44f, 0.32f}, pile{0.36f, 0.30f, 0.24f};
  g.box({-2.0f, -0.20f, 0}, {4.0f, 0.24f, 4.6f}, con, Concrete);                       // apron, top -0.08
  const int S = 6; for (int k = 0; k < S; k++) {                                       // ramp 1:6.5 into the water
    float x0 = 11.f * k / S, x1 = 11.f * (k + 1) / S, y0 = -0.08f - x0 / 6.5f, y1 = -0.08f - x1 / 6.5f;
    Color c = (y1 < -1.35f) ? wet : con;
    g.quad({x0, y0, -2.3f}, {x0, y0, 2.3f}, {x1, y1, 2.3f}, {x1, y1, -2.3f}, c, Concrete, 0.5f, 0.5f);
    for (float z : {-2.3f, 2.3f}) g.quad({x0, y0, z}, {x1, y1, z}, {x1, y1 - 0.35f, z}, {x0, y0 - 0.35f, z}, c, Concrete, 0.5f, 0.5f);
    g.box({(x0 + x1) * 0.5f, (y0 + y1) * 0.5f + 0.06f, -2.38f}, {x1 - x0 + 0.02f, 0.14f, 0.16f}, con, Concrete);
    g.box({(x0 + x1) * 0.5f, (y0 + y1) * 0.5f + 0.06f, 2.38f}, {x1 - x0 + 0.02f, 0.14f, 0.16f}, con, Concrete);
  }
  g.box({7.2f, -0.18f, 3.9f}, {15.0f, 0.16f, 1.8f}, wood, Wood);                      // finger jetty, top -0.10
  for (int k = 0; k <= 5; k++) for (float z : {3.0f, 4.8f}) { float x = 0.4f + 2.9f * k; g.cone({x, -2.6f, z}, {x, 0.35f, z}, 0.13f, 0.11f, pile, Wood, 8); }
  for (int k = 1; k <= 3; k++) g.box({0.4f + 4.4f * k, -0.04f, 4.75f}, {0.28f, 0.08f, 0.10f}, {0.75f, 0.75f, 0.72f}, Metal);
  for (Vertex& v : g.m.v) v.p.x += kSlipBack;
  return std::move(g.m);
}

// Lawn turf by marching squares over min(shape, limit) on a kCell grid; vertices shared, local to the plot centre.
inline Mesh makeLawn(const Site& s, std::vector<Vec3>& world, float& area) {
  const Plot& pl = *s.plot; const float h = kCell; const int N = int(std::ceil(2 * pl.r / h));
  const float x0 = pl.cx - pl.r, z0 = pl.cz - pl.r;
  std::vector<float> f(size_t(N + 1) * (N + 1));
  for (int iz = 0; iz <= N; iz++) for (int ix = 0; ix <= N; ix++) f[size_t(iz) * (N + 1) + ix] = s.lawn({x0 + ix * h, z0 + iz * h});
  Geo g; std::unordered_map<int64_t, uint32_t> ids;
  auto vert = [&](int64_t key, P2 q) {
    auto it = ids.find(key); if (it != ids.end()) return it->second;
    float t = 0.90f + 0.16f * vnoise(q.x / 23.f, q.z / 23.f, 21) + 0.05f * vnoise(q.x / 4.f, q.z / 4.f, 22);
    Color c{0.40f * t, 0.585f * t, 0.245f * (0.94f + 0.12f * vnoise(q.x / 31.f, q.z / 31.f, 23))};
    uint32_t i = g.vtx({q.x - pl.cx, kLawnY, q.z - pl.cz}, {0, 1, 0}, q.x * 0.5f, q.z * 0.5f, c, Grass);
    world.push_back({q.x, kLawnY, q.z}); ids.emplace(key, i); return i;
  };
  auto F = [&](int ix, int iz) { return f[size_t(iz) * (N + 1) + ix]; };
  for (int iz = 0; iz < N; iz++) for (int ix = 0; ix < N; ix++) {
    const int cx[4] = {ix, ix + 1, ix + 1, ix}, cz[4] = {iz, iz, iz + 1, iz + 1};
    float v[4]; bool any = false; for (int k = 0; k < 4; k++) { v[k] = F(cx[k], cz[k]); any |= v[k] >= 0; }
    if (!any) continue;
    std::vector<uint32_t> poly;
    for (int k = 0; k < 4; k++) {
      int k2 = (k + 1) & 3;
      if (v[k] >= 0) poly.push_back(vert(int64_t(cz[k]) * (N + 1) + cx[k], {x0 + cx[k] * h, z0 + cz[k] * h}));
      if ((v[k] >= 0) != (v[k2] >= 0)) {
        float t = v[k] / (v[k] - v[k2]);
        int ea = std::min(cz[k] * (N + 1) + cx[k], cz[k2] * (N + 1) + cx[k2]), eb = std::max(cz[k] * (N + 1) + cx[k], cz[k2] * (N + 1) + cx[k2]);
        P2 a{x0 + cx[k] * h, z0 + cz[k] * h}, b{x0 + cx[k2] * h, z0 + cz[k2] * h};
        poly.push_back(vert((int64_t(1) << 40) + int64_t(ea) * 4 + (eb - ea == 1 ? 0 : 1), a + (b - a) * t));
      }
    }
    for (size_t k = 1; k + 1 < poly.size(); k++) {
      uint32_t a = poly[0], b = poly[k], c = poly[k + 1];
      Vec3 n = cross(g.m.v[b].p - g.m.v[a].p, g.m.v[c].p - g.m.v[a].p);
      if (std::fabs(n.y) < 1e-6f) continue;
      area += 0.5f * std::fabs(n.y);
      if (n.y > 0) g.tri3(a, b, c); else g.tri3(a, c, b);
    }
  }
  return std::move(g.m);
}
}  // namespace detail

// K is the Landscape layer's Kit (tree, palm, hedge, shrub, bed mesh ids and the tree/palm specs). Appends meshes,
// instances (after every older one, so earlier ordering is untouched) and trunk/pier solids. Deterministic.
template <class K>
void build(Scene& sc, const MapData& map, const K& kit, std::vector<LandscapeSolid>& solids) {
  using namespace detail;
  Stats st; st.firstInstance = sc.objects.size(); st.firstMesh = sc.meshes.size();
  const uint32_t mPier = sc.add(tidy(makePier())), mWall = sc.add(tidy(makeWall(3.6f))), mPost = sc.add(tidy(makePost())), mSail = sc.add(tidy(makeSail())), mSlip = sc.add(tidy(makeSlip()));
  struct Taken { P2 p; float r; };
  std::vector<Taken> taken;
  auto freeAt = [&](P2 p, float r) { for (const Taken& t : taken) if (len(p - t.p) < r + t.r) return false; return true; };
  std::vector<Item> items; std::vector<LandscapeSolid> sol;
  std::vector<std::pair<size_t, int>> prio;   // item index, drop order (0 never)
  auto put = [&](Kind k, int v, P2 p, float yaw, Vec3 s, Color t, int plot, int drop) {
    prio.push_back({items.size(), drop}); items.push_back({k, uint8_t(v), {p.x, kPlantY, p.z}, yaw, s, t, uint8_t(plot)});
  };
  for (int pi = 0; pi < 4; pi++) {
    const Plot& pl = kPlots[pi]; Site s = site(map, pl);
    // ------------------------------------------------ turf
    { std::vector<Vec3> wv; float area = 0; Mesh m = makeLawn(s, wv, area); st.lawnArea += area; st.lawnWorld.push_back(std::move(wv));
      if (!m.i.empty()) {
        // anchor the turf on its own vertex nearest the plot centre, so the instance origin is on dressed ground
        Vec3 o = st.lawnWorld.back().front(); for (Vec3 v : st.lawnWorld.back()) if (std::hypot(v.x - pl.cx, v.z - pl.cz) < std::hypot(o.x - pl.cx, o.z - pl.cz)) o = v;
        for (Vertex& v : m.v) { v.p.x -= o.x - pl.cx; v.p.z -= o.z - pl.cz; }
        Instance i; i.mesh = sc.add(std::move(m)); i.p = {o.x, 0, o.z}; i.nearD = 0; i.farD = 3200; sc.objects.push_back(i);
        st.items.push_back({Kind::Lawn, 0, i.p, 0, {1, 1, 1}, {1, 1, 1}, uint8_t(pi)});
      } }
    // ------------------------------------------------ gate: piers astride the drive where it leaves the arm, short walls either side
    std::vector<P2> gates;
    for (size_t i = 0; i < s.roads.size(); i++) for (int end = 0; end < 2; end++) {
      const RoadSeg& r = s.roads[i]; if (r.main || !r.arm) continue;
      P2 g0 = end ? r.b : r.a, from = end ? r.a : r.b; bool body = false;
      for (const RoadSeg& q : s.roads) if (!q.main && !q.arm && (len(q.a - g0) < 0.05f || len(q.b - g0) < 0.05f)) body = true;
      if (!body || len(g0 - s.c) > pl.r) continue;   // the arm's end where the drive continues on the islet body
      bool dup = false; for (P2 o : gates) if (len(o - g0) < 1.f) dup = true; if (dup) continue; gates.push_back(g0);
      {
        P2 d = unit2(g0 - from), n{-d.z, d.x};
        // step back along the arm until both piers stand clear of the drive the arm meets (T and Y joins)
        float back = 3.f, segL = len(g0 - from);
        while (back < std::min(14.f, segL - 2.f) && (s.roadClear(g0 - d * back + n * (r.half + 1.45f)) < 1.25f || s.roadClear(g0 - d * back - n * (r.half + 1.45f)) < 1.25f)) back += 1.f;
        g0 = g0 - d * back;
        bool placed = false;
        for (int sd = -1; sd <= 1; sd += 2) {
          P2 pp = g0 + n * (float(sd) * (r.half + 1.45f));
          if (s.roadClear(pp) < 1.25f || s.landClear(pp) < 1.0f) continue;
          put(Kind::Pier, 0, pp, std::atan2(d.z, d.x), {1, 1, 1}, {1, 1, 1}, pi, 0); taken.push_back({pp, 0.9f}); sol.push_back({{pp.x, kPlantY, pp.z}, 0.62f, LandscapeSolidKind::Lamp}); st.piers++; placed = true;
          P2 w0 = g0 + n * (float(sd) * (r.half + 2.3f)); P2 wd = n * float(sd); float yaw = std::atan2(wd.z, wd.x); int bays = 0;
          for (; bays < 7; bays++) {
            P2 a = w0 + wd * (3.6f * bays), b = a + wd * 3.6f;
            if (s.landClear(b) < 2.0f || Site::outside(s.beach, b) < 1.0f || Site::outside(s.bld, b) < 1.5f || Site::outside(s.pool, b) < 1.5f || s.roadClear(b) < 1.0f || s.roadClear(a) < 1.0f) break;
            put(Kind::Wall, 0, a, yaw, {1, 1, 1}, {1, 1, 1}, pi, 0); st.walls++;
            for (int k = 0; k < 4; k++) { P2 c = a + wd * (0.45f + 0.9f * k); if (s.roadClear(c) < 0.9f) continue; sol.push_back({{c.x, kPlantY, c.z}, 0.30f, LandscapeSolidKind::Bench}); taken.push_back({c, 0.5f}); }
          }
          if (bays) { P2 e = w0 + wd * (3.6f * bays); put(Kind::Post, 0, e, yaw, {1, 1, 1}, {1, 1, 1}, pi, 0); sol.push_back({{e.x, kPlantY, e.z}, 0.36f, LandscapeSolidKind::Bench}); }
        }
        if (placed) { st.gates++; st.gateAt.push_back({g0.x, 0, g0.z}); }
      }
    }
    // ------------------------------------------------ drive avenue: palms on both sides, clipped hedges on the rich plots
    for (const RoadSeg& r : s.roads) {
      if (r.main || r.arm) continue;
      P2 d = unit2(r.b - r.a), n{-d.z, d.x}; float L = len(r.b - r.a);
      for (float t = 1.0f; t + 1.0f <= L; t += 2.0f) {
        for (int sd = -1; sd <= 1; sd += 2) {
          P2 c = r.a + d * t + n * (float(sd) * (r.half + 1.75f));
          uint64_t id = cellId(c.x * 2, c.z * 2);
          bool palm = std::fmod(t + (sd > 0 ? 0.f : 8.f) + float(r.way % 7), pl.rich ? 16.f : 22.f) < 2.0f;
          if (palm) {
            P2 pp = r.a + d * t + n * (float(sd) * (r.half + 3.1f));
            if (s.roadClear(pp) >= 2.6f && s.limit(pp) >= -0.6f && freeAt(pp, 3.0f)) {
              int v = 1 + int(hash(id, 3) % 2); float sc0 = 0.92f + 0.14f * hf(id, 4);
              put(Kind::Palm, v, pp, hf(id, 5) * 6.283f, {sc0, sc0, sc0}, {1, 1, 1}, pi, 0); taken.push_back({pp, 2.2f}); sol.push_back({{pp.x, kPlantY, pp.z}, 0.2f * sc0, LandscapeSolidKind::PalmTrunk}); st.palms++;
            }
          }
          if (!pl.rich) continue;
          P2 a = c - d * 1.0f, b = c + d * 1.0f;
          if (s.roadClear(a) < 1.15f || s.roadClear(b) < 1.15f || s.roadClear(c) < 1.15f) continue;
          if (s.landClear(c) < 2.0f || Site::outside(s.beach, c) < 1.0f || Site::outside(s.bld, c) < 1.6f || Site::outside(s.pool, c) < 1.6f || len(c - s.c) > pl.r || s.mainClear(c) < kMainClear || s.armClear(c) < 6.f) continue;
          if (!freeAt(c, 0.9f) || std::fmod(t + float(r.way % 5) * 2.f, 14.f) >= 10.f) continue;   // clipped runs with gaps for the paths
          put(Kind::Hedge, 2 + int(hash(id, 6) % 2), c, std::atan2(d.z, d.x), {1, 1, 1}, {0.96f + 0.08f * hf(id, 7), 0.97f + 0.06f * hf(id, 8), 0.95f}, pi, 3); taken.push_back({c, 0.6f}); st.hedges++;
        }
      }
    }
    // ------------------------------------------------ shore belt: rounded trees and palms set back from the rim
    for (auto& e : s.landEdges) {
      P2 d = unit2(e.second - e.first), n{-d.z, d.x}; float L = len(e.second - e.first);
      if (s.landClear(e.first + d * (L * 0.5f) + n * 1.0f) < 0) n = n * -1.f;
      const float step = pl.rich ? 7.0f : 11.0f;
      for (float t = std::fmod(e.first.x * 0.37f + e.first.z * 0.61f, step); t < L; t += step) {
        if (t < 0) t += step;
        P2 p = e.first + d * t + n * 3.3f; uint64_t id = cellId(p.x * 3, p.z * 3);
        if (len(p - s.c) > pl.r || s.landClear(p) < 2.4f || Site::outside(s.beach, p) < 2.0f || Site::outside(s.bld, p) < 3.0f || Site::outside(s.pool, p) < 2.5f || Site::outside(s.water, p) < 2.5f) continue;
        if (s.roadClear(p) < 2.8f || s.mainClear(p) < kMainClear || s.armClear(p) < 9.f || !freeAt(p, 2.3f)) continue;
        bool palm = !pl.rich || hash(id, 9) % 3 == 0;
        if (palm) {
          int v = int(hash(id, 10) % 3) + 1; float sc0 = 0.9f + 0.2f * hf(id, 11);
          put(Kind::Palm, v, p, hf(id, 12) * 6.283f, {sc0, sc0, sc0}, {1, 1, 1}, pi, 0); taken.push_back({p, 2.4f}); sol.push_back({{p.x, kPlantY, p.z}, 0.2f * sc0, LandscapeSolidKind::PalmTrunk}); st.palms++;
        } else {
          int v = 4 + int(hash(id, 13) % 3); float sc0 = 0.78f + 0.2f * hf(id, 14);
          put(Kind::Tree, v, p, hf(id, 15) * 6.283f, {sc0, sc0 * (0.95f + 0.1f * hf(id, 16)), sc0}, {0.92f + 0.08f * hf(id, 17), 0.96f, 0.92f}, pi, 0);
          taken.push_back({p, 2.8f}); sol.push_back({{p.x, kPlantY, p.z}, kit.treeSpec[v].trunkR * 1.1f * sc0, LandscapeSolidKind::Trunk}); st.trees++;
        }
      }
    }
    // ------------------------------------------------ specimens on the lawns
    const float gs = pl.rich ? 12.f : 15.f;
    for (float gz = pl.cz - pl.r; gz < pl.cz + pl.r; gz += gs) for (float gx = pl.cx - pl.r; gx < pl.cx + pl.r; gx += gs) {
      uint64_t id = cellId(gx, gz) ^ 0x51ull; P2 p{gx + gs * (0.2f + 0.6f * hf(id, 1)), gz + gs * (0.2f + 0.6f * hf(id, 2))};
      if (hf(id, 3) > (pl.rich ? 0.62f : 0.40f) || s.lawn(p) < 2.6f || !freeAt(p, 3.5f) || s.roadClear(p) < 3.5f) continue;
      if (!pl.rich || hf(id, 4) < 0.55f) {
        int v = hf(id, 5) < 0.5f ? 0 : 5; float sc0 = 0.9f + 0.2f * hf(id, 6);
        put(Kind::Palm, v, p, hf(id, 7) * 6.283f, {sc0, sc0, sc0}, {1, 1, 1}, pi, 0); taken.push_back({p, 2.4f}); sol.push_back({{p.x, kPlantY, p.z}, 0.2f * sc0, LandscapeSolidKind::PalmTrunk}); st.palms++;
      } else {
        int v = 11 + int(hash(id, 8) % 3); float sc0 = 0.9f + 0.2f * hf(id, 9);
        put(Kind::Tree, v, p, hf(id, 10) * 6.283f, {sc0, sc0, sc0}, {0.95f, 0.98f, 0.94f}, pi, 0); taken.push_back({p, 3.0f}); sol.push_back({{p.x, kPlantY, p.z}, kit.treeSpec[v].trunkR * 1.1f * sc0, LandscapeSolidKind::Trunk}); st.trees++;
      }
    }
    // ------------------------------------------------ sinuous beds and shrubs tracing the lawn edges (not the hard limits)
    const float bs = pl.rich ? 3.0f : 4.5f; int beds = 0; const int bedCap = pl.rich ? 150 : 28;
    for (float gz = pl.cz - pl.r; gz < pl.cz + pl.r && beds < bedCap; gz += bs) for (float gx = pl.cx - pl.r; gx < pl.cx + pl.r && beds < bedCap; gx += bs) {
      uint64_t id = cellId(gx * 1.7f, gz * 1.7f) ^ 0x77ull; P2 p{gx + bs * hf(id, 1), gz + bs * hf(id, 2)};
      float lw = s.lawn(p); if (lw < 0.3f || lw > 1.9f) continue;
      float lim = s.limit(p); if (lim < lw + 0.3f || s.roadClear(p) < 2.6f || !freeAt(p, 1.25f)) continue;   // the turf edge here is the designed curve
      float gx2 = s.shape({p.x + 0.5f, p.z}) - s.shape({p.x - 0.5f, p.z}), gz2 = s.shape({p.x, p.z + 0.5f}) - s.shape({p.x, p.z - 0.5f});
      float yaw = std::atan2(gx2, -gz2);   // long side along the contour
      if (hf(id, 3) < 0.55f) {
        int v = pl.rich ? int(hash(id, 4) % 8) : (6 + int(hash(id, 4) % 2)); float sc0 = 0.8f + 0.35f * hf(id, 5);
        put(Kind::Shrub, v, p, hf(id, 6) * 6.283f, {sc0, sc0, sc0}, {1, 1, 1}, pi, 2); taken.push_back({p, 0.9f}); st.shrubs++;
      } else {
        int v = int(hash(id, 7) % 4);
        put(Kind::Bed, v, p, yaw, {1, 1, 1}, {1, 1, 1}, pi, 1); taken.push_back({p, 1.1f}); st.beds++;
      }
      beds++;
    }
    // ------------------------------------------------ shade sails near the beach (rich) or beside the pool (modest)
    int sails = 0; const int sailCap = pl.rich ? 2 : (pl.pool ? 1 : 0);
    for (float gz = pl.cz - pl.r; gz < pl.cz + pl.r && sails < sailCap; gz += 5.f) for (float gx = pl.cx - pl.r; gx < pl.cx + pl.r && sails < sailCap; gx += 5.f) {
      P2 p{gx, gz}; float bo = pl.rich ? Site::outside(s.beach, p) : Site::outside(s.pool, p);
      if (bo < 6.f || bo > 14.f) continue;
      float yaw = hf(cellId(gx, gz), 31) * 6.283f; bool good = s.limit(p) > 2.0f && freeAt(p, 6.0f);
      for (int k = 0; k < 3 && good; k++) {
        Vec3 m = kSailMast[k]; P2 q{p.x + m.x * std::cos(yaw) - m.z * std::sin(yaw), p.z + m.x * std::sin(yaw) + m.z * std::cos(yaw)};
        good = s.limit(q) > 0.5f && s.roadClear(q) > 3.0f && freeAt(q, 0.8f);
      }
      if (!good) continue;
      put(Kind::Sail, 0, p, yaw, {1, 1, 1}, {1, 1, 1}, pi, 0); taken.push_back({p, 4.6f}); st.sails++; sails++;
      for (int k = 0; k < 3; k++) { Vec3 m = kSailMast[k]; P2 q{p.x + m.x * std::cos(yaw) - m.z * std::sin(yaw), p.z + m.x * std::sin(yaw) + m.z * std::cos(yaw)}; sol.push_back({{q.x, kPlantY, q.z}, 0.12f, LandscapeSolidKind::Lamp}); }
    }
    // ------------------------------------------------ private slip into the islet's own basin
    if (pl.slipX != 0) {
      P2 w{pl.slipX, pl.slipZ}, best{}; float bd = 1e9f;
      for (auto& e : s.landEdges) {
        P2 ab = e.second - e.first; float t = std::clamp(dot(w - e.first, ab) / std::max(dot(ab, ab), 1e-9f), 0.f, 1.f); P2 q = e.first + ab * t;
        if (len(q - w) < bd) { bd = len(q - w); best = q; }
      }
      P2 out = unit2(w - best), side{-out.z, out.x}; bool good = bd < 60.f;
      for (float t = 0.8f; t <= 15.f && good; t += 0.7f) for (float l : {-2.3f, 2.3f, 3.0f, 4.8f}) if (s.landClear(best + out * t + side * l) > 0.f && t > 1.2f) good = false;
      if (good) { put(Kind::Slip, 0, best - out * kSlipBack, std::atan2(out.z, out.x), {1, 1, 1}, {1, 1, 1}, pi, 0); st.slips++; }   // origin on the apron, inland
    }
  }
  // ------------------------------------------------ budget: shed beds, then shrubs, then hedges (deterministic, by position)
  auto cost = [](Kind k) { return (k == Kind::Tree || k == Kind::Palm) ? 3u : (k == Kind::Shrub || k == Kind::Bed || k == Kind::Hedge) ? 2u : 1u; };
  size_t total = (sc.objects.size() - st.firstInstance) + 4; for (const Item& it : items) total += cost(it.kind);
  std::vector<bool> keep(items.size(), true);
  for (int drop = 1; drop <= 3 && total > kInstanceBudget; drop++)
    for (size_t k = items.size(); k-- > 0 && total > kInstanceBudget;) if (prio[k].second == drop && hash(cellId(items[k].p.x * 4, items[k].p.z * 4), 99) % 2 == 0) { keep[k] = false; total -= cost(items[k].kind); st.dropped++; }
  // ------------------------------------------------ instances, plus one far chunk of cheap crowns per plot
  std::vector<Mesh> far(4);
  auto inst = [&](uint32_t mesh, const Item& it, float nearD, float farD) { Instance i; i.mesh = mesh; i.p = it.p; i.yaw = it.yaw; i.scale = it.scale; i.tint = it.tint; i.nearD = nearD; i.farD = farD; sc.objects.push_back(i); };
  for (size_t k = 0; k < items.size(); k++) {
    if (!keep[k]) { if (items[k].kind == Kind::Shrub) st.shrubs--; else if (items[k].kind == Kind::Bed) st.beds--; else if (items[k].kind == Kind::Hedge) st.hedges--; continue; }
    const Item& it = items[k]; st.items.push_back(it); const Plot& pl = kPlots[it.plot];
    switch (it.kind) {
      case Kind::Tree: { inst(kit.tree[it.variant][0], it, 0, 58); inst(kit.tree[it.variant][1], it, 52, 195); inst(kit.tree[it.variant][2], it, 185, 730);
        const landscape::TreeSpec& ts = kit.treeSpec[it.variant];
        landscape::appendFarTree(far[it.plot], {it.p.x - pl.cx, it.p.y, it.p.z - pl.cz}, ts.crownR * it.scale.x, ts.crownH * it.scale.y, ts.trunkH * it.scale.y, it.yaw, {it.tint.x * ts.tintR, it.tint.y * ts.tintG, it.tint.z * ts.tintB}, ts.leaf); break; }
      case Kind::Palm: inst(kit.palm[it.variant][0], it, 0, 52); inst(kit.palm[it.variant][1], it, 46, 175); inst(kit.palm[it.variant][2], it, 165, 680);
        landscape::appendFarPalm(far[it.plot], {it.p.x - pl.cx, it.p.y, it.p.z - pl.cz}, kit.palmSpec[it.variant].height * it.scale.y, it.yaw, it.tint); break;
      case Kind::Shrub: inst(kit.shrub[it.variant][0], it, 0, 40); inst(kit.shrub[it.variant][1], it, 34, 280); break;
      case Kind::Bed: inst(kit.bed[it.variant][0], it, 0, 34); inst(kit.bed[it.variant][1], it, 30, 210); break;
      case Kind::Hedge: inst(kit.hedge[it.variant][0], it, 0, 46); inst(kit.hedge[it.variant][1], it, 40, 420); break;
      case Kind::Pier: inst(mPier, it, 0, 900); break;
      case Kind::Wall: inst(mWall, it, 0, 650); break;
      case Kind::Post: inst(mPost, it, 0, 500); break;
      case Kind::Sail: inst(mSail, it, 0, 900); break;
      case Kind::Slip: { Item s2 = it; s2.p.y = 0; inst(mSlip, s2, 0, 700); break; }
      default: break;
    }
  }
  for (int pi = 0; pi < 4; pi++) if (!far[pi].i.empty()) {
    uint32_t id = sc.add(std::move(far[pi])); Instance i; i.mesh = id; i.p = {kPlots[pi].cx, 0, kPlots[pi].cz}; i.nearD = 640; i.farD = 6500; sc.objects.push_back(i);
    st.items.push_back({Kind::Far, 0, i.p, 0, {1, 1, 1}, {1, 1, 1}, uint8_t(pi)});
  }
  st.instances = sc.objects.size() - st.firstInstance; st.meshes = sc.meshes.size() - st.firstMesh;
  for (size_t i = st.firstMesh; i < sc.meshes.size(); i++) { st.bytes += sc.meshes[i].v.size() * sizeof(Vertex) + sc.meshes[i].i.size() * 4; st.triangles += sc.meshes[i].i.size() / 3; }
  st.solids = sol; for (const LandscapeSolid& x : sol) solids.push_back(x);
  stats() = std::move(st);
}
}  // namespace pearl::isolagarden
