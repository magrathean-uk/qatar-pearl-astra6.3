// Terrain layer: land, sea, canal cuts, shore, beaches, breakwaters, landuse ground, footpaths, footbridges, railings.
// Portable C++23. Depends on Pearl.hpp, World.hpp, Map.hpp, MotionRoad.hpp, Roads.hpp (RoadFootprint) and Geo.hpp.
#include "Terrain.hpp"
#include "CanalArch.hpp"
#include "EastLawn.hpp"
#include "EastWalk.hpp"
#include "FarCoast.hpp"
#include "FashtBasin.hpp"
#include "Geo.hpp"
#include "LawnFringe.hpp"
#include "Map.hpp"
#include "MarinaCourtSurface.hpp"
#include "MedinaFountains.hpp"
#include "MedinaSplash.hpp"
#include "MotionRoad.hpp"
#include "QanatGardens.hpp"
#include "ParkGrade.hpp"
#include "ParkPool.hpp"
#include "RegisDrive.hpp"
#include "Roads.hpp"
#include "TerrainPack.hpp"
#include "VivaWall.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace pearl {
namespace terrain_detail {

constexpr float kPi = 3.14159265f;
// Shared surfaces (docs/Direction.md)
constexpr float kSea = -1.5f, kLand = -0.105f, kBeach = -0.075f, kGrass = -0.055f, kPlaza = -0.035f, kPath = -0.018f;
constexpr float kLagoon = -0.32f, kPool = -0.02f, kFountain = 0.34f, kFarDrop = 0.2f;
// Thinner steps between the ground layers. World::layer reports them in the order in which they cover each other.
constexpr float kPathEdge = kPath + 0.006f, kBed = kGrass + 0.006f, kPitch = kGrass + 0.004f, kBareLawn = kGrass - 0.004f, kBareSand = kLand + 0.02f;
constexpr float kClockWater = .245f;  // Pearl Boulevard roundabout grass is at +.20
constexpr float kChunk = 200.f, kFarChunk = 800.f, kNearFar = 2000.f, kFarNear = 1200.f, kSeaBlock = 1000.f, kSeaCell = 100.f;
constexpr float kBoxX0 = -4200, kBoxX1 = 3600, kBoxZ0 = -3300, kBoxZ1 = 2300;
const Vec3 kUp{0, 1, 0};

inline uint32_t hash3(int a, int b, int c) {
  uint32_t h = uint32_t(a) * 0x8da6b343u ^ uint32_t(b) * 0xd8163841u ^ uint32_t(c) * 0xcb1ab31fu;
  h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h;
}
inline float hf(int a, int b, int c) { return float(hash3(a, b, c) & 0xffffff) / 16777216.f; }
inline float vnoise(float x, float z, int seed) {
  float fx0 = std::floor(x), fz0 = std::floor(z); int xi = int(fx0), zi = int(fz0);
  float fx = x - fx0, fz = z - fz0; fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz);
  float a = hf(xi, zi, seed), b = hf(xi + 1, zi, seed), c = hf(xi, zi + 1, seed), d = hf(xi + 1, zi + 1, seed);
  return a + (b - a) * fx + (c - a) * fz + (a - b - c + d) * fx * fz;
}
inline float fbm(float x, float z, int seed) { return 0.6f * vnoise(x, z, seed) + 0.4f * vnoise(x * 2.7f, z * 2.7f, seed + 7); }
inline Vec3 flat(Vec3 v) { return {v.x, 0, v.z}; }
inline float d2(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
inline Vec3 lerp(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
inline float cross2(Vec3 a, Vec3 b, Vec3 q) { return (b.x - a.x) * (q.z - a.z) - (b.z - a.z) * (q.x - a.x); }
inline float area2(const std::vector<Vec3>& p) {
  float s = 0; for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) s += p[j].x * p[i].z - p[i].x * p[j].z; return 0.5f * s;
}
inline Vec3 rightOf(Vec3 f) { return {-f.z, 0, f.x}; }   // right of travel for a heading f in x,z
inline float yawOf(Vec3 f) { return std::atan2(f.x, -f.z); }
inline Color mulc(Color c, float k) { return {c.x * k, c.y * k, c.z * k}; }

// ---------------------------------------------------------------- polygon sets with fast point queries
struct PolySet {
  std::vector<std::vector<Vec3>> rings;
  std::vector<int> tag;
  std::vector<std::array<float, 4>> box;
  static constexpr float kBand = 4.f;
  std::unordered_map<int, std::vector<std::pair<int, int>>> bands;
  void add(const std::vector<Vec3>& r, int t = 0) {
    if (r.size() < 3) return;
    rings.push_back(r); tag.push_back(t);
    std::array<float, 4> b{1e30f, -1e30f, 1e30f, -1e30f};
    for (const Vec3& p : r) { b[0] = std::min(b[0], p.x); b[1] = std::max(b[1], p.x); b[2] = std::min(b[2], p.z); b[3] = std::max(b[3], p.z); }
    box.push_back(b);
  }
  void build() {
    bands.clear();
    for (int ri = 0; ri < int(rings.size()); ri++) {
      const auto& r = rings[ri];
      for (int i = 0; i < int(r.size()); i++) {
        const Vec3 &a = r[i], &b = r[(i + 1) % r.size()];
        int b0 = int(std::floor(std::min(a.z, b.z) / kBand)), b1 = int(std::floor(std::max(a.z, b.z) / kBand));
        for (int k = b0; k <= b1; k++) bands[k].push_back({ri, i});
      }
    }
  }
  // ring index containing (x,z) or -1 (rings of one set are assumed not to overlap; the first odd ring wins)
  int which(float x, float z) const {
    auto it = bands.find(int(std::floor(z / kBand)));
    if (it == bands.end()) return -1;
    int cand[64]; int cnt[64]; int nc = 0;
    for (auto [ri, i] : it->second) {
      const auto& r = rings[ri]; const Vec3 &a = r[i], &b = r[(i + 1) % r.size()];
      if ((a.z > z) == (b.z > z)) continue;
      float xc = a.x + (b.x - a.x) * (z - a.z) / (b.z - a.z);
      if (xc <= x) continue;
      int k = 0; while (k < nc && cand[k] != ri) k++;
      if (k == nc) { if (nc == 64) continue; cand[nc] = ri; cnt[nc++] = 0; }
      cnt[k]++;
    }
    for (int k = 0; k < nc; k++) if (cnt[k] & 1) return cand[k];
    return -1;
  }
  bool inside(float x, float z) const { return which(x, z) >= 0; }
};

// Edge grid for nearest-edge distance
struct EdgeGrid {
  static constexpr float kCell = 16.f;
  struct E { Vec3 a, b; int tag; };
  std::vector<E> e;
  std::unordered_map<int64_t, std::vector<int>> g;
  static int64_t key(int x, int z) { return (int64_t(x) << 32) ^ uint32_t(z); }
  void add(Vec3 a, Vec3 b, int tag = 0) {
    int id = int(e.size()); e.push_back({a, b, tag});
    int x0 = int(std::floor(std::min(a.x, b.x) / kCell)), x1 = int(std::floor(std::max(a.x, b.x) / kCell));
    int z0 = int(std::floor(std::min(a.z, b.z) / kCell)), z1 = int(std::floor(std::max(a.z, b.z) / kCell));
    for (int x = x0; x <= x1; x++) for (int z = z0; z <= z1; z++) g[key(x, z)].push_back(id);
  }
  float nearest(Vec3 p, float maxR, int* tagOut = nullptr, Vec3* dirOut = nullptr) const {
    float best = maxR; int r = int(std::ceil(maxR / kCell));
    int cx = int(std::floor(p.x / kCell)), cz = int(std::floor(p.z / kCell));
    for (int x = cx - r; x <= cx + r; x++) for (int z = cz - r; z <= cz + r; z++) {
      auto it = g.find(key(x, z)); if (it == g.end()) continue;
      for (int id : it->second) {
        const E& s = e[id]; Vec3 d = flat(s.b - s.a); float L2 = dot(d, d);
        float t = L2 > 1e-9f ? std::clamp(dot(flat(p - s.a), d) / L2, 0.f, 1.f) : 0.f;
        float dd = d2(p, s.a + d * t);
        if (dd < best) { best = dd; if (tagOut) *tagOut = s.tag; if (dirOut) *dirOut = unit(d); }
      }
    }
    return best;
  }
};

// ---------------------------------------------------------------- convex clipping and cutting
using Poly = std::vector<Vec3>;
inline Poly clipHalf(const Poly& P, Vec3 a, Vec3 b, bool keepLeft) {
  Poly out; size_t n = P.size(); if (n < 3) return out;
  auto f = [&](Vec3 q) { float s = cross2(a, b, q); return keepLeft ? s : -s; };
  for (size_t i = 0; i < n; i++) {
    const Vec3 &p = P[i], &q = P[(i + 1) % n]; float fp = f(p), fq = f(q);
    if (fp >= 0) out.push_back(p);
    if ((fp >= 0) != (fq >= 0)) out.push_back(lerp(p, q, fp / (fp - fq)));
  }
  return out;
}
inline Poly clipAxis(const Poly& P, int axis, float v, bool keepGreater) {
  Poly out; size_t n = P.size(); if (n < 3) return out;
  auto f = [&](Vec3 q) { float c = axis == 0 ? q.x : q.z; return keepGreater ? c - v : v - c; };
  for (size_t i = 0; i < n; i++) {
    const Vec3 &p = P[i], &q = P[(i + 1) % n]; float fp = f(p), fq = f(q);
    if (fp >= 0) out.push_back(p);
    if ((fp >= 0) != (fq >= 0)) out.push_back(lerp(p, q, fp / (fp - fq)));
  }
  return out;
}
struct Convex { Poly p; float x0, x1, z0, z1; };
inline Convex makeConvex(Poly p) {
  if (area2(p) < 0) std::reverse(p.begin(), p.end());
  Convex c{p, 1e30f, -1e30f, 1e30f, -1e30f};
  for (const Vec3& q : p) { c.x0 = std::min(c.x0, q.x); c.x1 = std::max(c.x1, q.x); c.z0 = std::min(c.z0, q.z); c.z1 = std::max(c.z1, q.z); }
  return c;
}
struct Cutter {
  std::vector<Convex> cs;
  static constexpr float kCell = 40.f;
  std::unordered_map<int64_t, std::vector<int>> g;
  void add(Poly p) {
    if (p.size() < 3 || std::fabs(area2(p)) < 1e-3f) return;
    int id = int(cs.size()); cs.push_back(makeConvex(std::move(p))); const Convex& c = cs.back();
    for (int x = int(std::floor(c.x0 / kCell)); x <= int(std::floor(c.x1 / kCell)); x++)
      for (int z = int(std::floor(c.z0 / kCell)); z <= int(std::floor(c.z1 / kCell)); z++) g[EdgeGrid::key(x, z)].push_back(id);
  }
  bool covers(float x, float z) const {
    auto it = g.find(EdgeGrid::key(int(std::floor(x / kCell)), int(std::floor(z / kCell))));
    if (it == g.end()) return false;
    for (int id : it->second) {
      const Convex& c = cs[id]; if (x < c.x0 || x > c.x1 || z < c.z0 || z > c.z1) continue;
      bool in = true; for (size_t i = 0; i < c.p.size() && in; i++) in = cross2(c.p[i], c.p[(i + 1) % c.p.size()], {x, 0, z}) >= 0;
      if (in) return true;
    }
    return false;
  }
  // P minus every cutter: convex pieces appended to out
  void apply(const Poly& P, std::vector<Poly>& out) const {
    float x0 = 1e30f, x1 = -1e30f, z0 = 1e30f, z1 = -1e30f;
    for (const Vec3& q : P) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
    std::vector<int> ids;
    for (int x = int(std::floor(x0 / kCell)); x <= int(std::floor(x1 / kCell)); x++)
      for (int z = int(std::floor(z0 / kCell)); z <= int(std::floor(z1 / kCell)); z++) {
        auto it = g.find(EdgeGrid::key(x, z)); if (it == g.end()) continue;
        for (int id : it->second) { const Convex& c = cs[id]; if (c.x1 < x0 || c.x0 > x1 || c.z1 < z0 || c.z0 > z1) continue; ids.push_back(id); }
      }
    std::sort(ids.begin(), ids.end()); ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    std::vector<Poly> cur{P}, next;
    for (int id : ids) {
      const Convex& C = cs[id]; next.clear();
      for (const Poly& piece : cur) {
        float a0 = 1e30f, a1 = -1e30f, b0 = 1e30f, b1 = -1e30f;
        for (const Vec3& q : piece) { a0 = std::min(a0, q.x); a1 = std::max(a1, q.x); b0 = std::min(b0, q.z); b1 = std::max(b1, q.z); }
        if (C.x1 <= a0 || C.x0 >= a1 || C.z1 <= b0 || C.z0 >= b1) { next.push_back(piece); continue; }
        Poly rest = piece;
        for (size_t k = 0; k < C.p.size() && rest.size() >= 3; k++) {
          const Vec3 &a = C.p[k], &b = C.p[(k + 1) % C.p.size()];
          Poly outside = clipHalf(rest, a, b, false);
          if (outside.size() >= 3 && std::fabs(area2(outside)) > 1e-4f) next.push_back(std::move(outside));
          rest = clipHalf(rest, a, b, true);
        }
      }
      cur.swap(next);
      if (cur.empty()) break;
    }
    for (auto& p : cur) out.push_back(std::move(p));
  }
};

// ---------------------------------------------------------------- spatial mesh sinks
struct Sink {
  float cell; float nearD, farD;
  std::map<int64_t, Geo> m;
  Geo& at(float x, float z) { return m[EdgeGrid::key(int(std::floor(x / cell)), int(std::floor(z / cell)))]; }
};
struct Paint { Color c; Material mat; float uv = 0.5f; float var = 0.f; int seed = 0; float varScale = 0.08f; };
inline Color paintAt(const Paint& p, float x, float z) {
  if (p.var <= 0) return p.c;
  float k = 1.f + p.var * (fbm(x * p.varScale, z * p.varScale, p.seed) - 0.5f) * 2.f;
  return mulc(p.c, k);
}
// fan-triangulate a convex polygon facing up into g
inline void emitUp(Geo& g, const Poly& P, float y, const Paint& pt) {
  if (P.size() < 3) return;
  if (std::fabs(area2(P)) < 1e-4f) return;
  // each fan triangle oriented up on its own; slivers dropped; only referenced vertices are emitted
  std::vector<uint32_t> map(P.size(), UINT32_MAX);
  auto vid = [&](uint32_t k) {
    if (map[k] == UINT32_MAX) { const Vec3& q = P[k]; map[k] = g.vtx({q.x, y, q.z}, kUp, q.x * pt.uv, q.z * pt.uv, paintAt(pt, q.x, q.z), pt.mat); }
    return map[k];
  };
  for (uint32_t i = 1; i + 1 < P.size(); i++) {
    const Vec3 &a = P[0], &b = P[i], &c = P[i + 1];
    float cy = (b.z - a.z) * (c.x - a.x) - (b.x - a.x) * (c.z - a.z);
    if (std::fabs(cy) < 1e-3f) continue;
    uint32_t A = vid(0), B = vid(i), Cc = vid(i + 1);
    if (cy > 0) g.tri3(A, B, Cc); else g.tri3(A, Cc, B);
  }
}
// clip a convex polygon into cells of a sink, emit each piece
inline void emitChunked(Sink& s, const Poly& P, float y, const Paint& pt) {
  float x0 = 1e30f, x1 = -1e30f, z0 = 1e30f, z1 = -1e30f;
  for (const Vec3& q : P) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
  int cx0 = int(std::floor(x0 / s.cell)), cx1 = int(std::floor(x1 / s.cell)), cz0 = int(std::floor(z0 / s.cell)), cz1 = int(std::floor(z1 / s.cell));
  if (cx0 == cx1 && cz0 == cz1) { emitUp(s.at((x0 + x1) * 0.5f, (z0 + z1) * 0.5f), P, y, pt); return; }
  for (int cx = cx0; cx <= cx1; cx++) {
    Poly a = clipAxis(clipAxis(P, 0, cx * s.cell, true), 0, (cx + 1) * s.cell, false);
    if (a.size() < 3) continue;
    for (int cz = cz0; cz <= cz1; cz++) {
      Poly b = clipAxis(clipAxis(a, 1, cz * s.cell, true), 1, (cz + 1) * s.cell, false);
      if (b.size() >= 3 && std::fabs(area2(b)) > 1e-5f) emitUp(s.at((cx + 0.5f) * s.cell, (cz + 0.5f) * s.cell), b, y, pt);
    }
  }
}
// oriented quad with explicit normal (two triangles, flipped to match the normal)
inline void quadN(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, Color col, Material mt, float ua, float ub, float va, float vb, Color colTop) {
  uint32_t i0 = g.vtx(a, n, ua, va, col, mt), i1 = g.vtx(b, n, ub, va, col, mt), i2 = g.vtx(c, n, ub, vb, colTop, mt), i3 = g.vtx(d, n, ua, vb, colTop, mt);
  if (dot(cross(b - a, c - a), n) >= 0) g.quad4(i0, i1, i2, i3); else g.quad4(i0, i3, i2, i1);
}
// strip grid: rows along a run, columns across; smooth normals from the grid
inline void gridStrip(Geo& g, const std::vector<std::vector<Vec3>>& P, const std::vector<std::vector<Color>>& C, Material mt, float uvS, Vec3 wantUpHint,
                      const std::vector<Vec3>* rowHint = nullptr, float hintSign = 1.f) {
  size_t R = P.size(); if (R < 2) return; size_t K = P[0].size();
  uint32_t base = uint32_t(g.m.v.size());
  float along = 0;
  for (size_t r = 0; r < R; r++) {
    if (r) along += d2(P[r][K / 2], P[r - 1][K / 2]);
    for (size_t k = 0; k < K; k++) {
      float across = 0; for (size_t q = 1; q <= k; q++) across += length(P[r][q] - P[r][q - 1]);
      g.vtx(P[r][k], {0, 0, 0}, across * uvS, along * uvS, C[r][k], mt);
    }
  }
  // orient every quad by the hint, accumulate face normals so vertex normals always agree with the winding
  size_t i0 = g.m.i.size();
  for (size_t r = 0; r + 1 < R; r++) for (size_t k = 0; k + 1 < K; k++) {
    uint32_t a = base + uint32_t(r * K + k), b = a + 1, c = a + uint32_t(K) + 1, d = a + uint32_t(K);
    Vec3 n = cross(P[r + 1][k + 1] - P[r][k], P[r + 1][k] - P[r][k + 1]);
    Vec3 h = rowHint ? (*rowHint)[r] * hintSign : wantUpHint;
    if (dot(n, h) >= 0) g.quad4(a, b, c, d); else g.quad4(a, d, c, b);
  }
  for (size_t i = i0; i + 2 < g.m.i.size(); i += 3) {
    Vertex &A = g.m.v[g.m.i[i]], &B = g.m.v[g.m.i[i + 1]], &Cc = g.m.v[g.m.i[i + 2]];
    Vec3 n = cross(B.p - A.p, Cc.p - A.p); A.n += n; B.n += n; Cc.n += n;
  }
  for (size_t v = base; v < g.m.v.size(); v++) { Vertex& x = g.m.v[v]; x.n = length(x.n) > 1e-12f ? unit(x.n) : wantUpHint; }
}

// ---------------------------------------------------------------- the map, classified once (shared by build and field)
enum WaterKind { WSeaLevel = 0, WLagoon = 1, WPool = 2, WFountain = 3 };
// Keep lagoon queries and ground cuts. Only the surveyed clock pond has a raised rim.
static bool clockPond(const Way& w) {
  if (w.id != 446414603 || w.get("water") != "pond" || w.pts.size() != 27) return false;
  Vec3 prev = w.pts.back();
  for (Vec3 p : w.pts) {
    if (p.x < -1361 || p.x > -1281 || p.z < -186 || p.z > -136 || d2(prev, p) < .5f) return false;
    prev = p;
  }
  return std::abs(std::abs(area2(w.pts)) - 2169.5f) < 1.f && pointInRing(w.pts, -1322, -158);
}

// One footpath as it is drawn. A closed way has no repeated last point in the map (docs/map.md), so pts repeats the
// first one here. No points: the graded garden carries the path.
struct Ribbon { const Way* w = nullptr; std::vector<Vec3> pts; float half = 1; bool closed = false, edging = false, skipRoads = true; };
constexpr float kEdging = 0.12f;
constexpr float kFarWater = 1200.f;  // m2, all canals and ponds: smaller water stays under the distant ground
// A water edge for that ground, within 1.5 m of the mapped one (Douglas and Peucker). It starts at two far points.
static std::vector<Vec3> coarse(const std::vector<Vec3>& ring) {
  const size_t n = ring.size();
  size_t half = 0;
  for (size_t i = 1; i < n; i++) if (d2(ring[i], ring[0]) > d2(ring[half], ring[0])) half = i;
  std::vector<char> keep(n, 0); keep[0] = keep[half] = 1;
  std::vector<std::pair<size_t, size_t>> open{{0, half}, {half, n}};
  while (!open.empty()) {
    const auto [a, b] = open.back(); open.pop_back();
    const Vec3 p = ring[a], q = ring[b % n], d = flat(q - p); const float l = std::max(length(d), 1e-6f);
    size_t far = a; float worst = 1.5f;
    for (size_t i = a + 1; i < b; i++) {
      const float t = std::clamp(dot(flat(ring[i] - p), d) / (l * l), 0.f, 1.f), off = d2(ring[i], p + d * t);
      if (off > worst) worst = off, far = i;
    }
    if (far == a) continue;
    keep[far] = 1; open.push_back({a, far}); open.push_back({far, b});
  }
  std::vector<Vec3> out;
  for (size_t i = 0; i < n; i++) if (keep[i]) out.push_back(ring[i]);
  return out.size() < 3 ? ring : out;
}

struct World {
  const MapData& map;
  RoadFootprint roads;
  verge201::Grade park{map};
  PolySet land, beach, grass, paved, beds, bare, buildings, waterA, waterB, waterC;
  medina_fountains::Sites fountains;
  fashtbasin::Site fasht{map};  // Floresta fountain, pool 1035280668 in roundabout 151530851 (FashtBasin.hpp)
  std::vector<const Way*> landWays;
  Cutter cut;                 // tunnel corridors and sea-level / lagoon water cut out of the ground
  Cutter trench;              // tunnel corridors only (also cuts the sea)
  Cutter farCut;              // the larger water alone, for the ground beyond 1.2 km
  EdgeGrid beachEdges, roadBridges, paths;   // paths: tag = ribbon half width with edging, cm
  std::vector<int> landMainland;
  explicit World(const MapData& m, const RoadFootprint* made = nullptr) : map(m), roads(made ? *made : RoadFootprint(m)) {
    std::vector<const Way*> bareWays;
    for (const Way& w : m.ways) {
      std::string k = w.get("pearl");
      if (k == "path" && !isBridge(w)) {
        int tag = int(50 * std::clamp(tagFloat(w, "pearl:width", 2.f), 1.2f, 8.f)) + 12;
        for (size_t i = 1; i < w.pts.size(); i++) paths.add(w.pts[i - 1], w.pts[i], tag);
        if (w.closed && w.pts.size() > 2) paths.add(w.pts.back(), w.pts.front(), tag);
      }
      if (!w.closed || w.pts.size() < 3) {
        if (k == "road" && isBridge(w) && w.pts.size() >= 2)
          for (size_t i = 1; i < w.pts.size(); i++) roadBridges.add(w.pts[i - 1], w.pts[i], int(roadHalfWidth(w) * 10));
        continue;
      }
      if (k == "land") { land.add(w.pts, w.get("pearl:mainland") == "yes"); landWays.push_back(&w); }
      else if (k == "beach") { beach.add(w.pts); for (size_t i = 0; i < w.pts.size(); i++) beachEdges.add(w.pts[i], w.pts[(i + 1) % w.pts.size()]); }
      else if (k == "building") buildings.add(w.pts);
      else if (k == "water") {
        int t = waterKind(w);
        if (t == WSeaLevel) waterA.add(w.pts, canal::waterway(w.id));
        else if (t == WLagoon) waterB.add(w.pts, clockPond(w));
        else {
          if (t == WFountain) fountains.record(w, waterC.rings.size());
          if (t == WPool) fasht.record(w, waterC.rings.size());
          waterC.add(w.pts, t);
        }
      } else if (k == "area" || k == "plaza") {
        int a = areaKind(w);
        if (a == 1) grass.add(w.pts); else if (a == 2 || a == 3) paved.add(w.pts);
        else if (a == 5 || a == 6) beds.add(w.pts, a == 6); else if (a == 4) bareWays.push_back(&w);
      }
    }
    for (PolySet* s : {&land, &beach, &grass, &paved, &beds, &buildings, &waterA, &waterB, &waterC}) s->build();
    for (const Way* w : bareWays) bare.add(w->pts, bareLawn(*w));
    bare.build();
    // sea-level canals mapped as water only matter where the coastline did not already cut them
    PolySet keepA, keepB;
    for (size_t i = 0; i < waterA.rings.size(); i++) if (mostlyLand(waterA.rings[i])) keepA.add(waterA.rings[i],waterA.tag[i]);
    for (size_t i = 0; i < waterB.rings.size(); i++) if (mostlyLand(waterB.rings[i])) keepB.add(waterB.rings[i], waterB.tag[i]);
    waterA = std::move(keepA); waterB = std::move(keepB); waterA.build(); waterB.build();
    for (const PolySet* water : {&waterA, &waterB}) for (const auto& r : water->rings) {
      addRingCut(cut, r);
      if (std::fabs(area2(r)) * 0.5f > kFarWater) addRingCut(farCut, coarse(r));
    }
    // tunnel corridors where the road is below ground (open trench and covered box). Deep segments (-0.2 m) are
    // trench proper; shallower ramp ends are cut only where the deck sinks within 2 cm of the ground layer under it
    // (pavers -0.035, lawn -0.055, land -0.105), so no strip of ground lies across the carriageway at a portal.
    for (const Way& w : m.ways) {
      if (w.get("pearl") != "road" || w.pts.size() < 2 || !isTunnel(w)) continue;
      float L = wayLength(w), hw = roadHalfWidth(w) + 0.05f;
      std::vector<Vec3> c; std::vector<float> ys;
      float acc = 0;
      for (size_t i = 1; i < w.pts.size(); i++) {
        float l = d2(w.pts[i], w.pts[i - 1]); int n = std::max(1, int(std::ceil(l / 3.f)));
        for (int k = (i == 1 ? 0 : 1); k <= n; k++) { float t = float(k) / n; c.push_back(lerp(w.pts[i - 1], w.pts[i], t)); ys.push_back(wayHeight(w, acc + l * t, L)); }
        acc += l;
      }
      for (size_t i = 1; i < c.size(); i++) {
        Vec3 d = unit(flat(c[i] - c[i - 1])), r = rightOf(d);
        float lo = std::min(ys[i], ys[i - 1]);
        bool deep = lo <= -0.2f;
        if (!deep) {
          float top = -1e9f;
          for (Vec3 p : {c[i - 1], c[i]}) for (float o : {-hw, 0.f, hw}) top = std::max(top, groundTop(p.x + r.x * o, p.z + r.z * o));
          if (lo >= top + 0.02f) continue;
        }
        Vec3 a = c[i - 1] - d * 0.6f, b = c[i] + d * 0.6f;
        Poly q{a - r * hw, b - r * hw, b + r * hw, a + r * hw};
        for (auto& p : q) p.y = 0;
        cut.add(q);
        if (deep) trench.add(q);   // the field and the sea keep the -0.2 m trench
      }
    }
  }
  static int waterKind(const Way& w) {
    std::string wt = w.get("water"), le = w.get("leisure"), am = w.get("amenity");
    if (le == "swimming_pool" || wt == "pool" || wt == "reflecting_pool") return WPool;
    if (am == "fountain") return WFountain;
    if (wt == "canal" || wt == "basin" || wt == "harbour" || wt == "river") return WSeaLevel;
    return WLagoon;
  }
  // 0 none, 1 grass, 2 paved (plaza, parking, pedestrian), 3 road area (asphalt), 4 bare sand, 5 mulch bed, 6 pitch
  static int areaKind(const Way& w) {
    std::string lu = w.get("landuse"), le = w.get("leisure"), na = w.get("natural"), am = w.get("amenity"), hw = w.get("highway");
    if (w.get("man_made") == "bridge" || le == "marina" || na == "reef" || !w.get("place").empty() || na == "water") return 0;
    if (le == "pitch") return 6;
    if (le == "park" || le == "garden" || le == "golf_course" || le == "recreation_ground" || lu == "grass" || lu == "recreation_ground" ||
        lu == "village_green" || lu == "meadow" || na == "wood" || na == "scrub" || na == "grassland" || !w.get("golf").empty() ||
        w.get("surface") == "grass") return 1;
    if (lu == "flowerbed") return 5;
    if (am == "parking" || le == "outdoor_seating" || hw == "pedestrian" || hw == "footway" || am == "marketplace") return 2;
    if (!hw.empty()) return 3;
    if (lu == "construction" || lu == "brownfield" || lu == "industrial" || le == "playground") return 4;
    return 0;
  }
  bool isLand(float x, float z) const { return land.inside(x, z); }
  // Construction and brownfield sites are lawn in the city and stay sand on the mainland. Playgrounds are sand.
  bool bareLawn(const Way& w) const {
    if (qanat::plot(w) || w.get("leisure") == "playground") return false;
    Vec3 c{};
    for (const Vec3& q : w.pts) c += q;
    c = c / float(w.pts.size());
    int li = land.which(c.x, c.z);
    // Retain the existing lawn on the one unrelated mainland site whose
    // classification would change with the corrected vertex mean.
    return !(li >= 0 && land.tag[li] && w.id != 1033914365);
  }
  // The land-use layer that covers a point on land, without footpaths. Highest first, as buildLand stacks them.
  struct Layer { Ground kind; float y; };
  Layer layer(float x, float z) const {
    if (paved.inside(x, z)) return {Ground::Paved, kPlaza};
    if (int i = beds.which(x, z); i >= 0) return beds.tag[i] ? Layer{Ground::Grass, kPitch} : Layer{Ground::Land, kBed};
    if (grass.inside(x, z)) return {Ground::Grass, kGrass};
    int b = bare.which(x, z);
    if (b >= 0 && bare.tag[b]) return {Ground::Grass, kBareLawn};
    if (beach.inside(x, z)) return {Ground::Beach, kBeach};
    return {Ground::Land, b >= 0 ? kBareSand : kLand};
  }
  // highest ground layer Terrain lays at a point, footpath ribbons included
  float groundTop(float x, float z) const {
    if (!isLand(x, z)) return kSea;
    int pw = 0; if (paths.nearest({x, 0, z}, 4.2f, &pw) < pw / 100.f) return kPathEdge;
    return layer(x, z).y;
  }
  // Every footpath that Terrain draws, in map order. Crossings and sidewalks belong to Roads.
  std::vector<Ribbon> ribbons() const {
    std::vector<Ribbon> out;
    for (const Way& w : map.ways) {
      if (w.get("pearl") != "path" || w.pts.size() < 2) continue;
      std::string hw = w.get("highway"), fw = w.get("footway"), tn = w.get("tunnel");
      if (fw == "crossing" || fw == "sidewalk" || hw == "corridor" || (!tn.empty() && tn != "no") || w.get("indoor") == "yes" ||
          motionTagNum(w, "layer", 0) < 0 || isBridge(w)) continue;
      Ribbon r{&w, w.pts, 0.5f * std::clamp(tagFloat(w, "pearl:width", 2.f), 1.2f, 8.f)};
      const bool walk = w.id == verge201::kWalk, crossing = w.id == verge201::kCross;
      const Vec3 m = w.pts[w.pts.size() / 2];
      r.closed = w.closed && w.pts.size() > 2;
      r.edging = grass.inside(m.x, m.z) && !walk && !crossing && w.id != verge201::kWalkSpur;
      if (r.closed) r.pts.push_back(w.pts.front());
      if (park.ok && walk) {
        // The preceding flat segment ends on the first transverse row.
        r.pts.resize(w.pts.size() - 4);
        r.pts.push_back(park.point(park.walk(park.start - 2), park.start - 2));
      } else if (park.ok && crossing) r.pts.clear();
      else if (crossing) {
        // Roads lays the cross band over the kerb-top turf, so the ribbon starts where the road footprint ends
        r.skipRoads = false;
        Vec3 a = w.pts[0], b = w.pts[1]; float L = d2(a, b);
        for (float t = 0; t < L; t += 0.1f) { Vec3 x = lerp(a, b, t / L); if (!roads.onPaved(x.x, x.z, 0.3f)) { r.pts.front() = x; break; } }
      }
      out.push_back(std::move(r));
    }
    return out;
  }
  // Joins the flat end of the Street 201 walk to the first row of its graded garden.
  Poly parkStep(const Ribbon& R) const {
    const Vec3 last = R.pts.back(), side = rightOf(unit(park.beacon - park.before)) * R.half;
    const auto first = park.row(park.start);
    return {last - side, first[2], first[3], last + side};
  }
  // The flat pieces of one ribbon: walk(poly), edge(poly) and length(metres of each drawn segment).
  template <class Walk, class Edge, class Length>
  void ribbonPieces(const Ribbon& R, Walk walk, Edge edge, Length length) const {
    const std::vector<Vec3>& pts = R.pts; const float half = R.half;
    for (size_t i = 1; i < pts.size(); i++) {
      Vec3 a = pts[i - 1], b = pts[i]; float L = d2(a, b); if (L < 0.05f) continue;
      Vec3 m = (a + b) * 0.5f;
      if (R.skipRoads) {
        if (roads.onCarriageway(m.x, m.z, 0)) continue;
        if (roads.onPaved(a.x, a.z, -0.6f) && roads.onPaved(m.x, m.z, -0.6f) && roads.onPaved(b.x, b.z, -0.6f)) continue;
      }
      Vec3 d = flat(b - a) / L, r = rightOf(d);
      walk(Poly{a - r * half, b - r * half, b + r * half, a + r * half});
      if (R.edging) for (int s = -1; s <= 1; s += 2) {
        Vec3 o0 = r * (s * half), o1 = r * (s * (half + kEdging));
        edge(Poly{a + o0, b + o0, b + o1, a + o1});
      }
      length(L);
    }
    for (size_t i = R.closed ? 0 : 1; i + 1 < pts.size(); i++) {  // joints, the seam of a closed path included
      Poly oct; for (int k = 0; k < 8; k++) { float t = k * kPi / 4; oct.push_back(pts[i] + Vec3{std::cos(t), 0, std::sin(t)} * half); }
      walk(oct);
    }
  }
  bool mostlyLand(const std::vector<Vec3>& r) const {
    std::vector<uint32_t> t = Geo::triangulate(r); int on = 0, n = 0;
    for (size_t i = 0; i + 2 < t.size() && n < 24; i += 3) {
      Vec3 c = (r[t[i]] + r[t[i + 1]] + r[t[i + 2]]) / 3.f; n++; if (isLand(c.x, c.z)) on++;
    }
    return n > 0 && on * 3 >= n;
  }
  static void addRingCut(Cutter& into, const std::vector<Vec3>& r) {
    std::vector<uint32_t> t = Geo::triangulate(r);
    for (size_t i = 0; i + 2 < t.size(); i += 3) into.add({r[t[i]], r[t[i + 1]], r[t[i + 2]]});
  }
  bool inTrench(float x, float z) const { return trench.covers(x, z) || roads.inTrench(x, z); }
  // carriageway at any deck height (bridges included)
  bool roadOver(float x, float z) const {
    for (float y : {0.f, 1.8f, 3.6f, 5.4f, 7.2f}) if (roads.onCarriageway(x, z, y)) return true;
    return false;
  }
};

// ---------------------------------------------------------------- colours
const Color kCoffee{0.24f, 0.17f, 0.12f};
const Color kCream{0.90f, 0.86f, 0.77f};
const Color kQuayStone{0.84f, 0.80f, 0.72f};
const Color kWetStone{0.50f, 0.50f, 0.45f};
const Color kTerracotta{0.74f, 0.45f, 0.37f};
const Color kRock{0.66f, 0.62f, 0.55f};
const Color kSandDry{0.93f, 0.86f, 0.70f};
const Color kSandWet{0.70f, 0.61f, 0.47f};
}  // namespace terrain_detail

