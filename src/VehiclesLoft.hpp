#pragma once
// Section loft and smooth curves for the vehicle bodies (header only, depends on Geo.hpp).
#include "Geo.hpp"
#include <algorithm>
#include <functional>
namespace pearl::veh {

// Monotone cubic (PCHIP) through keys sorted by x. Flat outside the key range.
struct Curve {
  std::vector<std::pair<float, float>> k;
  Curve() = default;
  Curve(std::initializer_list<std::pair<float, float>> l) : k(l) {}
  float operator()(float t) const {
    int n = int(k.size());
    if (n == 0) return 0;
    if (n == 1 || t <= k[0].first) return k[0].second;
    if (t >= k[n - 1].first) return k[n - 1].second;
    int i = 0; while (i + 2 < n && t > k[i + 1].first) ++i;
    auto h = [&](int j) { return k[j + 1].first - k[j].first; };
    auto dl = [&](int j) { return (k[j + 1].second - k[j].second) / std::max(1e-6f, h(j)); };
    auto tangent = [&](int j) {
      if (j == 0) return dl(0);
      if (j == n - 1) return dl(n - 2);
      float a = dl(j - 1), b = dl(j);
      if (a * b <= 0) return 0.f;
      float w1 = 2 * h(j) + h(j - 1), w2 = h(j) + 2 * h(j - 1);
      return (w1 + w2) / (w1 / a + w2 / b);
    };
    float hh = h(i), s = (t - k[i].first) / hh, s2 = s * s, s3 = s2 * s;
    float m0 = tangent(i) * hh, m1 = tangent(i + 1) * hh;
    return (2 * s3 - 3 * s2 + 1) * k[i].second + (s3 - 2 * s2 + s) * m0 + (-2 * s3 + 3 * s2) * k[i + 1].second + (s3 - s2) * m1;
  }
};

struct P2 { float x, y; };
struct Station { float z = 0; std::vector<P2> half; };   // right half ring, first and last point on the centre plane x=0
struct Seg { int target = 0; Material mat = Paint; Color col{1, 1, 1}; };   // target -1 skips the quad
using SegFn = std::function<Seg(int stationInterval, int seg)>;

inline Vec3 mix3(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
inline float smooth01(float t) { t = std::max(0.f, std::min(1.f, t)); return t * t * (3 - 2 * t); }

// Closed ring lofted through stations (increasing z): half ring is mirrored in x. Quads go to targets[seg.target].
inline void loft(std::vector<Geo*> targets, const std::vector<Station>& st, const SegFn& fn, bool capFront, bool capBack, Color capCol = {1, 1, 1}, Material capMat = Paint, int capTarget = 0) {
  int n = int(st.size()); if (n < 2) return;
  int h = int(st[0].half.size()); if (h < 3) return;
  int M = 2 * (h - 1);
  auto pt = [&](int i, int k) -> Vec3 {
    k = ((k % M) + M) % M; const auto& hf = st[i].half;
    if (k < h) return {hf[k].x, hf[k].y, st[i].z};
    int j = M - k; return {-hf[j].x, hf[j].y, st[i].z};
  };
  std::vector<Vec3> nrm(size_t(n) * M);
  for (int i = 0; i < n; i++) {
    float cy = 0; for (int k = 0; k < h; k++) cy += st[i].half[k].y; cy /= h;
    for (int k = 0; k < M; k++) {
      Vec3 dz = pt(std::min(n - 1, i + 1), k) - pt(std::max(0, i - 1), k);
      Vec3 dr = pt(i, k + 1) - pt(i, k - 1);
      Vec3 nn = cross(dz, dr); float l = length(nn);
      Vec3 p = pt(i, k), radial = unit(Vec3{p.x, p.y - cy, 0});
      if (l < 1e-9f) nn = radial; else { nn = nn / l; if (dot(nn, radial) < 0 && (std::fabs(radial.x) + std::fabs(radial.y)) > 1e-4f) nn = -nn; }
      nrm[size_t(i) * M + k] = nn;
    }
  }
  // consistent orientation: flip ring normals that disagree with the radial direction by sampling a few well-conditioned points
  std::vector<float> arc(size_t(n) * (M + 1));
  for (int i = 0; i < n; i++) { float a = 0; arc[size_t(i) * (M + 1)] = 0; for (int k = 0; k < M; k++) { a += length(pt(i, k + 1) - pt(i, k)); arc[size_t(i) * (M + 1) + k + 1] = a; } }
  for (int i = 0; i + 1 < n; i++) {
    for (int k = 0; k < M; k++) {
      int sIdx = k < h - 1 ? k : M - 1 - k;
      Seg s = fn(i, sIdx); if (s.target < 0 || s.target >= int(targets.size())) continue;
      Geo& g = *targets[s.target];
      int ii[4] = {i, i, i + 1, i + 1}, kk[4] = {k, k + 1, k + 1, k};
      Vec3 P[4], N[4]; uint32_t id[4];
      for (int q = 0; q < 4; q++) { P[q] = pt(ii[q], kk[q]); N[q] = nrm[size_t(ii[q]) * M + ((kk[q]) % M)]; }
      Vec3 gn = cross(P[1] - P[0], P[2] - P[0]) + cross(P[2] - P[0], P[3] - P[0]);
      if (length(gn) < 1e-10f) continue;
      bool flip = dot(gn, N[0] + N[1] + N[2] + N[3]) < 0;
      for (int q = 0; q < 4; q++) id[q] = g.vtx(P[q], N[q], arc[size_t(ii[q]) * (M + 1) + kk[q]], P[q].z, s.col, s.mat);
      if (!flip) { g.tri3(id[0], id[1], id[2]); g.tri3(id[0], id[2], id[3]); }
      else { g.tri3(id[0], id[2], id[1]); g.tri3(id[0], id[3], id[2]); }
    }
  }
  auto cap = [&](int i, float dir) {
    Geo& g = *targets[capTarget]; Vec3 c{0, 0, 0}; for (int k = 0; k < M; k++) c += pt(i, k) / float(M); 
    Vec3 nn{0, 0, dir}; uint32_t cid = g.vtx(c, nn, 0, 0, capCol, capMat);
    std::vector<uint32_t> ring(M); for (int k = 0; k < M; k++) { Vec3 p = pt(i, k); ring[k] = g.vtx(p, nn, p.x, p.y, capCol, capMat); }
    for (int k = 0; k < M; k++) {
      Vec3 a = pt(i, k), b = pt(i, k + 1); Vec3 gn = cross(b - c, a - c);   // test winding against dir
      uint32_t a0 = ring[k], b0 = ring[(k + 1) % M];
      if (length(gn) < 1e-10f) continue;
      if (dot(cross(a - c, b - c), nn) > 0) g.tri3(cid, a0, b0); else g.tri3(cid, b0, a0);
    }
  };
  if (capFront) cap(0, -1.f);
  if (capBack) cap(n - 1, 1.f);
}

// Mesh helpers
inline void bakeTranslate(Mesh& m, Vec3 t) { for (auto& v : m.v) v.p += t; }
inline void appendMesh(Mesh& dst, const Mesh& src) { Geo g; g.m = std::move(dst); g.append(src); dst = std::move(g.m); }
}
