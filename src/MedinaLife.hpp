#pragma once
// MedinaLife: lived-in pavements on Medina Centrale's restaurant walk (x 85..108, z 195..256), docs/MedinaLife.md.
// Portable C++23, header only. Included once by src/StreetLife.cpp (after Quays.hpp) and called from
// streetlife::buildStats right after quays::build and before the pedestrian sweep, so walkers keep clear of the tables.
// Frontages come from the mapped footprints: Sammach (way 771591886, west face) and the former TGI Friday's unit
// (way 771591887, west and north faces, dressed as a coffee house). Survey medina8 v05-0037 (gilded bougainvillea box),
// v05-0240 (tables in the walk with pyramid gas heaters), v05-0559 (teak tables, rattan chairs against the facade),
// v05-0211 (potted plants by the doors).
#include "Geo.hpp"
#include "Quays.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
namespace pearl::medina {

enum class Kind : int { Set, Parasol, Planter, PotTree, Menu, Host, Heater, Waiter, Diner };
struct Item { Kind kind; Vec3 p; float yaw = 0, r = 0; int venue = -1; int variant = 0; };   // r: plan radius of the main disc
struct Disc { float x, z, r; };                                       // blocking footprint (sets are capsules of discs)
struct Path { std::vector<Vec3> pts; };                               // walker route polyline (ground y in pts)
struct Walker { int path = 0; float v = 1.2f, t0 = 0, pa = 4, pb = 4, lat = 0.45f, scale = 1; int outfit = 3; bool mirror = false; };
struct Stander { Vec3 p; float yaw = 0; int outfit = 0; int talk = 0; float scale = 1; };
struct Stats {
  size_t meshes = 0, instances = 0, vertices = 0, triangles = 0, bytes = 0;
  size_t venues = 0, sets = 0, seats = 0, diners = 0, parasols = 0, planters = 0, potTrees = 0, menus = 0, heaters = 0, waiters = 0;
  size_t walkers = 0, standers = 0, rejected = 0;
  std::vector<std::string> notes;
};
constexpr float kGround = -0.03f, kWalkY = -0.018f;
constexpr float kNear = 55, kMidFar = 200, kSmallFar = 120, kDinerFar = 110;

namespace detail {
constexpr float PI = 3.14159265358979f;
using quays::detail::hf;
inline float yawOf(Vec3 d) { return std::atan2(d.x, -d.z); }
inline Vec3 rot(Vec3 v, float yaw) { return geo_detail::Rot(yaw, 0, 0)(v); }
const Color kTeak{0.50f, 0.33f, 0.19f}, kOak{0.62f, 0.45f, 0.28f}, kIron{0.045f, 0.042f, 0.04f}, kPorcelain{0.95f, 0.95f, 0.93f},
    kGlassC{0.78f, 0.84f, 0.84f}, kBrass{0.74f, 0.56f, 0.27f}, kTerracotta{0.66f, 0.36f, 0.22f}, kStone{0.86f, 0.82f, 0.73f},
    kLeaf{0.20f, 0.33f, 0.14f}, kOlive{0.36f, 0.42f, 0.27f}, kBark{0.30f, 0.23f, 0.17f}, kMagenta{0.78f, 0.12f, 0.45f},
    kGilt{0.62f, 0.50f, 0.26f}, kSteel{0.62f, 0.63f, 0.64f}, kSlate{0.08f, 0.09f, 0.09f}, kChalk{0.86f, 0.86f, 0.82f};

// ------------------------------------------------------------------ tableware (on a table top at height h, centre o)
inline void cupSaucer(Geo& g, Vec3 p, Color cup) {
  g.cone(p, p + Vec3{0, 0.008f, 0}, 0.07f, 0.068f, kPorcelain, Stone, 10);
  g.lathe(p + Vec3{0, 0.008f, 0}, {0, 1, 0}, {{0.001f, 0}, {0.03f, 0}, {0.042f, 0.06f}, {0.038f, 0.06f}, {0.001f, 0.052f}}, cup, Stone, 10);
  g.torus(p + Vec3{0.05f, 0.04f, 0}, {0, 0, 1}, 0.014f, 0.004f, cup, Stone, 6, 3);
  g.disc(p + Vec3{0, 0.058f, 0}, 0.036f, {0, 1, 0}, Color{0.24f, 0.14f, 0.08f}, Paint, 8);   // coffee
}
inline void glassTumbler(Geo& g, Vec3 p, Color drink, float fill) {
  g.cone(p, p + Vec3{0, 0.12f, 0}, 0.03f, 0.036f, kGlassC, Glass, 8);
  if (fill > 0) g.disc(p + Vec3{0, 0.12f * fill, 0}, 0.031f + 0.005f * fill, {0, 1, 0}, drink, Paint, 8);
}
inline void karakGlass(Geo& g, Vec3 p) {   // small tulip glass of karak tea on a saucer
  g.cone(p, p + Vec3{0, 0.006f, 0}, 0.05f, 0.05f, kPorcelain, Stone, 8);
  g.lathe(p + Vec3{0, 0.006f, 0}, {0, 1, 0}, {{0.001f, 0}, {0.022f, 0}, {0.016f, 0.04f}, {0.025f, 0.08f}, {0.001f, 0.08f}}, Color{0.72f, 0.5f, 0.3f}, Glass, 8);
}
inline void plate(Geo& g, Vec3 p, float r) {
  g.lathe(p, {0, 1, 0}, {{0.001f, 0}, {r * 0.6f, 0}, {r, 0.018f}, {r * 0.94f, 0.02f}, {r * 0.6f, 0.007f}, {0.001f, 0.007f}}, kPorcelain, Stone, 14);
}
// food on a plate: 0 grilled fish with lemon, 1 mezze (hummus and salad), 2 croissant, 3 cake slice, 4 rice and kebab
inline void food(Geo& g, Vec3 p, float yaw, int kind) {
  geo_detail::Rot R(yaw, 0, 0);
  auto P = [&](float x, float y, float z) { return p + R({x, y, z}); };
  switch (kind) {
    case 0:
      g.sphere(P(0, 0.03f, 0), {0.035f, 0.022f, 0.1f}, Color{0.62f, 0.52f, 0.36f}, Stucco, 8, 4);
      g.cone(P(0, 0.03f, 0.1f), P(0, 0.03f, 0.15f), 0.022f, 0.004f, Color{0.5f, 0.4f, 0.28f}, Stucco, 5);
      g.sphere(P(0.06f, 0.022f, -0.05f), {0.02f, 0.014f, 0.02f}, Color{0.95f, 0.85f, 0.25f}, Stucco, 6, 3);
      g.sphere(P(-0.06f, 0.02f, -0.02f), {0.04f, 0.016f, 0.035f}, Color{0.32f, 0.55f, 0.2f}, Grass, 6, 3);
      break;
    case 1:
      g.dome(P(-0.04f, 0.012f, 0), {0.05f, 0.02f, 0.05f}, Color{0.86f, 0.76f, 0.55f}, Stucco, 10, 3);
      g.sphere(P(0.05f, 0.02f, 0.02f), {0.045f, 0.02f, 0.04f}, Color{0.35f, 0.6f, 0.22f}, Grass, 6, 3);
      g.sphere(P(0.03f, 0.03f, -0.04f), {0.015f, 0.015f, 0.015f}, Color{0.8f, 0.15f, 0.1f}, Stucco, 5, 3);
      break;
    case 2:
      g.sphere(P(0, 0.035f, 0), {0.075f, 0.03f, 0.035f}, Color{0.82f, 0.58f, 0.26f}, Stucco, 8, 4);
      break;
    case 3:
      g.obox(P(0, 0.04f, 0), {0.06f, 0.055f, 0.09f}, Color{0.40f, 0.22f, 0.12f}, Stucco, yaw, 0, 0);
      g.obox(P(0, 0.07f, 0), {0.062f, 0.01f, 0.092f}, Color{0.93f, 0.88f, 0.78f}, Stucco, yaw, 0, 0);
      break;
    default:
      g.dome(P(-0.03f, 0.012f, 0), {0.07f, 0.03f, 0.06f}, Color{0.93f, 0.85f, 0.6f}, Stucco, 10, 3);
      g.tube(P(0.05f, 0.03f, -0.08f), P(0.05f, 0.03f, 0.08f), 0.017f, Color{0.48f, 0.28f, 0.15f}, Stucco, 6);
      break;
  }
}
inline void dallah(Geo& g, Vec3 p) {   // brass Arabic coffee pot
  g.lathe(p, {0, 1, 0}, {{0.001f, 0}, {0.06f, 0}, {0.065f, 0.03f}, {0.04f, 0.09f}, {0.03f, 0.13f}, {0.045f, 0.16f}, {0.03f, 0.19f}, {0.001f, 0.2f}}, kBrass, Metal, 10);
  g.beam(p + Vec3{0.04f, 0.09f, 0}, p + Vec3{0.1f, 0.17f, 0}, 0.014f, 0.014f, kBrass, Metal);
  g.cone(p + Vec3{-0.03f, 0.15f, 0}, p + Vec3{-0.1f, 0.185f, 0}, 0.011f, 0.005f, kBrass, Metal, 6);   // beak spout
}
inline void vase(Geo& g, Vec3 p) {   // bud vase with a single rose
  g.cone(p, p + Vec3{0, 0.12f, 0}, 0.025f, 0.012f, kGlassC, Glass, 6);
  g.tube(p + Vec3{0, 0.1f, 0}, p + Vec3{0.005f, 0.2f, 0}, 0.003f, kLeaf, Grass, 3);
  g.sphere(p + Vec3{0.005f, 0.215f, 0}, {0.018f, 0.02f, 0.018f}, Color{0.78f, 0.08f, 0.12f}, Cloth, 6, 3);
}
inline void bottle(Geo& g, Vec3 p) {
  g.lathe(p, {0, 1, 0}, {{0.001f, 0}, {0.035f, 0}, {0.035f, 0.17f}, {0.014f, 0.23f}, {0.014f, 0.27f}, {0.001f, 0.27f}}, Color{0.55f, 0.72f, 0.78f}, Glass, 8);
}
inline void breadBasket(Geo& g, Vec3 p) {
  g.lathe(p, {0, 1, 0}, {{0.001f, 0}, {0.07f, 0}, {0.1f, 0.06f}, {0.09f, 0.06f}, {0.001f, 0.01f}}, quays::detail::kRattanNat, Cloth, 10);
  g.sphere(p + Vec3{0.02f, 0.06f, 0}, {0.05f, 0.03f, 0.035f}, Color{0.78f, 0.6f, 0.36f}, Stucco, 6, 3);
}
inline void napkinFork(Geo& g, Vec3 p, float yaw) {
  g.obox(p + Vec3{0, 0.004f, 0}, {0.1f, 0.008f, 0.2f}, Color{0.93f, 0.92f, 0.88f}, Cloth, yaw, 0, 0);
  g.obox(p + rot({0.0f, 0.011f, 0.0f}, yaw), {0.016f, 0.004f, 0.18f}, kSteel, Metal, yaw, 0, 0);
}

// ------------------------------------------------------------------ chairs and tables
// bentwood cafe chair (steam bent beech, cane seat), seat centre at (0,0,0) facing -z
inline void bentwood(Geo& g, Vec3 o, float yaw, int lod) {
  geo_detail::Rot R(yaw, 0, 0);
  auto P = [&](float x, float y, float z) { return o + R({x, y, z}); };
  Color w{0.36f, 0.22f, 0.13f};
  if (lod > 0) { g.box(P(0, 0.44f, 0), {0.42f, 0.05f, 0.42f}, w, Wood, yaw); g.box(P(0, 0.21f, 0), {0.36f, 0.42f, 0.36f}, w * 0.8f, Wood, yaw);
    g.obox(P(0, 0.72f, 0.19f), {0.38f, 0.48f, 0.04f}, w, Wood, yaw, -0.1f, 0); return; }
  std::vector<Vec3> ring; for (int k = 0; k <= 14; k++) { float a = 2 * PI * k / 14; ring.push_back(P(0.21f * std::cos(a), 0.45f, 0.21f * std::sin(a))); }
  g.pipe(ring, 0.016f, w, Wood, 5);
  g.disc(P(0, 0.455f, 0), 0.2f, R({0, 1, 0}), Color{0.78f, 0.66f, 0.42f}, Cloth, 12);   // cane seat
  g.disc(P(0, 0.445f, 0), 0.2f, R({0, -1, 0}), Color{0.6f, 0.5f, 0.32f}, Cloth, 12);
  for (int k = 0; k < 4; k++) { float a = PI * 0.25f + PI * 0.5f * k; float sx = std::cos(a), sz = std::sin(a);
    g.tube(P(sx * 0.2f, -0.07f, sz * 0.2f + (sz > 0 ? 0.02f : 0)), P(sx * 0.15f, 0.44f, sz * 0.15f), 0.014f, w, Wood, 5); }
  std::vector<Vec3> hoop; for (int k = 0; k <= 10; k++) { float a = PI * k / 10; hoop.push_back(P(-0.17f * std::cos(a), 0.45f + 0.47f * std::sin(a) * 0.98f, 0.2f + 0.03f * std::sin(a))); }
  g.pipe(hoop, 0.016f, w, Wood, 5);
  std::vector<Vec3> in; for (int k = 0; k <= 8; k++) { float a = PI * k / 8; in.push_back(P(-0.1f * std::cos(a), 0.6f + 0.2f * std::sin(a), 0.21f)); }
  g.pipe(in, 0.011f, w, Wood, 4);
  std::vector<Vec3> lr; for (int k = 0; k <= 12; k++) { float a = 2 * PI * k / 12; lr.push_back(P(0.16f * std::cos(a), 0.17f, 0.16f * std::sin(a))); }
  g.pipe(lr, 0.009f, w, Wood, 4);
}
// rectangular teak table w x d, top at 0.75, four square legs
inline void teakTable(Geo& g, Vec3 o, float w, float d, float yaw, int lod) {
  geo_detail::Rot R(yaw, 0, 0);
  g.box(o + Vec3{0, 0.735f, 0}, {w, 0.035f, d}, kTeak, Wood, yaw);
  if (lod > 0) { g.box(o + Vec3{0, 0.33f, 0}, {w - 0.12f, 0.8f, d - 0.12f}, kTeak * 0.8f, Wood, yaw); return; }
  for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2)
    g.box(o + R({sx * (w * 0.5f - 0.06f), 0.33f, sz * (d * 0.5f - 0.06f)}), {0.05f, 0.82f, 0.05f}, kTeak * 0.85f, Wood, yaw);
  for (int sz = -1; sz <= 1; sz += 2) g.box(o + R({0, 0.66f, sz * (d * 0.5f - 0.06f)}), {w - 0.14f, 0.07f, 0.025f}, kTeak * 0.8f, Wood, yaw);
}
struct Seat { Vec3 p; float yaw; };   // chair seat centre (local to the set) and the way the sitter faces
// Set variants. Local x is the long axis (laid along the facade or walk). Seats are returned for diners.
//  0 Sammach two-top: teak 0.7, dark rattan chairs, grilled fish dinner       1 Sammach four-top: teak 1.3x0.75, natural rattan, mezze
//  2 Sammach two-top laid (plates, napkins, glasses, rose)                       3 coffee house: round marble, scroll iron chairs, cups and croissant
//  4 coffee house: marble with brass rim, natural rattan, karak, dallah, dates   5 coffee house three-top: marble, bentwood chairs, cake and water
//  6 coffee house four-top under a parasol: teak square, bentwood, mixed
constexpr int kSets = 7;
inline float setHalfLen(int v) { return v == 1 ? 1.1f : v == 6 ? 0.95f : v == 5 ? 0.85f : 0.88f; }
inline float setHalfDep(int v) { return v == 1 ? 0.78f : v == 6 ? 0.95f : v == 5 ? 0.75f : 0.45f; }
inline std::vector<Seat> seats(int v) {
  std::vector<Seat> s;
  auto add = [&](float x, float z, float faceYaw) { s.push_back({{x, 0, z}, faceYaw}); };
  if (v == 1) { for (int sx = -1; sx <= 1; sx += 2) { add(sx * 0.33f, -0.62f, PI); add(sx * 0.33f, 0.62f, 0); } }
  else if (v == 5) { for (int k = 0; k < 3; k++) { float a = -PI * 0.5f + 2 * PI * k / 3; add(0.6f * std::sin(a), -0.6f * std::cos(a), a + PI); } }
  else if (v == 6) { add(0, -0.68f, PI); add(0, 0.68f, 0); add(-0.68f, 0, PI * 0.5f); add(0.68f, 0, -PI * 0.5f); }
  else { add(-0.6f, 0, PI * 0.5f); add(0.6f, 0, -PI * 0.5f); }
  return s;
}
inline Mesh tableSet(int v, int lod) {
  using namespace quays::detail;
  Geo g; Vec3 o{0, 0, 0};
  const float h = 0.75f;
  std::vector<Seat> ss = seats(v);
  Color cush = v == 0 ? Color{0.80f, 0.76f, 0.66f} : v == 1 ? Color{0.30f, 0.36f, 0.26f} : v == 2 ? Color{0.80f, 0.76f, 0.66f} : v == 3 ? Color{0.45f, 0.08f, 0.11f} : Color{0.86f, 0.82f, 0.72f};
  if (v == 1) teakTable(g, o, 1.3f, 0.78f, 0, lod);
  else if (v == 6) teakTable(g, o, 0.85f, 0.85f, 0, lod);
  else if (v == 0 || v == 2) teakTable(g, o, 0.72f, 0.72f, 0, lod);
  else table(g, o, v == 4 ? 2 : 0, lod, false);
  for (auto& s : ss) {
    // chair: its back is away from the table; the sitter faces s.yaw, which is the chair's -z
    if (v == 5 || v == 6) bentwood(g, s.p, s.yaw, lod);
    else chair(g, s.p, s.yaw, v == 3 ? 0 : v == 0 || v == 2 ? 1 : 2, lod, cush);
  }
  if (lod > 0) return g.m;
  float top = v <= 2 || v == 6 ? h : 0.74f;
  auto place = [&](const Seat& s, float in) { return s.p * (1 - in) + Vec3{0, top, 0}; };   // a point between the chair and the centre
  switch (v) {
    case 0: for (size_t k = 0; k < ss.size(); k++) { Vec3 q = place(ss[k], 0.62f); plate(g, q, 0.13f); food(g, q, ss[k].yaw + 0.3f, 0);
              glassTumbler(g, q + rot({0.16f, 0, -0.1f}, ss[k].yaw + PI), Color{0.9f, 0.93f, 0.95f}, 0.7f); }
            bottle(g, {0.0f, top, 0.24f}); breadBasket(g, {0.02f, top, -0.22f}); break;
    case 1: for (size_t k = 0; k < ss.size(); k++) { Vec3 q = place(ss[k], 0.55f); q.z *= 0.75f; plate(g, q, 0.12f); food(g, q, 0.4f * k, k % 2 ? 1 : 4);
              glassTumbler(g, q + Vec3{0.14f * (k % 2 ? 1.f : -1.f), 0, 0}, k == 2 ? Color{0.95f, 0.55f, 0.1f} : Color{0.9f, 0.93f, 0.95f}, 0.6f); }
            plate(g, {0, top, 0}, 0.16f); food(g, {0, top, 0}, 0.2f, 1); bottle(g, {0.42f, top, 0.02f}); breadBasket(g, {-0.45f, top, 0}); break;
    case 2: for (size_t k = 0; k < ss.size(); k++) { Vec3 q = place(ss[k], 0.6f); plate(g, q, 0.14f); napkinFork(g, q + Vec3{0, 0.02f, 0}, ss[k].yaw);
              glassTumbler(g, q + rot({0.17f, 0, -0.12f}, ss[k].yaw + PI), {}, 0); }
            vase(g, {0, top, 0}); break;
    case 3: for (size_t k = 0; k < ss.size(); k++) { Vec3 q = place(ss[k], 0.6f); cupSaucer(g, q, kPorcelain); }
            plate(g, {0.02f, top, -0.1f}, 0.09f); food(g, {0.02f, top, -0.1f}, 0.7f, 2); glassTumbler(g, {-0.08f, top, 0.12f}, Color{0.9f, 0.93f, 0.95f}, 0.5f); break;
    case 4: for (size_t k = 0; k < ss.size(); k++) karakGlass(g, place(ss[k], 0.58f));
            dallah(g, {0.0f, top, 0.14f}); plate(g, {0.0f, top, -0.12f}, 0.08f);
            for (int k = 0; k < 5; k++) g.sphere(Vec3{0.025f * std::cos(k * 1.3f), top + 0.022f, -0.12f + 0.025f * std::sin(k * 1.3f)}, {0.014f, 0.01f, 0.022f}, Color{0.3f, 0.15f, 0.07f}, Stucco, 5, 3);
            break;
    case 5: for (size_t k = 0; k < ss.size(); k++) { Vec3 q = place(ss[k], 0.6f); if (k == 2) { plate(g, q, 0.09f); food(g, q, 0.3f, 3); } else cupSaucer(g, q, Color{0.12f, 0.24f, 0.2f}); }
            glassTumbler(g, {0.05f, top, 0.05f}, Color{0.9f, 0.93f, 0.95f}, 0.8f); glassTumbler(g, {-0.06f, top, 0.02f}, Color{0.9f, 0.93f, 0.95f}, 0.4f); break;
    default: for (size_t k = 0; k < ss.size(); k++) { Vec3 q = place(ss[k], 0.6f); if (k % 2) cupSaucer(g, q, kPorcelain); else glassTumbler(g, q, Color{0.55f, 0.75f, 0.3f}, 0.8f); }
            plate(g, {0, top, 0}, 0.12f); food(g, {0, top, 0}, 0.9f, 3); vase(g, {0.18f, top, 0.18f}); break;
  }
  return g.m;
}

// ------------------------------------------------------------------ planters, trees, boards, heaters
// 0 gilded lattice box with bougainvillea (v05-0037), 1.2 m along x; 1 teak trough with clipped box; 2 cream stone urn, topiary
inline Mesh planter(int v, int lod) {
  if (v == 1 || v == 2) return quays::detail::planter(v - 1, lod);
  Geo g;
  g.box({0, 0.3f, 0}, {1.2f, 0.6f, 0.5f}, kGilt * 0.7f, Metal);
  if (lod == 0) {
    g.box({0, 0.62f, 0}, {1.26f, 0.05f, 0.56f}, kGilt, Metal);
    g.box({0, 0.03f, 0}, {1.26f, 0.06f, 0.56f}, kGilt * 0.8f, Metal);
    for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 5; k++) {   // lattice panels: diamonds on both long faces
      float x = -0.48f + 0.24f * k; Vec3 c{x, 0.33f, s * 0.255f};
      g.quad(c + Vec3{-0.09f, 0, 0}, c + Vec3{0, -0.18f, 0}, c + Vec3{0.09f, 0, 0}, c + Vec3{0, 0.18f, 0}, kGilt * 1.1f, Metal);
      if (s < 0) { Vec3 a = c + Vec3{-0.09f, 0, 0}, b = c + Vec3{0, -0.18f, 0}, cc = c + Vec3{0.09f, 0, 0}, d = c + Vec3{0, 0.18f, 0}; g.quad(d, cc, b, a, kGilt * 1.1f, Metal); }
    }
  }
  int n = lod ? 3 : 7;
  for (int k = 0; k < n; k++) {   // foliage mounds and magenta bracts
    float x = -0.48f + 0.96f * k / (n - 1), y = 0.72f + 0.12f * hf(k * 7 + 3);
    g.sphere({x, y, 0.02f * (k % 2 ? 1 : -1)}, {0.24f, 0.2f + 0.06f * hf(k), 0.26f}, kLeaf * 1.1f, Grass, lod ? 6 : 8, lod ? 4 : 5);
    if (lod == 0) for (int j = 0; j < 3; j++) g.sphere({x + 0.12f * std::cos(k + j * 2.1f), y + 0.12f + 0.05f * j, 0.13f * std::sin(k * 1.7f + j * 2.1f)}, {0.11f, 0.07f, 0.11f}, kMagenta * (0.85f + 0.3f * hf(k * 11 + j)), Cloth, 6, 3);
    else g.sphere({x, y + 0.14f, 0}, {0.16f, 0.08f, 0.16f}, kMagenta, Cloth, 5, 3);
  }
  for (int k = 0; lod == 0 && k < 4; k++) {   // trailing stems over the edge
    float x = -0.45f + 0.3f * k; int s = k % 2 ? 1 : -1;
    g.pipe({{x, 0.64f, s * 0.22f}, {x + 0.05f, 0.6f, s * 0.31f}, {x + 0.08f, 0.42f, s * 0.33f}}, 0.012f, kLeaf, Grass, 3);
    g.sphere({x + 0.08f, 0.42f, s * 0.33f}, {0.06f, 0.05f, 0.04f}, kMagenta, Cloth, 5, 3);
  }
  return g.m;
}
// potted trees: 0 olive in a terracotta pot (2.3 m), 1 ficus standard ball in a square stone planter (2.0 m), 2 sago palm in an urn (1.4 m)
inline Mesh potTree(int v, int lod) {
  Geo g;
  if (v == 0) {
    g.lathe({0, 0, 0}, {0, 1, 0}, {{0.001f, 0}, {0.22f, 0}, {0.3f, 0.5f}, {0.33f, 0.55f}, {0.3f, 0.58f}, {0.001f, 0.56f}}, kTerracotta, Stucco, lod ? 8 : 14);
    g.cone({0, 0.5f, 0}, {0.05f, 1.15f, 0.02f}, 0.06f, 0.045f, kBark, Bark, 6);
    if (lod == 0) { g.cone({0.05f, 1.1f, 0.02f}, {0.25f, 1.6f, 0.08f}, 0.04f, 0.02f, kBark, Bark, 5); g.cone({0.04f, 1.1f, 0}, {-0.2f, 1.7f, -0.1f}, 0.04f, 0.02f, kBark, Bark, 5); }
    int n = lod ? 3 : 7;
    for (int k = 0; k < n; k++) { float a = k * 2.4f; g.sphere({0.25f * std::cos(a), 1.7f + 0.25f * hf(k + 40), 0.25f * std::sin(a)}, {0.36f, 0.28f, 0.36f}, kOlive * (0.9f + 0.2f * hf(k)), Grass, lod ? 6 : 8, lod ? 4 : 5); }
  } else if (v == 1) {
    g.box({0, 0.3f, 0}, {0.6f, 0.6f, 0.6f}, kStone, Stone);
    if (lod == 0) g.box({0, 0.62f, 0}, {0.66f, 0.05f, 0.66f}, kStone * 0.95f, Stone);
    g.tube({0, 0.6f, 0}, {0, 1.4f, 0}, 0.035f, kBark, Bark, 6);
    g.sphere({0, 1.6f, 0}, {0.42f, 0.4f, 0.42f}, kLeaf * 1.15f, Grass, lod ? 8 : 12, lod ? 5 : 8);
  } else {
    g.lathe({0, 0, 0}, {0, 1, 0}, {{0.001f, -0.03f}, {0.2f, -0.03f}, {0.15f, 0.1f}, {0.26f, 0.45f}, {0.29f, 0.5f}, {0.001f, 0.48f}}, kStone, Stone, lod ? 8 : 12);
    g.cone({0, 0.48f, 0}, {0, 0.65f, 0}, 0.1f, 0.08f, kBark, Bark, 6);
    int n = lod ? 6 : 14;
    for (int k = 0; k < n; k++) { float a = 2 * PI * k / n; Vec3 b{0, 0.64f, 0}, t{0.7f * std::cos(a), 1.05f + 0.15f * hf(k), 0.7f * std::sin(a)}, s{-std::sin(a), 0, std::cos(a)};
      Vec3 m = (b + t) * 0.5f + Vec3{0, 0.22f, 0};
      g.tri(b + s * 0.02f, m + s * 0.12f, m - s * 0.12f, kLeaf * 0.9f, Grass); g.tri(m - s * 0.12f, m + s * 0.12f, t, kLeaf, Grass); }
  }
  return g.m;
}
// menu boards: 0 A-frame chalkboard, faces -z (and +z); 1 brass and walnut lectern menu stand
inline Mesh menuBoard(int v) {
  Geo g;
  if (v == 0) {
    for (int s = -1; s <= 1; s += 2) {
      float lean = s * 0.2f;
      g.obox({0, 0.52f, s * 0.1f}, {0.62f, 1.0f, 0.03f}, kOak, Wood, 0, lean, 0);
      g.obox({0, 0.54f, s * 0.118f}, {0.52f, 0.82f, 0.012f}, kSlate, Paint, 0, lean, 0);
      for (int k = 0; k < 6; k++) {   // chalk lines of the day's menu
        float y = 0.82f - 0.11f * k, w = k == 0 ? 0.3f : 0.18f + 0.2f * hf(k * 5 + (s > 0)), off = (k == 0 ? 0 : -0.08f + 0.06f * hf(k));
        g.obox({off, y, s * (0.126f + (0.82f - y) * 0.2f)}, {w, k == 0 ? 0.03f : 0.016f, 0.004f}, kChalk, Paint, 0, lean, 0);
      }
    }
    g.box({0, 0.98f, 0}, {0.64f, 0.04f, 0.1f}, kOak * 0.8f, Wood);
  } else {
    g.cone({0, -0.03f, 0}, {0, 0.02f, 0}, 0.18f, 0.16f, kIron, Metal, 10);
    g.tube({0, 0.02f, 0}, {0, 1.05f, 0}, 0.018f, kBrass, Metal, 6);
    g.obox({0, 1.16f, 0.02f}, {0.36f, 0.48f, 0.025f}, Color{0.30f, 0.19f, 0.11f}, Wood, 0, -0.45f, 0);
    g.obox({0, 1.17f, -0.0f}, {0.3f, 0.4f, 0.006f}, Color{0.93f, 0.90f, 0.82f}, Paint, 0, -0.45f, 0);
  }
  return g.m;
}
// pyramid patio heater (v05-0240): stainless frame, glass flame tube, 2.25 m
inline Mesh heater(int lod) {
  Geo g;
  g.box({0, 0.06f, 0}, {0.5f, 0.12f, 0.5f}, kSteel, Metal);
  g.cone({0, 0.12f, 0}, {0, 0.75f, 0}, 0.3f, 0.12f, kSteel * 0.9f, Metal, 4);
  g.tube({0, 0.75f, 0}, {0, 2.05f, 0}, 0.07f, Color{0.9f, 0.55f, 0.25f}, Glass, lod ? 4 : 8);
  if (lod == 0) { g.tube({0, 0.8f, 0}, {0, 2.0f, 0}, 0.018f, Color{1.0f, 0.55f, 0.2f}, Lamp, 5);
    for (int k = 0; k < 4; k++) { float a = PI * 0.25f + PI * 0.5f * k; g.beam({0.15f * std::cos(a), 0.75f, 0.15f * std::sin(a)}, {0.15f * std::cos(a), 2.07f, 0.15f * std::sin(a)}, 0.02f, 0.02f, kSteel, Metal); } }
  g.cone({0, 2.05f, 0}, {0, 2.25f, 0}, 0.3f, 0.06f, kSteel, Metal, 4);
  return g.m;
}
// round market umbrella, 8 ribs, 2.9 m across, teak pole, granite base
inline Mesh marketUmbrella(Color c, int lod) {
  Geo g; const float R = 1.45f, eave = 2.25f, apex = 2.72f; const int n = 8;
  g.cone({0, -0.03f, 0}, {0, 0.08f, 0}, 0.28f, 0.26f, Color{0.35f, 0.34f, 0.33f}, Stone, lod ? 8 : 16);
  g.tube({0, 0.08f, 0}, {0, apex + 0.08f, 0}, 0.028f, kTeak, Wood, lod ? 4 : 8);
  for (int k = 0; k < n; k++) {
    float a0 = 2 * PI * k / n, a1 = 2 * PI * (k + 1) / n;
    Vec3 p0{R * std::cos(a0), eave, R * std::sin(a0)}, p1{R * std::cos(a1), eave, R * std::sin(a1)}, A{0, apex, 0};
    g.tri(A, p1, p0, c, Cloth); g.tri(A, p0, p1, c * 0.85f, Cloth);
    if (lod == 0) { g.quad(p0, p1, p1 - Vec3{0, 0.16f, 0}, p0 - Vec3{0, 0.16f, 0}, c * 0.92f, Cloth); g.quad(p1, p0, p0 - Vec3{0, 0.16f, 0}, p1 - Vec3{0, 0.16f, 0}, c * 0.8f, Cloth);
      g.beam({0, apex - 0.03f, 0}, p0 * 0.98f + Vec3{0, -0.03f, 0}, 0.018f, 0.018f, kTeak, Wood);
      g.beam({0, 1.75f, 0}, p0 * 0.5f + Vec3{0, apex * 0.5f - 0.1f, 0}, 0.014f, 0.014f, kTeak, Wood); }
  }
  g.sphere({0, apex + 0.1f, 0}, {0.05f, 0.06f, 0.05f}, kTeak, Wood, 6, 4);
  return g.m;
}

