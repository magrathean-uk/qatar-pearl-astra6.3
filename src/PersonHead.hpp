#pragma once
// PersonHead: sculpted adult heads for the walkers (src/StreetLifeModels.cpp) and the seated quay guests (src/QuayGuests.hpp).
// Private to those two builders; portable C++20, Geo.hpp only. docs/Faces.md.
// One continuous skin surface (star shaped about the head centre, so every other part can be measured against it), small
// features mounted on that surface (relaxed eyes and lids, brows, a bridged nose, discrete lips, ears), hair as a tapered
// shell with the ears left free, beards and stubble, angled sunglasses, and head cloth (ghutra with a double agal, shayla,
// cap) as one draped sheet with a real face opening. Base frame: head centre at the origin, faces -z, +y up, metres;
// Spec::size scales the base head to each builder's anchors. Same materials as before (Cloth, Glass, Metal), no textures.
#include "Geo.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace pearl::personhead {
constexpr float PI = 3.14159265358979f;
enum Part { PSkin, PEyes, PBrows, PNose, PLips, PEars, PHair, PBeard, PCover, PBand, PGlasses, PCount };
struct Spec {
  Color skin{0.63f, 0.46f, 0.34f}, hair{0.05f, 0.04f, 0.035f}, beardC{0.05f, 0.04f, 0.035f}, cover{0.95f, 0.95f, 0.93f}, band{0.03f, 0.03f, 0.03f};
  int hair_ = 1;          // 0 none (covered), 1 short crop, 2 short with a side parting, 3 long, drawn back to a low bun, 4 close crop (under a cap)
  int wear = 0;           // head cover: 0 none, 1 ghutra and double agal, 2 shayla, 3 peaked cap
  int beard = 0;          // 0 clean shaven, 1 short full beard, 2 full grey beard, 3 moustache, 4 stubble, 5 stubble and moustache
  bool glasses = false, female = false;
  Vec3 size{1, 1, 1};     // scales the base head (radii 0.077 x 0.108 x 0.096 m)
  float drop = 0.205f;    // head cloth falls this far below the head centre (final frame)
  Vec3 dropR{0.185f, 0, 0.15f};   // half widths of the cloth's lower edge (final frame)
  int q = 0;              // 0 detailed, 1 coarse
};
struct Built { std::array<std::array<size_t, 2>, PCount> tri{}; Vec3 eye[2], noseTip, mouth, chin, top; };

