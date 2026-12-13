#pragma once
// Pearl Boulevard (Street 100) eastbound after the Viva Bahriya water garden, Drive 23 Q_8976..Q_9149, right-hand
// park edge (park 1033522181). Clears the generic kit planting and kit lamp standards that stand in the new kerbside
// paving (EastWalk: walk, pink pavers and the green lane, s 2302..2638, plus 0.3 m to every edge), moves an impacted
// standard just behind the walk edge onto open grass or culls it, then restores the surveyed run of big dates on the
// lawn in the break between the flower runs. Right side (+d) only. See docs/ParkDates.md.
// Data half: portable C++20, public to tests. Placement half: only inside src/Landscape.cpp
// (PEARL_PARKDATES_PLACE), after vivapalms_place::place. No new meshes: kit date stocks 4 and 1.
#include "EastDates.hpp"
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>
namespace pearl::parkdates {

// ---- registration: the exit leg of the EastDates chain and the park polygon, fingerprinted
// (FNV-1a of the ordered centimetre x,z, as VivaPalms). The leg's alt_name:en is read only here.
inline constexpr int64_t kRoad = 151530016, kPark = 1033522181;
inline constexpr float kS0 = 2259.4f;                       // station of the leg's first node
inline constexpr uint32_t kRoadShape = 0xf1fd2b74u, kParkShape = 0x50b405e9u;
inline constexpr int kRoadN = 14, kParkN = 22;

// ---- the new paving (EastWalk.hpp outline, copied, not included): walk outer edge e0 = kerb 3.4 + 1.735 - 0.04,
// pink pavers to 7.96 over s 2302..2638 with 4 m tapers, green lane to 10.85 behind the three flower runs.
inline constexpr float kKerb = 3.4f, kE0 = 3.4f + 1.735f - .04f, kPaverOut = 7.95f, kBedIn = 7.96f, kLaneOut = 10.85f;
inline constexpr float kStart = 2302.f, kEnd = 2638.f, kEase = 4.f, kLaneLead = 1.5f, kLaneEase = 2.5f;
inline constexpr float kMargin = .3f;                       // clearance to every paving edge
struct Run { float a, b; };
inline constexpr Run kRuns[3] = {{2311, 2363}, {2485, 2510}, {2531, 2627}};
inline float smooth(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3 - 2 * t); }
// Outer paving edge at station s (signed d, right of travel positive).
inline float outer(float s) {
  float paver = kE0 + (kPaverOut - kE0 + .01f) * smooth((s - kStart) / kEase) * smooth((kEnd - s) / kEase);
  float lane = 0;
  for (const Run& r : kRuns) {
    const float a = r.a - kLaneLead, b = r.b + kLaneLead;
    if (s < a || s > b) continue;
    const float t = std::clamp(std::min(s - a, b - s) / kLaneEase, 0.f, 1.f);
    lane = std::max(lane, kBedIn + (kLaneOut - kBedIn) * std::sqrt(1 - (1 - t) * (1 - t)));
  }
  return std::max(paver, lane);
}
// Widest paving edge within reach of a footprint of radius r at s (covers the tapers and lane ends).
inline float outerNear(float s, float r) {
  float o = 0;
  for (float k = -1; k <= 1.001f; k += .25f) o = std::max(o, outer(s + k * (r + .5f)));
  return o;
}
// A footprint of radius r at (s, d) touches the paving clearance.
inline bool inClearance(float s, float d, float r = 0) {
  return s >= kStart - kMargin - r && s <= kEnd + kMargin + r && d + r > kKerb - kMargin && d - r < outerNear(s, r) + kMargin;
}

// ---- the survey: big date crowns on the lawn in the break between flower runs 1 and 2 (rightScenes30,
// pavementCloud30-1 crowns above 2.25 m, drifted about 1..2 m right as in EastDates; ground layers from
// groundTerrain30: every foot on grass, 0.6 m from paving). Tips are read from the stills, 9.5..11.6 m.
struct Palm { float s, d, peak; int stock; float yawDeg, width; };
inline constexpr Palm kPalms[7] = {
    {2376.0f, 10.6f, 10.6f, 4, 35.f, 1.02f},  {2392.0f, 13.2f, 11.6f, 4, 160.f, 1.05f},
    {2399.5f, 12.2f, 9.8f, 1, 285.f, .97f},   {2408.5f, 12.4f, 10.9f, 4, 80.f, 1.01f},
    {2420.0f, 11.6f, 9.5f, 1, 210.f, .96f},   {2435.5f, 12.8f, 11.2f, 4, 325.f, 1.04f},
    {2442.5f, 12.0f, 10.2f, 1, 120.f, .98f}};