using namespace terrain_detail;

// ---------------------------------------------------------------- instanced templates
namespace terrain {
Mesh makeRailPanel(int lod) {
  Geo g; const float L = kRailPanel;
  if (lod > 0) {
    g.box({0, 0.98f, -L / 2}, {0.05f, 0.05f, L}, kCoffee, Metal);
    g.box({0, 0.12f, -L / 2}, {0.04f, 0.04f, L}, kCoffee, Metal);
    g.quad({0, 0.14f, 0}, {0, 0.14f, -L}, {0, 0.96f, -L}, {0, 0.96f, 0}, mulc(kCoffee, 0.8f), Metal);
    g.box({0, 0.52f, -0.03f}, {0.05f, 1.04f, 0.05f}, kCoffee, Metal);
    return std::move(g.m);
  }
  g.box({0, 0.985f, -L / 2}, {0.065f, 0.045f, L}, kCoffee, Metal);   // flat handrail
  g.box({0, 0.84f, -L / 2}, {0.035f, 0.03f, L}, kCoffee, Metal);
  g.box({0, 0.12f, -L / 2}, {0.04f, 0.035f, L}, kCoffee, Metal);
  g.box({0, 0.52f, -0.03f}, {0.055f, 1.04f, 0.055f}, kCoffee, Metal); // post
  g.sphere({0, 1.03f, -0.03f}, {0.045f, 0.04f, 0.045f}, kCoffee, Metal, 6, 4);
  int loops = 10; float step = (L - 0.06f) / loops;
  for (int k = 0; k < loops; k++) {
    float z = -0.03f - step * (k + 0.5f);
    Geo::Mark mk = g.mark();
    g.torus({0, 0, 0}, {1, 0, 0}, 0.095f, 0.011f, kCoffee, Metal, 10, 4);
    g.transform(mk, {0, 0.47f, z}, 0, 0, 0, {1, 3.1f, 1});
    // small scroll circle under the handrail between loops
    g.torus({0, 0.90f, z - step * 0.5f}, {1, 0, 0}, 0.045f, 0.008f, kCoffee, Metal, 8, 3);
  }
  return std::move(g.m);
}
Mesh makeQuayPier() {
  Geo g;
  g.box({0, 0.06f, 0}, {0.50f, 0.12f, 0.50f}, mulc(kCream, 0.95f), Stone);
  g.box({0, 0.62f, 0}, {0.42f, 1.0f, 0.42f}, kCream, Stone);
  g.box({0, 1.16f, 0}, {0.52f, 0.08f, 0.52f}, mulc(kCream, 1.03f), Stone);
  g.box({0, 1.23f, 0}, {0.36f, 0.06f, 0.36f}, kCream, Stone);
  return std::move(g.m);
}
Mesh makeBaluster() {
  Geo g;
  g.box({0, 0.04f, 0}, {0.17f, 0.08f, 0.17f}, kCream, Stone);
  g.cone({0, 0.08f, 0}, {0, 0.30f, 0}, 0.05f, 0.085f, kCream, Stone, 8);
  g.cone({0, 0.30f, 0}, {0, 0.50f, 0}, 0.085f, 0.04f, kCream, Stone, 8);
  g.cone({0, 0.50f, 0}, {0, 0.56f, 0}, 0.04f, 0.06f, kCream, Stone, 8);
  g.box({0, 0.59f, 0}, {0.15f, 0.06f, 0.15f}, kCream, Stone);
  return std::move(g.m);
}
Mesh makeRock(int variant) {
  Geo g; g.sphere({0, 0, 0}, {0.85f, 0.55f, 0.7f}, kRock, Stone, 7, 5);
  for (Vertex& v : g.m.v) {
    float k = 0.78f + 0.44f * hf(int(v.p.x * 40), int(v.p.y * 40) + variant * 131, int(v.p.z * 40));
    v.p = v.p * k; v.c = mulc(kRock, 0.86f + 0.22f * hf(int(v.p.x * 9), variant, int(v.p.z * 9)));
  }
  for (Vertex& v : g.m.v) v.n = {0, 0, 0};
  for (size_t i = 0; i + 2 < g.m.i.size(); i += 3) {
    Vertex &a = g.m.v[g.m.i[i]], &b = g.m.v[g.m.i[i + 1]], &c = g.m.v[g.m.i[i + 2]];
    Vec3 n = cross(b.p - a.p, c.p - a.p); a.n += n; b.n += n; c.n += n;
  }
  for (Vertex& v : g.m.v) v.n = unit(v.n);
  return std::move(g.m);
}
}  // namespace terrain

