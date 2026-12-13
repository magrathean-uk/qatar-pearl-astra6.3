#pragma once
// Teatro Palazzo 4, Corso Venezia. One parking attendant on the shared pier between the resident and public garage
// mouths (survey drive 21, Q_8488..Q_8507). Private to StreetLife; see docs/TeatroAttendant.md.
// Original adult figure: no face is copied. Generic WalkingClothes templates and PersonHead are reused unchanged;
// only the colours, two epaulettes, a black belt and a breast pocket are added here.
#include "Geo.hpp"
#include "PersonHead.hpp"
#include "StreetLifeKit.hpp"
#include "TeatroSite.hpp"
#include "WalkingClothes.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace pearl::streetlife::teatro_attendant {
namespace wc = kit::wc;

// ---- registration (docs/TeatroFrontage.md, adopted apron geometry) ----
// The refitted east wall: x = -644.55 + (z + 634.45) * 1.43 / 41.71. Pier centre z -628.10, half width 0.26.
// The graded apron rises evenly from the west edge of Corso Venezia (half width 3.1) to the 0.17 m thresholds.
constexpr float kPierZ = -628.10f, kPierHalf = .26f, kThreshold = .17f, kHalfWidth = 3.1f;
constexpr float kResidentZ1 = -628.36f, kPublicZ0 = -627.84f;  // the two clear apertures either side of the pier
constexpr float kStandX = -643.75f;                             // just in front of the pier, east is the road
constexpr float kYaw = .40f;                                    // body faces north-north-east, up the arriving lane
constexpr float kReach = 112, kDetail = 43;                     // whole figure / detailed band, metres from the eye
constexpr float kSole = kit::kAnkle * 1.075f;                   // WalkingClothes contact plane below the ankle pivot
constexpr float kHipY = kSole + .858f;

struct Fit {
  Vec3 wall0{}, wallDir{};  // a point and the unit direction (southwards) of the refitted street wall
  Vec3 road0{}, roadDir{}, west{};  // Corso Venezia centreline start, unit direction, west unit normal
  float roadY = 0;
  bool ok = false;

  explicit Fit(const MapData& map) {
    const Way* plot = teatrofront::fit(map);
    if (!plot) return;
    const Way* road = nullptr;
    for (const Way& w : map.ways) if (w.id == 256498987) road = &w;
    if (!road || road->pts.size() != 2) return;
    teatrofront::Wing wing(*plot);
    wall0 = wing.north;
    wallDir = unit(wing.south - wing.north);
    road0 = road->pts[0];
    Vec3 d = road->pts[1] - road->pts[0]; d.y = 0;
    roadDir = unit(d);
    west = {roadDir.z, 0, -roadDir.x};
    if (west.x > 0) west = -west;
    roadY = road->pts[0].y;
    ok = std::abs(wallDir.z) > .99f && std::abs(roadDir.z) > .99f;
  }
  // Wall face x at a given z.
  float wallX(float z) const { return wall0.x + (z - wall0.z) * wallDir.x / wallDir.z; }
  // Distance west of the carriageway edge, and the edge-to-wall distance measured the same way.
  void apron(float x, float z, float& d, float& D) const {
    Vec3 p{x, 0, z}, r = p - road0; r.y = 0;
    float a = dot(r, roadDir);
    d = dot(r, west) - kHalfWidth;
    Vec3 e = road0 + roadDir * a + west * kHalfWidth;
    float den = west.x - west.z * wallDir.x / wallDir.z;
    D = (wallX(e.z) - e.x) / den;
  }
  // Graded apron: road edge level at d = 0 rising evenly to the threshold at the wall face.
  float ground(float x, float z) const {
    float d, D;
    apron(x, z, d, D);
    return roadY + (kThreshold - roadY) * std::clamp(d / D, 0.f, 1.f);
  }
  Vec3 at(float x, float z) const { return {x, ground(x, z), z}; }
  // Rise per metre towards +x and +z at a point (the plane is linear to within 0.1 mm over a stride).
  Vec3 slope(float x, float z) const {
    constexpr float h = .05f;
    return {(ground(x + h, z) - ground(x - h, z)) / (2 * h), 0, (ground(x, z + h) - ground(x, z - h)) / (2 * h)};
  }
};

struct Kit { uint32_t body = 0, head = 0, upper = 0, fore = 0, thigh = 0, shin = 0, shoe = 0; };

constexpr Color shirt{.925f, .925f, .9f}, trousers{.058f, .058f, .066f}, shoes{.032f, .032f, .036f};
constexpr Color skin{.37f, .245f, .17f}, braid{.045f, .06f, .11f}, belt{.035f, .033f, .032f}, steel{.62f, .63f, .62f};

