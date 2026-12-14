#pragma once
// Pearl Boulevard right verge, Floresta approach (Drive 23 Q_9162..Q_9192, vergeCloud33, treeBed33): generic kit planting
// (every LOD) and stem solids off the extended walk from the s 2627 joint, invented kit palms out of the grass fringe,
// kit standards kept (one in the band or lane steps just outside it). Right side (+d). Geometry in docs/SignVerge.md.
// Data half portable C++20; placement half only in src/Landscape.cpp (PEARL_SIGNVERGE_PLACE), after FashtPalms.
#include "ParkDates.hpp"   // its paving clearance (a pure s, d test) stays ParkDates' own: no footprint is cleared twice
#include "Pearl.hpp"
#include <algorithm>
#include <array>
namespace pearl::signverge {
inline constexpr float kS0 = 2259.4f, kJoint = 2627.f, kA = 2638.f, kWalkEnd = 2734.f, kKerb = 3.4f, kBedIn = 7.96f, kBedOut = 10.85f;
inline constexpr float kBendA = 2690.f, kBendLen = 10.f, kLaneEnd = 2730.f, kLaneHalf = 1.4f, kSignS = 2717.6f, kSignClear = 15.3f;
inline constexpr float kSignFeet[2] = {9.85f, 14.7f}, kFringeIn = 3.3f, kFringeOut = 16.1f, kMargin = .3f, kLampR = .3f;
// Exact registration: one way each, open, node count, signed centimetre x,z FNV-1a in node order, sorted tag FNV-1a (names out).
struct Guard { int64_t id; const char* pearl; int n; uint32_t shape, tags; };
inline constexpr Guard kGuards[3] = {{151530016, "road", 14, 0xf1fd2b74u, 0xef575bf7u}, {1293795419, "road", 6, 0x5df34dcau, 0x91b8396du}, {911504874, "path", 15, 0x50114981u, 0x408e0e80u}};
inline uint32_t fnv(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
inline uint32_t shapeHash(const Way& w, uint32_t h = 2166136261u) {
  for (Vec3 p : w.pts) { for (float u : {p.x, p.z}) h = fnv(h, uint32_t(int32_t(std::lround(u * 100)))); }
  return h;
}
inline uint32_t tagHash(const Way& w, uint32_t h = 2166136261u) {
  std::vector<std::string> kv;   // names left out: they do not move the kerb (other passes' controls rename the road)
  for (const auto& [k, v] : w.tags) if (k.rfind("name", 0) && k.rfind("alt_name", 0)) kv.push_back(k + '\t' + v + '\n');
  std::sort(kv.begin(), kv.end()); for (const std::string& s : kv) for (char ch : s) h = fnv(h, uint8_t(ch)); return h;
}
inline float smooth(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3 - 2 * t); }
enum Zone : int { Walk = 1, Lane = 2, Fringe = 4 };
struct Frame {
  bool ok = false;
  std::vector<Vec3> axis, path;   // 151530016 then 1293795419 (shared node once); park path 911504874
  Vec3 at(float s, float d, Vec3* n = nullptr) const {   // station s, offset d right of travel
    float a = s - kS0;
    for (size_t i = 1; i < axis.size(); ++i) {
      const Vec3 e = axis[i] - axis[i - 1]; const float l = std::hypot(e.x, e.z);
      if (n) *n = {-e.z / l, 0, e.x / l};
      if (a <= l || i + 1 == axis.size()) return axis[i - 1] + e * (a / l) + Vec3{-e.z / l, 0, e.x / l} * d;
      a -= l;
    }
    return {};
  }
  bool local(Vec3 p, float& s, float& d) const {   // false beyond either end or far off
    float best = 1e9f, run = 0; bool inside = false;
    for (size_t i = 1; i < axis.size(); ++i) {
      const Vec3 e = axis[i] - axis[i - 1], q = p - axis[i - 1];
      const float l = std::hypot(e.x, e.z), tr = (q.x * e.x + q.z * e.z) / (l * l), t = std::clamp(tr, 0.f, 1.f), dist = std::hypot(q.x - e.x * t, q.z - e.z * t);
      if (dist < best) best = dist, s = kS0 + run + l * t, d = (q.z * e.x - q.x * e.z) / l, inside = !((i == 1 && tr < 0) || (i + 1 == axis.size() && tr > 1));
      run += l;
    }
    return ok && inside && best < 40.f;
  }
  // Band or lane [li, lo] at s: the band to the bend, then onto the path and round the arch (EastWalk end section, copied).
  bool lane(float s, float& li, float& lo) const {
    li = kBedIn; lo = kBedOut; if (s < kJoint || s > kLaneEnd) return false;
    if (s <= kBendA) return true;
    Vec3 n; const Vec3 c = at(s, 0, &n); float pd = NAN;
    for (size_t k = 1; k < path.size(); ++k) {
      const Vec3 a = path[k - 1] - c, e = path[k] - path[k - 1];
      const float den = n.x * e.z - n.z * e.x, t = (a.x * e.z - a.z * e.x) / den, u = (a.x * n.z - a.z * n.x) / den;
      if (std::fabs(den) > 1e-6f && u >= 0 && u <= 1 && t >= 8 && t <= 25 && !(t >= pd)) pd = t;
    }
    const float mid = (kBedIn + kBedOut) * .5f, near = smooth(1 - (std::fabs(s - kSignS) - 3) / 4), k = smooth((s - kBendA) / kBendLen);
    const float half = (kBedOut - kBedIn) * .5f + (kLaneHalf - (kBedOut - kBedIn) * .5f) * k, centre = mid + (pd + std::max(0.f, kSignClear + kLaneHalf - pd) * near - mid) * k;
    li = std::max(kBedIn, centre - half); lo = std::max(li, centre + half);
    return !std::isnan(pd);
  }
  int zone(Vec3 p, float r) const {   // zones a footprint of radius r reaches, kMargin on every edge; the fringe by the foot
    float s = 0, d = 0, li, lo, m = kMargin + r;
    if (!local(p, s, d) || parkdates::inClearance(s, d, r)) return 0;
    int z = s >= kA && s <= kWalkEnd && d >= kFringeIn && d <= kFringeOut ? Fringe : 0;
    if (s >= kJoint - m && s <= kWalkEnd + m && d >= kKerb - m && d <= kBedIn + m) z |= Walk;
    for (float k = -1; k <= 1.001f; k += .25f) if (lane(s + k * m, li, lo) && d >= li - m && d <= lo + m) z |= Lane;
    return z;
  }
};
inline Frame frame(const MapData& map) {
  Frame f; const Way* w3[3] = {};   // registration fails closed: any absent, doubled or changed way leaves f.ok false
  for (const Way& w : map.ways)
    for (int k = 0; k < 3; ++k) {
      if (const Guard& g = kGuards[k]; w.id == g.id && (w3[k] || w.closed || w.get("pearl") != g.pearl || int(w.pts.size()) != g.n || shapeHash(w) != g.shape || tagHash(w) != g.tags || std::any_of(w.pts.begin(), w.pts.end(), [](Vec3 p) { return p.y != 0; }))) return {};
      if (w.id == kGuards[k].id) w3[k] = &w;
    }
  if (!w3[0] || !w3[1] || !w3[2] || w3[0]->pts.back().x != w3[1]->pts[0].x || w3[0]->pts.back().z != w3[1]->pts[0].z) return {};
  f.axis = w3[0]->pts; f.axis.insert(f.axis.end(), w3[1]->pts.begin() + 1, w3[1]->pts.end());
  f.path = w3[2]->pts; f.ok = true; return f;
}
inline bool present(const MapData& map) { return frame(map).ok; }
// What the pass did on the most recent buildLandscape (defined in Landscape.cpp). Kit mesh ids, every LOD, for tests.
struct Stats { bool registered = false;
  size_t removedInstances = 0, removedPalms = 0, removedTrees = 0, removedLow = 0, removedSolids = 0, movedInstances = 0, movedSolids = 0;
  std::vector<uint32_t> palmMesh, treeMesh, lampMesh, lowMesh;
  std::vector<Vec3> cleared, lampFrom, lampTo, lampStuck; };   // removed LOD0 trunk feet; standards moved, or left for want of a foot
const Stats& stats();
}  // namespace pearl::signverge

