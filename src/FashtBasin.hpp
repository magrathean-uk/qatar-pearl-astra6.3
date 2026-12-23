#pragma once
// Drive 23, Floresta end of Pearl Boulevard: the fountain inside roundabout
// 151530851. Stone, water and spray only (no planting). Registered on OSM
// pool 1035280668 and the roundabout ring, fail closed. Private to Terrain,
// which replaces the generic flat pool for the registered ring index.
// Dimensions, survey and caveats: docs/FashtBasin.md.
#include "Geo.hpp"
#include "MedinaSpray.metal.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace pearl::fashtbasin {
constexpr int64_t kPoolId = 1035280668, kRingId = 151530851;
constexpr uint32_t kPoolShape = 0x36d93b1eu, kRingShape = 0x2ec852cfu;  // FNV-1a over ordered centimetres
constexpr float kPi = 3.14159265f;
// Authored centre from the pool ring (x, z), north is -z.
constexpr float cx = 1205.45f, cz = 45.30f;
// Heights in world metres. Island grass (Roads) is at +.20; nothing here is
// coplanar with it: walls run from footY below it, the lowest top is floorY.
constexpr float grassY = .20f, footY = .12f, floorY = .26f;
constexpr float waterR = 16.86f, lipR = 17.24f, lipTop = .54f, waterY = .48f;
constexpr float stepOuter = 12.1f, stepInner = 8.3f, centreRim = 1.27f, centreWater = 1.23f, centreFloor = 1.02f;
constexpr int stepCount = 4;
constexpr float drumR = 2.65f, drumOff = 7.35f, drumTop = 1.92f, drumRim = .20f, soilY = 1.86f;
constexpr float hedgeR = 2.15f, hedgeH = .55f;  // reserved for the planting layer, on soilY
constexpr float planterHalf = 1.45f, planterUpper = 1.18f, planterRing = 17.05f, plinthStep = .62f, plinthTop = .85f, planterSoil = .81f;
constexpr float jetRing = 15.3f, jetHeight = 1.05f;
constexpr int jetCount = 20, centreJets = 7;
// LOD bands (camera to bounding centre).
constexpr float nearStone = 220.f, farStone = 1500.f, nearDrum = 260.f, farDrum = 1200.f, planterFar = 900.f;
constexpr float nearJet = 140.f, farJet = 380.f;