inline Kit outfit(Scene& sc, int q) {
  using wc::R;
  Kit k;
  wc::Look look{shirt, trousers, shirt, skin, shoes, {}, false, false, false, 1};
  Geo g;
  auto built = wc::torso(g, look, q, .55f, 0);
  g.tube({0, .5f, 0}, {0, .635f, 0}, .054f, skin, Cloth, q ? 7 : 9);
  // A plain black belt over the generic leather one, with a small steel plate buckle.
  wc::loft(g, {R(.078f, .171f, .121f, belt), R(.082f, .178f, .128f, belt), R(.114f, .178f, .128f, belt), R(.117f, .171f, .121f, belt)},
           q ? 8 : 10, q);
  g.box({0, .098f, -.128f - .004f}, {.048f, .032f, .007f}, steel, Metal);
  // Two dark shoulder boards, collar end buttoned, lying on the shoulder seam.
  for (float s : {-1.f, 1.f}) {
    g.beam({s * .082f, .5595f, .004f}, {s * .132f, .5585f, .004f}, .056f, .011f, braid, Cloth);
    g.beam({s * .130f, .5585f, .004f}, {s * .193f, .5185f, .004f}, .056f, .011f, braid, Cloth);
    if (!q) g.sphere({s * .094f, .566f, .004f}, {.007f, .004f, .007f}, steel, Metal, 6, 4);
  }
  if (!q) {
    // Left breast pocket with a flap, and three placket buttons.
    float z = wc::frontZ(built.shirt, .4f, -.085f);
    g.box({-.085f, .395f, z - .003f}, {.098f, .112f, .006f}, shirt * .965f, Cloth);
    g.box({-.085f, .446f, z - .0065f}, {.102f, .03f, .006f}, shirt * .93f, Cloth);
    for (float y : {.43f, .48f, .525f})
      g.sphere({0, y, wc::frontZ(built.shirt, y, 0) - .006f}, {.0055f, .0055f, .003f}, shirt * .8f, Cloth, 6, 4);
  }
  k.body = g.finish(sc);
  personhead::Spec h;
  h.skin = skin; h.q = q; h.hair_ = 2; h.beard = 3;
  h.size = {1.05f, 1.05f, 1.04f};
  personhead::build(g, h, {});
  k.head = g.finish(sc);
  wc::upperArm(g, look, q);
  k.upper = g.finish(sc);
  wc::forearm(g, look, q);
  k.fore = g.finish(sc);
  wc::thigh(g, look, q);
  k.thigh = g.finish(sc);
  wc::shin(g, look, q);
  k.shin = g.finish(sc);
  wc::foot(g, look, q, kit::kAnkle);
  k.shoe = g.finish(sc);
  return k;
}

// Two-link joint in world space: l from a, r to b, bending towards pole.
inline Vec3 joint(Vec3 a, Vec3 b, Vec3 pole, float l, float r) {
  Vec3 line = b - a, d = unit(line);
  float x = (dot(line, line) + l * l - r * r) / (2 * length(line));
  return a + d * x + unit(pole - d * dot(d, pole)) * std::sqrt(std::max(0.f, l * l - x * x));
}

// Static obstruction: any surface of the incoming scene inside the standing volume above the apron.
struct Clear {
  Vec3 lo, hi;
  bool touches(Vec3 a, Vec3 b, Vec3 c) const {
    Vec3 m = (lo + hi) * .5f, e = (hi - lo) * .5f;
    a = a - m; b = b - m; c = c - m;
    auto sep = [&](Vec3 ax) {
      float r = std::abs(ax.x) * e.x + std::abs(ax.y) * e.y + std::abs(ax.z) * e.z;
      float p = dot(ax, a), q = dot(ax, b), s = dot(ax, c);
      return std::min({p, q, s}) > r || std::max({p, q, s}) < -r;
    };
    for (Vec3 d : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}}) {
      if (sep(d)) return false;
      for (Vec3 ed : {b - a, c - b, a - c}) if (length(cross(d, ed)) > 1e-9f && sep(cross(d, ed))) return false;
    }
    Vec3 n = cross(b - a, c - a);
    return length(n) < 1e-12f || !sep(n);
  }
};

struct Site {
  bool active = false;
  std::string reason = "not built";
  Fit fit{MapData{}};
  Vec3 base{};          // ground point under the stance
  Kit near{}, far{};

  void build(Scene& sc, const MapData& map) {
    active = false;
    fit = Fit(map);
    if (!fit.ok) { reason = "Teatro survey fit not matched"; return; }
    base = fit.at(kStandX, kPierZ);
    // The stance must be on the apron, in front of the pier and clear of the carriageway.
    float d, D;
    fit.apron(base.x, base.z, d, D);
    float front = base.x - fit.wallX(base.z);
    if (d < 1.5f || d > D - .4f || front < .45f || front > .75f) { reason = "stance off the apron"; return; }
    if (obstructed(sc)) { reason = "stance obstructed"; return; }
    near = outfit(sc, 0); far = outfit(sc, 1);
    active = true;
    reason.clear();
  }

