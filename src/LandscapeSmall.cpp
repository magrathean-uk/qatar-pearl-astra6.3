// Landscape templates: clipped hedges, shrubs, topiary, bougainvillea, flower beds, grass clumps. See docs/Landscape.md.
#include "LandscapeKit.hpp"
#include "AbrajLandscape.hpp"
#include "PetalLight.metal.h"
namespace pearl::landscape {
using namespace kit;
namespace {
// Clipped evergreen bodies (docs/Hedge.md): solid Leaves keep u in [0,1] and take v = kClippedV on every vertex,
// so the renderer gives them the world-space clipped leaf tile and the breeze leaves them still. Never on cutout
// sprigs, flowers, blades, palms or trees.
constexpr float kClippedV = -65536.f;
void clipLeaves(Mesh& m, size_t from) {
  for (size_t k = from; k < m.v.size(); k++) if (m.v[k].mat == Leaves && m.v[k].u >= 0.f && m.v[k].u <= 1.f) m.v[k].v = kClippedV;
}
// Small solid bract: 5-sided pyramid, u,v in [0,1] (never a cutout).
void bract(Geo& g, Vec3 c, Vec3 up, float s, Color col, Rng& r) {
  Vec3 side = unit(cross(up, randDir(r))), fwd = cross(side, up);
  Vec3 ring[5];
  for (int i = 0; i < 5; i++) { float a = 2 * PI * i / 5; ring[i] = c + (side * std::cos(a) + fwd * std::sin(a)) * s; }
  Vec3 tip = c + up * (s * 0.9f);
  for (int i = 0; i < 5; i++) {
    Vec3 a = ring[i], b = ring[(i + 1) % 5];
    Vec3 n = unit(cross(b - a, tip - a));
    if (dot(n, unit(a + b - c * 2 + up * 0.2f)) < 0) { std::swap(a, b); n = unit(cross(b - a, tip - a)); }
    uint32_t i0 = g.vtx(a, n, 0.1f, 0.1f, col, Leaves), i1 = g.vtx(b, n, 0.9f, 0.1f, col, Leaves), i2 = g.vtx(tip, n, 0.5f, 0.9f, mulc(col, 1.12f), Leaves);
    g.tri3(i0, i1, i2);
  }
}
void blades(Geo& g, Rng& r, Vec3 at, int n, float hMin, float hMax, float spread, Color base, Color tip) {
  for (int i = 0; i < n; i++) {
    float a = r.r(0, 2 * PI), rr = spread * std::sqrt(r.f());
    Vec3 p = at + Vec3{std::cos(a) * rr, 0, std::sin(a) * rr};
    float h = r.r(hMin, hMax) * (1 - 0.5f * rr / (spread + 1e-3f) * 0.5f), lean = r.r(0.12f, 0.55f), wd = r.r(0.012f, 0.024f);
    Vec3 out = Vec3{std::cos(a), 0, std::sin(a)};
    Vec3 side = Vec3{-out.z, 0, out.x};
    Vec3 pos[4]; float sx[4] = {1, 0.9f, 0.6f, 0.0f};
    for (int k = 0; k < 4; k++) {
      float t = float(k) / 3;
      pos[k] = p + out * (lean * h * t * t * 1.4f) + Vec3{0, h * t * (1 - 0.18f * lean * t), 0};
    }
    Vec3 front = unit(out + Vec3{0, 0.3f, 0});
    uint32_t b0 = uint32_t(g.m.v.size());
    for (int k = 0; k < 4; k++) {
      float t = float(k) / 3;
      Color c = lerpc(base, tip, t) ;
      c = mulc(c, r.r(0.93f, 1.07f));
      Vec3 n = unit(front * 0.7f + Vec3{0, 1, 0} * 0.3f);
      if (k < 3) {
        g.vtx(pos[k] - side * (wd * sx[k]), n, 0.1f, 0.1f + 0.8f * t, c, Leaves);
        g.vtx(pos[k] + side * (wd * sx[k]), n, 0.9f, 0.1f + 0.8f * t, c, Leaves);
      } else g.vtx(pos[k], n, 0.5f, 0.9f, c, Leaves);
    }
    for (int k = 0; k < 2; k++) {
      uint32_t a0 = b0 + k * 2, a1 = a0 + 1, c0 = a0 + 2, c1 = a0 + 3;
      Vec3 gn = cross(g.m.v[a1].p - g.m.v[a0].p, g.m.v[c0].p - g.m.v[a0].p);
      if (dot(gn, g.m.v[a0].n) >= 0) g.quad4(a0, a1, c1, c0); else g.quad4(a0, c0, c1, a1);
    }
    uint32_t a0 = b0 + 4, a1 = a0 + 1, tp = a0 + 2;
    Vec3 gn = cross(g.m.v[a1].p - g.m.v[a0].p, g.m.v[tp].p - g.m.v[a0].p);
    if (dot(gn, g.m.v[a0].n) >= 0) g.tri3(a0, a1, tp); else g.tri3(a0, tp, a1);
  }
}
}  // namespace

Mesh makeTuft(int kind, uint64_t seed) {
  Geo g; Rng r(seed * 7 + uint64_t(kind));
  float s = kind == 0 ? 1.0f : kind == 1 ? 0.62f : 1.35f;
  Color base = kind == 1 ? Color{0.22f, 0.36f, 0.10f} : Color{0.36f, 0.42f, 0.16f};
  Color tip = kind == 1 ? Color{0.42f, 0.55f, 0.20f} : Color{0.76f, 0.72f, 0.44f};
  blades(g, r, {0, -0.02f, 0}, kind == 1 ? 26 : 44, 0.42f * s, 0.95f * s, 0.14f * s, base, tip);
  return std::move(g.m);
}

Mesh makeHedge(float L, float H, float W, uint64_t seed, int lod) {
  Geo g; Rng r(seed);
  float bw = W * 0.88f, hw = bw * 0.5f, rs = std::min(0.2f, hw * 0.7f);
  std::vector<std::pair<float, float>> prof;   // (z across, y) left bottom -> over the top -> right bottom
  prof.push_back({-hw, -0.1f}); prof.push_back({-hw, H - rs});
  for (int i = 1; i < 4; i++) { float a = PI * 0.5f * i / 4; prof.push_back({-hw + rs - rs * std::cos(a), H - rs + rs * std::sin(a)}); }
  prof.push_back({-hw + rs, H}); prof.push_back({hw - rs, H});
  for (int i = 1; i < 4; i++) { float a = PI * 0.5f * i / 4; prof.push_back({hw - rs + rs * std::sin(a), H - rs + rs * std::cos(a)}); }
  prof.push_back({hw, H - rs}); prof.push_back({hw, -0.1f});
  // one tone at every LOD: the far body matches the near body plus its flush sprigs (dark clipped hedge, Q_12848)
  Color body = lod == 2 ? Color{0.14f, 0.24f, 0.08f} : Color{0.12f, 0.21f, 0.07f};
  size_t np = prof.size();
  uint32_t b0 = uint32_t(g.m.v.size());
  float arc = 0, total = 0;
  for (size_t i = 1; i < np; i++) total += std::hypot(prof[i].first - prof[i - 1].first, prof[i].second - prof[i - 1].second);
  std::vector<Vec3> nrm(np);
  for (size_t i = 0; i < np; i++) {
    Vec3 t = unit(Vec3{prof[std::min(i + 1, np - 1)].first - prof[i ? i - 1 : 0].first, prof[std::min(i + 1, np - 1)].second - prof[i ? i - 1 : 0].second, 0});
    nrm[i] = {0, 0, 0};
    // profile tangent is (dz, dy): outward normal for left-to-right travel over the top
    float tz = t.x, ty = t.y;
    nrm[i] = unit(Vec3{0, tz, -ty}) ;   // (y, z) = (dz, -dy)
    nrm[i] = {0, tz, -ty};
  }
  for (int e = 0; e < 2; e++) {
    float x = e ? L * 0.5f : -L * 0.5f;
    arc = 0;
    for (size_t i = 0; i < np; i++) {
      if (i) arc += std::hypot(prof[i].first - prof[i - 1].first, prof[i].second - prof[i - 1].second);
      g.vtx({x, prof[i].second, prof[i].first}, unit(nrm[i]), 0.05f + 0.9f * (e ? 1.f : 0.f), 0.05f + 0.9f * arc / total, body, Leaves);
    }
  }
  for (size_t i = 0; i + 1 < np; i++) {
    uint32_t a = b0 + uint32_t(i), b = a + 1, c = a + uint32_t(np) + 1, d = a + uint32_t(np);
    Vec3 gn = cross(g.m.v[b].p - g.m.v[a].p, g.m.v[d].p - g.m.v[a].p);
    if (dot(gn, g.m.v[a].n) >= 0) g.quad4(a, b, c, d); else g.quad4(a, d, c, b);
  }
  // end caps (flat fans)
  for (int e = 0; e < 2; e++) {
    float x = e ? L * 0.5f : -L * 0.5f; Vec3 n{e ? 1.f : -1.f, 0, 0};
    uint32_t ctr = g.vtx({x, H * 0.5f, 0}, n, 0.5f, 0.5f, body, Leaves);
    uint32_t f0 = uint32_t(g.m.v.size());
    for (size_t i = 0; i < np; i++) g.vtx({x, prof[i].second, prof[i].first}, n, 0.1f + 0.8f * float(i) / np, 0.2f, body, Leaves);
    for (size_t i = 0; i + 1 < np; i++) { if (e) g.tri3(ctr, f0 + uint32_t(i), f0 + uint32_t(i + 1)); else g.tri3(ctr, f0 + uint32_t(i + 1), f0 + uint32_t(i)); }
  }
  clipLeaves(g.m, b0);
  if (lod == 2) return std::move(g.m);
  float csz = lod == 0 ? 0.55f : 1.0f;
  float stepX = csz * 0.72f, stepY = csz * 0.65f;
  int nx = std::max(2, int(L / stepX)), ny = std::max(2, int(std::ceil(H / stepY)));
  for (int face = 0; face < 2; face++) {
    float sgn = face ? 1.f : -1.f;
    for (int iy = 0; iy < ny; iy++) for (int ix = 0; ix < nx; ix++) {
      float x = -L * 0.5f + (ix + 0.5f + r.r(-0.3f, 0.3f)) * L / nx;
      float h = std::min(csz * r.r(0.85f, 1.2f), H - 0.06f);
      float y = std::min((iy + 0.2f + r.r(-0.2f, 0.4f)) * (H - 0.1f) / ny, H + 0.02f - h);   // clipped: no sprig above the top line
      // flush with the clipped face (a few centimetres proud at most) and toned to the body, so the face reads as
      // fine leaf texture instead of bright lumps standing off a dark slab
      Vec3 rootP{x, y, sgn * (hw + 0.006f + r.r(0.0f, 0.02f))};
      Vec3 up = unit(Vec3{r.s() * 0.25f, 1.f, sgn * r.r(0.03f, 0.10f)});
      Color c = mulc(lerpc({0.27f, 0.38f, 0.34f}, {0.33f, 0.45f, 0.36f}, std::clamp(y / H, 0.f, 1.f)), r.r(0.86f, 1.1f));
      card(g, rootP, up, {1, 0.04f * r.s(), 0}, h * 0.95f, h, Leaf::Hedge, c, unit(Vec3{0, 0.3f, sgn}), 0.6f, 0.02f, r.f() < 0.5f, 1);
    }
  }
  int nt = std::max(3, int(L / (csz * 0.7f))), nz = std::max(1, int(bw / (csz * 0.8f)));
  for (int iz = 0; iz < nz; iz++) for (int ix = 0; ix < nt; ix++) {
    float x = -L * 0.5f + (ix + 0.5f + r.r(-0.3f, 0.3f)) * L / nt;
    float z = (nz == 1 ? 0.f : -hw * 0.5f + hw * iz / std::max(1, nz - 1)) + r.r(-0.08f, 0.08f);
    float a = r.r(0, 2 * PI);
    Vec3 up = unit(Vec3{std::cos(a), 0.02f, std::sin(a)});   // lying on the clipped top (horizontal side), not standing on it
    float h = csz * r.r(0.8f, 1.1f);
    card(g, Vec3{x, H, z} - up * (h * 0.5f), up, perpTo(up, 0.f), h, h, Leaf::Hedge, mulc({0.33f, 0.46f, 0.36f}, r.r(0.88f, 1.1f)), {0, 1, 0}, 0.7f, 0.0f, r.f() < 0.5f, 1);
  }
  if (lod == 0) {   // a few short fresh shoots since the last clip, barely lighter than the top
    int ns = std::max(4, int(L * 3));
    for (int i = 0; i < ns; i++) {
      Vec3 rootP{-L * 0.5f + r.f() * L, H - 0.09f, r.r(-hw * 0.8f, hw * 0.8f)};
      Vec3 up = unit(Vec3{r.s() * 0.6f, 0.7f, r.s() * 0.6f});
      float h = r.r(0.10f, 0.17f);
      card(g, rootP, up, perpTo(up, r.r(0, 6.28f)), h * 0.9f, h, Leaf::Hedge, mulc({0.40f, 0.52f, 0.38f}, r.r(0.9f, 1.08f)), {0, 1, 0}, 0.6f, 0.05f, r.f() < 0.5f, 1);
    }
    // two thin regrowth leaders per segment, as on a hedge a few weeks after clipping (they also keep the segment's
    // overall height class used by the key 1 checks, which read the old standing tufts)
    for (int i = 0; i < 2; i++) {
      Vec3 rootP{-L * 0.5f + L * (0.2f + 0.6f * float(i)) + r.s() * 0.15f, H - 0.03f, r.r(-hw * 0.5f, hw * 0.5f)};
      Vec3 up = unit(Vec3{r.s() * 0.2f, 1, r.s() * 0.2f});
      float h = r.r(0.27f, 0.31f);
      card(g, rootP, up, perpTo(up, r.r(0, 6.28f)), h * 0.55f, h, Leaf::Hedge, mulc({0.38f, 0.50f, 0.37f}, r.r(0.9f, 1.05f)), {0, 1, 0}, 0.6f, 0.04f, r.f() < 0.5f, 1);
    }
  }
  return std::move(g.m);
}

Mesh makeShrub(int kind, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 31 + uint64_t(kind));
  int nc = lod == 0 ? 1 : 0;
  if (kind == 0) {            // rounded garden shrub ~ 1.4 m wide, 0.9 m high
    for (int i = 0; i < 3; i++) lump(g, {r.s() * 0.25f, 0.42f + r.f() * 0.12f, r.s() * 0.25f}, {r.r(0.45f, 0.6f), r.r(0.36f, 0.46f), r.r(0.45f, 0.6f)}, {0.12f, 0.22f, 0.07f}, r, 8, 5, 0.1f);
    int n = lod == 0 ? 46 : 14;
    for (int i = 0; i < n; i++) {
      Vec3 d = randDir(r); d.y = std::fabs(d.y) * 0.8f + 0.05f; d = unit(d);
      Vec3 p = Vec3{d.x * 0.62f, 0.38f + d.y * 0.5f, d.z * 0.62f};
      float h = r.r(0.42f, 0.7f) * (lod ? 1.7f : 1.f);
      card(g, p - d * 0.12f, d, perpTo(d, r.r(0, 6.28f)), h, h, r.f() < 0.5f ? Leaf::Hedge : Leaf::Ficus, mulc({0.40f, 0.52f, 0.36f}, r.r(0.85f, 1.1f)), d, 0.6f, 0.08f, r.f() < 0.5f, 1);
    }
  } else if (kind == 1 || kind == 2) {   // clipped topiary ball (1) and egg/cone (2) on a short trunk
    float rad = kind == 1 ? 0.52f : 0.55f, hgt = kind == 1 ? 0.52f : 1.05f, y0 = kind == 1 ? 0.55f : 0.35f;
    std::vector<Vec3> P{{0, -0.1f, 0}, {0.01f, y0 * 0.5f, 0}, {0, y0 + 0.1f, 0}}; std::vector<float> R{0.045f, 0.035f, 0.03f};
    taper(g, P, R, 6, {0.30f, 0.23f, 0.17f}, Bark, 1, 1, [](int, int) { return 1.f; });
    const size_t body = g.m.v.size();
    lump(g, {0, y0 + hgt * 0.9f, 0}, {rad, hgt, rad}, {0.12f, 0.22f, 0.07f}, r, lod ? 8 : 12, lod ? 5 : 8, 0.03f);
    clipLeaves(g.m, body);
    int n = lod == 0 ? 64 : 18;
    for (int i = 0; i < n; i++) {
      Vec3 d = randDir(r); d.y = d.y * 0.85f + 0.1f; d = unit(d);
      Vec3 p = Vec3{d.x * rad, y0 + hgt * 0.9f + d.y * hgt * 0.95f, d.z * rad};
      float h = (lod ? 0.6f : 0.4f) * r.r(0.85f, 1.2f);
      Vec3 up = unit(d + Vec3{0, 0.3f, 0});
      card(g, p - up * 0.1f, up, perpTo(up, r.r(0, 6.28f)), h, h, Leaf::Hedge, mulc({0.31f, 0.43f, 0.35f}, r.r(0.88f, 1.1f)), d, 0.65f, 0.04f, r.f() < 0.5f, 1);
    }
  } else {                    // flowering bougainvillea, 1.8 m wide
    for (int i = 0; i < 4; i++) lump(g, {r.s() * 0.5f, 0.55f + r.f() * 0.3f, r.s() * 0.5f}, {r.r(0.5f, 0.75f), r.r(0.4f, 0.55f), r.r(0.5f, 0.75f)}, {0.12f, 0.22f, 0.07f}, r, 8, 5, 0.12f);
    for (int i = 0; i < 3; i++) {
      float a = 2 * PI * i / 3 + r.f();
      std::vector<Vec3> P{{0, -0.1f, 0}, {std::cos(a) * 0.15f, 0.4f, std::sin(a) * 0.15f}, {std::cos(a) * 0.4f, 0.85f, std::sin(a) * 0.4f}};
      std::vector<float> R{0.04f, 0.03f, 0.015f};
      taper(g, P, R, 5, {0.34f, 0.26f, 0.2f}, Bark, 1, 1, [](int, int) { return 1.f; });
    }
    int n = lod == 0 ? 56 : 16;
    for (int i = 0; i < n; i++) {
      Vec3 d = randDir(r); d.y = std::fabs(d.y) * 0.9f + 0.05f; d = unit(d);
      Vec3 p = Vec3{d.x * 0.85f, 0.55f + d.y * 0.7f, d.z * 0.85f};
      float h = r.r(0.5f, 0.85f) * (lod ? 1.7f : 1.f);
      card(g, p - d * 0.15f, d, perpTo(d, r.r(0, 6.28f)), h, h, Leaf::Ficus, mulc({0.48f, 0.58f, 0.40f}, r.r(0.85f, 1.1f)), d, 0.6f, 0.08f, r.f() < 0.5f, 1);
    }
    static const Color fl[4] = {{0.80f, 0.10f, 0.42f}, {0.88f, 0.22f, 0.50f}, {0.92f, 0.38f, 0.16f}, {0.78f, 0.12f, 0.30f}};
    Color fc = fl[seed % 4];
    int nf = lod == 0 ? 130 : 36;
    for (int i = 0; i < nf; i++) {
      Vec3 d = randDir(r); d.y = std::fabs(d.y) * 0.9f + 0.1f; d = unit(d);
      Vec3 p = Vec3{d.x * 0.9f, 0.55f + d.y * 0.78f, d.z * 0.9f};
      bract(g, p, d, lod ? 0.14f : 0.085f, mulc(fc, r.r(0.85f, 1.12f)), r);
    }
  }
  (void)nc;
  return std::move(g.m);
}

