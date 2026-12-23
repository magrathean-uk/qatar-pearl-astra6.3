#pragma once
// Twin carved lions on tall cream piers framing the mouth of Corso Venezia where it leaves Street 201
// (docs/VeneziaLions.md). Portable C++23, header only, depends on Geo.hpp and VeneziaPosts.hpp.
//
// The lion is sculpted as a signed distance field (body, haunches, paws, tufted tail, curled and locked mane,
// brow, snout, whisker pads, mouth and eyes) and polygonised with surface nets, so it is real triangles with
// smooth gradient normals and vertex ambient occlusion baked from the field. One near mesh (pier, lion, cap) is
// instanced at both piers; a coarse lion and box pier carry the silhouette to 260 m and a bare pier beyond.
#include "Geo.hpp"
#include "VeneziaLeaf.hpp"
#include "VeneziaPosts.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pearl::venezia {

// Lion and the street: the pair faces the street along the perpendicular of the pier baseline.
inline Vec3 facing() {
  Vec3 s = unit(posts[1] - posts[0]);
  return {-s.z, 0, s.x};
}
inline float facingYaw() { Vec3 d = facing(); return std::atan2(d.x, -d.z); }

// Measured heights in world metres (drive 01 triangulation).
inline constexpr float kLionTopY = 7.19f;       // crown of the mane
inline constexpr float kCapTop = 5.44f;          // pier top above its base, the lion slab sits here
inline constexpr float kNearBand = 55.f, kFarBand = 260.f, kBareBand = 1500.f;

namespace lion_detail {
inline constexpr Color pierCream{.842f, .781f, .652f}, capIvory{.905f, .862f, .752f}, panelShade{.79f, .728f, .60f},
                       plinthTone{.80f, .745f, .625f}, lionStone{.935f, .912f, .862f}, iron{.055f, .06f, .065f};

// ---------------------------------------------------------------- the sculpture as a distance field
struct Prim { uint8_t kind; Vec3 a, b, r; float rb, k; };  // 0 ellipsoid, 1 tapered capsule, 2 rounded box
inline float clamp01(float x) { return std::clamp(x, 0.f, 1.f); }
inline float smin(float a, float b, float k) {
  if (k <= 0) return std::min(a, b);
  float h = std::max(k - std::fabs(a - b), 0.f) / k;
  return std::min(a, b) - h * h * k * .25f;
}
inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }
inline float ellipsoid(Vec3 p, Vec3 r) {
  float k0 = length({p.x / r.x, p.y / r.y, p.z / r.z});
  float k1 = length({p.x / (r.x * r.x), p.y / (r.y * r.y), p.z / (r.z * r.z)});
  return k0 * (k0 - 1) / std::max(k1, 1e-6f);
}
inline float capsule(Vec3 p, Vec3 a, Vec3 b, float ra, float rb) {
  Vec3 pa = p - a, ba = b - a;
  float h = clamp01(dot(pa, ba) / std::max(dot(ba, ba), 1e-9f));
  return length(pa - ba * h) - (ra + (rb - ra) * h);
}
inline float roundBox(Vec3 p, Vec3 half, float r) {
  Vec3 q{std::fabs(p.x) - half.x + r, std::fabs(p.y) - half.y + r, std::fabs(p.z) - half.z + r};
  Vec3 o{std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)};
  return length(o) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - r;
}
inline float hash(int a, int b) {
  uint32_t h = uint32_t(a) * 374761393u + uint32_t(b) * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return float((h ^ (h >> 16)) & 0xffff) / 65535.f;
}

// Seated, upright lion facing -z on its own carved slab, slab underside at y = 0, about 1.9 m tall before fitting.
struct Sculpture {
  std::vector<Prim> add, cut;
  float slab = .18f;
  void ell(Vec3 c, Vec3 r, float k) { add.push_back({0, c + Vec3{0, slab, 0}, {}, r, 0, k}); }
  void cap(Vec3 a, Vec3 b, float ra, float rb, float k) { add.push_back({1, a + Vec3{0, slab, 0}, b + Vec3{0, slab, 0}, {ra, 0, 0}, rb, k}); }
  void both(void (Sculpture::*f)(Vec3, Vec3, float), Vec3 c, Vec3 r, float k) { (this->*f)(c, r, k); (this->*f)({-c.x, c.y, c.z}, r, k); }
  void legs(Vec3 a, Vec3 b, float ra, float rb, float k) { cap(a, b, ra, rb, k); cap({-a.x, a.y, a.z}, {-b.x, b.y, b.z}, ra, rb, k); }
  void hole(Vec3 c, Vec3 r, float k) { cut.push_back({0, c + Vec3{0, slab, 0}, {}, r, 0, k}); }
  void slot(Vec3 c, Vec3 half, float k) { cut.push_back({2, c + Vec3{0, slab, 0}, {}, half, 0, k}); }

