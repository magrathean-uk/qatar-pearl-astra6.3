#pragma once
// Signal masts and heads at the Pearl Boulevard / Street 181 / Hayr Al Khirregana
// crossroads (docs/MedinaHeads.md). Portable C++20, header only, depends on Geo.hpp.
//   site(map)             true only while the seven mapped signals and the registered ways are unmoved
//   owns(node)            the mapped signal nodes this site replaces (generic heads are skipped while site())
//   fixtures / heads      static plan in the junction's local u,v metres (u along Pearl Boulevard eastbound)
//   append(map, out)      Signs plan entries: one "medina_*" placement per mast or post, instance yaw 0
//   mastMesh(key)         static silver mast, swan elbow, arm and black head brackets (world axes, base origin)
//   headMesh(big, aspect) one complete head, face towards +z, only the active lens is Lamp material
//   build(scene, map)     adds the eight head meshes once; ready=false when the site is not registered
//   draw(dyn, m, U, V)    appends one dynamic Instance per head for the boulevard (U) and crossing (V) aspects
// The phase comes from outside (App: medinacycle::lamp(boulevard, motion.medinaSignalTime())). Nothing here
// keeps time, changes Motion or touches any other junction.
#include "Geo.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace pearl::medinaheads {

enum class Aspect : uint8_t { Red, Amber, Green, Dark };
enum class Group : uint8_t { Boulevard, Crossing };
// Travel direction of the traffic a head faces, in the local frame.
enum class Dir : uint8_t { East, West, North, South };   // +u, -u, -v, +v

inline const Vec3 origin{110, 0, -137.4f};
inline Vec3 axisU() { return unit(Vec3{1, 0, .365f}); }
inline Vec3 axisV() { return unit(Vec3{-.365f, 0, 1}); }
inline Vec3 world(float u, float v, float y = 0) { return origin + axisU() * u + axisV() * v + Vec3{0, y, 0}; }
inline float localU(Vec3 p) { return dot(p - origin, axisU()); }
inline float localV(Vec3 p) { return dot(p - origin, axisV()); }
inline Vec3 travel(Dir d) { return d == Dir::East ? axisU() : d == Dir::West ? -axisU() : d == Dir::North ? -axisV() : axisV(); }
inline float headingOf(Dir d) { Vec3 t = travel(d); return std::atan2(t.x, -t.z); }   // contract yaw of that traffic
inline Group groupOf(Dir d) { return d == Dir::East || d == Dir::West ? Group::Boulevard : Group::Crossing; }

constexpr float kBaseY = .11f;          // kerb top, as the generic signal posts
constexpr float kMastR = .15f, kPostR = .1f;

