#pragma once
// Pearl Boulevard east median, Drive 23 (World Driving Tours) Q_8658..Q_9149, either side of the
// Street 100 roundabout. Replaces the generic median planting on that stretch with the surveyed rhythm:
// dressed double standards about every 46 m and the two rows of full-trunk date palms between them.
// See docs/EastDates.md. The data half is portable C++20 and public to tests. The placement half compiles
// only inside src/Landscape.cpp (PEARL_EASTDATES_PLACE), after every other selection and emission, and uses
// that file's private context. Kit date stocks 4 and 1, the undressed kit double swan-neck (Kit::lamp[4], the base of
// the Abraj dressed lamp) and the kit single swan-neck (lamp kind 3) as the third head of the two triple standards.
// The only new meshes are the two LODs of the surveyed dressing shared by all 21 standards: hanging baskets of hot
// pink bougainvillea, paired small flags and crown curls (EastBaskets.hpp), added only when the frame registers.
// The last reach to the fountain roundabout (s 2662..2752, docs/EastDates.md) adds 4 dates and 3 standards on way 1293795419.
#include "EastBaskets.hpp"
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>
namespace pearl::eastdates {

// ---- registration: the surveyed station frame (scripts/axis26.txt) on the shipped map
// Eastbound chain: 151530856 from s 1644.28, 1028088163 from s 2162.6, (roundabout), exit 151530016 from s 2259.4.
// Opposite (westbound) carriageways: 151530020 west of the circle, 151530018 east of it.
struct Leg { int64_t id; float s0; int n; int lanes; float x0, z0, x1, z1; };
inline constexpr Leg kChain[3] = {
    {151530856, 1644.28f, 21, 2, 157.03f, -123.52f, 659.94f, -201.07f},
    {1028088163, 2162.6f, 6, 2, 659.94f, -201.07f, 698.98f, -199.28f},
    {151530016, 2259.4f, 14, 2, 747.96f, -197.94f, 1123.68f, -22.39f}};
inline constexpr Leg kOpposite[2] = {
    {151530020, 0, 25, 3, 695.44f, -225.16f, 194.23f, -129.61f},
    {151530018, 0, 18, 2, 1193.6f, 19.69f, 751.81f, -226.92f}};
inline constexpr float kLaneW = 3.4f;
// The last reach (wave33l, treeSites33 minus the 2.4 m survey overlap): 151530016 ends at s 2688.36 and the eastbound
// carriageway continues on 1293795419 to the fountain roundabout at s 2771.05. Registered on its own, so a drifted or
// retagged tail drops only the added reach (s > kEast1) and the original stretch stands.
inline constexpr Leg kTail{1293795419, 2688.36f, 6, 2, 1123.68f, -22.39f, 1177.69f, 38.04f};

// The measured stretch. The roundabout interior (s 2200..2265), the far side and both roadsides stay as built.
inline constexpr float kWest0 = 1662.f, kWest1 = 2200.f, kEast0 = 2265.f, kEast1 = 2662.f;
inline bool inStretch(float s) { return (s >= kWest0 && s <= kWest1) || (s >= kEast0 && s <= kEast1); }
inline constexpr float kLast1 = 2752.f;   // the splitter nose at the fountain roundabout
inline bool inStretch(float s, bool last) { return inStretch(s) || (last && s > kEast1 && s <= kLast1); }

// Seat height: the median lawn, aggregate and splitter of the eastlawn Terrain pass are finished at +0.17 m
// (wave26j-eastlawn result). Stems and plinths sit a little below it; date stems run 0.25 m deeper (makePalm).
inline constexpr float kSeat = .13f;      // standards: plinth bottom (-0.05 x 1.25) 0.10 m under the +0.17 grade
inline constexpr float kStemSeat = .08f;  // dates: stems reach 0.25 x sy below this, under both the old and new grade

// ---- the survey
// Date palms: s along the chain, d (negative left, across the median), tip above world zero (p98 of the
// crown cluster in eastLeft26.csv, held to 9..12 m), kit date stock (4 for the tall crowns, 1 for the rest).
// d alternates about -7.2 m (west) and -7.3 m (east) by 0.85 / 0.80 m: the side follows each crown's measured
// offset against the mean of its group between two standards (the 3D crowns drift 1..3 m right uniformly).
struct Palm { float s, d, peak; int stock; };
inline constexpr Palm kPalms[] = {
  {1833.7f,-8.05f,11.3f,4},
  {1844.3f,-6.35f,9.4f,1},
  {1857.1f,-6.35f,9.0f,1},
  {1890.8f,-8.05f,10.0f,1},
  {1902.7f,-6.35f,11.3f,4},
  {1925.7f,-8.05f,10.0f,1},
  {1937.4f,-6.35f,12.0f,4},
  {1950.4f,-6.35f,10.4f,1},
  {1971.8f,-8.05f,11.9f,4},
  {1983.8f,-6.35f,9.3f,1},
  {1995.1f,-8.05f,10.0f,1},
  {2027.8f,-8.05f,12.0f,4},
  {2040.2f,-6.35f,9.5f,1},
  {2062.6f,-8.05f,11.4f,4},
  {2073.6f,-6.35f,10.3f,1},
  {2084.7f,-8.05f,9.0f,1},
  {2106.9f,-8.05f,11.1f,4},
  {2118.9f,-6.35f,11.8f,4},
  {2149.7f,-8.05f,11.9f,4},
  {2162.0f,-6.35f,10.3f,1},
  {2174.3f,-6.35f,12.0f,4},
  {2286.3f,-8.10f,12.0f,4},
  {2296.4f,-6.50f,12.0f,4},
  {2308.2f,-8.10f,11.8f,4},
  {2331.6f,-8.10f,10.8f,4},
  {2342.6f,-6.50f,11.3f,4},
  {2354.6f,-6.50f,11.6f,4},
  {2376.6f,-8.10f,11.4f,4},
  {2388.1f,-6.50f,11.1f,4},
  {2398.5f,-6.50f,9.0f,1},
  {2419.6f,-8.10f,10.1f,1},
  {2430.8f,-6.50f,11.6f,4},
  {2440.1f,-8.10f,9.5f,1},
  {2462.5f,-8.10f,10.3f,1},
  {2473.1f,-6.50f,9.5f,1},
  {2484.9f,-8.10f,9.7f,1},
  {2507.2f,-8.10f,10.5f,4},
  {2518.5f,-6.50f,9.2f,1},
  {2528.7f,-6.50f,10.3f,1},
  {2549.7f,-8.10f,10.6f,4},
  {2560.9f,-6.50f,10.1f,1},
  {2571.9f,-8.10f,10.0f,1},
  {2593.5f,-8.10f,10.1f,1},
  {2604.0f,-6.50f,11.1f,4},
  {2615.5f,-6.50f,10.9f,4},
  {2637.6f,-6.50f,10.9f,4},
  {2648.4f,-8.10f,9.0f,1},
  // the last reach: trunks on -7.4 m over the lawn (treeSites33, s - 2.4); s > kEast1 needs the tail registration
  {2659.3f,-7.40f,9.55f,1},
  {2682.45f,-7.40f,11.26f,4},
  {2693.9f,-7.40f,10.15f,1},
  {2705.6f,-7.40f,10.06f,1},
};
// Dressed double standards (baskets and flags, EastBaskets.hpp): s, d on the middle of the physical gap (eastMedMid26.txt, re-measured on the map),
// except 2188 and 2275 at the roundabout mouths, which follow the measured clusters onto the flared splitters, and
// 1684..1776, where westbound slip 1028088160 runs inside the median: those three stand on the middle of the ~3 m
// divider between the eastbound kerb and the slip (crown clusters -2.6..-3.8 plus the 1..3 m drift).
struct Lamp { float s, d; bool triple; };
inline constexpr Lamp kLamps[] = {
  {1684.f,-4.88f,false},
  {1730.f,-5.24f,false},
  {1776.f,-5.03f,false},
  {1822.f,-7.68f,false},
  {1868.f,-7.55f,false},
  {1914.f,-7.53f,false},
  {1960.f,-7.65f,false},
  {2006.f,-7.73f,false},
  {2051.f,-7.95f,false},
  {2097.f,-7.85f,false},
  {2140.f,-7.65f,false},
  {2188.f,-8.00f,true},
  {2275.f,-9.00f,true},
  {2320.f,-8.20f,false},
  {2365.f,-7.95f,false},
  {2409.f,-7.95f,false},
  {2452.f,-7.98f,false},
  {2496.f,-7.98f,false},
  {2539.f,-8.60f,false},
  {2584.f,-9.00f,false},
  {2627.f,-9.00f,false},
  {2671.45f,-7.40f,false},   // last reach: -7.4 on the wide lawn, then mid-gap where the median narrows
  {2716.92f,-7.45f,false},
  {2749.94f,-6.70f,false},   // splitter nose at the fountain, 3.3 m from either carriageway edge
};
inline constexpr float kLampScale = 1.25f;   // kit swan-neck top 9.25 m -> 11.6 m, the measured p98 11.8..12.0 m

// ---- the frame on a map
struct Frame {
  bool ok = false;
  bool last = false;   // the tail leg registered: the reach s kEast1..kLast1 is ours
  std::vector<Vec3> leg[3], opp[2], tail;
  float len[3] = {0, 0, 0};
  static float segDist(float px, float pz, Vec3 a, Vec3 b, float& t) {
    const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
    t = l2 > 1e-9f ? std::clamp(((px - a.x) * dx + (pz - a.z) * dz) / l2, 0.f, 1.f) : 0.f;
    return std::hypot(px - a.x - dx * t, pz - a.z - dz * t);
  }
  // Point at station s and offset d (negative left of eastbound travel).
  Vec3 at(float s, float d, float y = 0) const {
    int k = 0;
    for (int i = 0; i < 3; ++i) if (s >= kChain[i].s0) k = i;
    const bool t = last && s >= kTail.s0;
    const auto& P = t ? tail : leg[k];
    float a = s - (t ? kTail.s0 : kChain[k].s0);
    for (size_t i = 1; i < P.size(); ++i) {
      const float dx = P[i].x - P[i - 1].x, dz = P[i].z - P[i - 1].z, l = std::hypot(dx, dz);
      if (a <= l || i + 1 == P.size()) {
        const float t = l > 1e-6f ? a / l : 0.f, ux = dx / l, uz = dz / l;
        return {P[i - 1].x + dx * t - uz * d, y, P[i - 1].z + dz * t + ux * d};   // right of travel is (-uz, ux)
      }
      a -= l;
    }
    return P.back();
  }
  Vec3 dirAt(float s) const { const Vec3 a = at(s - .5f, 0), b = at(s + .5f, 0); return unit(b - a); }
  // Signed lateral of p against a polyline (positive right of its travel), and arc length at the foot.
  static float lateral(const std::vector<Vec3>& P, float px, float pz, float& arc, float& dist) {
    dist = 1e9f; float lat = 0, run = 0; arc = 0;
    for (size_t i = 1; i < P.size(); ++i) {
      float t; const float dd = segDist(px, pz, P[i - 1], P[i], t);
      const float dx = P[i].x - P[i - 1].x, dz = P[i].z - P[i - 1].z, l = std::hypot(dx, dz);
      if (dd < dist) { dist = dd; arc = run + l * t; lat = ((px - P[i - 1].x) * -dz + (pz - P[i - 1].z) * dx) / std::max(l, 1e-6f); }
      run += l;
    }
    return lat;
  }
  // Station and offset of p on the chain; false when p is far from it.
  bool local(Vec3 p, float& s, float& d) const {
    float best = 1e9f;
    for (int k = 0; k < 3; ++k) {
      float arc, dist; const float lat = lateral(leg[k], p.x, p.z, arc, dist);
      if (dist < best) { best = dist; s = kChain[k].s0 + arc; d = lat; }
    }
    if (last) { float arc, dist; const float lat = lateral(tail, p.x, p.z, arc, dist);
      if (dist < best) { best = dist; s = kTail.s0 + arc; d = lat; } }
    return best < 40.f;
  }
  // Inside the measured median: left of the eastbound kerb and left of the westbound kerb, in the stretch.
  bool inMedian(Vec3 p) const {
    float s = 0, d = 0;
    if (!ok || !local(p, s, d) || !inStretch(s, last) || d > -(kLaneW + .25f) || d < -32.f) return false;
    const int o = s < 2230.f ? 0 : 1;
    float arc, dist; const float lat = lateral(opp[o], p.x, p.z, arc, dist);
    return lat < -(kOpposite[o].lanes * kLaneW * .5f + .25f) && dist < 30.f;
  }
};

inline bool matches(const Way& w, const Leg& g) {
  if (w.id != g.id || w.closed || int(w.pts.size()) != g.n || w.get("pearl") != "road" || w.get("oneway") != "yes" ||
      w.get("highway") != "secondary" || w.get("surface") != "asphalt" || w.get("lanes") != std::to_string(g.lanes) || w.get("pearl:lane_width") != "3.4" ||
      !w.get("bridge").empty() || !w.get("tunnel").empty() || !w.get("junction").empty())
    return false;
  const auto near = [](Vec3 a, float x, float z) { return std::hypot(a.x - x, a.z - z) < .05f; };
  return near(w.pts.front(), g.x0, g.z0) && near(w.pts.back(), g.x1, g.z1);
}

inline Frame frame(const MapData& map) {
  Frame f; int seen = 0, tails = 0; bool tailOk = true;
  for (const Way& w : map.ways) {
    if (w.id == kTail.id) { ++tails; tailOk = tailOk && matches(w, kTail); f.tail = w.pts; }
    for (int k = 0; k < 3; ++k) if (w.id == kChain[k].id) { if (!matches(w, kChain[k]) || !f.leg[k].empty()) return {}; f.leg[k] = w.pts; ++seen; }
    for (int k = 0; k < 2; ++k) if (w.id == kOpposite[k].id) { if (!matches(w, kOpposite[k]) || !f.opp[k].empty()) return {}; f.opp[k] = w.pts; ++seen; }
  }
  f.ok = seen == 5;
  // the tail must continue the exit leg node for node (its first node is the leg's last)
  f.last = f.ok && tails == 1 && tailOk && std::hypot(f.leg[2].back().x - f.tail.front().x, f.leg[2].back().z - f.tail.front().z) < .05f;
  if (!f.last) f.tail.clear();
  return f;
}

// What the placement pass did on the most recent buildLandscape (defined in Landscape.cpp).
struct Stats {
  bool registered = false, last = false;   // last: the tail registered and the reach beyond kEast1 was planted
  size_t unreached = 0;                    // table rows beyond kEast1 skipped because the tail did not register
  size_t removedInstances = 0, removedPalms = 0, removedTrees = 0, removedLamps = 0, removedLow = 0, removedSolids = 0;
  size_t addedInstances = 0, palms = 0, lamps = 0, triples = 0, trimmed = 0, turned = 0;
  std::vector<int> vetoedPalms, vetoedLamps;   // indices into kPalms / kLamps
  std::vector<Vec3> palmFeet, lampFeet;        // placed, in table order
  std::vector<float> palmScaleY, palmWidth;
};
const Stats& stats();

// Keeps an earlier pass's contiguous object range [first, first + count) valid across an in-place compaction of
// scene.objects (isolagarden::stats() firstInstance/instances). drop(i) is called with the pre-compaction index of
// every removed object; apply() then moves first down by the removals before the range and shrinks count by the
// removals inside it. Works for a zero-length range and for removals after it (they change nothing).
struct KeptRange {
  size_t first = 0, end = 0, before = 0, inside = 0;
  KeptRange(size_t f, size_t n) : first(f), end(f + n) {}
  void drop(size_t i) { if (i < first) ++before; else if (i < end) ++inside; }
  void apply(size_t& f, size_t& n) const { f -= before; n -= inside; }
};
}  // namespace pearl::eastdates