Mesh makeBed(int colour, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 17 + uint64_t(colour));
  static const Color fl[4] = {{0.88f, 0.42f, 0.62f}, {0.92f, 0.90f, 0.84f}, {0.95f, 0.78f, 0.18f}, {0.86f, 0.25f, 0.12f}};
  // dark mulch
  std::vector<Vec3> ring;
  for (int i = 0; i < 12; i++) { float a = 2 * PI * i / 12; ring.push_back({std::cos(a) * 1.0f, 0.03f, std::sin(a) * 0.5f}); }
  g.polygon(ring, {0.16f, 0.11f, 0.07f}, Sand);
  int nl = lod == 0 ? 7 : 4;
  for (int i = 0; i < nl; i++) lump(g, {-0.8f + 1.6f * (float(i) + r.f()) / nl, 0.12f, r.s() * 0.28f}, {r.r(0.26f, 0.36f), r.r(0.14f, 0.2f), r.r(0.22f, 0.3f)}, {0.14f, 0.26f, 0.08f}, r, 7, 4, 0.1f);
  int nc = lod == 0 ? 40 : 10;
  for (int i = 0; i < nc; i++) {
    float x = r.s() * 0.88f, z = r.s() * 0.38f;
    Vec3 up = unit(Vec3{r.s() * 0.5f, 1.f, r.s() * 0.5f});
    float h = r.r(0.28f, 0.45f) * (lod ? 1.6f : 1.f);
    card(g, {x, 0.04f, z}, up, perpTo(up, r.r(0, 6.28f)), h, h, Leaf::Hedge, mulc({0.36f, 0.48f, 0.36f}, r.r(0.85f, 1.1f)), {0, 1, 0}, 0.6f, 0.1f, r.f() < 0.5f, 1);
  }
  int nf = lod == 0 ? 80 : 24;
  const size_t petals = g.m.v.size();
  for (int i = 0; i < nf; i++) {
    Vec3 p{r.s() * 0.9f, 0.24f + r.f() * 0.2f, r.s() * 0.4f};
    bract(g, p, unit(Vec3{r.s() * 0.4f, 1, r.s() * 0.4f}), lod ? 0.1f : 0.06f, mulc(fl[colour & 3], r.r(0.85f, 1.1f)), r);
  }
  // Only the solid bracts of these two bed variants, in both distance bands.
  // Their instance tint distinguishes the divider from other uses of the kit.
  if (colour == 2 || colour == 3)
    for (size_t i = petals; i < g.m.v.size(); ++i) g.m.v[i].v = colour == 2 ? petalLight::yellowV : petalLight::redV;
  return std::move(g.m);
}
// ---------------------------------------------------------------- Abraj entrance (AbrajLandscape.hpp, docs/AbrajLandscape.md)
// Real stock (Q_12816, Q_12848): dark, finely textured clipped box on the median with a sunlit top a shade lighter,
// dark clipped cones, and a strip of low white and wine periwinkles in loose clumps on mulch. Sprigs are flush with
// the clipped faces and toned to the body; the flowers are small five-lobed blooms with a coloured eye, never rows.
namespace {
const Color kBoxBody{0.11f, 0.21f, 0.065f};
const Color kBoxFace{0.27f, 0.39f, 0.34f}, kBoxTop{0.33f, 0.46f, 0.36f};   // card tints: x hedge texture ~ body, top lighter
}  // namespace