namespace terrain_detail {
using terrain::kRailPanel;
// ---------------------------------------------------------------- builder
struct Builder {
  World& W; Scene& scene; TerrainStats st;
  Sink near{kChunk, 0, kNearFar, {}}, farG{kFarChunk, kFarNear, 16000.f, {}}, water{kSeaBlock, 0, 24000.f, {}}, detail{kChunk, 0, 900.f, {}};
  struct Inst { int kind; Vec3 p; float yaw, pitch; Vec3 scale; Color tint; };
  std::vector<Inst> inst;     // 0 rail near/far, 1 pier, 2 baluster, 3..5 rock
  std::vector<std::pair<Vec3, float>> bridgeEnds;   // footbridge landings (centre, radius) keep railings clear
  Builder(World& w, Scene& s) : W(w), scene(s) {}

  // The far sheet lies above lagoon and canal water, so it would fill them in. It leaves out what can be seen from
  // beyond its range: canals and ponds. Small basins and tunnel ramps would cost triangles for a few pixels.
  void farGround(const Poly& P, float y, const Paint& pt) {
    std::vector<Poly> pieces; W.farCut.apply(P, pieces);
    for (const Poly& q : pieces) emitChunked(farG, q, y - kFarDrop, pt);
  }
  void ground(const Poly& P, float y, const Paint& pt, bool far = true) {
    std::vector<Poly> pieces; W.cut.apply(P, pieces);
    for (const Poly& q : pieces) emitChunked(near, q, y, pt);
    if (far) farGround(P, y, pt);
  }
  void groundRing(const std::vector<Vec3>& ring, float y, const Paint& pt, bool far = true, float subCell = 0,
                  const Cutter* inset = nullptr) {
    std::vector<uint32_t> t = Geo::triangulate(ring);
    for (size_t i = 0; i + 2 < t.size(); i += 3) {
      Poly tri{ring[t[i]], ring[t[i + 1]], ring[t[i + 2]]};
      if (subCell > 0) {  // subdivide for tint variation (beaches)
        Sink tmp{subCell, 0, 0, {}};
        float x0 = 1e30f, x1 = -1e30f, z0 = 1e30f, z1 = -1e30f;
        for (const Vec3& q : tri) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
        for (int cx = int(std::floor(x0 / subCell)); cx <= int(std::floor(x1 / subCell)); cx++) {
          Poly a = clipAxis(clipAxis(tri, 0, cx * subCell, true), 0, (cx + 1) * subCell, false); if (a.size() < 3) continue;
          for (int cz = int(std::floor(z0 / subCell)); cz <= int(std::floor(z1 / subCell)); cz++) {
            Poly b = clipAxis(clipAxis(a, 1, cz * subCell, true), 1, (cz + 1) * subCell, false);
            if (b.size() < 3) continue;
            if (!inset) ground(b, y, pt, false);
            else {
              std::vector<Poly> pieces;
              inset->apply(b, pieces);
              for (const auto& piece : pieces) ground(piece, y, pt, false);
            }
          }
        }
        if (far) farGround(tri, y, pt);
      } else ground(tri, y, pt, far);
    }
  }