// Masts and posts. Mast arms run along -v (m1) or +v (m3) from the pole to armTip.
struct Fixture { std::string_view key; float u, v; bool mast; float armTip; float height; int64_t node; std::string_view why; };
inline constexpr std::array<Fixture, 9> fixtures{{
  {"medina_m1", 17.4f, 6.4f, true, -3.6f, 7.9f, 9568795994, "far-side mast for eastbound, swan arm over both lanes (footage Q_8640)"},
  {"medina_p1", 19.6f, -4.7f, false, 0, 3.55f, 9568795999, "median island beyond the box, eastbound and westbound bay"},
  {"medina_p2", -12.6f, -4.55f, false, 0, 3.55f, 9568795995, "west median nose, eastbound bay and westbound far side"},
  {"medina_p3", -14.0f, 5.2f, false, 0, 3.55f, 9568795994, "eastbound near-right corner, southbound far side"},
  {"medina_m3", -13.0f, -22.2f, true, -12.2f, 7.9f, 9568796000, "far-side mast for westbound, mirror of m1"},
  {"medina_p4", 23.5f, -18.7f, false, 0, 3.55f, 9568796000, "westbound near-right corner, northbound far side"},
  {"medina_p5", 8.8f, 9.0f, false, 0, 3.55f, 9568795996, "island between the Hayr link and Hayr northbound"},
  {"medina_p6", 8.0f, -19.5f, false, 0, 3.55f, 9568795997, "Street 181 island, northbound far side and southbound near-left"},
  {"medina_p7", -7.5f, -27.0f, false, 0, 3.55f, 9568795998, "Street 181 southbound near-right"},
}};
// Heads. y is the head centre above the street plane. big = 300 mm overhead head, else 200 mm pole head.
struct Head { uint8_t fixture; Dir faces; float u, v, y; bool big; };
constexpr float kArmFront = .26f, kPoleFront = .24f;   // head centre ahead of the arm or pole axis, towards the traffic
inline constexpr std::array<Head, 15> heads{{
  {0, Dir::East, 17.4f - kArmFront, .6f, 7.12f, true},
  {0, Dir::East, 17.4f - kArmFront, -3.0f, 7.04f, true},
  {0, Dir::North, 17.4f, 6.4f + kPoleFront, 3.55f, false},
  {1, Dir::East, 19.6f - kPoleFront, -4.7f, 2.9f, false},
  {1, Dir::West, 19.6f + kPoleFront, -4.7f, 2.9f, false},
  {2, Dir::East, -12.6f - kPoleFront, -4.55f, 2.9f, false},
  {2, Dir::West, -12.6f + kPoleFront, -4.55f, 2.9f, false},
  {3, Dir::East, -14.0f - kPoleFront, 5.2f, 2.9f, false},
  {3, Dir::South, -14.0f, 5.2f - kPoleFront, 2.9f, false},
  {4, Dir::West, -13.0f + kArmFront, -16.6f, 7.12f, true},
  {4, Dir::West, -13.0f + kArmFront, -13.0f, 7.04f, true},
  {5, Dir::West, 23.5f + kPoleFront, -18.7f, 2.9f, false},
  {5, Dir::North, 23.5f, -18.7f + kPoleFront, 2.9f, false},
  {6, Dir::North, 8.8f, 9.0f + kPoleFront, 2.9f, false},
  {7, Dir::North, 8.0f, -19.5f + kPoleFront, 2.9f, false},
}};
// p6 also carries the southbound near-left head and p7 the southbound near-right head.
inline constexpr std::array<Head, 2> moreHeads{{
  {7, Dir::South, 8.0f, -19.5f - kPoleFront, 2.9f, false},
  {8, Dir::South, -7.5f, -27.0f - kPoleFront, 2.9f, false},
}};
template <class F> void eachHead(F f) { for (const Head& h : heads) f(h); for (const Head& h : moreHeads) f(h); }
inline size_t headCount() { return heads.size() + moreHeads.size(); }

// ---- registration ----
// Mapped signals at the stop lines (local u, v). All seven must be present and unmoved.
struct Signal { int64_t node; float u, v; int64_t way; };
inline constexpr std::array<Signal, 7> signals{{
  {9568795994, -28.84f, -.66f, 1034261944}, {9568795995, -28.72f, -7.71f, 1028088154},
  {9568795996, 1.27f, 15.43f, 1028088156}, {9568795997, 10.49f, 17.01f, 1028088157},
  {9568795998, .41f, -29.72f, 859076966}, {9568795999, 23.61f, -8.06f, 1028088160},
  {9568796000, 24.75f, -13.45f, 1028088162},
}};
inline bool owns(int64_t node) { for (const Signal& s : signals) if (s.node == node) return true; return false; }
inline bool owns(std::string_view key) { return key.substr(0, 7) == "medina_"; }

inline bool site(const MapData& map) {
  struct Arm { int64_t id; int lanes; Vec3 a, z; };
  // The yellow-box chain (src/MedinaBox.hpp) plus the cross approaches that carry the signals.
  static const Arm arms[] = {
    {859076962, 2, {98.22f, 0, -141.75f}, {105.23f, 0, -139.26f}}, {1299946895, 2, {105.23f, 0, -139.26f}, {113.98f, 0, -136.21f}},
    {1028088151, 2, {113.98f, 0, -136.21f}, {122.56f, 0, -132.97f}}, {1041978540, 2, {128.81f, 0, -144.82f}, {122.24f, 0, -147.71f}},
    {859076964, 2, {122.24f, 0, -147.71f}, {112.68f, 0, -151.89f}}, {1028088161, 3, {112.68f, 0, -151.89f}, {105.47f, 0, -155.28f}},
    {859076966, 2, {130.88f, 0, -180.97f}, {112.68f, 0, -151.89f}}, {859076967, 2, {112.68f, 0, -151.89f}, {105.23f, 0, -139.26f}},
    {1028088149, 1, {122.56f, 0, -132.97f}, {128.81f, 0, -144.82f}}, {859076961, 3, {113.98f, 0, -136.21f}, {112.68f, 0, -151.89f}},
  };
  auto find = [&](int64_t id) -> const Way* {
    for (const Way& w : map.ways) if (w.id == id && w.get("pearl") == "road") return &w;
    return nullptr;
  };
  auto flat = [](Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); };
  for (const Arm& a : arms) {
    const Way* w = find(a.id);
    if (!w || w->closed || w->pts.size() < 2 || w->get("oneway") != "yes" || w->get("lanes") != std::to_string(a.lanes) ||
        flat(w->pts.front(), a.a) > .05f || flat(w->pts.back(), a.z) > .05f) return false;
  }
  for (const Signal& s : signals) {
    const Way* node = nullptr;
    for (const Way& w : map.ways) if (w.id == s.node && w.pts.size() == 1) node = &w;
    if (!node || node->get("highway") != "traffic_signals" || flat(node->pts[0], world(s.u, s.v)) > .1f) return false;
    const Way* road = find(s.way);
    if (!road || road->get("oneway") != "yes") return false;
    bool vertex = false;   // the signal is a shared vertex of its approach way
    for (Vec3 p : road->pts) vertex |= flat(p, node->pts[0]) < .01f;
    if (!vertex) return false;
  }
  return true;
}

