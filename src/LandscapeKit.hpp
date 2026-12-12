#pragma once
// Internal helpers shared by the Landscape template files. Not part of the public API.
#include "Landscape.hpp"
#include "Geo.hpp"
#include <algorithm>
#include <cmath>
namespace pearl::landscape::kit {
constexpr float PI = 3.14159265358979f;
struct Atl { float u0, v0, u1, v1; };
inline Atl atl(Leaf l) {
  switch (l) {
    case Leaf::Frond: return {2.006f, 0.006f, 2.494f, 0.494f};
    case Leaf::Ficus: return {2.506f, 0.006f, 2.994f, 0.494f};
    case Leaf::Sidra: return {2.006f, 0.506f, 2.494f, 0.994f};
    default: return {2.506f, 0.506f, 2.994f, 0.994f};
  }
}
inline Color mulc(Color c, float k) { return {c.x * k, c.y * k, c.z * k}; }
inline Color lerpc(Color a, Color b, float t) { return a + (b - a) * t; }
inline float sstep(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
inline Vec3 perpTo(Vec3 d, float ang) {
  Vec3 h = std::fabs(d.y) < 0.9f ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
  Vec3 e1 = unit(cross(d, h)), e2 = cross(d, e1);
  return e1 * std::cos(ang) + e2 * std::sin(ang);
}
inline Vec3 randDir(Rng& r) {
  float z = r.r(-1, 1), a = r.r(0, 2 * PI), q = std::sqrt(std::max(0.f, 1 - z * z));
  return {q * std::cos(a), z, q * std::sin(a)};
}

// Oriented cutout spray. root = twig end, up = growth direction, side = across. Leaves atlas u in [2,3].
// 3 columns (V fold along the midrib) x rows; normals blended with shadeN so the crown shades as a volume.
inline void card(Geo& g, Vec3 root, Vec3 up, Vec3 side, float w, float h, Leaf leaf, Color col, Vec3 shadeN, float mixN, float bend, bool mirror, int rows) {
  up = unit(up);
  side = side - up * dot(side, up);
  if (length(side) < 1e-4f) side = perpTo(up, 0.3f);
  side = unit(side);
  Vec3 front = cross(side, up);
  if (dot(front, shadeN) < 0) { side = -side; front = -front; }
  Atl a = atl(leaf);
  float fold = 0.07f * w;
  uint32_t base = uint32_t(g.m.v.size());
  for (int j = 0; j <= rows; j++) {
    float t = float(j) / rows;
    Vec3 centre = root + up * (h * t) + front * (bend * h * t * t);
    Vec3 fr = unit(front - up * (2 * bend * t));
    for (int c = 0; c < 3; c++) {
      float x = (float(c) - 1) * 0.5f;
      Vec3 p = centre + side * (x * w) + fr * (c == 1 ? fold : 0.f);
      Vec3 n = unit(fr * (1 - mixN) + shadeN * mixN + side * (x * 0.35f * (1 - mixN)));
      float uu = a.u0 + (a.u1 - a.u0) * (mirror ? 1.f - 0.5f * c : 0.5f * c);
      float vv = a.v1 + (a.v0 - a.v1) * t;
      g.vtx(p, n, uu, vv, col, Leaves);
    }
  }
  for (int j = 0; j < rows; j++)
    for (int c = 0; c < 2; c++) {
      uint32_t i00 = base + j * 3 + c, i01 = i00 + 1, i10 = i00 + 3, i11 = i10 + 1;
      g.quad4(i00, i01, i11, i10);
    }
}

// Solid (untextured) leaf mass: displaced ellipsoid, u,v in [0,1] so it is never read as a cutout.
inline void lump(Geo& g, Vec3 c, Vec3 rad, Color col, Rng& r, int S, int T, float jit) {
  uint32_t base = uint32_t(g.m.v.size());
  std::vector<float> disp(size_t(S) * (T + 1));
  for (int j = 0; j <= T; j++) for (int k = 0; k < S; k++) disp[size_t(j) * S + k] = 1 + jit * r.s();
  for (int j = 0; j <= T; j++) {
    float th = PI * j / T;
    for (int k = 0; k <= S; k++) {
      float ph = 2 * PI * k / S;
      Vec3 d{std::sin(th) * std::cos(ph), std::cos(th), std::sin(th) * std::sin(ph)};
      float dp = (j == 0 || j == T) ? 1.f : disp[size_t(j) * S + (k % S)];
      Vec3 p = c + Vec3{d.x * rad.x, d.y * rad.y, d.z * rad.z} * dp;
      Vec3 n = unit(Vec3{d.x / rad.x, d.y / rad.y, d.z / rad.z});
      g.vtx(p, n, 0.05f + 0.9f * k / S, 0.05f + 0.9f * j / T, mulc(col, 0.92f + 0.16f * float(k % 3) / 2), Leaves);
    }
  }
  for (int j = 0; j < T; j++) for (int k = 0; k < S; k++) {
    uint32_t a = base + j * (S + 1) + k, b = a + 1, c2 = a + (S + 1), d = c2 + 1;
    // quad: BL=(j+1,k+1) BR=(j+1,k) TR=(j,k) TL=(j,k+1)
    if (j == 0) g.tri3(d, c2, a); else if (j == T - 1) g.tri3(c2, a, b); else g.quad4(d, c2, a, b);
  }
}

// Tapered tube along a curved path, parallel-transport frames. radiusMod(ring, side) perturbs the radius (scales, ridges).
template <class F>
void taper(Geo& g, const std::vector<Vec3>& P, const std::vector<float>& R, int sides, Color col, Material mat, float uTiles, float vPerM, F radiusMod) {
  size_t n = P.size();
  if (n < 2) return;
  uint32_t base = uint32_t(g.m.v.size());
  Vec3 e1{}, t0 = unit(P[1] - P[0]);
  Vec3 h = std::fabs(t0.y) < 0.9f ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
  e1 = unit(cross(t0, h));
  float acc = 0;
  for (size_t i = 0; i < n; i++) {
    Vec3 t = unit(P[std::min(i + 1, n - 1)] - P[i ? i - 1 : 0]);
    e1 = e1 - t * dot(e1, t); e1 = unit(e1);
    Vec3 e2 = cross(t, e1);       // e1 x e2 = t
    if (i) acc += length(P[i] - P[i - 1]);
    float slope = i + 1 < n ? (R[i] - R[i + 1]) / std::max(1e-4f, length(P[i + 1] - P[i])) : 0.f;
    for (int k = 0; k <= sides; k++) {
      float th = 2 * PI * k / sides;
      Vec3 d = e1 * std::cos(th) + e2 * std::sin(th);
      float rr = R[i] * radiusMod(int(i), k % sides);
      g.vtx(P[i] + d * rr, unit(d + t * slope), uTiles * k / sides, acc * vPerM, col, mat);
    }
  }
  for (size_t i = 0; i + 1 < n; i++) for (int k = 0; k < sides; k++) {
    uint32_t a = base + uint32_t(i) * (sides + 1) + k, b = a + 1, d = a + (sides + 1), c = d + 1;
    g.quad4(a, b, c, d);
  }
}

struct Anchor { Vec3 p, d; };
inline void limb(Geo& g, Rng& r, Vec3 start, Vec3 dir0, float len, float r0, int depth, int sides, bool detail, Color bark, std::vector<Anchor>& anc) {
  int n = depth == 0 ? 6 : 4;
  std::vector<Vec3> P; std::vector<float> R;
  Vec3 d = unit(dir0), p = start;
  float step = len / (n - 1);
  Vec3 wob = perpTo(d, r.r(0, 2 * PI)) * r.r(0.05f, 0.2f);
  for (int i = 0; i < n; i++) {
    float t = float(i) / (n - 1);
    P.push_back(p); R.push_back(r0 * (1 - t * 0.93f) + 0.012f);
    d = unit(d + Vec3{0, depth == 0 ? 0.17f : 0.12f, 0} + wob * (i % 2 ? -0.35f : 0.35f));
    p = p + d * step;
  }
  taper(g, P, R, sides, bark, Bark, 1.5f, 0.9f, [](int, int) { return 1.0f; });
  anc.push_back({P.back(), unit(P.back() - P[n - 2])});
  if (n > 4) anc.push_back({P[n - 3], unit(P[n - 3] - P[n - 4])});
  if (depth < 2 && detail) {
    int kids = depth == 0 ? 3 : 2;
    for (int k = 0; k < kids; k++) {
      int idx = std::clamp(int((0.35f + 0.5f * (float(k) + r.f()) / kids) * (n - 1)), 1, n - 2);
      Vec3 dl = unit(P[idx + 1] - P[idx]);
      Vec3 dc = unit(dl * std::cos(r.r(0.45f, 0.95f)) + perpTo(dl, r.r(0, 2 * PI)) * std::sin(r.r(0.45f, 0.95f)) + Vec3{0, 0.25f, 0});
      limb(g, r, P[idx], dc, len * r.r(0.42f, 0.64f) * (1 - 0.2f * depth), R[idx] * 0.62f, depth + 1, std::max(4, sides - 2), detail, bark, anc);
    }
  }
}

}  // namespace pearl::landscape::kit