#ifdef PEARL_SIGNVERGE_PLACE
namespace pearl { namespace { namespace signverge_place {
namespace sv = signverge; sv::Stats g_sv;
void place(Ctx& c, Scene& scene, size_t o0) {
  g_sv = {}; const sv::Frame f = sv::frame(c.w.map); const Kit& k = c.kit;
  if (!(g_sv.registered = f.ok)) return;
  enum Cls : uint8_t { None, Palm, Tree, Lamp, Low };
  std::vector<uint8_t> cls(scene.meshes.size(), None), lod0(scene.meshes.size(), 0); std::vector<size_t*> stat(scene.meshes.size(), nullptr);
  auto mark = [&](const auto& ids, Cls m, std::vector<uint32_t>& out, size_t* st) {
    for (size_t l = 0; l < std::size(ids); ++l) if (ids[l] < cls.size()) cls[ids[l]] = m, lod0[ids[l]] = !l, stat[ids[l]] = l ? nullptr : st, out.push_back(ids[l]);
  };
  for (const auto& v : k.tree) { mark(v, Tree, g_sv.treeMesh, &c.st.trees); } for (const auto& v : k.palm) { mark(v, Palm, g_sv.palmMesh, &c.st.palms); }
  for (int v = 0; v < Kit::kLampV; ++v) mark(k.lamp[v], Lamp, g_sv.lampMesh, nullptr);   // generic standards only
  for (const auto& v : k.hedge) { mark(v, Low, g_sv.lowMesh, &c.st.hedgeRuns); } for (const auto& v : k.shrub) { mark(v, Low, g_sv.lowMesh, &c.st.shrubs); }
  for (const auto& v : k.bed) mark(v, Low, g_sv.lowMesh, &c.st.beds);
  for (uint32_t v : k.tuft) mark(std::array<uint32_t, 1>{v}, Low, g_sv.lowMesh, &c.st.tufts);
  auto same = [](Vec3 a, Vec3 b) { return std::fabs(a.x - b.x) < 1e-3f && std::fabs(a.z - b.z) < 1e-3f; };
  auto moveTo = [&](Vec3 p, Vec3& to) {   // just outside the band or lane (then 1 m further), nearer side first, clear of solids and arch feet
    float s = 0, d = 0, li, lo;
    if (!f.local(p, s, d) || !f.lane(s, li, lo)) return false;
    const float m = sv::kMargin + sv::kLampR + .4f, a = li - m, b = lo + m, near = std::fabs(d - a) <= std::fabs(d - b) ? a : b;
    for (float dd : {near, a + b - near, near + (near < b ? -1.f : 1.f), a + b - near + (near < b ? 1.f : -1.f)}) {
      to = f.at(s, dd); to.y = p.y;
      bool free = !(f.zone(to, sv::kLampR) & sv::Lane) && !(std::fabs(s - sv::kSignS) < 1.5f && std::min(std::fabs(dd - sv::kSignFeet[0]), std::fabs(dd - sv::kSignFeet[1])) < 1.5f);
      for (const LandscapeSolid& o : c.solids) free = free && (same(o.p, p) || std::hypot(o.p.x - to.x, o.p.z - to.z) > o.radius + 1.f);
      if (free) return true;
    }
    return false;
  };
  isolagarden::Stats& iso = isolagarden::stats(); eastdates::KeptRange isoRange(iso.firstInstance, iso.instances); size_t w = o0;
  for (size_t i = o0; i < scene.objects.size(); ++i) {
    Instance in = scene.objects[i];
    const uint8_t m = in.mesh < cls.size() ? cls[in.mesh] : uint8_t(None);
    const int z = m == None ? 0 : f.zone(in.p, m == Lamp ? sv::kLampR : m == Low ? .6f : .45f);
    Vec3 to; const bool lamp = m == Lamp && (z & sv::Lane), ok = lamp && moveTo(in.p, to);
    if (lamp && lod0[in.mesh]) ok ? (g_sv.lampFrom.push_back(in.p), g_sv.lampTo.push_back(to)) : g_sv.lampStuck.push_back(in.p);
    if (ok) in.p = to, ++g_sv.movedInstances;
    if (!((m == Palm && z) || ((m == Tree || m == Low) && (z & (sv::Walk | sv::Lane))))) { scene.objects[w++] = in; continue; }
    isoRange.drop(i); ++g_sv.removedInstances;
    if (lod0[in.mesh]) --*stat[in.mesh]; else continue;
    if (m != Low) g_sv.cleared.push_back(in.p);
    ++(m == Palm ? g_sv.removedPalms : m == Tree ? g_sv.removedTrees : g_sv.removedLow);
  }
  scene.objects.resize(w); isoRange.apply(iso.firstInstance, iso.instances);
  for (LandscapeSolid& s : c.solids)   // moved standards' solids follow; stems of removed plants and any on the walk or lane go
    for (size_t j = 0; j < g_sv.lampFrom.size(); ++j)
      if (s.kind == LandscapeSolidKind::Lamp && same(s.p, g_sv.lampFrom[j])) s.p.x = g_sv.lampTo[j].x, s.p.z = g_sv.lampTo[j].z, ++g_sv.movedSolids;
  g_sv.removedSolids = std::erase_if(c.solids, [&](const LandscapeSolid& s) {
    if (s.kind != LandscapeSolidKind::Trunk && s.kind != LandscapeSolidKind::PalmTrunk) return false;
    for (Vec3 g : g_sv.cleared) if (same(g, s.p)) return true;
    return (f.zone(s.p, s.radius) & (sv::Walk | sv::Lane)) != 0;
  });
}
} } // namespace signverge_place, anonymous
const signverge::Stats& signverge::stats() { return signverge_place::g_sv; }
}  // namespace pearl
#endif