// ------------------------------------------------------------------ people at rest (static, own meshes)
// Seated diner: seat centre at the origin, facing -z, seat height 0.47. Outfit: 0 white thobe and ghutra, 1 cream thobe,
// 2 black abaya and shayla, 3 coral blouse and jeans (visitor), 4 navy polo and chinos, 5 white T-shirt and jeans.
// pose 0 forearms on the table, 1 one hand raising a cup.
constexpr int kDinerOutfits = 6;
inline Mesh diner(int outfit, int pose) {
  Geo g;
  const Color skins[3] = {{0.62f, 0.45f, 0.33f}, {0.80f, 0.62f, 0.50f}, {0.45f, 0.31f, 0.22f}};
  Color skin = skins[outfit == 3 ? 1 : outfit == 5 ? 1 : outfit == 4 ? 2 : 0];
  bool robe = outfit <= 2;
  Color top = outfit == 0 ? Color{0.95f, 0.95f, 0.94f} : outfit == 1 ? Color{0.90f, 0.86f, 0.76f} : outfit == 2 ? Color{0.03f, 0.03f, 0.035f}
            : outfit == 3 ? Color{0.93f, 0.48f, 0.45f} : outfit == 4 ? Color{0.07f, 0.1f, 0.19f} : Color{0.95f, 0.95f, 0.94f};
  Color legs = robe ? top : outfit == 4 ? Color{0.76f, 0.68f, 0.52f} : Color{0.24f, 0.33f, 0.50f};
  Color shoe = outfit == 2 ? Color{0.05f, 0.05f, 0.05f} : robe ? Color{0.35f, 0.24f, 0.16f} : outfit == 3 ? Color{0.9f, 0.88f, 0.85f} : Color{0.2f, 0.16f, 0.12f};
  const float hipY = 0.55f;
  // legs: thighs forward, shins down, feet on the ground
  for (int s = -1; s <= 1; s += 2) {
    Vec3 hip{s * 0.095f, hipY, 0.03f}, knee{s * 0.11f, hipY + 0.01f, -0.4f}, ankle{s * 0.12f, 0.09f, -0.45f};
    g.tube(hip, knee, robe ? 0.085f : 0.075f, legs, Cloth, 8);
    g.sphere(knee, {0.065f, 0.065f, 0.065f}, legs, Cloth, 8, 4);
    g.cone(knee, ankle, robe ? 0.07f : 0.058f, robe ? 0.08f : 0.045f, robe ? top : legs, Cloth, 8);
    if (!robe) g.tube(ankle, ankle + Vec3{0, -0.01f, 0}, 0.04f, skin, Stucco, 6);
    g.box(ankle + Vec3{0, -0.055f, -0.06f}, {0.095f, 0.07f, 0.25f}, shoe, Paint);
  }
  if (robe) {   // drape between the knees and the hem
    g.quad({-0.17f, hipY + 0.02f, -0.38f}, {0.17f, hipY + 0.02f, -0.38f}, {0.19f, 0.1f, -0.44f}, {-0.19f, 0.1f, -0.44f}, top * 0.95f, Cloth);
    g.quad({0.17f, hipY + 0.02f, -0.38f}, {-0.17f, hipY + 0.02f, -0.38f}, {-0.19f, 0.1f, -0.44f}, {0.19f, 0.1f, -0.44f}, top * 0.9f, Cloth);
    g.box({0, hipY + 0.02f, -0.18f}, {0.36f, 0.14f, 0.42f}, top, Cloth);
  }
  // pelvis and torso, a little forward
  g.sphere({0, hipY + 0.04f, 0.04f}, {0.17f, 0.1f, 0.13f}, robe ? top : legs, Cloth, 10, 5);
  Vec3 chest{0, hipY + 0.36f, 0.02f};
  g.lathe({0, hipY + 0.02f, 0.05f}, unit(Vec3{0, 1, -0.08f}), {{0.001f, 0}, {0.16f, 0}, {0.15f, 0.18f}, {0.18f, 0.36f}, {0.17f, 0.44f}, {0.07f, 0.5f}, {0.001f, 0.5f}}, top, Cloth, 12);
  g.tube(chest + Vec3{0, 0.14f, 0}, chest + Vec3{0, 0.24f, 0}, 0.05f, outfit == 2 ? top : skin, Stucco, 8);
  Vec3 head = chest + Vec3{0, 0.33f, -0.01f};
  g.sphere(head, {0.088f, 0.11f, 0.1f}, skin, Stucco, 12, 8);
  if (outfit <= 1) {   // ghutra over the head and shoulders, black agal
    g.dome(head + Vec3{0, 0.01f, 0.005f}, {0.105f, 0.12f, 0.115f}, Color{0.97f, 0.97f, 0.96f}, Cloth, 12, 5, true);
    g.cone(head + Vec3{0, 0.02f, 0.03f}, head + Vec3{0, -0.24f, 0.07f}, 0.11f, 0.2f, Color{0.97f, 0.97f, 0.96f}, Cloth, 10);
    g.torus(head + Vec3{0, 0.085f, 0.005f}, {0, 1, 0}, 0.098f, 0.012f, Color{0.03f, 0.03f, 0.03f}, Cloth, 14, 4);
  } else if (outfit == 2) {   // shayla framing the face
    g.dome(head + Vec3{0, 0.0f, 0.02f}, {0.105f, 0.13f, 0.11f}, top, Cloth, 12, 5, true);
    g.cone(head + Vec3{0, -0.02f, 0.03f}, head + Vec3{0, -0.26f, 0.05f}, 0.1f, 0.2f, top, Cloth, 10);
  } else if (outfit == 3) {   // long dark hair
    g.dome(head + Vec3{0, 0.015f, 0.012f}, {0.096f, 0.11f, 0.105f}, Color{0.14f, 0.08f, 0.05f}, Cloth, 12, 5, true);
    g.cone(head + Vec3{0, 0.0f, 0.05f}, head + Vec3{0, -0.28f, 0.08f}, 0.08f, 0.1f, Color{0.14f, 0.08f, 0.05f}, Cloth, 8);
  } else {
    g.dome(head + Vec3{0, 0.03f, 0.008f}, {0.092f, 0.09f, 0.1f}, outfit == 4 ? Color{0.08f, 0.06f, 0.05f} : Color{0.42f, 0.3f, 0.18f}, Cloth, 12, 4, true);
  }
  // arms: upper arm down and slightly forward, forearms onto the table (top 0.75, edge 0.24 ahead of the seat centre)
  for (int s = -1; s <= 1; s += 2) {
    Vec3 sh{s * 0.19f, chest.y + 0.11f, 0.02f}, el{s * 0.21f, chest.y - 0.15f, -0.12f};
    Vec3 wr = (pose == 1 && s > 0) ? Vec3{0.1f, chest.y + 0.08f, -0.2f} : Vec3{s * 0.1f, 0.79f, -0.36f};
    Color sleeve = (outfit == 3 || outfit == 5 || outfit == 4) ? skin : top;
    Color upper = top;
    Vec3 mid = sh + (el - sh) * (outfit >= 4 ? 0.45f : 1.0f);
    g.tube(sh, mid, 0.05f, upper, Cloth, 6);
    if (outfit >= 4) g.tube(mid, el, 0.042f, skin, Stucco, 6);
    g.sphere(el, {0.045f, 0.045f, 0.045f}, outfit >= 4 ? skin : upper, Cloth, 6, 4);
    g.cone(el, wr, 0.042f, 0.034f, robe ? top : sleeve, Cloth, 6);
    g.sphere(wr + unit(wr - el) * 0.05f, {0.04f, 0.028f, 0.05f}, skin, Stucco, 6, 4);
    if (pose == 1 && s > 0) { Vec3 c = wr + unit(wr - el) * 0.06f + Vec3{0, 0.02f, 0}; g.cone(c, c + Vec3{0, 0.07f, 0}, 0.032f, 0.04f, kPorcelain, Stone, 8); }
  }
  return g.m;
}
// standing waiter: white shirt, black waistcoat, long black apron, tray in the left hand. Faces -z, soles at 0.
inline Mesh waiter() {
  Geo g;
  Color white{0.95f, 0.95f, 0.94f}, black{0.05f, 0.05f, 0.06f}, skin{0.55f, 0.40f, 0.30f};
  for (int s = -1; s <= 1; s += 2) { g.cone({s * 0.1f, 0.06f, 0}, {s * 0.1f, 0.92f, 0}, 0.06f, 0.08f, black, Cloth, 8); g.box({s * 0.1f, 0.035f, -0.05f}, {0.1f, 0.07f, 0.27f}, black, Paint); }
  g.cone({0, 0.4f, -0.02f}, {0, 1.0f, -0.02f}, 0.25f, 0.19f, black * 1.5f, Cloth, 10);   // apron
  g.lathe({0, 0.9f, 0}, {0, 1, 0}, {{0.001f, 0}, {0.17f, 0}, {0.16f, 0.2f}, {0.19f, 0.42f}, {0.17f, 0.5f}, {0.06f, 0.56f}, {0.001f, 0.56f}}, white, Cloth, 12);
  g.lathe({0, 0.98f, 0}, {0, 1, 0}, {{0.001f, 0}, {0.172f, 0}, {0.165f, 0.14f}, {0.188f, 0.34f}, {0.001f, 0.34f}}, black, Cloth, 12);
  g.tube({0, 1.44f, 0}, {0, 1.54f, 0}, 0.05f, skin, Stucco, 8);
  g.sphere({0, 1.64f, 0}, {0.088f, 0.11f, 0.1f}, skin, Stucco, 12, 8);
  g.dome({0, 1.67f, 0.01f}, {0.092f, 0.085f, 0.1f}, Color{0.06f, 0.05f, 0.05f}, Cloth, 12, 4, true);
  g.tube({0.19f, 1.4f, 0}, {0.21f, 0.98f, 0.04f}, 0.045f, white, Cloth, 6);  g.sphere({0.21f, 0.93f, 0.04f}, {0.04f, 0.05f, 0.03f}, skin, Stucco, 6, 4);
  g.tube({-0.19f, 1.4f, 0}, {-0.22f, 1.14f, 0.02f}, 0.045f, white, Cloth, 6); g.tube({-0.22f, 1.14f, 0.02f}, {-0.24f, 1.24f, -0.24f}, 0.04f, white, Cloth, 6);
  Vec3 tray{-0.26f, 1.28f, -0.32f};
  g.cone(tray, tray + Vec3{0, 0.012f, 0}, 0.19f, 0.19f, kSteel, Metal, 14);
  cupSaucer(g, tray + Vec3{0.05f, 0.012f, 0.03f}, kPorcelain); glassTumbler(g, tray + Vec3{-0.07f, 0.012f, -0.04f}, Color{0.95f, 0.55f, 0.1f}, 0.8f);
  return g.m;
}
}  // namespace detail