inline float stepWidth() { return (stepOuter - stepInner) / stepCount; }
inline float stepTop(int k) { return waterY + (centreRim - waterY) * float(k + 1) / stepCount; }  // k=0 outermost
inline Vec3 world(float r, float a, float y) { return {cx + r * std::cos(a), y, cz + r * std::sin(a)}; }
inline Vec3 drumCentre(int i) { return {cx + (i & 1 ? drumOff : -drumOff), 0, cz + (i & 2 ? drumOff : -drumOff)}; }
inline float jetAngle(int k) { return -kPi / 2 + (float(k) + .5f) * 2 * kPi / jetCount; }  // none on N, E, S or W
inline Vec3 planterCentre(int k) { float a = -kPi / 2 + float(k) * kPi / 2; return world(planterRing, a, 0); }  // N, E, S, W
inline uint32_t hash(int a, int b) { uint32_t h = uint32_t(a) * 374761393u + uint32_t(b) * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
inline float hashf(int a, int b) { return float(hash(a, b) & 0xffff) / 65535.f; }

inline uint32_t shape(const Way& w) {
  uint32_t h = 2166136261u;
  for (Vec3 p : w.pts) for (float u : {p.x, p.z}) h = (h ^ uint32_t(std::lround(u * 100))) * 16777619u;
  return h;
}

// --------------------------------------------------------------- registration
// Both layers carry the same registration: exactly one pool and one roundabout
// road with these ids, exact tag sets, closed, node counts and ordered shapes.
struct Site {
  static constexpr size_t absent = size_t(-1);
  bool ok = false;
  std::string why;
  const Way* pool = nullptr;
  const Way* ring = nullptr;
  size_t index = absent;  // Terrain's waterC ring for the pool, recorded once

  explicit Site(const MapData& map) {
    int pools = 0, rings = 0;
    for (const Way& w : map.ways) {
      if (w.id == kPoolId) { ++pools; pool = &w; }
      if (w.id == kRingId && w.get("pearl") == "road") { ++rings; ring = &w; }
    }
    if (pools != 1) { why = pools ? "fashtbasin: pool 1035280668 duplicated" : "fashtbasin: pool 1035280668 missing"; pool = nullptr; return; }
    if (rings != 1) { why = rings ? "fashtbasin: roundabout 151530851 duplicated" : "fashtbasin: roundabout 151530851 missing"; ring = nullptr; return; }
    const std::map<std::string, std::string> poolTags{{"natural", "water"}, {"osm", "way"}, {"pearl", "water"}, {"water", "pool"}};
    const std::map<std::string, std::string> ringTags{{"highway", "secondary"}, {"horse", "no"}, {"junction", "roundabout"},
        {"lanes", "3"}, {"maxspeed", "60"}, {"oneway", "yes"}, {"osm", "way"}, {"pearl", "road"}, {"pearl:lane_width", "3.4"},
        {"pearl:lanes", "3"}, {"pearl:width", "10.2"}, {"surface", "asphalt"}};
    auto same = [](const Way& w, const std::map<std::string, std::string>& t) {
      return std::map<std::string, std::string>(w.tags.begin(), w.tags.end()) == t;
    };
    if (!pool->closed || pool->pts.size() != 19) { why = "fashtbasin: pool ring changed"; return; }
    if (!ring->closed || ring->pts.size() != 42) { why = "fashtbasin: roundabout ring changed"; return; }
    if (!same(*pool, poolTags)) { why = "fashtbasin: pool tags changed"; return; }
    if (!same(*ring, ringTags)) { why = "fashtbasin: roundabout tags changed"; return; }
    for (const Way* w : {pool, ring}) for (Vec3 p : w->pts) if (p.y != 0 || !std::isfinite(p.x) || !std::isfinite(p.z)) { why = "fashtbasin: bad node"; return; }
    if (shape(*pool) != kPoolShape) { why = "fashtbasin: pool shape or order changed"; return; }
    if (shape(*ring) != kRingShape) { why = "fashtbasin: roundabout shape or order changed"; return; }
    // Geometry sanity on top of the trace: the water is the authored circle and the
    // whole fountain stays a clear metre inside the carriageway.
    for (Vec3 p : pool->pts) if (std::abs(std::hypot(p.x - cx, p.z - cz) - 16.75f) > .3f) { why = "fashtbasin: pool off the authored circle"; return; }
    if (clearance() < 1.f) { why = "fashtbasin: fountain reaches the carriageway"; return; }
    ok = true;
  }
  // Smallest distance from the fountain's outer footprint to the inner kerb line.
  float clearance() const {
    if (!ring) return -1;
    const float hw = 5.1f, reach = planterRing + planterHalf * 1.4143f;
    float best = 1e9f;
    const size_t n = ring->pts.size();
    for (size_t i = 0; i < n; ++i) {
      Vec3 a = ring->pts[i], b = ring->pts[(i + 1) % n], d = b - a;
      float t = std::clamp(((cx - a.x) * d.x + (cz - a.z) * d.z) / std::max(1e-6f, d.x * d.x + d.z * d.z), 0.f, 1.f);
      best = std::min(best, std::hypot(a.x + d.x * t - cx, a.z + d.z * t - cz) - hw - reach);
    }
    return best;
  }
  // Called from Terrain's water classification with the ring index it is about to use.
  void record(const Way& w, size_t ringIndex) {
    if (!ok || &w != pool) return;
    if (index != absent) { ok = false; why = "fashtbasin: pool recorded twice"; index = absent; return; }
    index = ringIndex;
  }
  bool owns(size_t ringIndex) const { return ok && index != absent && ringIndex == index; }
  // TerrainField: keep Ground::Pool on the mapped ring, report the rendered top.
  bool sample(float x, float z, float& y) const {
    if (!ok) return false;
    float r = std::hypot(x - cx, z - cz);
    if (r > waterR) return false;
    for (int i = 0; i < 4; ++i) { Vec3 c = drumCentre(i); if (std::hypot(x - c.x, z - c.z) < drumR) { y = std::hypot(x - c.x, z - c.z) < drumR - drumRim ? soilY : drumTop; return true; } }
    if (r < stepInner) y = centreWater;
    else if (r < stepOuter) y = stepTop(std::clamp(int((stepOuter - r) / stepWidth()), 0, stepCount - 1));
    else y = waterY;
    return true;
  }
};

// Where the renderer animates these sprays. medinaSpray::floresta repeats these bounds as
// plain numbers, so change both together. Every spray vertex passes; nothing else here is Paint.
inline bool admits(float x, float y, float z) {
  float r = std::hypot(x - cx, z - cz);
  if (std::abs(r - jetRing) <= .6f) return y >= waterY - .05f && y <= waterY + jetHeight * 1.12f + .1f;
  return r <= 1.3f && y >= centreWater - .05f && y <= centreWater + 1.15f;
}

// --------------------------------------------------------------- mesh helpers
struct Builder {
  Geo g;
  void tri(uint32_t a, uint32_t b, uint32_t c) {
    Vec3 n = cross(g.m.v[b].p - g.m.v[a].p, g.m.v[c].p - g.m.v[a].p);
    if (length(n) < 1e-9f) return;
    if (dot(n, g.m.v[a].n + g.m.v[b].n + g.m.v[c].n) < 0) std::swap(b, c);
    g.tri3(a, b, c);
  }
  void quad(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { tri(a, b, c); tri(a, c, d); }
};
struct Pt { float r, y; };
// Revolve a profile (solid on the right of travel) about the fountain axis.
// Each profile edge is its own strip with the edge's normal; each panel of
// 'panel' segments gets its own vertices and a small tint step.
template <class Tint>
inline void revolve(Builder& b, const std::vector<Pt>& prof, int segs, int panel, Vec3 axis, Tint tint,
                    const std::vector<Material>& mats, float uScale = 1.f) {
  for (size_t e = 0; e + 1 < prof.size(); ++e) {
    Pt p0 = prof[e], p1 = prof[e + 1];
    float dr = p1.r - p0.r, dy = p1.y - p0.y, L = std::hypot(dr, dy);
    if (L < 1e-5f) continue;
    float nr = -dy / L, ny = dr / L;
    for (int s0 = 0; s0 < segs; s0 += panel) {
      int s1 = std::min(segs, s0 + panel);
      Color c = tint(int(e), s0 / panel);
      Material m = mats[std::min(e, mats.size() - 1)];
      std::vector<uint32_t> lo, hi;
      for (int s = s0; s <= s1; ++s) {
        float a = 2 * kPi * float(s) / segs, ca = std::cos(a), sa = std::sin(a);
        Vec3 n{nr * ca, ny, nr * sa};
        Vec3 q0{axis.x + p0.r * ca, p0.y, axis.z + p0.r * sa}, q1{axis.x + p1.r * ca, p1.y, axis.z + p1.r * sa};
        if (m == Stone || m == Sand) {  // world-planar grain, continuous across panels
          lo.push_back(b.g.vtx(q0, n, q0.x * .5f, (q0.z + q0.y) * .5f, c, m));
          hi.push_back(b.g.vtx(q1, n, q1.x * .5f, (q1.z + q1.y) * .5f, c, m));
          continue;
        }
        float arc = a * std::max(.5f, (p0.r + p1.r) * .5f) * uScale;  // tile courses: u along the arc, v up the face
        lo.push_back(b.g.vtx(q0, n, arc, 0, c, m));
        hi.push_back(b.g.vtx(q1, n, arc, L * uScale, c, m));
      }
      for (size_t i = 0; i + 1 < lo.size(); ++i) b.quad(lo[i], lo[i + 1], hi[i + 1], hi[i]);
    }
  }
}
// Flat disc or annulus at y, up normal, rings of given radii (r[0] may be 0).
template <class Col>
inline void annulus(Builder& b, Vec3 axis, const std::vector<float>& radii, float y, int segs, Material m, Col col) {
  const Vec3 up{0, 1, 0};
  std::vector<std::vector<uint32_t>> rows;
  for (float r : radii) {
    std::vector<uint32_t> row;
    int n = r <= 0 ? 1 : segs;
    for (int s = 0; s < n; ++s) {
      float a = 2 * kPi * float(s) / segs;
      Vec3 q{axis.x + r * std::cos(a), y, axis.z + r * std::sin(a)};
      row.push_back(b.g.vtx(q, up, q.x * .5f, q.z * .5f, col(r, a), m));
    }
    rows.push_back(row);
  }
  for (size_t k = 0; k + 1 < rows.size(); ++k) {
    const auto &A = rows[k], &B = rows[k + 1];
    for (int s = 0; s < segs; ++s) {
      int t = (s + 1) % segs;
      if (A.size() == 1) b.tri(A[0], B[s], B[t]);
      else b.quad(A[s], A[t], B[t], B[s]);
    }
  }
}

// --------------------------------------------------------------- materials
inline Color lipStone(int panel) { return Color{.885f, .855f, .79f} * (.965f + .05f * hashf(panel, 11)); }
inline Color stepStone(int step, int panel) {
  const Color base[stepCount] = {{.36f, .32f, .285f}, {.33f, .30f, .27f}, {.375f, .335f, .295f}, {.345f, .31f, .275f}};
  return base[step] * (.95f + .08f * hashf(panel, 31 + step));
}
inline Color granite(int panel, float k) { return Color{.30f, .285f, .265f} * k * (.93f + .1f * hashf(panel, 47)); }
inline Color outerWater(float r) { float t = std::clamp((r - stepOuter) / (waterR - stepOuter), 0.f, 1.f); return Color{.34f, .74f, .88f} * (1 - t) + Color{.44f, .82f, .90f} * t; }
inline Color centreWaterCol(float r) { float t = std::clamp(r / stepInner, 0.f, 1.f); return Color{.24f, .62f, .84f} * (1 - t) + Color{.34f, .72f, .88f} * t; }

// Basin: lip, terraces and floors into b, both water surfaces into w. LOD by segments.
inline void basin(Builder& b, Builder& w, int segs, bool detail) {
  const Vec3 axis{cx, 0, cz};
  const int panel = detail ? 2 : 1;
  // Lip: tiled granite inside down to the floor, rounded pale crown, granite outside below the grass.
  std::vector<Pt> lip{{waterR, floorY}, {waterR, lipTop - .025f}, {waterR + .05f, lipTop - .006f}, {(waterR + lipR) * .5f, lipTop},
                      {lipR - .05f, lipTop - .006f}, {lipR, lipTop - .025f}, {lipR, footY}};
  revolve(b, lip, segs, panel, axis, [&](int e, int p) {
    if (e == 0) return granite(p, 1.35f);
    if (e == 5) return granite(p, 1.7f);
    return lipStone(p);
  }, {Tile, Stone, Stone, Stone, Stone, Tile}, 1.f / .6f);
  // Terraces from the central pool floor out to the outer basin floor.
  std::vector<Pt> ter{{stepInner, centreFloor}};
  std::vector<Material> mats;
  for (int k = stepCount - 1; k >= 0; --k) {
    float rIn = stepOuter - stepWidth() * float(k + 1), rOut = stepOuter - stepWidth() * float(k);
    ter.push_back({rIn, stepTop(k)}); mats.push_back(Tile);
    ter.push_back({rOut, stepTop(k)}); mats.push_back(Stone);
  }
  ter.push_back({stepOuter, floorY}); mats.push_back(Tile);
  revolve(b, ter, segs, panel, axis, [&](int e, int p) {
    int k = stepCount - 1 - e / 2;
    if (e % 2 == 0) return granite(p + 7 * k, e == 0 ? 1.15f : 1.f);
    return stepStone(std::clamp(k, 0, stepCount - 1), p);
  }, mats, 1.f / .6f);
  // Outer water and its floor (both in the annulus), central water and floor.
  int rings = detail ? 3 : 1;
  std::vector<float> outer;
  for (int i = 0; i <= rings; ++i) outer.push_back(stepOuter + (waterR - stepOuter) * float(i) / rings);
  annulus(w, axis, outer, waterY, segs, Water, [&](float r, float a) { return outerWater(r) * (1 + .02f * std::sin(a * 7 + r)); });
  annulus(b, axis, {stepOuter, waterR}, floorY, segs, Tile, [&](float, float a) { return Color{.30f, .42f, .48f} * (.95f + .05f * std::sin(a * 11)); });
  std::vector<float> inner{0};
  for (int i = 1; i <= rings; ++i) inner.push_back(stepInner * float(i) / rings);
  annulus(w, axis, inner, centreWater, segs, Water, [&](float r, float a) { return centreWaterCol(r) * (1 + .015f * std::sin(a * 5 + r)); });
  annulus(b, axis, {0, stepInner}, centreFloor, segs, Tile, [&](float, float) { return Color{.18f, .34f, .46f}; });
}

// One drum in local coordinates (axis at origin): polished light grey tiled wall,
// stone rim, recessed planting pocket (soil, no plants).
inline void drum(Builder& b, int segs, bool detail) {
  const Vec3 axis{0, 0, 0};
  std::vector<Pt> wall{{drumR - drumRim, soilY}, {drumR - drumRim, drumTop}, {drumR - .03f, drumTop}, {drumR, drumTop - .03f}, {drumR, floorY}};
  revolve(b, wall, segs, detail ? 2 : 1, axis, [&](int e, int p) {
    if (e == 3) return Color{.74f, .75f, .745f} * (.96f + .06f * hashf(p, 5));  // polished granite drum face
    return Color{.82f, .81f, .78f} * (.97f + .04f * hashf(p, 9));
  }, {Stone, Stone, Stone, Tile}, 1.f / .5f);
  annulus(b, axis, {0, drumR - drumRim}, soilY, segs, Sand, [](float, float) { return Color{.36f, .29f, .21f}; });
}

// One square stepped planter in local coordinates, faces on the compass axes, base below the grass.
inline void planter(Builder& b) {
  const Vec3 up{0, 1, 0};
  auto box = [&](float half, float y0, float y1, Color c) {
    const Vec3 n[4] = {{0, 0, -1}, {1, 0, 0}, {0, 0, 1}, {-1, 0, 0}};
    for (int f = 0; f < 4; ++f) {
      Vec3 a = n[f] * half + Vec3{-n[f].z, 0, n[f].x} * half, d = n[f] * half - Vec3{-n[f].z, 0, n[f].x} * half;
      Color k = c * (.97f + .04f * hashf(f, int(half * 100)));
      uint32_t i0 = b.g.vtx({a.x, y0, a.z}, n[f], 0, 0, k, Stone), i1 = b.g.vtx({d.x, y0, d.z}, n[f], 2 * half, 0, k, Stone);
      uint32_t i2 = b.g.vtx({d.x, y1, d.z}, n[f], 2 * half, y1 - y0, k, Stone), i3 = b.g.vtx({a.x, y1, a.z}, n[f], 0, y1 - y0, k, Stone);
      b.quad(i0, i1, i2, i3);
    }
  };
  const Color cream{.86f, .82f, .74f};
  box(planterHalf, footY, plinthStep, cream * .97f);
  box(planterUpper, plinthStep, plinthTop, cream);
  // Step tread: square ring between the two boxes.
  auto ringTop = [&](float outer, float inner, float y, Color c, Material m) {
    const float o[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (int k = 0; k < 4; ++k) {
      int j = (k + 1) % 4;
      uint32_t a = b.g.vtx({o[k][0] * outer, y, o[k][1] * outer}, up, o[k][0] * outer * .5f, o[k][1] * outer * .5f, c, m);
      uint32_t bb = b.g.vtx({o[j][0] * outer, y, o[j][1] * outer}, up, o[j][0] * outer * .5f, o[j][1] * outer * .5f, c, m);
      uint32_t cc = b.g.vtx({o[j][0] * inner, y, o[j][1] * inner}, up, o[j][0] * inner * .5f, o[j][1] * inner * .5f, c, m);
      uint32_t d = b.g.vtx({o[k][0] * inner, y, o[k][1] * inner}, up, o[k][0] * inner * .5f, o[k][1] * inner * .5f, c, m);
      b.quad(a, bb, cc, d);
    }
  };
  ringTop(planterHalf, planterUpper, plinthStep, cream * .94f, Stone);
  const float coping = .16f, pocket = planterUpper - coping;
  ringTop(planterUpper, pocket, plinthTop, cream * 1.03f, Stone);
  // Pocket: inner walls down to the soil, then the soil square.
  const Vec3 n[4] = {{0, 0, 1}, {-1, 0, 0}, {0, 0, -1}, {1, 0, 0}};  // facing into the pocket
  const float o[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (int k = 0; k < 4; ++k) {
    int j = (k + 1) % 4;
    Vec3 A{o[k][0] * pocket, 0, o[k][1] * pocket}, B{o[j][0] * pocket, 0, o[j][1] * pocket};
    uint32_t i0 = b.g.vtx({A.x, planterSoil, A.z}, n[k], 0, 0, cream * .9f, Stone), i1 = b.g.vtx({B.x, planterSoil, B.z}, n[k], 1, 0, cream * .9f, Stone);
    uint32_t i2 = b.g.vtx({B.x, plinthTop, B.z}, n[k], 1, .04f, cream * .9f, Stone), i3 = b.g.vtx({A.x, plinthTop, A.z}, n[k], 0, .04f, cream * .9f, Stone);
    b.quad(i0, i1, i2, i3);
  }
  uint32_t s[4];
  for (int k = 0; k < 4; ++k) s[k] = b.g.vtx({o[k][0] * pocket, planterSoil, o[k][1] * pocket}, up, o[k][0], o[k][1], Color{.36f, .29f, .21f}, Sand);
  b.quad(s[0], s[1], s[2], s[3]);
}

// --------------------------------------------------------------- spray
namespace spray = medinaSpray;
inline float noise(int seed) { uint32_t v = uint32_t(seed) * 0x9e3779b9u; v = (v ^ (v >> 16)) * 0x7feb352du; return float((v ^ (v >> 15)) & 65535) / 65535.f; }
struct Flight {
  Vec3 from, to; float duration;
  Flight(Vec3 a, Vec3 b, float rise) : from(a), to(b) { duration = std::sqrt(2 * rise / 9.81f) + std::sqrt(2 * (rise + a.y - b.y) / 9.81f); }
  Vec3 point(float t) const { return from + (to - from) * t + Vec3{0, 1, 0} * (.5f * 9.81f * duration * duration * t * (1 - t)); }
  Vec3 velocity(float t) const { return (to - from) / duration + Vec3{0, 1, 0} * (9.81f * duration * (.5f - t)); }
};
// Move a spray vertex onto the Boulevard clock lane (as ClockBasin does).
inline void lane(Vertex& v) { v.u += float(spray::Boulevard - spray::Clock); }
inline void tag(Vertex& v, spray::Kind k, float s, int seed, float w = 0) { spray::mark(v, k, s, seed, w); lane(v); }

// Fine aerated vertical column: five-sided rings, separate capped lengths in
// the upper half, a few drops, a boil of foam cones and ripple arcs at the foot.
inline void column(Builder& b, const Flight& f, float radius, int seed, int steps, bool foot) {
  constexpr int sides = 5;
  const Vec3 up{0, 1, 0};
  const Vec3 across = unit(cross(f.to - f.from, up));
  const float v0 = length(f.velocity(0));
  auto ring = [&](float t, float k, int i, std::vector<uint32_t>& out) {
    Vec3 p = f.point(t), v = f.velocity(t), w = cross(unit(v), across);
    float r = radius * k * std::min(1.28f, std::sqrt(v0 / std::max(.2f, length(v))));
    out.clear();
    for (int j = 0; j < sides; ++j) {
      float a = 2 * kPi * j / sides + .29f * noise(seed + 79 * i);
      Vec3 n = across * std::cos(a) + w * std::sin(a);
      float value = .66f + .2f * noise(seed + 191 * i + 7 * j) + .08f * noise(53 * i + seed);  // white, never a solid flat stream
      uint32_t id = b.g.vtx(p + n * r, n, 0, 0, Color{.88f, .94f, .98f} * value, Paint);
      tag(b.g.m.v[id], spray::Jet, t * f.duration, seed, t);
      out.push_back(id);
    }
  };
  // Caps own their vertices with the axial normal, so every face keeps its normals.
  auto cap = [&](const std::vector<uint32_t>& rr, float t, bool start) {
    Vec3 n = unit(f.velocity(t)) * (start ? -1.f : 1.f);
    uint32_t c = b.g.vtx(f.point(t), n, 0, 0, Color{.80f, .87f, .92f}, Paint);
    tag(b.g.m.v[c], spray::Jet, t * f.duration, seed, t);
    std::vector<uint32_t> e;
    for (uint32_t id : rr) { Vertex v = b.g.m.v[id]; v.n = n; b.g.m.v.push_back(v); e.push_back(uint32_t(b.g.m.v.size() - 1)); }
    for (int j = 0; j < sides; ++j) b.tri(c, e[j], e[(j + 1) % sides]);
  };
  // A vertical column cannot carry one filament over its apex (the rings would
  // twist through 90 degrees), so it rises to just short of the crest, breaks
  // into aerated lengths there, and falls back as separate short lengths.
  std::vector<uint32_t> last, next;
  auto piece = [&](float t0, float t1, int n, float k, int idx) {
    ring(t0, k, idx, last);
    cap(last, t0, true);
    for (int i = 1; i <= n; ++i) {
      float t = t0 + (t1 - t0) * float(i) / float(n);
      float th = n > 2 ? k * (.75f + .35f * noise(seed + 17 * (idx + i))) : k;  // short lengths keep one section
      ring(t, th, idx + i, next);
      for (int j = 0; j < sides; ++j) b.quad(last[j], last[(j + 1) % sides], next[(j + 1) % sides], next[j]);
      last = next;
    }
    cap(last, t1, false);
  };
  auto drop = [&](float t, float k) {
    auto mk = b.g.mark();
    b.g.sphere(f.point(t), {radius * .7f * k, radius * 1.3f * k, radius * .7f * k}, {.90f, .95f, .98f}, Paint, 4, 2);
    for (size_t q = mk.v; q < b.g.m.v.size(); ++q) tag(b.g.m.v[q], spray::Drop, t * f.duration, seed, t);
  };
  piece(0, .36f, steps, 1, 0);
  piece(.375f + .01f * noise(seed + 3), .43f, 2, .8f, 40);
  piece(.445f, .47f, 1, .55f, 50);
  if (steps > 8) {
    piece(.56f, .63f, 2, .5f, 60);
    piece(.70f + .02f * noise(seed + 5), .77f, 1, .42f, 70);
    piece(.84f, .9f, 1, .38f, 80);
    drop(.66f, 1); drop(.81f, .8f); drop(.95f, .7f);
  } else {
    piece(.6f, .8f, 1, .5f, 60);
  }
  if (!foot) return;
  // Boil at the landing: low foam cones, a few beads, broken ripple arcs.
  const Vec3 p = f.to;
  const float R = radius * 7.f, arrival = f.duration;
  for (int i = 0; i < 7; ++i) {
    Vec3 d = right(i * 2.4f + float(seed));
    float h = noise(seed + 41 * i);
    Vec3 q = p + d * (R * (.1f + .85f * h));
    float w = R * (.08f + .22f * (1 - h)), height = w * (.25f + .5f * noise(seed + i));
    float delay = arrival + length(q - p) / .72f;
    Color c = Color{.84f, .92f, .97f} * (1 - .35f * h);
    uint32_t tip = b.g.vtx(q + up * height, up, 0, 0, c, Paint);
    tag(b.g.m.v[tip], spray::Foam, delay, seed, std::min(1.f, .48f * height));
    uint32_t base = uint32_t(b.g.m.v.size());
    for (int k = 0; k < 5; ++k) {
      Vec3 o = right(2 * kPi * k / 5 + float(i));
      uint32_t id = b.g.vtx(q + o * w + up * .002f, unit(o * height + up * w), 0, 0, c * .72f, Paint);
      tag(b.g.m.v[id], spray::Foam, delay, seed);
    }
    for (int k = 0; k < 5; ++k) b.tri(tip, base + k, base + (k + 1) % 5);
    if (i % 3 == 0) {
      auto mk = b.g.mark();
      float lift = R * (.2f + .4f * h);
      b.g.sphere(q + up * lift, {.005f, .009f, .005f}, {.92f, .97f, .99f}, Paint, 4, 2);
      for (size_t k = mk.v; k < b.g.m.v.size(); ++k) tag(b.g.m.v[k], spray::Fleck, delay, seed, std::min(1.f, lift));
    }
  }
  for (int i = 0; i < 12; ++i) {
    if (noise(seed + i) < .35f) continue;
    float a = 2 * kPi * i / 12, d = R * (1.2f + .2f * noise(seed + 23 * i));
    Vec3 u = right(a), v = right(a + .26f), q = p + up * .004f;
    uint32_t base = uint32_t(b.g.m.v.size());
    Color c = Color{.30f, .55f, .70f} * (.8f + .2f * noise(seed + i));
    for (Vec3 x : {q + u * d, q + v * d, q + v * (d - .012f), q + u * (d - .012f)}) {
      uint32_t id = b.g.vtx(x, up, 0, 0, c, Paint);
      Vertex& vv = b.g.m.v[id];
      spray::ripple(vv, p, arrival, seed);
      lane(vv);
    }
    b.quad(base, base + 1, base + 2, base + 3);
  }
}
// Ring jet template at local origin on the water; drift along +x (yaw = outward angle).
inline void ringJet(Builder& b, int variant, bool near) {
  float rise = jetHeight * (.95f + .05f * float(variant)), drift = .07f + .02f * float(variant);
  Flight f({0, waterY + .006f, 0}, {drift, waterY, 0}, rise);
  column(b, f, near ? .03f : .036f, 101 + 37 * variant, near ? 12 : 5, near);
}
// Central cluster at the axis on the raised pool.
inline void cluster(Builder& b, bool near) {
  column(b, Flight({0, centreWater + .006f, 0}, {.05f, centreWater, 0}, .82f), near ? .026f : .032f, 301, near ? 12 : 5, near);
  for (int k = 0; k < centreJets - 1; ++k) {
    float a = 2 * kPi * k / (centreJets - 1);
    Vec3 base{.72f * std::cos(a), centreWater + .006f, .72f * std::sin(a)};
    Vec3 land = base + Vec3{std::cos(a), 0, std::sin(a)} * .06f; land.y = centreWater;
    column(b, Flight(base, land, .48f + .06f * noise(k + 5)), near ? .018f : .024f, 311 + 13 * k, near ? 10 : 4, near);
  }
}

// --------------------------------------------------------------- build
struct Stats {
  size_t meshes = 0, instances = 0, vertices = 0, triangles = 0, bytes = 0, jets = 0;
  size_t meshStart = 0, objectStart = 0;
};
inline Stats build(Scene& scene, const Site& site) {
  Stats st;
  if (!site.ok) return st;
  st.meshStart = scene.meshes.size(); st.objectStart = scene.objects.size();
  auto put = [&](Builder& b, Vec3 p, float yaw, float n0, float n1) {
    uint32_t id = uint32_t(scene.meshes.size());
    st.vertices += b.g.m.v.size(); st.triangles += b.g.m.i.size() / 3; st.bytes += b.g.m.v.size() * sizeof(Vertex) + b.g.m.i.size() * 4;
    id = b.g.finish(scene); ++st.meshes;
    Instance in; in.mesh = id; in.p = p; in.yaw = yaw; in.nearD = n0; in.farD = n1;
    scene.objects.push_back(in);
    return id;
  };
  auto again = [&](uint32_t id, Vec3 p, float yaw, float n0, float n1) {
    Instance in; in.mesh = id; in.p = p; in.yaw = yaw; in.nearD = n0; in.farD = n1; scene.objects.push_back(in);
  };
  // Stone and water in separate meshes (Terrain keeps Water meshes pure).
  { Builder s, w; basin(s, w, 128, true); put(s, {}, 0, 0, nearStone); put(w, {}, 0, 0, nearStone); }
  { Builder s, w; basin(s, w, 40, false); put(s, {}, 0, nearStone, farStone); put(w, {}, 0, nearStone, farStone); }
  // Drums: one mesh per LOD, four instances each.
  {
    Builder n, f; drum(n, 56, true); drum(f, 20, false);
    uint32_t dn = 0, df = 0;
    for (int i = 0; i < 4; ++i) {
      Vec3 c = drumCentre(i); float yaw = float(i) * 1.1f;
      if (i == 0) { dn = put(n, c, yaw, 0, nearDrum); df = put(f, c, yaw, nearDrum, farDrum); }
      else { again(dn, c, yaw, 0, nearDrum); again(df, c, yaw, nearDrum, farDrum); }
    }
  }
  {
    Builder p; planter(p); uint32_t id = 0;
    for (int k = 0; k < 4; ++k) {
      Vec3 c = planterCentre(k);  // square and symmetric: faces stay on the compass axes
      if (k == 0) id = put(p, c, 0, 0, planterFar); else again(id, c, 0, 0, planterFar);
    }
  }
  // Ring jets: three templates per LOD, instanced round the ring.
  {
    uint32_t jn[3], jf[3];
    for (int v = 0; v < 3; ++v) {
      Builder n, f; ringJet(n, v, true); ringJet(f, v, false);
      Vec3 c = world(jetRing, jetAngle(v), 0);
      jn[v] = put(n, c, jetAngle(v), 0, nearJet); jf[v] = put(f, c, jetAngle(v), nearJet, farJet);
    }
    for (int k = 3; k < jetCount; ++k) {
      Vec3 c = world(jetRing, jetAngle(k), 0);
      again(jn[k % 3], c, jetAngle(k), 0, nearJet); again(jf[k % 3], c, jetAngle(k), nearJet, farJet);
    }
    st.jets = jetCount;
  }
  { Builder n, f; cluster(n, true); cluster(f, false); put(n, {cx, 0, cz}, 0, 0, nearJet); put(f, {cx, 0, cz}, 0, nearJet, farJet); st.jets += centreJets; }
  st.instances = scene.objects.size() - st.objectStart;
  return st;
}
}  // namespace pearl::fashtbasin
