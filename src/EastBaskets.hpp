#pragma once
// Hanging flower baskets and paired flags on the Pearl Boulevard east median standards (Drive 23, World Driving Tours,
// Q_8658..Q_9149; leftC26a / leftC26b crops, frames Q_8676, Q_8772, Q_8856, Q_8904, Q_9036). See docs/EastDates.md.
// The standards there are the kit double swan-neck (makeLantern kind 4, Kit::lamp[4]) dressed, at about 3.0 to 4.8 m
// above the kerb, with two balls of hot pink bougainvillea and petunia with white accents hanging on short chains from
// scrolled arms across the road, and above them a pair of small flags fanning out on angled staffs. The neck crown
// carries extra little iron curls. This header builds only that dressing, in the pole's local frame (same origin,
// yaw and uniform scale as the pole instance; necks and arms along local x), as one mesh per LOD. Portable C++26.
#include "Geo.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace pearl::eastbaskets {

// Local metres before the standards' 1.25 scale (kit swan-neck: H 8.3, neck R 0.62).
inline constexpr float kArmY = 2.92f;     // basket arms: 3.65 m above the plinth foot at 1.25
inline constexpr float kArmX = .52f;      // hook out from the pole axis, both sides along local x
inline constexpr float kBallY = 2.42f;    // flower ball centre: 3.03 m
inline constexpr float kBallR = .29f;     // ball half width: 0.73 m across at 1.25
inline constexpr float kBallH = .32f;     // ball half height: about 1 m tall with the petals and trailing stems
inline constexpr float kCollar0 = 2.84f, kCollar1 = 3.14f, kCollarR = .108f;   // pole radius there ~0.092
inline constexpr float kFlagY = 3.08f;    // staff root on the collar: 3.85 m
inline constexpr float kStaff = .95f, kLean = .61f;   // staff length and lean from vertical (35 degrees)
inline constexpr float kNeckH = 8.3f, kNeckR = .62f;  // makeLantern kind 4 geometry, for the crown curls

inline const Color kIron{.040f, .043f, .047f};
inline const Color kPink{.93f, .16f, .54f}, kMagenta{.74f, .06f, .40f}, kRose{.88f, .13f, .30f}, kWhite{.96f, .95f, .94f};
inline const Color kLeaf{.15f, .29f, .09f};
// Basket flower tag (Pearl.metal basketBloom): solid, still Leaves with U .5 and this exact V on every vertex of the
// ball and its tufts. The shader paints small world-locked blossoms over them and filters them out below a pixel.
inline constexpr float kBloomV = -24576.f;
inline const Color kMaroon{.54f, .08f, .22f}, kRed{.80f, .10f, .12f}, kBlackCloth{.06f, .06f, .07f};

struct Hash {
  uint32_t s;
  float f() { s = s * 1664525u + 1013904223u; return float(s >> 8) * (1.f / 16777216.f); }
  float r(float a, float b) { return a + (b - a) * f(); }
};
inline Color mix(Color a, Color b, float t) { return a + (b - a) * t; }