  bool obstructed(const Scene& sc) const {
    Clear box{{base.x - .34f, base.y + .06f, base.z - .3f}, {base.x + .34f, base.y + 1.95f, base.z + .3f}};
    std::vector<std::pair<Vec3, Vec3>> bounds(sc.meshes.size());
    std::vector<bool> known(sc.meshes.size());
    for (const auto& i : sc.objects) {
      if (i.nearD > 0 || i.mesh >= sc.meshes.size()) continue;
      const Mesh& m = sc.meshes[i.mesh];
      if (m.v.empty()) continue;
      geo_detail::Rot rot(i.yaw, i.pitch, i.roll);
      auto world = [&](Vec3 p) { return i.p + rot({p.x * i.scale.x, p.y * i.scale.y, p.z * i.scale.z}); };
      if (!known[i.mesh]) { Geo::bounds(m, bounds[i.mesh].first, bounds[i.mesh].second); known[i.mesh] = true; }
      auto [lo, hi] = bounds[i.mesh];
      Vec3 c = world((lo + hi) * .5f);
      float r = .5f * length(hi - lo) * std::max({i.scale.x, i.scale.y, i.scale.z});
      if (std::abs(c.x - base.x) > r + 1 || std::abs(c.z - base.z) > r + 1 || c.y - r > base.y + 2) continue;
      for (size_t j = 0; j + 2 < m.i.size(); j += 3)
        if (box.touches(world(m.v[m.i[j]].p), world(m.v[m.i[j + 1]].p), world(m.v[m.i[j + 2]].p))) return true;
    }
    return false;
  }

  // Absolute time keeps the pose continuous across the distance switch and on replay.
  void animate(Frame& f, Vec3 eye, float t) const {
    if (!active) return;
    float distance = length(base + Vec3{0, 1, 0} - eye);
    if (distance >= kReach) return;
    const Kit& k = distance < kDetail ? near : far;
    // Daylight: a slow weight shift, steady breathing and a glance up the arriving lane towards the mouths.
    // Night: the same stance, half the sway and fewer, smaller glances.
    float calm = f.night ? .5f : 1.f;
    float shift = calm * std::sin(.41f * t + .37f), breath = std::sin(1.31f * t);
    float glance = std::pow(std::max(0.f, std::sin((f.night ? .19f : .29f) * t - .7f)), 2.f) * calm;
    float settle = std::sin(.083f * t + 1.1f);
    const geo_detail::Rot facing(kYaw, 0, 0);
    auto put = [&](uint32_t mesh, Vec3 p, float yaw, float pitch = 0, float roll = 0) {
      f.dynamic.push_back({mesh, p, yaw, {1, 1, 1}, {1, 1, 1}, 0, kReach + 2, pitch, roll});
    };
    auto local = [&](Vec3 w) {  // world direction into the body frame
      float c = std::cos(kYaw), s = std::sin(kYaw);
      return Vec3{w.x * c + w.z * s, w.y, -w.x * s + w.z * c};
    };
    auto aim = [&](uint32_t mesh, Vec3 a, Vec3 b) {
      Vec3 d = local(unit(b - a));
      put(mesh, a, kYaw, std::atan2(-d.z, -d.y), -std::asin(std::clamp(d.x, -1.f, 1.f)));
    };
    Vec3 hipLocal{-.03f * shift, kHipY - .006f * std::abs(shift) + .0015f * breath, .012f};
    Vec3 hip = base + facing(hipLocal);
    float pitch = -.035f - .006f * breath + .004f * settle, roll = .045f * shift;
    geo_detail::Rot torso(kYaw, pitch, roll);
    put(k.body, hip, kYaw, pitch, roll);
    float turn = -.14f + .52f * glance + .05f * settle;
    put(k.head, hip + torso({0, .681f + .0012f * breath, -.009f}), kYaw + turn, -.11f + .04f * glance, -.03f * shift);
    for (float side : {-1.f, 1.f}) {
      // Planted shoes: fixed points on the graded apron, soles tilted into its plane.
      float toe = side * .09f;  // slight toe-out
      Vec3 foot = base + facing({side * .125f, 0, -.02f * side});
      Vec3 g = fit.at(foot.x, foot.z), s = fit.slope(foot.x, foot.z);
      float yaw = kYaw + toe;
      Vec3 ahead = forward(yaw), across = right(yaw);
      float sp = std::atan(dot(s, ahead)), sr = -std::atan(dot(s, across));
      geo_detail::Rot shoe(yaw, sp, sr);
      Vec3 ankle = g + shoe({0, kSole, 0});
      Vec3 joinHip = hip + torso({kit::kHipX * side, 0, 0});
      Vec3 knee = joint(joinHip, ankle, forward(kYaw), kit::kThigh, kit::kShin);
      aim(k.thigh, joinHip, knee);
      aim(k.shin, knee, ankle);
      put(k.shoe, ankle, yaw, sp, sr);
      // Arms hang relaxed; the weight shift and breathing move them a little.
      Vec3 shoulder = hip + torso({side * kit::kShoulderX, kit::kShoulderY + .002f * breath, 0});
      float arm = (side > 0 ? -.05f : .03f) + .025f * shift * side, out = -side * .11f;
      geo_detail::Rot upper(kYaw, pitch + arm, roll + out);
      put(k.upper, shoulder, kYaw, pitch + arm, roll + out);
      Vec3 elbow = shoulder + upper({0, -kit::kUpper, 0});
      put(k.fore, elbow, kYaw, pitch + arm + .23f + .012f * breath, roll + side * .06f);
    }
  }
};
}  // namespace pearl::streetlife::teatro_attendant