inline constexpr float kStemSeat = .08f;      // as EastDates / VivaPalms: stems run 0.25 x sy deeper
inline constexpr float kStandardBack = .45f;  // a moved standard stands this far behind the clearance

inline uint32_t shape(const Way& w) {
  uint32_t h = 2166136261u;
  for (Vec3 p : w.pts) for (float u : {p.x, p.z}) h = (h ^ uint32_t(std::lround(u * 100))) * 16777619u;
  return h;
}

// The exit leg in station form. ok only when every guard holds.
struct Frame {
  bool ok = false;
  std::vector<Vec3> leg;
  Vec3 at(float s, float d, float y = 0) const {
    float a = s - kS0;
    for (size_t i = 1; i < leg.size(); ++i) {
      const float dx = leg[i].x - leg[i - 1].x, dz = leg[i].z - leg[i - 1].z, l = std::hypot(dx, dz);
      if (a <= l || i + 1 == leg.size()) {
        const float t = a / l, ux = dx / l, uz = dz / l;
        return {leg[i - 1].x + dx * t - uz * d, y, leg[i - 1].z + dz * t + ux * d};
      }
      a -= l;
    }
    return leg.back();
  }
  // Station and signed offset of p against the leg; false when p is beyond either end or far off.
  bool local(Vec3 p, float& s, float& d) const {
    if (leg.size() < 2) return false;
    float best = 1e9f, run = 0;
    bool inside = false;
    for (size_t i = 1; i < leg.size(); ++i) {
      const float dx = leg[i].x - leg[i - 1].x, dz = leg[i].z - leg[i - 1].z, l = std::hypot(dx, dz);
      float t;
      const float dist = eastdates::Frame::segDist(p.x, p.z, leg[i - 1], leg[i], t);
      if (dist < best) {
        best = dist; s = kS0 + run + l * t;
        d = ((p.x - leg[i - 1].x) * -dz + (p.z - leg[i - 1].z) * dx) / std::max(l, 1e-6f);
        inside = !((i == 1 && t <= 0.f) || (i + 1 == leg.size() && t >= 1.f));
      }
      run += l;
    }
    return inside && best < 40.f;
  }
  bool clearance(Vec3 p, float r = 0) const {
    float s, d;
    return ok && local(p, s, d) && inClearance(s, d, r);
  }
};

inline Frame frame(const MapData& map) {
  Frame f;   // independent of the EastDates tag registration, so its control map leaves this pass alone
  bool road = false, park = false;
  for (const Way& w : map.ways) {
    if (w.id == kRoad) {
      if (road || w.closed || int(w.pts.size()) != kRoadN || w.get("pearl") != "road" || w.get("oneway") != "yes" || w.get("alt_name:en") != "Street 100" || shape(w) != kRoadShape) return {};
      for (Vec3 p : w.pts) if (p.y != 0) return {};
      f.leg = w.pts; road = true;
    } else if (w.id == kPark) {
      if (park || !w.closed || int(w.pts.size()) != kParkN || w.get("pearl") != "area" || w.get("leisure") != "park" ||
          shape(w) != kParkShape) return {};
      park = true;
    }
  }
  f.ok = road && park;
  return f;
}
inline bool present(const MapData& map) { return frame(map).ok; }

// What the pass did on the most recent buildLandscape (defined in Landscape.cpp).
struct Stats {
  bool registered = false;
  size_t removedInstances = 0, removedPalms = 0, removedTrees = 0, removedLamps = 0, removedLow = 0, removedSolids = 0;
  size_t movedLamps = 0, movedInstances = 0, addedInstances = 0, palms = 0;
  std::vector<int> vetoed;                      // indices into kPalms
  std::vector<Vec3> feet;                       // placed dates, in table order
  std::vector<float> scaleY;
  std::vector<Vec3> lampFrom, lampTo;           // moved standards
  std::vector<Vec3> cleared;                    // feet of culled trunks, palms and standards
  std::vector<int> lampWhy;                     // per culled standard: 1 stretch end, 2 water/off land, 4 path,
                                                // 8 road/building/car, 16 solid, 32 date foot, 64 moved standard
};
const Stats& stats();
}  // namespace pearl::parkdates