Mesh makeBoxHedge(float L, float H, float W, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 7 + 3);
  const float hw = W * 0.5f, rs = std::min(0.14f, hw * 0.4f), ext = 0.05f;   // segments overlap 0.1 m when chained at 1.9 m
  // clipped section: vertical flanks, small rounded shoulders, flat top; extruded along local x, solid Leaves u in [0.05,0.95]
  std::vector<std::pair<float, float>> prof{{-hw * 1.04f, -0.08f}, {-hw, H - rs}};
  for (int i = 1; i < 3; i++) { float a = PI * 0.5f * i / 3; prof.push_back({-hw + rs - rs * std::cos(a), H - rs + rs * std::sin(a)}); }
  prof.push_back({-hw + rs, H}); prof.push_back({hw - rs, H});
  for (int i = 1; i < 3; i++) { float a = PI * 0.5f * i / 3; prof.push_back({hw - rs + rs * std::sin(a), H - rs + rs * std::cos(a)}); }
  prof.push_back({hw, H - rs}); prof.push_back({hw * 1.04f, -0.08f});
  const size_t np = prof.size();
  const int cols = lod == 0 ? 4 : 1;
  uint32_t b0 = uint32_t(g.m.v.size());
  for (int e = 0; e <= cols; e++) {
    float x = -L * 0.5f - ext + (L + 2 * ext) * float(e) / cols;
    for (size_t i = 0; i < np; i++) {
      size_t a = i ? i - 1 : 0, b = std::min(i + 1, np - 1);
      float tz = prof[b].first - prof[a].first, ty = prof[b].second - prof[a].second;
      Vec3 n = unit(Vec3{0, tz, -ty});   // left flank faces -z, top faces +y
      float wob = (e > 0 && e < cols && i > 0 && i + 1 < np) ? 0.012f * r.s() : 0.f;
      // base of the flanks a little darker (self shade under the clipped mass), top a little lighter
      float tone = (0.92f + 0.12f * r.f()) * (0.86f + 0.14f * sstep(0.f, H, prof[i].second)) * (n.y > 0.7f ? 1.08f : 1.f);
      g.vtx({x, prof[i].second + wob * n.y, prof[i].first + wob * n.z}, n, 0.05f + 0.9f * float(e) / cols, 0.05f + 0.9f * float(i) / float(np - 1), mulc(kBoxBody, tone), Leaves);
    }
  }
  for (int e = 0; e < cols; e++) for (size_t i = 0; i + 1 < np; i++) {
    uint32_t a = b0 + uint32_t(e * np + i), b = a + 1, c = a + uint32_t(np), d = c + 1;
    g.quad4(a, b, d, c);
  }
  for (int e = 0; e < 2; e++) {   // end caps so a lone segment never shows a hollow
    float x = e ? L * 0.5f + ext : -L * 0.5f - ext; std::vector<Vec3> ring;
    for (size_t i = 0; i < np; i++) ring.push_back({x, prof[i].second, prof[i].first});
    uint32_t c0 = uint32_t(g.m.v.size()); Vec3 n{e ? 1.f : -1.f, 0, 0};
    for (size_t i = 0; i < np; i++) g.vtx(ring[i], n, 0.5f, 0.05f + 0.9f * float(i) / float(np - 1), kBoxBody, Leaves);
    for (size_t i = 1; i + 1 < np; i++) { if (e) g.tri3(c0, c0 + uint32_t(i), c0 + uint32_t(i + 1)); else g.tri3(c0, c0 + uint32_t(i + 1), c0 + uint32_t(i)); }
  }
  clipLeaves(g.m, b0);
  // flush cutout sprigs: small, many, toned to the body; leaf texture on the clipped faces without breaking the silhouette
  int n = lod == 0 ? 84 : 16;
  for (int i = 0; i < n; i++) {
    float sz = (lod ? 0.40f : 0.24f) * r.r(0.85f, 1.15f), x = r.r(-L * 0.5f + sz * 0.6f, L * 0.5f - sz * 0.6f);
    int face = i % 3;
    if (face == 0) {   // top
      float z = r.r(-hw + rs, hw - rs - sz * 0.3f);
      Vec3 up = unit(Vec3{r.s(), 0, r.s() * 0.4f});
      const Color col = mulc(kBoxTop, r.r(0.86f, 1.1f));
      card(g, Vec3{x, H + 0.004f, z} - up * (sz * 0.5f), up, perpTo(up, 0.f), sz, sz, Leaf::Hedge, col, {0, 1, 0}, 0.75f, 0.0f, r.f() < 0.5f, 1);
    } else {           // flanks
      float s = face == 1 ? -1.f : 1.f, y = r.r(0.08f, H - rs - sz * 0.6f);
      Vec3 up = unit(Vec3{r.s() * 0.3f, 1, 0});
      const Color col = mulc(kBoxFace, r.r(0.84f, 1.1f) * (0.88f + 0.14f * y / H));
      card(g, Vec3{x, y, s * (hw + 0.008f)}, up, {1, 0, 0}, sz, sz * 0.9f, Leaf::Hedge, col, {0, 0, s}, 0.75f, 0.0f, r.f() < 0.5f, 1);
    }
  }
  return std::move(g.m);
}

