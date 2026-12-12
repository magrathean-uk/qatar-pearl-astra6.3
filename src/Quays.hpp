#pragma once
// Quays: canal-front cafe terraces and quay life in Qanat Quartier (docs/Quays.md). Portable C++20, header only.
// Included once by src/StreetLife.cpp and called from streetlife::buildStats before the pedestrian sweep, so walkers keep
// clear of the furniture. Reads only the map, the road footprint and the static instances already in the scene (Terrain
// railings and piers, Landscape trees and lamps, Districts pieces, StreetLife props) to keep out of their way.
#include "Geo.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
namespace pearl::quays {

enum class Kind : int { Table, Parasol, Closed, Umbrella, Planter, Host, Stanchion, Lantern };
struct Item { Kind kind; Vec3 p; float yaw = 0, r = 0; int venue = -1; int set = -1; };   // r: footprint radius in plan; set: table set variant
struct Venue { Vec3 a, b, n; float depth = 0; int style = 0, layout = 0; bool poi = false; };
struct Stats {
  size_t meshes = 0, instances = 0, vertices = 0, triangles = 0, bytes = 0;
  size_t venues = 0, poiVenues = 0, tables = 0, parasols = 0, umbrellas = 0, planters = 0, hosts = 0, stanchions = 0, lanterns = 0;
  size_t guests = 0, seatedTables = 0;   // seated morning guests (src/QuayGuests.hpp)
  float frontageM = 0;
  std::vector<std::string> notes;
};
// LOD bands (metres from the camera to the instance)
constexpr float kNear = 70, kSetFar = 260, kCanvasFar = 480, kSmallFar = 140;
constexpr float kGroundY = -0.035f;   // promenade pavers sit between -0.105 (city infill) and -0.018 (paths)

namespace detail {
constexpr float PI = 3.14159265358979f;
inline float hf(uint64_t x) { x += 0x9E3779B97F4A7C15ull; x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull; x = (x ^ (x >> 27)) * 0x94D049BB133111EBull; x ^= x >> 31; return float(x >> 40) / 16777216.f; }
inline float yawOf(Vec3 d) { return std::atan2(d.x, -d.z); }
inline Vec3 flat(Vec3 v) { return {v.x, 0, v.z}; }

struct Rings {  // grid indexed polygons: containment and distance to edges
  struct R { std::vector<Vec3> p; float x0, z0, x1, z1; };
  std::vector<R> rings; float cell = 40; std::unordered_map<int64_t, std::vector<int>> grid;
  static int64_t key(int x, int z) { return (int64_t(x) << 32) ^ uint32_t(z); }
  void add(const std::vector<Vec3>& p) {
    if (p.size() < 3) return;
    R r{p, 1e9f, 1e9f, -1e9f, -1e9f};
    for (auto& q : p) { r.x0 = std::min(r.x0, q.x); r.x1 = std::max(r.x1, q.x); r.z0 = std::min(r.z0, q.z); r.z1 = std::max(r.z1, q.z); }
    int id = int(rings.size()); rings.push_back(std::move(r)); const R& Q = rings.back();
    for (int x = int(std::floor(Q.x0 / cell)); x <= int(std::floor(Q.x1 / cell)); x++)
      for (int z = int(std::floor(Q.z0 / cell)); z <= int(std::floor(Q.z1 / cell)); z++) grid[key(x, z)].push_back(id);
  }
  static bool inRing(const std::vector<Vec3>& p, float x, float z) {
    bool in = false;
    for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
      if ((p[i].z > z) != (p[j].z > z) && x < (p[j].x - p[i].x) * (z - p[i].z) / (p[j].z - p[i].z) + p[i].x) in = !in;
    return in;
  }
  bool contains(float x, float z) const {
    auto it = grid.find(key(int(std::floor(x / cell)), int(std::floor(z / cell))));
    if (it == grid.end()) return false;
    for (int id : it->second) { const R& r = rings[id]; if (x < r.x0 || x > r.x1 || z < r.z0 || z > r.z1) continue; if (inRing(r.p, x, z)) return true; }
    return false;
  }
  float edgeDist(float x, float z, float maxR) const {  // distance to the nearest ring edge, capped at maxR
    float best = maxR; int c0 = int(std::floor((x - maxR) / cell)), c1 = int(std::floor((x + maxR) / cell));
    int d0 = int(std::floor((z - maxR) / cell)), d1 = int(std::floor((z + maxR) / cell));
    std::vector<int> seen;
    for (int cx = c0; cx <= c1; cx++) for (int cz = d0; cz <= d1; cz++) {
      auto it = grid.find(key(cx, cz)); if (it == grid.end()) continue;
      for (int id : it->second) {
        if (std::find(seen.begin(), seen.end(), id) != seen.end()) continue;
        seen.push_back(id);
        const R& r = rings[id]; if (x < r.x0 - maxR || x > r.x1 + maxR || z < r.z0 - maxR || z > r.z1 + maxR) continue;
        for (size_t i = 0, j = r.p.size() - 1; i < r.p.size(); j = i++) {
          float ax = r.p[j].x, az = r.p[j].z, bx = r.p[i].x - ax, bz = r.p[i].z - az, L2 = bx * bx + bz * bz;
          float t = L2 > 1e-9f ? std::clamp(((x - ax) * bx + (z - az) * bz) / L2, 0.f, 1.f) : 0.f;
          best = std::min(best, std::hypot(x - ax - bx * t, z - az - bz * t));
        }
      }
    }
    return best;
  }
};

// ------------------------------------------------------------------ templates (heading aligned, base at y=0)
const Color kIron{0.045f, 0.042f, 0.04f}, kBrass{0.74f, 0.56f, 0.27f}, kMarble{0.93f, 0.91f, 0.87f}, kTeak{0.50f, 0.33f, 0.19f},
    kWalnut{0.30f, 0.19f, 0.11f}, kRattanDark{0.19f, 0.15f, 0.12f}, kRattanNat{0.62f, 0.47f, 0.29f}, kCream{0.93f, 0.90f, 0.82f},
    kStoneC{0.86f, 0.82f, 0.73f}, kBox{0.20f, 0.33f, 0.14f}, kWhitePaint{0.92f, 0.92f, 0.90f}, kGlassC{0.75f, 0.8f, 0.78f};
// canvas: burgundy, teal, marine, Qanat green, ecru (survey v04-0183, v04-0213, v04-0258, v04-0288, v04-0393)
constexpr int kCanvas = 5;
inline Color canvas(int c) {
  static const Color k[kCanvas] = {{0.43f, 0.07f, 0.11f}, {0.02f, 0.41f, 0.39f}, {0.07f, 0.17f, 0.42f}, {0.20f, 0.46f, 0.16f}, {0.88f, 0.84f, 0.74f}};
  return k[((c % kCanvas) + kCanvas) % kCanvas];
}

// chair: style 0 wrought iron with scroll back and cushion, 1 dark rattan weave, 2 natural rattan; seat centre at (0,0,0) facing -z
inline void chair(Geo& g, Vec3 o, float yaw, int style, int lod, Color cushion) {
  geo_detail::Rot R(yaw, 0, 0);
  auto P = [&](float x, float y, float z) { return o + R({x, y, z}); };
  const float w = 0.44f, sy = 0.46f;
  if (lod > 0) {
    Color c = style == 0 ? kIron : style == 1 ? kRattanDark : kRattanNat;
    g.box(P(0, sy - 0.03f, 0), {w, 0.06f, w}, c, style == 0 ? Metal : Cloth, yaw);
    g.box(P(0, 0.215f, 0), {w * 0.86f, 0.43f, w * 0.86f}, c * 0.8f, Metal, yaw);
    g.obox(P(0, sy + 0.25f, 0.2f), {w, 0.44f, 0.05f}, c, style == 0 ? Metal : Cloth, yaw, -0.12f, 0);
    return;
  }
  if (style == 0) {
    for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2)
      g.tube(P(sx * 0.2f, -0.07f, sz * 0.2f + (sz > 0 ? 0.03f : 0)), P(sx * 0.18f, sy - 0.03f, sz * 0.18f), 0.011f, kIron, Metal, 4);
    std::vector<Vec3> ring; for (int k = 0; k <= 12; k++) { float a = 2 * PI * k / 12; ring.push_back(P(0.205f * std::cos(a), sy - 0.03f, 0.205f * std::sin(a))); }
    g.pipe(ring, 0.012f, kIron, Metal, 4);
    g.cone(P(0, sy - 0.025f, 0), P(0, sy + 0.025f, 0), 0.2f, 0.19f, cushion, Cloth, 10);
    g.disc(P(0, sy + 0.025f, 0), 0.19f, R({0, 1, 0}), cushion, Cloth, 10);
    for (int sx = -1; sx <= 1; sx += 2) g.tube(P(sx * 0.18f, sy - 0.03f, 0.18f), P(sx * 0.19f, sy + 0.44f, 0.24f), 0.011f, kIron, Metal, 4);
    std::vector<Vec3> top; for (int k = 0; k <= 8; k++) { float a = PI * k / 8; top.push_back(P(-0.19f * std::cos(a), sy + 0.44f + 0.05f * std::sin(a), 0.24f)); }
    g.pipe(top, 0.011f, kIron, Metal, 4);
    // scroll heart in the back: two loops
    for (int sx = -1; sx <= 1; sx += 2) {
      std::vector<Vec3> sc; for (int k = 0; k <= 10; k++) { float a = 2 * PI * k / 10; sc.push_back(P(sx * 0.075f + 0.06f * std::cos(a), sy + 0.25f + 0.09f * std::sin(a), 0.215f)); }
      g.pipe(sc, 0.007f, kIron, Metal, 3);
    }
  } else {
    Color c = style == 1 ? kRattanDark : kRattanNat;
    for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2)
      g.tube(P(sx * 0.2f, -0.07f, sz * 0.21f), P(sx * 0.19f, sy - 0.05f, sz * 0.19f), 0.014f, kIron * 1.6f, Metal, 4);
    g.box(P(0, sy - 0.035f, 0), {w, 0.07f, w}, c, Cloth, yaw);
    g.box(P(0, sy + 0.01f, -0.01f), {w - 0.06f, 0.04f, w - 0.08f}, cushion, Cloth, yaw);
    g.obox(P(0, sy + 0.25f, 0.215f), {w, 0.48f, 0.05f}, c, Cloth, yaw, -0.14f, 0);
    for (int sx = -1; sx <= 1; sx += 2) g.box(P(sx * 0.21f, sy + 0.14f, 0.0f), {0.04f, 0.04f, 0.42f}, c, Cloth, yaw);
  }
}
// table: style 0 round marble on cast iron tripod, 1 square teak, 2 round marble with brass rim and pedestal
inline void table(Geo& g, Vec3 o, int style, int lod, bool lantern) {
  const float h = 0.74f;
  if (style == 1) {
    g.box(o + Vec3{0, h - 0.02f, 0}, {0.72f, 0.04f, 0.72f}, kTeak, Wood);
    if (lod > 0) { g.box(o + Vec3{0, 0.33f, 0}, {0.5f, 0.8f, 0.5f}, kIron, Metal); return; }
    for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) g.box(o + Vec3{sx * 0.31f, 0.33f, sz * 0.31f}, {0.045f, 0.82f, 0.045f}, kTeak * 0.85f, Wood);
  } else {
    float r = style == 0 ? 0.32f : 0.37f;
    g.cone(o + Vec3{0, h - 0.03f, 0}, o + Vec3{0, h, 0}, r, r, kMarble, Stone, lod ? 8 : 14);
    g.disc(o + Vec3{0, h, 0}, r, {0, 1, 0}, kMarble, Stone, lod ? 8 : 14);
    if (lod > 0) { g.box(o + Vec3{0, 0.33f, 0}, {0.08f, 0.82f, 0.08f}, kIron, Metal); return; }
    if (style == 2) g.cone(o + Vec3{0, h - 0.045f, 0}, o + Vec3{0, h - 0.025f, 0}, r + 0.012f, r + 0.012f, kBrass, Metal, 14);
    g.cone(o + Vec3{0, -0.07f, 0}, o + Vec3{0, h - 0.03f, 0}, 0.035f, 0.025f, style == 2 ? kBrass : kIron, Metal, 6);
    for (int k = 0; k < (style == 2 ? 1 : 3); k++) {
      if (style == 2) { g.cone(o + Vec3{0, -0.07f, 0}, o + Vec3{0, 0.0f, 0}, 0.24f, 0.2f, kIron, Metal, 10); break; }
      float a = 2 * PI * k / 3 + 0.3f; g.beam(o + Vec3{0, -0.02f, 0}, o + Vec3{0.27f * std::cos(a), -0.05f, 0.27f * std::sin(a)}, 0.03f, 0.04f, kIron, Metal);
    }
  }
  if (lantern && lod == 0) {  // brass hurricane lantern
    Vec3 b = o + Vec3{0.06f, h, -0.05f};
    g.cone(b, b + Vec3{0, 0.025f, 0}, 0.055f, 0.05f, kBrass, Metal, 6);
    g.cone(b + Vec3{0, 0.025f, 0}, b + Vec3{0, 0.17f, 0}, 0.045f, 0.04f, kGlassC, Glass, 6);
    g.cone(b + Vec3{0, 0.17f, 0}, b + Vec3{0, 0.22f, 0}, 0.05f, 0.012f, kBrass, Metal, 6);
  }
}
// table set variants: chairs around a table, local x along the quay
constexpr int kSets = 5;
inline Mesh tableSet(int v, int lod) {
  Geo g; Vec3 o{0, 0, 0};
  int ts = v == 0 ? 0 : v == 1 ? 0 : v == 2 ? 1 : v == 3 ? 1 : 2;
  int cs = v <= 1 ? 0 : v <= 3 ? 1 : 2;
  Color cush = v == 0 ? Color{0.45f, 0.08f, 0.11f} : v == 1 ? Color{0.85f, 0.82f, 0.74f} : v == 4 ? Color{0.07f, 0.17f, 0.4f} : Color{0.80f, 0.76f, 0.66f};
  table(g, o, ts, lod, v != 3);
  float d = ts == 1 ? 0.62f : 0.6f;
  int n = v == 1 ? 3 : v == 2 ? 4 : 2;
  for (int k = 0; k < n; k++) {
    float a = n == 2 ? (k ? PI * 0.5f : -PI * 0.5f) : n == 3 ? (-PI * 0.5f + 2 * PI * k / 3) : PI * 0.5f * k;
    Vec3 c{d * std::sin(a), 0, -d * std::cos(a)};
    // chair faces the table: its -z toward the centre
    chair(g, c, a + PI, cs, lod, cush);
  }
  return g.m;
}
// square parasol: centre pole, ribbed canvas pyramid with valance, weighted white base. size: half width
inline Mesh parasol(Color c, float hw, float h, int lod, bool plaza) {
  Geo g; float eave = h - 0.42f * hw / 1.5f, apex = h;
  if (lod > 0) {
    g.tube({0, 0, 0}, {0, eave, 0}, plaza ? 0.06f : 0.03f, kWhitePaint, Metal, 4);
    Vec3 A{0, apex, 0}, C[4] = {{-hw, eave, -hw}, {hw, eave, -hw}, {hw, eave, hw}, {-hw, eave, hw}};
    for (int k = 0; k < 4; k++) g.tri(A, C[(k + 1) % 4], C[k], c, Cloth);
    for (int k = 0; k < 4; k++) { Vec3 a = C[k], b = C[(k + 1) % 4]; g.quad(a, b, b - Vec3{0, 0.2f, 0}, a - Vec3{0, 0.2f, 0}, c * 0.92f, Cloth); }
    g.box({0, 0.05f, 0}, {plaza ? 0.9f : 0.55f, 0.16f, plaza ? 0.9f : 0.55f}, kWhitePaint, Paint);
    return g.m;
  }
  float pr = plaza ? 0.065f : 0.032f;
  g.box({0, 0.05f, 0}, {plaza ? 0.9f : 0.55f, 0.18f, plaza ? 0.9f : 0.55f}, kWhitePaint, Paint);
  g.tube({0, 0.14f, 0}, {0, apex + 0.05f, 0}, pr, kWhitePaint, Metal, 8);
  g.sphere({0, apex + 0.1f, 0}, {pr * 1.4f, pr * 1.6f, pr * 1.4f}, kWhitePaint, Metal, 6, 4);
  // canvas: 8 panels with a slight sag between ribs (corners and edge midpoints)
  Vec3 A{0, apex, 0};
  std::vector<Vec3> rim; for (int k = 0; k < 8; k++) { float a = PI * 0.25f * k; float rr = (k % 2) ? hw : hw * 1.4142f;
    rim.push_back({rr * std::cos(a + PI * 0.25f), eave + ((k % 2) ? 0.05f : 0.f), rr * std::sin(a + PI * 0.25f)}); }
  for (int k = 0; k < 8; k++) { Vec3 a = rim[k], b = rim[(k + 1) % 8]; Vec3 m = (a + b) * 0.5f * 0.62f; m.y = apex - (apex - eave) * 0.62f - 0.04f;
    g.tri(A, m, a, c, Cloth); g.tri(A, b, m, c, Cloth); g.tri(m, b, a, c * 0.96f, Cloth); }
  // valance flaps on the four sides with a scallop hem
  for (int s = 0; s < 4; s++) {
    Vec3 a = rim[2 * s], b = rim[(2 * s + 2) % 8]; a.y = eave; b.y = eave;
    int n = plaza ? 10 : 6;
    for (int k = 0; k < n; k++) {
      Vec3 p0 = a + (b - a) * (float(k) / n), p1 = a + (b - a) * (float(k + 1) / n);
      Vec3 mid = (p0 + p1) * 0.5f - Vec3{0, 0.24f, 0};
      g.quad(p0, p1, p1 - Vec3{0, 0.17f, 0}, p0 - Vec3{0, 0.17f, 0}, c * 0.9f, Cloth);
      g.tri(p0 - Vec3{0, 0.17f, 0}, p1 - Vec3{0, 0.17f, 0}, mid, c * 0.9f, Cloth);
    }
  }
  // ribs and stretchers under the canvas
  for (int k = 0; k < (plaza ? 8 : 4); k++) {
    float a = 2 * PI * k / (plaza ? 8 : 4) + PI * 0.25f; float rr = (plaza && k % 2) ? hw : hw * 1.4142f;
    Vec3 e{rr * std::cos(a), eave - 0.02f, rr * std::sin(a)};
    g.beam({0, apex - 0.06f, 0}, e, 0.022f, 0.022f, kWhitePaint, Metal);
    g.beam({0, apex - 1.0f * (plaza ? 1.3f : 1.f), 0}, e * 0.45f + Vec3{0, (apex - 0.06f) * 0.55f - 0.04f, 0}, 0.016f, 0.016f, kWhitePaint, Metal);
  }
  return g.m;
}
inline Mesh closedParasol(Color c) {  // furled parasol strapped to its pole
  Geo g; g.box({0, 0.05f, 0}, {0.55f, 0.18f, 0.55f}, kWhitePaint, Paint);
  g.tube({0, 0.14f, 0}, {0, 2.9f, 0}, 0.032f, kWhitePaint, Metal, 6);
  g.cone({0, 1.25f, 0}, {0, 1.75f, 0}, 0.04f, 0.16f, c, Cloth, 8);
  g.cone({0, 1.75f, 0}, {0, 2.75f, 0}, 0.16f, 0.06f, c, Cloth, 8);
  g.cone({0, 2.15f, 0}, {0, 2.2f, 0}, 0.135f, 0.13f, c * 0.6f, Cloth, 8);
  g.sphere({0, 2.95f, 0}, {0.045f, 0.06f, 0.045f}, kWhitePaint, Metal, 6, 4);
  return g.m;
}
// planters: 0 teak trough with clipped box hedge, 1 cream stone urn with a topiary ball. Length along local x.
inline Mesh planter(int v, int lod) {
  Geo g;
  if (v == 0) {
    g.box({0, 0.2f, 0}, {1.1f, 0.5f, 0.46f}, kTeak, Wood);
    if (lod == 0) { g.box({0, 0.47f, 0}, {1.16f, 0.04f, 0.52f}, kTeak * 0.8f, Wood); for (int s = -1; s <= 1; s += 2) g.box({s * 0.5f, 0.2f, 0}, {0.08f, 0.5f, 0.5f}, kTeak * 0.75f, Wood); }
    g.box({0, 0.72f, 0}, {1.0f, 0.5f, 0.38f}, kBox, Grass);
    if (lod == 0) g.box({0, 1.0f, 0}, {0.92f, 0.08f, 0.32f}, kBox * 1.1f, Grass);
  } else {
    if (lod == 0) {
      std::vector<GeoPt> pr = {{0.001f, -0.05f}, {0.24f, -0.05f}, {0.24f, 0.08f}, {0.15f, 0.12f}, {0.13f, 0.22f}, {0.3f, 0.5f}, {0.34f, 0.62f}, {0.3f, 0.66f}, {0.001f, 0.66f}};
      g.lathe({0, 0, 0}, {0, 1, 0}, pr, kStoneC, Stone, 12);
      g.sphere({0, 1.02f, 0}, {0.36f, 0.38f, 0.36f}, kBox, Grass, 10, 7);
    } else {
      g.cone({0, -0.05f, 0}, {0, 0.66f, 0}, 0.2f, 0.32f, kStoneC, Stone, 6);
      g.sphere({0, 1.02f, 0}, {0.36f, 0.38f, 0.36f}, kBox, Grass, 6, 4);
    }
  }
  return g.m;
}
inline Mesh hostStand(int lod) {  // walnut lectern with brass trim and a small brass lamp, facing -z
  Geo g;
  g.box({0, 0.5f, 0}, {0.52f, 1.0f, 0.38f}, kWalnut, Wood);
  g.obox({0, 1.07f, 0.02f}, {0.58f, 0.04f, 0.46f}, kWalnut * 1.15f, Wood, 0, -0.26f, 0);
  if (lod > 0) return g.m;
  g.box({0, 0.03f, 0}, {0.58f, 0.06f, 0.44f}, kBrass, Metal);
  g.box({0, 0.62f, -0.195f}, {0.4f, 0.5f, 0.012f}, kWalnut * 0.7f, Wood);
  g.box({0, 0.88f, -0.2f}, {0.46f, 0.02f, 0.012f}, kBrass, Metal);
  g.tube({0.2f, 1.08f, 0.12f}, {0.2f, 1.33f, 0.12f}, 0.008f, kBrass, Metal, 5);
  g.cone({0.2f, 1.28f, 0.12f}, {0.2f, 1.37f, 0.12f}, 0.07f, 0.035f, kCream, Cloth, 8);
  return g.m;
}
inline Mesh stanchion() {  // polished brass post, weighted base, ball top, 0.95 m
  Geo g;
  g.cone({0, -0.05f, 0}, {0, 0.03f, 0}, 0.16f, 0.15f, kBrass, Metal, 10);
  g.tube({0, 0.03f, 0}, {0, 0.9f, 0}, 0.025f, kBrass, Metal, 6);
  g.sphere({0, 0.94f, 0}, {0.045f, 0.045f, 0.045f}, kBrass, Metal, 8, 5);
  return g.m;
}
inline Mesh floorLantern() {  // black iron hurricane lantern on the quay, 0.75 m
  Geo g;
  g.box({0, 0.0f, 0}, {0.3f, 0.1f, 0.3f}, kIron, Metal);
  for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) g.tube({sx * 0.12f, 0.05f, sz * 0.12f}, {sx * 0.12f, 0.6f, sz * 0.12f}, 0.012f, kIron, Metal, 4);
  g.box({0, 0.33f, 0}, {0.21f, 0.5f, 0.21f}, kGlassC, Glass);
  g.cone({0.f, 0.08f, 0.f}, {0.f, 0.28f, 0.f}, 0.035f, 0.035f, kCream, Lamp, 6);
  g.cone({0, 0.6f, 0}, {0, 0.75f, 0}, 0.19f, 0.03f, kIron, Metal, 4);
  g.torus({0, 0.82f, 0}, {1, 0, 0}, 0.05f, 0.008f, kIron, Metal, 8, 3);
  return g.m;
}
}  // namespace detail