  void parkGarden(const Way& w, const Paint& grass) {
    const auto& g = W.park;
    // Cut only this garden's detail layer. Far ground and the island below
    // remain intact. The two transverse ends key into the driveway aprons.
    Cutter inset;
    inset.add({g.point(-4.5f,g.start),g.point(g.back,g.start),g.point(g.back,g.end),g.point(-4.5f,g.end)});
    groundRing(w.pts, kGrass, grass, true, 5.f, &inset);
    Geo& mesh = near.at(g.centre.x,g.centre.z);
    for (bool farSide : {false,true}) {
      auto stations = g.stations(farSide);
      std::vector<Poly> rows;
      for (float t : stations) rows.push_back(g.row(t));
      auto vertex = [&](size_t i, size_t j, const Paint& p) {
        const auto& r = rows[i];
        Vec3 d = r[std::min(j+1,r.size()-1)] - r[j ? j-1 : j];
        Vec3 f = rows[std::min(i+1,rows.size()-1)][j] - rows[i ? i-1 : i][j];
        Vec3 q = r[j];
        float edge=std::min({g.back-g.u(q),g.s(q)-g.start,g.end-g.s(q)});
        Color colour=lerp(paintAt(p,q.x,q.z),g.tint(q,p.mat),g.smooth(edge/2));
        mesh.vtx(q,unit(cross(d,f)),q.x*p.uv,q.z*p.uv,colour,p.mat);
      };
      for (size_t i=1; i<rows.size(); ++i) {
        float mid = (stations[i-1]+stations[i])*.5f;
        for (size_t j=0; j+1<rows[i].size(); ++j) {
          bool crossPath = j<2 && std::abs(mid-g.s(g.beacon)) < verge201::kCrossHalf;
          Paint p = grass;
          if (crossPath || (!farSide && j==2))
            p = {verge201::kDust, crossPath ? Sand : Pavers, .6f, .05f, 54};
          uint32_t k = uint32_t(mesh.m.v.size());
          vertex(i-1,j,p); vertex(i-1,j+1,p); vertex(i,j+1,p); vertex(i,j,p);
          mesh.quad4(k,k+1,k+2,k+3);
        }
      }
    }
  }

  // ---------- land and landuse
  void buildLand() {
    for (size_t i = 0; i < W.land.rings.size(); i++) {
      bool mainland = W.land.tag[i];
      Paint p = mainland ? Paint{{0.80f, 0.71f, 0.56f}, Sand, 0.25f, 0.12f, 11, 0.02f} : Paint{{0.80f, 0.74f, 0.65f}, Pavers, 0.5f, 0.05f, 12, 0.03f};
      groundRing(W.land.rings[i], kLand, p);
    }
    for (const Way& w : W.map.ways) {
      std::string k = w.get("pearl");
      if (!w.closed || w.pts.size() < 3) continue;
      if (k == "beach") { groundRing(w.pts, kBeach, Paint{kSandDry, Sand, 0.3f, 0.16f, 21, 0.07f}, true, 12.f); st.areas++; continue; }
      if (k != "area" && k != "plaza") continue;
      int a = World::areaKind(w); if (!a) continue;
      st.areas++;
      uint32_t h = hash3(int(w.id & 0xffffff), 3, 9);
      float v = 0.9f + 0.2f * float(h & 255) / 255.f;
      switch (a) {
        case 1:
          if (qanat::garden(w)) {
            // The irrigated strips end at the compound line. Keep the slight mottling
            // local to the two gardens rather than subdividing every lawn on the island.
            Paint lawn{verge201::kLawn, Grass, .5f, .18f, 61, .092f};
            if (W.park.ok && w.id==verge201::kPark) parkGarden(w,lawn);
            else groundRing(w.pts, kGrass, lawn, true, 5.f);
          } else groundRing(w.pts, kGrass, Paint{{0.50f * v, 0.70f * v, 0.32f}, Grass, 0.5f, 0.14f, 31, 0.05f});
          break;
        case 6: groundRing(w.pts, kPitch, Paint{{0.42f, 0.66f, 0.30f}, Grass, 0.5f, 0.05f, 32}); break;
        case 2: groundRing(w.pts, kPlaza, Paint{{0.74f * v, 0.70f * v, 0.65f * v}, Pavers, 0.5f, 0.04f, 33}); break;
        case 3: groundRing(w.pts, kPlaza, Paint{{0.44f, 0.44f, 0.45f}, Asphalt, 0.25f, 0.05f, 34}); break;
        case 4: {
          if (qanat::plot(w)) {
            Color fill = w.id == 1081750227 ? Color{.79f, .692f, .55f} : Color{.815f, .732f, .614f};
            groundRing(w.pts, kBareSand, Paint{fill, Sand, .32f, .105f, 73, .053f}, true, 9.f);
          } else if (!W.bareLawn(w)) {
            groundRing(w.pts, kBareSand, Paint{{0.80f, 0.71f, 0.55f}, Sand, 0.25f, 0.1f, 35});
          } else groundRing(w.pts, kBareLawn, Paint{{0.48f * v, 0.69f * v, 0.31f}, Grass, 0.5f, 0.16f, 37, 0.04f});
          break;
        }
        case 5: groundRing(w.pts, kBed, Paint{{0.36f, 0.27f, 0.20f}, Sand, 0.5f, 0.1f, 36}, false); break;
      }
    }
  }

