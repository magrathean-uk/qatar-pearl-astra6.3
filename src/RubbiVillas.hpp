#pragma once
// Ras Bu Al Rubbi villas (docs/Rubbi.md): meshes for the thirteen Street 151 compounds defined in RubbiPlots.hpp.
// Private to the Landmarks layer; portable C++23 on Geo.hpp. Every plot mesh is authored in its house frame
// (local x = u, local z = -v) and placed at rubbi::origin(i) with the plot yaw, so the rigid instance transform puts the
// wall outer faces on rubbi::compound(i) and the house walls on rubbi::house(i). Windows and the entrance portico
// are shared meshes instanced on the facades. Three plot bands share one bounds box (walls and ridge in all three).
#include "Geo.hpp"
#include "RubbiPlots.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace pearl::rubbi {

constexpr float kNear = 140.f, kMid = 450.f, kFar = 2500.f;   // band ends (m, camera to bounds centre)
constexpr float kEave = 0.9f, kPitch = 0.42f;                   // eave overhang, roof slope (rise per run, ~23 deg)

namespace detail {
constexpr float kPi = 3.14159265358979f;
constexpr Color stone{.93f, .89f, .80f}, plinth{.72f, .66f, .56f}, bronze{.21f, .17f, .13f}, glass{.11f, .21f, .22f},
                pavers{.88f, .84f, .76f}, drive{.78f, .73f, .65f}, hedge{.25f, .36f, .19f}, lantern{1.f, .86f, .62f},
                fascia{.95f, .92f, .85f}, door{.30f, .20f, .13f};
constexpr Color renders[6] = {{.91f, .84f, .72f}, {.94f, .89f, .79f}, {.87f, .79f, .67f},
                              {.93f, .87f, .80f}, {.89f, .82f, .70f}, {.95f, .91f, .84f}};
constexpr Color roofs[4] = {{.68f, .31f, .21f}, {.73f, .37f, .25f}, {.62f, .28f, .19f}, {.70f, .41f, .28f}};

inline Vec3 L(float u, float y, float v) { return {u, y, -v}; }
inline P2 uvOf(const PlotData& p, P2 w) { float u, v; toLocal(p, w.x, w.z, u, v); return {u, v}; }

inline void quadOut(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 out, Color col, Material m) {
  if (dot(cross(c - a, d - b), out) < 0) g.quad(a, d, c, b, col, m); else g.quad(a, b, c, d, col, m);
}
inline void triOut(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 out, Color col, Material m) {
  if (dot(cross(b - a, c - a), out) < 0) g.tri(a, c, b, col, m); else g.tri(a, b, c, col, m);
}
// Axis-aligned local box from u/v/y ranges.
inline void boxUV(Geo& g, float u0, float u1, float y0, float y1, float v0, float v1, Color c, Material m) {
  g.box({(u0 + u1) * .5f, (y0 + y1) * .5f, -(v0 + v1) * .5f}, {u1 - u0, y1 - y0, v1 - v0}, c, m);
}
// Mitred wall frame on a convex ring (local u,v): segment k runs ring[k] -> ring[k+1], thickness kWallT inside, so the
// outer faces lie exactly on the ring. heights[k] < 0 leaves an opening (gate).
inline std::vector<P2> insetRing(const std::vector<P2>& r, float t) {
  size_t n = r.size(); std::vector<P2> out(n);
  float sg = 0; for (size_t k = 0; k < n; ++k) { P2 a = r[k], b = r[(k + 1) % n]; sg += a.x * b.z - b.x * a.z; }
  sg = sg > 0 ? 1.f : -1.f;
  for (size_t k = 0; k < n; ++k) {
    P2 p = r[(k + n - 1) % n], c = r[k], q = r[(k + 1) % n];
    float e1x = c.x - p.x, e1z = c.z - p.z, l1 = std::hypot(e1x, e1z), e2x = q.x - c.x, e2z = q.z - c.z, l2 = std::hypot(e2x, e2z);
    float n1x = -e1z / l1 * sg, n1z = e1x / l1 * sg, n2x = -e2z / l2 * sg, n2z = e2x / l2 * sg;   // inward normals
    float bx = n1x + n2x, bz = n1z + n2z, d = bx * n1x + bz * n1z;
    out[k] = {c.x + bx * t / d, c.z + bz * t / d};
  }
  return out;
}
inline void wallFrame(Geo& g, const std::vector<P2>& r, const std::vector<float>& y1, float y0, float t, Color c, Material m, bool top) {
  auto in = insetRing(r, t); size_t n = r.size();
  for (size_t k = 0; k < n; ++k) {
    if (y1[k] <= y0) continue;
    P2 a = r[k], b = r[(k + 1) % n], ai = in[k], bi = in[(k + 1) % n];
    if (std::hypot(b.x - a.x, b.z - a.z) < 1e-3f) continue;
    g.prism({L(a.x, 0, a.z), L(b.x, 0, b.z), L(bi.x, 0, bi.z), L(ai.x, 0, ai.z)}, {}, y0, y1[k] - y0, c, m, top, false);
  }
}
inline void fixLeaves(Geo& g, Geo::Mark from) {   // solid untextured leaves keep u >= 4 (contract atlas rule)
  for (size_t k = from.v; k < g.m.v.size(); ++k) if (g.m.v[k].mat == Leaves) g.m.v[k].u = 4.25f + std::fabs(std::fmod(g.m.v[k].u, 1.f)) * .5f;
}

struct Look { Color render, roof; int upper; };
inline Look look(int i) { return {renders[(i * 5 + 1) % 6], roofs[(i * 3) % 4], i % 3}; }

// Hip roof over rectangle [u0,u1]x[v0,v1] from y0; ridge cap included (it sets the top of the bounds box).
inline void hipRoof(Geo& g, float u0, float u1, float v0, float v1, float y0, Color c, bool fasciaBand, bool caps) {
  float W = u1 - u0, D = v1 - v0, uc = (u0 + u1) * .5f, vc = (v0 + v1) * .5f;
  float rise = std::min(W, D) * .5f * kPitch, top = y0 + rise;
  Vec3 a = L(u0, y0, v0), b = L(u1, y0, v0), cc = L(u1, y0, v1), d = L(u0, y0, v1);
  Vec3 r0, r1;
  if (std::fabs(W - D) < .05f) { r0 = r1 = L(uc, top, vc); }
  else if (W > D) { r0 = L(u0 + D * .5f, top, vc); r1 = L(u1 - D * .5f, top, vc); }
  else { r0 = L(uc, top, v0 + W * .5f); r1 = L(uc, top, v1 - W * .5f); }
  bool alongU = W > D + .05f, alongV = D > W + .05f;
  if (alongU) {
    quadOut(g, d, cc, r1, r0, {0, 1, -1}, c, Tile);   // front slope (v1 side, local -z)
    quadOut(g, a, b, r1, r0, {0, 1, 1}, c, Tile);
    triOut(g, a, d, r0, {-1, 1, 0}, c, Tile); triOut(g, b, cc, r1, {1, 1, 0}, c, Tile);
  } else if (alongV) {
    quadOut(g, a, d, r1, r0, {-1, 1, 0}, c, Tile);
    quadOut(g, b, cc, r1, r0, {1, 1, 0}, c, Tile);
    triOut(g, a, b, r0, {0, 1, 1}, c, Tile); triOut(g, d, cc, r1, {0, 1, -1}, c, Tile);
  } else {
    triOut(g, d, cc, r0, {0, 1, -1}, c, Tile); triOut(g, a, b, r0, {0, 1, 1}, c, Tile);
    triOut(g, a, d, r0, {-1, 1, 0}, c, Tile); triOut(g, b, cc, r0, {1, 1, 0}, c, Tile);
  }
  Color cap = c * .82f;
  Vec3 lift{0, .07f, 0};
  if (alongU || alongV) g.beam(r0 + lift, r1 + lift, .26f, .16f, cap, Tile);
  else g.box(r0 + Vec3{0, .06f, 0}, {.34f, .26f, .34f}, cap, Tile);   // apex block stands above the four hip caps
  if (caps) {
    g.beam(a + lift * .6f, r0 + lift, .2f, .12f, cap, Tile); g.beam(d + lift * .6f, r0 + lift, .2f, .12f, cap, Tile);
    g.beam(b + lift * .6f, r1 + lift, .2f, .12f, cap, Tile); g.beam(cc + lift * .6f, r1 + lift, .2f, .12f, cap, Tile);
  }
  if (fasciaBand) {   // fascia and soffit of the deep eaves
    float y = y0 - .28f;
    quadOut(g, L(u0, y, v1), L(u1, y, v1), L(u1, y0, v1), L(u0, y0, v1), {0, 0, -1}, fascia, Stucco);
    quadOut(g, L(u0, y, v0), L(u1, y, v0), L(u1, y0, v0), L(u0, y0, v0), {0, 0, 1}, fascia, Stucco);
    quadOut(g, L(u0, y, v0), L(u0, y, v1), L(u0, y0, v1), L(u0, y0, v0), {-1, 0, 0}, fascia, Stucco);
    quadOut(g, L(u1, y, v0), L(u1, y, v1), L(u1, y0, v1), L(u1, y0, v0), {1, 0, 0}, fascia, Stucco);
    quadOut(g, L(u0, y, v0), L(u1, y, v0), L(u1, y, v1), L(u0, y, v1), {0, -1, 0}, fascia * .9f, Stucco);
  }
}

// Shared window: wall plane z = 0, outward -z, origin bottom centre of the opening.
inline Mesh window(float W, float H, int kind) {
  Geo g;
  const float s = .16f;
  boxUV(g, -W / 2 - s, -W / 2, 0, H, 0, .10f, stone, Stone);           // jambs (inner faces are the shaded reveal)
  boxUV(g, W / 2, W / 2 + s, 0, H, 0, .10f, stone, Stone);
  boxUV(g, -W / 2 - s - .04f, W / 2 + s + .04f, H, H + .24f, 0, .15f, stone, Stone);   // lintel
  boxUV(g, -W / 2 - s + .02f, W / 2 + s - .02f, -.10f, 0, 0, .19f, stone, Stone);      // sill
  const float f = .06f, z0 = .012f, z1 = .055f;
  boxUV(g, -W / 2, -W / 2 + f, 0, H, z0, z1, bronze, Paint); boxUV(g, W / 2 - f, W / 2, 0, H, z0, z1, bronze, Paint);
  boxUV(g, -W / 2 + f, W / 2 - f, H - f, H, z0, z1, bronze, Paint); boxUV(g, -W / 2 + f, W / 2 - f, 0, f, z0, z1, bronze, Paint);
  boxUV(g, -.025f, .025f, f, H - f, z0, z1 + .01f, bronze, Paint);                       // mullion
  float t = H * (kind == 2 ? .62f : .74f);
  boxUV(g, -W / 2 + f, -.025f, t - .025f, t + .025f, z0, z1, bronze, Paint);           // transoms
  boxUV(g, .025f, W / 2 - f, t - .025f, t + .025f, z0, z1, bronze, Paint);
  quadOut(g, L(-W / 2 + f, f, .03f), L(W / 2 - f, f, .03f), L(W / 2 - f, H - f, .03f), L(-W / 2 + f, H - f, .03f),
          {0, 0, -1}, glass, Glass);
  if (kind == 1) {   // balconette: rail, bottom bar and pickets in dark bronze, standing off the sill
    float z = .30f, u0 = -W / 2 - .05f, u1 = W / 2 + .05f;
    g.beam(L(u0, 1.0f, z), L(u1, 1.0f, z), .05f, .05f, bronze, Metal);
    g.beam(L(u0, .12f, z), L(u1, .12f, z), .04f, .04f, bronze, Metal);
    int n = int(W / .14f);
    for (int k = 0; k <= n; ++k) { float u = u0 + (u1 - u0) * k / n; g.beam(L(u, .14f, z), L(u, .98f, z), .022f, .022f, bronze, Metal); }
    g.beam(L(u0, .12f, .02f), L(u0, .12f, z), .04f, .04f, bronze, Metal); g.beam(L(u1, .12f, .02f), L(u1, .12f, z), .04f, .04f, bronze, Metal);
  }
  return std::move(g.m);
}
// Shared entrance: recessed panelled door in a deep stone frame under a flat portico on two square columns.
inline Mesh entrance() {
  Geo g;
  boxUV(g, -1.35f, -1.05f, 0, 3.2f, 0, .14f, stone, Stone); boxUV(g, 1.05f, 1.35f, 0, 3.2f, 0, .14f, stone, Stone);
  boxUV(g, -1.35f, 1.35f, 3.2f, 3.5f, 0, .14f, stone, Stone);
  quadOut(g, L(-1.05f, 0, .02f), L(1.05f, 0, .02f), L(1.05f, 3.2f, .02f), L(-1.05f, 3.2f, .02f), {0, 0, -1}, door, Wood);
  for (float u : {-.55f, .55f}) {
    boxUV(g, u - .38f, u + .38f, .3f, 1.35f, .02f, .06f, door * .8f, Wood); boxUV(g, u - .38f, u + .38f, 1.6f, 2.9f, .02f, .06f, door * .8f, Wood);
  }
  boxUV(g, -.03f, .03f, 0, 3.2f, .02f, .07f, bronze, Metal);
  boxUV(g, -1.9f, 1.9f, 3.65f, 4.0f, 0, 2.1f, stone, Stone);                      // portico slab
  for (float u : {-1.6f, 1.6f}) boxUV(g, u - .17f, u + .17f, 0, 3.65f, 1.6f, 1.94f, stone, Stone);
  boxUV(g, -1.9f, 1.9f, -.02f, .14f, 0, 2.1f, plinth, Stone);                     // step
  return std::move(g.m);
}

struct Shared { uint32_t win[3]{}, entry = 0; };
constexpr float kWinW[3] = {1.5f, 1.4f, 2.2f}, kWinH[3] = {2.5f, 2.3f, 1.6f};

struct Slot { float u, y, v, yaw; int kind; };
// Window slots on the house (local u,y,v; yaw relative to the house).
inline std::vector<Slot> slots(int i) {
  const PlotData& p = kData[size_t(i)]; auto rs = houseRects(i); Look lk = look(i);
  float ue = -p.side * std::max(1.95f, p.w * .5f - kCarportW - 2.f);   // entrance u (beside the carport)
  std::vector<Slot> out;
  auto inWing = [&](float u, float v) { for (size_t r = 1; r < rs.size(); ++r) if (u > rs[r].u0 - .9f && u < rs[r].u1 + .9f && v > rs[r].v0 - .9f && v < rs[r].v1 + .9f) return true; return false; };
  auto face = [&](float len, float fixed, int dir) {   // dir 0 front, 1 right, 2 back, 3 left
    int n = std::max(1, int((len - 1.4f) / 3.3f)); float s = len / n;
    for (int k = 0; k < n; ++k) {
      float t = -len / 2 + s * (k + .5f), u = 0, v = 0, yaw = 0;
      if (dir == 0) { u = t; v = fixed; yaw = 0; } else if (dir == 2) { u = -t; v = -fixed; yaw = kPi; }
      else if (dir == 1) { u = fixed; v = t; yaw = kPi / 2; } else { u = -fixed; v = t; yaw = -kPi / 2; }
      bool entry = dir == 0 && std::fabs(u - ue) < 2.9f;
      bool port = dir == 0 && u * p.side > p.w * .5f - kCarportW - .3f;
      if (!entry && !port && !inWing(u, v)) out.push_back({u, dir == 0 ? .75f : .9f, v, yaw, dir == 0 ? 0 : 2});
      int up = (dir == 2 || entry || lk.upper != 2) ? 1 : 2;
      out.push_back({u, up == 1 ? 4.25f : 4.9f, v, yaw, up});
    }
  };
  face(p.w, p.d / 2, 0); face(p.w, p.d / 2, 2); face(p.d, p.w / 2, 1); face(p.d, p.w / 2, 3);
  for (size_t r = 1; r < rs.size(); ++r) {   // wing fronts and outer ends: ground floor only
    Rect w = rs[r]; float uc = (w.u0 + w.u1) * .5f, vc = (w.v0 + w.v1) * .5f;
    out.push_back({uc, .9f, w.v1, 0, 2});
    bool right = w.u0 >= p.w / 2 - .01f;
    out.push_back({right ? w.u1 : w.u0, .9f, vc, right ? kPi / 2 : -kPi / 2, 2});
  }
  out.push_back({ue, 0, p.d / 2, 0, -1});   // entrance marker (kind -1)
  return out;
}

// One plot at one band: 0 near, 1 mid, 2 far.
inline Mesh plot(int i, int band) {
  const PlotData& p = kData[size_t(i)]; Look lk = look(i); Geo g; Geo::Mark leaves = g.mark();
  GateSpan gs = gateSpan(i);
  P2 lot[4]; for (int k = 0; k < 4; ++k) lot[k] = uvOf(p, p.lot[size_t(k)]);
  float vf = lot[0].z;   // front edge v (straight, perpendicular to the facing)
  Color wallC = lk.render * 1.02f; wallC = {std::min(wallC.x, 1.f), std::min(wallC.y, 1.f), std::min(wallC.z, 1.f)};
  // ---- boundary walls (outer faces on the perimeter, mitred), open at the two gates
  std::vector<P2> ring; for (P2 w : compound(i)) ring.push_back(uvOf(p, w));
  const std::vector<float> wallH{kFrontWall, -1, kFrontWall + .6f, -1, kFrontWall, kSideWall, kSideWall, kSideWall};
  wallFrame(g, ring, wallH, kBase, kWallT, wallC, Stucco, band == 2);
  if (band < 2) {   // stone copings flush with the outer face
    for (size_t k = 0; k < ring.size(); ++k) if (wallH[k] > 0) {
      std::vector<float> one(ring.size(), -1.f); one[k] = wallH[k] + .09f;
      Geo::Mark mk = g.mark();
      wallFrame(g, ring, one, 0.f, kWallT + .02f, stone, Stone, true);
      for (size_t q = mk.v; q < g.m.v.size(); ++q) if (g.m.v[q].p.y < .5f) g.m.v[q].p.y = wallH[k];
    }
  }
  // ---- gate piers, leaves, lanterns
  const float T = kWallT;
  auto pier = [&](float u0, float u1, float h) {
    boxUV(g, u0, u1, kBase, h, vf - .5f, vf, stone, Stone);
    if (band == 0) boxUV(g, u0 - .0f, u1, h, h + .1f, vf - .5f, vf, plinth, Stone);
  };
  float gl = std::min(gs.u0, gs.door0), gr = std::max(gs.u1, gs.door1);
  pier(gl - .5f, gl, kGateTop + .3f); pier(gr, gr + .5f, kGateTop + .3f);
  if (band == 0) {
    for (float u : {gl - .25f, gr + .25f}) {   // small lanterns on the outer piers
      boxUV(g, u - .09f, u + .09f, kGateTop + .4f, kGateTop + .64f, vf - .34f, vf - .16f, lantern, Lamp);
      boxUV(g, u - .12f, u + .12f, kGateTop + .64f, kGateTop + .69f, vf - .37f, vf - .13f, bronze, Metal);
    }
    auto leaf = [&](float u0, float u1) {   // framed bronze leaf with horizontal slats, set just inside the line
      float v1 = vf - .06f, v0 = v1 - .07f;
      boxUV(g, u0, u0 + .08f, 0, kGateTop, v0, v1, bronze, Metal); boxUV(g, u1 - .08f, u1, 0, kGateTop, v0, v1, bronze, Metal);
      boxUV(g, u0 + .08f, u1 - .08f, kGateTop - .1f, kGateTop, v0, v1, bronze, Metal);
      boxUV(g, u0 + .08f, u1 - .08f, .05f, .35f, v0, v1, bronze, Metal);
      for (float y = .5f; y < kGateTop - .2f; y += .16f) boxUV(g, u0 + .08f, u1 - .08f, y, y + .1f, v0 + .01f, v1 - .01f, bronze * 1.15f, Metal);
    };
    float mid = (gs.u0 + gs.u1) * .5f;
    leaf(gs.u0, mid - .01f); leaf(mid + .01f, gs.u1); leaf(gs.door0, gs.door1);
  } else {
    boxUV(g, gs.u0, gs.u1, 0, kGateTop, vf - .13f, vf - .06f, bronze, Metal);
    boxUV(g, gs.door0, gs.door1, 0, kGateTop, vf - .13f, vf - .06f, bronze, Metal);
  }
  // ---- forecourt and drive (pale stone reaching to the street wall), rear terrace
  auto rs = houseRects(i); Rect cp = carport(i); Rect mb = rs[0];
  if (band < 2) {
    float vb = mb.v1 - .3f, vt = vf - T;
    auto edgeU = [&](P2 a, P2 b, float v) { float t = (v - a.z) / (b.z - a.z); return a.x + (b.x - a.x) * t; };
    float l0 = edgeU(lot[3], lot[0], vt) + T + .02f, r0 = edgeU(lot[1], lot[2], vt) - T - .02f;
    float l1 = edgeU(lot[3], lot[0], vb) + T + .02f, r1 = edgeU(lot[1], lot[2], vb) - T - .02f;
    g.polygon({L(l0, .02f, vt), L(r0, .02f, vt), L(r1, .02f, vb), L(l1, .02f, vb)}, pavers, Pavers);
    float du0 = gs.u0 + .2f, du1 = gs.u1 - .2f, cu0 = cp.u0 + .3f, cu1 = cp.u1 - .3f;
    g.polygon({L(du0, .035f, vt), L(du1, .035f, vt), L(cu1, .035f, cp.v1), L(cu0, .035f, cp.v1)}, drive, Pavers);
    g.polygon({L(cu0, .035f, cp.v1), L(cu1, .035f, cp.v1), L(cu1, .035f, cp.v0), L(cu0, .035f, cp.v0)}, drive, Pavers);
    float tl = std::max(edgeU(lot[3], lot[0], mb.v0 - 3.f), edgeU(lot[3], lot[0], mb.v0 + .3f));
    float tr = std::min(edgeU(lot[1], lot[2], mb.v0 - 3.f), edgeU(lot[1], lot[2], mb.v0 + .3f));
    float tu0 = std::max(mb.u0 - 1.f, tl + T + .3f), tu1 = std::min(mb.u1 + 1.f, tr - T - .3f);
    g.polygon({L(tu0, .02f, mb.v0 - 3.f), L(tu1, .02f, mb.v0 - 3.f), L(tu1, .02f, mb.v0 + .3f), L(tu0, .02f, mb.v0 + .3f)}, pavers, Pavers);
    boxUV(g, du0 - .1f, du1 + .1f, kBase, .04f, vf - .06f, vf, plinth, Stone);   // gate threshold, inside the line
    if (band == 0) {   // clipped hedges inside the front wall either side of the gate group, two shrubs at the door
      leaves = g.mark();
      float hl = edgeU(lot[3], lot[0], vt - .5f) + T + .1f, hr = edgeU(lot[1], lot[2], vt - .5f) - T - .1f;
      if (gl - .6f - hl > 1.f) boxUV(g, hl, gl - .6f, 0, .95f, vt - 1.f, vt - .05f, hedge, Leaves);
      if (hr - gr - .6f > 1.f) boxUV(g, gr + .6f, hr, 0, .95f, vt - 1.f, vt - .05f, hedge * 1.08f, Leaves);
      fixLeaves(g, leaves);
    }
  }
  // ---- house: plinth, rendered walls, string course, cornice, hip roof; flat-roofed wings; carport
  const float lo = .55f;
  auto block = [&](Rect r, float h, bool main) {
    boxUV(g, r.u0 - .07f, r.u1 + .07f, kBase, lo, r.v0 - .07f, r.v1 + .07f, plinth, Stone);
    boxUV(g, r.u0, r.u1, lo, h, r.v0, r.v1, lk.render, Stucco);
    if (band < 2 && main) boxUV(g, r.u0 - .07f, r.u1 + .07f, 3.6f, 3.8f, r.v0 - .07f, r.v1 + .07f, stone, Stone);
    if (band < 2) boxUV(g, r.u0 - .12f, r.u1 + .12f, h - .3f, h, r.v0 - .12f, r.v1 + .12f, stone, Stone);
    if (!main) boxUV(g, r.u0 - .1f, r.u1 + .1f, h, h + .12f, r.v0 - .1f, r.v1 + .1f, stone * .97f, Stone);
  };
  for (size_t r = 1; r < rs.size(); ++r) {
    Rect w = rs[r]; if (w.u0 >= mb.u1 - .01f) w.u0 = mb.u1 - .1f; else w.u1 = mb.u0 + .1f;
    block(w, kWingTop, false);
  }
  block(mb, kEaves, true);
  hipRoof(g, mb.u0 - kEave, mb.u1 + kEave, mb.v0 - kEave, mb.v1 + kEave, kEaves + .28f, lk.roof, band < 2, band == 0);
  // carport: slab on two round stone columns, tucked under the eave
  boxUV(g, cp.u0, cp.u1, 3.1f, 3.45f, cp.v0, cp.v1, stone, Stone);
  if (band < 2) for (float u : {cp.u0 + .35f, cp.u1 - .35f}) g.tube(L(u, 0, cp.v1 - .35f), L(u, 3.1f, cp.v1 - .35f), .17f, stone, Stone, band == 0 ? 10 : 6);
  if (band == 1)   // mid band: flat inset glazing instead of the instanced windows
    for (const Slot& s : slots(i)) {
      if (s.kind < 0) continue;
      float W = kWinW[s.kind], H = kWinH[s.kind];
      float c = std::cos(s.yaw), sn = std::sin(s.yaw);   // local face frame: across = (c, -sn) in (u,v), out = (sn, c)
      Vec3 ac{c, 0, sn}, out{sn, 0, -c};
      Vec3 o = L(s.u, s.y, s.v) + out * .04f;
      quadOut(g, o - ac * (W / 2), o + ac * (W / 2), o + ac * (W / 2) + Vec3{0, H, 0}, o - ac * (W / 2) + Vec3{0, H, 0}, out, glass, Glass);
    }
  return std::move(g.m);
}
}  // namespace detail

