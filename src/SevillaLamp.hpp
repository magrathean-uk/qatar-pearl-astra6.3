#pragma once
// The missing dressed double standard on the short raised median at the mouth of Street 181, Pearl Boulevard eastbound
// (Drive 23, World Driving Tours, Q_8658..Q_8666; levelled Q_8664). It is the same standard as the 21 of the east median
// (EastDates.hpp): undressed kit double swan-neck Kit::lamp[4] at 1.25 with the shared basket and flag dressing meshes the
// east median pass already added (EastBaskets.hpp). No new mesh. See docs/SevillaLamp.md. The data half is portable
// C++20 and public to tests; the placement half compiles only inside src/Landscape.cpp (PEARL_SEVILLALAMP_PLACE), after
// eastdates_place::place, and places nothing unless that pass registered and this short approach matches the map.
#include "EastDates.hpp"
#include "Pearl.hpp"
#include <cmath>
#include <cstdint>
namespace pearl::sevillalamp {

// Approach 1083260460 (2 nodes) meets 151530856 at axis26 s 1644.28 (docs/EastSpeed.md). Stations before the joint run
// along the approach; d is negative on the driver's left.
inline constexpr int64_t kApproach = 1083260460;
inline constexpr Vec3 kNode0{128.52f, 0, -130.57f}, kJoint{157.03f, 0, -123.52f};
inline constexpr float kJointS = 1644.28f;
// Seat: eye-witness s 1636.898; moved 1.9 m back to s 1635.0 so the right basket clears every eye-to-disc ray of the
// 80/60 board at s 1645 out to 30 m from both lanes. d -4.70 is the crown of the paver strip there: 1.22 m to asphalt on
// the built Roads mesh (the brief's -4.85 gave 1.12 m). y is the probed paver top (0.1393..0.1442 under the plinth).
inline constexpr float kS = 1635.f, kD = -4.70f, kY = .1396f;
inline constexpr float kTurn = 3.14159265f;   // the 1684 standard (east row index 0) is unturned; this one alternates
inline constexpr float kSolidR = .22f * eastdates::kLampScale;

inline Vec3 along() { const Vec3 t = kJoint - kNode0; return t / std::hypot(t.x, t.z); }
inline Vec3 at(float s, float d, float y = 0) {
  const Vec3 t = along(); return {kJoint.x + t.x * (s - kJointS) - t.z * d, y, kJoint.z + t.z * (s - kJointS) + t.x * d};
}
inline Vec3 seat() { return at(kS, kD, kY); }

// The full mapped frame: the east median chain and both opposite ways (eastdates::frame) plus the approach itself.
inline bool approachOk(const Way& w) {
  const auto near = [](Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z) < .05f && a.y == 0; };
  return !w.closed && w.pts.size() == 2 && near(w.pts[0], kNode0) && near(w.pts[1], kJoint) && w.get("pearl") == "road" &&
         w.get("highway") == "secondary" && w.get("oneway") == "yes" && w.get("lanes") == "2" && w.get("surface") == "asphalt" &&
         w.get("pearl:width") == "6.8" && w.get("bridge").empty() && w.get("tunnel").empty() && w.get("junction").empty() &&
         w.get("layer").empty();
}
inline bool registered(const MapData& map) {
  int n = 0;
  for (const Way& w : map.ways) if (w.id == kApproach) { if (n++ || !approachOk(w)) return false; }
  return n == 1 && eastdates::frame(map).ok;
}

struct Stats {
  bool registered = false, placed = false;
  const char* veto = "";
  Vec3 foot{}; float yaw = 0, mappedClear = 0;
  uint32_t pole[2] = {0, 0}, dress[2] = {0, 0};
  Color bloom{1, 1, 1};
};
const Stats& stats();
}  // namespace pearl::sevillalamp

#ifdef PEARL_SEVILLALAMP_PLACE
namespace pearl {
namespace {
namespace sevillalamp_place {
namespace sl = sevillalamp;
sl::Stats g_sl;

// Appends one standard (pole near/far, dressing near/far) and its Lamp solid. Reuses the dressing mesh ids from the
// 1684 standard's own instances, so the basket geometry exists once. The east median rows and counters are untouched.
void place(Ctx& c, Scene& scene, size_t o0) {
  g_sl = {};
  const auto& es = eastdates::stats();
  if (!es.registered || es.lampFeet.empty() || !sl::registered(c.w.map)) return;
  g_sl.registered = true;
  const uint32_t* stock = c.kit.lamp[4];
  bool near = false, far = false;
  for (size_t i = o0; i < scene.objects.size(); ++i) {
    const Instance& o = scene.objects[i];
    if (length(o.p - es.lampFeet[0]) > 1e-4f || o.mesh == stock[0] || o.mesh == stock[1]) continue;
    if (o.nearD == eastbaskets::kNear0 && o.farD == eastbaskets::kNear1) { g_sl.dress[0] = o.mesh; near = true; }
    if (o.nearD == eastbaskets::kFar0 && o.farD == eastbaskets::kFar1) { g_sl.dress[1] = o.mesh; far = true; }
  }
  if (!near || !far) { g_sl.veto = "dressing"; return; }
  const Vec3 q = sl::seat();
  const V2 p = xz(q);
  for (const LandscapeSolid& o : c.solids)
    if (len2(xz(o.p) - p) < 1.2f + o.radius) { g_sl.veto = "solid"; return; }
  if (!c.w.onLand(p) || c.w.inWater(p)) { g_sl.veto = "land"; return; }
  // Mapped half widths overlap at this junction mouth; the built Roads asphalt is 1.2 m clear (tests/SevillaLampTest.cpp).
  g_sl.mappedClear = c.w.roadClearAny(p);
  if (g_sl.mappedClear < 0.f) { g_sl.veto = "road"; return; }
  if (c.w.buildings.clear(p, 3.f) < 2.f) { g_sl.veto = "building"; return; }
  if (c.carNear(p)) { g_sl.veto = "car"; return; }
  const float yaw = yawOf(xz(sl::along())) + sl::kTurn;
  const float hue = hf(uint64_t(sl::kS), 91);
  const Color bloom{1.f, .94f + .1f * hue, .97f + .05f * hue};   // the east row's per-pole shift between pinks
  const Vec3 sc{eastdates::kLampScale, eastdates::kLampScale, eastdates::kLampScale};
  scene.objects.push_back({stock[0], q, yaw, sc, {1, 1, 1}, 0, 95});
  scene.objects.push_back({stock[1], q, yaw, sc, {1, 1, 1}, 89, 560});
  scene.objects.push_back({g_sl.dress[0], q, yaw, sc, bloom, eastbaskets::kNear0, eastbaskets::kNear1});
  scene.objects.push_back({g_sl.dress[1], q, yaw, sc, bloom, eastbaskets::kFar0, eastbaskets::kFar1});
  c.solids.push_back({q, sl::kSolidR, LandscapeSolidKind::Lamp});
  ++c.st.lamps;
  g_sl.placed = true; g_sl.foot = q; g_sl.yaw = yaw; g_sl.bloom = bloom;
  g_sl.pole[0] = stock[0]; g_sl.pole[1] = stock[1];
}
}  // namespace sevillalamp_place
}  // namespace
const sevillalamp::Stats& sevillalamp::stats() { return sevillalamp_place::g_sl; }
}  // namespace pearl
#endif