  Sculpture() {
    // haunches, hind feet, body and chest
    both(&Sculpture::ell, {.19f, .30f, .17f}, {.165f, .285f, .335f}, .06f);
    both(&Sculpture::ell, {.205f, .055f, -.10f}, {.085f, .056f, .17f}, .05f);
    cap({0, .34f, .25f}, {0, .93f, -.08f}, .245f, .215f, .08f);
    ell({0, .80f, -.17f}, {.215f, .30f, .20f}, .07f);
    ell({0, .52f, -.06f}, {.20f, .22f, .2f}, .06f);  // belly between the thighs
    // straight forelegs with elbow and wrist, broad paws with four toes
    legs({.13f, .82f, -.20f}, {.13f, .13f, -.33f}, .093f, .06f, .05f);
    both(&Sculpture::ell, {.15f, .58f, -.20f}, {.075f, .09f, .075f}, .05f);
    both(&Sculpture::ell, {.13f, .055f, -.385f}, {.085f, .058f, .12f}, .035f);
    for (int s = -1; s <= 1; s += 2)
      for (int t = 0; t < 4; ++t) ell({s * .13f + (t - 1.5f) * .036f, .035f, -.475f + std::fabs(t - 1.5f) * .012f}, {.024f, .032f, .036f}, .012f);
    for (int t = 0; t < 3; ++t) both(&Sculpture::ell, {.21f + t * .024f, .03f, -.24f - (t == 1) * .012f}, {.022f, .028f, .03f}, .012f);
    // tail: wraps forward along the right of the slab and ends in a tuft by the hind paw
    cap({.10f, .10f, .43f}, {.30f, .055f, .34f}, .045f, .04f, .03f);
    cap({.30f, .055f, .34f}, {.37f, .05f, .05f}, .04f, .034f, .02f);
    cap({.37f, .05f, .05f}, {.34f, .055f, -.18f}, .034f, .03f, .02f);
    ell({.33f, .065f, -.25f}, {.05f, .05f, .075f}, .02f);
    // mane core and the head
    ell({0, 1.26f, -.11f}, {.30f, .38f, .29f}, .09f);
    ell({0, 1.50f, -.29f}, {.15f, .14f, .15f}, .06f);
    ell({0, 1.535f, -.395f}, {.125f, .05f, .065f}, .03f);   // brow
    ell({0, 1.42f, -.445f}, {.088f, .078f, .115f}, .04f);   // muzzle / snout
    cap({0, 1.49f, -.40f}, {0, 1.455f, -.52f}, .05f, .038f, .03f);  // nose bridge
    ell({0, 1.452f, -.545f}, {.042f, .03f, .034f}, .015f);  // nose pad
    both(&Sculpture::ell, {.042f, 1.395f, -.515f}, {.046f, .043f, .045f}, .02f);  // whisker pads
    ell({0, 1.335f, -.44f}, {.062f, .042f, .07f}, .025f);   // chin
    both(&Sculpture::ell, {.105f, 1.45f, -.40f}, {.05f, .06f, .05f}, .03f);  // cheeks
    both(&Sculpture::ell, {.115f, 1.62f, -.26f}, {.042f, .05f, .026f}, .02f);  // ears
    hole({0, 1.372f, -.53f}, {.075f, .008f, .06f}, .01f);  // mouth line
    hole({0, 1.36f, -.565f}, {.03f, .02f, .03f}, .01f);
    both(&Sculpture::hole, {.062f, 1.502f, -.425f}, {.026f, .018f, .02f}, .01f);  // eye sockets under the brow
    both(&Sculpture::hole, {.022f, 1.44f, -.578f}, {.012f, .01f, .012f}, .006f);  // nostrils
    // ruff of carved curls framing the face, beard under the chin
    Vec3 face{0, 1.44f, -.355f};
    for (int i = 0; i < 18; ++i) {
      float a = i * 2 * 3.14159265f / 18 + .1f;
      if (std::sin(a) < -.6f) continue;  // the beard below takes over under the chin
      float rr = .205f + .02f * hash(i, 3);
      ell(face + Vec3{std::cos(a) * rr * 1.05f, std::sin(a) * rr, .03f + .03f * std::fabs(std::cos(a))}, {.058f, .062f, .05f}, .025f);
      ell(face + Vec3{std::cos(a + .17f) * (rr + .085f), std::sin(a + .17f) * (rr + .075f), .085f}, {.06f, .065f, .055f}, .025f);
    }
    // beard: locks falling from under the jaw over the chest
    for (int b = 0; b < 5; ++b) {
      float x = (b - 2) * .065f, sw = (b - 2) * .02f + (hash(b, 9) - .5f) * .03f;
      Vec3 s{x, 1.28f, -.40f + std::fabs(x) * .4f}, m2{x * 1.1f + sw, 1.17f, -.37f + std::fabs(x) * .3f}, e{x * 1.15f + sw * 1.5f, 1.07f - .03f * hash(b, 2), -.325f};
      cap(s, m2, .06f, .048f, .035f);
      cap(m2, e, .048f, .02f, .03f);
    }
    // Flame-shaped locks lying on the mane, crown to shoulders, back and chest: each follows the meridian down,
    // lifts a little off the surface and finishes in a tucked curl, so the gaps read as carved cut-outs.
    // A mantle carries the mane over the shoulders and down the back of the neck.
    cap({0, 1.30f, -.10f}, {0, 1.0f, .10f}, .27f, .24f, .08f);
    auto locks = [&](Vec3 M, Vec3 R, int rowsN, float t0, float dt, bool backOnly, int seed) {
      auto onMane = [&](float t, float p, float lift) {
        Vec3 dir{std::sin(t) * std::sin(p), std::cos(t), std::sin(t) * std::cos(p)};
        return M + Vec3{R.x * dir.x, R.y * dir.y, R.z * dir.z} * lift;
      };
      for (int ri = 0; ri < rowsN; ++ri) {
        float t = t0 + ri * dt;
        int n = 8 + int(std::sin(std::min(t, 1.7f)) * 12);
        for (int j = 0; j < n; ++j) {
          float p = (j + .5f * (ri & 1) + .3f * (hash(ri + seed, j) - .5f)) * 2 * 3.14159265f / n;  // 0 back (+z), pi front (-z)
          float front = -std::cos(p);
          if (backOnly ? front > -.15f : (front > .4f && t > .55f && t < 2.05f)) continue;  // the face sits here
          float sweep = (hash(j, ri + seed) - .5f) * .35f + ((j & 1) ? .12f : -.12f);
          // ragged ends: chest locks run longest, the rest stagger so no ring of curls forms a collar
          float reach = .36f + .22f * hash(ri + 17 + seed, j) + (front > .4f ? .25f : 0) + (ri >= 6 ? .12f * hash(j, 5) : 0);
          if (!backOnly && ri >= 7 && front <= .4f) continue;  // under the jaw only the chest locks carry on
          float tEnd = std::min(t + reach, 2.95f);
          Vec3 s = onMane(t, p, .97f), m2 = onMane((t + tEnd) * .5f, p + sweep * .5f, backOnly ? 1.1f : 1.06f), e = onMane(tEnd, p + sweep, backOnly ? 1.04f : 1.0f);
          float r0 = .062f - .003f * ri;
          cap(s, m2, r0, r0 * .78f, .03f);
          cap(m2, e, r0 * .78f, r0 * .32f, .018f);
          Vec3 side{std::cos(p), 0, -std::sin(p)};
          ell(e + side * (sweep > 0 ? .022f : -.022f) + Vec3{0, .012f, 0}, {.026f, .026f, .026f}, .014f);
        }
      }
    };
    locks({0, 1.26f, -.11f}, {.30f, .38f, .29f}, 9, .3f, .29f, false, 0);
    locks({0, 1.10f, .02f}, {.27f, .33f, .27f}, 5, 1.0f, .3f, true, 40);
    // the carved slab with a soft arris
    add.push_back({2, {0, slab * .5f, -.02f}, {}, {.42f, slab * .5f, .58f}, .025f, .03f});
  }
  float operator()(Vec3 p) const {
    float d = 1e9f;
    for (const Prim& q : add) {
      float e = q.kind == 0 ? ellipsoid(p - q.a, q.r) : q.kind == 1 ? capsule(p, q.a, q.b, q.r.x, q.rb) : roundBox(p - q.a, q.r, q.rb);
      d = smin(d, e, q.k);
    }
    for (const Prim& q : cut) {
      float e = q.kind == 0 ? ellipsoid(p - q.a, q.r) : roundBox(p - q.a, q.r, .002f);
      d = smax(d, -e, q.k);
    }
    return d;
  }
};