// Builds the group into the scene (no-op unless matches(map)). Returns the number of plots placed.
inline int build(Scene& scene, const MapData& map) {
  using namespace detail;
  if (!matches(map)) return 0;
  Shared sh;
  for (int k = 0; k < 3; ++k) sh.win[k] = scene.add(window(kWinW[k], kWinH[k], k));
  sh.entry = scene.add(entrance());
  for (int i = 0; i < kPlots; ++i) {
    Vec3 o = origin(i); float yaw = kData[size_t(i)].yaw;
    uint32_t id[3];
    for (int b = 0; b < 3; ++b) id[b] = scene.add(plot(i, b));
    scene.objects.push_back({id[0], o, yaw, {1, 1, 1}, {1, 1, 1}, 0, kNear});
    scene.objects.push_back({id[1], o, yaw, {1, 1, 1}, {1, 1, 1}, kNear, kMid});
    scene.objects.push_back({id[2], o, yaw, {1, 1, 1}, {1, 1, 1}, kMid, kFar});
  }
  for (int i = 0; i < kPlots; ++i) {
    const PlotData& p = kData[size_t(i)]; Vec3 o = origin(i);
    float c = std::cos(p.yaw), s = std::sin(p.yaw);
    for (const Slot& sl : slots(i)) {
      Vec3 w = o + Vec3{c * sl.u + s * sl.v, sl.y, s * sl.u - c * sl.v};
      uint32_t m = sl.kind < 0 ? sh.entry : sh.win[sl.kind];
      scene.objects.push_back({m, w, p.yaw + sl.yaw, {1, 1, 1}, {1, 1, 1}, 0, kNear});
    }
  }
  return kPlots;
}
}  // namespace pearl::rubbi
