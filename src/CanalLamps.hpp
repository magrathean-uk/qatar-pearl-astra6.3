#pragma once
// Street 201 over the Qanat, film 01 (Q_0882..Q_0924): the measured high street lanterns on the west pavement of the
// crest and the low path lantern in the garden beyond the east rail. See docs/CanalLamps.md.
// The data half is portable C++20 and public to tests. The placement half compiles only inside src/Landscape.cpp
// (PEARL_CANALLAMPS_PLACE), after garden201::place, and uses that file's private placement context.
#include "MotionRoad.hpp"
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace pearl::canallamps {

// Lantern heads a..e (measureLampShare25): station in metres along each way, measured northbound (way reversed when
// it runs south). The solved lateral offsets (-5.8..-7.2 m) carry the film's lateral drift and fall on or beyond the
// parapet, so every head is centred on the rendered west pavement band instead.
// own: false where another site already carries the measured standard (e: Garden201, below).
struct Head { char name; int64_t way; float s; bool own; };
inline constexpr Head kHeads[5] = {
    {'a', 256499053, 178.57f, true}, {'b', 256498981, 6.97f, true}, {'c', 256498981, 33.98f, true},
    {'d', 256499042, 16.14f, true},  {'e', 256499042, 38.37f, false}};
inline constexpr int64_t kChain[3] = {256499053, 256498981, 256499042};
inline constexpr float kKerbW = 0.24f, kPave = 2.4f;       // Roads: kerb width, residential pavement (paveFor)
inline constexpr float kKerbTop = 0.124f, kFall = 0.015f;  // Roads: pavement top over the edge, crossfall per metre
inline constexpr float kGlass = 7.48f;                     // lantern glass centre above the pavement (film 01)
inline constexpr float kMalazGlass = 7.625f;               // glass centre of the causeway standard template
inline constexpr float kStreetGlass = 4.21f;               // glass centre of the single street lantern (kind 1)
inline constexpr float kFoot = 0.17f;                      // flared foot and contact radius (malazlamps::foot)
// An existing lamp foot this close already is the measured standard (Garden201Test's single-contact radius).
// Head e: Garden201's near west standard (-329.63, -908.76) stands 1.13 m from the solve on the lower paving outside
// the parapet. It keeps the seat; CanalLamps never adds e, so a map without that garden keeps Garden201's baseline.
inline constexpr float kShared = 5.f;

// Low path lantern in garden 1035999942 (pLantern, s 17.02 d +11.00 on 256499042, 0.7 px). Its solve sits 4.25 m
// east of walk 772666895; the lantern stands beside the walk at the generic path-furniture offset (half 1.0 + 0.9).
inline constexpr float kPathSolve[2] = {-325.50f, -882.73f};
inline constexpr int64_t kGardenWalk = 772666895;
inline constexpr float kWalkOff = 1.9f, kLawnY = -0.055f;   // Terrain garden lawn (Garden201 seats)

// Inferred street lanterns on the east verge between the surveyed pair (z -794) and crossing B (z -920.48): the
// 18 m key 1 rhythm continued it up the rise (z -828, -835). Film 01 shows no lamp there (Q_0888..Q_0918).
// Only the rise ways (256499053, 256498981): on the descent (256499042) Garden201 already removes the generic east
// lamps by seat and Garden201Test keeps them as the fallback when its garden is not recognised.
inline constexpr float kRiseZ0 = -800.f, kRiseZ1 = -920.48f, kRiseLat = 6.3f;

struct Stats { int placed = 0, shared = 0, absent = 0, blocked = 0, removed = 0, path = 0; };   // absent: not own, nothing there
inline Stats g_stats;   // most recent buildLandscape
inline const Stats& stats() { return g_stats; }

struct Seat { Vec3 foot; Vec3 dir; float hw = 0; bool ok = false; };   // foot.y: absolute pavement top
inline bool along(const Way& w, float s, Vec3& c, Vec3& dir) {
  if (w.pts.size() < 2) return false;
  bool rev = w.pts.back().z > w.pts.front().z;   // northbound order
  auto pt = [&](size_t i) { return rev ? w.pts[w.pts.size() - 1 - i] : w.pts[i]; };
  float acc = 0;
  for (size_t i = 1; i < w.pts.size(); i++) {
    Vec3 a = pt(i - 1), b = pt(i); float L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 1e-4f) continue;
    if (s <= acc + L || i + 1 == w.pts.size()) {
      float t = std::clamp((s - acc) / L, 0.f, 1.f);
      c = {a.x + (b.x - a.x) * t, 0, a.z + (b.z - a.z) * t}; dir = {(b.x - a.x) / L, 0, (b.z - a.z) / L};
      return s >= -1e-3f && s <= acc + L + 1e-3f;
    }
    acc += L;
  }
  return false;
}
// Centre of the west (left of northbound) pavement band at the head's station, on the rendered crest paving.
inline Seat seat(const MapData& m, const Head& h) {
  Seat r;
  for (const Way& w : m.ways) if (w.id == h.way && isQanatCrest(w)) {
    Vec3 c, d; if (!along(w, h.s, c, d)) return r;
    r.hw = roadHalfWidth(w);
    float off = r.hw + kKerbW + kPave * 0.5f;
    Vec3 left{d.z, 0, -d.x};
    r.foot = c + left * off;
    r.foot.y = qanatCrest(c.z) + kKerbTop + kFall * (kPave * 0.5f);
    r.dir = d; r.ok = true;
  }
  return r;
}
// Path lantern foot beside walk 772666895, on the side of the solve.
inline Seat pathSeat(const MapData& m) {
  Seat r; float best = 1e9f;
  for (const Way& w : m.ways) if (w.id == kGardenWalk && w.get("pearl") == "path")
    for (size_t i = 1; i < w.pts.size(); i++) {
      Vec3 a = w.pts[i - 1], b = w.pts[i]; float dx = b.x - a.x, dz = b.z - a.z, L2 = dx * dx + dz * dz;
      if (L2 < 1e-6f) continue;
      float t = std::clamp(((kPathSolve[0] - a.x) * dx + (kPathSolve[1] - a.z) * dz) / L2, 0.f, 1.f);
      float cx = a.x + dx * t, cz = a.z + dz * t, dd = std::hypot(kPathSolve[0] - cx, kPathSolve[1] - cz);
      if (dd >= best || dd < 1e-3f) continue;
      best = dd;
      float L = std::sqrt(L2), nx = (kPathSolve[0] - cx) / dd, nz = (kPathSolve[1] - cz) / dd;
      r.foot = {cx + nx * kWalkOff, kLawnY, cz + nz * kWalkOff}; r.dir = {dx / L, 0, dz / L}; r.ok = true;
    }
  if (best > 8.f) r.ok = false;   // the walk moved: no seat
  return r;
}
}  // namespace pearl::canallamps