inline std::vector<Item>& itemsRef() { static std::vector<Item> v; return v; }
inline std::vector<Disc>& discsRef() { static std::vector<Disc> v; return v; }
inline std::vector<Path>& pathsRef() { static std::vector<Path> v; return v; }
inline std::vector<Walker>& walkersRef() { static std::vector<Walker> v; return v; }
inline std::vector<Stander>& standersRef() { static std::vector<Stander> v; return v; }
inline const std::vector<Item>& items() { return itemsRef(); }
inline const std::vector<Disc>& discs() { return discsRef(); }
inline const std::vector<Path>& paths() { return pathsRef(); }
inline const std::vector<Walker>& walkers() { return walkersRef(); }
inline const std::vector<Stander>& standers() { return standersRef(); }
// True when (x,z) is within margin metres of terrace furniture (parasol canopies excluded). Cheap bounding test first.
inline bool blocked(float x, float z, float margin = 0.25f) {
  if (x < 80 || x > 125 || z < 190 || z > 262) return false;
  for (const Disc& d : discsRef()) if (std::hypot(d.x - x, d.z - z) < d.r + margin) return true;
  return false;
}
// The three film tracks of the restaurant walk (townA, townB, townC eye paths); furniture keeps out of their way.
inline const std::vector<std::pair<Vec3, Vec3>>& cameraTracks() {
  static const std::vector<std::pair<Vec3, Vec3>> t = {{{86.1f, 1.67f, 210}, {87.4f, 1.71f, 222}}, {{85.3f, 1.9f, 209}, {87.9f, 2.21f, 222}},
                                                       {{88.44f, 1.95f, 255}, {88.17f, 1.82f, 251}}, {{88.17f, 1.82f, 251}, {87.8f, 1.65f, 246}}};
  return t;
}
inline float segDist(Vec3 p, Vec3 a, Vec3 b) {
  float dx = b.x - a.x, dz = b.z - a.z, L2 = dx * dx + dz * dz;
  float t = L2 > 1e-9f ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / L2, 0.f, 1.f) : 0.f;
  return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t);
}
inline float polyDist(Vec3 p, const std::vector<Vec3>& pts) {
  float best = 1e9f; for (size_t i = 1; i < pts.size(); i++) best = std::min(best, segDist(p, pts[i - 1], pts[i])); return best;
}