// ---- Signs plan ----
struct PlanEntry { std::string key; Vec3 p; float yaw; int64_t node; std::string why; };
inline std::vector<PlanEntry> plan(const MapData& map) {
  std::vector<PlanEntry> out;
  if (!site(map)) return out;
  for (const Fixture& f : fixtures) out.push_back({std::string(f.key), world(f.u, f.v, kBaseY), 0.f, f.node, std::string(f.why)});
  return out;
}
inline const Fixture* fixture(std::string_view key) { for (const Fixture& f : fixtures) if (f.key == key) return &f; return nullptr; }
inline float radius(std::string_view key) { const Fixture* f = fixture(key); return f && f->mast ? kMastR : kPostR; }
inline float height(std::string_view key) { const Fixture* f = fixture(key); return f ? f->height : 0.f; }

// ---- models ----
namespace detail {
inline const Color kSilver{.80f, .81f, .83f}, kBlack{.035f, .036f, .04f}, kRim{.93f, .93f, .91f}, kPlinth{.62f, .60f, .56f};
struct LensColour { Color on, off; };
inline const LensColour kLens[3] = {
  {{.98f, .11f, .06f}, {.15f, .035f, .03f}}, {{1.f, .60f, .06f}, {.16f, .10f, .025f}}, {{.12f, .97f, .55f}, {.03f, .11f, .075f}}};
// Head centre (in the head frame) of a lens: red on top.
inline float lensY(bool big, int i) { return (1 - i) * (big ? .36f : .26f); }
}  // namespace detail

inline Mesh headMesh(bool big, Aspect a) {
  using namespace detail;
  Geo g;
  const float r = big ? .15f : .1f, pitch = big ? .36f : .26f, w = big ? .44f : .32f, h = pitch * 3 + (big ? .06f : .05f), d = big ? .26f : .2f;
  const float bw = w + (big ? .30f : .2f), bh = h + (big ? .30f : .2f), rim = big ? .04f : .03f, cd = big ? .24f : .17f;
  g.box({0, 0, 0}, {w, h, d}, kBlack, Sign);
  g.box({0, 0, -d / 2 - .02f}, {bw, bh, .016f}, kRim, Sign);                 // white rim, front face at -d/2-.012
  g.box({0, 0, -d / 2 - .008f}, {bw - 2 * rim, bh - 2 * rim, .012f}, kBlack, Sign);
  g.box({0, 0, -d / 2 - .032f}, {bw, bh, .008f}, kBlack, Sign);                // black rear
  for (int i = 0; i < 3; i++) {
    float y = lensY(big, i);
    bool lit = a != Aspect::Dark && int(a) == i;
    g.disc({0, y, d / 2 + .004f}, r, {0, 0, 1}, lit ? kLens[i].on : kLens[i].off, lit ? Lamp : Sign, 20);
    g.box({0, y + r + .025f, d / 2 + cd / 2}, {2 * r + .07f, .012f, cd}, kBlack, Sign);          // cowl roof
    for (float s : {-1.f, 1.f}) g.box({s * (r + .029f), y + r * .35f, d / 2 + cd / 2}, {.012f, r * 1.3f, cd}, kBlack, Sign);
  }
  // The matt backing and hoods use a plain sign surface. Reserve the atlas for printed signs.
  for (auto& v : g.m.v) if (v.mat == Sign) v.u = v.v = .5f;
  return std::move(g.m);
}

