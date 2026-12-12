#pragma once
// QuayGuests: seated morning guests at the Qanat canal-front terraces (docs/QuayGuests.md). Portable C++20, header only.
// Included at the end of src/Quays.hpp. quays::build seats them on the table sets it has just placed (same chairs, same
// footprints, so the pedestrian sweep and the clear walks are untouched); streetlife's animateStreetLife calls
// quays::guests::animate for the near, gesturing upper bodies. Lower bodies, tableware and the far bands are static.
#include "Quays.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace pearl::quays::guests {

// LOD bands, metres from the camera. Upper bodies move below kDyn (dynamic parts) and stand still in their rest pose from kDyn
// (static copy, identical geometry, gestures fade out over the last 10 m so the swap is invisible). Detailed lower bodies and
// rest uppers to kMid, a coarser whole figure from kMid to kFar, tableware to kWareFar.
constexpr float kDyn = 30, kMid = 44, kFar = 170, kWareFar = 50;
constexpr float kTableTop = 0.74f, kHipY = 0.585f, kSeatTop = 0.49f;
// Hero frame (lead's teaA candidates): camera box x -437..-432, z -837..-828, looking yaw 65 deg towards (-425, -835).
constexpr float kHeroX0 = -437, kHeroX1 = -432, kHeroZ0 = -837, kHeroZ1 = -828, kHeroYawDeg = 65;

// dress: 0 white thobe, white ghutra and agal; 1 white thobe, red shemagh; 2 grey winter thobe, white ghutra; 3 black abaya and
// shayla; 4 abaya with gold cuffs and a plum shayla; 5 white shirt and navy blazer; 6 linen blouse, olive trousers, terracotta
// pashmina; 7 navy polo and chinos; 8 long rose dress, oat cardigan, mauve hijab; 9 blue oxford shirt and jeans
// face: 0 clean shaven, 1 short dark beard, 2 grey beard, 3 moustache, 4 sunglasses
struct Persona { int dress, skin, hair, face; float stature; bool female; };
inline const std::vector<Persona>& personas() {
  static const std::vector<Persona> k = {
      {0, 1, 0, 1, 1.00f, false}, {0, 0, 2, 2, 0.98f, false}, {1, 1, 0, 3, 1.03f, false}, {2, 0, 0, 1, 1.00f, false},
      {3, 1, 0, 0, 0.94f, true},  {4, 0, 0, 0, 0.95f, true},  {5, 2, 0, 0, 1.00f, false}, {5, 1, 0, 1, 1.01f, false},
      {6, 3, 3, 4, 0.95f, true},  {7, 3, 1, 0, 1.03f, false}, {8, 2, 0, 0, 0.93f, true},  {9, 4, 0, 0, 0.97f, false}};
  return k;
}
// Who sits together: Qatari friends, couples, a business breakfast, visitors.
inline const std::vector<std::pair<int, int>>& pairings() {
  static const std::vector<std::pair<int, int>> k = {{0, 3}, {1, 2}, {4, 5}, {0, 4}, {8, 9}, {6, 7}, {10, 4}, {11, 6},
                                                      {3, 7}, {5, 10}, {2, 7}, {11, 9}, {3, 5}, {9, 10}};
  return k;
}
inline const std::vector<int>& singles() { static const std::vector<int> k = {0, 1, 3, 6, 7, 8, 9, 11, 10, 2, 5}; return k; }

// Postures: torso lean (pitch, negative forward), head pitch, wrist rest targets (guest frame, left then right), prop in the
// right hand (0 none, 1 cup, 2 phone), legs (0 planted, 1 right crossed over left, 2 ankles crossed), palm roll.
struct Posture { float lean, headPitch; Vec3 wrist[2]; int prop, legs; float palm; };
inline const std::vector<Posture>& postures() {
  static const std::vector<Posture> k = {
      {-0.16f, -0.02f, {{-0.11f, 0.785f, -0.27f}, {0.11f, 0.785f, -0.27f}}, 0, 0, 0.15f},    // 0 forearms on the table
      {-0.04f, 0.00f, {{-0.13f, 0.675f, -0.21f}, {0.12f, 0.785f, -0.28f}}, 0, 2, 0.10f},     // 1 upright, hand by the cup
      {0.08f, -0.05f, {{-0.15f, 0.70f, -0.14f}, {0.09f, 0.90f, -0.24f}}, 1, 1, 0.1f},       // 2 back, legs crossed, cup held
      {-0.07f, -0.03f, {{-0.06f, 0.785f, -0.29f}, {0.05f, 0.80f, -0.31f}}, 0, 2, 0.35f},    // 3 hands together on the table
      {-0.10f, -0.36f, {{-0.12f, 0.785f, -0.27f}, {0.05f, 0.87f, -0.27f}}, 2, 0, 0.0f}};    // 4 reading a phone
  return k;
}

struct Xf { Vec3 p; float yaw = 0, pitch = 0, roll = 0; };
struct PoseOut { Xf torso, head, upper[2], fore[2], cup; bool cupOn = false; Vec3 shoulder[2], elbow[2], wrist[2], mouth; };
struct Guest {
  Vec3 p; float yaw = 0;                     // chair seat centre at set ground level, facing direction
  int persona = 0, posture = 0, legs = 0, table = -1, venue = -1, party = 1, role = 0, hand = 1;
  float turn = 0, look = 0, period = 9, sipPeriod = 30, ph[8] = {};
  uint32_t mLower = 0, mMid = 0; int parts = 0; Vec3 rest[7];   // world bounding centres of the static rest copies of the parts
};
struct Parts { uint32_t torso = 0, head = 0, upper = 0, fore[2] = {0, 0}, phone = 0, cup = 0; };