  // ---------- sea: cells that are not wholly land, plus canal cuts; corridors removed
  void buildSea() {
    std::unordered_map<int64_t, char> cells;
    auto mark = [&](Vec3 a, Vec3 b) {
      int x0 = int(std::floor(std::min(a.x, b.x) / kSeaCell)), x1 = int(std::floor(std::max(a.x, b.x) / kSeaCell));
      int z0 = int(std::floor(std::min(a.z, b.z) / kSeaCell)), z1 = int(std::floor(std::max(a.z, b.z) / kSeaCell));
      for (int x = x0; x <= x1; x++) for (int z = z0; z <= z1; z++) cells[EdgeGrid::key(x, z)] = 1;
    };
    for (const auto& r : W.land.rings) for (size_t i = 0; i < r.size(); i++) mark(r[i], r[(i + 1) % r.size()]);
    for (const auto& r : W.waterA.rings) for (size_t i = 0; i < r.size(); i++) mark(r[i], r[(i + 1) % r.size()]);
    int cx0 = int(std::floor(kBoxX0 / kSeaCell)), cx1 = int(std::floor((kBoxX1 - 1) / kSeaCell));
    int cz0 = int(std::floor(kBoxZ0 / kSeaCell)), cz1 = int(std::floor((kBoxZ1 - 1) / kSeaCell));
    Paint sea{{0.30f, 0.52f, 0.52f}, Water, 0.05f};
    for (int cx = cx0; cx <= cx1; cx++) for (int cz = cz0; cz <= cz1; cz++) {
      float x0 = cx * kSeaCell, z0 = cz * kSeaCell;
      bool edge = cells.count(EdgeGrid::key(cx, cz));
      if (!edge && W.isLand(x0 + kSeaCell * 0.5f, z0 + kSeaCell * 0.5f)) continue;
      Poly q{{x0, 0, z0}, {x0 + kSeaCell, 0, z0}, {x0 + kSeaCell, 0, z0 + kSeaCell}, {x0, 0, z0 + kSeaCell}};
      std::vector<Poly> pieces; W.trench.apply(q, pieces);
      if (pieces.size() != 1) st.trenchCuts++;
      for (const Poly& p : pieces) emitUp(water.at(x0 + 1, z0 + 1), p, kSea, sea);
    }
    // open sea beyond the box to the horizon
    Geo& g = water.at(-1e5f, -1e5f);
    const float R = 16000;
    Poly rings[4] = {{{-R, 0, -R}, {R, 0, -R}, {R, 0, kBoxZ0}, {-R, 0, kBoxZ0}}, {{-R, 0, kBoxZ1}, {R, 0, kBoxZ1}, {R, 0, R}, {-R, 0, R}},
                     {{-R, 0, kBoxZ0}, {kBoxX0, 0, kBoxZ0}, {kBoxX0, 0, kBoxZ1}, {-R, 0, kBoxZ1}}, {{kBoxX1, 0, kBoxZ0}, {R, 0, kBoxZ0}, {R, 0, kBoxZ1}, {kBoxX1, 0, kBoxZ1}}};
    for (auto& p : rings) emitUp(g, p, kSea, sea);
  }

  // ---------- shore
  struct CEdge { Vec3 a, b, out; int cls; bool rail; bool mainland; float across; bool qanat=false; };   // cls 0 quay 1 armour 2 beach
  float acrossWater(Vec3 m, Vec3 out) const {
    for (float d = 2.f; d < 170.f; d += 3.f) { Vec3 q = m + out * d; if (W.isLand(q.x, q.z) && !W.cut.covers(q.x, q.z)) return d; }
    return 999.f;
  }
  void buildShore() {
    for (size_t ri = 0; ri < W.land.rings.size(); ri++) {
      const auto& r = W.land.rings[ri]; bool mainland = W.land.tag[ri];
      std::vector<CEdge> run;
      auto flush = [&]() { if (!run.empty()) emitRun(run); run.clear(); };
      for (size_t i = 0; i < r.size(); i++) {
        Vec3 a = r[i], b = r[(i + 1) % r.size()]; float L = d2(a, b);
        bool frame = (std::fabs(a.x - b.x) < 0.5f && (std::fabs(a.x - kBoxX0) < 1 || std::fabs(a.x - kBoxX1) < 1)) ||
                     (std::fabs(a.z - b.z) < 0.5f && (std::fabs(a.z - kBoxZ0) < 1 || std::fabs(a.z - kBoxZ1) < 1));
        if (L < 0.05f || frame) { flush(); continue; }
        Vec3 d = flat(b - a) / L, n = rightOf(d), m = (a + b) * 0.5f;
        Vec3 p1 = m + n * 0.7f, p2 = m - n * 0.7f;
        bool l1 = W.isLand(p1.x, p1.z), l2 = W.isLand(p2.x, p2.z);
        if (l1 == l2) { flush(); continue; }   // internal seam of a cut ring
        Vec3 out = l1 ? -n : n;
        CEdge e{a, b, out, 1, false, mainland, 999.f};
        float bd = W.beachEdges.nearest(m, 10.f);
        Vec3 inl = m - out * 3.f;
        if (bd < 8.f || W.beach.inside(inl.x, inl.z)) e.cls = 2;
        else { e.across = acrossWater(m, out); e.cls = e.across < 160.f ? 0 : 1; }
        e.rail = e.cls == 0 && !mainland;
        st.coastEdges++; st.coastKm += L / 1000.f;
        if (!run.empty() && run.back().cls != e.cls) flush();
        run.push_back(e);
      }
      flush();
    }
    // sea-level canals cut from the land: quay walls facing into the water
    for (size_t ri=0; ri<W.waterA.rings.size(); ++ri) {
      const auto& r = W.waterA.rings[ri];
      float s = area2(r) > 0 ? 1.f : -1.f; std::vector<CEdge> run;
      for (size_t i = 0; i < r.size(); i++) {
        Vec3 a = r[i], b = r[(i + 1) % r.size()]; float L = d2(a, b); if (L < 0.05f) { if (!run.empty()) emitRun(run); run.clear(); continue; }
        Vec3 inw = rightOf(flat(b - a) / L) * s, m = (a + b) * 0.5f, landP = m - inw * 0.7f;
        if (!W.isLand(landP.x, landP.z) || W.cut.covers(landP.x, landP.z)) { if (!run.empty()) emitRun(run); run.clear(); continue; }
        CEdge e{a, b, inw, 0, !W.land.tag[std::max(0, W.land.which(landP.x, landP.z))], false, 30.f, W.waterA.tag[ri]!=0};
        st.coastEdges++; st.coastKm += L / 1000.f; run.push_back(e);
      }
      if (!run.empty()) emitRun(run);
      st.canalCuts++;
    }
  }
  void emitRun(const std::vector<CEdge>& run) {
    int cls = run[0].cls;
    if (cls == 0) { for (const CEdge& e : run) quay(e); railRun(run); return; }
    // sample the run polyline every ~2 m with averaged outward normals
    std::vector<Vec3> P, N;
    for (size_t k = 0; k < run.size(); k++) {
      const CEdge& e = run[k]; float L = d2(e.a, e.b); int n = std::max(1, int(std::ceil(L / (cls == 2 ? 3.f : 2.f))));
      for (int j = (k == 0 ? 0 : 1); j <= n; j++) {
        float t = float(j) / n; Vec3 o = e.out;
        if (j == 0 && k > 0) o = unit(o + run[k - 1].out);
        if (j == n && k + 1 < run.size()) o = unit(o + run[k + 1].out);
        P.push_back(lerp(e.a, e.b, t)); N.push_back(o);
      }
    }
    if (P.size() < 2) return;
    bool pearlCoast = !run[0].mainland;
    if (cls == 1) {
      st.armourEdges += run.size();
      static const float dCol[6] = {0.f, 1.1f, 2.4f, 3.7f, 5.0f, 6.4f};
      int cols = pearlCoast ? 6 : 2;
      std::vector<std::vector<Vec3>> G; std::vector<std::vector<Color>> C;
      for (size_t i = 0; i < P.size(); i++) {
        std::vector<Vec3> row; std::vector<Color> cr;
        for (int j = 0; j < cols; j++) {
          float dd = pearlCoast ? dCol[j] : (j ? 6.4f : 0.f), t = dd / 6.4f;
          float y = -0.13f + (-2.75f + 0.13f) * t;
          float nz = j == 0 ? 0.f : (hf(int(P[i].x * 2), int(P[i].z * 2), j) - 0.5f) * 0.55f * (pearlCoast ? 1.f : 0.f);
          Vec3 q = P[i] + N[i] * (dd + (j ? nz * 0.6f : 0.f)); q.y = y + (j ? nz : 0.f);
          row.push_back(q);
          float sh = 0.82f + 0.3f * hf(int(q.x * 3), int(q.z * 3), 77);
          cr.push_back(q.y < -1.35f ? mulc(kWetStone, sh) : mulc(kRock, sh));
        }
        G.push_back(row); C.push_back(cr);
      }
      gridStrip(detailAt(P[P.size() / 2]), G, C, Stone, 0.5f, kUp);
      if (pearlCoast) {
        float acc = 0;
        for (size_t i = 1; i < P.size(); i++) {
          acc += d2(P[i], P[i - 1]);
          if (acc < 2.3f) continue;
          acc = 0; uint32_t h = hash3(int(P[i].x * 7), int(P[i].z * 7), 5);
          float sc = 0.75f + 0.6f * float(h & 255) / 255.f;
          Vec3 q = P[i] + N[i] * (0.9f + 1.2f * float((h >> 8) & 255) / 255.f); q.y = -0.35f - 0.25f * float((h >> 16) & 255) / 255.f;
          if (W.roads.onPaved(q.x, q.z, 1.5f) || W.roadOver(q.x, q.z)) continue;   // never under a carriageway or deck end
          inst.push_back({3 + int(h % 3), q, float(h >> 3 & 1023) * 0.0061f, 0.25f * (float((h >> 12) & 255) / 255.f - 0.5f), {sc, sc * 0.9f, sc}, {1, 1, 1}});
          st.rocks++;
        }
      }
    } else {
      st.beachEdges += run.size();
      static const float dCol[7] = {0.f, 3.f, 6.f, 8.6f, 10.5f, 13.f, 16.f};
      static const float yCol[7] = {-0.085f, -0.30f, -0.74f, -1.16f, -1.50f, -1.92f, -2.45f};
      std::vector<std::vector<Vec3>> G, F; std::vector<std::vector<Color>> C, FC;
      for (size_t i = 0; i < P.size(); i++) {
        std::vector<Vec3> row; std::vector<Color> cr;
        float wob = 0.6f * std::sin(P[i].x * 0.11f + P[i].z * 0.07f) + 0.4f * std::sin(P[i].x * 0.031f - P[i].z * 0.05f);
        for (int j = 0; j < 7; j++) {
          Vec3 q = P[i] + N[i] * (dCol[j] + (j >= 3 ? wob : 0.f)); q.y = yCol[j];
          row.push_back(q);
          float sh = 0.92f + 0.14f * fbm(q.x * 0.08f, q.z * 0.08f, 41);
          cr.push_back(j >= 3 ? mulc(kSandWet, sh) : (j == 2 ? mulc(lerp(kSandDry, kSandWet, 0.35f), sh) : mulc(kSandDry, sh)));
        }
        G.push_back(row); C.push_back(cr);
        Vec3 f0 = P[i] + N[i] * (10.0f + wob), f1 = P[i] + N[i] * (10.75f + wob + 0.25f * std::sin(P[i].x * 0.4f));
        f0.y = f1.y = kSea + 0.008f;
        F.push_back({f0, f1}); FC.push_back({{0.97f, 0.97f, 0.94f}, {0.9f, 0.93f, 0.9f}});
      }
      Geo& g = detailAt(P[P.size() / 2]);
      gridStrip(g, G, C, Sand, 0.3f, kUp);
      gridStrip(g, F, FC, Sand, 0.5f, kUp);
    }
  }
  Geo& detailAt(Vec3 p) { return near.at(p.x, p.z); }
  // stone canal edging: coping on the land edge, a vertical wall down below the water, wet band at the waterline
  void quay(const CEdge& e) {
    st.quayEdges++; st.quayKm += d2(e.a, e.b) / 1000.f;
    Geo& g = detailAt((e.a + e.b) * 0.5f);
    Vec3 o = e.out, a = e.a, b = e.b; float L = d2(a, b);
    auto at = [&](Vec3 p, float d, float y) { Vec3 q = p + o * d; q.y = y; return q; };
    // coping slab (0.5 m, slightly proud), lip, wall, wet band
    quadN(g, at(a, -0.45f, -0.03f), at(b, -0.45f, -0.03f), at(b, 0.05f, -0.03f), at(a, 0.05f, -0.03f), kUp, kCream, Stone, 0, L, 0, 0.5f, kCream);
    quadN(g, at(a, 0.05f, -0.03f), at(b, 0.05f, -0.03f), at(b, 0.05f, -0.15f), at(a, 0.05f, -0.15f), o, kCream, Stone, 0, L, 0, 0.12f, kCream);
    if (e.qanat) canal::quay(g,a,b,o);
    else {
      quadN(g, at(a, 0.f, -0.15f), at(b, 0.f, -0.15f), at(b, 0.f, -1.30f), at(a, 0.f, -1.30f), o, kQuayStone, Stone, 0, L, 0.1f, 1.2f, kQuayStone);
      quadN(g, at(a, 0.f, -1.30f), at(b, 0.f, -1.30f), at(b, 0.f, -2.6f), at(a, 0.f, -2.6f), o, mulc(kWetStone, 1.1f), Stone, 0, L, 1.2f, 2.5f, kWetStone);
    }
    // underside of the coping lip
    quadN(g, at(a, 0.f, -0.15f), at(b, 0.f, -0.15f), at(b, 0.05f, -0.15f), at(a, 0.05f, -0.15f), -kUp, mulc(kCream, 0.7f), Stone, 0, L, 0, 0.05f, mulc(kCream, 0.7f));
  }
  // cast iron railing panels on the coping, stone piers every fourth panel; never over roads, drives, footbridges or buildings
  bool railBlocked(Vec3 p, Vec3 o) const {
    for (float d : {0.f, -1.2f, -2.6f}) {
      Vec3 q = p + o * d;
      if (W.roadOver(q.x, q.z) || W.roads.onPaved(q.x, q.z, -2.6f) || W.inTrench(q.x, q.z) || W.buildings.inside(q.x, q.z)) return true;
    }
    for (auto& [c, r] : bridgeEnds) if (d2(c, p) < r) return true;
    return false;
  }
  void railRun(const std::vector<CEdge>& run) {
    if (!run[0].rail) return;
    std::vector<Vec3> P, O; float total = 0;
    for (size_t k = 0; k < run.size(); k++) {
      if (k == 0) { P.push_back(run[k].a - run[k].out * 0.22f); O.push_back(run[k].out); }
      P.push_back(run[k].b - run[k].out * 0.22f); O.push_back(run[k].out); total += d2(run[k].a, run[k].b);
    }
    if (total < 3.f) return;
    std::vector<float> cum{0}; for (size_t i = 1; i < P.size(); i++) cum.push_back(cum.back() + d2(P[i], P[i - 1]));
    auto pointAt = [&](float s, Vec3& o) { size_t i = 1; while (i + 1 < P.size() && cum[i] < s) i++; float l = cum[i] - cum[i - 1]; float t = l > 1e-4f ? std::clamp((s - cum[i - 1]) / l, 0.f, 1.f) : 0.f; o = O[i]; return lerp(P[i - 1], P[i], t); };
    int n = std::max(1, int(std::floor(cum.back() / kRailPanel)));
    float step = cum.back() / n; int placed = 0; bool prevOk = false;
    for (int k = 0; k < n; k++) {
      Vec3 o0, o1, om; Vec3 a = pointAt(k * step, o0), b = pointAt((k + 1) * step, o1), m = pointAt((k + 0.5f) * step, om);
      bool ok = !railBlocked(a, o0) && !railBlocked(b, o1) && !railBlocked(m, om);
      if (ok) {
        Vec3 d = flat(b - a); float L = length(d); if (L < 0.3f) continue;
        a.y = -0.03f;
        inst.push_back({0, a, yawOf(d / L), 0, {1, 1, L / kRailPanel}, {1, 1, 1}});
        st.railPanels++; st.railKm += L / 1000.f;
        if (!prevOk || placed % 4 == 0) { inst.push_back({1, a, yawOf(d / L), 0, {1, 1, 1}, {1, 1, 1}}); st.piers++; }
        placed++;
      } else if (prevOk) { Vec3 q = a; q.y = -0.03f; inst.push_back({1, q, yawOf(unit(flat(b - a))), 0, {1, 1, 1}, {1, 1, 1}}); st.piers++; }
      prevOk = ok;
    }
    if (prevOk) { Vec3 o; Vec3 q = pointAt(cum.back(), o); q.y = -0.03f; inst.push_back({1, q, 0, 0, {1, 1, 1}, {1, 1, 1}}); st.piers++; }
  }