Mesh makeConeTopiary(float H, float R, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 13 + 5);
  g.tube({0, -0.08f, 0}, {0, 0.30f, 0}, 0.05f, {0.30f, 0.23f, 0.17f}, Bark, 6);
  // solid clipped cone, slightly convex flanks, blunt tip; u,v kept in [0.05,0.95] (solid Leaves, never a cutout)
  int S = lod == 0 ? 14 : 8, T = lod == 0 ? 7 : 3;
  const float y0 = 0.18f;
  auto radiusAt = [&](float t) { return R * (1 - t) * (1 + 0.22f * std::sin(t * PI)); };
  uint32_t base = uint32_t(g.m.v.size());
  for (int j = 0; j <= T; j++) {
    float t = float(j) / T, y = y0 + (H - y0) * t;
    float rr = radiusAt(t) + (j == T ? 0.f : 0.03f * (1 - t));
    if (j == 0) rr = R * 0.82f;
    for (int k = 0; k <= S; k++) {
      float a = 2 * PI * k / S;
      Vec3 d{std::cos(a), 0, std::sin(a)};
      Vec3 n = unit(d * (H - y0) + Vec3{0, R, 0});
      g.vtx({d.x * rr, y, d.z * rr}, n, 0.05f + 0.9f * k / S, 0.05f + 0.9f * t, mulc(kBoxBody, 0.86f + 0.2f * t), Leaves);
    }
  }
  for (int j = 0; j < T; j++) for (int k = 0; k < S; k++) {
    uint32_t a = base + j * (S + 1) + k, b = a + 1, c = a + (S + 1), d = c + 1;
    g.quad4(a, c, d, b);
  }
  clipLeaves(g.m, base);
  // clipped box-leaf texture lying along the surface (up the slope), toned to the body: no light speckle
  int n = lod == 0 ? 70 : 18;
  for (int i = 0; i < n; i++) {
    float t = std::pow(r.f(), 1.3f) * 0.9f, a = r.r(0, 2 * PI), y = y0 + (H - y0) * t;
    float rr = radiusAt(t) + 0.01f;
    Vec3 d{std::cos(a), 0, std::sin(a)}, out = unit(d * (H - y0) + Vec3{0, R, 0});
    float h = std::min((lod ? 0.42f : 0.30f) * r.r(0.85f, 1.15f), 0.9f * (H - y));
    Vec3 up = unit(Vec3{0, H - y0, 0} - d * R + out * 0.08f);   // along the cone flank towards the tip
    // one draw per statement: argument evaluation order differs between compilers
    const Vec3 side = cross(out, up); const Color col = mulc(kBoxFace, r.r(0.86f, 1.1f) * (0.9f + 0.15f * t)); const bool mirror = r.f() < 0.5f;
    card(g, Vec3{d.x * rr, y, d.z * rr} - up * (h * 0.35f), up, side, h, h, Leaf::Hedge, col, out, 0.7f, 0.0f, mirror, 1);
  }
  return std::move(g.m);
}