constexpr float kElbowTop = 6.95f, kElbow = .55f, kTipY = 7.22f;
// Centre height of the arm above the street plane at local v (masts only).
inline float armHeight(const Fixture& f, float v) {
  float dir = f.armTip < f.v ? -1.f : 1.f, root = f.v + dir * kElbow;
  float k = std::clamp((v - root) / (f.armTip - root), 0.f, 1.f);
  return kElbowTop + kElbow + (kTipY - kElbowTop - kElbow) * k;
}
// Static mast or post for one fixture in world axes, base at the origin (instance yaw 0).
inline Mesh mastMesh(std::string_view key) {
  using namespace detail;
  const Fixture* f = fixture(key);
  if (!f) return {};
  Geo g;
  const Vec3 base = world(f->u, f->v, 0);
  auto local = [&](float u, float v, float y) { Vec3 p = world(u, v, y) - base; return p; };
  g.cone({0, -.05f, 0}, {0, .3f, 0}, f->mast ? .23f : .16f, f->mast ? .2f : .13f, kSilver, Metal, 12);   // base collar
  g.box({0, -.02f, 0}, {f->mast ? .7f : .5f, .1f, f->mast ? .7f : .5f}, kPlinth, Concrete);
  if (f->mast) {
    // Pole, swan elbow and a tapering arm that falls slightly towards the tip.
    const float top = kElbowTop, bend = kElbow, tipY = kTipY, dir = f->armTip < f->v ? -1.f : 1.f;
    g.cone({0, .3f, 0}, {0, top, 0}, kMastR, .12f, kSilver, Metal, 12);
    Vec3 prev = {0, top, 0};
    for (int k = 1; k <= 6; k++) {
      float a = k * 1.5707963f / 6;
      Vec3 p = local(f->u, f->v + dir * bend * (1 - std::cos(a)), top + bend * std::sin(a));
      g.tube(prev, p, .115f, kSilver, Metal, 10);
      prev = p;
    }
    g.sphere(prev, {.12f, .12f, .12f}, kSilver, Metal, 10, 6);
    g.cone(prev, local(f->u, f->armTip, tipY), .1f, .065f, kSilver, Metal, 10);
    g.sphere(local(f->u, f->armTip, tipY), {.07f, .07f, .07f}, kSilver, Metal, 8, 5);
    g.cone({0, top, 0}, {0, top + bend + .25f, 0}, .12f, .06f, kSilver, Metal, 10);   // finial above the elbow
  } else {
    g.cone({0, .3f, 0}, {0, f->height, 0}, kPostR, .085f, kSilver, Metal, 10);
    g.sphere({0, f->height, 0}, {.09f, .05f, .09f}, kSilver, Metal, 8, 4);
  }
  // Black clamps from the arm or pole to the back of every head on this fixture.
  const int index = int(f - fixtures.data());
  eachHead([&](const Head& h) {
    if (h.fixture != index) return;
    Vec3 c = local(h.u, h.v, h.y), t = travel(h.faces);
    Vec3 mount = c + t * ((h.big ? .13f : .1f) + .04f);            // just behind the back plate (heads face against travel)
    if (h.big) {
      float y = armHeight(*f, h.v);
      Vec3 onArm = local(f->u, h.v, y);
      g.beam({mount.x, h.y - .42f, mount.z}, {mount.x, y + .08f, mount.z}, .06f, .05f, kBlack, Paint);   // strap
      g.beam(onArm, {mount.x, y, mount.z}, .07f, .07f, kBlack, Paint);
    } else {
      for (float dy : {.2f, -.2f}) g.beam({0, h.y + dy, 0}, mount + Vec3{0, dy, 0}, .05f, .05f, kBlack, Paint);
    }
  });
  return std::move(g.m);
}

// ---- dynamic heads ----
struct Meshes { bool ready = false; uint32_t id[2][4]{}; };   // [big][aspect]
inline Meshes build(Scene& scene, const MapData& map) {
  Meshes m;
  if (!site(map)) return m;
  for (int big = 0; big < 2; big++) for (int a = 0; a < 4; a++) m.id[big][a] = scene.add(headMesh(big, Aspect(a)));
  m.ready = true;
  return m;
}
inline Aspect aspectFor(Dir d, Aspect boulevard, Aspect crossing) { return groupOf(d) == Group::Boulevard ? boulevard : crossing; }
inline void draw(std::vector<Instance>& dyn, const Meshes& m, Aspect boulevard, Aspect crossing) {
  if (!m.ready) return;
  eachHead([&](const Head& h) {
    Instance in;
    in.mesh = m.id[h.big][int(aspectFor(h.faces, boulevard, crossing))];
    in.p = world(h.u, h.v, kBaseY - .11f + h.y);
    in.yaw = headingOf(h.faces);
    in.nearD = 0; in.farD = 520;
    dyn.push_back(in);
  });
}
}  // namespace pearl::medinaheads