  // ---------- inland lagoons, ponds, pools and fountains
  void clockLip(const Poly& ring) {
    constexpr float top = .325f, width = .18f;
    const float side = area2(ring) > 0 ? -1.f : 1.f;
    const size_t n = ring.size();
    auto outward = [&](size_t i) { return rightOf(unit(flat(ring[(i + 1) % n] - ring[i]))) * side; };
    // Shared mitres keep the narrow coping outside the water, even in the planting notches.
    Poly outer(n);
    for (size_t i = 0; i < n; ++i) {
      Vec3 u = outward((i + n - 1) % n), v = outward(i);
      outer[i] = flat(ring[i]) + kUp * top + (u + v) * (width / std::max(.25f, 1.f + dot(u, v)));
    }
    for (size_t i = 0; i < n; ++i) {
      size_t j = (i + 1) % n;
      Vec3 a = flat(ring[i]) + kUp * top, b = flat(ring[j]) + kUp * top, c = outer[j], d = outer[i];
      Geo& g = detailAt(a);
      float L = d2(a, b);
      quadN(g, a, b, c, d, kUp, kCream, Stone, 0, L, 0, width, kCream);
      Vec3 drop = kUp * (top - kLand);
      quadN(g, d, c, c - drop, d - drop, outward(i), kCream, Stone, 0, L, 0, drop.y, kQuayStone);
      quadN(g, a, b, b - drop, a - drop, -outward(i), kCream, Stone, 0, L, 0, drop.y, kQuayStone);
    }
  }

  void buildInlandWater() {
    Paint lagoon{{0.32f, 0.72f, 0.70f}, Water, 0.05f}, pool{{0.36f, 0.74f, 0.86f}, Water, 0.2f};
    for (size_t ri = 0; ri < W.waterB.rings.size(); ++ri) {
      const auto& r = W.waterB.rings[ri];
      const bool clock = W.waterB.tag[ri];
      st.inlandWater++;
      std::vector<uint32_t> t = Geo::triangulate(r);
      for (size_t i = 0; i + 2 < t.size(); i += 3)
        emitChunked(water, {r[t[i]], r[t[i + 1]], r[t[i + 2]]}, clock ? kClockWater : kLagoon, clock ? pool : lagoon);
      if (clock) { clockLip(r); continue; }
      float s = area2(r) > 0 ? 1.f : -1.f;
      for (size_t i = 0; i < r.size(); i++) {
        Vec3 a = r[i], b = r[(i + 1) % r.size()]; float L = d2(a, b); if (L < 0.05f) continue;
        Vec3 inw = rightOf(flat(b - a) / L) * s; Geo& g = detailAt(a);
        auto at = [&](Vec3 p, float d, float y) { Vec3 q = p + inw * d; q.y = y; return q; };
        quadN(g, at(a, -0.3f, -0.03f), at(b, -0.3f, -0.03f), at(b, 0.f, -0.03f), at(a, 0.f, -0.03f), kUp, kCream, Stone, 0, L, 0, 0.3f, kCream);
        quadN(g, at(a, 0.f, -0.03f), at(b, 0.f, -0.03f), at(b, 0.f, -0.45f), at(a, 0.f, -0.45f), inw, kQuayStone, Stone, 0, L, 0, 0.4f, mulc(kQuayStone, 0.8f));
        quadN(g, at(a, 0.f, -0.45f), at(b, 0.f, -0.45f), at(b, 3.f, -1.2f), at(a, 3.f, -1.2f), kUp, kSandWet, Sand, 0, L, 0, 3.f, kSandWet);
      }
    }
    for (size_t ri = 0; ri < W.waterC.rings.size(); ri++) {
      const auto& r = W.waterC.rings[ri]; bool fountain = W.waterC.tag[ri] == WFountain;
      if (fountain) st.inlandWater++; else st.pools++;
      if (fountain && W.fountains.build(scene, ri)) continue;
      if (!fountain && W.fasht.owns(ri)) { fashtbasin::build(scene, W.fasht); continue; }  // replaces the generic pool
      float wy = fountain ? kFountain : kPool, top = fountain ? 0.44f : 0.035f;
      std::vector<uint32_t> t = Geo::triangulate(r);
      for (size_t i = 0; i + 2 < t.size(); i += 3) emitChunked(water, {r[t[i]], r[t[i + 1]], r[t[i + 2]]}, wy, fountain ? lagoon : pool);
      float s = area2(r) > 0 ? 1.f : -1.f;
      for (size_t i = 0; i < r.size(); i++) {
        Vec3 a = r[i], b = r[(i + 1) % r.size()]; float L = d2(a, b); if (L < 0.05f) continue;
        Vec3 out = -rightOf(flat(b - a) / L) * s; Geo& g = detailAt(a);
        auto at = [&](Vec3 p, float d, float y) { Vec3 q = p + out * d; q.y = y; return q; };
        float w = fountain ? 0.35f : 0.3f;
        quadN(g, at(a, 0.f, top), at(b, 0.f, top), at(b, w, top), at(a, w, top), kUp, kCream, Stone, 0, L, 0, w, kCream);
        quadN(g, at(a, w, top), at(b, w, top), at(b, w, kLand), at(a, w, kLand), out, kCream, Stone, 0, L, 0, top - kLand, mulc(kCream, 0.85f));
        quadN(g, at(a, 0.f, top), at(b, 0.f, top), at(b, 0.f, wy - 0.25f), at(a, 0.f, wy - 0.25f), -out, mulc(kCream, 0.9f), Tile, 0, L, 0, 0.4f, {0.55f, 0.75f, 0.85f});
      }
    }
  }

  // ---------- breakwaters (articulated rock armour ridge)
  void buildBreakwaters() {
    static const float dCol[9] = {-7.f, -4.8f, -2.8f, -1.3f, 0.f, 1.3f, 2.8f, 4.8f, 7.f};
    for (const Way& w : W.map.ways) {
      if (w.get("pearl") != "line" || w.get("man_made") != "breakwater" || w.pts.size() < 2) continue;
      st.breakwaters++;
      std::vector<Vec3> P, N;
      for (size_t i = 1; i < w.pts.size(); i++) {
        Vec3 a = w.pts[i - 1], b = w.pts[i]; float L = d2(a, b); if (L < 0.05f) continue;
        Vec3 n = rightOf(flat(b - a) / L); int k = std::max(1, int(std::ceil(L / 2.f)));
        for (int j = (P.empty() ? 0 : 1); j <= k; j++) { P.push_back(lerp(a, b, float(j) / k)); N.push_back(n); }
      }
      if (P.size() < 2) continue;
      std::vector<std::vector<Vec3>> G; std::vector<std::vector<Color>> C;
      for (size_t i = 0; i < P.size(); i++) {
        std::vector<Vec3> row; std::vector<Color> cr;
        for (int j = 0; j < 9; j++) {
          float d = dCol[j], ad = std::fabs(d), y = ad <= 1.3f ? 0.75f : 0.75f - (ad - 1.3f) / 5.7f * 3.5f;
          float nz = (ad > 0.5f && ad < 6.9f) ? (hf(int(P[i].x * 2), int(P[i].z * 2), j) - 0.5f) * 0.6f : 0.f;
          Vec3 q = P[i] + N[i] * (d + nz * 0.5f); q.y = y + nz; row.push_back(q);
          float sh = 0.82f + 0.3f * hf(int(q.x * 3), int(q.z * 3), 78);
          cr.push_back(q.y < -1.35f ? mulc(kWetStone, sh) : mulc(kRock, sh));
        }
        G.push_back(row); C.push_back(cr);
      }
      gridStrip(detailAt(P[P.size() / 2]), G, C, Stone, 0.5f, kUp);
      for (size_t i = 1; i < P.size(); i += 1) for (int side = -1; side <= 1; side += 2) {
        uint32_t h = hash3(int(P[i].x * 5), int(P[i].z * 5), side + 9); if (h % 3 == 0) continue;
        float sc = 0.8f + 0.6f * float(h & 255) / 255.f;
        Vec3 q = P[i] + N[i] * (side * (1.6f + 1.5f * float((h >> 8) & 255) / 255.f)); q.y = 0.2f - 0.6f * float((h >> 16) & 255) / 255.f;
        if (W.roads.onPaved(q.x, q.z, 1.5f) || W.roadOver(q.x, q.z)) continue;
        inst.push_back({3 + int(h % 3), q, float(h >> 4 & 1023) * 0.0061f, 0.3f * (float((h >> 12) & 255) / 255.f - 0.5f), {sc, sc * 0.85f, sc}, {1, 1, 1}});
        st.rocks++;
      }
    }
  }