namespace gd {
constexpr float PI = 3.14159265358979f;
using quays::detail::hf;
inline float ss(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
inline float frac(float x) { return x - std::floor(x); }
inline Vec3 rot(Vec3 v, float yaw, float pitch = 0, float roll = 0) { return geo_detail::Rot(yaw, pitch, roll)(v); }
inline void aim(Xf& x, Vec3 d) { d = unit(d); x.yaw = std::atan2(d.x, -d.z); x.pitch = std::asin(std::clamp(d.y, -1.f, 1.f)); }
inline Color skin(int k) {
  static const Color c[6] = {{0.74f, 0.56f, 0.43f}, {0.63f, 0.46f, 0.34f}, {0.47f, 0.32f, 0.23f}, {0.86f, 0.68f, 0.58f}, {0.84f, 0.69f, 0.55f}, {0.36f, 0.24f, 0.17f}};
  return c[std::clamp(k, 0, 5)];
}
inline Color hair(int k) {
  static const Color c[4] = {{0.05f, 0.04f, 0.035f}, {0.16f, 0.10f, 0.06f}, {0.55f, 0.54f, 0.52f}, {0.42f, 0.30f, 0.18f}};
  return c[std::clamp(k, 0, 3)];
}
struct Dress { Color top, lower, sleeve, shoe, cover, band, shawl; bool robe, shortSleeve, blazer, watch, gold, pashmina; int head; };   // head: 0 hair, 1 ghutra, 2 shayla
inline Dress dress(int d) {
  const Color white{0.95f, 0.95f, 0.93f}, black{0.035f, 0.035f, 0.04f}, agal{0.03f, 0.03f, 0.03f}, sandal{0.33f, 0.22f, 0.14f};
  Dress r{white, white, white, sandal, white, agal, {}, true, false, false, false, false, false, 1};
  switch (d) {
    case 1: r.cover = {0.74f, 0.30f, 0.30f}; break;   // red and white checks read pink-red at a distance
    case 2: r.top = r.lower = r.sleeve = {0.60f, 0.60f, 0.58f}; r.shoe = {0.12f, 0.10f, 0.09f}; break;
    case 3: r.top = r.lower = r.sleeve = r.cover = black; r.shoe = {0.05f, 0.05f, 0.05f}; r.head = 2; break;
    case 4: r.top = r.lower = r.sleeve = {0.04f, 0.035f, 0.045f}; r.cover = {0.30f, 0.12f, 0.22f}; r.shoe = {0.75f, 0.62f, 0.45f}; r.gold = true; r.head = 2; break;
    case 5: r.top = {0.09f, 0.12f, 0.22f}; r.sleeve = r.top; r.lower = {0.30f, 0.30f, 0.32f}; r.shoe = {0.18f, 0.11f, 0.07f}; r.robe = false; r.blazer = true; r.watch = true; r.head = 0; break;
    case 6: r.top = r.sleeve = {0.92f, 0.88f, 0.80f}; r.lower = {0.38f, 0.40f, 0.26f}; r.shoe = {0.62f, 0.45f, 0.30f}; r.shawl = {0.72f, 0.36f, 0.24f}; r.pashmina = true; r.robe = false; r.head = 0; break;
    case 7: r.top = r.sleeve = {0.10f, 0.14f, 0.28f}; r.lower = {0.78f, 0.70f, 0.55f}; r.shoe = {0.92f, 0.92f, 0.9f}; r.shortSleeve = true; r.robe = false; r.head = 0; break;
    case 8: r.top = r.sleeve = {0.80f, 0.74f, 0.63f}; r.lower = {0.70f, 0.50f, 0.52f}; r.cover = {0.52f, 0.36f, 0.46f}; r.shoe = {0.80f, 0.78f, 0.74f}; r.head = 2; break;
    case 9: r.top = r.sleeve = {0.62f, 0.74f, 0.88f}; r.lower = {0.16f, 0.22f, 0.36f}; r.shoe = {0.30f, 0.20f, 0.12f}; r.robe = false; r.watch = true; r.head = 0; break;
    default: break;
  }
  return r;
}
inline int S(int q, int n) { return q ? 4 : std::max(5, (n * 2 + 1) / 3); }
// Open-fronted cloth drape around a vertical axis through c: rings from y0 (radii r0) down to y1 (radii r1), leaving a front gap
// of half angle gap0 at the top and gap1 at the bottom; back shifted by zb. Smooth radial normals, two sided by contract.
inline void drape(Geo& g, Vec3 c, float y0, float y1, Vec3 r0, Vec3 r1, float gap0, float gap1, float zb, Color col, int segs, int rings) {
  uint32_t base = uint32_t(g.m.v.size());
  for (int j = 0; j <= rings; j++) {
    float t = float(j) / rings, y = y0 + (y1 - y0) * t, gap = gap0 + (gap1 - gap0) * t;
    float rx = r0.x + (r1.x - r0.x) * t, rz = r0.z + (r1.z - r0.z) * t;
    for (int k = 0; k <= segs; k++) {
      float a = gap + (2 * PI - 2 * gap) * k / segs;   // a = 0 at the front (-z)
      Vec3 p = c + Vec3{std::sin(a) * rx, y, -std::cos(a) * rz + zb * t};
      Vec3 n = unit(Vec3{std::sin(a) / rx, 0.25f, -std::cos(a) / rz});
      g.vtx(p, n, float(k) / segs, t, col, Cloth);
    }
  }
  for (int j = 0; j < rings; j++) for (int k = 0; k < segs; k++) {
    uint32_t a = base + j * (segs + 1) + k, b = a + 1, cc = a + segs + 1, d = cc + 1;
    for (auto [i0, i1, i2] : {std::array<uint32_t, 3>{a, cc, b}, std::array<uint32_t, 3>{b, cc, d}}) {
      Vec3 fn = cross(g.m.v[i1].p - g.m.v[i0].p, g.m.v[i2].p - g.m.v[i0].p);
      if (dot(fn, g.m.v[i0].n) < 0) std::swap(i1, i2);
      g.tri3(i0, i1, i2);
    }
  }
}
inline float Lu(const Persona& P) { return 0.295f * P.stature; }
inline float Lf(const Persona& P) { return 0.255f * P.stature; }
inline Vec3 shoulderL(const Persona& P, int side) { return {side * (P.female ? 0.168f : 0.182f) * P.stature, 0.465f * P.stature, 0.005f}; }
inline Vec3 neckL(const Persona& P) { return {0, 0.515f * P.stature, 0.012f}; }

// ---------------------------------------------------------------- parts (q 0 detailed, 1 coarse)
// lower body in the guest frame: seat centre (0, 0, 0) at set ground, faces -z, seat top 0.49, soles at 0
inline Mesh lowerBody(const Persona& P, int legs, int q) {
  Geo g; Dress D = dress(P.dress); Color sk = skin(P.skin); float s = P.stature, w = P.female ? 1.04f : 1.0f;
  Color leg = D.robe ? D.lower : D.lower;
  g.sphere({0, kHipY - 0.005f, 0.035f}, {0.172f * w, 0.095f, 0.135f}, D.robe ? D.lower : D.lower, Cloth, S(q, 12), S(q, 6));
  Vec3 hip[2] = {{-0.09f * w, kHipY - 0.01f, 0.0f}, {0.09f * w, kHipY - 0.01f, 0.0f}}, knee[2], ankle[2]; float footPitch[2] = {0, 0};
  for (int i = 0; i < 2; i++) { float sd = i ? 1.f : -1.f; knee[i] = {sd * 0.105f, 0.535f, -0.40f * s}; ankle[i] = {sd * 0.12f, 0.085f, -0.465f * s}; }
  if (legs == 1) { knee[1] = {-0.05f, 0.635f, -0.37f * s}; ankle[1] = {-0.19f, 0.31f, -0.43f * s}; footPitch[1] = -0.75f; }
  if (legs == 2) { knee[0] = {-0.095f, 0.53f, -0.385f * s}; knee[1] = {0.095f, 0.53f, -0.385f * s}; ankle[0] = {0.035f, 0.085f, -0.33f * s}; ankle[1] = {-0.03f, 0.10f, -0.35f * s}; }
  for (int i = 0; i < 2; i++) {
    float rT = D.robe ? 0.085f : 0.072f, rK = D.robe ? 0.07f : 0.058f;
    g.cone(hip[i], knee[i], rT, rK, leg, Cloth, S(q, 10));
    if (q == 0) g.sphere(knee[i], {rK, rK, rK}, leg, Cloth, S(q, 8), S(q, 4));
    if (D.robe) g.cone(knee[i], ankle[i] + Vec3{0, 0.01f, 0}, 0.068f, 0.082f, D.lower, Cloth, S(q, 10));
    else {
      g.cone(knee[i], ankle[i] + Vec3{0, 0.03f, 0}, 0.052f, 0.043f, leg, Cloth, S(q, 8));
      if (q == 0 && (P.dress == 6 || P.dress == 7)) g.tube(ankle[i] + Vec3{0, 0.035f, 0}, ankle[i] - Vec3{0, 0.01f, 0}, 0.036f, sk, Cloth, S(q, 6));
    }
    // shoe along the foot, toes forward (a dangling crossed foot points down and forward)
    Vec3 fc = ankle[i] + rot({0, -0.05f, -0.075f}, 0, footPitch[i]);
    g.obox(fc, {0.092f, 0.072f, 0.245f}, D.shoe, Paint, 0, footPitch[i], 0);
  }
  if (D.robe && legs != 1) {   // the skirt between the knees falls straight to the hem
    float kz = std::min(knee[0].z, knee[1].z) + 0.02f, ky = std::max(knee[0].y, knee[1].y) + 0.03f;
    float hz = std::min(ankle[0].z, ankle[1].z) - 0.02f;
    g.quad({-0.16f, ky, kz}, {0.16f, ky, kz}, {0.18f, 0.09f, hz}, {-0.18f, 0.09f, hz}, D.lower * 0.93f, Cloth);
    g.box({0, kHipY + 0.01f, -0.2f * s}, {0.33f * w, 0.13f, 0.40f * s}, D.lower, Cloth);   // lap
    if (D.gold && q == 0) for (int i = 0; i < 2; i++) g.cone(ankle[i] + Vec3{0, 0.012f, 0}, ankle[i] + Vec3{0, 0.03f, 0}, 0.083f, 0.081f, {0.78f, 0.60f, 0.28f}, Metal, S(q, 10));
  }
  return g.m;
}
// torso in its own frame: origin at the hip joint line, faces -z, up +y; includes shoulders and the parts of a shawl on them
inline Mesh torso(const Persona& P, int q) {
  Geo g; Dress D = dress(P.dress); float s = P.stature;
  std::vector<GeoPt> pr = P.female
      ? std::vector<GeoPt>{{0.001f, -0.03f}, {0.172f, -0.03f}, {0.142f, 0.13f}, {0.152f, 0.27f}, {0.162f, 0.37f}, {0.172f, 0.43f}, {0.11f, 0.48f}, {0.055f, 0.505f}, {0.001f, 0.505f}}
      : std::vector<GeoPt>{{0.001f, -0.03f}, {0.165f, -0.03f}, {0.152f, 0.12f}, {0.165f, 0.27f}, {0.181f, 0.38f}, {0.186f, 0.44f}, {0.12f, 0.49f}, {0.06f, 0.515f}, {0.001f, 0.515f}};
  for (auto& p : pr) { p.y *= s; }
  Geo::Mark mk = g.mark();
  g.lathe({0, 0, 0}, {0, 1, 0}, pr, D.top, Cloth, S(q, 14), false, 50);
  g.transform(mk, {0, 0, 0.012f}, 0, 0, 0, {1, 1, 0.64f});
  for (int sd = -1; sd <= 1; sd += 2) g.sphere(shoulderL(P, sd) + Vec3{-sd * 0.01f, 0.005f, 0}, {0.06f, 0.058f, 0.06f}, D.sleeve, Cloth, S(q, 8), q ? 2 : 4);
  float fz = -0.181f * 0.64f + 0.012f;   // chest front
  if (q == 1) { if (D.blazer) g.tri({-0.075f, 0.47f * s, fz - 0.006f}, {0, 0.25f * s, fz - 0.012f}, {0.075f, 0.47f * s, fz - 0.006f}, {0.95f, 0.95f, 0.94f}, Cloth); }
  else if (D.blazer) {   // white shirt V and lapels
    g.tri({-0.075f, 0.47f * s, fz - 0.006f}, {0, 0.25f * s, fz - 0.012f}, {0.075f, 0.47f * s, fz - 0.006f}, {0.95f, 0.95f, 0.94f}, Cloth);
    g.tube({0, 0.27f * s, fz - 0.012f}, {0, 0.18f * s, fz - 0.004f}, 0.004f, D.top * 0.7f, Cloth, 4);
  } else if (D.robe && D.head == 1) {   // thobe collar band and placket
    g.torus({0, 0.5f * s, 0.012f}, {0, 1, 0}, 0.06f, 0.012f, D.top, Cloth, S(q, 12), 4);
    g.box({0, 0.4f * s, fz - 0.004f}, {0.02f, 0.18f * s, 0.008f}, D.top * 0.93f, Cloth);
  } else if (P.dress == 7) {
    g.torus({0, 0.495f * s, 0.012f}, {0, 1, 0}, 0.068f, 0.016f, D.top * 1.15f, Cloth, S(q, 12), 4);
  }
  if (D.head == 2) {   // shayla / hijab falling over the shoulders and the chest
    drape(g, {0, 0, 0.0f}, 0.515f * s, 0.36f * s, {0.075f, 0, 0.065f}, {0.19f, 0, 0.13f}, 0.0f, 0.0f, 0.0f, D.cover, S(q, 16), q ? 1 : 3);
  }
  if (D.pashmina) {   // terracotta pashmina around the shoulders, two ends down the front
    drape(g, {0, 0, 0.012f}, 0.49f * s, 0.39f * s, {0.105f, 0, 0.085f}, {0.2f, 0, 0.135f}, 0.32f, 0.55f, 0.01f, D.shawl, S(q, 16), q ? 1 : 2);
    if (q == 0) for (int sd = -1; sd <= 1; sd += 2) g.obox({sd * 0.075f, 0.33f * s, fz - 0.018f}, {0.085f, 0.3f * s, 0.018f}, D.shawl * 0.95f, Cloth, 0, 0.06f, sd * 0.05f);
  }
  return g.m;
}
// head in its own frame: origin at the neck base, faces -z
inline Mesh head(const Persona& P, int q) {
  Geo g; Dress D = dress(P.dress); Color sk = skin(P.skin), hr = hair(P.hair); float s = std::sqrt(P.stature);
  Vec3 hc{0, 0.15f * s, -0.008f};
  g.tube({0, -0.03f, 0.005f}, {0, 0.1f * s, 0.0f}, P.female ? 0.044f : 0.05f, D.head == 2 ? D.cover : sk, Cloth, S(q, 8));
  g.sphere(hc, {0.077f * s, 0.108f * s, 0.096f * s}, sk, Cloth, S(q, 12), S(q, 8));
  if (q == 0) {
    g.sphere(hc + Vec3{0, -0.058f, -0.022f} * s, {0.06f * s, 0.048f * s, 0.07f * s}, sk, Cloth, S(q, 10), S(q, 5));   // jaw
    g.obox(hc + Vec3{0, -0.004f, -0.097f} * s, {0.022f, 0.044f, 0.03f}, sk * 0.97f, Cloth, 0, 0.25f, 0);              // nose
    for (int sd = -1; sd <= 1; sd += 2) {
      g.box(hc + Vec3{sd * 0.031f, 0.017f, -0.086f} * s, {0.02f, 0.011f, 0.008f}, {0.06f, 0.05f, 0.045f}, Cloth);
      g.box(hc + Vec3{sd * 0.032f, 0.041f, -0.09f} * s, {0.033f, 0.008f, 0.012f}, P.face == 2 ? hair(2) : hr * 0.9f, Cloth);
      if (D.head == 0) g.sphere(hc + Vec3{sd * 0.077f, 0.0f, 0.008f} * s, {0.012f, 0.03f, 0.02f}, sk * 0.95f, Cloth, 6, 3);
    }
    g.box(hc + Vec3{0, -0.052f, -0.088f} * s, {0.036f, 0.007f, 0.01f}, sk * 0.72f, Cloth);   // lips
  }
  if (q == 0 && (P.face == 1 || P.face == 2)) {   // trimmed beard round the jaw, moustache
    Color b = P.face == 2 ? hair(2) : hr;
    g.dome(hc + Vec3{0, -0.06f, -0.024f} * s, {0.066f * s, -0.052f * s, 0.075f * s}, b, Cloth, S(q, 10), S(q, 3), false);
    g.box(hc + Vec3{0, -0.035f, -0.092f} * s, {0.046f, 0.012f, 0.014f}, b, Cloth);
  } else if (q == 0 && P.face == 3) g.box(hc + Vec3{0, -0.035f, -0.092f} * s, {0.05f, 0.013f, 0.015f}, hr, Cloth);
  if (P.face == 4 && q == 0) {   // sunglasses
    g.box(hc + Vec3{0, 0.017f, -0.095f} * s, {0.135f, 0.03f, 0.012f}, {0.04f, 0.04f, 0.045f}, Glass);
    for (int sd = -1; sd <= 1; sd += 2) g.box(hc + Vec3{sd * 0.074f, 0.022f, -0.045f} * s, {0.006f, 0.008f, 0.09f}, {0.05f, 0.05f, 0.05f}, Metal);
  }
  if (D.head == 0) {   // hair: short for men, a low bun for the visitor
    { Geo::Mark mk = g.mark(); g.dome({0, 0, 0}, {0.083f * s, 0.105f * s, 0.102f * s}, hr, Cloth, S(q, 12), S(q, 4), false);
      g.transform(mk, hc + Vec3{0, 0.012f, 0.006f} * s, 0, 0.42f, 0); }   // hairline high at the brow, low at the nape
    if (P.female && q == 0) { g.sphere(hc + Vec3{0, -0.03f, 0.1f} * s, {0.045f, 0.04f, 0.04f}, hr, Cloth, S(q, 8), S(q, 5)); g.dome(hc + Vec3{0, -0.02f, 0.02f} * s, {0.085f * s, 0.06f, 0.095f * s}, hr, Cloth, S(q, 12), 3, false); }
  } else if (D.head == 1) {   // ghutra over the crown, open at the face, falling behind the ears to the shoulders; double black agal
    g.dome(hc + Vec3{0, 0.008f, 0.006f} * s, {0.091f * s, 0.122f * s, 0.108f * s}, D.cover, Cloth, S(q, 14), S(q, 5), false);
    drape(g, hc + Vec3{0, 0, 0.012f}, 0.0f, -0.205f * s, {0.092f * s, 0, 0.106f * s}, {0.185f * s, 0, 0.15f * s}, 0.72f, 1.05f, 0.045f, D.cover, S(q, 16), q ? 1 : 3);
    for (int k = 0; k < (q ? 1 : 2); k++) g.torus(hc + Vec3{0, 0.072f + 0.016f * k, 0.012f} * s, unit(Vec3{0, 1, 0.12f}), 0.094f * s, q ? 0.014f : 0.0085f, D.band, Cloth, S(q, 14), q ? 3 : 4);
  } else {   // shayla / hijab: close round the face, wrapped under the chin
    g.dome(hc + Vec3{0, 0.004f, 0.008f} * s, {0.09f * s, 0.124f * s, 0.106f * s}, D.cover, Cloth, S(q, 14), S(q, 5), false);
    drape(g, hc + Vec3{0, 0, 0.01f}, 0.0f, -0.105f * s, {0.09f * s, 0, 0.105f * s}, {0.083f * s, 0, 0.1f * s}, 0.58f, 0.42f, 0.0f, D.cover, S(q, 16), q ? 1 : 2);
    if (q == 0) g.cone(hc + Vec3{0, -0.1f, 0.0f} * s, {0, -0.01f, 0.004f}, 0.074f, 0.088f, D.cover, Cloth, S(q, 12));
  }
  return g.m;
}
// upper arm along -z from the shoulder joint (origin)
inline Mesh upperArm(const Persona& P, int q) {
  Geo g; Dress D = dress(P.dress); float L = Lu(P), r0 = D.robe ? 0.056f : 0.05f, r1 = D.robe ? 0.054f : 0.041f;
  if (D.shortSleeve) { g.cone({0, 0, 0}, {0, 0, -0.13f}, 0.058f, 0.054f, D.sleeve, Cloth, S(q, 8)); g.cone({0, 0, -0.12f}, {0, 0, -L}, 0.043f, 0.037f, skin(P.skin), Cloth, S(q, 8)); }
  else g.cone({0, 0, 0}, {0, 0, -L}, r0, r1, D.sleeve, Cloth, S(q, 8));
  float re = D.shortSleeve ? 0.037f : r1 * 0.95f;
  if (q == 0) g.sphere({0, 0, -L}, {re, re, re}, D.shortSleeve ? skin(P.skin) : D.sleeve, Cloth, S(q, 8), S(q, 4));
  return g.m;
}
// forearm and hand along -z from the elbow (origin), palm down (-y); side -1 left, +1 right; prop 2 holds a phone
inline Mesh forearm(const Persona& P, int side, int prop, int q) {
  Geo g; Dress D = dress(P.dress); Color sk = skin(P.skin); float L = Lf(P);
  bool bare = D.shortSleeve;
  if (q == 1) g.cone({0, 0, 0}, {0, 0, -L}, D.robe ? 0.052f : 0.04f, D.robe ? 0.05f : 0.032f, bare ? sk : D.sleeve, Cloth, 4);
  else if (D.robe && D.head == 2) {   // abaya sleeve opens to a bell at the wrist
    g.cone({0, 0, 0}, {0, 0, -L + 0.02f}, 0.05f, 0.062f, D.sleeve, Cloth, S(q, 10));
    if (D.gold) g.cone({0, 0, -L + 0.0f}, {0, 0, -L + 0.025f}, 0.064f, 0.063f, {0.78f, 0.60f, 0.28f}, Metal, S(q, 10));
    g.cone({0, 0, -L + 0.03f}, {0, 0, -L - 0.005f}, 0.028f, 0.027f, sk, Cloth, S(q, 6));
  } else {
    g.cone({0, 0, 0}, {0, 0, -L}, bare ? 0.038f : (D.robe ? 0.05f : 0.042f), bare ? 0.029f : (D.robe ? 0.046f : 0.034f), bare ? sk : D.sleeve, Cloth, S(q, 8));
    if (D.blazer) g.cone({0, 0, -L + 0.012f}, {0, 0, -L - 0.008f}, 0.036f, 0.033f, {0.95f, 0.95f, 0.94f}, Cloth, S(q, 8));
    if (!bare) g.cone({0, 0, -L - 0.008f}, {0, 0, -L - 0.02f}, 0.028f, 0.027f, sk, Cloth, S(q, 6));
    if (D.watch && side < 0) g.cone({0, 0, -L + 0.03f}, {0, 0, -L + 0.012f}, bare ? 0.034f : 0.04f, bare ? 0.034f : 0.04f, {0.72f, 0.70f, 0.66f}, Metal, S(q, 8));
  }
  // hand: palm and fingers slightly cupped, thumb on the inner side
  if (q == 1) { g.box({0, -0.01f, -L - 0.07f}, {0.075f, 0.03f, 0.13f}, sk, Cloth); return g.m; }
  g.sphere({0, -0.008f, -L - 0.052f}, {0.04f, 0.015f, 0.05f}, sk, Cloth, 6, 4);
  g.obox({0, -0.02f, -L - 0.108f}, {0.07f, 0.02f, 0.055f}, sk, Cloth, 0, -0.35f, 0);
  g.cone({-side * 0.03f, -0.004f, -L - 0.018f}, {-side * 0.05f, -0.016f, -L - 0.072f}, 0.013f, 0.01f, sk, Cloth, S(q, 5));
  if (prop == 2) {   // phone held up in the palm, screen towards the face
    g.obox({0, 0.02f, -L - 0.07f}, {0.074f, 0.152f, 0.009f}, {0.06f, 0.06f, 0.065f}, Metal, 0, -0.35f, 0);
    g.obox({0, 0.0255f, -L - 0.0745f}, {0.066f, 0.138f, 0.002f}, {0.10f, 0.13f, 0.17f}, Glass, 0, -0.35f, 0);
  }
  return g.m;
}
// takeaway-free morning cups: origin at the base
inline void cupAt(Geo& g, Vec3 o, int kind, int q) {   // 0 cappuccino, 1 karak tea glass, 2 espresso
  const Color white{0.94f, 0.93f, 0.90f};
  if (kind == 1) { g.cone(o, o + Vec3{0, 0.085f, 0}, 0.024f, 0.033f, {0.70f, 0.50f, 0.31f}, Paint, S(q, 10)); g.disc(o + Vec3{0, 0.07f, 0}, 0.03f, {0, 1, 0}, {0.74f, 0.55f, 0.36f}, Paint, S(q, 10)); return; }
  float h = kind == 2 ? 0.055f : 0.075f, r = kind == 2 ? 0.03f : 0.043f;
  g.cone(o, o + Vec3{0, h, 0}, r * 0.75f, r, white, Paint, S(q, 12));
  g.disc(o + Vec3{0, h - 0.008f, 0}, r * 0.92f, {0, 1, 0}, {0.55f, 0.38f, 0.24f}, Paint, S(q, 12));
  if (q == 0) g.torus(o + Vec3{r + 0.01f, h * 0.55f, 0}, {0, 0, 1}, 0.016f, 0.004f, white, Paint, 8, 4);
}
inline Mesh handCup(int q) { Geo g; cupAt(g, {0, 0, 0}, 0, q); return g.m; }
// tableware on the table top, origin at the top surface: 0 cappuccino and saucer, 1 karak glass on a saucer, 2 water tumbler,
// 3 espresso and saucer, 4 croissant on a plate, 5 empty saucer and spoon (the cup is in hand)
constexpr int kWares = 6;
inline float wareR(int k) { return k == 2 ? 0.04f : k == 4 ? 0.095f : 0.075f; }
inline Mesh ware(int k) {
  Geo g; const Color white{0.94f, 0.93f, 0.90f};
  if (k != 2) g.cone({0, 0, 0}, {0, 0.012f, 0}, k == 4 ? 0.09f : 0.06f, k == 4 ? 0.095f : 0.066f, white, Paint, 14);
  if (k == 0) cupAt(g, {0, 0.012f, 0}, 0, 0);
  if (k == 1) cupAt(g, {0, 0.012f, 0}, 1, 0);
  if (k == 3) cupAt(g, {0, 0.012f, 0}, 2, 0);
  if (k == 2) { g.cone({0, 0, 0}, {0, 0.11f, 0}, 0.03f, 0.036f, {0.75f, 0.82f, 0.84f}, Glass, 10); g.cone({0, 0.004f, 0}, {0, 0.075f, 0}, 0.027f, 0.031f, {0.70f, 0.80f, 0.84f}, Glass, 10); }
  if (k == 4) { std::vector<Vec3> c; for (int i = 0; i <= 8; i++) { float a = -1.1f + 2.2f * i / 8; c.push_back({0.05f * std::sin(a), 0.03f, 0.045f - 0.05f * std::cos(a)}); }
    std::vector<GeoPt> pr; for (int i = 0; i < 8; i++) { float a = 2 * PI * i / 8; pr.push_back({0.022f * std::cos(a), 0.016f * std::sin(a)}); }
    g.sweep(c, pr, {0.78f, 0.52f, 0.24f}, Paint, false, true, true); }
  if (k == 5 || k == 0) g.box({0.045f, 0.016f, 0.02f}, {0.012f, 0.004f, 0.09f}, {0.75f, 0.74f, 0.72f}, Metal);
  return g.m;
}
// coarse whole figure for kMid..kFar is the same rest pose built from q=1 parts (see build)
inline Vec3 ik(Vec3 S, Vec3 T, float a, float b, Vec3 pole, Vec3& W) {
  Vec3 d = T - S; float L = length(d); Vec3 u = d / std::max(L, 1e-5f);
  L = std::clamp(L, std::fabs(a - b) + 0.02f, a + b - 0.005f); W = S + u * L;
  float x = (a * a - b * b + L * L) / (2 * L), h = std::sqrt(std::max(0.f, a * a - x * x));
  Vec3 p = pole - u * dot(pole, u); p = unit(p);
  return S + u * x + p * h;
}
}  // namespace gd

inline std::vector<Guest>& guestsRef() { static std::vector<Guest> v; return v; }
inline std::vector<Parts>& partsRef() { static std::vector<Parts> v; return v; }
inline const std::vector<Guest>& guests() { return guestsRef(); }
inline const std::vector<Parts>& parts() { return partsRef(); }

// Body pose at time t in the guest frame. amp 0 gives the rest pose that the static meshes are built from.
inline PoseOut solve(const Guest& G, float t, float amp) {
  using namespace gd;
  const Persona& P = personas()[G.persona]; const Posture& Q = postures()[G.posture];
  PoseOut o;
  float e = 0, sip = 0, glance = 0;
  if (G.party > 1) { float c = std::sin(2 * PI * t / G.period + G.ph[0] + 2 * PI * G.role / G.party); e = G.party == 2 ? ss(-0.1f, 0.6f, c) : ss(0.35f, 0.9f, c); }
  if (Q.prop == 1) { float u = frac(t / G.sipPeriod + G.ph[2]); sip = u < 0.15f ? std::pow(std::sin(PI * u / 0.15f), 2.f) : 0.f; }
  { float u = frac(t / (G.party > 1 ? 37.f : 19.f) + G.ph[6]); glance = u < 0.3f ? std::pow(std::sin(PI * u / 0.3f), 2.f) : 0.f; }
  e *= 1 - sip;
  float beat = std::sin(2 * PI * 1.45f * t + G.ph[1]);
  float tp = Q.lean + amp * (0.022f * std::sin(2 * PI * t / 23 + G.ph[3]) - 0.035f * e + 0.03f * sip);
  float tr = amp * 0.03f * std::sin(2 * PI * t / 19 + G.ph[4]);
  float ty = G.turn + amp * 0.04f * std::sin(2 * PI * t / 31 + G.ph[5]);
  Vec3 hip{0, kHipY, 0.02f};
  o.torso = {hip, ty, tp, tr};
  geo_detail::Rot T(ty, tp, tr);
  // head: follows the partner, nods with the speaking beat, listens with a tilt, glances at the canal, sips with a tilt back
  float lookAway = (G.party > 1 ? 0.55f : 0.7f) * glance * (std::sin(G.ph[7]) > 0 ? 1.f : -1.f);
  float hy = ty + G.look * (1 - 0.6f * amp * glance) + amp * (lookAway + 0.06f * std::sin(2 * PI * t / 13 + G.ph[5]));
  float nodL = G.party > 1 ? (1 - e) * 0.045f * std::pow(std::max(0.f, std::sin(2 * PI * 0.55f * t + G.ph[7])), 3.f) : 0.f;
  float hp = Q.headPitch + 0.3f * tp + amp * (0.03f * e * beat - nodL + 0.14f * sip + (Q.prop == 2 ? 0.34f * glance : 0.f));
  float hrl = 0.5f * tr + amp * (G.party > 1 ? 0.06f * (1 - e) * std::sin(G.ph[7]) : 0.f);
  o.head = {hip + T(gd::neckL(P)), hy, hp, hrl};
  geo_detail::Rot H(hy, hp, hrl);
  float s = P.stature;
  o.mouth = o.head.p + H(Vec3{0, 0.095f * s, -0.1f});
  // hands: the free hand gestures while speaking; the cup comes to the mouth
  int gh = Q.prop ? 0 : G.hand;
  for (int i = 0; i < 2; i++) {
    float sd = i ? 1.f : -1.f;
    Vec3 W = Q.wrist[i];
    float k = i == gh ? 1.f : 0.25f;
    W += Vec3{sd * 0.045f, 0.12f, 0.06f} * (amp * e * k) + Vec3{0, 0.022f, -0.018f} * (amp * e * k * beat);
    if (i == 1 && Q.prop == 1) { Vec3 Ws = o.mouth + H(Vec3{0.025f, -0.115f, -0.05f}); W = W + (Ws - W) * (amp * sip); }
    if (i == 1 && Q.prop == 2) W += Vec3{0, 0.03f, 0.02f} * (amp * glance);
    o.shoulder[i] = hip + T(gd::shoulderL(P, int(sd)));
    o.elbow[i] = gd::ik(o.shoulder[i], W, gd::Lu(P), gd::Lf(P), unit(Vec3{sd * 0.55f, -1.f, 0.38f}), o.wrist[i]);
    o.upper[i].p = o.shoulder[i]; gd::aim(o.upper[i], o.elbow[i] - o.shoulder[i]);
    o.fore[i].p = o.elbow[i]; gd::aim(o.fore[i], o.wrist[i] - o.elbow[i]);
    float palm = Q.palm + amp * e * k * 0.85f;
    if (i == 1 && Q.prop == 1) palm = 1.25f;
    o.fore[i].roll = sd * palm;
  }
  if (Q.prop == 1) {
    geo_detail::Rot F(o.fore[1].yaw, o.fore[1].pitch, o.fore[1].roll);
    Vec3 c = o.elbow[1] + F(Vec3{0, -0.05f, -gd::Lf(P) - 0.05f});
    o.cupOn = true; o.cup = {c - Vec3{0, 0.04f, 0}, o.fore[1].yaw, 0.5f * amp * sip, 0};
  }
  return o;
}
inline float amplitude(float d) { return 1 - gd::ss(kDyn - 12, kDyn - 2, d); }
// Bake a pose into one mesh in the guest frame (static rest copies and tests).
inline void bake(Geo& g, const Guest& G, const PoseOut& o, const Mesh& torsoM, const Mesh& headM, const Mesh& upperM, const Mesh* foreM[2], const Mesh* cupM) {
  (void)G;
  g.append(torsoM, o.torso.p, o.torso.yaw, {1, 1, 1}, {1, 1, 1}, o.torso.pitch, o.torso.roll);
  g.append(headM, o.head.p, o.head.yaw, {1, 1, 1}, {1, 1, 1}, o.head.pitch, o.head.roll);
  for (int i = 0; i < 2; i++) {
    g.append(upperM, o.upper[i].p, o.upper[i].yaw, {1, 1, 1}, {1, 1, 1}, o.upper[i].pitch, o.upper[i].roll);
    g.append(*foreM[i], o.fore[i].p, o.fore[i].yaw, {1, 1, 1}, {1, 1, 1}, o.fore[i].pitch, o.fore[i].roll);
  }
  if (o.cupOn && cupM) g.append(*cupM, o.cup.p, o.cup.yaw, {1, 1, 1}, {1, 1, 1}, o.cup.pitch, o.cup.roll);
}
// The dynamic instances of one guest (world frame), matching bake() part for part.
inline void emit(std::vector<Instance>& out, const Guest& G, const PoseOut& o, float nearD = 0, float farD = 6000) {
  const Parts& M = partsRef()[G.persona];
  auto put = [&](uint32_t mesh, const Xf& x) { out.push_back(Instance{mesh, G.p + gd::rot(x.p, G.yaw), G.yaw + x.yaw, {1, 1, 1}, {1, 1, 1}, nearD, farD, x.pitch, x.roll}); };
  put(M.torso, o.torso); put(M.head, o.head);
  for (int i = 0; i < 2; i++) { put(M.upper, o.upper[i]); put(i == 1 && postures()[G.posture].prop == 2 ? M.phone : M.fore[i], o.fore[i]); }
  if (o.cupOn) put(M.cup, o.cup);
}
// The static rest copies of the upper body parts (kDyn..kMid), the same instances emit() produces at amplitude 0.
inline std::vector<Instance> restInstances(const Guest& G) { std::vector<Instance> v; emit(v, G, solve(G, 0, 0), kDyn, kMid + 1); return v; }
// Per frame: each part whose static copy the renderer hides (bounding centre nearer than kDyn, the renderer's own test) is
// emitted as a moving part. Gestures fade to the rest pose before the farthest part reaches kDyn, so the swap is exact.
inline void animate(Frame& f, const Camera& cam, float time) {
  std::vector<Instance> tmp;
  for (const Guest& G : guestsRef()) {
    if (std::fabs(G.p.x - cam.p.x) > kDyn + 3 || std::fabs(G.p.z - cam.p.z) > kDyn + 3) continue;
    float dmin = 1e9f, dmax = 0;
    for (int k = 0; k < G.parts; k++) { float d = length(G.rest[k] - cam.p); dmin = std::min(dmin, d); dmax = std::max(dmax, d); }
    if (dmin >= kDyn) continue;
    tmp.clear(); emit(tmp, G, solve(G, time, amplitude(dmax)));
    for (int k = 0; k < G.parts && k < int(tmp.size()); k++) if (length(G.rest[k] - cam.p) < kDyn) f.dynamic.push_back(tmp[k]);
  }
}

struct Seated { size_t guests = 0, tables = 0, occupied = 0, poiTables = 0, poiOccupied = 0, pairs = 0, singles = 0, trios = 0; };
inline Seated& seatedRef() { static Seated s; return s; }

// Chairs of a quays table set variant (set frame, seat centre and the way its sitter faces); see quays::detail::tableSet.
struct Chair { Vec3 c; float yaw; };
inline std::vector<Chair> chairs(int v) {
  int ts = v <= 1 ? 0 : v <= 3 ? 1 : 2; float d = ts == 1 ? 0.62f : 0.6f; int n = v == 1 ? 3 : v == 2 ? 4 : 2;
  std::vector<Chair> r;
  for (int k = 0; k < n; k++) {
    float a = n == 2 ? (k ? gd::PI * 0.5f : -gd::PI * 0.5f) : n == 3 ? (-gd::PI * 0.5f + 2 * gd::PI * k / 3) : gd::PI * 0.5f * k;
    r.push_back({{d * std::sin(a), 0, -d * std::cos(a)}, a + gd::PI});
  }
  return r;
}
inline bool onTop(int v, Vec3 q, float r) {   // q in the set frame: inside the top with margin r
  int ts = v <= 1 ? 0 : v <= 3 ? 1 : 2;
  if (ts == 1) return std::fabs(q.x) < 0.36f - r && std::fabs(q.z) < 0.36f - r;
  return std::hypot(q.x, q.z) < (ts == 0 ? 0.32f : 0.37f) - r;
}

// Seat the guests: called by quays::build after the terraces are placed. Appends meshes and instances.
inline std::pair<size_t, size_t> seat(Scene& sc, const std::vector<Item>& items, const std::vector<Venue>& venues) {
  using namespace gd;
  auto& G = guestsRef(); G.clear(); auto& PM = partsRef(); PM.clear(); Seated& st = seatedRef(); st = {};
  const auto& PS = personas();
  // detailed parts per persona (dynamic), coarse parts for the far figure
  std::vector<Mesh> cTorso, cHead, cUpper, cFore[2], cPhone; Mesh cCup = handCup(1);
  std::vector<Mesh> dTorso, dHead, dUpper, dFore[2], dPhone; Mesh dCup = handCup(0);
  for (const Persona& P : PS) {
    dTorso.push_back(torso(P, 0)); dHead.push_back(head(P, 0)); dUpper.push_back(upperArm(P, 0));
    for (int i = 0; i < 2; i++) dFore[i].push_back(forearm(P, i ? 1 : -1, 0, 0));
    dPhone.push_back(forearm(P, 1, 2, 0));
    cTorso.push_back(torso(P, 1)); cHead.push_back(head(P, 1)); cUpper.push_back(upperArm(P, 1));
    for (int i = 0; i < 2; i++) cFore[i].push_back(forearm(P, i ? 1 : -1, 0, 1));
    cPhone.push_back(forearm(P, 1, 2, 1));
  }
  uint32_t mCup = 0, mWare[kWares];
  for (int k = 0; k < kWares; k++) mWare[k] = sc.add(ware(k));
  bool partsAdded = false;
  auto addParts = [&]() {
    if (partsAdded) return;
    partsAdded = true; mCup = sc.add(dCup);
    for (size_t i = 0; i < PS.size(); i++) {
      Parts p; p.torso = sc.add(dTorso[i]); p.head = sc.add(dHead[i]); p.upper = sc.add(dUpper[i]);
      p.fore[0] = sc.add(dFore[0][i]); p.fore[1] = sc.add(dFore[1][i]); p.phone = sc.add(dPhone[i]); p.cup = mCup; PM.push_back(p);
    }
  };
  std::unordered_map<uint64_t, uint32_t> lowerCache, midCache;
  auto put = [&](uint32_t mesh, Vec3 p, float yaw, float n, float f) { sc.objects.push_back(Instance{mesh, p, yaw, {1, 1, 1}, {1, 1, 1}, n, f}); };

  // venue memory against repetition: last pairing and last single persona per venue
  std::vector<int> lastPair(venues.size() + 1, -1), lastSingle(venues.size() + 1, -1), lastPosture(venues.size() + 1, -1);
  // occupancy: about a quarter of ordinary tables, more at cafe POIs; the terrace ahead of the hero frame gets at least four
  // occupied tables (a busy corner cafe), nearest first, so the teaA candidates always have people in shot
  auto tableHash = [](const Item& it) { return uint64_t(std::llround(it.p.x * 20)) * 2654435761ull ^ uint64_t(std::llround(it.p.z * 20)) * 40503ull ^ 0x51u; };
  std::vector<char> busy(items.size(), 0);
  std::vector<std::pair<float, size_t>> heroT;
  const Vec3 hc{(kHeroX0 + kHeroX1) * 0.5f, 0, (kHeroZ0 + kHeroZ1) * 0.5f}; const float hyaw = kHeroYawDeg * PI / 180;
  for (size_t ti = 0; ti < items.size(); ti++) {
    const Item& it = items[ti]; if (it.kind != Kind::Table || it.set < 0) continue;
    bool poi = it.venue >= 0 && it.venue < int(venues.size()) && venues[it.venue].poi;
    busy[ti] = hf(tableHash(it) + 1) < (poi ? 0.43f : 0.26f);
    Vec3 d = it.p - hc; float ahead = dot(d, forward(hyaw)), side = dot(d, right(hyaw));
    if (ahead > 3 && ahead < 18 && std::fabs(side) < ahead * 0.75f) heroT.push_back({std::hypot(d.x, d.z), ti});
  }
  std::sort(heroT.begin(), heroT.end());
  { int n = 0; for (auto& [d, ti] : heroT) n += busy[ti]; for (auto& [d, ti] : heroT) if (n < 4 && !busy[ti]) { busy[ti] = 1; n++; } }
  for (size_t ti = 0; ti < items.size(); ti++) {
    const Item& it = items[ti];
    if (it.kind != Kind::Table || it.set < 0) continue;
    st.tables++;
    const Venue* V = it.venue >= 0 && it.venue < int(venues.size()) ? &venues[it.venue] : nullptr;
    bool poi = V && V->poi; if (poi) st.poiTables++;
    uint64_t h = tableHash(it);
    if (!busy[ti]) continue;
    st.occupied++; if (poi) st.poiOccupied++;
    std::vector<Chair> ch = chairs(it.set); int n = int(ch.size());
    float r = hf(h + 2); int party = n == 2 ? (r < 0.58f ? 2 : 1) : (r < 0.12f ? 3 : r < 0.68f ? 2 : 1);
    // choose chairs
    std::vector<int> pick;
    Vec3 toWater = V ? V->n * -1.f : Vec3{0, 0, -1};
    if (party == 1) {
      int best = 0; float bd = -9;
      for (int k = 0; k < n; k++) { float sy = it.yaw + ch[k].yaw; float dd = dot(forward(sy), toWater); if (dd > bd) { bd = dd; best = k; } }
      pick.push_back(hf(h + 3) < 0.7f ? best : int(hf(h + 4) * n) % n);
    } else {
      int k0 = int(hf(h + 3) * n) % n, step = (n == 4 && hf(h + 4) < 0.5f) ? 2 : 1; if (n == 2) step = 1;
      for (int k = 0; k < party; k++) pick.push_back((k0 + k * step) % n);
    }
    // who
    int vslot = V ? it.venue : int(venues.size());
    std::vector<int> who;
    if (party == 1) { int k = int(hf(h + 5) * singles().size()) % int(singles().size()); if (singles()[k] == lastSingle[vslot]) k = (k + 1) % int(singles().size()); who.push_back(singles()[k]); lastSingle[vslot] = who[0]; st.singles++; }
    else {
      int k = int(hf(h + 5) * pairings().size()) % int(pairings().size()); if (k == lastPair[vslot]) k = (k + 1) % int(pairings().size()); lastPair[vslot] = k;
      auto pr = pairings()[k]; if (hf(h + 6) < 0.5f) std::swap(pr.first, pr.second);
      who.push_back(pr.first); who.push_back(pr.second);
      if (party == 3) { int k2 = (k + 3 + int(hf(h + 7) * 5)) % int(pairings().size()); int c = pairings()[k2].first; if (c == who[0] || c == who[1]) c = pairings()[k2].second; if (c == who[0] || c == who[1]) c = (c + 1) % int(PS.size()); who.push_back(c); st.trios++; }
      else st.pairs++;
    }
    // tableware already on this table (set frame), with the lantern
    std::vector<std::pair<Vec3, float>> occ;
    if (it.set != 3) occ.push_back({{0.06f, 0, -0.05f}, 0.06f});
    size_t g0 = G.size();
    for (int m = 0; m < party; m++) {
      Guest g; g.persona = who[m]; g.table = int(ti); g.venue = it.venue; g.party = party; g.role = m;
      const Persona& P = PS[g.persona]; Dress D = dress(P.dress);
      uint64_t hg = h + 101 * uint64_t(m + 1);
      // posture: varied at a table, nothing showy for the abaya; a phone only when alone
      int choices[5] = {0, 1, 2, 3, 4}; int nc = party == 1 ? 5 : 4;
      int pz = choices[int(hf(hg + 1) * nc) % nc];
      if (D.robe && D.head == 2 && pz == 2 && hf(hg + 2) < 0.5f) pz = 1;
      if (m > 0 && pz == G[g0].posture) pz = (pz + 1 + int(hf(hg + 3) * 2)) % 4;
      if (party == 1 && pz == lastPosture[vslot]) pz = (pz + 2) % 5;
      if (party == 1) lastPosture[vslot] = pz;
      g.posture = pz; g.legs = postures()[pz].legs;
      if (D.robe && g.legs == 1 && (D.head == 2 || hf(hg + 4) < 0.5f)) g.legs = 2;
      if (pz == 1 && hf(hg + 5) < 0.5f) g.legs = 0;
      g.hand = hf(hg + 6) < 0.85f ? 1 : 0;
      for (int k = 0; k < 8; k++) g.ph[k] = 2 * PI * hf(hg + 20 + k);
      g.ph[2] = hf(hg + 30); g.ph[6] = hf(hg + 31);
      g.period = 8.f + 5.f * hf(h + 40); g.ph[0] = 2 * PI * hf(h + 41);   // shared by the table: turns alternate
      g.sipPeriod = 24.f + 16.f * hf(hg + 7);
      const Chair& C = ch[pick[m]];
      g.yaw = it.yaw + C.yaw; Vec3 wp = it.p + rot(C.c, it.yaw); g.p = {wp.x, it.p.y, wp.z};
      G.push_back(g);
    }
    // conversation geometry: turn the torso a little and the head more towards the partner (the next sitter)
    for (int m = 0; m < party && party > 1; m++) {
      Guest& g = G[g0 + m]; const Guest& o = G[g0 + (m + 1) % party];
      Vec3 q = rot(o.p - g.p, -g.yaw); float a = std::atan2(q.x, -q.z);
      g.turn = std::clamp(a * 0.22f, -0.3f, 0.3f); g.look = std::clamp(a * 0.6f, -0.85f, 0.85f) - g.turn;
    }
    for (int m = 0; m < party; m++) if (party == 1) { G[g0 + m].look = 0.25f * (hf(h + 50) - 0.5f); }
    // meshes and instances
    for (int m = 0; m < party; m++) {
      Guest& g = G[g0 + m]; const Persona& P = PS[g.persona];
      addParts();
      if (!lowerCache.count(uint64_t(g.persona) * 16 + uint64_t(g.legs))) lowerCache[uint64_t(g.persona) * 16 + uint64_t(g.legs)] = sc.add(lowerBody(P, g.legs, 0));
      g.mLower = lowerCache[uint64_t(g.persona) * 16 + uint64_t(g.legs)];
      PoseOut rest = solve(g, 0, 0);
      // coarse whole figure for the far band: shared per persona, posture and legs, facing straight ahead
      uint64_t km = uint64_t(g.persona) * 64 + uint64_t(g.posture) * 4 + uint64_t(g.legs);
      if (!midCache.count(km)) {
        Guest gz = g; gz.turn = gz.look = 0; PoseOut rz = solve(gz, 0, 0);
        Geo mid; mid.append(lowerBody(P, g.legs, 1));
        const Mesh* fm[2] = {&cFore[0][g.persona], postures()[g.posture].prop == 2 ? &cPhone[g.persona] : &cFore[1][g.persona]};
        bake(mid, gz, rz, cTorso[g.persona], cHead[g.persona], cUpper[g.persona], fm, &cCup);
        midCache[km] = mid.finish(sc);
      }
      g.mMid = midCache[km];
      put(g.mLower, g.p, g.yaw, 0, kMid + 1);
      put(g.mMid, g.p, g.yaw, kMid - 1, kFar);
      std::vector<Instance> ri = restInstances(g); g.parts = int(std::min<size_t>(7, ri.size()));
      for (int k = 0; k < g.parts; k++) {
        sc.objects.push_back(ri[k]); Vec3 lo, hi; Geo::bounds(sc.meshes[ri[k].mesh], lo, hi);
        g.rest[k] = ri[k].p + geo_detail::Rot(ri[k].yaw, ri[k].pitch, ri[k].roll)((lo + hi) * 0.5f);
      }
      // tableware in front of the sitter, clear of hands, the lantern and the other places
      uint64_t hw = h + 7001 * uint64_t(m + 1);
      const Posture& Q = postures()[g.posture];
      std::vector<int> want;
      want.push_back(Q.prop == 1 ? 5 : (P.dress <= 4 && hf(hw) < 0.55f) ? 1 : hf(hw + 1) < 0.25f ? 3 : 0);
      if (hf(hw + 2) < 0.6f) want.push_back(2);
      if (hf(hw + 3) < 0.22f) want.push_back(4);
      const Vec3 cand[8] = {{0.16f, 0, -0.45f}, {-0.16f, 0, -0.45f}, {0.0f, 0, -0.47f}, {0.24f, 0, -0.38f}, {-0.24f, 0, -0.38f}, {0.1f, 0, -0.53f}, {-0.1f, 0, -0.53f}, {0.2f, 0, -0.5f}};
      std::vector<Vec3> hands; for (int i = 0; i < 2; i++) if (Q.wrist[i].y > kTableTop) hands.push_back(rest.wrist[i] + (rest.wrist[i] - rest.elbow[i]) * (0.06f / Lf(P)));
      float chairYawLocal = g.yaw - it.yaw; Vec3 chairLocal = rot(rot(g.p - it.p, -it.yaw), 0);
      for (int wk : want) {
        float wr = wareR(wk); int start = int(hf(hw + 10 + wk) * 2);
        for (int c = 0; c < 8; c++) {
          Vec3 q = cand[(c + start) % 8]; if (Q.prop != 2 && wk == 2 && c == 0) continue;
          bool ok = true;
          for (auto& hp : hands) if (std::hypot(hp.x - q.x, hp.z - q.z) < wr + 0.05f) ok = false;
          Vec3 qs = chairLocal + rot(q, chairYawLocal); qs.y = 0;   // set frame
          if (!onTop(it.set, qs, wr + 0.01f)) ok = false;
          for (auto& [o, orr] : occ) if (std::hypot(o.x - qs.x, o.z - qs.z) < orr + wr + 0.02f) ok = false;
          if (!ok) continue;
          occ.push_back({qs, wr});
          Vec3 wpos = it.p + rot(qs, it.yaw); wpos.y = it.p.y + kTableTop;
          put(mWare[wk], wpos, it.yaw + 2 * PI * hf(hw + 20 + wk), 0, kWareFar);
          break;
        }
      }
    }
    st.guests += size_t(party);
  }
  return {st.guests, st.occupied};
}
}  // namespace pearl::quays::guests