inline std::vector<Item>& itemsRef() { static std::vector<Item> v; return v; }
inline std::vector<Venue>& venuesRef() { static std::vector<Venue> v; return v; }
inline std::unordered_map<int64_t, std::vector<int>>& blockGridRef() { static std::unordered_map<int64_t, std::vector<int>> g; return g; }
inline const std::vector<Item>& items() { return itemsRef(); }
inline const std::vector<Venue>& venues() { return venuesRef(); }
// True when (x,z) is under quay furniture (pedestrian sweeps keep clear by margin metres, up to 1 m).
inline bool blocked(float x, float z, float margin = 0.25f) {
  const auto& g = blockGridRef(); if (g.empty()) return false;
  int cx = int(std::floor(x / 8)), cz = int(std::floor(z / 8));
  for (int gx = -1; gx <= 1; gx++) for (int gz = -1; gz <= 1; gz++) {
    auto it = g.find(detail::Rings::key(cx + gx, cz + gz)); if (it == g.end()) continue;
    for (int id : it->second) { const Item& o = itemsRef()[id]; if (o.kind != Kind::Umbrella && o.kind != Kind::Parasol && std::hypot(o.p.x - x, o.p.z - z) < o.r + margin) return true; }
  }
  return false;
}

namespace guests { inline std::pair<size_t, size_t> seat(Scene&, const std::vector<Item>&, const std::vector<Venue>&); }   // src/QuayGuests.hpp