#ifdef PEARL_PARKDATES_PLACE
namespace pearl {
namespace {
namespace parkdates_place {
namespace pd = parkdates;
pd::Stats g_pd;

void place(Ctx& c, Scene& scene, size_t o0) {
  g_pd = {};
  const pd::Frame f = pd::frame(c.w.map);
  if (!f.ok) return;
  g_pd.registered = true;
  const Kit& k = c.kit;
  enum Cls : uint8_t { None, Palm0, Tree0, Lamp0, Hedge0, Shrub0, Bed0, Tuft0, Other, LampOther };
  std::vector<uint8_t> cls(scene.meshes.size(), None);
  auto mark = [&](uint32_t id, Cls lod0, Cls rest, bool first) { if (id < cls.size()) cls[id] = first ? lod0 : rest; };
  for (int v = 0; v < Kit::kTreeV; ++v) for (int l = 0; l < 3; ++l) mark(k.tree[v][l], Tree0, Other, l == 0);
  for (int v = 0; v < Kit::kPalmV; ++v) for (int l = 0; l < 3; ++l) mark(k.palm[v][l], Palm0, Other, l == 0);
  for (int v = 0; v < Kit::kLampV; ++v) for (int l = 0; l < 2; ++l) mark(k.lamp[v][l], Lamp0, LampOther, l == 0);   // generic standards only
  for (int v = 0; v < Kit::kHedgeV; ++v) for (int l = 0; l < 2; ++l) mark(k.hedge[v][l], Hedge0, Other, l == 0);
  for (int v = 0; v < Kit::kShrubV; ++v) for (int l = 0; l < 2; ++l) mark(k.shrub[v][l], Shrub0, Other, l == 0);
  for (int v = 0; v < Kit::kBedV; ++v) for (int l = 0; l < 2; ++l) mark(k.bed[v][l], Bed0, Other, l == 0);
  for (int v = 0; v < Kit::kTuftV; ++v) mark(k.tuft[v], Tuft0, Other, true);
  // Footprint radius per class: trunks and stems by their solid, low foliage by a generous spread so nothing
  // is buried under the pavers or the lane.
  auto radius = [](uint8_t m) { return m == Palm0 || m == Tree0 ? .45f : m == Lamp0 || m == LampOther ? .3f : .6f; };
  auto isLamp = [](uint8_t m) { return m == Lamp0 || m == LampOther; };

  // 1. Standards in the clearance: a new foot just behind it, on open grass, or none.
  std::vector<std::pair<V2, Vec3>> move;   // old foot -> new foot
  std::vector<V2> culledLamps;
  for (size_t i = o0; i < scene.objects.size(); ++i) {
    const Instance& in = scene.objects[i];
    const uint8_t m = in.mesh < cls.size() ? cls[in.mesh] : uint8_t(None);
    if (m != Lamp0) continue;
    float s, d;
    if (!f.local(in.p, s, d) || !pd::inClearance(s, d, radius(m))) continue;
    // Just behind the clearance first, then up to 1.5 m further back; the first open foot wins.
    int why = 0; bool ok = false; Vec3 to{};
    for (float extra : {0.f, .5f, 1.f, 1.5f}) {
      const float back = pd::outerNear(s, .22f) + pd::kMargin + pd::kStandardBack + extra;
      to = f.at(s, back, in.p.y);
      const V2 q = xz(to);
      int bad = 0;
      if (s <= pd::kStart || s >= pd::kEnd) bad |= 1;
      if (!c.w.onLand(q) || c.w.inWater(q)) bad |= 2;
      if (c.w.pathClear(q, 8.f) <= .5f) bad |= 4;
      if (c.w.buildings.clear(q, 3.f) <= 1.f || c.w.roadClearAny(q) <= 3.f || c.carNear(q)) bad |= 8;
      for (const LandscapeSolid& o : c.solids)
        if (len2(q - xz(o.p)) < (o.radius + .22f + .5f) * (o.radius + .22f + .5f) && len2(xz(in.p) - xz(o.p)) > 1e-6f) bad |= 16;
      for (const auto& t : pd::kPalms) if (len2(q - xz(f.at(t.s, t.d))) < 2.5f * 2.5f) bad |= 32;
      for (const auto& mv : move) if (len2(q - xz(mv.second)) < 4.f) bad |= 64;
      why |= bad;
      if (!bad) { ok = true; break; }
    }
    if (ok) move.push_back({xz(in.p), to}); else { culledLamps.push_back(xz(in.p)); g_pd.lampWhy.push_back(why); }
  }
  auto sameFoot = [](V2 a, Vec3 b) { return std::fabs(a.x - b.x) < 1e-3f && std::fabs(a.z - b.z) < 1e-3f; };

  // 2. Remove generic kit rooted in the clearance (every LOD), move the standards that found a new foot.
  std::vector<V2> gone;   // feet of removed trunks, palms and standards
  isolagarden::Stats& iso = isolagarden::stats();
  eastdates::KeptRange isoRange(iso.firstInstance, iso.instances);
  size_t w = o0;
  for (size_t i = o0; i < scene.objects.size(); ++i) {
    Instance in = scene.objects[i];
    const uint8_t m = in.mesh < cls.size() ? cls[in.mesh] : uint8_t(None);
    if (m == None) { scene.objects[w++] = in; continue; }
    float s, d;
    if (!f.local(in.p, s, d) || !pd::inClearance(s, d, radius(m))) { scene.objects[w++] = in; continue; }
    if (isLamp(m)) {
      const auto mv = std::find_if(move.begin(), move.end(), [&](const auto& e) { return sameFoot(e.first, in.p); });
      if (mv != move.end()) {
        in.p = mv->second; scene.objects[w++] = in; ++g_pd.movedInstances;
        continue;
      }
    }
    isoRange.drop(i);
    ++g_pd.removedInstances;
    switch (m) {
      case Palm0: ++g_pd.removedPalms; --c.st.palms; gone.push_back(xz(in.p)); break;
      case Tree0: ++g_pd.removedTrees; --c.st.trees; gone.push_back(xz(in.p)); break;
      case Lamp0: ++g_pd.removedLamps; --c.st.lamps; gone.push_back(xz(in.p)); break;
      case Hedge0: ++g_pd.removedLow; --c.st.hedgeRuns; break;
      case Shrub0: ++g_pd.removedLow; --c.st.shrubs; break;
      case Bed0: ++g_pd.removedLow; --c.st.beds; break;
      case Tuft0: ++g_pd.removedLow; --c.st.tufts; break;
      default: break;
    }
  }
  scene.objects.resize(w);
  isoRange.apply(iso.firstInstance, iso.instances);
  for (V2 g : gone) g_pd.cleared.push_back({g.x, 0, g.z});

  // 3. Solids: the moved standards' follow them, the removed stems' go, and no stem or post solid is left
  // standing in the clearance.
  for (LandscapeSolid& s : c.solids)
    if (s.kind == LandscapeSolidKind::Lamp)
      for (const auto& mv : move) if (sameFoot(mv.first, s.p)) { s.p.x = mv.second.x; s.p.z = mv.second.z; }
  const size_t s0 = c.solids.size();
  std::erase_if(c.solids, [&](const LandscapeSolid& s) {
    if (s.kind == LandscapeSolidKind::Bench) return false;
    for (V2 g : gone) if (sameFoot(g, s.p)) return true;
    return f.clearance(s.p, s.radius);
  });
  g_pd.removedSolids = s0 - c.solids.size();
  for (const auto& mv : move) { g_pd.lampFrom.push_back({mv.first.x, mv.second.y, mv.first.z}); g_pd.lampTo.push_back(mv.second); }
  g_pd.movedLamps = move.size();

  // 4. The surveyed dates, each only where the lawn is open: no path, standard, trunk or structure in the way.
  for (size_t i = 0; i < std::size(pd::kPalms); ++i) {
    const auto& t = pd::kPalms[i];
    const Vec3 q = f.at(t.s, t.d, pd::kStemSeat);
    const V2 p = xz(q);
    const float r = .33f * t.width;
    bool clear = !pd::inClearance(t.s, t.d, r);
    for (const LandscapeSolid& o : c.solids) {
      const float need = o.kind == LandscapeSolidKind::Lamp ? 1.2f + o.radius : o.kind == LandscapeSolidKind::Bench ? .9f + o.radius : 2.f + o.radius;
      if (len2(p - xz(o.p)) < need * need) clear = false;
    }
    const auto& ids = k.palm[t.stock];
    Vec3 lo, hi; Geo::bounds(scene.meshes[ids[0]], lo, hi);
    const float sy = (t.peak - q.y) / hi.y, yaw = t.yawDeg * PI / 180.f;
    if (!clear || !c.w.onLand(p) || c.w.inWater(p) || c.w.pathClear(p, 8.f) < r + .4f || c.w.roadClearAny(p) < 6.f ||
        c.w.buildings.clear(p, 3.f) < 2.f || c.carNear(p) || !c.canopyClear(c.palmReach[size_t(t.stock)], p, yaw, t.width, sy)) {
      g_pd.vetoed.push_back(int(i)); continue;
    }
    const Vec3 scale{t.width, sy, t.width};
    const Color tint{.98f + .04f * hf(uint64_t(i) + 31, 5), .97f + .03f * hf(uint64_t(i) + 31, 6), .93f};
    scene.objects.push_back({ids[0], q, yaw, scale, tint, 0, 52});
    scene.objects.push_back({ids[1], q, yaw, scale, tint, 46, 175});
    scene.objects.push_back({ids[2], q, yaw, scale, tint, 165, 680});
    g_pd.addedInstances += 3;
    c.solids.push_back({q, r, LandscapeSolidKind::PalmTrunk});
    ++c.st.palms; ++g_pd.palms;
    g_pd.feet.push_back(q); g_pd.scaleY.push_back(sy);
  }
}
}  // namespace parkdates_place
}  // namespace
const parkdates::Stats& parkdates::stats() { return parkdates_place::g_pd; }
}  // namespace pearl
#endif