inline Stats build(Scene& sc, const MapData& map, const RoadFootprint& fp) {
  using namespace detail;
  Stats st;
  auto& items = itemsRef(); auto& discs = discsRef(); items.clear(); discs.clear(); pathsRef().clear(); walkersRef().clear(); standersRef().clear();
  const size_t m0 = sc.meshes.size(), o0 = sc.objects.size();
  const Way *sammach = nullptr, *tgi = nullptr;
  quays::detail::Rings land, inland, buildings;
  for (const Way& w : map.ways) {
    std::string k = w.get("pearl");
    if (!w.closed) continue;
    if (k == "land") land.add(w.pts);
    else if (k == "water") inland.add(w.pts);
    else if (k == "building" || k == "buildingpart") {
      buildings.add(w.pts);
      if (w.id == 771591886) sammach = &w;
      if (w.id == 771591887) tgi = &w;
    }
  }
  if (!sammach || !tgi) { st.notes.push_back("Sammach or the former TGI Friday's footprint missing from the map"); return st; }
  auto water = [&](float x, float z) { return !land.contains(x, z) || inland.contains(x, z); };

  // ---- obstacles: low parts of earlier static instances nearby (Districts bays, Landscape trunks and lamps), as local boxes
  struct LowBox { bool ok = false; float x0, x1, z0, z1, top; };
  struct Obs { Instance in; LowBox b; };
  std::unordered_map<uint32_t, LowBox> low; std::vector<Obs> obs;
  for (const Instance& in : sc.objects) {
    if (in.p.x < 70 || in.p.x > 140 || in.p.z < 180 || in.p.z > 275 || in.nearD > 60 || in.p.y > 1.5f) continue;
    auto it = low.find(in.mesh);
    if (it == low.end()) {
      LowBox b; b.x0 = b.z0 = 1e9f; b.x1 = b.z1 = b.top = -1e9f;
      const Mesh& m = sc.meshes[in.mesh];
      if (m.v.size() < 60000) for (const Vertex& v : m.v) { b.top = std::max(b.top, v.p.y); if (v.p.y < 2.2f) { b.x0 = std::min(b.x0, v.p.x); b.x1 = std::max(b.x1, v.p.x); b.z0 = std::min(b.z0, v.p.z); b.z1 = std::max(b.z1, v.p.z); b.ok = true; } }
      if (b.ok && (b.x1 - b.x0 > 12 || b.z1 - b.z0 > 12)) b.ok = false;
      it = low.emplace(in.mesh, b).first;
    }
    if (it->second.ok) obs.push_back({in, it->second});
  }
  auto obstacleGap = [&](Vec3 p, float tallExtra) {
    float best = 1e9f;
    for (const Obs& o : obs) {
      Vec3 d = p - o.in.p; if (std::fabs(d.x) > 14 || std::fabs(d.z) > 14) continue;
      float c = std::cos(o.in.yaw), s = std::sin(o.in.yaw);
      float lx = (d.x * c + d.z * s) / std::max(1e-3f, o.in.scale.x), lz = (-d.x * s + d.z * c) / std::max(1e-3f, o.in.scale.z);
      float dx = std::max({o.b.x0 - lx, 0.f, lx - o.b.x1}), dz = std::max({o.b.z0 - lz, 0.f, lz - o.b.z1});
      float g = std::hypot(dx, dz) * std::min(o.in.scale.x, o.in.scale.z);
      if (o.b.top * o.in.scale.y > 3.f) g -= tallExtra;
      best = std::min(best, g);
    }
    return best;
  };

  // ---- frontages measured on the footprints: the edge nearest a probe point, with its outward normal
  struct Front { Vec3 a, b, t, n; float L; };
  auto front = [&](const Way& w, Vec3 probe) {
    Front f{}; float best = 1e9f;
    for (size_t i = 0; i < w.pts.size(); i++) {
      Vec3 a = w.pts[i], b = w.pts[(i + 1) % w.pts.size()]; float d = segDist(probe, a, b);
      if (d < best) { best = d; f.a = a; f.b = b; }
    }
    Vec3 d{f.b.x - f.a.x, 0, f.b.z - f.a.z}; f.L = length(d); f.t = d / f.L; f.n = {-f.t.z, 0, f.t.x};
    Vec3 mid = (f.a + f.b) * 0.5f;
    if (quays::detail::Rings::inRing(w.pts, mid.x + f.n.x * 0.5f, mid.z + f.n.z * 0.5f)) f.n = -f.n;
    f.a.y = f.b.y = 0;
    return f;
  };
  const Front fS = front(*sammach, {98, 0, 242}), fW = front(*tgi, {96.5f, 0, 220}), fN = front(*tgi, {103, 0, 214});
  auto at = [](const Front& f, float s, float off) { Vec3 p = f.a + f.t * s + f.n * off; p.y = 0; return p; };

  // ---- walker routes: the clear walk 3.9 m off the shopfronts, and the north plaza along the mapped footway
  const float kLane = 3.9f;
  Path lane;
  lane.pts = {{93.4f, 0, 201.8f}, at(fW, 0.6f, kLane), at(fW, fW.L, kLane), at(fS, 0, kLane), at(fS, fS.L * 0.55f, kLane), at(fS, fS.L - 0.4f, kLane)};
  Path plaza; plaza.pts = {{92.4f, 0, 200.2f}, {103.f, 0, 201.9f}, {116.5f, 0, 204.1f}};
  for (Path* p : {&lane, &plaza}) for (auto& q : p->pts) q.y = kWalkY;
  pathsRef() = {lane, plaza};

  // ---- placement test: dry, off buildings, roads and pavements, clear of earlier layers, the walks and the cameras
  auto discsOf = [&](Vec3 p, float yaw, float hl, float hd) {   // capsule along local x as discs of radius hd
    std::vector<Disc> out; float span = std::max(0.f, hl - hd); int n = span > 0.05f ? 1 + int(std::ceil(span / (hd * 0.8f))) : 1;
    Vec3 ax = rot({1, 0, 0}, yaw);
    for (int k = 0; k < n; k++) { float u = n == 1 ? 0 : -span + 2 * span * k / (n - 1); out.push_back({p.x + ax.x * u, p.z + ax.z * u, hd}); }
    return out;
  };
  auto clear = [&](const std::vector<Disc>& ds, float tallExtra, float laneGap) {
    for (const Disc& d : ds) {
      Vec3 p{d.x, 0, d.z};
      for (int k = 0; k <= 8; k++) {
        float a = 2 * PI * k / 8, rr = k == 8 ? 0 : d.r + 0.3f; float x = p.x + rr * std::cos(a), z = p.z + rr * std::sin(a);
        if (water(x, z) || buildings.contains(x, z)) return false;
      }
      if (buildings.edgeDist(p.x, p.z, 2) < d.r + 0.25f) return false;
      if (fp.onPaved(p.x, p.z, d.r + 0.3f) || fp.onCarriageway(p.x, p.z, 0.f)) return false;
      if (obstacleGap(p, tallExtra) < d.r + 0.15f) return false;
      for (const Path& w : pathsRef()) if (polyDist(p, w.pts) < d.r + laneGap) return false;
      for (auto& [a, b] : cameraTracks()) if (segDist(p, a, b) < d.r + 1.6f) return false;
      for (const Disc& o : discs) if (std::hypot(o.x - p.x, o.z - p.z) < o.r + d.r + 0.08f) return false;
    }
    return true;
  };

  // ---- templates
  uint32_t mSet[kSets][2], mPl[3][2], mTree[3][2], mMenu[2], mHeat[2], mUmb[2][2], mPar[2][2], mDiner[kDinerOutfits][2], mWaiter;
  for (int v = 0; v < kSets; v++) for (int l = 0; l < 2; l++) mSet[v][l] = sc.add(tableSet(v, l));
  for (int v = 0; v < 3; v++) for (int l = 0; l < 2; l++) { mPl[v][l] = sc.add(planter(v, l)); mTree[v][l] = sc.add(potTree(v, l)); }
  for (int v = 0; v < 2; v++) mMenu[v] = sc.add(menuBoard(v));
  for (int l = 0; l < 2; l++) mHeat[l] = sc.add(heater(l));
  for (int l = 0; l < 2; l++) { mUmb[0][l] = sc.add(marketUmbrella({0.93f, 0.88f, 0.72f}, l)); mUmb[1][l] = sc.add(marketUmbrella({0.94f, 0.93f, 0.89f}, l));
    mPar[0][l] = sc.add(quays::detail::parasol(quays::detail::canvas(4), 1.5f, 2.75f, l, false)); mPar[1][l] = sc.add(quays::detail::parasol({0.93f, 0.92f, 0.88f}, 1.5f, 2.75f, l, false)); }
  for (int o = 0; o < kDinerOutfits; o++) for (int p = 0; p < 2; p++) mDiner[o][p] = sc.add(diner(o, p));
  mWaiter = sc.add(waiter());
  auto put = [&](uint32_t mesh, Vec3 p, float yaw, float n, float f) { sc.objects.push_back(Instance{mesh, p, yaw, {1, 1, 1}, {1, 1, 1}, n, f}); };
  auto put2 = [&](const uint32_t m[2], Vec3 p, float yaw, float farD) { put(m[0], p, yaw, 0, kNear); put(m[1], p, yaw, kNear, farD); };

  int venue = -1; uint32_t seed = 0;
  // a table set: occupied seats get a diner facing the table (about half the seats, never every chair)
  auto addSet = [&](int v, Vec3 p, float yaw, float laneGap, float occupancy) {
    p.y = kGround;
    auto ds = discsOf(p, yaw, setHalfLen(v), setHalfDep(v));
    if (!clear(ds, 0, laneGap)) { st.rejected++; return false; }
    put2(mSet[v], p, yaw, kMidFar);
    discs.insert(discs.end(), ds.begin(), ds.end());
    items.push_back({Kind::Set, p, yaw, std::max(setHalfLen(v), setHalfDep(v)), venue, v}); st.sets++;
    auto ss = seats(v); st.seats += ss.size();
    for (size_t k = 0; k < ss.size(); k++) {
      if (hf(++seed * 131 + 7) > occupancy) continue;
      int outfit = int(hf(seed * 17 + 3) * kDinerOutfits) % kDinerOutfits, pose = hf(seed * 29 + 5) < 0.3f ? 1 : 0;
      Vec3 q = p + rot(ss[k].p, yaw);
      put(mDiner[outfit][pose], q, yaw + ss[k].yaw, 0, kDinerFar);
      items.push_back({Kind::Diner, q, yaw + ss[k].yaw, 0.3f, venue, outfit}); st.diners++;
    }
    return true;
  };
  auto addSmall = [&](Kind kind, const uint32_t* m, bool twoLod, Vec3 p, float yaw, float hl, float hd, float laneGap, float farD, int variant = 0) {
    p.y = kGround;
    auto ds = discsOf(p, yaw, hl, hd);
    if (!clear(ds, 0, laneGap)) { st.rejected++; return false; }
    if (twoLod) put2(m, p, yaw, farD); else put(m[0], p, yaw, 0, farD);
    discs.insert(discs.end(), ds.begin(), ds.end());
    items.push_back({kind, p, yaw, std::max(hl, hd), venue, variant});
    return true;
  };
  auto addCanopy = [&](Kind kind, const uint32_t m[2], Vec3 p, float yaw, float canopyR, float facadeGap) {   // parasols: pole on the ground, canopy overhead
    p.y = kGround;
    if (buildings.edgeDist(p.x, p.z, facadeGap + canopyR) < facadeGap + canopyR * 0.7f || obstacleGap(p, 2.4f) < canopyR * 0.6f) { st.rejected++; return false; }
    for (auto& [a, b] : cameraTracks()) if (segDist(p, a, b) < canopyR + 4.f) { st.rejected++; return false; }
    put2(m, p, yaw, 480);
    items.push_back({kind, p, yaw, canopyR, venue, 0}); st.parasols++;
    return true;
  };
  auto axisYaw = [](Vec3 d) { return std::atan2(d.z, d.x); };   // instance yaw that lays local x along d
  const float aS = axisYaw(fS.t), aW = axisYaw(fW.t), aN = axisYaw(fN.t);
  const float hS = yawOf(fS.n);   // heading out into the walk
  uint32_t mHost[2] = {sc.add(quays::detail::hostStand(0)), sc.add(quays::detail::hostStand(1))};
  const float kLaneGap = 1.25f;
  // a facade row slot: nearest offset (1.2 .. 2.4 m) where the set clears the bay plinths and keeps the walk
  auto rowSet = [&](const Front& f, float s, float axis, int v, float occ) {
    for (float off = 1.2f; off <= 2.41f; off += 0.3f) if (clear(discsOf(at(f, s, off), axis, setHalfLen(v), setHalfDep(v)), 0, kLaneGap)) return addSet(v, at(f, s, off), axis, kLaneGap, occ);
    st.rejected++; return false;
  };
  auto small = [&](Kind kind, const uint32_t* m, bool two, const Front& f, float s, float off, float yaw, float hl, float hd, float farD, int variant, float laneGap = 1.25f) {
    for (float o = off; o <= off + 0.61f; o += 0.3f) if (clear(discsOf(at(f, s, o), yaw, hl, hd), 0, laneGap)) return addSmall(kind, m, two, at(f, s, o), yaw, hl, hd, laneGap, farD, variant);
    st.rejected++; return false;
  };

  // ================= Sammach (seafood): teak and rattan two-tops under the awnings, host stand at the door, and a terrace
  // island across the walk with four-tops, pyramid heaters and gilded bougainvillea boxes (v05-0240, v05-0559, v05-0037)
  venue = 0; st.venues++;
  {
    const float door = fS.L * 0.5f;
    int k = 0;
    for (float s = 1.4f; s <= door - 1.9f; s += 2.3f, k++) rowSet(fS, s, aS, k % 3 == 1 ? 2 : 0, 0.5f);
    for (float s = door + 1.9f; s <= fS.L - 1.0f; s += 2.3f, k++) rowSet(fS, s, aS, k % 3 == 1 ? 2 : 0, 0.5f);
    small(Kind::Host, mHost, true, fS, door - 0.7f, 1.3f, hS, 0.3f, 0.3f, kSmallFar, 0);
    if (small(Kind::Waiter, &mWaiter, false, fS, door + 0.05f, 1.3f, hS + 0.5f, 0.25f, 0.25f, kDinerFar, 0)) st.waiters++;
    if (small(Kind::Menu, &mMenu[1], false, fS, door + 0.85f, 1.3f, hS, 0.2f, 0.2f, kSmallFar, 1)) st.menus++;
    if (small(Kind::PotTree, mTree[0], true, fS, 0.35f, 1.3f, 0, 0.33f, 0.33f, kMidFar, 0)) st.potTrees++;
    if (small(Kind::PotTree, mTree[0], true, fS, fS.L - 0.3f, 1.3f, 1.1f, 0.33f, 0.33f, kMidFar, 0)) st.potTrees++;
    // island between the walk and the kerb, south of the plaza tree (no parasols: the townC camera looks across it)
    int n = 0; float s0 = 1e9f, s1 = -1e9f;
    for (float s = 11.0f; s <= fS.L - 2.5f; s += 2.6f, n++) {
      int v = n % 2 ? 0 : 1;
      if (addSet(v, at(fS, s, 6.3f), aS, kLaneGap, 0.55f)) { s0 = std::min(s0, s); s1 = std::max(s1, s); }
    }
    if (s1 > s0) {
      for (float s = s0 + 1.3f; s < s1; s += 5.2f) if (small(Kind::Heater, mHeat, true, fS, s, 7.5f, 0, 0.27f, 0.27f, kMidFar, 0, 0.9f)) st.heaters++;
      if (small(Kind::Planter, mPl[0], true, fS, s0 - 1.75f, 6.3f, axisYaw(fS.n), 0.62f, 0.3f, kMidFar, 0, 0.9f)) st.planters++;
      if (small(Kind::Planter, mPl[0], true, fS, s1 + 1.75f, 6.3f, axisYaw(fS.n), 0.62f, 0.3f, kMidFar, 0, 0.9f)) st.planters++;
      if (small(Kind::Menu, &mMenu[0], false, fS, s0 - 1.75f, 5.4f, aS, 0.32f, 0.18f, kSmallFar, 0, 1.0f)) st.menus++;
    }
  }
  // ================= coffee house in the former TGI Friday's unit: marble bistro tables on the west face, and a parasol
  // terrace on the north plaza with four-tops, bougainvillea boxes and heaters
  venue = 1; st.venues++;
  {
    int k = 0;
    for (float s = 1.4f; s <= fW.L - 0.9f; s += 2.2f, k++) rowSet(fW, s, aW, k % 2 ? 4 : 3, 0.45f);
    if (small(Kind::PotTree, mTree[1], true, fW, fW.L - 0.35f, 1.2f, 0, 0.33f, 0.33f, kMidFar, 1)) st.potTrees++;
    k = 0;
    for (float s = 1.5f; s <= fN.L - 1.0f; s += 2.25f, k++) rowSet(fN, s, aN, k % 3 == 2 ? 5 : k % 2 ? 3 : 4, 0.45f);
    if (small(Kind::PotTree, mTree[2], true, fN, 0.35f, 1.2f, 0, 0.3f, 0.3f, kMidFar, 2)) st.potTrees++;
    if (small(Kind::PotTree, mTree[2], true, fN, fN.L + 0.2f, 1.2f, 0.7f, 0.3f, 0.3f, kMidFar, 2)) st.potTrees++;
    int n = 0;
    for (float s = 2.6f; s <= fN.L - 2.0f; s += 3.8f, n++) {
      Vec3 c = at(fN, s, 5.4f);
      if (addSet(6, c, aN + 0.2f * (n % 2), 1.0f, 0.5f)) {   // square ecru, round cream market umbrella, square white
        if (n % 3 == 1) addCanopy(Kind::Parasol, mUmb[0], c, aN, 1.45f, 3.3f); else addCanopy(Kind::Parasol, mPar[n % 3 ? 1 : 0], c, aN, 2.1f, 3.3f);
      }
    }
    for (float s = 4.5f; s <= fN.L - 3.0f; s += 3.8f) if (small(Kind::Planter, mPl[0], true, fN, s, 7.5f, aN, 0.62f, 0.3f, kMidFar, 0, 1.0f)) st.planters++;
    if (small(Kind::Heater, mHeat, true, fN, 0.8f, 5.4f, 0, 0.27f, 0.27f, kMidFar, 0, 1.0f)) st.heaters++;
    if (small(Kind::Heater, mHeat, true, fN, fN.L - 0.6f, 5.4f, 0, 0.27f, 0.27f, kMidFar, 0, 1.0f)) st.heaters++;
    if (small(Kind::Menu, &mMenu[0], false, fN, fN.L - 0.4f, 3.4f, axisYaw(fN.n), 0.32f, 0.18f, kSmallFar, 0, 1.0f)) st.menus++;
    if (small(Kind::Planter, mPl[2], true, fW, 0.0f, 1.2f, 0, 0.34f, 0.34f, kMidFar, 2)) st.planters++;
  }

  // ---- people on foot: couples and singles, locals and visitors, on the clear walk and the north plaza footway
  auto walker = [&](int path, int outfit, float v, float t0, float lat, bool mirror, float pa, float pb, float scale) {
    Walker w; w.path = path; w.outfit = outfit; w.v = v; w.t0 = t0; w.lat = lat; w.mirror = mirror; w.pa = pa; w.pb = pb; w.scale = scale;
    walkersRef().push_back(w);
  };
  walker(0, 0, 1.05f, 0, 0.3f, false, 6, 8, 1.03f);  walker(0, 2, 1.05f, 0, 0.92f, false, 6, 8, 0.95f);    // Qatari couple, thobe and abaya
  walker(0, 3, 1.2f, 31, 0.35f, true, 4, 5, 1.0f);   walker(0, 4, 1.2f, 31, 0.92f, true, 4, 5, 1.04f);    // visitors, T-shirt and polo
  walker(0, 1, 1.32f, 57, 0.5f, false, 3, 9, 0.98f);                                                        // a resident in a cream thobe
  walker(1, 3, 1.12f, 12, 0.3f, false, 5, 5, 0.97f); walker(1, 4, 1.12f, 12, 0.9f, false, 5, 5, 1.02f);    // visitors on the north plaza
  walker(1, 2, 1.08f, 40, 0.5f, true, 7, 4, 0.96f);
  st.walkers = walkersRef().size();
  // two residents chatting by the north plaza terrace, clear of both walks
  for (auto [x, z, yaw, o] : std::initializer_list<std::tuple<float, float, float, int>>{{96.2f, 205.9f, 1.9f, 0}, {97.1f, 205.6f, -1.25f, 1}}) {
    Vec3 p{x, kWalkY, z}; bool ok = !blocked(x, z, 0.5f) && !buildings.contains(x, z) && !fp.onCarriageway(x, z, 0);
    for (auto& w : pathsRef()) ok = ok && polyDist(p, w.pts) > 1.4f;
    if (ok) { standersRef().push_back({p, yaw, o, o == 0, 1.0f}); st.standers++; } else st.rejected++;
  }

  st.meshes = sc.meshes.size() - m0; st.instances = sc.objects.size() - o0;
  for (size_t i = m0; i < sc.meshes.size(); i++) { st.vertices += sc.meshes[i].v.size(); st.triangles += sc.meshes[i].i.size() / 3;
    st.bytes += sc.meshes[i].v.size() * sizeof(Vertex) + sc.meshes[i].i.size() * 4; }
  if (st.sets < 12) st.notes.push_back("only " + std::to_string(st.sets) + " table sets fitted on the restaurant walk");
  return st;
}
}  // namespace pearl::medina