namespace hd {
inline float sq(float x) { return x * x; }
inline float ss(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
inline float gs(float x, float y) { return std::exp(-(x * x + y * y)); }
inline Color mix(Color a, Color b, float t) { return a + (b - a) * t; }
inline Color mul(Color a, Color b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
constexpr float A = 0.077f, B = 0.108f, C = 0.096f;
inline Vec3 dirOf(float th, float ph) { return {std::sin(th) * std::cos(ph), std::sin(ph), -std::cos(th) * std::cos(ph)}; }
// Skin radius along unit direction d: an egg shaped skull with a narrower jaw, then the face sculpted in metres.
inline float radius(Vec3 d) {
  float down = ss(0.f, -0.9f, d.y), front = ss(0.1f, 0.75f, -d.z), back = ss(0.f, 0.6f, d.z);
  float ax = A * (1 - 0.19f * down * (0.35f + 0.65f * front)) * (1 + 0.035f * back * ss(-0.3f, 0.3f, d.y));
  float az = d.z < 0 ? C * (1 - 0.04f * down) : C * (1.05f - 0.2f * ss(-0.2f, -0.8f, d.y));
  float r = 1 / std::sqrt(sq(d.x / ax) + sq(d.y / B) + sq(d.z / az));
  float x = d.x * r, y = d.y * r, ax_ = std::fabs(x), disp = 0;
  disp += front * 0.0032f * std::exp(-sq((y - 0.024f) / 0.009f)) * ss(0.066f, 0.03f, ax_);   // brow ridge
  disp -= front * 0.0042f * gs((ax_ - 0.031f) / 0.015f, (y - 0.004f) / 0.0105f);              // eye sockets
  disp += front * 0.0028f * gs((ax_ - 0.046f) / 0.016f, (y + 0.02f) / 0.014f);                // cheekbones
  disp += front * 0.0045f * gs(x / 0.026f, (y + 0.056f) / 0.018f);                            // muzzle round the mouth
  disp += front * 0.0055f * gs(x / 0.019f, (y + 0.09f) / 0.012f);                             // chin
  disp -= 0.0018f * gs((ax_ - 0.066f) / 0.012f, (y - 0.032f) / 0.016f);                       // temples
  return r + disp;
}
inline Vec3 skinAt(float th, float ph) { Vec3 d = dirOf(th, ph); return d * radius(d); }
inline Vec3 normalAt(float th, float ph) {
  const float e = 0.004f;
  Vec3 a = skinAt(th + e, ph) - skinAt(th - e, ph), b = skinAt(th, ph + e) - skinAt(th, ph - e);
  Vec3 n = cross(a, b); if (std::fabs(std::cos(ph)) < 1e-3f) n = dirOf(th, ph);
  n = unit(n); if (dot(n, dirOf(th, ph)) < 0) n = -n; return n;
}
inline void angles(Vec3 q, float& th, float& ph) { Vec3 d = unit(q); th = std::atan2(d.x, -d.z); ph = std::asin(std::clamp(d.y, -1.f, 1.f)); }
// Point on the face whose x and y (base frame) are given, its outward normal; the surface is star shaped so this converges.
inline Vec3 front(float x, float y, Vec3* n = nullptr) {
  float th = std::asin(std::clamp(x / A, -0.99f, 0.99f)), ph = std::asin(std::clamp(y / B, -0.99f, 0.99f));
  for (int it = 0; it < 6; it++) {
    Vec3 p = skinAt(th, ph); float e = 0.002f;
    Vec3 dt = (skinAt(th + e, ph) - skinAt(th - e, ph)) / (2 * e), dp = (skinAt(th, ph + e) - skinAt(th, ph - e)) / (2 * e);
    float ex = x - p.x, ey = y - p.y, det = dt.x * dp.y - dt.y * dp.x; if (std::fabs(det) < 1e-9f) break;
    th += (ex * dp.y - ey * dp.x) / det; ph += (dt.x * ey - dt.y * ex) / det;
  }
  if (n) *n = normalAt(th, ph);
  return skinAt(th, ph);
}
inline Vec3 on(float x, float y, float off) { Vec3 n; Vec3 p = front(x, y, &n); return p + n * off; }
inline float yToPhi(float y) { return std::asin(std::clamp(y / 0.104f, -0.999f, 0.999f)); }
inline float table(const float (*t)[2], int n, float x) {
  if (x <= t[0][0]) return t[0][1];
  for (int i = 1; i < n; i++) if (x <= t[i][0]) { float u = (x - t[i - 1][0]) / (t[i][0] - t[i - 1][0]); return t[i - 1][1] + (t[i][1] - t[i - 1][1]) * u; }
  return t[n - 1][1];
}
// Rows of points (base frame) stitched into quads; a missing vertex (exists false) leaves the quad out, or a corner triangle
// when three of its corners exist. Normals by central differences over the grid, pointed away from the head's axis.
struct Sheet {
  std::vector<std::vector<Vec3>> p, h; std::vector<std::vector<Color>> c; std::vector<std::vector<char>> ok; bool wrap = false;   // h: optional centres the normals point away from
  void row(std::vector<Vec3> r, std::vector<Color> cr, std::vector<char> e = {}) { if (e.empty()) e.assign(r.size(), 1); p.push_back(std::move(r)); c.push_back(std::move(cr)); ok.push_back(std::move(e)); }
};
inline Vec3 outward(Vec3 q) { return q.y < -0.07f ? Vec3{q.x, 0.25f * (q.y + 0.07f), q.z} : q; }
inline void emit(Geo& g, const Sheet& s, Material mat, Vec3 size, Vec3 o) {
  int R = int(s.p.size()); if (R < 2) return; int N = int(s.p[0].size());
  auto has = [&](int r, int k) { return r >= 0 && r < R && k >= 0 && k < N && s.ok[r][k]; };
  auto wk = [&](int k) { return s.wrap ? (k + N - 1) % (N - 1) : k; };   // wrapped sheets repeat the seam column
  std::vector<std::vector<uint32_t>> id(R, std::vector<uint32_t>(N, 0));
  for (int r = 0; r < R; r++) for (int k = 0; k < N; k++) {
    if (!s.ok[r][k]) continue;
    Vec3 P = s.p[r][k];
    auto at = [&](int rr, int kk) -> const Vec3* { if (s.wrap) { if (kk < 0) kk = N - 2; if (kk >= N) kk = 1; } return has(rr, kk) ? &s.p[rr][kk] : nullptr; };
    const Vec3 *l = at(r, k - 1), *rt = at(r, k + 1), *u = at(r - 1, k), *d = at(r + 1, k);
    Vec3 tc = (rt ? *rt : P) - (l ? *l : P), tr = (d ? *d : P) - (u ? *u : P);
    Vec3 n = cross(tc, tr); Vec3 h = s.h.empty() ? outward(P) : P - s.h[r][k];
    if (length(n) < 1e-10f) n = h;
    n = unit(n); if (dot(n, h) < 0) n = -n;
    Vec3 nf = unit(Vec3{n.x / size.x, n.y / size.y, n.z / size.z});
    id[r][k] = g.vtx(o + Vec3{P.x * size.x, P.y * size.y, P.z * size.z}, nf, float(k) / std::max(1, N - 1), float(r) / (R - 1), s.c[r][k], mat);
  }
  (void)wk;
  auto tri = [&](uint32_t a, uint32_t b, uint32_t c) {
    Vec3 fn = cross(g.m.v[b].p - g.m.v[a].p, g.m.v[c].p - g.m.v[a].p); if (length(fn) < 1e-9f) return;
    if (dot(fn, g.m.v[a].n + g.m.v[b].n + g.m.v[c].n) < 0) std::swap(b, c);
    g.tri3(a, b, c);
  };
  int K = N - 1;
  for (int r = 0; r + 1 < R; r++) for (int k = 0; k < K + (s.wrap ? 0 : 0); k++) {
    int k1 = k + 1; bool a = has(r, k), b = has(r, k1), c = has(r + 1, k1), d = has(r + 1, k);
    if (a && b && c && d) { tri(id[r][k], id[r + 1][k], id[r][k1]); tri(id[r][k1], id[r + 1][k], id[r + 1][k1]); }
    else if (a && b && c) tri(id[r][k], id[r + 1][k1], id[r][k1]);
    else if (a && b && d) tri(id[r][k], id[r + 1][k], id[r][k1]);
    else if (a && c && d) tri(id[r][k], id[r + 1][k], id[r + 1][k1]);
    else if (b && c && d) tri(id[r][k1], id[r + 1][k], id[r + 1][k1]);
  }
}
// hairline height (base frame y) against |azimuth| in degrees: high brow, temples, over the ears, behind them, the nape
constexpr float kHairline[][2] = {{0, 0.062f}, {30, 0.058f}, {55, 0.041f}, {72, 0.03f}, {84, 0.033f}, {100, 0.034f}, {114, 0.012f}, {136, -0.03f}, {180, -0.058f}};
// upper edge of a beard (y) against |azimuth| in degrees: under the lower lip, round the mouth, the cheek line, the sideburn
constexpr float kBeardTop[][2] = {{0, -0.07f}, {12, -0.069f}, {20, -0.066f}, {28, -0.052f}, {36, -0.038f}, {50, -0.026f}, {70, -0.012f}, {88, 0.004f}, {100, 0.006f}};
constexpr float kEyeX = 0.031f, kEyeY = 0.004f, kMouthY = -0.053f;
}  // namespace hd

// Signed gap (base metres) of a final-frame point p from the skin of a head built at origin o: positive outside.
inline float skinGap(const Spec& s, Vec3 o, Vec3 p) {
  Vec3 q = p - o; q = {q.x / s.size.x, q.y / s.size.y, q.z / s.size.z};
  float L = length(q); if (L < 1e-6f) return -1; Vec3 d = q / L; return L - hd::radius(d);
}

// Build the head with its centre at o (final frame). Returns the triangle ranges of each part and the face landmarks.
inline Built build(Geo& g, const Spec& s, Vec3 o) {
  using namespace hd;
  Built B; const bool Q = s.q == 0; const Vec3 S = s.size;
  auto F = [&](Vec3 p) { return o + Vec3{p.x * S.x, p.y * S.y, p.z * S.z}; };
  auto begin = [&](Part p) { B.tri[p][0] = g.m.i.size() / 3; };
  auto end = [&](Part p) { B.tri[p][1] = g.m.i.size() / 3; };
  const Color sk = s.skin;
  const bool covered = s.wear == 1 || s.wear == 2, man = !s.female;
  const float stubble = !man ? 0.f : s.beard == 4 || s.beard == 5 ? 0.2f : s.beard == 0 || s.beard == 3 ? 0.07f : 0.12f;
  const Color shadow = mix(sk, s.beardC, 0.85f);
  // ---------------------------------------------------------------- skin: one continuous surface, denser over the face
  begin(PSkin);
  {
    Sheet sh; sh.wrap = !covered;
    int N = covered ? (Q ? 10 : 6) : (Q ? 12 : 8);
    std::vector<float> th; for (int k = 0; k <= N; k++) { float u = -1 + 2.f * k / N; th.push_back((covered ? 1.9f : PI) * (u < 0 ? -1 : 1) * std::pow(std::fabs(u), covered ? 1.2f : 1.45f)); }
    static const float phQ[] = {90, 62, 40, 24, 12, 2, -9, -20, -32, -46, -64, -90}, phC[] = {90, 48, 16, -14, -48, -90};
    const float* ph = Q ? phQ : phC; int M = Q ? 12 : 6, m0 = 0;
    if (covered || (Q && s.hair_ > 0)) m0 = Q ? 2 : 1;   // the crown is under the cloth or the hair shell
    for (int r = m0; r < M; r++) {
      std::vector<Vec3> P; std::vector<Color> Cc;
      for (int k = 0; k <= N; k++) {
        float a = th[k], b = ph[r] * PI / 180; Vec3 p = skinAt(a, b); P.push_back(p);
        float x = p.x, y = p.y, ax = std::fabs(x), fr = ss(-0.02f, -0.06f, p.z);
        Color c = sk;
        c = c * (1 + 0.035f * fr * ss(0.02f, 0.05f, y));                                          // forehead plane catches light
        c = c * (1 - 0.06f * fr * gs((ax - kEyeX) / 0.016f, (y - kEyeY) / 0.012f));                // soft socket shade
        c = mix(c, mul(c, {1.05f, 0.97f, 0.95f}), fr * gs((ax - 0.045f) / 0.018f, (y + 0.022f) / 0.016f));   // warm cheeks
        c = c * (1 - 0.06f * ss(-0.06f, -0.1f, y) - 0.03f * ss(0.04f, 0.075f, ax) * ss(0.f, -0.06f, y));      // under the jaw
        float top = table(kBeardTop, 9, std::fabs(a) * 180 / PI);
        if (stubble > 0) c = mix(c, shadow, stubble * ss(top + 0.006f, top - 0.004f, y) * ss(1.95f, 1.6f, std::fabs(a)) * ss(-0.108f, -0.09f, y + 0.0f * 0 + 0.0f) * 1.0f);
        if (!Q && s.hair_ > 0 && !covered) { float yh = table(kHairline, 9, std::fabs(a) * 180 / PI); if (s.wear == 3) yh = std::min(yh, 0.03f); c = mix(c, s.hair, ss(yh - 0.012f, yh + 0.006f, y)); }
        if (!Q) {   // coarse head: features painted into the surface
          c = mix(c, {0.12f, 0.09f, 0.07f}, 0.45f * fr * gs((ax - kEyeX) / 0.012f, (y - kEyeY) / 0.008f));
          c = mix(c, s.hair, 0.3f * fr * gs((ax - kEyeX) / 0.016f, (y - 0.02f) / 0.006f));
          c = mix(c, mul(sk, {0.8f, 0.62f, 0.6f}), 0.5f * fr * gs(x / 0.02f, (y - kMouthY) / 0.008f));
        }
        Cc.push_back(c);
      }
      sh.row(P, Cc);
    }
    emit(g, sh, Cloth, S, o);
    if (!Q) {   // coarse nose: one small wedge
      Vec3 a = on(-0.008f, -0.034f, -0.001f), b = on(0.008f, -0.034f, -0.001f), t = on(0, -0.03f, 0.013f), u = on(0, 0.008f, -0.001f);
      for (auto [p0, p1, p2] : {std::array<Vec3, 3>{u, a, t}, std::array<Vec3, 3>{u, t, b}, std::array<Vec3, 3>{a, b, t}}) {
        Vec3 n = unit(cross(p1 - p0, p2 - p0)); if (n.z > 0 && dot(n, Vec3{0, -1, 0}) < 0.5f) n = -n;
        g.tri(F(p0), F(p1), F(p2), sk * 1.0f, Cloth);
      }
    }
  }
  end(PSkin);
  B.eye[0] = F(on(-kEyeX, kEyeY, 0.0012f)); B.eye[1] = F(on(kEyeX, kEyeY, 0.0012f));
  B.mouth = F(on(0, kMouthY, 0.002f)); B.chin = F(on(0, -0.092f, 0.0f)); B.noseTip = F(on(0, -0.031f, 0.0165f));
  B.top = F(Vec3{0, hd::B, 0});
  auto put = [&](const std::vector<std::vector<Vec3>>& rows, const std::vector<std::vector<Color>>& cols, Material m) { Sheet sh; for (size_t r = 0; r < rows.size(); r++) sh.row(rows[r], cols[r]); emit(g, sh, m, S, o); };
  if (Q) {
    // ---------------------------------------------------------------- eyes: almond, iris and lash line, relaxed upper lid
    begin(PEyes);
    for (int sd = -1; sd <= 1; sd += 2) {
      float cx = sd * kEyeX;
      auto almond = [&](float t, float sc, float lift) {   // t 0..1 round the almond from the inner corner over the top
        float a = 2 * PI * t; float hx = 0.0138f * sc, up = 0.0040f * sc, lo = 0.0027f * sc;
        float x = -std::cos(a) * hx, y = std::sin(a) * (std::sin(a) > 0 ? up : lo) + 0.0012f * (1 - std::cos(a)) * 0.5f + lift;
        return GeoPt{cx + sd * x, kEyeY + y};
      };
      std::vector<Vec3> outer, inner; std::vector<Color> co, ci;
      const int n = 6;
      for (int k = 0; k <= n; k++) {
        float t = float(k % n) / n; GeoPt a = almond(t, 1, 0), b = almond(t, 0.42f, 0.0004f);
        outer.push_back(on(a.x, a.y, 0.0007f)); inner.push_back(on(b.x, b.y, 0.0011f));
        float up = std::sin(2 * PI * t);
        co.push_back(up > 0.2f ? Color{0.07f, 0.055f, 0.045f} : mix(Color{0.64f, 0.6f, 0.55f}, sk, 0.35f));
        ci.push_back(up > 0.3f ? Color{0.08f, 0.06f, 0.05f} : Color{0.17f, 0.115f, 0.08f});
      }
      Vec3 pupil = on(cx, kEyeY + 0.0004f, 0.0013f);
      put({std::vector<Vec3>(n + 1, pupil), inner, outer}, {std::vector<Color>(n + 1, Color{0.05f, 0.04f, 0.035f}), ci, co}, Cloth);
      // upper lid: its rim just over the lash line, the crease above
      std::vector<Vec3> rim, crease; std::vector<Color> cr, cc;
      for (int k = 0; k <= 3; k++) { float t = 0.5f * k / 3; GeoPt a = almond(t, 1.03f, -0.0004f), b = almond(t, 1.12f, 0.0032f);
        rim.push_back(on(a.x, a.y, 0.0014f)); crease.push_back(on(b.x, b.y, 0.0006f)); cr.push_back(sk * 0.8f); cc.push_back(sk * 0.93f); }
      put({crease, rim}, {cc, cr}, Cloth);
    }
    end(PEyes);
    // ---------------------------------------------------------------- brows: tapered arches on the brow ridge
    begin(PBrows);
    for (int sd = -1; sd <= 1; sd += 2) {
      std::vector<Vec3> top, bot; std::vector<Color> ct, cb; Color bc = mix(sk, s.hair, man ? 0.82f : 0.72f);
      if (s.beard == 2) bc = mix(sk, s.beardC, 0.7f);
      for (int k = 0; k <= 5; k++) {
        float t = k / 5.f, x = sd * (kEyeX - 0.017f + 0.037f * t), y = kEyeY + 0.0155f + 0.005f * std::sin(PI * std::min(1.f, t * 1.4f)) - 0.003f * t * t;
        float w = (man ? 0.0046f : 0.0034f) * (1 - 0.55f * t);
        top.push_back(on(x, y + w * 0.5f, 0.0009f)); bot.push_back(on(x, y - w * 0.5f, 0.0009f)); ct.push_back(bc * 1.05f); cb.push_back(bc * 0.92f);
      }
      put({top, bot}, {ct, cb}, Cloth);
    }
    end(PBrows);
    // ---------------------------------------------------------------- nose: bridge from between the eyes to a rounded tip
    begin(PNose);
    {
      static const float st[][3] = {{0.022f, 0.0f, 0.0062f}, {0.012f, 0.0034f, 0.0062f}, {-0.004f, 0.0068f, 0.0074f}, {-0.02f, 0.0118f, 0.0088f},
                                    {-0.03f, 0.0162f, 0.0108f}, {-0.0365f, 0.0118f, 0.0142f}, {-0.0405f, 0.0f, 0.0122f}};
      std::vector<std::vector<Vec3>> rows; std::vector<std::vector<Color>> cols;
      for (auto& v : st) {
        float y = v[0], h = v[1], w = v[2]; std::vector<Vec3> r; std::vector<Color> c;
        const float xs[5] = {-1, -0.55f, 0, 0.55f, 1}, hs[5] = {-0.0012f, 0.62f, 1, 0.62f, -0.0012f};
        for (int k = 0; k < 5; k++) {
          float off = (k == 0 || k == 4) ? -0.0012f : h * hs[k] + (h > 0 ? 0 : -0.0012f);
          r.push_back(on(xs[k] * w, y, off));
          Color cc = sk * (k == 2 ? 1.015f : 0.975f); if (y < -0.025f && y > -0.034f) cc = mul(cc, {1.04f, 0.98f, 0.96f});
          if (y < -0.039f) cc = sk * 0.78f;
          c.push_back(cc);
        }
        rows.push_back(r); cols.push_back(c);
      }
      put(rows, cols, Cloth);
    }
    end(PNose);
    // ---------------------------------------------------------------- lips: soft upper and fuller lower lip, a quiet mouth line
    begin(PLips);
    {
      Color lip = mul(sk, s.female ? Color{0.95f, 0.75f, 0.74f} : Color{0.93f, 0.8f, 0.78f}), line = sk * 0.6f;
      std::vector<Vec3> a, b, c2, d, e; std::vector<Color> ca, cb, cc, cd, ce;
      for (int k = 0; k <= 4; k++) {
        float t = -1 + k / 2.f, x = 0.0215f * t, edge = 1 - t * t;
        float yTop = -0.0445f - 0.0016f * (1 - edge) - 0.0007f * std::exp(-t * t / 0.02f) * 0 + 0.0006f * std::exp(-sq((std::fabs(t) - 0.25f) / 0.15f));
        a.push_back(on(x, yTop, 0.0003f)); b.push_back(on(x, kMouthY + 0.0004f * edge, 0.0008f + 0.0014f * edge));
        c2.push_back(on(x, kMouthY, 0.0006f + 0.0012f * edge)); d.push_back(on(x, -0.057f + 0.0026f * (1 - edge), 0.0009f + 0.0023f * edge));
        e.push_back(on(x, -0.0612f + 0.0055f * (1 - edge), 0.0003f));
        ca.push_back(mix(sk, lip, 0.6f)); cb.push_back(mix(lip, line, 0.45f)); cc.push_back(mix(lip, line, 0.5f)); cd.push_back(lip * 1.04f); ce.push_back(mix(sk, lip, 0.55f));
      }
      put({a, b}, {ca, cb}, Cloth); put({c2, d, e}, {cc, cd, ce}, Cloth);
    }
    end(PLips);
    // ---------------------------------------------------------------- ears: set back on the side of the head, free of the hair
    begin(PEars);
    if (!covered) for (int sd = -1; sd <= 1; sd += 2) {
      Vec3 n; float th = sd * 1.64f, ph = -0.07f; Vec3 p = skinAt(th, ph); n = normalAt(th, ph);
      Geo e; e.sphere({0, 0, 0}, {0.0085f, 0.027f, 0.0165f}, sk * 0.97f, Cloth, 5, 3);
      e.transform({0, 0}, p + n * 0.0035f, sd * 0.22f, -0.2f, 0);
      for (auto& v : e.m.v) { if (v.p.x * sd < p.x * sd + 0.002f) v.c = sk * 0.86f; }
      Geo::Mark mk = g.mark(); (void)mk;
      for (auto& v : e.m.v) { v.p = F(v.p); v.n = unit(Vec3{v.n.x / S.x, v.n.y / S.y, v.n.z / S.z}); }
      uint32_t off = uint32_t(g.m.v.size()); g.m.v.insert(g.m.v.end(), e.m.v.begin(), e.m.v.end()); for (uint32_t i : e.m.i) g.m.i.push_back(i + off);
    }
    end(PEars);
  }
  // ---------------------------------------------------------------- hair: tapered shell from the crown to the hairline
  begin(PHair);
  if (Q && s.hair_ > 0 && !covered) {
    Sheet sh; sh.wrap = true; int N = 14;   // even columns: the hair's chords stay clear of the skin round the back
    std::vector<float> ts = {0, 0.3f, 0.58f, 0.8f, 1};
    float top = s.hair_ == 4 ? 0.0045f : s.hair_ == 3 ? 0.0085f : 0.0115f, edge = 0.003f;
    for (size_t r = 0; r < ts.size(); r++) {
      std::vector<Vec3> P; std::vector<Color> Cc;
      for (int k = 0; k <= N; k++) {
        float u = -1 + 2.f * k / N, a = PI * (u < 0 ? -1 : 1) * std::pow(std::fabs(u), 1.2f), deg = std::fabs(a) * 180 / PI;
        float yh = table(kHairline, 9, deg); if (s.hair_ == 3) yh = deg < 60 ? 0.066f : yh - 0.012f * ss(110, 180, deg);
        float ph = PI / 2 + (yToPhi(yh) - PI / 2) * ts[r];
        float t = ts[r], th = edge + (top - edge) * std::pow(1 - t, 1.2f) * (0.7f + 0.3f * ss(0.8f, 1.f, 1 - t) + 0.3f * t);
        float pole = ss(0.f, 0.25f, t);
        th += 0.0012f * ss(0.15f, 0.5f, t);   // five rows: keep the shell's chords clear of the skin's   // styling fades out at the crown so the shell closes on one point
        th += (s.wear == 3 ? 0.002f : 0.0028f) * ss(1.5f, 2.4f, std::fabs(a)) * ss(0.3f, 0.7f, t) + 0.0042f * ss(1.9f, 2.5f, std::fabs(a)) * ss(0.4f, 0.8f, t);   // coarser columns at the back: keep clear of the skin's chords
        if (s.hair_ == 2) th += pole * (0.0042f * gs((a + 0.5f) / 0.55f, (t - 0.35f) / 0.35f) - 0.0022f * gs((a - 0.42f) / 0.09f, (t - 0.2f) / 0.25f));
        if (s.hair_ == 1) th += pole * (0.0012f * std::sin(5 * a + 0.7f) * (1 - t) + 0.002f * gs(a / 0.5f, (t - 0.45f) / 0.3f));
        Vec3 d = dirOf(a, ph); P.push_back(d * (radius(d) + th));
        Color c = s.hair * (1.1f - 0.16f * t); if (r + 1 == ts.size()) c = mix(s.hair, sk, 0.35f);
        if (s.hair_ == 2) c = c * (1 - 0.25f * gs((a - 0.42f) / 0.06f, (t - 0.2f) / 0.3f));
        Cc.push_back(c);
      }
      sh.row(P, Cc);
    }
    emit(g, sh, Cloth, S, o);
    if (s.hair_ == 3) {   // low bun
      Geo b; b.sphere({0, 0, 0}, {0.04f, 0.033f, 0.028f}, s.hair * 0.95f, Cloth, 8, 4);
      Vec3 c = dirOf(PI, -0.32f); c = c * (radius(c) + 0.036f);
      for (auto& v : b.m.v) { v.p = F(v.p + c); v.n = unit(Vec3{v.n.x / S.x, v.n.y / S.y, v.n.z / S.z}); }
      uint32_t off = uint32_t(g.m.v.size()); g.m.v.insert(g.m.v.end(), b.m.v.begin(), b.m.v.end()); for (uint32_t i : b.m.i) g.m.i.push_back(i + off);
    }
  }
  end(PHair);
  // ---------------------------------------------------------------- beard: short shell under the cheek line, the mouth left free
  begin(PBeard);
  if (Q && (s.beard == 1 || s.beard == 2)) {
    Sheet sh; int N = 10; float full = s.beard == 2 ? 0.006f : 0.005f;
    std::vector<float> ts = {0, 0.3f, 0.65f, 1};
    for (size_t r = 0; r < ts.size(); r++) {
      std::vector<Vec3> P; std::vector<Color> Cc;
      for (int k = 0; k <= N; k++) {
        float a = -1.72f + 3.44f * k / N, deg = std::fabs(a) * 180 / PI, y0 = table(kBeardTop, 9, deg);
        float p0 = yToPhi(y0), p1 = -1.22f + 0.25f * ss(70, 100, deg), ph = p0 + (p1 - p0) * ts[r];
        Vec3 d = dirOf(a, ph); float th = 0.0028f + (full - 0.0028f) * ss(0, 0.35f, ts[r]);
        P.push_back(d * (radius(d) + th)); Color bc = mix(s.beardC, sk, 0.22f); Cc.push_back(r == 0 ? mix(bc, sk, 0.5f) : bc * (1.08f - 0.12f * ts[r]));
      }
      sh.row(P, Cc);
    }
    emit(g, sh, Cloth, S, o);
  }
  if (Q && (s.beard == 1 || s.beard == 2 || s.beard == 3 || s.beard == 5)) {   // moustache over the upper lip
    std::vector<Vec3> a, b; std::vector<Color> ca, cb;
    for (int k = 0; k <= 6; k++) { float t = -1 + k / 3.f, x = 0.0255f * t, droop = 0.006f * t * t;
      a.push_back(on(x, -0.0419f - droop * 0.6f, 0.0026f)); b.push_back(on(x, -0.0459f - droop, 0.0034f - 0.001f * t * t));
      ca.push_back(mix(s.beardC, sk, 0.4f)); cb.push_back(mix(s.beardC, sk, 0.18f)); }
    put({a, b}, {ca, cb}, Cloth);
  }
  end(PBeard);
  // ---------------------------------------------------------------- head cloth
  begin(PCover);
  if (covered) {
    const bool gh = s.wear == 1;
    // columns: short ones across the forehead (only down to the opening), full ones round the sides and back
    std::vector<float> shortTh = Q ? std::vector<float>{-46, -23, 0, 23, 46} : std::vector<float>{-40, 0, 40};
    if (!gh) for (auto& v : shortTh) v *= 0.92f;
    const int NF = Q ? 10 : 6, NS = int(shortTh.size()), N = NS + NF + 1;
    const float off = (gh ? 0.011f : 0.0075f) + (Q ? 0 : 0.005f), yEdge = gh ? 0.044f : 0.052f, grow = Q ? 0 : 0.007f;
    struct RowDef { float ph, y, rx, rz, edge, fold; bool skull, shortOk; };
    std::vector<RowDef> rows;
    float dy = s.drop / S.y, rxB = s.dropR.x / S.x, rzB = s.dropR.z / S.z;
    if (gh) {
      if (Q) rows = {{90, 0, 0, 0, 62, 0, true, true}, {66, 0, 0, 0, 62, 0, true, true}, {44, 0, 0, 0, 62, 0, true, true}, {-1, 0, 0, 0, 62, 0, true, true},
                     {0, 0.0f, 0.097f, 0.112f, 64, 0.0015f, false, false}, {0, -0.1f, 0.108f, 0.115f, 60, 0.004f, false, false}, {0, -0.1f - (dy - 0.1f) * 0.5f, 0.108f + (rxB - 0.108f) * 0.42f, 0.115f + (rzB - 0.115f) * 0.42f, 50, 0.006f, false, false},
                     {0, -dy, rxB, rzB, 40, 0.008f, false, false}};
      else rows = {{90, 0, 0, 0, 62, 0, true, true}, {50, 0, 0, 0, 62, 0, true, true}, {-1, 0, 0, 0, 62, 0, true, true},
                   {0, -dy, rxB, rzB, 42, 0, false, false}};
    } else {
      if (Q) { rows = {{90, 0, 0, 0, 56, 0, true, true}, {62, 0, 0, 0, 56, 0, true, true}, {40, 0, 0, 0, 56, 0, true, true}, {-1, 0, 0, 0, 56, 0, true, true},
                     {0, 0.0f, 0.087f, 0.104f, 55, 0.0008f, false, false}, {0, -0.05f, 0.083f, 0.1f, 53, 0.001f, false, false},
                     {0, -0.088f, 0.077f, 0.095f, 47, 0.0012f, false, false}, {0, -0.12f, 0.071f, 0.09f, 0, 0.0015f, false, true}};
      if (dy > 0.17f) rows.push_back({0, -0.12f - (dy - 0.12f) * 0.5f, 0.076f + (rxB - 0.076f) * 0.4f, 0.088f + (rzB - 0.088f) * 0.4f, 0, 0.003f, false, true});
      rows.push_back({0, -dy, rxB, rzB, 0, 0.004f, false, true}); }
      else { rows = {{90, 0, 0, 0, 56, 0, true, true}, {50, 0, 0, 0, 56, 0, true, true}, {-1, 0, 0, 0, 56, 0, true, true},
                   {0, -0.05f, 0.083f, 0.1f, 53, 0, false, false}, {0, -0.12f, 0.071f, 0.09f, 0, 0, false, true}};
      if (dy > 0.17f) rows.push_back({0, -dy, rxB, rzB, 0, 0, false, true}); }
    }
    Sheet sh; const float zo = gh ? 0.006f : 0.004f;
    for (const RowDef& R : rows) {
      std::vector<Vec3> P(N); std::vector<Color> Cc(N); std::vector<char> E(N, 1);
      for (int j = 0; j < N; j++) {
        float a;
        if (j < NS) a = shortTh[j] * PI / 180; else { float e = (R.edge > 0 ? R.edge : (shortTh.back() + 12)) * PI / 180; a = e + (2 * PI - 2 * e) * float(j - NS) / NF; }
        if (j == N - 1) a = shortTh[0] * PI / 180 + 2 * PI;   // closes the ring on the first short column
        if (j < NS && !R.shortOk) E[j] = 0;
        if (j == N - 1 && !R.shortOk) E[j] = 0;
        Vec3 p;
        if (R.skull) {
          float ph = R.ph >= 0 ? R.ph * PI / 180 : yToPhi(yEdge + (gh ? 0.0f : 0.0f) - 0.004f * ss(0.5f, 1.3f, std::fabs(std::remainder(a, 2 * PI))));
          if (R.ph < 0 && std::fabs(std::remainder(a, 2 * PI)) > 1.6f) ph = yToPhi(gh ? 0.03f : 0.035f);
          Vec3 d = dirOf(a, ph); float o2 = off + (gh ? 0.003f : 0.001f) * ss(0.f, 0.8f, -std::cos(a)) + (gh ? 0.002f * ss(0.6f, 1.2f, ph) : 0);
          p = d * (radius(d) + o2);
        } else {
          float fold = R.fold * std::sin(9 * a + 1.3f) * ss(0.6f, 1.6f, std::fabs(std::remainder(a, 2 * PI)));
          p = {std::sin(a) * (R.rx + fold + grow), R.y, -std::cos(a) * (R.rz + fold + grow) + zo};
          if (!R.shortOk) {}
        }
        P[j] = p;
        float shade = 1 - 0.04f * (R.skull ? 0.f : 1.f) * (0.5f + 0.5f * std::sin(9 * a + 1.3f)) * ss(0.6f, 1.6f, std::fabs(std::remainder(a, 2 * PI)));
        if (j == NS || j == N - 2) shade *= 0.96f;
        Cc[j] = s.cover * shade;
        if (!Q && gh && R.skull && R.ph == 50) Cc[j] = s.band;   // coarse agal: the crown ring painted black
      }
      sh.row(P, Cc, E);
    }
    emit(g, sh, Cloth, S, o);
  } else if (s.wear == 3) {   // peaked cap: crown shell and a curved peak
    Sheet sh; sh.wrap = true; int N = Q ? 14 : 8; std::vector<float> ts = Q ? std::vector<float>{0, 0.35f, 0.7f, 1} : std::vector<float>{0, 0.6f, 1};
    std::vector<Vec3> edgeRow; 
    for (float t : ts) {
      std::vector<Vec3> P; std::vector<Color> Cc;
      for (int k = 0; k <= N; k++) {
        float a = -PI + 2 * PI * k / N, ye = 0.05f - 0.026f * ss(0.6f, PI, std::fabs(a));
        float ph = PI / 2 + (yToPhi(ye) - PI / 2) * t; Vec3 d = dirOf(a, ph);
        P.push_back(d * (radius(d) + (Q ? 0.0138f : 0.014f) + 0.004f * (1 - t))); Cc.push_back(s.cover * (1.04f - 0.08f * t));
      }
      if (t == 1) edgeRow = P;
      sh.row(P, Cc);
    }
    emit(g, sh, Cloth, S, o);
    std::vector<Vec3> in, out; std::vector<Color> ci, co;
    for (int k = 0; k <= (Q ? 6 : 3); k++) {
      float a = -1.0f + 2.0f * k / (Q ? 6 : 3); Vec3 d = dirOf(a, yToPhi(0.05f)); Vec3 p = d * (radius(d) + (Q ? 0.0138f : 0.014f));
      Vec3 h = unit(Vec3{std::sin(a), 0, -std::cos(a)}); float L = 0.05f * (0.55f + 0.45f * std::cos(a * 1.3f));
      in.push_back(p); out.push_back(p + h * L + Vec3{0, 0.003f, 0}); ci.push_back(s.cover * 0.9f); co.push_back(s.cover * 0.97f);
    }
    put({in, out}, {ci, co}, Cloth);
  }
  end(PCover);
  // ---------------------------------------------------------------- agal: two black cords lying on the ghutra round the crown
  begin(PBand);
  if (s.wear == 1 && Q) {
    const int n = 8; const float rc = 0.0055f;
    for (int cord = 0; cord < 2; cord++) {
      std::vector<std::vector<Vec3>> rows(4), ctr(4); std::vector<std::vector<Color>> cols(4);
      for (int k = 0; k <= n; k++) {
        float a = 2 * PI * k / n, ph0 = (50 - 9 * ss(0.f, 1.f, 0.5f - 0.5f * std::cos(a)) + (cord ? -4.6f : 4.6f)) * PI / 180;
        Vec3 d = dirOf(a, ph0), N = normalAt(a, ph0), Tn = unit(skinAt(a + 0.01f, ph0) - skinAt(a - 0.01f, ph0)), Bn = unit(cross(Tn, N));
        float o2 = 0.011f + 0.003f * ss(0.f, 0.8f, -std::cos(a)) + 0.002f * ss(0.6f, 1.2f, ph0);
        Vec3 c = d * radius(d) + N * (o2 + rc * 0.8f);
        for (int r = 0; r < 4; r++) { float psi = 2 * PI * r / 3; rows[r].push_back(c + (N * std::cos(psi) + Bn * std::sin(psi)) * rc); ctr[r].push_back(c); cols[r].push_back(s.band * (r == 0 ? 1.25f : 1.f)); }
      }
      Sheet sh; for (int r = 0; r < 4; r++) sh.row(rows[r], cols[r]); sh.h = ctr; emit(g, sh, Cloth, S, o);
    }
  }
  end(PBand);
  // ---------------------------------------------------------------- sunglasses: wrapped, slightly tilted lenses, bridge, temples
  begin(PGlasses);
  if (Q && s.glasses) {
    for (int sd = -1; sd <= 1; sd += 2) {
      std::vector<std::vector<Vec3>> rows; std::vector<std::vector<Color>> cols;
      for (int r = 0; r <= 2; r++) {
        std::vector<Vec3> P; std::vector<Color> Cc; float y = 0.0175f - 0.016f * r;
        for (int k = 0; k <= 3; k++) { float x = sd * (kEyeX - 0.0205f + 0.0445f * k / 3); float rnd = (r == 1 ? 0.f : 0.002f) * (k == 0 || k == 3);
          P.push_back(on(x, y + (r == 0 ? -rnd : rnd), 0.0085f + 0.002f * (1 - r * 0.5f) + 0.004f * k / 3 * 0)); Cc.push_back({0.05f, 0.05f, 0.06f}); }
        rows.push_back(P); cols.push_back(Cc);
      }
      put(rows, cols, Glass);
      Vec3 t0 = on(sd * (kEyeX + 0.024f), 0.015f, 0.009f);
      Vec3 d1 = dirOf(sd * 1.05f, yToPhi(0.018f)), d2 = dirOf(sd * 1.36f, yToPhi(0.021f));
      g.beam(F(t0), F(d1 * (radius(d1) + 0.004f)), 0.0025f, 0.006f, {0.08f, 0.08f, 0.085f}, Metal);
      g.beam(F(d1 * (radius(d1) + 0.004f)), F(d2 * (radius(d2) + 0.0035f)), 0.0025f, 0.005f, {0.08f, 0.08f, 0.085f}, Metal);
    }
    g.beam(F(on(-0.0105f, 0.0135f, 0.0095f)), F(on(0.0105f, 0.0135f, 0.0095f)), 0.003f, 0.004f, {0.08f, 0.08f, 0.085f}, Metal);
  }
  end(PGlasses);
  return B;
}
}  // namespace pearl::personhead