#ifdef PEARL_CANALLAMPS_PLACE
namespace pearl {
namespace {
namespace canallamps_place {
using namespace pearl::canallamps;
// Signed lateral offset (+ east of northbound) from the crest chain and the nearest centreline z; false when far.
inline bool crestLocal(const Ctx& c, V2 p, float& lat, float& hw, int64_t& id) {
  float best = 1e9f;
  for (const Way& w : c.w.map.ways) {
    if (!isQanatCrest(w) || w.pts.size() < 2) continue;
    bool rev = w.pts.back().z > w.pts.front().z;
    for (size_t i = 1; i < w.pts.size(); i++) {
      V2 a = xz(w.pts[i - 1]), b = xz(w.pts[i]); if (rev) std::swap(a, b);
      V2 cl; float d = distSeg(p, a, b, &cl);
      if (d < best) { best = d; lat = dot2(p - cl, rightOf(norm2(b - a))); hw = roadHalfWidth(w); id = w.id; }
    }
  }
  return best < 30.f;
}
inline void place(Ctx& c) {
  g_stats = {};
  bool chain = false; for (const Way& w : c.w.map.ways) chain |= w.id == kChain[1] && isQanatCrest(w);
  if (!chain) return;
  // 1. the inferred east-verge lanterns up the rise (street lantern stock only; surveyed pair and garden kept)
  auto inferred = [&](V2 p) {
    float lat = 0, hw = 0; int64_t id = 0;
    return p.z < kRiseZ0 && p.z > kRiseZ1 && crestLocal(c, p, lat, hw, id) && id != kChain[2] && lat > hw && lat < kRiseLat;
  };
  std::vector<V2> gone;
  c.st.lamps -= std::erase_if(c.out, [&](const Plc& a) {
    if (a.kind != KLamp || a.variant != 1 || !inferred(xz(a.p))) return false;
    gone.push_back(xz(a.p)); return true;
  });
  std::erase_if(c.solids, [&](const LandscapeSolid& s) {
    if (s.kind != LandscapeSolidKind::Lamp) return false;
    for (V2 q : gone) if (s.p.x == q.x && s.p.z == q.z) return true;
    return false;
  });
  g_stats.removed = int(gone.size());
  auto lampNear = [&](V2 p, float r) {
    for (const LandscapeSolid& s : c.solids) if (s.kind == LandscapeSolidKind::Lamp && len2(xz(s.p) - p) < r) return true;
    return false;
  };
  // 2. the measured high lanterns, centred on the west pavement, glass at kGlass over the deck
  const bool tall = c.hasMalaz;   // the causeway standard is in the kit; otherwise the stretched street lantern
  for (const Head& h : kHeads) {
    Seat st = seat(c.w.map, h);
    if (!st.ok) { ++g_stats.blocked; continue; }
    V2 p = xz(st.foot);
    if (lampNear(p, kShared)) { ++g_stats.shared; continue; }
    if (!h.own) { ++g_stats.absent; continue; }
    if (c.carNear(p) || c.w.roadClearAny(p) < 1.f || c.w.crossDist(p) < 1.4f || c.w.buildings.clear(p, 2.f) < .5f ||
        c.w.parking.containing(p) >= 0) { ++g_stats.blocked; continue; }
    float y = st.foot.y - c.crestLift(p);   // add() and the final solid pass restore the crest lift
    Vec3 sc = tall ? Vec3{1, kGlass / kMalazGlass, 1} : Vec3{.8f, kGlass / kStreetGlass, .8f};
    c.add(KLamp, uint8_t(tall ? Kit::kMalazLamp : 1), p, y, yawOf(xz(st.dir)), sc, {1, 1, 1});
    c.take(p, .25f, 2);
    c.solids.push_back({{p.x, y, p.z}, kFoot, LandscapeSolidKind::Lamp});
    ++c.st.lamps; ++g_stats.placed;
  }
  // 3. the low path lantern beyond the east rail
  Seat ps = pathSeat(c.w.map);
  V2 q = xz(ps.foot);
  if (ps.ok && !lampNear(q, kShared) && !c.carNear(q) && c.w.onLand(q) && !c.w.inWater(q) && c.w.parking.containing(q) < 0 &&
      c.w.roadClearAny(q) >= .9f && c.w.pathClear(q) >= .3f && c.w.buildings.clear(q, 2.f) >= .5f && c.crestLift(q) == 0.f) {
    c.add(KLamp, 0, q, kLawnY, yawOf(xz(ps.dir)), {1, 1, 1}, {1, 1, 1});
    c.take(q, .25f, 2);
    c.solids.push_back({{q.x, kLawnY, q.z}, .22f, LandscapeSolidKind::Lamp});
    ++c.st.lamps; ++g_stats.path;
  }
}
}  // namespace canallamps_place
}  // namespace
}  // namespace pearl
#endif