// Three-sided wire along a polyline with shared rings (no caps): 3n vertices, 6(n-1) triangles.
inline void wire(Geo& g, const std::vector<Vec3>& P, float r, Color c) {
  if (P.size() < 2) return;
  const uint32_t b = uint32_t(g.m.v.size());
  for (size_t i = 0; i < P.size(); ++i) {
    const Vec3 t = unit(P[std::min(i + 1, P.size() - 1)] - P[i ? i - 1 : 0]);
    Vec3 a = std::fabs(t.z) < .9f ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
    const Vec3 e1 = unit(cross(t, a)), e2 = cross(t, e1);
    for (int k = 0; k < 3; ++k) {
      const float ang = 2.0943951f * float(k);
      const Vec3 n = e1 * std::cos(ang) + e2 * std::sin(ang);
      g.vtx(P[i] + n * r, n, .5f, .5f, c, Metal);
    }
  }
  for (uint32_t i = 0; i + 1 < uint32_t(P.size()); ++i)
    for (uint32_t k = 0; k < 3; ++k) {
      const uint32_t a0 = b + 3 * i + k, a1 = b + 3 * i + (k + 1) % 3, c0 = a0 + 3, c1 = a1 + 3;
      g.tri3(a0, a1, c1); g.tri3(a0, c1, c0);
    }
}
// Inward spiral in the x-y plane (z = 0) about c: radius r0 -> r1 over turns, starting at angle a0, counter-clockwise.
inline std::vector<Vec3> spiral(Vec3 c, float r0, float r1, float a0, float turns, int n, float sx = 1.f) {
  std::vector<Vec3> p;
  for (int i = 0; i < n; ++i) {
    const float t = float(i) / float(n - 1), a = a0 + 6.2831853f * turns * t, r = r0 + (r1 - r0) * t;
    p.push_back({c.x + sx * r * std::cos(a), c.y + r * std::sin(a), c.z});
  }
  return p;
}
// Lumpy ball with shared vertices (poles single): 2 + slices (stacks - 1) vertices. Solid Leaves, v near 0: still.
inline void ball(Geo& g, Vec3 c, Vec3 rad, int slices, int stacks, Hash& h, float pinkShare) {
  const uint32_t b = uint32_t(g.m.v.size());
  auto col = [&](float y) {
    const float k = h.f();
    if (k < pinkShare) return mix(kMagenta, kRose, h.f()) * h.r(.8f, 1.f);
    return mix(kLeaf, kLeaf * 1.3f, h.f()) * (y < 0 ? .85f : 1.f);
  };
  g.vtx(c - Vec3{0, rad.y, 0}, {0, -1, 0}, .5f, kBloomV, col(-1), Leaves);
  for (int j = 1; j < stacks; ++j) {
    const float a = -1.5707963f + 3.1415927f * float(j) / float(stacks), y = std::sin(a), rr = std::cos(a);
    for (int i = 0; i < slices; ++i) {
      const float p = 6.2831853f * float(i) / float(slices), lump = h.r(.9f, 1.08f);
      const Vec3 n = unit(Vec3{rr * std::cos(p) / rad.x, y / rad.y, rr * std::sin(p) / rad.z});
      g.vtx(c + Vec3{rad.x * rr * std::cos(p), rad.y * y, rad.z * rr * std::sin(p)} * lump, n, .5f, kBloomV, col(y), Leaves);
    }
  }
  g.vtx(c + Vec3{0, rad.y, 0}, {0, 1, 0}, .5f, kBloomV, col(1), Leaves);
  const uint32_t top = uint32_t(g.m.v.size() - 1), S = uint32_t(slices);
  auto at = [&](int j, int i) { return b + 1 + uint32_t(j - 1) * S + uint32_t((i % slices + slices) % slices); };
  for (int i = 0; i < slices; ++i) g.tri3(b, at(1, i), at(1, i + 1));   // CCW from outside (+z is left of +x seen from +x)
  for (int j = 1; j + 1 < stacks; ++j)
    for (int i = 0; i < slices; ++i) {
      const uint32_t a0 = at(j, i), a1 = at(j, i + 1), c0 = at(j + 1, i), c1 = at(j + 1, i + 1);
      g.tri3(a0, c1, a1); g.tri3(a0, c0, c1);
    }
  for (int i = 0; i < slices; ++i) g.tri3(top, at(stacks - 1, i + 1), at(stacks - 1, i));
}
// Core and tuft layout per LOD (the regression in tests/EastBasketsTest.cpp walks the mesh with these).
inline constexpr int coreSlices(int lod) { return lod ? 7 : 10; }
inline constexpr int coreStacks(int lod) { return lod ? 5 : 7; }
inline constexpr int tuftCount(int lod) { return lod ? 14 : 50; }
inline constexpr float kCoreScale = .93f;   // core ellipsoid scale; vertex lumps .9..1.08 on top: .84..1.0 of rad
// Ellipsoid scales of a tuft's fan centre and its embedded corners. The faceted core never dips below about .78 (LOD0)
// or .72 (LOD1) of rad, so both stay buried with a margin.
inline constexpr float tuftRoot(int lod) { return lod ? .52f : .62f; }
inline constexpr float tuftEmbed(int lod) { return lod ? .64f : .72f; }
// One rooted tuft: a five-lobed fan whose centre sits well inside the core and whose crown curls up through the
// surface. Two or three corners stay embedded in the core and the rest rise just past it (1.02..1.10 of rad), so
// every lobe grows out of the ball with no sky under it. d is the direction on the unit sphere about c, ang the lobe
// spread in radians, drop how far the exposed corners trail down. 6 vertices, 5 triangles, CCW about d.
inline void tuft(Geo& g, Vec3 c, Vec3 rad, Vec3 d, float ang, float drop, int lod, Color col, Hash& h) {
  auto at = [&](Vec3 u, float k) { return c + Vec3{u.x * rad.x, u.y * rad.y, u.z * rad.z} * k; };
  auto normal = [&](Vec3 u) { return unit(Vec3{u.x / rad.x, u.y / rad.y, u.z / rad.z}); };
  const Vec3 a = std::fabs(d.y) < .9f ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
  const Vec3 t1 = unit(cross(d, a)), t2 = cross(d, t1);
  const uint32_t ctr = g.vtx(at(d, tuftRoot(lod)), normal(d), .5f, kBloomV, col * 1.06f, Leaves);
  const float a0 = h.r(0, 6.2831853f);
  const int j0 = int(h.f() * 5.f) % 5;
  const bool three = h.f() < .5f;
  for (int k = 0; k < 5; ++k) {
    const int j = (k - j0 + 5) % 5;
    const bool embedded = j == 0 || j == 2 || (three && j == 4);
    const float phi = a0 + 1.2566371f * float(k) + h.r(-.3f, .3f), s = ang * h.r(.6f, 1.f);
    const Vec3 u = unit(d + (t1 * std::cos(phi) + t2 * std::sin(phi)) * s);
    Vec3 p = at(u, embedded ? tuftEmbed(lod) : h.r(1.02f, 1.1f));
    if (!embedded) p.y -= drop * h.r(.6f, 1.f);
    g.vtx(p, normal(u), .5f, kBloomV, col * h.r(.88f, 1.f), Leaves);
  }
  for (uint32_t k = 0; k < 5; ++k) g.tri3(ctr, ctr + 1 + k, ctr + 1 + (k + 1) % 5);
}
// Flower ball hanging at x = sg * kArmX: lumpy core, small raspberry and magenta tufts rooted in it with dark leaf
// tufts at the rim and below (trailing), a few white ones. The blossoms themselves are the shader's (kBloomV).
inline void basket(Geo& g, float sg, int lod, uint32_t seed) {
  Hash h{seed};
  const Vec3 c{sg * kArmX, kBallY, 0}, rad{kBallR, kBallH, kBallR};
  ball(g, c, rad * kCoreScale, coreSlices(lod), coreStacks(lod), h, lod ? .8f : .6f);
  const int n = tuftCount(lod);
  const float size = lod ? .15f : .062f;
  for (int i = 0; i < n; ++i) {
    const float y = 1.f - 2.f * (float(i) + .5f) / float(n), rr = std::sqrt(std::max(0.f, 1.f - y * y)), phi = 2.3999632f * float(i) + float(seed & 7);
    const Vec3 d{rr * std::cos(phi), y, rr * std::sin(phi)};
    const float drop = y < -.35f ? .05f * (-y - .35f) / .65f : 0.f;   // trailing stems below the ball
    const float k = h.f();
    const bool rim = std::fabs(d.y) < .45f || y < -.6f;   // leaf tufts mostly round the silhouette and underneath
    const Color col = k < .12f ? kWhite : k < (rim ? .27f : .14f) ? kLeaf * h.r(.7f, 1.1f) : k < .55f ? mix(kRose, kMagenta, h.f())
                                                                        : mix(kPink, kMagenta, h.f() * .8f);
    tuft(g, c, rad, d, size * h.r(.85f, 1.15f) / kBallR, drop, lod, col, h);
  }
  // chains: three from the hook to a ring hidden in the ball top (LOD0); one hanger rod at LOD1
  const Vec3 hook{sg * kArmX, kArmY - .04f, 0};
  if (lod == 0) {
    for (int k = 0; k < 3; ++k) {
      const float a = 1.5707963f + 2.0943951f * float(k);
      wire(g, {hook, c + Vec3{.15f * std::cos(a), kBallH * .8f, .15f * std::sin(a)}}, .006f, kIron);
    }
  } else wire(g, {hook + Vec3{0, .04f, 0}, c + Vec3{0, kBallH * .7f, 0}}, .02f, kIron);
}
// Small flag on the staff leaning out to sg: hoist along the staff, fly outward and down, a light ripple.
// kind 0: Qatar (white hoist band, nine-point serration, maroon field); 1: red, white and black bands.
inline void flag(Geo& g, float sg, int kind, int lod) {
  const Vec3 root{sg * .07f, kFlagY, 0}, u{sg * std::sin(kLean), std::cos(kLean), 0}, v{sg * std::cos(kLean), -std::sin(kLean), 0};
  const float hoist0 = .36f, hoist1 = .96f, fly = .42f;
  auto P = [&](float hh, float ff) {   // hh 0 bottom .. 1 top of the hoist, ff 0 at the staff .. 1 at the fly end
    const float z = lod ? 0.f : .03f * std::sin(ff * 5.f + hh * 2.f) * ff;
    return root + u * (kStaff * (hoist0 + (hoist1 - hoist0) * hh)) + v * (fly * ff) + Vec3{0, 0, z};
  };
  // a quad in flag space, wound to face +z on the +x side (mirrored side flips the winding)
  auto Q = [&](float h0, float f0, float h1, float f1, Color c) {
    if (sg > 0) g.quad(P(h0, f0), P(h0, f1), P(h1, f1), P(h1, f0), c, Cloth, .5f, .5f);
    else g.quad(P(h0, f0), P(h1, f0), P(h1, f1), P(h0, f1), c, Cloth, .5f, .5f);
  };
  auto T = [&](Vec3 a, Vec3 b, Vec3 c, Color col) { if (sg > 0) g.tri(a, b, c, col, Cloth); else g.tri(a, c, b, col, Cloth); };
  const int cols = lod ? 1 : 3;
  if (kind == 0) {
    const float w0 = .30f, w1 = .40f;   // white band to the serration roots, serration tips
    Q(0, 0, 1, w0, kWhite);
    for (int i = 0; i < cols; ++i) Q(0, w1 + (1 - w1) * float(i) / float(cols), 1, w1 + (1 - w1) * float(i + 1) / float(cols), kMaroon);
    const int teeth = lod ? 3 : 9;
    for (int k = 0; k < teeth; ++k) {   // white points into the maroon
      const float a = float(k) / float(teeth), b = float(k + 1) / float(teeth), m = .5f * (a + b);
      T(P(a, w0), P(b, w0), P(m, w1), kWhite);
      T(P(b, w0), P(b, w1), P(m, w1), kMaroon);
      T(P(a, w0), P(m, w1), P(a, w1), kMaroon);
    }
  } else {
    const Color band[3] = {kBlackCloth, kWhite, kRed};   // bottom to top along the hoist
    for (int b = 0; b < 3; ++b)
      for (int i = 0; i < cols; ++i) Q(float(b) / 3, float(i) / float(cols), float(b + 1) / 3, float(i + 1) / float(cols), band[b]);
  }
  wire(g, {root, root + u * kStaff}, lod ? .02f : .013f, kIron);
  if (lod == 0) { g.sphere(root + u * (kStaff + .03f), {.03f, .03f, .03f}, kIron, Metal, 6, 4); }
}
// Collar band round the pole carrying both arms and both staffs.
inline void collar(Geo& g, int sides) {
  const uint32_t b = uint32_t(g.m.v.size());
  for (int k = 0; k < sides; ++k) {
    const float a = 6.2831853f * float(k) / float(sides);
    const Vec3 n{std::cos(a), 0, std::sin(a)};
    g.vtx(Vec3{0, kCollar0, 0} + n * kCollarR, n, .5f, .5f, kIron, Metal);
    g.vtx(Vec3{0, kCollar1, 0} + n * kCollarR, n, .5f, .5f, kIron, Metal);
  }
  for (uint32_t k = 0; k < uint32_t(sides); ++k) {
    const uint32_t a0 = b + 2 * k, a1 = b + 2 * ((k + 1) % uint32_t(sides));
    g.tri3(a0, a0 + 1, a1 + 1); g.tri3(a0, a1 + 1, a1);
  }
}
// A point on the kit swan neck (swanLamp): parameter a 0 at the pole top .. pi at the pendant drop.
inline Vec3 neck(float sg, float a) {
  return {sg * (kNeckR - kNeckR * std::cos(a)), kNeckH - .05f + 1.05f * kNeckR * std::sin(a) + .18f * std::sin(a * .5f), 0};
}