#ifdef PEARL_EASTDATES_PLACE
namespace pearl {
namespace {
namespace eastdates_place {
namespace ed = eastdates;
ed::Stats g_ed;

// After every other selection and emission (end of populate, before packing). Removes only the generic kit
// instances rooted in the measured median (palms, broadleaves, lamps, shrubs, beds, tufts, hedge pieces) and
// their Motion solids, then plants the surveyed rows. Skyline chunk meshes and every mesh id stay as built.
void place(Ctx& c, Scene& scene, size_t o0) {
  g_ed = {};
  const ed::Frame f = ed::frame(c.w.map);
  if (!f.ok) return;
  g_ed.registered = true;
  g_ed.last = f.last;
  const Kit& k = c.kit;
  enum Cls : uint8_t { None, Palm0, Tree0, Lamp0, Low0, Other };
  std::vector<uint8_t> cls(scene.meshes.size(), None);
  auto mark = [&](uint32_t id, Cls lod0, bool first) { if (id < cls.size()) cls[id] = first ? lod0 : Other; };
  for (int v = 0; v < Kit::kTreeV; ++v) for (int l = 0; l < 3; ++l) mark(k.tree[v][l], Tree0, l == 0);
  for (int v = 0; v < Kit::kPalmV; ++v) for (int l = 0; l < 3; ++l) mark(k.palm[v][l], Palm0, l == 0);
  for (int v = 0; v < Kit::kLampV; ++v) for (int l = 0; l < 2; ++l) mark(k.lamp[v][l], Lamp0, l == 0);
  for (int v = 0; v < Kit::kHedgeV; ++v) for (int l = 0; l < 2; ++l) mark(k.hedge[v][l], Low0, l == 0);
  for (int v = 0; v < Kit::kShrubV; ++v) for (int l = 0; l < 2; ++l) mark(k.shrub[v][l], Low0, l == 0);
  for (int v = 0; v < Kit::kBedV; ++v) for (int l = 0; l < 2; ++l) mark(k.bed[v][l], Low0, l == 0);
  for (int v = 0; v < Kit::kTuftV; ++v) mark(k.tuft[v], Low0, true);
  std::vector<V2> gone;   // feet of removed trunks, palms and lamps
  isolagarden::Stats& iso = isolagarden::stats();   // its instance range sits inside the compacted span
  ed::KeptRange isoRange(iso.firstInstance, iso.instances);
  size_t w = o0;
  for (size_t i = o0; i < scene.objects.size(); ++i) {
    const Instance& in = scene.objects[i];
    const uint8_t m = in.mesh < cls.size() ? cls[in.mesh] : uint8_t(None);
    if (m == None || !f.inMedian(in.p)) { scene.objects[w++] = in; continue; }
    isoRange.drop(i);
    ++g_ed.removedInstances;
    switch (m) {
      case Palm0: ++g_ed.removedPalms; --c.st.palms; gone.push_back(xz(in.p)); break;
      case Tree0: ++g_ed.removedTrees; --c.st.trees; gone.push_back(xz(in.p)); break;
      case Lamp0: ++g_ed.removedLamps; --c.st.lamps; gone.push_back(xz(in.p)); break;
      case Low0: ++g_ed.removedLow;
        if (std::find(std::begin(k.tuft), std::end(k.tuft), in.mesh) != std::end(k.tuft)) --c.st.tufts;
        else { bool done = false;
          for (int v = 0; v < Kit::kHedgeV && !done; ++v) if (in.mesh == k.hedge[v][0]) { --c.st.hedgeRuns; done = true; }
          for (int v = 0; v < Kit::kShrubV && !done; ++v) if (in.mesh == k.shrub[v][0]) { --c.st.shrubs; done = true; }
          if (!done) --c.st.beds; }
        break;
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
  g_ed.removedSolids = s0 - c.solids.size();

  auto clearOfSolids = [&](V2 p, float r) {
    for (const LandscapeSolid& o : c.solids) { const V2 d = p - xz(o.p); if (dot2(d, d) < (r + o.radius) * (r + o.radius)) return false; }
    return true;
  };
  // Standards first: the palms keep clear of their poles. Undressed kit double swan-neck plus the shared dressing
  // (baskets, flags, curls) at the same origin, yaw and scale; every other standard turns half round so the two
  // flags swap sides along the row, as filmed.
  const uint32_t* stock = k.lamp[4];
  const uint32_t* single = k.lamp[3];
  const uint32_t dress[2] = {scene.add(eastbaskets::dressing(0)), scene.add(eastbaskets::dressing(1))};
  for (size_t i = 0; i < std::size(ed::kLamps); ++i) {
    const auto& L = ed::kLamps[i];
    if (L.s > ed::kEast1 && !f.last) { ++g_ed.unreached; continue; }
    const Vec3 q = f.at(L.s, L.d, ed::kSeat);
    const V2 p = xz(q);
    if (!c.w.onLand(p) || c.w.inWater(p) || c.w.roadClearAny(p) < 1.0f || c.w.buildings.clear(p, 3.f) < 2.f ||
        c.carNear(p) || !clearOfSolids(p, 1.2f)) { g_ed.vetoedLamps.push_back(int(i)); continue; }
    const float yaw = yawOf(xz(f.dirAt(L.s))), turn = yaw + (i % 2 ? PI : 0.f);
    const Vec3 sc{ed::kLampScale, ed::kLampScale, ed::kLampScale};
    const float hue = hf(uint64_t(L.s), 91);
    const Color bloom{1.f, .94f + .1f * hue, .97f + .05f * hue};   // slight shift between pinks, iron stays black
    scene.objects.push_back({stock[0], q, turn, sc, {1, 1, 1}, 0, 95});
    scene.objects.push_back({stock[1], q, turn, sc, {1, 1, 1}, 89, 560});
    scene.objects.push_back({dress[0], q, turn, sc, bloom, eastbaskets::kNear0, eastbaskets::kNear1});
    scene.objects.push_back({dress[1], q, turn, sc, bloom, eastbaskets::kFar0, eastbaskets::kFar1});
    g_ed.addedInstances += 4;
    if (L.triple) {   // third head along the road on the kit single swan-neck; its shaft hides inside the double's
      const Vec3 s3{ed::kLampScale * .985f, ed::kLampScale, ed::kLampScale * .985f};
      scene.objects.push_back({single[0], q, yaw + PI * .5f, s3, {1, 1, 1}, 0, 95});
      scene.objects.push_back({single[1], q, yaw + PI * .5f, s3, {1, 1, 1}, 89, 560});
      g_ed.addedInstances += 2; ++g_ed.triples;
    }
    c.solids.push_back({q, .22f * ed::kLampScale, LandscapeSolidKind::Lamp});
    ++c.st.lamps; ++g_ed.lamps; g_ed.lampFeet.push_back(q);
  }
  for (size_t i = 0; i < std::size(ed::kPalms); ++i) {
    const auto& t = ed::kPalms[i];
    if (t.s > ed::kEast1 && !f.last) { ++g_ed.unreached; continue; }
    const Vec3 q = f.at(t.s, t.d, ed::kStemSeat);
    const V2 p = xz(q);
    if (!c.groundOk(p, 2.3f, -1, 2.f, .5f) || c.carNear(p) || c.w.crossDist(p) < 4.f || !clearOfSolids(p, .9f)) {
      g_ed.vetoedPalms.push_back(int(i)); continue;
    }
    const auto& ids = k.palm[t.stock];
    Vec3 lo, hi; Geo::bounds(scene.meshes[ids[0]], lo, hi);
    const float sy = (t.peak - q.y) / hi.y;
    float width = std::clamp(.9f + .4f * (sy - 1.f), .9f, 1.1f);
    float yaw = 2 * PI * hf(uint64_t(t.s * 10), 77);
    bool fit = false;
    for (float m : {1.f, .9f, .8f}) {
      for (int r = 0; r < 8 && !fit; ++r)
        if (c.canopyClear(c.palmReach[size_t(t.stock)], p, yaw + float(r) * PI / 4, width * m, sy)) {
          fit = true; if (r) { yaw += float(r) * PI / 4; ++g_ed.turned; }
          if (m < 1) { width *= m; ++g_ed.trimmed; }
        }
      if (fit) break;
    }
    if (!fit) { g_ed.vetoedPalms.push_back(int(i)); continue; }
    const Vec3 scale{width, sy, width};
    const Color tint{.98f + .04f * hf(uint64_t(t.s * 10), 5), .97f + .03f * hf(uint64_t(t.s * 10), 6), .93f};
    scene.objects.push_back({ids[0], q, yaw, scale, tint, 0, 52});
    scene.objects.push_back({ids[1], q, yaw, scale, tint, 46, 175});
    scene.objects.push_back({ids[2], q, yaw, scale, tint, 165, 680});
    g_ed.addedInstances += 3;
    c.solids.push_back({q, .33f * width, LandscapeSolidKind::PalmTrunk});
    ++c.st.palms; ++g_ed.palms;
    g_ed.palmFeet.push_back(q); g_ed.palmScaleY.push_back(sy); g_ed.palmWidth.push_back(width);
  }
}
}  // namespace eastdates_place
}  // namespace
const eastdates::Stats& eastdates::stats() { return eastdates_place::g_ed; }
}  // namespace pearl
#endif