namespace {
// One open periwinkle (Catharanthus) bloom: a flat five-lobed fan facing nUp, eye colour at the centre. 5 triangles.
void bloom(Geo& g, Vec3 c, Vec3 nUp, float rad, Color petal, Color eye, float turn) {
  Vec3 e1 = perpTo(nUp, turn), e2 = cross(nUp, e1);   // e1 x e2 = nUp
  uint32_t ctr = g.vtx(c, nUp, 0.5f, 0.5f, eye, Leaves), rim[5];
  for (int k = 0; k < 5; k++) { float a = 2 * PI * float(k) / 5; rim[k] = g.vtx(c + (e1 * std::cos(a) + e2 * std::sin(a)) * rad, nUp, 0.5f + 0.4f * std::cos(a), 0.5f + 0.4f * std::sin(a), petal, Leaves); }
  for (int k = 0; k < 5; k++) g.tri3(ctr, rim[k], rim[(k + 1) % 5]);
}
}  // namespace

Mesh makeFlowerRibbon(int colour, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 19 + uint64_t(colour));
  const Color white{0.92f, 0.91f, 0.87f}, wine{0.48f, 0.06f, 0.15f}, red{0.70f, 0.08f, 0.11f}, pink{0.84f, 0.38f, 0.55f};
  const Color eyeWhite{0.78f, 0.30f, 0.40f}, eyeDark{0.95f, 0.85f, 0.80f};
  const float L = 1.0f, W = 0.21f;
  g.quad({-L, 0.02f, W}, {L, 0.02f, W}, {L, 0.02f, -W}, {-L, 0.02f, -W}, {0.15f, 0.10f, 0.07f}, Sand);
  // loose clumps at irregular spacing with bare mulch between them; each clump one colour, as bedding grows
  int nc = lod == 0 ? 7 : 4;
  float x = -L + r.r(0.0f, 0.2f);
  for (int c = 0; c < nc && x < L - 0.1f; c++) {
    float rx = r.r(0.09f, 0.18f) * (lod ? 1.25f : 1.f), rz = r.r(0.08f, 0.15f), hy = r.r(0.045f, 0.085f);
    float cx = std::min(x + rx, L - rx * 0.9f), cz = r.s() * std::max(0.f, W - rz) * 0.7f;
    lump(g, {cx, 0.02f, cz}, {rx, hy, rz}, mulc({0.10f, 0.19f, 0.065f}, r.r(0.85f, 1.12f)), r, lod ? 5 : 7, 3, 0.2f);
    // clumps alternate white and coloured (with the odd repeat), so every ribbon mixes white with wine, red or pink
    float k = r.f();
    bool whiteClump = ((c + int(seed)) % 2 == 0) != (k < 0.2f);
    Color fc;
    switch (colour % 3) {
      case 0: fc = whiteClump ? white : k < 0.6f ? wine : red; break;     // red ribbon: wine and red with white between
      case 1: fc = whiteClump || k < 0.6f ? white : pink; break;          // white ribbon
      default: fc = whiteClump ? white : k < 0.7f ? pink : wine; break;   // pink ribbon
    }
    Color eye = (fc.x > 0.85f && fc.y > 0.85f) ? eyeWhite : eyeDark;
    if (!(fc.x > 0.85f && fc.y > 0.85f)) eye = lerpc(fc, eyeDark, 0.35f);
    int nf = lod == 0 ? 4 + int(r.f() * 6.f) : 2 + int(r.f() * 3.f);
    for (int f = 0; f < nf; f++) {
      float a = r.r(0, 2 * PI), q = std::sqrt(r.f()) * 0.85f;
      float px = cx + std::cos(a) * rx * q, pz = cz + std::sin(a) * rz * q;
      float py = 0.02f + hy * std::sqrt(std::max(0.f, 1 - q * q)) + r.r(0.0f, 0.025f);
      Vec3 nUp = unit(Vec3{std::cos(a) * q * 0.6f + r.s() * 0.15f, 1, std::sin(a) * q * 0.6f + r.s() * 0.15f});
      float rad = (lod ? 0.045f : 0.028f) * r.r(0.8f, 1.2f);
      bloom(g, {px, py, pz}, nUp, rad, mulc(fc, r.r(0.88f, 1.05f)), eye, r.r(0, 6.28f));
    }
    x = cx + rx + r.r(0.03f, 0.24f);   // a gap of bare mulch before the next clump
  }
  return std::move(g.m);
}

}  // namespace pearl::landscape