// Surface nets over the field: one vertex per crossing cell (mean of edge crossings), one quad per crossing edge.
inline Mesh polygonise(const Sculpture& f, float h, bool occlusion) {
  const Vec3 lo{-.52f, -.04f, -.70f}, hi{.52f, 1.98f, .68f};
  int nx = int(std::ceil((hi.x - lo.x) / h)) + 1, ny = int(std::ceil((hi.y - lo.y) / h)) + 1, nz = int(std::ceil((hi.z - lo.z) / h)) + 1;
  auto G = [&](int i, int j, int k) { return (size_t(k) * ny + j) * nx + i; };
  auto P = [&](int i, int j, int k) { return lo + Vec3{i * h, j * h, k * h}; };
  std::vector<float> v(size_t(nx) * ny * nz);
  for (int k = 0; k < nz; ++k)
    for (int j = 0; j < ny; ++j)
      for (int i = 0; i < nx; ++i) v[G(i, j, k)] = f(P(i, j, k));
  Mesh m;
  std::vector<uint32_t> cell(size_t(nx) * ny * nz, UINT32_MAX);
  static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
  auto grad = [&](Vec3 p) {
    const float e = h * .25f;
    return unit(Vec3{f(p + Vec3{e, 0, 0}) - f(p - Vec3{e, 0, 0}), f(p + Vec3{0, e, 0}) - f(p - Vec3{0, e, 0}), f(p + Vec3{0, 0, e}) - f(p - Vec3{0, 0, e})});
  };
  for (int k = 0; k + 1 < nz; ++k)
    for (int j = 0; j + 1 < ny; ++j)
      for (int i = 0; i + 1 < nx; ++i) {
        float c[8]; Vec3 cp[8];
        for (int b = 0; b < 8; ++b) { int di = b & 1, dj = (b >> 1) & 1, dk = b >> 2; c[b] = v[G(i + di, j + dj, k + dk)]; cp[b] = P(i + di, j + dj, k + dk); }
        Vec3 sum{}; int n = 0;
        for (auto& e : E) {
          float a = c[e[0]], b = c[e[1]];
          if ((a < 0) == (b < 0)) continue;
          sum += cp[e[0]] + (cp[e[1]] - cp[e[0]]) * (a / (a - b)); ++n;
        }
        if (!n) continue;
        Vec3 p = sum / float(n), nn = grad(p);
        float ao = 1;
        if (occlusion) {
          float occ = 0, w = 1;
          for (float s : {.022f, .05f, .09f, .15f}) { occ += w * std::max(0.f, s - f(p + nn * s)); w *= .55f; }
          ao = std::clamp(1 - 3.4f * occ, .5f, 1.f);
        }
        float u, vv; geo_detail::planarUV(p, nn, u, vv);
        cell[G(i, j, k)] = uint32_t(m.v.size());
        m.v.push_back(Vertex{p, nn, u * 2, vv * 2, lionStone * ao, uint32_t(Stone)});
      }
  auto quad = [&](uint32_t a, uint32_t b, uint32_t c2, uint32_t d, bool flip) {
    if (a == UINT32_MAX || b == UINT32_MAX || c2 == UINT32_MAX || d == UINT32_MAX) return;
    if (flip) std::swap(b, d);
    float d1 = length(m.v[a].p - m.v[c2].p), d2 = length(m.v[b].p - m.v[d].p);
    if (d1 <= d2) { m.i.insert(m.i.end(), {a, b, c2, a, c2, d}); }
    else { m.i.insert(m.i.end(), {a, b, d, b, c2, d}); }
  };
  for (int k = 1; k + 1 < nz; ++k)
    for (int j = 1; j + 1 < ny; ++j)
      for (int i = 1; i + 1 < nx; ++i) {
        bool in = v[G(i, j, k)] < 0;
        if (in != (v[G(i + 1, j, k)] < 0))  // x edge: cells around it in y,z; cross(y,z) = +x
          quad(cell[G(i, j - 1, k - 1)], cell[G(i, j, k - 1)], cell[G(i, j, k)], cell[G(i, j - 1, k)], !in);
        if (in != (v[G(i, j + 1, k)] < 0))  // y edge: z then x; cross(z,x) = +y
          quad(cell[G(i - 1, j, k - 1)], cell[G(i - 1, j, k)], cell[G(i, j, k)], cell[G(i, j, k - 1)], !in);
        if (in != (v[G(i, j, k + 1)] < 0))  // z edge: x then y; cross(x,y) = +z
          quad(cell[G(i - 1, j - 1, k)], cell[G(i, j - 1, k)], cell[G(i, j, k)], cell[G(i - 1, j, k)], !in);
      }
  // drop triangles that came out degenerate where several crossings share a point
  std::vector<uint32_t> keep;
  keep.reserve(m.i.size());
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    Vec3 a = m.v[m.i[t]].p, b = m.v[m.i[t + 1]].p, c3 = m.v[m.i[t + 2]].p;
    if (length(cross(b - a, c3 - a)) > 1e-9f) keep.insert(keep.end(), {m.i[t], m.i[t + 1], m.i[t + 2]});
  }
  m.i.swap(keep);
  // At creases thinner than a cell the net can fold; wind those triangles with their shading normals.
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    const Vertex &a = m.v[m.i[t]], &b = m.v[m.i[t + 1]], &c3 = m.v[m.i[t + 2]];
    if (dot(cross(b.p - a.p, c3.p - a.p), a.n + b.n + c3.n) < 0) std::swap(m.i[t + 1], m.i[t + 2]);
  }
  // Slivers lying edge-on across a crease get their own flat-shaded corners so shading and winding agree.
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    Vec3 a = m.v[m.i[t]].p, b = m.v[m.i[t + 1]].p, c3 = m.v[m.i[t + 2]].p, fn = unit(cross(b - a, c3 - a));
    if (dot(fn, m.v[m.i[t]].n + m.v[m.i[t + 1]].n + m.v[m.i[t + 2]].n) > .45f) continue;
    for (int q = 0; q < 3; ++q) { Vertex c4 = m.v[m.i[t + q]]; c4.n = fn; m.v.push_back(c4); m.i[t + q] = uint32_t(m.v.size() - 1); }
  }
  return m;
}