  // ---------- explicit footpaths
  void pathRibbon(const Ribbon& R, const Paint& pt) {
    const Paint edging{{0.88f, 0.86f, 0.80f}, Concrete, 1.f};
    W.ribbonPieces(R, [&](const Poly& q) { ground(q, kPath, pt, false); }, [&](const Poly& q) { ground(q, kPathEdge, edging, false); },
                   [&](float L) { st.pathKm += L / 1000.f; });
  }
  void buildPaths() {
    for (const Ribbon& R : W.ribbons()) {
      const Way& w = *R.w;
      std::string hw = w.get("highway");
      Vec3 m = w.pts[w.pts.size() / 2];
      bool mainland = W.land.which(m.x, m.z) >= 0 && W.land.tag[W.land.which(m.x, m.z)];
      bool green = W.grass.inside(m.x, m.z);
      Paint p{{0.84f, 0.76f, 0.66f}, Pavers, 0.6f, 0.05f, 51};
      if (hw == "steps") p = Paint{{0.80f, 0.78f, 0.73f}, Stone, 0.8f};
      else if (hw == "cycleway") p = Paint{{0.62f, 0.38f, 0.32f}, Asphalt, 0.25f, 0.05f, 52};
      else if (mainland && (hw == "path" || hw == "track")) p = Paint{{0.76f, 0.66f, 0.50f}, Sand, 0.3f, 0.1f, 53};
      else if (green || hw == "path") p = Paint{{0.86f, 0.60f, 0.53f}, Pavers, 0.6f, 0.06f, 54};
      // Street 201 park (Q_0882, v02-1017): one continuous pale dusty walk and the narrow cross path from the beacon
      const bool s201 = w.id == verge201::kWalk || w.id == verge201::kWalkSpur || w.id == verge201::kCross;
      if (s201) p = Paint{verge201::kDust, Pavers, 0.6f, 0.05f, 54};
      if (!W.park.ok && w.id == verge201::kCross) p.mat = Sand;  // the same dusty crushed stone as the band Roads lays across the turf
      if (R.pts.empty()) st.pathKm += wayLength(w)*.001f;
      else pathRibbon(R, p);
      if (W.park.ok && w.id==verge201::kWalk) {
        const auto& g = W.park;
        const Vec3 last = R.pts.back();
        ground(W.parkStep(R),kPath,p,false);
        st.pathKm += (d2(last,g.beacon)+d2(g.beacon,g.centre)+d2(g.centre,g.bend)+d2(g.bend,g.landing))*.001f;
      }
      st.paths++;
    }
  }

  // ---------- path-only footbridges: Venetian humped arches, terracotta spandrels, cream stone, cast iron or balustrade
  struct FB { const Way* w; Vec3 a, b; float half; };
  std::array<canal::Kit,3> arches{};
  void buildFootbridges() {
    std::vector<FB> cand;
    const Way* gewan = nullptr; for (const Way& w : W.map.ways) if (w.id == kGewanDeck) gewan = &w;
    for (const Way& w : W.map.ways) {
      if (w.get("pearl") != "path" || !isBridge(w) || w.pts.size() < 2) continue;
      std::string hw = w.get("highway"); if (hw == "corridor") continue;
      float L = wayLength(w); if (L < 5.f) continue;
      Vec3 m = w.pts[w.pts.size() / 2];
      int tag = 0; Vec3 rd{1, 0, 0}; float dRoad = W.roadBridges.nearest(m, 20.f, &tag, &rd);
      Vec3 pd = unit(flat(w.pts.back() - w.pts.front()));
      if (dRoad < tag / 10.f + 4.5f && std::fabs(dot(rd, pd)) > 0.8f) { st.notes.push_back("footbridge " + std::to_string(w.id) + " rides a road bridge, left to Roads"); continue; }
      bool nearGewan = false; if (gewan) for (const Vec3& g : gewan->pts) if (d2(g, m) < 40.f) nearGewan = true;
      if (nearGewan) continue;
      cand.push_back({&w, w.pts.front(), w.pts.back(), 0.5f * std::clamp(tagFloat(w, "pearl:width", 2.f), 1.6f, 10.f)});
    }
    std::sort(cand.begin(), cand.end(), [](const FB& x, const FB& y) { return x.half != y.half ? x.half > y.half : x.w->id < y.w->id; });
    std::vector<FB> keep;
    for (const FB& c : cand) {
      Vec3 cm = (c.a + c.b) * 0.5f, cd = unit(flat(c.b - c.a)); bool merged = false;
      for (FB& k : keep) {
        Vec3 kd = unit(flat(k.b - k.a)); if (std::fabs(dot(cd, kd)) < 0.9f) continue;
        Vec3 km = (k.a + k.b) * 0.5f; float lat = dot(flat(cm - km), rightOf(kd)), lon = dot(flat(cm - km), kd);
        if (std::fabs(lat) < 11.f && std::fabs(lon) < d2(k.a, k.b) * 0.5f) { k.half = std::max(k.half, std::fabs(lat) + c.half); merged = true; break; }
      }
      if (!merged) keep.push_back(c);
    }
    for (const FB& f : keep) { if (f.half >= 3.f) st.notes.push_back("grand footbridge " + std::to_string(f.w->id) + " width " + std::to_string(int(f.half * 2 + 0.5f)) + " m"); footbridge(f); }
  }
  void canalBridge(const FB& f) {
    float lengthM=d2(f.a,f.b);
    bool grand=f.w->id==canal::grandId;
    int type=grand ? 2 : (lengthM<24.f ? 0 : 1);
    canal::Profile p{grand ? lengthM*.5f : (type==0 ? 10.625f : 13.25f),f.half,grand};
    Vec3 centre=flat((f.a+f.b)*.5f), axis=unit(flat(f.b-f.a));
    float yaw=std::atan2(axis.z,axis.x), scale=lengthM/(2*p.half);
    arches[type].place(scene,p,centre,yaw,scale,.975f+.04f*hf(int(f.w->id),4,19));
    if (grand) {
      // Retain the shared turned stone spindle. Set each one upright between
      // the new sloping sill and handrail, leaving room for the square posts.
      auto posts=p.stations();
      for (size_t i=1; i<posts.size(); ++i) {
        float a=posts[i-1]+.184f, b=posts[i]-.184f;
        int n=std::max(1,int(std::round((b-a)/.293f)));
        for (int j=0; j<n; ++j) for (float sign: {-1.f,1.f}) {
          float x=a+(b-a)*(j+.5f)/n;
          Vec3 q=centre+axis*x+rightOf(axis)*(sign*(p.walk+.16f));
          q.y=p.deck(x)+.26f;
          inst.push_back({2,q,yaw,0,{1,1,1},{.916f,.919f,.948f}});
          st.balusters++;
        }
      }
      st.notes.push_back("grand footbridge span "+std::to_string(int(lengthM))+" m, "+std::to_string(posts.size())+
                         " posts per side, rise "+std::to_string(std::lround((p.summit()-kPath)*100))+" cm");
    } else st.railPanels+=16;
    bridgeEnds.push_back({f.a,f.half+1.8f}); bridgeEnds.push_back({f.b,f.half+1.8f});
    st.footbridges++;
  }
  void footbridge(const FB& f) {
    if (canal::crossing(f.w->id)) { canalBridge(f); return; }
    const Way& w = *f.w; float L = wayLength(w), hw = f.half; bool grand = hw >= 3.f;
    float H = grand ? std::clamp(0.09f * L, 1.0f, 2.4f) : std::clamp(0.08f * L, 0.6f, 1.9f);
    // resample the centreline
    std::vector<Vec3> C, T; std::vector<float> S;
    { float acc = 0;
      for (size_t i = 1; i < w.pts.size(); i++) {
        float l = d2(w.pts[i], w.pts[i - 1]); int n = std::max(1, int(std::ceil(l / 0.8f))); Vec3 t = unit(flat(w.pts[i] - w.pts[i - 1]));
        for (int k = (i == 1 ? 0 : 1); k <= n; k++) { C.push_back(lerp(w.pts[i - 1], w.pts[i], float(k) / n)); T.push_back(t); S.push_back(acc + l * k / n); }
        acc += l;
      }
      // smooth tangents (several passes) so the deck rows never cross on bends
      for (int pass = 0; pass < 4; pass++) {
        std::vector<Vec3> T2 = T;
        for (size_t i = 0; i < C.size(); i++) T2[i] = unit(flat(C[std::min(i + 2, C.size() - 1)] - C[i >= 2 ? i - 2 : 0]) + T[i] * 0.5f);
        T.swap(T2);
      } }
    auto deckY = [&](float s) { return kPath + H * std::sin(kPi * std::clamp(s / L, 0.f, 1.f)); };
    float sa = 0.12f * L, sb = 0.88f * L, mid = 0.5f * L, crown = deckY(mid) - 0.55f;
    auto intrados = [&](float s) {
      if (s <= sa || s >= sb) return -2.6f;
      float u = (s - mid) / (0.5f * (sb - sa)); float y = -1.7f + (crown + 1.7f) * std::sqrt(std::max(0.f, 1 - u * u));
      return std::min(std::max(y, -2.6f), deckY(s) - 0.35f);
    };
    Geo g; const float wallW = 0.28f, wallH = 0.32f;
    Color deck = grand ? Color{0.80f, 0.70f, 0.60f} : Color{0.76f, 0.50f, 0.42f};
    std::vector<std::vector<Vec3>> D, Sof; std::vector<std::vector<Color>> DC, SC;
    std::vector<std::vector<Vec3>> wallIn[2], wallTop[2], span[2], band[2];
    std::vector<std::vector<Color>> cIn[2], cTop[2], cSpan[2], cBand[2];
    for (size_t i = 0; i < C.size(); i++) {
      float y = deckY(S[i]), yi = intrados(S[i]); Vec3 r = rightOf(T[i]);
      auto P = [&](float lat, float yy) { Vec3 q = C[i] + r * lat; q.y = yy; return q; };
      D.push_back({P(-hw, y), P(hw, y)}); DC.push_back({deck, deck});
      Sof.push_back({P(hw + wallW, yi), P(-hw - wallW, yi)}); SC.push_back({mulc(kQuayStone, 0.8f), mulc(kQuayStone, 0.8f)});
      for (int sd = 0; sd < 2; sd++) {
        float s = sd ? 1.f : -1.f;
        wallIn[sd].push_back({P(s * hw, y), P(s * hw, y + wallH)}); cIn[sd].push_back({kCream, kCream});
        wallTop[sd].push_back({P(s * hw, y + wallH), P(s * (hw + wallW), y + wallH)}); cTop[sd].push_back({kCream, kCream});
        span[sd].push_back({P(s * (hw + wallW), y + wallH), P(s * (hw + wallW), yi)}); cSpan[sd].push_back({kTerracotta, mulc(kTerracotta, 0.9f)});
        float bt = std::min(yi + 0.42f, y - 0.05f);
        band[sd].push_back({P(s * (hw + wallW + 0.025f), bt), P(s * (hw + wallW + 0.025f), yi)}); cBand[sd].push_back({kCream, kCream});
      }
    }
    std::vector<Vec3> RH; for (const Vec3& t : T) RH.push_back(rightOf(t));
    Vec3 r0 = RH[RH.size() / 2];
    gridStrip(g, D, DC, Pavers, 0.6f, kUp);
    gridStrip(g, Sof, SC, Stone, 0.5f, -kUp);
    for (int sd = 0; sd < 2; sd++) {
      float s = sd ? 1.f : -1.f;
      gridStrip(g, wallIn[sd], cIn[sd], Stone, 0.5f, r0 * -s, &RH, -s);
      gridStrip(g, wallTop[sd], cTop[sd], Stone, 0.5f, kUp);
      gridStrip(g, span[sd], cSpan[sd], Stucco, 0.5f, r0 * s, &RH, s);
      gridStrip(g, band[sd], cBand[sd], Stone, 0.5f, r0 * s, &RH, s);
    }
    // posts, end piers with carved finials, rails or balustrade
    int nPost = std::max(2, int(std::round(L / 2.4f)) + 1);
    auto atS = [&](float s, Vec3& t) { size_t i = 1; while (i + 1 < S.size() && S[i] < s) i++; float l = S[i] - S[i - 1]; float u = l > 1e-4f ? std::clamp((s - S[i - 1]) / l, 0.f, 1.f) : 0.f; t = T[i]; return lerp(C[i - 1], C[i], u); };
    for (int sd = 0; sd < 2; sd++) {
      float s = sd ? 1.f : -1.f;
      for (int k = 0; k < nPost; k++) {
        float sp = L * k / (nPost - 1); Vec3 t; Vec3 c = atS(sp, t); Vec3 r = rightOf(t);
        float y = deckY(sp) + wallH; bool end = k == 0 || k == nPost - 1;
        Vec3 pc = c + r * (s * (hw + wallW * 0.5f)); float yaw = yawOf(t);
        if (end) {
          g.box({pc.x, y - wallH + 0.62f, pc.z}, {0.55f, 1.24f, 0.55f}, kCream, Stone, yaw);
          g.box({pc.x, y - wallH + 1.28f, pc.z}, {0.66f, 0.1f, 0.66f}, mulc(kCream, 1.03f), Stone, yaw);
          g.sphere({pc.x, y - wallH + 1.48f, pc.z}, {0.17f, 0.2f, 0.17f}, kCream, Stone, 8, 6);
        } else if (!grand || k % 4 == 0) {
          g.box({pc.x, y + 0.42f, pc.z}, {0.34f, 0.84f, 0.34f}, kCream, Stone, yaw);
          g.box({pc.x, y + 0.88f, pc.z}, {0.42f, 0.08f, 0.42f}, mulc(kCream, 1.03f), Stone, yaw);
        }
        if (k + 1 < nPost) {
          float sq = L * (k + 1) / (nPost - 1); Vec3 t2; Vec3 c2 = atS(sq, t2); c2 = c2 + rightOf(t2) * (s * (hw + wallW * 0.5f));
          Vec3 a = pc; a.y = y; Vec3 b = c2; b.y = deckY(sq) + wallH;
          float horiz = d2(a, b), len = length(b - a); if (horiz < 0.2f) continue;
          if (!grand) { inst.push_back({0, a, yawOf(unit(flat(b - a))), std::atan2(b.y - a.y, horiz), {1, 0.78f, len / kRailPanel}, {1, 1, 1}}); st.railPanels++; }
          else {
            int nb = std::max(1, int(len / 0.3f));
            for (int j = 1; j < nb; j++) { Vec3 q = lerp(a, b, float(j) / nb); inst.push_back({2, q, yawOf(unit(flat(b - a))), 0, {1, 1, 1}, {1, 1, 1}}); st.balusters++; }
          }
        }
      }
      if (grand) {  // carved handrail on the balusters
        std::vector<std::vector<Vec3>> R; std::vector<std::vector<Color>> RC;
        for (size_t i = 0; i < C.size(); i++) {
          Vec3 r = rightOf(T[i]); float y = deckY(S[i]) + wallH + 0.62f;
          Vec3 c = C[i] + r * (s * (hw + wallW * 0.5f));
          R.push_back({c - r * 0.13f + Vec3{0, y - 0.07f, 0} - Vec3{0, c.y, 0}, c - r * 0.13f + Vec3{0, y + 0.07f, 0} - Vec3{0, c.y, 0},
                       c + r * 0.13f + Vec3{0, y + 0.07f, 0} - Vec3{0, c.y, 0}, c + r * 0.13f + Vec3{0, y - 0.07f, 0} - Vec3{0, c.y, 0}});
          RC.push_back({kCream, kCream, kCream, kCream});
        }
        gridStrip(g, R, RC, Stone, 0.5f, kUp);
      }
    }
    if (grand) st.notes.push_back("grand footbridge span " + std::to_string(int(L)) + " m, " + std::to_string(nPost) + " posts per side, rise " + std::to_string(int(H * 100)) + " cm");
    bridgeEnds.push_back({C.front(), hw + 1.8f}); bridgeEnds.push_back({C.back(), hw + 1.8f});
    uint32_t id = g.finish(scene);
    Instance in; in.mesh = id; in.farD = grand ? 2500.f : 1500.f; scene.objects.push_back(in);
    st.footbridges++;
  }

