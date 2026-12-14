#pragma once
// Drive 23 Beach Centrale pool club behind the green fence in OSM park
// 1033522181: the two ochre pavilions with their tiled over-roofs, the closed
// front gate by the entrance hut, the red and cream shade fan round the round
// annexe and the loungers and parasols on the deck. Original geometry from the
// survey in PoolSite.hpp; no lettering, logos, mascots or people.
// Venue frame: u down the Boulevard, v into the park, heights in world y.
#include "Geo.hpp"
#include "PoolSite.hpp"
#include "PoolDetail.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

namespace pearl::poolclub {
namespace ps = pearl::poolsite;
inline constexpr float pi = 3.14159265f;

// Main basin survey controls (rounded metres), CCW in u,v, and the round annexe.
inline constexpr float basin[][2] = {{-34, 15}, {-31, 8}, {-24, 1}, {-15, -5}, {-7, -7}, {5, -7.2f}, {17, -5},
    {27, 0}, {34, 7}, {35, 15}, {33, 21}, {28, 27}, {25, 31}, {19, 30.5f}, {12, 27}, {3, 25}, {-6, 25.5f},
    {-16, 29}, {-23, 29}, {-31, 24}};
inline constexpr float roundU = 31.1f, roundV = 28.4f, roundR = 7.3f;

// Footprints to the edge of the roof (overhang included).
struct Box2 { float u0, u1, v0, v1; };
inline constexpr Box2 hall{38, 50, -10.5f, 18}, hut{-37, -27, -10.5f, -5.4f};
inline constexpr float hallRidge = 6.8f, hallEave = 3.9f, hallOver = .5f;
inline constexpr float hutPeak = 4.4f, hutEave = 2.85f, hutOver = .35f;
inline constexpr float gateU0 = -32, gateU1 = -28, gateV = -11.9f;
// Shade fan round the annexe: inner arch ring, outer post ring limit, heights.
inline constexpr float fanInner = 8.7f, fanOuter = 13.f, fanLow = 2.9f, fanHigh = 3.55f;

// Signed metres from open water (main basin or annexe), positive on the deck.
inline float water(float u, float v) {
  float d = 1e9f; bool in = false; const size_t n = std::size(basin);
  for (size_t i = 0, j = n - 1; i < n; j = i++) {
    Vec3 a{basin[j][0], 0, basin[j][1]}, b{basin[i][0], 0, basin[i][1]};
    d = std::min(d, ps::segment(u, v, a, b));
    if ((a.z > v) != (b.z > v) && u < a.x + (v - a.z) * (b.x - a.x) / (b.z - a.z)) in = !in;
  }
  return std::min(in ? -d : d, std::hypot(u - roundU, v - roundV) - roundR);
}
inline bool clearOf(Box2 b, float u, float v, float pad) {
  return u < b.u0 - pad || u > b.u1 + pad || v < b.v0 - pad || v > b.v1 + pad;
}
// Open deck: inside the rim, off the water and clear of both pavilions.
inline bool deck(float u, float v, float pad) {
  return ps::clearance(u, v) >= pad && water(u, v) >= pad && clearOf(hall, u, v, pad) && clearOf(hut, u, v, pad);
}

// A placed repeater. Model +z (lounger feet) points along (-sin yaw, cos yaw) in u,v.
struct Piece { float u, v, yaw; };
inline Vec3 along(float yaw) { return {-std::sin(yaw), 0, std::cos(yaw)}; }
inline Vec3 across(float yaw) { return {std::cos(yaw), 0, std::sin(yaw)}; }
inline bool footprintOnDeck(Piece p, float halfW, float halfL, float pad) {
  Vec3 f = along(p.yaw), r = across(p.yaw);
  for (float a : {-1.f, 1.f}) for (float b : {-1.f, 1.f})
    if (!deck(p.u + r.x * halfW * a + f.x * halfL * b, p.v + r.z * halfW * a + f.z * halfL * b, pad)) return false;
  return deck(p.u, p.v, pad);
}
inline constexpr float loungerHalfW = .36f, loungerHalfL = 1.f, parasolHalf = 1.f;

struct Panel { float a0, a1, r0, r1; };   // fan sail between edge angles a0,a1 with outer radii r0,r1
struct Layout { std::vector<Piece> loungers, parasols; std::vector<Panel> panels; std::vector<Vec3> posts; };

inline Layout layout() {
  Layout L;
  auto ok = [&](Piece p, float pad) {
    if (!footprintOnDeck(p, loungerHalfW, loungerHalfL, pad)) return false;
    for (auto& q : L.loungers) if (std::hypot(q.u - p.u, q.v - p.v) < 1.3f) return false;
    for (auto& q : L.parasols) if (std::hypot(q.u - p.u, q.v - p.v) < .75f) return false;
    return true;
  };
  // Fan: 15 degree bays from the hall corner round the annexe's back to the waist.
  const float step = 15 * pi / 180;
  std::vector<float> ang, ro;
  for (int k = 0; k <= 13; ++k) {
    float a = -50 * pi / 180 + k * step, r = fanOuter;
    auto fits = [&](float rr) {
      for (float x : {fanInner, (fanInner + rr) * .5f, rr})
        if (!deck(roundU + x * std::cos(a), roundV + x * std::sin(a), .6f)) return false;
      return true;
    };
    while (r >= fanInner + 2.6f && !fits(r)) r -= .25f;
    ang.push_back(a); ro.push_back(r >= fanInner + 2.6f ? r : 0.f);
  }
  std::vector<bool> used(ang.size(), false);
  for (size_t k = 0; k + 1 < ang.size(); ++k) {
    if (ro[k] <= 0 || ro[k + 1] <= 0) continue;
    float am = (ang[k] + ang[k + 1]) * .5f, rm = (ro[k] + ro[k + 1]) * .5f;
    if (!deck(roundU + rm * std::cos(am), roundV + rm * std::sin(am), .6f)) continue;
    L.panels.push_back({ang[k], ang[k + 1], ro[k], ro[k + 1]});
    used[k] = used[k + 1] = true;
  }
  for (size_t k = 0; k < ang.size(); ++k) if (used[k]) {
    float c = std::cos(ang[k]), s = std::sin(ang[k]);
    L.posts.push_back({roundU + fanInner * c, fanLow, roundV + fanInner * s});
    L.posts.push_back({roundU + ro[k] * c, fanHigh, roundV + ro[k] * s});
  }
  // Loungers under the fan, two a bay, feet towards the annexe.
  for (auto& p : L.panels) for (float t : {.27f, .73f}) {
    float a = p.a0 + (p.a1 - p.a0) * t, r = fanInner + .55f + loungerHalfL;
    Piece q{roundU + r * std::cos(a), roundV + r * std::sin(a), std::atan2(std::cos(a), -std::sin(a))};
    if (std::min(p.r0, p.r1) >= r + loungerHalfL + .3f && ok(q, .4f)) L.loungers.push_back(q);
  }
  // Perimeter pairs with a parasol between, 2.4 m back from the water, feet to the pool.
  // Only the back and west decks: the front is the splash pad and entrance.
  const size_t n = std::size(basin);
  float s = 0, next = 0;
  for (size_t i = 0; i < n; ++i) {
    Vec3 a{basin[i][0], 0, basin[i][1]}, b{basin[(i + 1) % n][0], 0, basin[(i + 1) % n][1]};
    float len = std::hypot(b.x - a.x, b.z - a.z);
    for (; next <= s + len; next += .9f) {
      float t = (next - s) / len; Vec3 e = a + (b - a) * t;
      Vec3 dir = unit(Vec3{(b.z - a.z), 0, -(b.x - a.x)});   // outward of a CCW ring
      Vec3 p = e + dir * 2.4f;
      for (int it = 0; it < 6; ++it) {   // settle on the 2.4 m offset of the water field
        float h = .05f, w0 = water(p.x, p.z);
        Vec3 g{(water(p.x + h, p.z) - water(p.x - h, p.z)) / (2 * h), 0, (water(p.x, p.z + h) - water(p.x, p.z - h)) / (2 * h)};
        float gl = length(g); if (gl < 1e-3f) break;
        p = p + g / gl * (2.4f - w0); dir = g / gl;
      }
      if (p.z < 4 || p.x > 30 || std::hypot(p.x - roundU, p.z - roundV) < 14.5f) continue;
      float yaw = std::atan2(dir.x, -dir.z);   // feet along -dir, towards the water
      int slot = int(std::lround(next / .9f)) % 4;
      if (slot == 3) continue;
      if (slot == 1) {
        Piece q{p.x, p.z, yaw};
        if (footprintOnDeck(q, parasolHalf * .25f, parasolHalf * .25f, .4f) &&
            std::all_of(L.loungers.begin(), L.loungers.end(), [&](Piece o) { return std::hypot(o.u - q.u, o.v - q.v) > .75f; }))
          L.parasols.push_back(q);
      } else {
        Piece q{p.x, p.z, yaw};
        if (ok(q, .5f)) L.loungers.push_back(q);
      }
    }
    s += len;
  }
  // A parasol is only kept between two loungers.
  std::erase_if(L.parasols, [&](Piece q) {
    int near = 0; for (auto& o : L.loungers) near += std::hypot(o.u - q.u, o.v - q.v) < 1.3f;
    return near < 2;
  });
  return L;
}

namespace detail {
inline const Color ochre{.86f, .63f, .30f}, hutOchre{.88f, .58f, .30f}, cream{.93f, .88f, .76f},
    terracotta{.66f, .29f, .17f}, ridgeTile{.56f, .23f, .14f}, shadow{.20f, .15f, .11f}, glass{.18f, .24f, .27f},
    frame{.90f, .89f, .85f}, fence{.30f, .60f, .24f}, sailRed{.72f, .17f, .13f}, sailCream{.94f, .89f, .78f},
    white{.93f, .93f, .91f}, cushion{.87f, .85f, .80f}, steel{.86f, .86f, .84f};
inline const Vec3 up{0, 1, 0};

// Quad oriented to face n.
inline void face4(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, Color col, Material m, float uv = 1) {
  if (dot(cross(c - a, d - b), n) >= 0) g.quad(a, b, c, d, col, m, uv, uv); else g.quad(d, c, b, a, col, m, uv, uv);
}
inline void face3(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 n, Color col, Material m) {
  if (dot(cross(b - a, c - a), n) >= 0) g.tri(a, b, c, col, m); else g.tri(a, c, b, col, m);
}

struct Hole { float s0, s1, y0, y1; bool door; };
// Wall plane from base point a with outward normal n, running L metres along t = up x n.
// Openings get real reveals, a recessed pane or door leaf, a cream surround and sill.
inline void wall(Geo& g, Vec3 a, Vec3 n, float L, float y0, float y1, std::vector<Hole> holes, Color col,
                 float depth = .22f) {
  Vec3 t = cross(up, n);
  auto P = [&](float s, float y, float off) { return Vec3{a.x + t.x * s + n.x * off, y, a.z + t.z * s + n.z * off}; };
  auto rect = [&](float s0, float s1, float ya, float yb, float off, Vec3 nn, Color c, Material m) {
    if (s1 - s0 < 1e-3f || yb - ya < 1e-3f) return;
    face4(g, P(s0, ya, off), P(s1, ya, off), P(s1, yb, off), P(s0, yb, off), nn, c, m);
  };
  std::sort(holes.begin(), holes.end(), [](const Hole& p, const Hole& q) { return p.s0 < q.s0; });
  float cur = 0;
  for (const Hole& h : holes) {
    rect(cur, h.s0, y0, y1, 0, n, col, Stucco);
    rect(h.s0, h.s1, y0, h.y0, 0, n, col, Stucco);
    rect(h.s0, h.s1, h.y1, y1, 0, n, col, Stucco);
    cur = h.s1;
    // reveals: jambs, head, sill
    face4(g, P(h.s0, h.y0, 0), P(h.s0, h.y0, -depth), P(h.s0, h.y1, -depth), P(h.s0, h.y1, 0), t, col * .9f, Stucco);
    face4(g, P(h.s1, h.y0, 0), P(h.s1, h.y0, -depth), P(h.s1, h.y1, -depth), P(h.s1, h.y1, 0), -t, col * .9f, Stucco);
    face4(g, P(h.s0, h.y1, 0), P(h.s1, h.y1, 0), P(h.s1, h.y1, -depth), P(h.s0, h.y1, -depth), -up, col * .8f, Stucco);
    if (h.y0 > y0 + 1e-3f)
      face4(g, P(h.s0, h.y0, 0), P(h.s1, h.y0, 0), P(h.s1, h.y0, -depth), P(h.s0, h.y0, -depth), up, cream, Stone);
    float w = h.s1 - h.s0, sm = (h.s0 + h.s1) * .5f;
    if (h.door) {
      rect(h.s0, h.s1, h.y0, h.y1, -depth, n, shadow, Wood);
      Vec3 c0 = P(sm, (h.y0 + h.y1) * .5f, -depth + .015f);   // leaf meeting stile
      g.box(c0, {std::abs(t.x) * .04f + std::abs(n.x) * .03f + .001f, h.y1 - h.y0 - .02f, std::abs(t.z) * .04f + std::abs(n.z) * .03f + .001f}, shadow * 1.4f, Wood);
    } else {
      rect(h.s0, h.s1, h.y0, h.y1, -depth + .06f, n, glass, Glass);
      Vec3 c0 = P(sm, (h.y0 + h.y1) * .5f, -depth + .08f);   // mullion
      g.box(c0, {std::abs(t.x) * .05f + std::abs(n.x) * .04f + .001f, h.y1 - h.y0, std::abs(t.z) * .05f + std::abs(n.z) * .04f + .001f}, frame, Paint);
      if (h.y1 - h.y0 > 1.f) {   // transom
        Vec3 c1 = P(sm, h.y0 + (h.y1 - h.y0) * .68f, -depth + .08f);
        g.box(c1, {std::abs(t.x) * w + std::abs(n.x) * .04f + .001f, .05f, std::abs(t.z) * w + std::abs(n.z) * .04f + .001f}, frame, Paint);
      }
      // projecting sill
      Vec3 sc = P(sm, h.y0 - .04f, .04f);
      g.box(sc, {std::abs(t.x) * (w + .2f) + std::abs(n.x) * .12f, .08f, std::abs(t.z) * (w + .2f) + std::abs(n.z) * .12f}, cream, Stone);
    }
    // cream surround, proud of the wall
    const float b = .11f, pr = .035f;
    rect(h.s0 - b, h.s0, h.y0, h.y1 + b, pr, n, cream, Stucco);
    rect(h.s1, h.s1 + b, h.y0, h.y1 + b, pr, n, cream, Stucco);
    rect(h.s0, h.s1, h.y1, h.y1 + b, pr, n, cream, Stucco);
    face4(g, P(h.s0 - b, h.y1 + b, 0), P(h.s1 + b, h.y1 + b, 0), P(h.s1 + b, h.y1 + b, pr), P(h.s0 - b, h.y1 + b, pr), up, cream, Stucco);
    face4(g, P(h.s0 - b, h.y0, 0), P(h.s0 - b, h.y0, pr), P(h.s0 - b, h.y1 + b, pr), P(h.s0 - b, h.y1 + b, 0), -t, cream, Stucco);
    face4(g, P(h.s1 + b, h.y0, 0), P(h.s1 + b, h.y0, pr), P(h.s1 + b, h.y1 + b, pr), P(h.s1 + b, h.y1 + b, 0), t, cream, Stucco);
  }
  rect(cur, L, y0, y1, 0, n, col, Stucco);
}

// Moulded band round a rectangular wall footprint (plinth, cornice).
inline void band(Geo& g, Box2 w, float y0, float y1, float proud, Color c) {
  Box2 o{w.u0 - proud, w.u1 + proud, w.v0 - proud, w.v1 + proud};
  Vec3 q[4] = {{o.u0, 0, o.v0}, {o.u1, 0, o.v0}, {o.u1, 0, o.v1}, {o.u0, 0, o.v1}};
  for (int k = 0; k < 4; ++k) {
    Vec3 a = q[k], b = q[(k + 1) % 4], n = unit(cross(b - a, up)) * -1.f;
    face4(g, {a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}, n, c, Stucco);
  }
  face4(g, {o.u0, y1, o.v0}, {o.u1, y1, o.v0}, {o.u1, y1, o.v1}, {o.u0, y1, o.v1}, up, c, Stucco);   // drip top
  face4(g, {o.u0, y0, o.v0}, {o.u1, y0, o.v0}, {o.u1, y0, o.v1}, {o.u0, y0, o.v1}, -up, c, Stucco);
}

// Hipped tiled roof over eave footprint e, walls w below; soffit, fascia, half round ridge and hip tiles.
inline void hipRoof(Geo& g, Box2 e, Box2 w, float eave, float ridge, bool detail) {
  const float cr = .085f;
  ridge -= cr * (.45f + std::cos(pi / 6));   // the hexagonal ridge tiles' flat top meets the surveyed peak
  float W = e.u1 - e.u0, D = e.v1 - e.v0, uc = (e.u0 + e.u1) * .5f, vc = (e.v0 + e.v1) * .5f;
  Vec3 c00{e.u0, eave, e.v0}, c10{e.u1, eave, e.v0}, c11{e.u1, eave, e.v1}, c01{e.u0, eave, e.v1}, r0, r1;
  if (D >= W) { r0 = {uc, ridge, e.v0 + W * .5f}; r1 = {uc, ridge, e.v1 - W * .5f}; }
  else { r0 = {e.u0 + D * .5f, ridge, vc}; r1 = {e.u1 - D * .5f, ridge, vc}; }
  if (D >= W) {
    face4(g, c00, c01, r1, r0, {-1, 1, 0}, terracotta, Tile, 1.2f);
    face4(g, c10, c11, r1, r0, {1, 1, 0}, terracotta, Tile, 1.2f);
    face3(g, c00, c10, r0, {0, 1, -1}, terracotta, Tile);
    face3(g, c01, c11, r1, {0, 1, 1}, terracotta, Tile);
  } else {
    face4(g, c00, c10, r1, r0, {0, 1, -1}, terracotta, Tile, 1.2f);
    face4(g, c01, c11, r1, r0, {0, 1, 1}, terracotta, Tile, 1.2f);
    face3(g, c00, c01, r0, {-1, 1, 0}, terracotta, Tile);
    face3(g, c10, c11, r1, {1, 1, 0}, terracotta, Tile);
  }
  if (!detail) return;
  const float fy = eave - .2f;
  Vec3 e4[4] = {c00, c10, c11, c01};
  Vec3 w4[4] = {{w.u0, fy, w.v0}, {w.u1, fy, w.v0}, {w.u1, fy, w.v1}, {w.u0, fy, w.v1}};
  for (int k = 0; k < 4; ++k) {
    Vec3 a = e4[k], b = e4[(k + 1) % 4], n = unit(cross(b - a, up)) * -1.f;
    face4(g, {a.x, fy, a.z}, {b.x, fy, b.z}, b, a, n, cream, Paint);   // fascia
    face4(g, {a.x, fy, a.z}, {b.x, fy, b.z}, w4[(k + 1) % 4], w4[k], -up, cream * .85f, Stucco);   // soffit
  }
  auto cap = [&](Vec3 a, Vec3 b) { g.tube(a + up * (cr * .45f), b + up * (cr * .45f), cr, ridgeTile, Tile, 6); };
  cap(r0, r1);
  cap(c00, r0); cap(D >= W ? c10 : c01, r0); cap(c11, r1); cap(D >= W ? c01 : c10, r1);
  // eave tile course: a slightly darker drip line along the eaves
  for (int k = 0; k < 4; ++k) g.tube(e4[k] + up * .03f, e4[(k + 1) % 4] + up * .03f, .045f, ridgeTile * 1.05f, Tile, 5);
}

inline void finishLocal(Geo& g, float ou, float ov) { g.transform({0, 0}, {-ou, 0, -ov}); }

// Main changing building: long west service face to the pool, hipped Drive 23 over-roof.
inline Mesh hallMesh(bool near) {
  Geo g;
  Box2 w{hall.u0 + hallOver, hall.u1 - hallOver, hall.v0 + hallOver, hall.v1 - hallOver};
  const float base = .08f, top = hallEave - .2f;
  if (near) {
    const float dy = 2.55f;
    wall(g, {w.u0, 0, w.v0}, {-1, 0, 0}, w.v1 - w.v0, base, top,
         {{3.f, 4.6f, .11f, dy, true}, {6.5f, 8.f, 1.9f, 2.7f, false}, {10.f, 11.5f, 1.9f, 2.7f, false},
          {15.5f, 17.f, 1.9f, 2.7f, false}, {19.5f, 21.f, 1.9f, 2.7f, false}, {23.f, 24.6f, .11f, dy, true}}, ochre);
    wall(g, {w.u1, 0, w.v0}, {0, 0, -1}, w.u1 - w.u0, base, top,
         {{2.5f, 4.f, 1.f, 2.4f, false}, {7.f, 8.5f, 1.f, 2.4f, false}}, ochre);
    wall(g, {w.u0, 0, w.v1}, {0, 0, 1}, w.u1 - w.u0, base, top,
         {{1.5f, 2.9f, 1.5f, 2.5f, false}, {4.7f, 6.3f, .11f, dy, true}, {8.1f, 9.5f, 1.5f, 2.5f, false}}, ochre);
    wall(g, {w.u1, 0, w.v1}, {1, 0, 0}, w.v1 - w.v0, base, top,
         {{4.f, 5.4f, 1.9f, 2.7f, false}, {12.f, 13.4f, .11f, 2.4f, true}, {20.f, 21.4f, 1.9f, 2.7f, false}}, ochre);
    band(g, w, base, .45f, .04f, cream);
    band(g, w, top - .3f, top, .07f, cream);
    hipRoof(g, hall, w, hallEave, hallRidge, true);
  } else {
    g.extrude({{w.u0, 0, w.v0}, {w.u1, 0, w.v0}, {w.u1, 0, w.v1}, {w.u0, 0, w.v1}}, base, top - base, ochre, Stucco);
    hipRoof(g, hall, w, hallEave, hallRidge, false);
  }
  finishLocal(g, (hall.u0 + hall.u1) * .5f, (hall.v0 + hall.v1) * .5f);
  return std::move(g.m);
}

// Entrance hut with its awning, plus the closed front gate in the fence line.
inline Mesh hutMesh(bool near) {
  Geo g;
  Box2 w{hut.u0 + hutOver, hut.u1 - hutOver, hut.v0 + hutOver, hut.v1 - hutOver};
  const float base = .08f, top = hutEave - .15f;
  if (near) {
    // front to the road and gate; door under the hood, ticket window under the awning
    wall(g, {w.u1, 0, w.v0}, {0, 0, -1}, w.u1 - w.u0, base, top,
         {{2.1f, 3.2f, .11f, 2.2f, true}, {6.45f, 7.85f, 1.f, 2.f, false}}, hutOchre, .26f);
    wall(g, {w.u0, 0, w.v1}, {0, 0, 1}, w.u1 - w.u0, base, top, {{3.5f, 4.7f, 1.1f, 2.f, false}}, hutOchre);
    wall(g, {w.u1, 0, w.v1}, {1, 0, 0}, w.v1 - w.v0, base, top, {{1.6f, 2.8f, 1.1f, 2.f, false}}, hutOchre);
    wall(g, {w.u0, 0, w.v0}, {-1, 0, 0}, w.v1 - w.v0, base, top, {}, hutOchre);
    band(g, w, base, .4f, .04f, cream);
    band(g, w, top - .25f, top, .06f, cream);
    for (float u : {w.u0, w.u1}) for (float v : {w.v0, w.v1})   // cream corner pilasters
      g.box({u, (base + top - .25f) * .5f, v}, {.34f, top - .25f - base, .34f}, cream, Stucco);
    // canvas awning over the ticket window: sloped cloth, valance, two arms
    float au0 = w.u1 - 8.05f, au1 = w.u1 - 6.25f, y0 = 2.38f, y1 = 2.0f, out = .85f;
    Vec3 a{au1, y0, w.v0}, b{au0, y0, w.v0}, c{au0, y1, w.v0 - out}, d{au1, y1, w.v0 - out};
    face4(g, a, b, c, d, {0, 1, -.5f}, sailRed, Cloth);
    face4(g, d, c, {au0, y1 - .18f, w.v0 - out}, {au1, y1 - .18f, w.v0 - out}, {0, 0, -1}, cream, Cloth);
    for (float u : {au0 + .05f, au1 - .05f}) g.beam({u, y0 - .35f, w.v0}, {u, y1, w.v0 - out + .03f}, .03f, .03f, shadow, Metal);
    // shading hood over the door
    float du = w.u1 - 2.65f;
    g.box({du, 2.5f, w.v0 - .25f}, {1.6f, .1f, .5f}, cream, Stucco);
    // closed gate: two green posts and two framed mesh leaves
    for (float u : {gateU0 + .07f, gateU1 - .07f}) g.box({u, 1.06f, gateV}, {.12f, 1.9f, .12f}, fence * .85f, Metal);
    for (int k = 0; k < 2; ++k) {
      float u0 = k ? (gateU0 + gateU1) * .5f + .01f : gateU0 + .14f, u1 = k ? gateU1 - .14f : (gateU0 + gateU1) * .5f - .01f;
      g.box({(u0 + u1) * .5f, 1.86f, gateV}, {u1 - u0, .06f, .06f}, fence * .85f, Metal);
      g.box({(u0 + u1) * .5f, .2f, gateV}, {u1 - u0, .06f, .06f}, fence * .85f, Metal);
      for (float u : {u0 + .03f, u1 - .03f}) g.box({u, 1.03f, gateV}, {.06f, 1.6f, .06f}, fence * .85f, Metal);
      face4(g, {u0, .23f, gateV}, {u1, .23f, gateV}, {u1, 1.83f, gateV}, {u0, 1.83f, gateV}, {0, 0, -1}, fence, Paint);
    }
    hipRoof(g, hut, w, hutEave, hutPeak, true);
  } else {
    g.extrude({{w.u0, 0, w.v0}, {w.u1, 0, w.v0}, {w.u1, 0, w.v1}, {w.u0, 0, w.v1}}, base, top - base, hutOchre, Stucco);
    hipRoof(g, hut, w, hutEave, hutPeak, false);
    face4(g, {gateU0, .11f, gateV}, {gateU1, .11f, gateV}, {gateU1, 1.95f, gateV}, {gateU0, 1.95f, gateV}, {0, 0, -1}, fence, Paint);
  }
  finishLocal(g, (hut.u0 + hut.u1) * .5f, (hut.v0 + hut.v1) * .5f);
  return std::move(g.m);
}

// Red and cream fan: sagging sails between the inner arch ring and the taller outer posts.
inline Mesh fanMesh(const Layout& L) {
  Geo g;
  auto at = [](float a, float r, float y) { return Vec3{roundU + r * std::cos(a), y, roundV + r * std::sin(a)}; };
  int k = 0;
  for (const Panel& p : L.panels) {
    const int NS = 5, NT = 5; const float gap = .045f;
    float a0 = p.a0 + gap, a1 = p.a1 - gap;
    Color col = (k++ & 1) ? sailCream : sailRed;
    auto pos = [&](float s, float t) {
      float a = a0 + (a1 - a0) * t, ro = p.r0 + (p.r1 - p.r0) * t - .12f, ri = fanInner + .1f;
      float y = fanLow + .1f + (fanHigh - fanLow - .05f) * s - .22f * std::sin(pi * s) * std::sin(pi * t);
      return at(a, ri + (ro - ri) * s, y);
    };
    uint32_t first = uint32_t(g.m.v.size());
    for (int i = 0; i < NS; ++i) for (int j = 0; j < NT; ++j) {
      float s = float(i) / (NS - 1), t = float(j) / (NT - 1), h = .01f;
      Vec3 ds = pos(std::min(1.f, s + h), t) - pos(std::max(0.f, s - h), t);
      Vec3 dt = pos(s, std::min(1.f, t + h)) - pos(s, std::max(0.f, t - h));
      Vec3 n = unit(cross(dt, ds)); if (n.y < 0) n = -n;
      g.vtx(pos(s, t), n, t * 4, s * 4, col, Cloth);
    }
    for (int i = 0; i + 1 < NS; ++i) for (int j = 0; j + 1 < NT; ++j) {
      uint32_t a = first + i * NT + j, b = a + 1, c = a + NT + 1, d = a + NT;
      Vec3 fn = cross(g.m.v[b].p - g.m.v[a].p, g.m.v[c].p - g.m.v[a].p);
      if (fn.y >= 0) g.quad4(a, b, c, d); else g.quad4(a, d, c, b);
    }
    // inner arch between the two inner posts
    std::vector<Vec3> arch;
    for (int j = 0; j <= 6; ++j) {
      float t = j / 6.f;
      arch.push_back(at(p.a0 + (p.a1 - p.a0) * t, fanInner, fanLow + .05f + .28f * std::sin(pi * t)));
    }
    g.pipe(arch, .05f, steel, Metal, 6);
    g.tube(at(p.a0, p.r0, fanHigh + .05f), at(p.a1, p.r1, fanHigh + .05f), .025f, steel, Metal, 5);   // outer edge rail
  }
  for (Vec3 q : L.posts) {
    g.tube({q.x, ps::deck, q.z}, {q.x, q.y + .05f, q.z}, .075f, steel, Metal, 8);
    g.box({q.x, ps::deck + .015f, q.z}, {.3f, .03f, .3f}, steel * .9f, Metal);
  }
  finishLocal(g, roundU, roundV);
  return std::move(g.m);
}

// White lounger, origin on the deck under its middle, feet along +z.
inline Mesh loungerMesh(bool near) {
  Geo g;
  Vec3 bz = unit(Vec3{0, .49f, -.6f}), bx{1, 0, 0}, by = cross(bz, bx);
  if (near) {
    for (float x : {-.29f, .29f}) for (float z : {-.62f, .86f}) g.box({x, .15f, z}, {.05f, .3f, .05f}, white, Paint);
    for (float x : {-.31f, .31f}) g.box({x, .31f, .3f}, {.04f, .06f, 1.3f}, white, Paint);
    g.box({0, .29f, .3f}, {.6f, .03f, 1.28f}, white, Paint);
    g.box({0, .35f, .3f}, {.62f, .06f, 1.3f}, cushion, Cloth);
    g.boxAxes(Vec3{0, .6f, -.65f}, bx, by, bz, {.31f, .035f, .3875f}, cushion, Cloth);
    for (float x : {-.31f, .31f}) g.beam({x, .32f, -.35f}, {x, .7f, -.82f}, .035f, .04f, white, Paint);
  } else {
    g.box({0, .19f, .3f}, {.62f, .38f, 1.3f}, cushion, Cloth);
    g.boxAxes(Vec3{0, .6f, -.65f}, bx, by, bz, {.31f, .04f, .3875f}, cushion, Cloth);
    g.box({0, .19f, -.55f}, {.6f, .38f, .2f}, white, Paint);
  }
  return std::move(g.m);
}

// Square white parasol on a weighted base, origin on the deck.
inline Mesh parasolMesh(bool near) {
  Geo g;
  const float h = parasolHalf, edge = 2.1f, apex = 2.48f;
  Vec3 c[4] = {{-h, edge, -h}, {h, edge, -h}, {h, edge, h}, {-h, edge, h}};
  for (int k = 0; k < 4; ++k) {
    Vec3 a = c[k], b = c[(k + 1) % 4], m = (a + b) * .5f;
    face3(g, a, b, {0, apex, 0}, Vec3{m.x, 1.5f, m.z}, white, Cloth);
    if (near) face4(g, a, b, b - up * .13f, a - up * .13f, Vec3{m.x, 0, m.z}, white * .97f, Cloth);
  }
  g.tube({0, 0, 0}, {0, apex + .06f, 0}, .028f, near ? white : white * .9f, Metal, near ? 6 : 4);
  if (near) {
    g.box({0, .045f, 0}, {.5f, .09f, .5f}, Color{.78f, .76f, .72f}, Concrete);
    for (int k = 0; k < 4; ++k) g.beam({0, 1.8f, 0}, c[k] * .55f + up * (edge * .45f + .04f), .02f, .02f, white, Metal);
  }
  return std::move(g.m);
}
} // namespace detail

// Static Beach Centrale pool club. Adds nothing unless every survey control matches.
inline void build(Scene& scene, const MapData& map) {
  if (!ps::valid(map)) return;
  using namespace detail;
  const float yaw = std::atan2(ps::sinA, ps::cosA);
  auto put = [&](uint32_t mesh, float u, float y, float v, float ry, float n0, float n1) {
    Instance o; o.mesh = mesh; o.p = ps::world(u, y, v); o.yaw = yaw + ry; o.nearD = n0; o.farD = n1;
    scene.objects.push_back(o);
  };
  const Layout L = layout();
  const float hu = (hall.u0 + hall.u1) * .5f, hv = (hall.v0 + hall.v1) * .5f;
  const float tu = (hut.u0 + hut.u1) * .5f, tv = (hut.v0 + hut.v1) * .5f;
  const uint32_t hallIds[]{scene.add(hallMesh(true)), scene.add(hallMesh(false))};
  const uint32_t hutIds[]{scene.add(hutMesh(true)), scene.add(hutMesh(false))};
  pooldetail::shareBounds(scene, hallIds);
  pooldetail::shareBounds(scene, hutIds);
  put(hallIds[0], hu, 0, hv, 0, 0, 420);
  put(hallIds[1], hu, 0, hv, 0, 420, 3200);
  put(hutIds[0], tu, 0, tv, 0, 0, 300);
  put(hutIds[1], tu, 0, tv, 0, 300, 1800);
  put(scene.add(fanMesh(L)), roundU, 0, roundV, 0, 0, 1100);
  uint32_t ln = scene.add(loungerMesh(true)), lf = scene.add(loungerMesh(false));
  uint32_t pn = scene.add(parasolMesh(true)), pf = scene.add(parasolMesh(false));
  const uint32_t chairs[]{ln, lf}, shades[]{pn, pf};
  pooldetail::shareBounds(scene, chairs);
  pooldetail::shareBounds(scene, shades);
  for (const Piece& p : L.loungers) { put(ln, p.u, ps::deck, p.v, p.yaw, 0, 90); put(lf, p.u, ps::deck, p.v, p.yaw, 90, 420); }
  for (const Piece& p : L.parasols) { put(pn, p.u, ps::deck, p.v, p.yaw, 0, 140); put(pf, p.u, ps::deck, p.v, p.yaw, 140, 650); }
}
} // namespace pearl::poolclub