// ---------------------------------------------------------------- the masonry
// Canonical front face (normal +z) mapped to side s of a square pier: rotation by s quarter turns about +y.
inline Vec3 side(int s, Vec3 p) {
  switch (s & 3) {
    case 0: return p;
    case 1: return {p.z, p.y, -p.x};
    case 2: return {-p.x, p.y, -p.z};
    default: return {-p.z, p.y, p.x};
  }
}
// Square moulding ring: profile of (half width, y) from bottom to top, mitred at the four corners.
inline void ring(Geo& g, const std::vector<GeoPt>& pr, Color c) {
  for (size_t k = 0; k + 1 < pr.size(); ++k)
    for (int s = 0; s < 4; ++s) {
      float r0 = pr[k].x, y0 = pr[k].y, r1 = pr[k + 1].x, y1 = pr[k + 1].y;
      g.quad(side(s, {-r0, y0, r0}), side(s, {r0, y0, r0}), side(s, {r1, y1, r1}), side(s, {-r1, y1, r1}), c, Stone);
    }
}
inline void top(Geo& g, float r, float y, Color c) { g.quad({-r, y, r}, {r, y, r}, {r, y, -r}, {-r, y, -r}, c, Stone); }
// Flat shaft face from y0 to y1 at half width hw with a sunk panel (px half width, py0..py1, depth).
inline void panelled(Geo& g, float hw, float y0, float y1, float px, float py0, float py1, float depth, Color face, Color recess) {
  for (int s = 0; s < 4; ++s) {
    auto Q = [&](Vec3 a, Vec3 b, Vec3 c2, Vec3 d, Color col) { g.quad(side(s, a), side(s, b), side(s, c2), side(s, d), col, Stone); };
    float z = hw, zi = hw - depth;
    Q({-hw, y0, z}, {hw, y0, z}, {hw, py0, z}, {-hw, py0, z}, face);
    Q({-hw, py1, z}, {hw, py1, z}, {hw, y1, z}, {-hw, y1, z}, face);
    Q({-hw, py0, z}, {-px, py0, z}, {-px, py1, z}, {-hw, py1, z}, face);
    Q({px, py0, z}, {hw, py0, z}, {hw, py1, z}, {px, py1, z}, face);
    Q({-px, py0, zi}, {px, py0, zi}, {px, py1, zi}, {-px, py1, zi}, recess);
    Q({-px, py0, z}, {-px, py0, zi}, {-px, py1, zi}, {-px, py1, z}, face);   // reveals, facing into the panel
    Q({px, py1, z}, {px, py1, zi}, {px, py0, zi}, {px, py0, z}, face);
    Q({-px, py1, z}, {-px, py1, zi}, {px, py1, zi}, {px, py1, z}, recess * .9f);
    Q({px, py0, z}, {px, py0, zi}, {-px, py0, zi}, {-px, py0, z}, capIvory);
  }
}
// Fluted band: vertical grooves cut into each face between fillets.
inline void fluted(Geo& g, float hw, float y0, float y1, int flutes, float depth, Color c) {
  float pitch = 2 * hw / flutes, fillet = pitch * .3f;
  for (int s = 0; s < 4; ++s) {
    auto Q = [&](Vec3 a, Vec3 b, Vec3 c2, Vec3 d, Color col) { g.quad(side(s, a), side(s, b), side(s, c2), side(s, d), col, Stone); };
    float z = hw, zi = hw - depth;
    for (int f = 0; f < flutes; ++f) {
      float x0 = -hw + f * pitch, a = x0 + fillet * .5f, b = x0 + pitch - fillet * .5f;
      Q({x0, y0, z}, {a, y0, z}, {a, y1, z}, {x0, y1, z}, c);
      Q({b, y0, z}, {x0 + pitch, y0, z}, {x0 + pitch, y1, z}, {b, y1, z}, c);
      Q({a, y0, zi}, {b, y0, zi}, {b, y1, zi}, {a, y1, zi}, c * .86f);
      Q({a, y0, z}, {a, y0, zi}, {a, y1, zi}, {a, y1, z}, c * .93f);
      Q({b, y1, z}, {b, y1, zi}, {b, y0, zi}, {b, y0, z}, c * .93f);
      Q({a, y1, z}, {a, y1, zi}, {b, y1, zi}, {b, y1, z}, c * .8f);
    }
  }
}
// Tall pier from its base (local y = 0 on grade) to the lion seat at kCapTop.
inline void tallPier(Geo& g) {
  ring(g, {{.875f, -.30f}, {.875f, .40f}, {.85f, .44f}, {.835f, .47f}, {.80f, .50f}, {.775f, .56f}}, plinthTone);
  panelled(g, .775f, .56f, 4.40f, .50f, 1.05f, 4.05f, .045f, pierCream, panelShade);
  ring(g, {{.775f, 4.40f}, {.80f, 4.42f}, {.80f, 4.46f}}, capIvory);
  fluted(g, .80f, 4.46f, 4.74f, 11, .028f, capIvory);
  ring(g, {{.80f, 4.74f}, {.835f, 4.76f}, {.86f, 4.80f}, {.92f, 4.85f}, {.965f, 4.91f}, {1.015f, 4.97f}, {1.04f, 5.03f},
           {1.04f, 5.13f}, {.99f, 5.15f}, {.68f, 5.15f}, {.68f, 5.36f}, {.655f, 5.40f}, {.62f, 5.44f}}, capIvory);
  top(g, .62f, kCapTop, capIvory);
}
inline void lowPier(Geo& g, Vec3 at, bool far=false) {
  auto mk = g.mark();
  float rise=far?.34f:0;
  if (far) {
    // A single splayed step under the end of the sloping rail. The two
    // ends and the middle of this course are the three stone contacts.
    Vec3 toe=houses::leaf::foot()-at;
    g.prism({toe+Vec3{-.63f,0,-.63f},toe+Vec3{-.63f,0,.63f},
             {-.63f,0,.63f},{.63f,0,.63f},{.63f,0,-.63f},toe+Vec3{.63f,0,-.63f}},
             {},-.30f,.60f,plinthTone,Stone);
  } else {
    ring(g, {{.63f, -.30f}, {.63f, .30f}}, plinthTone);
  }
  ring(g, {{.63f, .30f}, {.60f, .34f}, {.55f, .40f}}, plinthTone);
  panelled(g, .55f, .40f, 1.98f+rise, .33f, .62f, 1.80f+rise, .035f, pierCream, panelShade);
  auto cap=g.mark();
  ring(g, {{.55f, 1.98f}, {.58f, 2.0f}, {.61f, 2.06f}, {.66f, 2.13f}, {.68f, 2.20f}, {.68f, 2.28f}, {.62f, 2.30f}, {.52f, 2.30f},
           {.52f, 2.40f}, {.46f, 2.46f}}, capIvory);
  top(g, .46f, 2.46f, capIvory);
  if (rise) g.transform(cap, {0,rise,0});
  g.transform(mk, at);
}
// Wrought iron gate leaf folded back against the outboard side: stiles, rails, spear-headed bars and its brace.
inline void gateLeaf(Geo& g, float x0, float x1, float z) {
  float s = x1 > x0 ? 1.f : -1.f, len = std::fabs(x1 - x0);
  auto X = [&](float t) { return x0 + s * t; };
  g.box({X(.03f), 1.30f, z}, {.06f, 2.45f, .06f}, iron, Metal);
  g.box({X(len - .03f), 1.15f, z}, {.06f, 2.15f, .06f}, iron, Metal);
  for (float y : {.14f, .34f, 2.02f}) g.beam({X(0), y, z}, {X(len), y, z}, .04f, .05f, iron, Metal);
  int bars = int(len / .125f);
  for (int b = 1; b < bars; ++b) {
    float t = b * len / bars, topY = 2.08f + .30f * std::sin(3.14159265f * t / len);  // swept top
    g.box({X(t), (.1f + topY) * .5f, z}, {.022f, topY - .1f, .022f}, iron, Metal);
    Vec3 tip{X(t), topY + .12f, z};
    float w = .028f;
    g.tri({X(t) - w, topY, z - w}, {X(t) + w, topY, z - w}, tip, iron, Metal);
    g.tri({X(t) + w, topY, z + w}, {X(t) - w, topY, z + w}, tip, iron, Metal);
    g.tri({X(t) + w, topY, z - w}, {X(t) + w, topY, z + w}, tip, iron, Metal);
    g.tri({X(t) - w, topY, z + w}, {X(t) - w, topY, z - w}, tip, iron, Metal);
  }
  std::vector<Vec3> arch;
  for (int k = 0; k <= 12; ++k) { float t = len * k / 12; arch.push_back({X(t), 2.08f + .30f * std::sin(3.14159265f * k / 12), z}); }
  for (size_t k = 1; k < arch.size(); ++k) g.beam(arch[k - 1], arch[k], .04f, .045f, iron, Metal);
  g.beam({X(.06f), 1.95f, z}, {X(len - .06f), .40f, z}, .035f, .04f, iron, Metal);  // diagonal stay
  // scroll collars between the lower rails
  for (int b = 1; b < bars; b += 2) g.torus({X(b * len / bars), .24f, z}, {0, 0, 1}, .06f, .011f, iron, Metal, 10, 4);
}
}  // namespace lion_detail