inline Stats build(Scene& sc, const MapData& map, const RoadFootprint& fp) {
  using namespace detail;
  Stats st;
  auto& items = itemsRef(); auto& venues = venuesRef(); items.clear(); venues.clear(); blockGridRef().clear();
  const size_t m0 = sc.meshes.size(), o0 = sc.objects.size();
  Rings canals, land, inland, buildings, plazas;
  std::vector<const Way*> canalWays;
  std::vector<std::pair<Vec3, Vec3>> crossPaths; std::vector<Vec3> bridgeEnds; std::vector<Vec3> pois;
  for (const Way& w : map.ways) {
    std::string k = w.get("pearl");
    if (w.closed) {
      if (k == "land") land.add(w.pts);
      else if (k == "water") { inland.add(w.pts); std::string t = w.get("water"); if (t == "canal" || t == "basin") { canals.add(w.pts); canalWays.push_back(&w); } }
      else if (k == "building" || k == "buildingpart") buildings.add(w.pts);
    }
    if (k == "path" && w.pts.size() >= 2) {
      if (!w.get("bridge").empty()) { bridgeEnds.push_back(w.pts.front()); bridgeEnds.push_back(w.pts.back()); }
      else for (size_t i = 0; i + 1 < w.pts.size(); i++) crossPaths.push_back({w.pts[i], w.pts[i + 1]});
    }
    if (k == "road" && !w.get("bridge").empty() && w.pts.size() >= 2) { bridgeEnds.push_back(w.pts.front()); bridgeEnds.push_back(w.pts.back()); }
    std::string a = w.get("amenity");
    if (a == "cafe" || a == "restaurant" || a == "fast_food" || a == "ice_cream" || a == "bar" || a == "outdoor_seating" || w.get("leisure") == "outdoor_seating") {
      Vec3 c{}; for (auto& p : w.pts) c += p; pois.push_back(c / float(w.pts.size()));
    }
  }
  if (canalWays.empty()) { st.notes.push_back("no canal water in the map"); return st; }
  auto water = [&](float x, float z) { return !land.contains(x, z) || inland.contains(x, z); };
  float bx0 = 1e9f, bz0 = 1e9f, bx1 = -1e9f, bz1 = -1e9f;
  for (auto* w : canalWays) for (auto& p : w->pts) { bx0 = std::min(bx0, p.x); bx1 = std::max(bx1, p.x); bz0 = std::min(bz0, p.z); bz1 = std::max(bz1, p.z); }
  bx0 -= 60; bz0 -= 60; bx1 += 60; bz1 += 60;

  // ---- obstacles: low parts (below 2.2 m) of static instances already in the scene, as local boxes
  struct LowBox { bool ok = false; float x0, x1, z0, z1, top; };
  std::unordered_map<uint32_t, LowBox> low;
  struct Obs { Instance in; LowBox b; };   // copies: the scene's instance vector grows while placing
  std::unordered_map<int64_t, std::vector<Obs>> obsGrid; const float oc = 16;
  for (const Instance& in : sc.objects) {
    if (in.p.x < bx0 || in.p.x > bx1 || in.p.z < bz0 || in.p.z > bz1 || in.nearD > 60) continue;
    auto it = low.find(in.mesh);
    if (it == low.end()) {
      LowBox b; b.x0 = b.z0 = 1e9f; b.x1 = b.z1 = b.top = -1e9f;
      const Mesh& m = sc.meshes[in.mesh];
      if (m.v.size() < 40000) for (const Vertex& v : m.v) { b.top = std::max(b.top, v.p.y); if (v.p.y < 2.2f) { b.x0 = std::min(b.x0, v.p.x); b.x1 = std::max(b.x1, v.p.x); b.z0 = std::min(b.z0, v.p.z); b.z1 = std::max(b.z1, v.p.z); b.ok = true; } }
      if (b.ok && (b.x1 - b.x0 > 8 || b.z1 - b.z0 > 8)) b.ok = false;
      it = low.emplace(in.mesh, b).first;
    }
    if (!it->second.ok) continue;
    obsGrid[Rings::key(int(std::floor(in.p.x / oc)), int(std::floor(in.p.z / oc)))].push_back({in, it->second});
  }
  auto obstacleGap = [&](Vec3 p, float tallExtra) {  // clearance to the nearest obstacle footprint (minus tallExtra for tall ones)
    float best = 1e9f; int cx = int(std::floor(p.x / oc)), cz = int(std::floor(p.z / oc));
    for (int gx = -1; gx <= 1; gx++) for (int gz = -1; gz <= 1; gz++) {
      auto it = obsGrid.find(Rings::key(cx + gx, cz + gz)); if (it == obsGrid.end()) continue;
      for (const Obs& o : it->second) {
        Vec3 d = p - o.in.p; float c = std::cos(o.in.yaw), s = std::sin(o.in.yaw);
        float lx = (d.x * c + d.z * s) / std::max(1e-3f, o.in.scale.x), lz = (-d.x * s + d.z * c) / std::max(1e-3f, o.in.scale.z);
        float dx = std::max({o.b.x0 - lx, 0.f, lx - o.b.x1}), dz = std::max({o.b.z0 - lz, 0.f, lz - o.b.z1});
        float g = std::hypot(dx, dz) * std::min(o.in.scale.x, o.in.scale.z);
        if (o.b.top * o.in.scale.y > 3.f) g -= tallExtra;
        best = std::min(best, g);
      }
    }
    return best;
  };
  // ---- placed items grid
  std::unordered_map<int64_t, std::vector<int>> itemGrid; const float ic = 8;
  auto itemGap = [&](Vec3 p, float r) {
    float best = 1e9f; int cx = int(std::floor(p.x / ic)), cz = int(std::floor(p.z / ic));
    for (int gx = -1; gx <= 1; gx++) for (int gz = -1; gz <= 1; gz++) {
      auto it = itemGrid.find(Rings::key(cx + gx, cz + gz)); if (it == itemGrid.end()) continue;
      for (int id : it->second) { const Item& o = items[id]; if (o.kind == Kind::Umbrella || o.kind == Kind::Parasol) continue; best = std::min(best, std::hypot(o.p.x - p.x, o.p.z - p.z) - o.r - r); }
    }
    return best;
  };
  auto nearBridgeEnd = [&](Vec3 p, float r) { for (auto& e : bridgeEnds) if (std::hypot(e.x - p.x, e.z - p.z) < r) return true; return false; };
  auto onCrossPath = [&](Vec3 p, Vec3 along, float r) {
    for (auto& [a, b] : crossPaths) {
      Vec3 d = flat(b - a); float L = length(d); if (L < 1e-3f) continue; d = d / L;
      if (std::fabs(dot(d, along)) > 0.6f) continue;  // paths running along the quay are the promenade itself
      float t = std::clamp(dot(flat(p - a), d), 0.f, L); Vec3 q = a + d * t;
      if (std::hypot(q.x - p.x, q.z - p.z) < r) return true;
    }
    return false;
  };
  // ground footprint test: dry, outside buildings, off roads and pavements, clear of other layers and furniture
  auto clearAt = [&](Vec3 p, float r, Vec3 along, float tallExtra) {
    for (int k = 0; k <= 8; k++) {
      float a = 2 * PI * k / 8, rr = k == 8 ? 0 : r + 0.6f; float x = p.x + rr * std::cos(a), z = p.z + rr * std::sin(a);
      if (water(x, z)) return false;
      float rb = k == 8 ? 0 : r + 0.35f; float xb = p.x + rb * std::cos(a), zb = p.z + rb * std::sin(a);
      if (buildings.contains(xb, zb)) return false;
    }
    if (canals.edgeDist(p.x, p.z, 4) < r + 0.85f) return false;   // keep off the coping and its railing
    if (buildings.edgeDist(p.x, p.z, 2) < r + 0.3f) return false;
    if (fp.onPaved(p.x, p.z, r + 0.4f) || fp.onCarriageway(p.x, p.z, 0.f)) return false;
    if (nearBridgeEnd(p, 6.5f + r)) return false;
    if (onCrossPath(p, along, r + 1.0f)) return false;
    if (obstacleGap(p, tallExtra) < r + 0.2f) return false;
    if (itemGap(p, r) < 0.12f) return false;
    return true;
  };

  // ---- templates
  uint32_t mSet[kSets][2], mPar[kCanvas][2], mClosed[kCanvas], mUmb[2][2], mPl[2][2], mHost[2], mStan, mLant;
  for (int v = 0; v < kSets; v++) for (int l = 0; l < 2; l++) mSet[v][l] = sc.add(tableSet(v, l));
  for (int c = 0; c < kCanvas; c++) { for (int l = 0; l < 2; l++) mPar[c][l] = sc.add(parasol(canvas(c), 1.5f, 2.75f, l, false)); mClosed[c] = sc.add(closedParasol(canvas(c))); }
  for (int c = 0; c < 2; c++) for (int l = 0; l < 2; l++) mUmb[c][l] = sc.add(parasol(c ? Color{0.90f, 0.89f, 0.86f} : canvas(1), 2.8f, 3.7f, l, true));
  for (int v = 0; v < 2; v++) for (int l = 0; l < 2; l++) mPl[v][l] = sc.add(planter(v, l));
  for (int l = 0; l < 2; l++) mHost[l] = sc.add(hostStand(l));
  mStan = sc.add(stanchion()); mLant = sc.add(floorLantern());

  auto put = [&](uint32_t mesh, Vec3 p, float yaw, float n, float f, Color tint = {1, 1, 1}) { sc.objects.push_back(Instance{mesh, p, yaw, {1, 1, 1}, tint, n, f}); };
  auto addItem = [&](Kind k, Vec3 p, float yaw, float r, int venue) {
    items.push_back({k, p, yaw, r, venue});
    itemGrid[Rings::key(int(std::floor(p.x / ic)), int(std::floor(p.z / ic)))].push_back(int(items.size() - 1));
  };

  // ---- sample every canal quay: frontage depth from the coping to the first facade along the land normal
  struct Smp { Vec3 q, d, n; float depth; bool ok; };
  std::vector<std::vector<Smp>> runs;
  for (const Way* cw : canalWays) {
    const auto& P = cw->pts; size_t N = P.size();
    std::vector<Smp> cur;
    auto flush = [&]() { if (cur.size() >= 8) runs.push_back(cur); cur.clear(); };
    for (size_t i = 0; i < N; i++) {
      Vec3 a = flat(P[i]), b = flat(P[(i + 1) % N]); Vec3 d = b - a; float L = length(d);
      if (L < 3) { flush(); continue; }
      d = d / L; Vec3 n{-d.z, 0, d.x};
      Vec3 mid = (a + b) * 0.5f;
      if (water(mid.x + n.x * 2, mid.z + n.z * 2)) n = -n;
      if (water(mid.x + n.x * 2, mid.z + n.z * 2)) { flush(); continue; }
      st.frontageM += L;
      for (float s = 1.5f; s <= L - 1.5f; s += 1.f) {
        Vec3 q = a + d * s; float depth = 0; bool ok = false;
        for (float t = 1.f; t <= 45.f; t += 0.5f) {
          Vec3 p = q + n * t;
          if (buildings.contains(p.x, p.z)) { depth = t; ok = true; break; }
          if (water(p.x, p.z) || fp.onPaved(p.x, p.z, 0.3f)) break;
        }
        if (ok && depth < 5.f) ok = false;
        if (!cur.empty() && (!ok || !cur.back().ok || std::fabs(cur.back().depth - depth) > 2.5f || dot(cur.back().d, d) < 0.94f)) {
          if (!ok) { flush(); continue; }
          if (!cur.back().ok || std::fabs(cur.back().depth - depth) > 2.5f || dot(cur.back().d, d) < 0.94f) flush();
        }
        if (ok) cur.push_back({q, d, n, depth, ok});
      }
      flush();
    }
  }

  // ---- venues along each frontage run
  int venueId = 0;
  for (size_t ri = 0; ri < runs.size(); ri++) {
    const auto& R = runs[ri];
    uint64_t hr = uint64_t(std::llround(R[0].q.x * 10)) * 73856093ull ^ uint64_t(std::llround(R[0].q.z * 10)) * 19349663ull;
    size_t i = size_t(2 + 6 * hf(hr));
    int slot = 0;
    while (i + 6 < R.size()) {
      uint64_t h = hr + 977ull * slot++;
      size_t len = size_t(8 + 7 * hf(h + 1));
      size_t j = std::min(R.size() - 1, i + len);
      if (j - i < 6) break;
      const Smp &A = R[i], &B = R[j];
      Vec3 c = (A.q + B.q) * 0.5f;
      float depth = 1e9f; for (size_t k = i; k <= j; k++) depth = std::min(depth, R[k].depth);
      bool poi = false; for (auto& p : pois) if (std::hypot(p.x - (c.x + A.n.x * depth), p.z - (c.z + A.n.z * depth)) < 22) poi = true;
      bool take = poi || hf(h + 2) < 0.68f;
      if (take) {
        Venue V{A.q, B.q, A.n, depth, int(hf(h + 3) * 1000), 0, poi};
        Vec3 d = unit(flat(B.q - A.q)), n = A.n; float vl = length(flat(B.q - A.q));
        int canvasC = int(hf(h + 4) * kCanvas), set0 = int(hf(h + 5) * kSets) % kSets, set1 = (set0 + 1 + int(hf(h + 6) * 2)) % kSets;
        if (canvasC == 4 && hf(h + 7) < 0.6f) canvasC = int(hf(h + 8) * 4);
        size_t it0 = items.size(), ob0 = sc.objects.size();
        float yawQ = yawOf(d);
        int tables = 0;
        auto placeSet = [&](Vec3 p, int v, float yawJ) {
          if (!clearAt(p, 0.95f, d, 0.2f)) return false;
          Vec3 g{p.x, kGroundY, p.z};
          put(mSet[v][0], g, yawQ + yawJ, 0, kNear); put(mSet[v][1], g, yawQ + yawJ, kNear, kSetFar);
          addItem(Kind::Table, g, yawQ + yawJ, 0.95f, venueId); items.back().set = v; tables++; return true;
        };
        // open parasol with its pole through a table (canvas 1.5 m half width at 2.3..2.8 m): 3.3 m off facades so it
        // clears the shop awnings, 1.9 m off tall trunks and lamp posts. Overhead only, so not a ground item.
        auto parasolOver = [&](Vec3 p) {
          if (buildings.edgeDist(p.x, p.z, 4) < 3.3f || obstacleGap(p, 0) < 1.9f || canals.edgeDist(p.x, p.z, 4) < 1.0f) return false;
          Vec3 g{p.x, kGroundY, p.z};
          put(mPar[canvasC][0], g, yawQ, 0, kNear); put(mPar[canvasC][1], g, yawQ, kNear, kCanvasFar);
          items.push_back({Kind::Parasol, g, yawQ, 0.f, venueId}); return true;
        };
        auto placeClosed = [&](Vec3 p) {   // furled parasol standing on its own base
          if (buildings.edgeDist(p.x, p.z, 4) < 1.5f || !clearAt(p, 0.3f, d, 0.4f)) return false;
          Vec3 g{p.x, kGroundY, p.z}; put(mClosed[canvasC], g, yawQ, 0, kSmallFar * 2);
          addItem(Kind::Closed, g, yawQ, 0.3f, venueId); return true;
        };
        std::vector<Vec3> rope;   // stanchion line on the walkway side
        float outer = 0;
        if (depth >= 7.5f) {
          // rail terrace: tables between the railing and a clear walk in front of the shops, parasols over them
          V.layout = depth >= 14.f ? 2 : 1;
          int rows = depth >= 10.5f ? 2 : 1;
          outer = rows == 2 ? 5.0f : 3.6f;
          for (int r = 0; r < rows; r++) {
            int k = 0;
            for (float u = 1.4f; u <= vl - 1.4f; u += 2.25f, k++) {
              float jitter = 0.18f * (hf(h + 31 + uint64_t(u * 7) + r * 101) - 0.5f);
              Vec3 p = A.q + d * (u + jitter) + n * (r ? 3.95f : 2.25f);
              if (placeSet(p, (r + k) % 3 ? set0 : set1, 0.35f * (hf(h + 41 + uint64_t(u * 5)) - 0.5f)) && (k + r) % 2 == 0) parasolOver(p);
            }
          }
          if (hf(h + 51) < 0.35f) placeClosed(A.q + d * (vl - 0.6f) + n * 1.35f);
        } else {
          // shopfront terrace: a row against the facade under the shop awnings, clear walk by the railing
          V.layout = 0;
          for (float u = 1.3f; u <= vl - 1.3f; u += 2.3f)
            placeSet(A.q + d * u + n * (depth - 1.45f), u < 3 ? set1 : set0, 0.3f * (hf(h + 61 + uint64_t(u * 3)) - 0.5f));
          outer = depth - 2.75f;
        }
        if (tables >= 2) {
          // planters close the terrace ends, a host stand and lantern by the opening, brass stanchions and rope along the walk
          float pn = V.layout == 0 ? depth - 1.45f : (outer - 0.4f) * 0.5f + 0.9f;
          int pv = int(hf(h + 9) * 2);
          for (int e = 0; e < 2; e++) {
            Vec3 p = A.q + d * (e ? vl - 0.1f : 0.1f) + n * pn;
            if (clearAt(p, 0.6f, d, 0.2f)) { Vec3 g{p.x, kGroundY, p.z}; put(mPl[pv][0], g, yawQ, 0, kNear); put(mPl[pv][1], g, yawQ, kNear, 200); addItem(Kind::Planter, g, yawQ, 0.6f, venueId); }
          }
          Vec3 hp = A.q + d * (vl * (hf(h + 10) < 0.5f ? 0.2f : 0.8f)) + n * (V.layout == 0 ? depth - 3.1f : outer + 0.55f);
          if (V.layout != 0 || depth - 3.1f > 2.2f) {
            if (clearAt(hp, 0.4f, d, 0.2f)) {
              Vec3 g{hp.x, kGroundY, hp.z}; float hy = yawOf(V.layout == 0 ? n : n * -1.f) + PI;
              put(mHost[0], g, hy, 0, kNear); put(mHost[1], g, hy, kNear, kSmallFar); addItem(Kind::Host, g, hy, 0.4f, venueId);
              Vec3 lp = hp + d * 0.95f;
              if (clearAt(lp, 0.25f, d, 0.2f)) { Vec3 gl{lp.x, kGroundY, lp.z}; put(mLant, gl, yawQ, 0, kSmallFar); addItem(Kind::Lantern, gl, yawQ, 0.25f, venueId); }
            }
          }
          if (V.layout != 0 && (hf(h + 11) < 0.7f || poi)) {
            float sn = outer + 0.05f;
            for (float u = 0.8f; u <= vl - 0.8f; u += 2.1f) {
              if (std::fabs(u - vl * 0.5f) < 1.0f) { if (rope.size() >= 2) { rope.push_back(Vec3{1e9f, 0, 0}); } continue; }  // opening
              Vec3 p = A.q + d * u + n * sn;
              if (!clearAt(p, 0.16f, d, 0.2f)) { rope.push_back(Vec3{1e9f, 0, 0}); continue; }
              Vec3 g{p.x, kGroundY, p.z}; put(mStan, g, 0, 0, kSmallFar * 0.6f); addItem(Kind::Stanchion, g, 0, 0.16f, venueId);
              rope.push_back(g);
            }
          }
          // broad plaza: big white or teal square umbrellas over further table groups (survey v04-0138)
          if (V.layout == 2) {
            for (float u = 3.5f; u <= vl - 3.0f; u += 7.5f) {
              Vec3 c2 = A.q + d * u + n * std::min(depth - 6.5f, 8.5f);
              if (buildings.edgeDist(c2.x, c2.z, 8) < 5.0f || obstacleGap(c2, 3.2f) < 0.6f || !clearAt(c2, 0.5f, d, 2.8f)) continue;
              Vec3 g{c2.x, kGroundY, c2.z}; int uc = hf(h + 71 + uint64_t(u)) < 0.7f ? 1 : 0;
              int got = 0;
              for (int k = 0; k < 4; k++) { float a = PI * 0.5f * k + PI * 0.25f; Vec3 tp = c2 + d * (1.55f * std::cos(a)) + n * (1.55f * std::sin(a)); got += placeSet(tp, (k + set0) % kSets, 0.4f * (hf(h + 81 + k) - 0.5f)); }
              if (got >= 2) { put(mUmb[uc][0], g, yawQ, 0, kNear + 30); put(mUmb[uc][1], g, yawQ, kNear + 30, kCanvasFar + 120); addItem(Kind::Umbrella, g, yawQ, 0.5f, venueId); }
            }
          }
          venues.push_back(V); venueId++;
          // rope swags between consecutive stanchions (one small mesh per venue, near band only)
          Geo rg;
          for (size_t k = 0; k + 1 < rope.size(); k++) {
            Vec3 p0 = rope[k], p1 = rope[k + 1];
            if (p0.x > 1e8f || p1.x > 1e8f || length(flat(p1 - p0)) > 2.6f) continue;
            std::vector<Vec3> sw; for (int s = 0; s <= 8; s++) { float t = s / 8.f; Vec3 q = p0 + (p1 - p0) * t; q.y += 0.84f - 0.13f * 4 * t * (1 - t); sw.push_back(q); }
            rg.pipe(sw, 0.017f, Color{0.40f, 0.05f, 0.09f}, Cloth, 6);
          }
          if (!rg.empty()) {
            Vec3 lo, hi; Geo::bounds(rg.m, lo, hi); Vec3 cc = (lo + hi) * 0.5f;
            for (auto& v : rg.m.v) v.p = v.p - cc;
            uint32_t id = rg.finish(sc); put(id, cc, 0, 0, kSmallFar * 0.6f);
          }
        } else {  // too cramped for a terrace: undo
          for (size_t k = it0; k < items.size(); k++) {
            const Item& o = items[k]; auto& cell = itemGrid[Rings::key(int(std::floor(o.p.x / ic)), int(std::floor(o.p.z / ic)))];
            cell.erase(std::remove(cell.begin(), cell.end(), int(k)), cell.end());
          }
          items.resize(it0); sc.objects.resize(ob0);
        }
      }
      i = j + size_t(4 + 9 * hf(h + 12));
    }
  }
  { auto [ng, nt] = guests::seat(sc, items, venues); st.guests = ng; st.seatedTables = nt; }   // guests on the chairs just placed
  for (const Item& it : items) switch (it.kind) {
    case Kind::Table: st.tables++; break; case Kind::Parasol: case Kind::Closed: st.parasols++; break; case Kind::Umbrella: st.umbrellas++; break;
    case Kind::Planter: st.planters++; break; case Kind::Host: st.hosts++; break; case Kind::Stanchion: st.stanchions++; break; case Kind::Lantern: st.lanterns++; break; }
  st.venues = venues.size(); for (auto& v : venues) st.poiVenues += v.poi;
  blockGridRef() = itemGrid;
  for (size_t i = m0; i < sc.meshes.size(); i++) {
    st.vertices += sc.meshes[i].v.size(); st.triangles += sc.meshes[i].i.size() / 3;
    st.bytes += sc.meshes[i].v.size() * sizeof(Vertex) + sc.meshes[i].i.size() * 4;
  }
  st.meshes = sc.meshes.size() - m0; st.instances = sc.objects.size() - o0;
  return st;
}
}  // namespace pearl::quays

#include "QuayGuests.hpp"   // seated guests: seat() is called from build above, animate() from animateStreetLife