  // ---------- hand over meshes and instances
  void flush(Sink& s, size_t* count) {
    for (auto& [k, g] : s.m) {
      if (g.empty()) continue;
      uint32_t id = g.finish(scene); Instance in; in.mesh = id; in.nearD = s.nearD; in.farD = s.farD; scene.objects.push_back(in);
      if (count) (*count)++;
    }
    s.m.clear();
  }
  void finish(size_t meshStart) {
    const size_t groundStart = scene.meshes.size();
    flush(near, &st.groundChunks); flush(farG, &st.farChunks);
    terrain_pack::pack(std::span(scene.meshes).subspan(groundStart));  // TerrainPack hook: exact ground vertex packing
    st.farChunks += farcoast::append(scene, W.land.rings, kLand, kFarDrop, kSea);
    size_t waterStart = scene.meshes.size(); flush(water, nullptr); st.waterMeshes = scene.meshes.size() - waterStart;
    for (size_t i = waterStart; i < scene.meshes.size(); i++) st.waterBytes += scene.meshes[i].v.size() * sizeof(Vertex) + scene.meshes[i].i.size() * 4;
    uint32_t railN = scene.add(terrain::makeRailPanel(0)), railF = scene.add(terrain::makeRailPanel(1)), pier = scene.add(terrain::makeQuayPier()),
             bal = scene.add(terrain::makeBaluster());
    uint32_t rock[3] = {scene.add(terrain::makeRock(0)), scene.add(terrain::makeRock(1)), scene.add(terrain::makeRock(2))};
    std::stable_sort(inst.begin(), inst.end(), [](const Inst& a, const Inst& b) { return a.kind < b.kind; });
    auto put = [&](const Inst& q, uint32_t mesh, float nearD, float farD) {
      Instance in; in.mesh = mesh; in.p = q.p; in.yaw = q.yaw; in.pitch = q.pitch; in.scale = q.scale; in.tint = q.tint; in.nearD = nearD; in.farD = farD;
      scene.objects.push_back(in);
    };
    for (const Inst& q : inst) if (q.kind == 0) put(q, railN, 0, 140);
    for (const Inst& q : inst) if (q.kind == 0) put(q, railF, 140, 700);
    for (const Inst& q : inst) {
      if (q.kind == 1) put(q, pier, 0, 700);
      else if (q.kind == 2) put(q, bal, 0, 450);
      else if (q.kind >= 3) put(q, rock[q.kind - 3], 0, 450);
    }
    for (size_t i = meshStart; i < scene.meshes.size(); i++) {
      const Mesh& m = scene.meshes[i]; st.vertices += m.v.size(); st.triangles += m.i.size() / 3; st.bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
    }
    st.meshes = scene.meshes.size() - meshStart;
  }
};
}  // namespace terrain_detail

TerrainStats buildTerrainStats(Scene& scene, const MapData& map, const RoadFootprint* roads) {
  World w(map, roads);
  Builder b(w, scene);
  size_t m0 = scene.meshes.size(), o0 = scene.objects.size();
  b.buildLand();
  b.buildSea();
  b.buildFootbridges();
  b.buildShore();
  b.buildInlandWater();
  b.buildBreakwaters();
  b.buildPaths();
  // The surveyed features build only on the map they were measured on. Each one that stands down leaves its reason.
  std::vector<std::string>& rejected = b.st.rejected;
  auto feature = [&](const char* why, auto&& build) {
    const size_t before = scene.objects.size(); build();
    if (scene.objects.size() == before) rejected.push_back(why);
  };
  if (!w.park.ok) rejected.push_back("parkgrade: Street 201 garden, walk or driveway changed");
  if (w.fountains.main == w.fountains.absent || w.fountains.tower == w.fountains.absent || w.fountains.longPool == w.fountains.absent)
    rejected.push_back("medina fountains: pool 10704110, 771591925 or 771591924 changed");
  if (!regis::matches(map)) rejected.push_back("regisdrive: drop-off ring 1043268022 or its approaches changed, mapped outline kept");
  feature("qanat gardens: lawn or plot changed", [&] { qanat::build(scene, map); });
  feature("medina splash: court or gallery roofs changed", [&] { medina_splash::build(scene, map); });
  feature("marinacourt: site map controls changed", [&] { marinacourt::build(scene, map); });
  {
    eastlawn::Surface lawns(w);
    eastlawn::build(scene, lawns);
    if (!lawns.why.empty()) rejected.push_back(lawns.why);
  }
  {  // EastWalk hook: Street 100 right park edge
    eastwalk::Surface walk(w);
    eastwalk::build(scene, walk);
    for (const auto* list : {&walk.notes, &walk.skipped}) rejected.insert(rejected.end(), list->begin(), list->end());
  }
  vivawall::build(scene, w);
  if (!vivawall::stats().why.empty()) rejected.push_back(vivawall::stats().why);
  if (!lawnfringe::build(scene, map).meshes) rejected.push_back("lawnfringe: Street 201 or its east drives changed");  // Street 201 kerbed grass tips
  {  // ParkPool hook: Drive 23 pool in park 1033522181
    parkpool::Surface pool(map);
    parkpool::build(scene, pool);
    rejected.insert(rejected.end(), pool.notes.begin(), pool.notes.end());
  }
  if (!w.fasht.ok) rejected.push_back(w.fasht.why);  // FashtBasin hook: generic pool kept
  b.st.notes.insert(b.st.notes.end(), rejected.begin(), rejected.end());
  b.finish(m0);
  b.st.instances = scene.objects.size() - o0;
  return b.st;
}
void buildTerrain(Scene& scene, const MapData& map) { buildTerrainOn(scene, map, RoadFootprint(map)); }
void buildTerrainOn(Scene& scene, const MapData& map, const RoadFootprint& roads) {
  // A refreshed map can drop a surveyed feature. Say so, since the scene only shows its generic version or nothing.
  for (const std::string& why : buildTerrainStats(scene, map, &roads).rejected) std::fprintf(stderr, "terrain: %s\n", why.c_str());
}

// ---------------------------------------------------------------- probe
struct TerrainField::Impl {
  World w;
  marinacourt::detail::Surface court;
  eastlawn::Surface boulevard;
  eastwalk::Surface walk;
  parkpool::Surface pool;
  Cutter ribbon, edging;  // the footpath polygons that Builder draws
  explicit Impl(const MapData& m) : w(m), court(m), boulevard(w), walk(w), pool(m) {
    for (const Ribbon& r : w.ribbons()) {
      w.ribbonPieces(r, [&](const Poly& q) { ribbon.add(q); }, [&](const Poly& q) { edging.add(q); }, [](float) {});
      if (w.park.ok && r.w->id == verge201::kWalk) ribbon.add(w.parkStep(r));
    }
  }
  // Water and trenches are holes in the ground or lie over it, so they come first.
  bool wet(float x, float z, World::Layer& at) const {
    if (w.inTrench(x, z)) { at = {Ground::Trench, -6.1f}; return true; }
    if (int i = w.waterC.which(x, z); i >= 0) {
      float y = w.waterC.tag[i] == WFountain ? kFountain : kPool;
      if (size_t(i) == w.fountains.main) y = medina_fountains::islandLevel;
      else if (size_t(i) == w.fountains.tower) y = medina_fountains::columnLevel;
      else if (size_t(i) == w.fountains.longPool) y = medina_fountains::channelLevel;
      else if (w.fasht.owns(size_t(i))) w.fasht.sample(x, z, y);  // FashtBasin: rendered top
      at = {Ground::Pool, y}; return true;
    }
    if (int i = w.waterB.which(x, z); i >= 0) { at = {Ground::Lagoon, w.waterB.tag[i] ? kClockWater : kLagoon}; return true; }
    if (w.waterA.inside(x, z)) { at = {Ground::Canal, kSea}; return true; }
    if (!w.isLand(x, z)) { at = {Ground::Sea, kSea}; return true; }
    return false;
  }
  World::Layer sample(float x, float z) const {
    Ground kind; float y;
    if (pool.sample(x, z, kind, y) || walk.sample(x, z, kind, y) || boulevard.sample(x, z, kind, y) || court.sample(x, z, kind, y)) return {kind, y};
    World::Layer at{};
    if (wet(x, z, at)) return at;
    if (const auto& g = w.park; g.garden({x, 0, z}) && w.grass.inside(x, z)) {
      const Vec3 p{x, 0, z}; const float u = g.u(p), s = g.s(p);
      const bool stone = s < 0 && (u <= g.walk(s, 1) && (u >= g.walk(s, -1) || std::abs(s - g.s(g.beacon)) < verge201::kCrossHalf));
      return {stone ? Ground::Paved : Ground::Grass, g.surface(p)};
    }
    if (edging.covers(x, z)) return {Ground::Paved, kPathEdge};
    if (ribbon.covers(x, z)) return {Ground::Paved, kPath};
    return w.layer(x, z);
  }
};
TerrainField::TerrainField(const MapData& m) : m(std::make_unique<Impl>(m)) {}
TerrainField::~TerrainField() = default;
Ground TerrainField::kind(float x, float z) const { return m->sample(x, z).kind; }
float TerrainField::height(float x, float z) const { return m->sample(x, z).y; }
bool TerrainField::water(float x, float z) const { Ground g = kind(x, z); return g == Ground::Sea || g == Ground::Canal || g == Ground::Lagoon || g == Ground::Pool; }
bool TerrainField::sea(float x, float z) const { Ground g = kind(x, z); return g == Ground::Sea || g == Ground::Canal; }
bool TerrainField::beach(float x, float z) const { World::Layer at{}; return m->w.beach.inside(x, z) && !m->wet(x, z, at); }
}  // namespace pearl
