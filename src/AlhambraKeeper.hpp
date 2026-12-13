#pragma once
// Medina fountain garden, Alhambra Street. One groundskeeper wipes the south opal globe of the east twin lamp with a
// long claret pole; a small blue bucket trolley and a yellow folding A-frame stand beside them (survey Q_1640..Q_1668,
// keeperSketch23). Private to StreetLife; see docs/AlhambraKeeper.md. Original adult figure: no face is copied.
// WalkingClothes templates and PersonHead are reused unchanged; the vest, cap colour, pole and props are added here.
#include "Geo.hpp"
#include "PersonHead.hpp"
#include "StreetLifeKit.hpp"
#include "WalkingClothes.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

namespace pearl::streetlife::alhambra_keeper {
namespace wc = kit::wc;

// ---- registration (docs/AlhambraGarden.md) ----
// East standard foot on the paving at y -0.105; its south globe hangs at about (147.19, 3.17, 74.32).
constexpr float kLampX = 147.27f, kLampZ = 73.86f, kPaving = -.105f;
constexpr float kStandX = 148.60f, kStandZ = 74.36f;      // between the feet; the east footway edge is ~0.3 m east
constexpr float kYaw = -1.62f;                            // faces west, the globe a touch to the right of the chin
constexpr float kSignX = 148.04f, kSignZ = 74.50f, kSignYaw = .62f;    // A-frame between the keeper and the post
constexpr float kCartX = 148.86f, kCartZ = 73.12f, kCartYaw = .30f;    // bucket trolley behind, to the north
constexpr float kReach = 110, kDetail = 40;               // whole scene / detailed figure, metres from the eye
constexpr float kSole = kit::kAnkle * 1.075f;             // WalkingClothes contact plane below the ankle pivot
constexpr float kHipY = kSole + .83f;                     // knees soft in the split stance
constexpr float kGrip = .32f;                             // elbow to the centre of the closed hand
constexpr float kPadR = .036f, kPress = .003f;            // lambswool sleeve radius and how far it gives on the glass
constexpr float kCycle = 8.4f;
// Split stance in the body frame (x right, z back): left foot forward towards the lamp, right foot back.
constexpr float kFootX[2] = {-.11f, .12f}, kFootZ[2] = {-.15f, .10f}, kToe[2] = {-.10f, .16f};

constexpr Color blue{.105f, .2f, .52f}, vest{.74f, .84f, .17f}, bind{.46f, .54f, .12f}, tape{.66f, .67f, .64f};
constexpr Color skin{.4f, .27f, .19f}, shoes{.034f, .032f, .034f}, cap{.86f, .7f, .1f};
constexpr Color claret{.36f, .055f, .09f}, wool{.84f, .83f, .78f}, steel{.55f, .56f, .55f};
constexpr Color tub{.07f, .2f, .56f}, tubDark{.045f, .12f, .34f}, rubber{.04f, .04f, .042f}, water{.16f, .2f, .22f};
constexpr Color sign{.86f, .7f, .1f}, ink{.05f, .05f, .05f};

struct Globe { Vec3 c{}; float r = 0, h = 0; };   // the south opal shade as an ellipsoid (world)

struct Kit { uint32_t body = 0, head = 0, upper = 0, fore = 0, thigh = 0, shin = 0, shoe = 0; };

inline wc::Look look() { return {blue, blue, blue, skin, shoes, {}, false, false, true, 5}; }

// Plain uniform: the coverall cuts give long sleeves and trousers; their reflective bands go back to cloth.
inline void plain(Geo& g, size_t from) {
  for (size_t k = from; k < g.m.v.size(); ++k) {
    Color& c = g.m.v[k].c;
    if (std::abs(c.x - .78f) < .03f && std::abs(c.y - .79f) < .03f && std::abs(c.z - .76f) < .03f) c = blue * .97f;
  }
}

inline Kit outfit(Scene& sc, int q) {
  using wc::R;
  Kit k;
  const wc::Look o = look();
  Geo g;
  wc::torso(g, o, q, .55f, 0);
  g.tube({0, .5f, 0}, {0, .635f, 0}, .054f, skin, Cloth, q ? 7 : 9);
  // High-visibility vest over the shirt: bound hem, two silver bands and bound armholes at the shoulder.
  auto V = [&](float y, float rx, float rz, Color c, float cz = 0) { return R(y, rx, rz, c, cz); };
  std::vector<wc::Ring> v = {V(.118f, .176f, .131f, bind), V(.126f, .181f, .136f, bind), V(.132f, .182f, .137f, vest),
                             V(.2f, .186f, .135f, vest)};
  if (!q) for (auto r : {V(.222f, .187f, .135f, vest), V(.224f, .187f, .135f, tape), V(.25f, .188f, .135f, tape), V(.252f, .188f, .135f, vest)}) v.push_back(r);
  v.push_back(V(.31f, .192f, .137f, vest, -.006f));
  if (!q) for (auto r : {V(.352f, .196f, .138f, vest, -.008f), V(.354f, .196f, .138f, tape, -.008f), V(.38f, .199f, .138f, tape, -.008f), V(.382f, .199f, .138f, vest, -.008f)}) v.push_back(r);
  for (auto r : {V(.44f, .209f, .135f, vest, -.004f), V(.474f, .208f, .131f, vest), V(.48f, .206f, .129f, bind)}) v.push_back(r);
  wc::loft(g, v, q ? 8 : 12, q);
  // Shoulder straps bent over the seam; a darker zip line down the front.
  for (float s : {-1.f, 1.f}) {
    std::vector<Vec3> fr = {{s * .118f, .474f, -.133f}, {s * .118f, .516f, -.102f}, {s * .118f, .553f, -.047f}, {s * .118f, .559f, 0},
                            {s * .118f, .553f, .047f}, {s * .118f, .516f, .102f}, {s * .118f, .474f, .133f}};
    for (size_t j = 0; j + 1 < fr.size(); ++j) g.beam(fr[j], fr[j + 1], .052f, .007f, j == 2 || j == 3 ? vest : vest * .97f, Cloth);
  }
  if (!q) g.beam({0, .132f, -.142f}, {0, .474f, -.139f}, .008f, .004f, bind, Cloth);
  plain(g, 0);
  k.body = g.finish(sc);
  personhead::Spec h;
  h.skin = skin; h.q = q; h.hair_ = 4; h.wear = 3; h.cover = cap; h.band = cap * .8f; h.beard = 4;
  h.size = {1.03f, 1.03f, 1.02f};
  personhead::build(g, h, {});
  k.head = g.finish(sc);
  wc::upperArm(g, o, q); plain(g, 0);
  k.upper = g.finish(sc);
  wc::forearm(g, o, q); plain(g, 0);
  k.fore = g.finish(sc);
  wc::thigh(g, o, q); plain(g, 0);
  k.thigh = g.finish(sc);
  wc::shin(g, o, q); plain(g, 0);
  k.shin = g.finish(sc);
  wc::foot(g, o, q, kit::kAnkle);
  k.shoe = g.finish(sc);
  return k;
}

// Pole along local -y from the centre of the soft sleeve at the origin: 2.75 m of thin claret tube.
constexpr float kPole = 2.75f;
inline uint32_t pole(Scene& sc) {
  Geo g;
  g.sphere({0, .07f, 0}, {kPadR * .9f, .03f, kPadR * .9f}, wool, Cloth, 9, 4);
  g.tube({0, .07f, 0}, {0, -.13f, 0}, kPadR, wool, Cloth, 9);
  g.sphere({0, -.13f, 0}, {kPadR * .95f, .022f, kPadR * .95f}, wool * .96f, Cloth, 9, 4);
  g.tube({0, -.15f, 0}, {0, -.19f, 0}, .0135f, steel, Metal, 7);
  g.tube({0, -.19f, 0}, {0, -kPole + .02f, 0}, .0105f, claret, Cloth, 7);
  g.tube({0, -kPole + .02f, 0}, {0, -kPole, 0}, .0125f, rubber, Cloth, 7);
  return g.finish(sc);
}

// Mop-bucket trolley, ground at y 0, long axis along z, handle at the back (+z).
inline uint32_t trolley(Scene& sc) {
  using wc::R;
  Geo g;
  for (float x : {-.13f, .13f}) for (float z : {-.19f, .19f}) {
    g.tube({x - .012f, .032f, z}, {x + .012f, .032f, z}, .032f, rubber, Tyre, 9);
    g.box({x, .072f, z}, {.03f, .022f, .03f}, steel * .7f, Metal);
  }
  g.box({0, .094f, 0}, {.34f, .03f, .5f}, tubDark, Interior);
  wc::loft(g, {R(.109f, 0, 0, tubDark), R(.11f, .14f, .19f, tubDark), R(.13f, .152f, .205f, tub), R(.34f, .17f, .228f, tub),
               R(.37f, .178f, .238f, tub * 1.06f), R(.384f, .172f, .232f, tubDark), R(.38f, .16f, .218f, tubDark),
               R(.33f, .152f, .207f, water), R(.329f, 0, 0, water)}, 14, 0, Interior);
  // Charcoal press over the front half, and the steel handle with a black grip at the back.
  g.box({0, .435f, -.095f}, {.25f, .13f, .17f}, Color{.13f, .135f, .14f}, Interior);
  g.box({0, .515f, -.095f}, {.06f, .03f, .2f}, Color{.1f, .1f, .11f}, Interior);
  for (float x : {-.12f, .12f}) g.tube({x, .1f, .245f}, {x, .86f, .26f}, .011f, steel, Metal, 7);
  g.tube({-.13f, .86f, .26f}, {.13f, .86f, .26f}, .016f, rubber, Cloth, 8);
  return g.finish(sc);
}

// Folding wet-floor A-frame: hinge along x at the top, two yellow boards splayed along z, black warning marks.
constexpr float kSignH = .62f, kSignW = .3f, kSignSpread = .17f;
inline uint32_t aframe(Scene& sc) {
  Geo g;
  for (float s : {-1.f, 1.f}) {
    Vec3 top{0, kSignH, s * .012f}, foot{0, .01f, s * kSignSpread};
    g.beam(top, foot, kSignW, .012f, sign, Interior);
    Vec3 d = unit(foot - top), n = unit(cross(Vec3{1, 0, 0}, d)) * -s;
    if (n.z * s < 0) n = -n;
    auto at = [&](float along, float x, float out) { return top + d * along + Vec3{x, 0, 0} + n * (.0062f + out); };
    // Hand slot near the top and a warning triangle with a bar below it.
    g.quad(at(.05f, -.055f, 0), at(.05f, .055f, 0), at(.085f, .055f, 0), at(.085f, -.055f, 0), ink, Interior);
    g.tri(at(.17f, 0, 0), at(.33f, s * .09f, 0), at(.33f, -s * .09f, 0), ink, Interior);
    g.tri(at(.2f, 0, .0006f), at(.31f, s * .062f, .0006f), at(.31f, -s * .062f, .0006f), sign, Interior);
    g.quad(at(.4f, -.1f, 0), at(.4f, .1f, 0), at(.43f, .1f, 0), at(.43f, -.1f, 0), ink, Interior);
    g.box({0, .006f, s * kSignSpread}, {kSignW + .01f, .012f, .03f}, ink, Interior);
  }
  g.tube({-.15f, kSignH, 0}, {.15f, kSignH, 0}, .01f, sign * .8f, Interior, 7);
  return g.finish(sc);
}

// Two-link joint in world space: l from a, r to b, bending towards pole.
inline Vec3 joint(Vec3 a, Vec3 b, Vec3 pole, float l, float r) {
  Vec3 line = b - a, d = unit(line);
  float L = std::min(length(line), (l + r) * .999f);
  float x = (L * L + l * l - r * r) / (2 * L);
  return a + d * x + unit(pole - d * dot(d, pole)) * std::sqrt(std::max(0.f, l * l - x * x));
}

inline float smooth(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
inline float hash(int k, int salt) {
  uint32_t h = uint32_t(k) * 2654435761u ^ uint32_t(salt) * 2246822519u;
  h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
  return float(h & 0xffffu) / 65535.f;
}

// Static obstruction: any surface of the incoming scene inside an axis-aligned box.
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

// Every static triangle of the scene whose placement can reach the box around (x, z).
template <class Fn> void visit(const Scene& sc, Vec3 lo, Vec3 hi, Fn&& fn) {
  std::vector<std::pair<Vec3, Vec3>> bounds(sc.meshes.size());
  std::vector<bool> known(sc.meshes.size());
  for (const auto& i : sc.objects) {
    if (i.nearD > 0 || i.mesh >= sc.meshes.size()) continue;
    const Mesh& m = sc.meshes[i.mesh];
    if (m.v.empty()) continue;
    geo_detail::Rot rot(i.yaw, i.pitch, i.roll);
    auto world = [&](Vec3 p) { return i.p + rot({p.x * i.scale.x, p.y * i.scale.y, p.z * i.scale.z}); };
    if (!known[i.mesh]) { Geo::bounds(m, bounds[i.mesh].first, bounds[i.mesh].second); known[i.mesh] = true; }
    auto [a, b] = bounds[i.mesh];
    Vec3 c = world((a + b) * .5f);
    float r = .5f * length(b - a) * std::max({i.scale.x, i.scale.y, i.scale.z});
    if (c.x + r < lo.x || c.x - r > hi.x || c.z + r < lo.z || c.z - r > hi.z || c.y - r > hi.y || c.y + r < lo.y) continue;
    fn(i, m, world);
  }
}

struct Site {
  bool active = false;
  std::string reason = "not built";
  Globe globe{};
  float ground = kPaving;        // measured paving under the stance
  float cartY = kPaving, signY = kPaving;
  Vec3 base{};
  Kit near{}, far{};
  uint32_t stick = 0, cart = 0, frame = 0;
  float L0 = 0;                  // sleeve centre to the reference pivot along the pole

  static bool registered(const MapData& map) {
    bool pool = false, path = false;
    for (const Way& w : map.ways) {
      auto at = [&](size_t i, float x, float z) { return i < w.pts.size() && std::hypot(w.pts[i].x - x, w.pts[i].z - z) < .03f; };
      if (w.id == 10704110) pool = w.closed && w.pts.size() == 11 && at(0, 135.94f, 69.86f) && at(3, 145.60f, 71.23f) && at(4, 146.43f, 69.50f);
      if (w.id == 771833691) path = !w.closed && w.pts.size() == 3 && at(0, 149.39f, 76.36f) && at(1, 150.80f, 70.54f);
    }
    return pool && path;
  }

  // Highest hard surface under (x, z) below knee height, or -100.
  static float paving(const Scene& sc, float x, float z) {
    float y = -100;
    visit(sc, {x - .05f, -1, z - .05f}, {x + .05f, .5f, z + .05f}, [&](const Instance&, const Mesh& m, auto world) {
      for (size_t j = 0; j + 2 < m.i.size(); j += 3) {
        uint32_t mt = m.v[m.i[j]].mat;
        if (mt != Pavers && mt != Concrete && mt != Stone && mt != Tile && mt != Asphalt && mt != RoadMark && mt != Stucco) continue;
        Vec3 a = world(m.v[m.i[j]].p), b = world(m.v[m.i[j + 1]].p), c = world(m.v[m.i[j + 2]].p);
        Vec3 u = b - a, v = c - a, d = Vec3{x, 0, z} - a;
        float det = u.x * v.z - u.z * v.x;
        if (std::abs(det) < 1e-9f) continue;
        float s = (d.x * v.z - d.z * v.x) / det, t = (u.x * d.z - u.z * d.x) / det;
        if (s < -1e-5f || t < -1e-5f || s + t > 1.00001f) continue;
        float h = a.y + s * u.y + t * v.y;
        if (h < .5f) y = std::max(y, h);
      }
    });
    return y;
  }

  // Empty when the box is clear, otherwise the material and position of the first surface inside it.
  static std::string obstructed(const Scene& sc, Vec3 lo, Vec3 hi) {
    Clear box{lo, hi};
    std::string hit;
    visit(sc, lo, hi, [&](const Instance& i, const Mesh& m, auto world) {
      for (size_t j = 0; hit.empty() && j + 2 < m.i.size(); j += 3) {
        Vec3 a = world(m.v[m.i[j]].p), b = world(m.v[m.i[j + 1]].p), c = world(m.v[m.i[j + 2]].p);
        uint32_t mt = m.v[m.i[j]].mat;
        bool floor = (mt == Pavers || mt == Concrete || mt == Stone || mt == Tile || mt == Asphalt || mt == RoadMark) &&
                     std::abs(unit(cross(b - a, c - a)).y) > .97f;   // walking surfaces are checked under each contact
        if (!floor && box.touches(a, b, c))
          hit = "material " + std::to_string(m.v[m.i[j]].mat) + " of mesh " + std::to_string(i.mesh) + " at " +
                std::to_string(a.x) + " " + std::to_string(a.y) + " " + std::to_string(a.z);
      }
    });
    return hit;
  }

  // The south shade of the east standard, read from its luminous mesh in the landscape.
  bool findGlobe(const Scene& sc) {
    bool found = false;
    visit(sc, {kLampX - .6f, 2, kLampZ - .8f}, {kLampX + .6f, 4.5f, kLampZ + .8f}, [&](const Instance& i, const Mesh& m, auto world) {
      if (found || std::hypot(i.p.x - kLampX, i.p.z - kLampZ) > .05f) return;
      Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
      int n = 0;
      for (const Vertex& v : m.v) {
        if (v.mat != Lamp) continue;
        Vec3 p = world(v.p);
        if (p.z < kLampZ) continue;     // south drop only
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
        ++n;
      }
      if (n < 20) return;
      globe = {(lo + hi) * .5f, .25f * ((hi.x - lo.x) + (hi.z - lo.z)), .5f * (hi.y - lo.y)};
      found = true;
    });
    return found && globe.r > .12f && globe.r < .3f && globe.h > .1f && globe.c.y > 2.6f && globe.c.y < 3.8f;
  }

  void build(Scene& sc, const MapData& map) {
    active = false;
    if (!registered(map)) { reason = "fountain garden not matched"; return; }
    if (!findGlobe(sc)) { reason = "east twin lamp not found"; return; }
    ground = paving(sc, kStandX, kStandZ);
    cartY = paving(sc, kCartX, kCartZ);
    signY = paving(sc, kSignX, kSignZ);
    for (float y : {ground, cartY, signY}) if (std::abs(y - kPaving) > .03f) { reason = "no paving under the scene"; return; }
    for (int s = 0; s < 2; ++s) {
      Vec3 f = foot(s);
      if (std::abs(paving(sc, f.x, f.z) - ground) > .004f) { reason = "uneven paving under a shoe"; return; }
    }
    base = {kStandX, ground, kStandZ};
    for (auto [what, lo, hi] : {std::tuple{"keeper", Vec3{kStandX - .38f, ground + .03f, kStandZ - .38f}, Vec3{kStandX + .38f, ground + 1.9f, kStandZ + .38f}},
                                std::tuple{"trolley", Vec3{kCartX - .27f, cartY + .03f, kCartZ - .27f}, Vec3{kCartX + .27f, cartY + .95f, kCartZ + .27f}},
                                std::tuple{"board", Vec3{kSignX - .2f, signY + .03f, kSignZ - .2f}, Vec3{kSignX + .2f, signY + .7f, kSignZ + .2f}}}) {
      std::string hit = obstructed(sc, lo, hi);
      if (!hit.empty()) { reason = std::string(what) + " obstructed by " + hit; return; }
    }
    Vec3 t0 = contact(0, .78f), p0 = pivot(1);
    L0 = length(p0 - t0);
    near = outfit(sc, 0); far = outfit(sc, 1);
    stick = pole(sc); cart = trolley(sc); frame = aframe(sc);
    active = true;
    reason.clear();
  }

  Vec3 toWorld(Vec3 l, float yaw = kYaw) const { return base + geo_detail::Rot(yaw, 0, 0)(l); }
  // Shoe contact centre (world, on the paving) for the left (0) and right (1) foot.
  Vec3 foot(int s) const { return Vec3{kStandX, ground, kStandZ} + geo_detail::Rot(kYaw, 0, 0)({kFootX[s], 0, kFootZ[s]}); }
  // Sleeve centre resting on the shade: azimuth a from east (+ south), elevation e, pressed slightly into the wool.
  Vec3 contact(float a, float e) const {
    Vec3 n{std::cos(e) * std::cos(a), std::sin(e), std::cos(e) * std::sin(a)};
    Vec3 s = globe.c + Vec3{globe.r * n.x, globe.h * n.y, globe.r * n.z};
    Vec3 N = unit(Vec3{n.x / globe.r, n.y / globe.h, n.z / globe.r});
    return s + N * (kPadR - kPress);
  }
  Vec3 normalAt(Vec3 p) const {
    Vec3 d = p - globe.c;
    return unit(Vec3{d.x / (globe.r * globe.r), d.y / (globe.h * globe.h), d.z / (globe.r * globe.r)});
  }
  // Point between the hands, body frame: 1 reaching, 0 resting.
  Vec3 pivot(float reach) const {
    Vec3 l{.1f + .1f * (1 - reach), 1.1f + .12f * reach, -.28f - .06f * reach};
    return base + geo_detail::Rot(kYaw, 0, 0)(l);
  }

  struct Pose {
    Vec3 tip, dir, hand[2], hip;      // sleeve centre, pole direction from tip to butt, left / right grip, hip centre
    float swivel = 0, lean = 0, sway = 0, touch = 0, reach = 0;
    Vec3 look{};
  };
  // Measured reach, wiping strokes, lift and relax; each cycle varies its strokes, never its rest pose.
  Pose pose(float t) const {
    Pose p;
    int k = int(std::floor(t / kCycle));
    float u = t / kCycle - float(k);
    float amp = .32f + .22f * hash(k, 1), elev = .7f + .16f * hash(k, 2);
    int strokes = 2 + int(hash(k, 3) * 1.99f);
    float in = smooth(.0f, .15f, u), out = smooth(.6f, .74f, u);
    float wipe = std::clamp((u - .15f) / .45f, 0.f, 1.f);
    float a = (u > .15f && u < .6f) ? amp * std::sin(2 * kit::PI * strokes * wipe) : 0.f;
    float e = elev + .05f * std::sin(kit::PI * wipe) * std::cos(2 * kit::PI * strokes * wipe);
    p.reach = in * (1 - out);
    p.touch = (u >= .15f && u <= .6f) ? 1.f : 0.f;
    Vec3 tc = contact(a, e);
    Vec3 pv = pivot(p.reach);
    // Rest: hands lowered and the same length of pole held 0.1 rad more upright, the sleeve well east of the glass.
    Vec3 pr = pivot(0), v = contact(0, .78f) - pr, hv{v.x, 0, v.z};
    float lowered = std::atan2(v.y, length(hv)) + .1f;
    Vec3 tr = pr + unit(hv) * (std::cos(lowered) * L0) + Vec3{0, std::sin(lowered) * L0, 0};
    float blend = 1 - p.reach;
    Vec3 tip = tc + (tr - tc) * blend;
    tip += normalAt(tc) * (.07f * std::sin(kit::PI * blend));      // arc out from the glass, never through it
    if (p.touch > 0) tip = tc;
    p.tip = tip;
    p.dir = unit(pv - tip);
    p.hand[0] = tip + p.dir * (L0 - .22f);   // left hand, forward and higher
    p.hand[1] = tip + p.dir * (L0 + .16f);    // right hand by the belt
    float breath = std::sin(1.27f * t), idle = std::sin(.37f * t + 1.3f);
    p.swivel = .1f * (a / .54f) * p.touch + .03f * idle * (1 - p.reach);
    p.sway = .018f * (a / .54f) * p.touch + .012f * idle;
    p.lean = .045f * p.reach + .004f * breath;
    p.hip = base + geo_detail::Rot(kYaw, 0, 0)({p.sway, kHipY - .004f * std::abs(p.sway) / .03f + .0015f * breath, -.025f * p.reach + .02f});
    // Watch the sleeve while reaching; at rest glance down at the board, then along the footway.
    Vec3 board{kSignX, ground + .5f, kSignZ}, walk = base + Vec3{.6f, 1.2f, 3.5f};
    float g = smooth(.8f, .9f, u) * (1 - smooth(.95f, 1.f, u));
    Vec3 rest = board + (walk - board) * g;
    p.look = tip + (rest - tip) * (1 - p.reach);
    return p;
  }

  void animate(Frame& f, Vec3 eye, float t) const {
    if (!active || f.night) return;             // a daytime job
    float distance = length(base + Vec3{0, 1, 0} - eye);
    if (distance >= kReach) return;
    const Kit& k = distance < kDetail ? near : far;
    auto put = [&](uint32_t mesh, Vec3 p, float yaw, float pitch = 0, float roll = 0) {
      f.dynamic.push_back({mesh, p, yaw, {1, 1, 1}, {1, 1, 1}, 0, kReach + 2, pitch, roll});
    };
    auto aim = [&](uint32_t mesh, Vec3 a, Vec3 b, float yaw = kYaw) {
      float c = std::cos(yaw), s = std::sin(yaw);
      Vec3 w = unit(b - a), d{w.x * c + w.z * s, w.y, -w.x * s + w.z * c};
      put(mesh, a, yaw, std::atan2(-d.z, -d.y), -std::asin(std::clamp(d.x, -1.f, 1.f)));
    };
    Pose p = pose(t);
    float yaw = kYaw + p.swivel, pitch = p.lean, roll = -.6f * p.sway;
    geo_detail::Rot torso(yaw, pitch, roll);
    put(k.body, p.hip, yaw, pitch, roll);
    Vec3 neck = p.hip + torso({0, .681f, -.009f});
    Vec3 to = p.look - neck;
    float headYaw = std::atan2(to.x, -to.z), headPitch = std::atan2(to.y, std::hypot(to.x, to.z));
    float rel = std::remainder(headYaw - yaw, 2 * kit::PI);
    headYaw = yaw + std::clamp(rel, -.9f, .9f);
    put(k.head, neck, headYaw, std::clamp(headPitch, -.45f, .62f), roll * .5f);
    for (int s = 0; s < 2; ++s) {
      float side = s ? 1.f : -1.f;
      Vec3 sole = foot(s);
      float fy = kYaw + kToe[s];
      Vec3 ankle = sole + Vec3{0, kSole, 0};
      Vec3 joinHip = p.hip + torso({kit::kHipX * side, 0, 0});
      Vec3 knee = joint(joinHip, ankle, forward(fy) + Vec3{0, .1f, 0}, kit::kThigh, kit::kShin);
      aim(k.thigh, joinHip, knee);
      aim(k.shin, knee, ankle);
      put(k.shoe, ankle, fy);
      Vec3 shoulder = p.hip + torso({side * kit::kShoulderX, kit::kShoulderY, 0});
      Vec3 hint = Vec3{0, -1, 0} + right(yaw) * (side * .7f) + forward(yaw) * (s ? -.3f : .2f);
      Vec3 elbow = joint(shoulder, p.hand[s], hint, kit::kUpper, kGrip);
      aim(k.upper, shoulder, elbow);
      aim(k.fore, elbow, elbow + unit(p.hand[s] - elbow) * kGrip);
    }
    aim(stick, p.tip, p.tip + p.dir, kYaw);
    put(cart, {kCartX, cartY, kCartZ}, kCartYaw);
    put(frame, {kSignX, signY, kSignZ}, kSignYaw);
  }
};
}  // namespace pearl::streetlife::alhambra_keeper