// The renderer hands bands over at the bounds centre: stretch a coarse band onto the detailed one's box.
inline void fitBounds(Geo& coarse, const Mesh& detailed) {
  Vec3 lo, hi, a, b;
  Geo::bounds(detailed, lo, hi);
  Geo::bounds(coarse.m, a, b);
  Vec3 ratio{(hi.x - lo.x) / (b.x - a.x), (hi.y - lo.y) / (b.y - a.y), (hi.z - lo.z) / (b.z - a.z)};
  for (Vertex& v : coarse.m.v) {
    Vec3 d = v.p - a;
    v.p = lo + Vec3{d.x * ratio.x, d.y * ratio.y, d.z * ratio.z};
    v.n = unit({v.n.x / ratio.x, v.n.y / ratio.y, v.n.z / ratio.z});
  }
}

struct BuildInfo { uint32_t nearMesh = UINT32_MAX, farMesh = UINT32_MAX, bareMesh = UINT32_MAX; uint32_t wing[2]{UINT32_MAX, UINT32_MAX}; float lionScale = 1; };

// Adds the pair when the real Corso Venezia mouth is in the map; otherwise touches nothing.
inline BuildInfo build(Scene& scene, const MapData& map) {
  using namespace lion_detail;
  BuildInfo info;
  if (!present(map)) return info;
  const Sculpture lion;
  // Fit the carved figure so its crown meets the surveyed 7.19 m on the pier cap.
  Mesh fine = polygonise(lion, .026f, true), coarse = polygonise(lion, .085f, false);
  Vec3 lo, hi;
  Geo::bounds(fine, lo, hi);
  float target = kLionTopY - posts[0].y - kCapTop, scale = target / std::max(hi.y, .1f);
  info.lionScale = scale;
  for (Mesh* m : {&fine, &coarse})
    for (Vertex& q : m->v) q.p = Vec3{q.p.x, q.p.y, q.p.z} * scale + Vec3{0, kCapTop, 0};
  Geo near;
  near.reserve(fine.v.size() + 2000, fine.i.size() / 3 + 2000);
  tallPier(near);
  near.append(fine);
  const Mesh nearCopyBounds{std::vector<Vertex>(near.m.v), {}};
  info.nearMesh = near.finish(scene);
  // Distant silhouette: coarse lion on a three-step box pier.
  Geo far;
  far.append(coarse);
  far.box({0, .10f, 0}, {1.75f, .80f, 1.75f}, plinthTone, Stone);
  far.box({0, 2.48f, 0}, {1.55f, 3.96f, 1.55f}, pierCream, Stone);
  far.box({0, 4.6f, 0}, {1.6f, .28f, 1.6f}, capIvory, Stone);
  far.box({0, 4.96f, 0}, {2.06f, .38f, 2.06f}, capIvory, Stone);
  far.box({0, 5.295f, 0}, {1.3f, .29f, 1.3f}, capIvory, Stone);
  fitBounds(far, nearCopyBounds);
  info.farMesh = far.finish(scene);
  Geo bare;
  bare.box({0, 2.4f, 0}, {1.6f, 4.8f, 1.6f}, pierCream, Stone);
  bare.box({0, 5.12f, 0}, {2.0f, .64f, 2.0f}, capIvory, Stone);
  bare.box({0, 5.44f + target * .4f, 0}, {.5f * scale, target * .8f, .8f * scale}, lionStone, Stone);
  bare.box({0, -.15f, 0}, {1.75f, .3f, 1.75f}, plinthTone, Stone);
  fitBounds(bare, nearCopyBounds);
  info.bareMesh = bare.finish(scene);
  // Instances: one carved mesh shared by both piers, same yaw, the pair mirrors by position.
  const float yaw = facingYaw();
  for (Vec3 p : posts) {
    scene.objects.push_back({info.nearMesh, p, yaw, {1, 1, 1}, {1, 1, 1}, 0, kNearBand});
    scene.objects.push_back({info.farMesh, p, yaw, {1, 1, 1}, {1, 1, 1}, kNearBand, kFarBand});
    scene.objects.push_back({info.bareMesh, p, yaw, {1, 1, 1}, {1, 1, 1}, kFarBand, kBareBand});
  }
  // Only the near wing lies along the post line. The far leaf follows
  // the corner towards the viewer, in the same frame as the gatehouses.
  Geo nearWing,farWing;
  float out=length(lowPiers[0]-posts[0]);
  gateLeaf(nearWing,.86f,out-.60f,.30f);
  lowPier(nearWing,{out,lowPiers[0].y-posts[0].y,0});
  lowPier(farWing,houses::leaf::low,true);
  houses::leaf::ironwork(farWing);
  houses::leaf::garden(farWing);
  info.wing[0]=nearWing.finish(scene);
  info.wing[1]=farWing.finish(scene);
  scene.objects.push_back({info.wing[0],posts[0],yaw,{1,1,1},{1,1,1},0,200});
  scene.objects.push_back({info.wing[1],posts[1],std::atan2(houses::axis().z,houses::axis().x),{1,1,1},{1,1,1},0,200});
  return info;
}
}  // namespace pearl::venezia