// The dressing, lod 0 (near, 0..95 m) or 1 (far, 89..420 m).
inline Mesh dressing(int lod) {
  Geo g;
  collar(g, lod ? 6 : 10);
  for (int s = 0; s < 2; ++s) {
    const float sg = s ? 1.f : -1.f;
    // scrolled arm: straight bar with a small upturn at the hook, a C-scroll brace under it (LOD0)
    wire(g, {{sg * .09f, kArmY, 0}, {sg * .30f, kArmY + .01f, 0}, {sg * kArmX, kArmY + .02f, 0}, {sg * (kArmX + .05f), kArmY + .07f, 0}}, lod ? .022f : .016f, kIron);
    if (lod == 0) {
      std::vector<Vec3> sc{{sg * .1f, kArmY - .30f, 0}};
      for (Vec3 p : spiral({sg * .25f, kArmY - .12f, 0}, .12f, .03f, -2.36f, 1.05f, 13, sg)) sc.push_back(p);
      wire(g, sc, .010f, kIron);
      wire(g, {{sg * kArmX, kArmY + .02f, 0}, {sg * kArmX, kArmY - .045f, 0}}, .008f, kIron);   // hook
      // crown curl hanging inside the outer arc of each neck
      const Vec3 p0 = neck(sg, 2.35f), c{p0.x - sg * .03f, p0.y - .16f, 0};
      wire(g, spiral(c, .16f, .035f, std::atan2(.16f, .03f), .9f, 12, sg), .011f, kIron);
      // and a small curl on the rising side under the existing scroll
      const Vec3 q0 = neck(sg, .95f), cq{q0.x + sg * .02f, q0.y - .12f, 0};
      wire(g, spiral(cq, .11f, .03f, std::atan2(.12f, -.02f), .85f, 10, sg), .010f, kIron);
    }
    basket(g, sg, lod, 40u + uint32_t(s) * 17u);
    flag(g, sg, s, lod);
  }
  return std::move(g.m);
}
inline size_t bytes(const Mesh& m) { return m.v.size() * sizeof(Vertex) + m.i.size() * sizeof(uint32_t); }
inline constexpr float kNear0 = 0, kNear1 = 95, kFar0 = 89, kFar1 = 420;   // the pole's own bands, far end shortened
}  // namespace pearl::eastbaskets
