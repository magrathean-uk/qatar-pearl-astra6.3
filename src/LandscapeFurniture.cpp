// Landscape templates: cast-metal black lanterns (park, single street, twin boulevard) and benches. See docs/Landscape.md.
#include "LandscapeKit.hpp"
#include "AbrajLandscape.hpp"
#include "BoulevardStandard.hpp"
namespace pearl::landscape {
using namespace kit;
namespace {
const Color kBlack{0.040f, 0.043f, 0.047f};
const Color kGlass{0.80f, 0.86f, 0.84f};
const Color kBulb{1.0f, 0.93f, 0.74f};
using Prof = std::vector<GeoPt>;

// Fluted column: n flutes, alternating ridge/groove, radius r0 at y0 to r1 at y1. Smooth radial normals read as turned fluting.
void fluted(Geo& g, Vec3 base, float y0, float y1, float r0, float r1, int flutes, Color col, int rings = 3) {
  int per = flutes * 2;
  uint32_t b = uint32_t(g.m.v.size());
  for (int j = 0; j <= rings; j++) {
    float t = float(j) / rings, y = y0 + (y1 - y0) * t, rr = r0 + (r1 - r0) * t;
    for (int k = 0; k <= per; k++) {
      float th = 2 * PI * k / per;
      float groove = (k % 2) ? 0.86f : 1.0f;
      Vec3 d{std::cos(th), 0, std::sin(th)};
      Vec3 n = unit(d + Vec3{0, (r0 - r1) / (y1 - y0), 0});
      // groove walls tilt the normal sideways so each flute catches light
      Vec3 tang{-std::sin(th), 0, std::cos(th)};
      n = unit(n + tang * ((k % 2) ? 0.55f : -0.55f));
      g.vtx(base + Vec3{d.x * rr * groove, y, d.z * rr * groove}, n, float(k) / per * 4.f, t * (y1 - y0), col, Metal);
    }
  }
  for (int j = 0; j < rings; j++) for (int k = 0; k < per; k++) {
    uint32_t a = b + uint32_t(j) * (per + 1) + k, c = a + 1, d = a + (per + 1), e = d + 1;
    // viewer outside: increasing theta runs to the viewer's left when looking at -x from +x: BL=(j,k+1)? use outward test
    Vec3 gn = cross(g.m.v[c].p - g.m.v[a].p, g.m.v[d].p - g.m.v[a].p);
    Vec3 mid = g.m.v[a].p - base; mid.y = 0;
    if (dot(gn, mid) >= 0) g.quad4(a, c, e, d); else g.quad4(a, d, e, c);
  }
}

// Victorian lantern head sitting on y0 (bottom of cup), scale s: cup, 6 glass panels in a black cage, bulb, pagoda roof, finial.
void lanternHead(Geo& g, Vec3 o, float y0, float s, int lod) {
  Vec3 b = o + Vec3{0, y0, 0};
  int sd = lod == 0 ? 20 : 8;
  g.lathe(b, {0, 1, 0}, {{0, 0}, {0.07f * s, 0}, {0.085f * s, 0.03f * s}, {0.15f * s, 0.085f * s}, {0.185f * s, 0.14f * s}, {0.19f * s, 0.20f * s}, {0.12f * s, 0.20f * s}, {0, 0.20f * s}}, kBlack, Metal, sd, false, 40);
  float yb = 0.20f * s, yt = 0.20f * s + 0.52f * s, rb = 0.150f * s, rt = 0.205f * s;
  Vec3 bulbC = b + Vec3{0, yb + 0.24f * s, 0};
  g.sphere(bulbC, {0.085f * s, 0.125f * s, 0.085f * s}, kBulb, Lamp, lod == 0 ? 12 : 6, lod == 0 ? 8 : 4);
  for (int i = 0; i < 6; i++) {
    float a0 = 2 * PI * i / 6, a1 = 2 * PI * (i + 1) / 6;
    Vec3 p0b = b + Vec3{std::cos(a0) * rb, yb, std::sin(a0) * rb}, p0t = b + Vec3{std::cos(a0) * rt, yt, std::sin(a0) * rt};
    Vec3 p1b = b + Vec3{std::cos(a1) * rb, yb, std::sin(a1) * rb}, p1t = b + Vec3{std::cos(a1) * rt, yt, std::sin(a1) * rt};
    g.tube(p0b, p0t, 0.011f * s, kBlack, Metal, lod == 0 ? 6 : 4);
    float am = 0.5f * (a0 + a1);
    // glass pane facing outward (double sided in the renderer, winding kept CCW from outside)
    Vec3 out{std::cos(am), 0, std::sin(am)};
    Vec3 a = p0b + (p1b - p0b) * 0.05f, bq = p1b - (p1b - p0b) * 0.05f, c = p1t - (p1t - p0t) * 0.05f, d = p0t + (p1t - p0t) * 0.05f;
    Vec3 gn = cross(bq - a, d - a);
    if (dot(gn, out) >= 0) g.quad(a, bq, c, d, kGlass, Glass); else g.quad(a, d, c, bq, kGlass, Glass);
  }
  if (lod == 0) {   // cage hoop
    g.torus(b + Vec3{0, yb + 0.26f * s, 0}, {0, 1, 0}, 0.178f * s, 0.007f * s, kBlack, Metal, 16, 5);
  }
  // roof: flared eaves, pagoda crown, finial
  g.lathe(b + Vec3{0, yt, 0}, {0, 1, 0}, {{0, -0.02f * s}, {0.235f * s, -0.02f * s}, {0.255f * s, 0.01f * s}, {0.235f * s, 0.03f * s}, {0.17f * s, 0.06f * s}, {0.10f * s, 0.14f * s}, {0.065f * s, 0.20f * s}, {0.085f * s, 0.215f * s}, {0.05f * s, 0.235f * s}, {0, 0.235f * s}}, kBlack, Metal, sd, false, 40);
  g.sphere(b + Vec3{0, yt + 0.275f * s, 0}, {0.032f * s, 0.032f * s, 0.032f * s}, kBlack, Metal, lod == 0 ? 10 : 6, lod == 0 ? 6 : 4);
  g.cone(b + Vec3{0, yt + 0.29f * s, 0}, b + Vec3{0, yt + 0.40f * s, 0}, 0.012f * s, 0.0f, kBlack, Metal, 6);
}

void postBase(Geo& g, float scale, int lod) {
  int sd = lod == 0 ? 20 : 8;
  g.lathe({0, 0, 0}, {0, 1, 0}, {{0, -0.05f}, {0.205f * scale, -0.05f}, {0.205f * scale, 0.07f}, {0.18f * scale, 0.11f}, {0.18f * scale, 0.19f}, {0.15f * scale, 0.23f}, {0, 0.23f}}, kBlack, Metal, 8, false, 40);   // octagonal plinth
  g.lathe({0, 0.22f, 0}, {0, 1, 0}, {{0, 0}, {0.145f * scale, 0}, {0.158f * scale, 0.035f}, {0.13f * scale, 0.10f}, {0.095f * scale, 0.26f}, {0.085f * scale, 0.42f}, {0.1f * scale, 0.47f}, {0.078f * scale, 0.52f}, {0.088f * scale, 0.57f}, {0.07f * scale, 0.62f}, {0, 0.62f}}, kBlack, Metal, sd, false, 40);   // turned pedestal
}
// Pendant luminaire hanging from a swan-neck tip: drop rod, bell canopy, glass bowl, lamp.
void pendant(Geo& g, Vec3 tip, int lod) {
  int sd = lod == 0 ? 14 : 6;
  Vec3 b = tip - Vec3{0, 0.58f, 0};
  g.tube(tip, b + Vec3{0, 0.36f, 0}, 0.016f, kBlack, Metal, lod == 0 ? 6 : 4);
  g.lathe(b + Vec3{0, 0.17f, 0}, {0, 1, 0}, {{0, 0}, {0.235f, 0}, {0.225f, 0.035f}, {0.13f, 0.12f}, {0.055f, 0.19f}, {0, 0.21f}}, kBlack, Metal, sd, false, 40);
  g.lathe(b, {0, 1, 0}, {{0, 0}, {0.07f, 0.005f}, {0.16f, 0.07f}, {0.205f, 0.17f}, {0, 0.17f}}, kGlass, Glass, sd, false, 40);
  g.sphere(b + Vec3{0, 0.10f, 0}, {0.07f, 0.06f, 0.07f}, kBulb, Lamp, lod == 0 ? 10 : 5, lod == 0 ? 6 : 3);
}
// The scroll and the spike of both swan-neck families. The scroll leaves the pole just under its top, runs level under the
// neck and winds up into its curl. The spike stands on the pole top, because the neck has curved away before its foot.
// `steps` + 1 path points, the first of them on the pole axis, keep the vertex count of the mesh budget.
void swanScroll(Geo& g, float side, float centre, float rise, float rad0, float H, float radius, int steps) {
  std::vector<Vec3> scr{{0, H + rise - rad0, 0}};
  for (int i = 0; i < steps; i++) {
    float t = float(i) / (steps - 1), a = -0.5f * PI + 2.4f * PI * t, rad = rad0 * (1 - 0.75f * t);
    scr.push_back({side * (centre + rad * std::cos(a)), H + rise + rad * std::sin(a), 0});
  }
  g.pipe(scr, radius, kBlack, Metal, 5, false);
}
// Tall swan-neck lamp of the boulevards, corniche and gateway (03_3200, Q_12800): black base, tapered pole with two banner
// brackets on local +x, arched neck(s) over towards local -x (kind 3) or both sides (kind 4), each with a pendant luminaire.
Mesh swanLamp(int kind, int lod) {
  Geo g;
  g.reserve(lod == 0 ? 3600 : 900, lod == 0 ? 4200 : 900);
  const float H = 8.3f, R = 0.62f;
  int sd = lod == 0 ? 12 : 6;
  if (lod == 0) {
    g.lathe({0, 0, 0}, {0, 1, 0}, {{0, -0.05f}, {0.23f, -0.05f}, {0.23f, 0.30f}, {0.19f, 0.36f}, {0.16f, 0.80f}, {0.125f, 0.92f}, {0, 0.92f}}, kBlack, Metal, 8, false, 40);
    for (float y : {0.98f, 2.4f}) g.lathe({0, y, 0}, {0, 1, 0}, {{0, 0}, {0.13f, 0}, {0.14f, 0.03f}, {0.12f, 0.06f}, {0, 0.06f}}, kBlack, Metal, 12, false, 40);
  } else g.box({0, 0.4f, 0}, {0.42f, 0.8f, 0.42f}, kBlack, Metal);
  g.cone({0, lod == 0 ? 0.9f : 0.79f, 0}, {0, H, 0}, 0.105f, 0.058f, kBlack, Metal, sd);
  // banner brackets (banners themselves are a later decoration layer): short arm with a finial at 4.6 m and 6.9 m
  for (float y : {4.6f, 6.9f}) {
    g.tube({0.05f, y, 0}, {0.72f, y, 0}, 0.018f, kBlack, Metal, lod == 0 ? 6 : 4);
    if (lod == 0) g.sphere({0.74f, y, 0}, {0.03f, 0.03f, 0.03f}, kBlack, Metal, 8, 5);
  }
  const float sides[2] = {-1.f, 1.f};
  for (int si = 0; si < (kind == 4 ? 2 : 1); si++) {
    float sg = sides[si];
    std::vector<Vec3> neck;
    int n = lod == 0 ? 20 : 8;
    for (int i = 0; i <= n; i++) {   // up out of the pole top, over a half circle, then a short drop to the pendant
      float a = PI * float(i) / n;
      neck.push_back({sg * (R - R * std::cos(a)), H - 0.05f + 1.05f * R * std::sin(a) + 0.18f * std::sin(a * 0.5f), 0});
    }
    neck.push_back({sg * 2 * R * 1.02f, H - 0.12f, 0});
    g.pipe(neck, 0.042f, kBlack, Metal, lod == 0 ? 8 : 5, false);
    if (lod == 0) swanScroll(g, sg, 0.36f, 0.12f, 0.2f, H, 0.013f, 16);
    pendant(g, {sg * 2 * R * 1.02f, H - 0.10f, 0}, lod);
  }
  if (lod == 0) g.cone({0, H - 0.01f, 0}, {0, H + 0.95f, 0}, 0.03f, 0.f, kBlack, Metal, 8);
  return std::move(g.m);
}
}  // namespace

Mesh makeLantern(int kind, int lod) {
  if (kind == boulevardstandard::kKind) return boulevardstandard::make(lod);   // Pearl Boulevard slip standard
  if (kind >= 3) return swanLamp(kind, lod);
  Geo g;
  g.reserve(2500, 2800);
  if (lod == 1) {   // far: plinth, tapered shaft, simple head
    float top = kind == 2 ? 5.55f : kind == 1 ? 3.55f : 3.05f;
    g.box({0, 0.1f, 0}, {0.36f, 0.22f, 0.36f}, kBlack, Metal);
    g.cone({0, 0.2f, 0}, {0, top, 0}, 0.1f, 0.05f, kBlack, Metal, 6);
    if (kind == 2) {
      g.beam({-1.15f, top + 0.15f, 0}, {1.15f, top + 0.15f, 0}, 0.05f, 0.05f, kBlack, Metal);
      for (float sx : {-1.15f, 1.15f}) lanternHead(g, {sx, 0, 0}, top + 0.18f, 0.85f, 1);
    } else lanternHead(g, {0, 0, 0}, top, kind == 1 ? 1.0f : 0.95f, 1);
    return std::move(g.m);
  }
  float top = kind == 2 ? 5.55f : kind == 1 ? 3.55f : 3.05f;
  float r0 = kind == 2 ? 0.075f : 0.066f, r1 = kind == 2 ? 0.050f : 0.046f;
  postBase(g, kind == 2 ? 1.12f : 1.0f, 0);
  g.lathe({0, 0.78f, 0}, {0, 1, 0}, {{0, 0}, {0.10f, 0}, {0.108f, 0.03f}, {0.082f, 0.075f}, {0.070f, 0.12f}, {0, 0.12f}}, kBlack, Metal, 20, false, 40);   // collar
  fluted(g, {0, 0, 0}, 0.88f, top, r0, r1, 14, kBlack, 4);
  // bead rings up the shaft and capital
  for (float y : {1.55f, 2.35f}) if (y < top - 0.3f) g.lathe({0, y, 0}, {0, 1, 0}, {{0, 0}, {r0 * 1.35f, 0}, {r0 * 1.5f, 0.02f}, {r0 * 1.35f, 0.04f}, {0, 0.04f}}, kBlack, Metal, 16, false, 40);
  g.lathe({0, top - 0.04f, 0}, {0, 1, 0}, {{0, 0}, {r1 * 1.1f, 0}, {0.105f, 0.05f}, {0.108f, 0.09f}, {0.078f, 0.13f}, {0.118f, 0.17f}, {0.118f, 0.20f}, {0.06f, 0.27f}, {0, 0.27f}}, kBlack, Metal, 20, false, 40);   // capital
  if (kind != 2) {
    lanternHead(g, {0, 0, 0}, top + 0.22f, kind == 1 ? 1.0f : 0.95f, 0);
  } else {
    // twin scrolled arms carrying a lantern each, centre finial
    float y0 = top + 0.12f;
    for (float sg : {-1.f, 1.f}) {
      std::vector<Vec3> arm;
      for (int i = 0; i <= 16; i++) {
        float t = float(i) / 16;
        arm.push_back({sg * 1.18f * t, y0 + 0.05f - 0.30f * std::sin(t * 2.4f) * (1 - t) + 0.34f * t * t * t, 0});
      }
      g.pipe(arm, 0.021f, kBlack, Metal, 8, false);
      std::vector<Vec3> scroll;
      for (int i = 0; i <= 18; i++) {
        float t = float(i) / 18, a = 2.9f * PI * t, rad = 0.17f * (1 - 0.82f * t);
        scroll.push_back({sg * (0.52f + rad * std::cos(a + (sg > 0 ? 0.f : PI))), y0 - 0.22f + rad * std::sin(a) , 0});
      }
      g.pipe(scroll, 0.012f, kBlack, Metal, 6, false);
      g.tube({sg * 0.55f, y0 - 0.14f, 0}, {sg * 0.52f, y0 - 0.05f, 0}, 0.014f, kBlack, Metal, 6);
      g.sphere({sg * 1.18f, y0 + 0.30f, 0}, {0.05f, 0.04f, 0.05f}, kBlack, Metal, 10, 6);
      lanternHead(g, {sg * 1.18f, 0, 0}, y0 + 0.31f, 0.78f, 0);
    }
    g.sphere({0, top + 0.31f, 0}, {0.05f, 0.05f, 0.05f}, kBlack, Metal, 10, 6);
    g.cone({0, top + 0.33f, 0}, {0, top + 0.62f, 0}, 0.024f, 0.0f, kBlack, Metal, 8);
  }
  return std::move(g.m);
}

Mesh makeBench(int kind) {
  Geo g;
  Color wood{0.40f, 0.26f, 0.14f}, iron{0.04f, 0.043f, 0.047f}, stone{0.80f, 0.72f, 0.58f};
  float L = 1.8f;
  if (kind == 0) {
    for (float sx : {-0.80f, 0.80f}) {
      g.tube({sx, 0, -0.19f}, {sx, 0.44f, -0.19f}, 0.026f, iron, Metal, 8);        // front leg
      g.tube({sx, 0, 0.21f}, {sx, 0.44f, 0.21f}, 0.026f, iron, Metal, 8);          // rear leg
      g.tube({sx, 0.44f, 0.21f}, {sx, 0.88f, 0.31f}, 0.024f, iron, Metal, 8);      // raked back post
      g.beam({sx, 0.012f, -0.19f}, {sx, 0.012f, 0.21f}, 0.07f, 0.025f, iron, Metal);   // foot
      std::vector<Vec3> arm;
      for (int i = 0; i <= 10; i++) { float t = float(i) / 10; arm.push_back({sx, 0.64f + 0.07f * std::sin(t * PI) - 0.1f * (t > 0.85f ? (t - 0.85f) * 6.f : 0.f), -0.22f + 0.46f * t}); }
      g.pipe(arm, 0.018f, iron, Metal, 6, false);
      std::vector<Vec3> scr;
      for (int i = 0; i <= 14; i++) { float t = float(i) / 14, a = 2.6f * PI * t, rad = 0.075f * (1 - 0.75f * t); scr.push_back({sx, 0.30f + rad * std::sin(a), -0.04f + rad * std::cos(a) + 0.0f}); }
      g.pipe(scr, 0.011f, iron, Metal, 5, false);
      g.tube({sx, 0.44f, -0.19f}, {sx, 0.66f, -0.21f}, 0.02f, iron, Metal, 6);
    }
    for (int i = 0; i < 5; i++) g.beam({-L * 0.5f - 0.03f, 0.455f, -0.20f + 0.095f * i}, {L * 0.5f + 0.03f, 0.455f, -0.20f + 0.095f * i}, 0.075f, 0.034f, wood, Wood);
    for (int i = 0; i < 3; i++) g.beam({-L * 0.5f, 0.56f + 0.13f * i, 0.235f + 0.032f * i}, {L * 0.5f, 0.56f + 0.13f * i, 0.235f + 0.032f * i}, 0.08f, 0.034f, wood, Wood);
  } else {
    for (float sx : {-0.7f, 0.7f}) g.roundedBox({sx, 0.2f, 0}, {0.2f, 0.4f, 0.46f}, 0.025f, stone, Stone, 0, 1);
    for (int i = 0; i < 4; i++) g.beam({-0.84f, 0.425f, -0.17f + 0.115f * i}, {0.84f, 0.425f, -0.17f + 0.115f * i}, 0.1f, 0.04f, wood, Wood);
  }
  return std::move(g.m);
}
// ---------------------------------------------------------------- Abraj entrance (AbrajLandscape.hpp)
// Wave 13 hedge, cone and ribbon used on the bed are at the end of this file; the earlier ones stay in LandscapeSmall.cpp.
Mesh makeDressedLamp(int lod) {
  Geo g; g.append(makeLantern(4, lod));
  const float x0 = 0.08f, x1 = 0.74f;
  // banner: tall orange panel with an abstract graphic (no lettering), top and bottom rods
  const float b0 = 2.30f, b1 = 4.55f;
  const Color orange{0.95f, 0.40f, 0.07f}, deep{0.80f, 0.22f, 0.05f}, cream{0.97f, 0.90f, 0.78f}, navy{0.10f, 0.14f, 0.30f};
  auto panel = [&](float xa, float ya, float xb, float yb, float z, Color c) {
    g.quadUV({xa, ya, z}, {xb, ya, z}, {xb, yb, z}, {xa, yb, z}, c, Sign, 0.1f, 0.1f, 0.9f, 0.9f);
  };
  panel(x0, b0, x1, b1, 0, orange);
  if (lod == 0) {   // graphic: dark top band, cream arc band, deep orange lower field, navy foot strip, both faces
    for (float z : {0.006f, -0.006f}) {
      panel(x0 + 0.02f, b1 - 0.22f, x1 - 0.02f, b1 - 0.06f, z, navy);
      for (int i = 0; i < 6; i++) {
        float t0 = float(i) / 6, t1 = float(i + 1) / 6;
        float ya = b0 + 1.05f + 0.35f * std::sin(t0 * PI), yb = b0 + 1.05f + 0.35f * std::sin(t1 * PI);
        float xa = x0 + (x1 - x0) * t0, xb = x0 + (x1 - x0) * t1;
        g.quadUV({xa, ya, z}, {xb, yb, z}, {xb, yb + 0.12f, z}, {xa, ya + 0.12f, z}, cream, Sign, 0.1f, 0.1f, 0.9f, 0.9f);
      }
      panel(x0 + 0.02f, b0 + 0.14f, x1 - 0.02f, b0 + 0.85f, z, deep);
      panel(x0 + 0.02f, b0 + 0.04f, x1 - 0.02f, b0 + 0.12f, z, navy);
    }
  }
  g.tube({0.05f, b0, 0}, {0.76f, b0, 0}, 0.014f, kBlack, Metal, lod == 0 ? 6 : 4);
  // vertical Qatar flag hanging from the upper bracket: white hoist band at the top, nine-point serration, maroon field
  const float f1 = 6.87f, f0 = 5.05f, ys = f1 - 0.55f, zz = 0.09f;
  const Color maroon{0.54f, 0.08f, 0.22f}, white{0.96f, 0.96f, 0.95f};
  auto wav = [&](float x, float y) { return 0.035f * std::sin((x - x0) * 6.f + y * 1.3f); };
  auto P = [&](float x, float y) { return Vec3{x, y, wav(x, y)}; };
  g.quad(P(x0, ys + zz), P(x1, ys + zz), P(x1, f1), P(x0, f1), white, Cloth, 0.5f, 0.5f);
  int segs = lod == 0 ? 4 : 1;
  for (int i = 0; i < segs; i++) {
    float ya = f0 + (ys - zz - f0) * float(i) / segs, yb = f0 + (ys - zz - f0) * float(i + 1) / segs;
    g.quad(P(x0, ya), P(x1, ya), P(x1, yb), P(x0, yb), maroon, Cloth, 0.5f, 0.5f);
  }
  for (int k = 0; k < 9; k++) {
    float xa = x0 + (x1 - x0) * k / 9.f, xb = x0 + (x1 - x0) * (k + 1) / 9.f, xm = 0.5f * (xa + xb);
    g.tri(P(xa, ys + zz), P(xm, ys - zz), P(xb, ys + zz), white, Cloth);
    g.tri(P(xa, ys - zz), P(xm, ys - zz), P(xa, ys + zz), maroon, Cloth);
    g.tri(P(xm, ys - zz), P(xb, ys - zz), P(xb, ys + zz), maroon, Cloth);
  }
  g.tube({0.05f, f0, 0}, {0.76f, f0, 0}, 0.012f, kBlack, Metal, lod == 0 ? 6 : 4);
  return std::move(g.m);
}
// ---------------------------------------------------------------- Abraj approach planting, wave 13 (docs/AbrajLandscape.md)
// Film Q_12796..Q_12848: a bright, warm green clipped box hedge with a fine leaf grain and a lighter sunlit top, plump
// green cones rising out of it, and a thin bed of red, white and pink bedding over green ground cover at its foot. The
// earlier templates (LandscapeSmall.cpp) read as near-black cuboids with dark sprig blotches; these replace them on the
// Abraj bed only. Leaf grain is solid Leaves (u,v in [0,1], still below 3 m like every clipped plant); a few small
// atlas sprigs with softly curved tips sit on the top shoulders and take the light hedge breeze.
namespace {
const Color kAbBody{0.15f, 0.29f, 0.062f}, kAbTop{0.23f, 0.39f, 0.075f};          // warm box green, sunlit top
const Color kAbNew{0.31f, 0.47f, 0.10f}, kAbOld{0.095f, 0.20f, 0.045f};           // new growth and shaded older leaves
const Color kAbSprig{0.50f, 0.66f, 0.27f};                                         // atlas tint: texture x tint ~ top
// Clipped bodies and their flush solid leaves (docs/Hedge.md): u stays in [0,1], v = kClippedV on every vertex, so the
// renderer applies the world-space clipped leaf tile and the breeze leaves them still. Atlas sprigs are untouched.
constexpr float kClippedV = -65536.f;
void clipLeaves(Mesh& m, size_t from) {
  for (size_t k = from; k < m.v.size(); k++) if (m.v[k].mat == Leaves && m.v[k].u >= 0.f && m.v[k].u <= 1.f) m.v[k].v = kClippedV;
}
// One small solid leaf lying on a clipped face (normal n, pointing along t), its tip softly curled off the surface.
void abLeaf(Geo& g, Vec3 c, Vec3 n, Vec3 t, float len, float wid, float curl, Color col) {
  t = unit(t - n * dot(t, n)); Vec3 s = cross(n, t);
  Vec3 base = c - t * (len * 0.45f), tip = c + t * (len * 0.55f) + n * (curl * len);
  Vec3 l = c - s * (wid * 0.5f) + n * (0.3f * curl * len), r = c + s * (wid * 0.5f) + n * (0.3f * curl * len);
  Vec3 ln = unit(n - t * (0.6f * curl));
  uint32_t b = g.vtx(base, ln, 0.5f, 0.05f, mulc(col, 0.9f), Leaves), il = g.vtx(l, ln, 0.1f, 0.5f, col, Leaves);
  uint32_t ir = g.vtx(r, ln, 0.9f, 0.5f, col, Leaves), ti = g.vtx(tip, ln, 0.5f, 0.95f, mulc(col, 1.08f), Leaves);
  if (dot(cross(r - base, tip - base), ln) >= 0) { g.tri3(b, ir, ti); g.tri3(b, ti, il); }
  else { g.tri3(b, ti, ir); g.tri3(b, il, ti); }
}
Color abGrain(Rng& r, Color body) {   // most flecks a shade lighter (new growth catching the light), some darker
  float k = r.f();
  Color c = k < 0.62f ? mulc(lerpc(body, kAbNew, r.r(0.45f, 0.9f)), r.r(0.92f, 1.08f)) : mulc(lerpc(body, kAbOld, r.r(0.3f, 0.8f)), r.r(0.9f, 1.05f));
  return lerpc(body, c, 0.45f);   // the leaf tile carries the fine contrast; flecks only lift the relief, never read as dots
}
}  // namespace

Mesh makeAbrajHedge(float L, float H, float W, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 11 + 7);
  const float hw = W * 0.5f, rs = std::min(0.12f, hw * 0.35f), ext = 0.05f;
  std::vector<std::pair<float, float>> prof{{-hw * 1.03f, -0.08f}, {-hw, 0.35f * H}, {-hw * 0.99f, H - rs}};
  for (int i = 1; i < 3; i++) { float a = PI * 0.5f * i / 3; prof.push_back({-hw + rs - rs * std::cos(a), H - rs + rs * std::sin(a)}); }
  prof.push_back({-hw + rs, H}); prof.push_back({0, H + 0.008f}); prof.push_back({hw - rs, H});
  for (int i = 1; i < 3; i++) { float a = PI * 0.5f * i / 3; prof.push_back({hw - rs + rs * std::sin(a), H - rs + rs * std::cos(a)}); }
  prof.push_back({hw * 0.99f, H - rs}); prof.push_back({hw, 0.35f * H}); prof.push_back({hw * 1.03f, -0.08f});
  const size_t np = prof.size();
  const int cols = lod == 0 ? 8 : 2;
  uint32_t b0 = uint32_t(g.m.v.size());
  for (int e = 0; e <= cols; e++) {
    float x = -L * 0.5f - ext + (L + 2 * ext) * float(e) / cols;
    for (size_t i = 0; i < np; i++) {
      size_t a = i ? i - 1 : 0, b = std::min(i + 1, np - 1);
      float tz = prof[b].first - prof[a].first, ty = prof[b].second - prof[a].second;
      Vec3 n = unit(Vec3{0, tz, -ty});
      float wob = (e > 0 && e < cols && i > 0 && i + 1 < np) ? 0.010f * r.s() : 0.f;
      float up = sstep(0.f, H, prof[i].second);
      Color c = lerpc(kAbBody, kAbTop, n.y > 0.6f ? 1.f : 0.25f * up);
      c = mulc(c, (0.9f + 0.18f * r.f()) * (0.84f + 0.16f * up));
      g.vtx({x, prof[i].second + wob * n.y, prof[i].first + wob * n.z}, n, 0.05f + 0.9f * float(e) / cols, 0.05f + 0.9f * float(i) / float(np - 1), c, Leaves);
    }
  }
  for (int e = 0; e < cols; e++) for (size_t i = 0; i + 1 < np; i++) {
    uint32_t a = b0 + uint32_t(e * np + i), b = a + 1, c = a + uint32_t(np), d = c + 1;
    g.quad4(a, b, d, c);
  }
  for (int e = 0; e < 2; e++) {   // end caps: fan from the section centre (the flanks are not convex from a corner)
    float x = e ? L * 0.5f + ext : -L * 0.5f - ext;
    Vec3 n{e ? 1.f : -1.f, 0, 0};
    uint32_t ctr = g.vtx({x, H * 0.45f, 0}, n, 0.5f, 0.5f, mulc(kAbBody, 0.92f), Leaves), c0 = uint32_t(g.m.v.size());
    for (size_t i = 0; i < np; i++) g.vtx({x, prof[i].second, prof[i].first}, n, 0.5f, 0.05f + 0.9f * float(i) / float(np - 1), mulc(kAbBody, 0.92f), Leaves);
    for (size_t i = 0; i + 1 < np; i++) {
      uint32_t a = c0 + uint32_t(i), b = a + 1;
      if (dot(cross(g.m.v[a].p - g.m.v[ctr].p, g.m.v[b].p - g.m.v[ctr].p), n) >= 0) g.tri3(ctr, a, b); else g.tri3(ctr, b, a);
    }
    { uint32_t a = c0 + uint32_t(np - 1), b = c0;   // close along the base
      if (dot(cross(g.m.v[a].p - g.m.v[ctr].p, g.m.v[b].p - g.m.v[ctr].p), n) >= 0) g.tri3(ctr, a, b); else g.tri3(ctr, b, a); }
  }
  // fine leaf grain: small solid leaves flush with the clipped faces, tips curled a little off the surface
  int n = lod == 0 ? 150 : 36;
  for (int i = 0; i < n; i++) {
    float len = (lod ? 0.12f : 0.065f) * r.r(0.8f, 1.2f), wid = len * r.r(0.45f, 0.6f), x = r.r(-L * 0.5f + 0.04f, L * 0.5f - 0.04f);
    int face = i % 5;   // 2 of 5 on the top, the rest on the two flanks
    if (face < 2) {
      float z = r.r(-hw + rs, hw - rs);
      Vec3 t = unit(Vec3{r.s(), 0, r.s()});
      abLeaf(g, {x, H + 0.012f, z}, {0, 1, 0}, t, len, wid, r.r(0.15f, 0.35f), mulc(abGrain(r, kAbTop), 1.04f));
    } else {
      float s = face < 4 ? -1.f : 1.f, y = r.r(0.06f, H - rs - 0.02f);
      Vec3 t = unit(Vec3{r.s() * 0.6f, r.r(0.4f, 1.f), 0});
      Color body = lerpc(kAbBody, kAbTop, 0.25f * y / H);
      abLeaf(g, {x, y, s * (hw * (y < 0.35f * H ? 1.0f + 0.03f * (1 - y / (0.35f * H)) : 1.f) + 0.01f)}, {0, 0, s}, t, len, wid, r.r(0.12f, 0.3f), abGrain(r, body));
    }
  }
  // a few small atlas sprigs on the top shoulders: softly curved tips that take the light hedge breeze
  int sp = lod == 0 ? 10 : 0;
  for (int i = 0; i < sp; i++) {
    float sz = 0.10f * r.r(0.85f, 1.15f), x = r.r(-L * 0.5f + 0.1f, L * 0.5f - 0.1f), s = (i % 2) ? 1.f : -1.f;
    Vec3 up = unit(Vec3{r.s() * 0.3f, 0.6f, s * 0.8f});   // leaning out over the shoulder, tip no higher than the clipped top
    card(g, Vec3{x, H - 0.07f, s * (hw - rs * 0.6f)}, up, {1, 0, 0}, sz, sz * 0.8f, Leaf::Hedge, mulc(kAbSprig, r.r(0.9f, 1.08f)), {0, 1, 0}, 0.7f, 0.14f, r.f() < 0.5f, 1);
  }
  clipLeaves(g.m, b0);
  return std::move(g.m);
}

Mesh makeAbrajCone(float H, float R, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 17 + 3);
  g.tube({0, -0.08f, 0}, {0, 0.30f, 0}, 0.05f, {0.30f, 0.23f, 0.17f}, Bark, 6);
  int S = lod == 0 ? 16 : 8, T = lod == 0 ? 8 : 3;
  const float y0 = 0.16f;
  auto radiusAt = [&](float t) { return R * (1 - t) * (1 + 0.26f * std::sin(t * PI)); };   // plump, blunt clipped cone
  uint32_t base = uint32_t(g.m.v.size());
  for (int j = 0; j <= T; j++) {
    float t = float(j) / T, y = y0 + (H - y0) * t, rr = j == 0 ? R * 0.84f : radiusAt(t);
    for (int k = 0; k <= S; k++) {
      float a = 2 * PI * k / S; Vec3 d{std::cos(a), 0, std::sin(a)};
      Vec3 n = unit(d * (H - y0) + Vec3{0, R, 0});
      Color c = mulc(lerpc(kAbBody, kAbTop, 0.55f * t), (0.86f + 0.2f * t) * (k == S ? 1.f : 0.92f + 0.16f * r.f()));
      if (k == S) c = g.m.v[base + uint32_t(j * (S + 1))].c;   // seam shares the first column's colour
      g.vtx({d.x * rr, y, d.z * rr}, n, 0.05f + 0.9f * k / S, 0.05f + 0.9f * t, c, Leaves);
    }
  }
  for (int j = 0; j < T; j++) for (int k = 0; k < S; k++) {
    uint32_t a = base + j * (S + 1) + k, b = a + 1, c = a + (S + 1), d = c + 1;
    if (j + 1 == T) g.tri3(a, d, b);   // the tip ring has zero radius: one triangle per column
    else g.quad4(a, c, d, b);
  }
  int n = lod == 0 ? 150 : 34;
  for (int i = 0; i < n; i++) {
    float t = std::pow(r.f(), 1.25f) * 0.92f, a = r.r(0, 2 * PI), y = y0 + (H - y0) * t;
    float rr = radiusAt(t) + 0.008f, len = (lod ? 0.13f : 0.07f) * r.r(0.8f, 1.2f);
    Vec3 d{std::cos(a), 0, std::sin(a)}, out = unit(d * (H - y0) + Vec3{0, R, 0});
    Vec3 tang = unit(Vec3{-d.z, 0, d.x} * r.s() * 0.7f + (Vec3{0, H - y0, 0} - d * R) * (1.f / (H - y0)));
    abLeaf(g, {d.x * rr, y, d.z * rr}, out, tang, len, len * r.r(0.45f, 0.6f), r.r(0.12f, 0.32f), abGrain(r, lerpc(kAbBody, kAbTop, 0.55f * t)));
  }
  int sp = lod == 0 ? 8 : 0;
  for (int i = 0; i < sp; i++) {   // softly curved sprig tips near the crown
    float t = r.r(0.55f, 0.82f), a = r.r(0, 2 * PI), y = y0 + (H - y0) * t, rr = radiusAt(t);
    Vec3 d{std::cos(a), 0, std::sin(a)}, out = unit(d * (H - y0) + Vec3{0, R, 0});
    Vec3 up = unit(Vec3{0, H - y0, 0} - d * R + out * 0.25f), side = cross(out, up);
    card(g, Vec3{d.x * rr, y, d.z * rr} - up * 0.05f, up, side, 0.15f, 0.15f, Leaf::Hedge, mulc(kAbSprig, r.r(0.9f, 1.06f)), out, 0.7f, 0.14f, r.f() < 0.5f, 1);
  }
  clipLeaves(g.m, base);
  return std::move(g.m);
}

Mesh makeAbrajRibbon(int colour, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 23 + uint64_t(colour));
  const float L = 1.0f, W = 0.21f;
  const Color red{0.82f, 0.06f, 0.08f}, white{0.95f, 0.94f, 0.90f}, pink{0.93f, 0.42f, 0.62f}, magenta{0.76f, 0.10f, 0.42f};
  g.quad({-L, 0.015f, W}, {L, 0.015f, W}, {L, 0.015f, -W}, {-L, 0.015f, -W}, {0.13f, 0.10f, 0.07f}, Sand);
  // continuous low ground cover, then dense bright bloom clumps over it
  int nc = lod == 0 ? 6 : 3;
  for (int c = 0; c < nc; c++) {
    float cx = -L + (2 * L) * (float(c) + 0.5f) / float(nc) + r.s() * 0.05f, rx = L / float(nc) * 1.18f;
    lump(g, {cx, 0.02f, r.s() * 0.02f}, {rx, r.r(0.05f, 0.07f), W * 0.92f}, mulc(lerpc(kAbBody, kAbNew, 0.25f), r.r(0.9f, 1.1f)), r, lod ? 5 : 6, lod ? 2 : 3, 0.15f);
  }
  // colour order per ribbon: 0 red and white, 1 white and pink, 2 pink, magenta and white; every ribbon mixes three
  const Color sets[3][3] = {{red, white, red}, {white, pink, white}, {pink, white, magenta}};
  int nb = lod == 0 ? 52 : 18;
  for (int f = 0; f < nb; f++) {
    float x = -L + 0.04f + (2 * L - 0.08f) * (float(f) + r.f()) / float(nb), z = r.s() * (W - 0.035f);
    int clump = int((x + L) / (2 * L) * 7.f + float(seed % 3));
    Color fc = sets[colour % 3][clump % 3];
    if (r.f() < 0.12f) fc = sets[(colour + 1) % 3][clump % 3];   // the odd stray colour, as mixed bedding grows
    float y = 0.065f + r.r(0.0f, 0.03f);
    Vec3 nUp = unit(Vec3{r.s() * 0.25f, 1, r.s() * 0.25f});
    float rad = (lod ? 0.05f : 0.032f) * r.r(0.8f, 1.2f);
    Vec3 e1 = perpTo(nUp, r.r(0, 6.28f)), e2 = cross(nUp, e1);
    Color eye = (fc.x > 0.9f && fc.y > 0.9f) ? Color{0.80f, 0.32f, 0.42f} : lerpc(fc, {0.98f, 0.90f, 0.85f}, 0.4f);
    uint32_t ctr = g.vtx({x, y, z}, nUp, 0.5f, 0.5f, eye, Leaves), rim[5];
    Color pc = mulc(fc, r.r(0.9f, 1.04f));
    for (int k = 0; k < 5; k++) { float a = 2 * PI * float(k) / 5; rim[k] = g.vtx(Vec3{x, y, z} + (e1 * std::cos(a) + e2 * std::sin(a)) * rad, nUp, 0.5f + 0.4f * std::cos(a), 0.5f + 0.4f * std::sin(a), pc, Leaves); }
    for (int k = 0; k < 5; k++) g.tri3(ctr, rim[k], rim[(k + 1) % 5]);
  }
  return std::move(g.m);
}

}  // namespace pearl::landscape

// ---------------------------------------------------------------- Gateway poles (GatewayPoles.hpp, docs/AbrajLandscape.md)
// Video 03, Q_12772..Q_12816: single-arm lamps and flag poles by the causeway and the Gewan fork. Arm towards local -x.
#include "GatewayPoles.hpp"
namespace pearl::landscape {
namespace {
const Color kPlinth{0.80f, 0.77f, 0.71f}, kQMaroon{0.54f, 0.08f, 0.22f}, kQWhite{0.95f, 0.95f, 0.94f};

// Hanging cloth between two rods, spanning local x from xa (pole side) to xb, y from top to bot. Soft vertical folds
// (z offset and tilted normals) with darker valleys; colour(u, v) picks the dye, u 0..1 across from the pole, v 0..1
// down from the top. Columns are split at the given u breaks so dye edges (Qatar serration) stay crisp.
struct Drape {
  float xa, xb, top, bot, amp, folds, phase;
  float zAt(float u, float v) const { return amp * (0.35f + 0.65f * v) * std::sin(2 * PI * folds * u + phase) + 0.012f * std::sin(5.1f * v + 2.3f * u); }
  float shade(float u, float v) const { float s = std::sin(2 * PI * folds * u + phase), c = std::cos(2 * PI * folds * u + phase); (void)s; return 0.86f + 0.14f * (0.5f + 0.5f * c) * (0.6f + 0.4f * v) + 0.0f; }
  Vec3 P(float u, float v) const { return {xa + (xb - xa) * u, top + (bot - top) * v, zAt(u, v)}; }
  Vec3 N(float u, float v) const {
    float du = 1e-3f, dv = 1e-3f;
    float dzdx = (zAt(u + du, v) - zAt(u - du, v)) / (2 * du * (xb - xa)), dzdy = (zAt(u, v + dv) - zAt(u, v - dv)) / (2 * dv * (bot - top));
    return unit(Vec3{-dzdx, -dzdy, 1});
  }
};
// One column strip of the cloth between u0 and u1, from boundary line v0(u) to v1(u), rows deep.
void clothStrip(Geo& g, const Drape& c, float u0, float u1, float a0, float a1, float b0, float b1, int rows, Color col) {
  uint32_t base = uint32_t(g.m.v.size());
  for (int j = 0; j <= rows; j++) {
    float t = float(j) / rows;
    for (int k = 0; k < 2; k++) {
      float u = k ? u1 : u0, v = (k ? a1 : a0) + ((k ? b1 : b0) - (k ? a1 : a0)) * t;
      g.vtx(c.P(u, v), c.N(u, v), 0.25f + 0.5f * u, 0.25f + 0.5f * v, mulc(col, c.shade(u, v)), Cloth);
    }
  }
  for (int j = 0; j < rows; j++) {   // wind each quad with its own normal (the cloth runs to either side of the pole)
    uint32_t a = base + 2 * j;
    Vec3 fn = cross(g.m.v[a + 2].p - g.m.v[a].p, g.m.v[a + 3].p - g.m.v[a].p);
    if (dot(fn, g.m.v[a].n) >= 0) g.quad4(a, a + 2, a + 3, a + 1); else g.quad4(a, a + 1, a + 3, a + 2);
  }
}
// Vertical Qatar flag hung by its hoist: white band at the top, nine white serration points into the maroon field.
void qatarFlag(Geo& g, const Drape& c, int lod) {
  const float vBase = 0.27f, depth = 0.11f / (c.bot - c.top) * -1.f;   // serration base and point depth as v
  const int teeth = 9, rowsW = lod == 0 ? 2 : 1, rowsM = lod == 0 ? 5 : 1;
  for (int h = 0; h < 2 * teeth; h++) {
    float u0 = float(h) / (2 * teeth), u1 = float(h + 1) / (2 * teeth);
    // even half-columns rise from the valley to the white point, odd ones fall back
    float e0 = (h % 2 == 0) ? vBase : vBase + depth, e1 = (h % 2 == 0) ? vBase + depth : vBase;
    clothStrip(g, c, u0, u1, 0, 0, e0, e1, rowsW, kQWhite);
    clothStrip(g, c, u0, u1, e0, e1, 1, 1, rowsM, kQMaroon);
  }
}
void rodPair(Geo& g, float side, float reach, float yTop, float yBot, int lod) {
  for (float y : {yTop, yBot}) {
    g.tube({side * 0.05f, y, 0}, {side * (reach + 0.06f), y, 0}, 0.016f, kBlack, Metal, lod == 0 ? 6 : 4);
    if (lod == 0) g.sphere({side * (reach + 0.08f), y, 0}, {0.026f, 0.026f, 0.026f}, kBlack, Metal, 8, 5);
  }
}
// Tall black street pole with a single swan neck to -x: cast base, tapered pole to H, neck over a half loop of radius R,
// inner scroll, pendant luminaire, finial.
void swanPole(Geo& g, float H, float R, int lod) {
  int sd = lod == 0 ? 12 : 6;
  if (lod == 0) {
    g.lathe({0, 0, 0}, {0, 1, 0}, {{0, -0.05f}, {0.25f, -0.05f}, {0.25f, 0.28f}, {0.21f, 0.34f}, {0.175f, 0.85f}, {0.135f, 0.98f}, {0, 0.98f}}, kBlack, Metal, 8, false, 40);
    for (float y : {1.04f, 2.6f}) g.lathe({0, y, 0}, {0, 1, 0}, {{0, 0}, {0.135f, 0}, {0.148f, 0.03f}, {0.125f, 0.065f}, {0, 0.065f}}, kBlack, Metal, 12, false, 40);
  } else g.box({0, 0.45f, 0}, {0.46f, 0.9f, 0.46f}, kBlack, Metal);
  g.cone({0, lod == 0 ? 0.95f : 0.89f, 0}, {0, H, 0}, 0.115f, 0.06f, kBlack, Metal, sd);
  std::vector<Vec3> neck;
  int n = lod == 0 ? 22 : 8;
  for (int i = 0; i <= n; i++) {
    float a = PI * float(i) / n;
    neck.push_back({-(R - R * std::cos(a)), H - 0.05f + 1.05f * R * std::sin(a) + 0.2f * std::sin(a * 0.5f), 0});
  }
  neck.push_back({-2 * R * 1.02f, H - 0.12f, 0});
  g.pipe(neck, 0.045f, kBlack, Metal, lod == 0 ? 8 : 5, false);
  if (lod == 0) swanScroll(g, -1.f, 0.42f, 0.14f, 0.24f, H, 0.014f, 18);
  g.cone({0, H - 0.01f, 0}, {0, H + 1.02f, 0}, 0.032f, 0.f, kBlack, Metal, lod == 0 ? 8 : 4);
  pendant(g, {-2 * R * 1.02f, H - 0.10f, 0}, lod);
}
// Promenade lamp: pale stone plinth, black cast base, fluted post, capital and finial at 9 m; a scrolled single arm
// carries the pendant 2 m towards the road just below the capital.
void promenadeLamp(Geo& g, int lod) {
  const float top = 8.35f, reach = gatewaypoles::promReach;
  g.roundedBox({0, 0.34f, 0}, {0.56f, 0.68f, 0.56f}, 0.03f, kPlinth, Stone, 0, lod == 0 ? 2 : 1);
  g.box({0, 0.70f, 0}, {0.62f, 0.05f, 0.62f}, mulc(kPlinth, 0.94f), Stone);
  if (lod == 0) {
    g.lathe({0, 0.72f, 0}, {0, 1, 0}, {{0, 0}, {0.21f, 0}, {0.21f, 0.12f}, {0.17f, 0.18f}, {0.15f, 0.55f}, {0.125f, 0.62f}, {0.14f, 0.67f}, {0.105f, 0.74f}, {0, 0.74f}}, kBlack, Metal, 16, false, 40);
    fluted(g, {0, 0, 0}, 1.46f, top, 0.095f, 0.062f, 12, kBlack, 4);
    for (float y : {2.3f, 3.4f}) g.lathe({0, y, 0}, {0, 1, 0}, {{0, 0}, {0.12f, 0}, {0.13f, 0.025f}, {0.12f, 0.05f}, {0, 0.05f}}, kBlack, Metal, 14, false, 40);
    g.lathe({0, top - 0.04f, 0}, {0, 1, 0}, {{0, 0}, {0.075f, 0}, {0.12f, 0.06f}, {0.125f, 0.11f}, {0.085f, 0.16f}, {0.13f, 0.2f}, {0.13f, 0.24f}, {0.06f, 0.3f}, {0, 0.3f}}, kBlack, Metal, 16, false, 40);
    g.sphere({0, top + 0.32f, 0}, {0.065f, 0.065f, 0.065f}, kBlack, Metal, 10, 6);
    g.cone({0, top + 0.36f, 0}, {0, 9.0f, 0}, 0.028f, 0.f, kBlack, Metal, 8);
  } else {
    g.box({0, 1.1f, 0}, {0.36f, 0.76f, 0.36f}, kBlack, Metal);
    g.cone({0, 1.46f, 0}, {0, 9.0f, 0}, 0.09f, 0.03f, kBlack, Metal, 6);
  }
  // arm: rises off the post, sweeps out level and droops into the pendant hook
  std::vector<Vec3> arm;
  const float y0 = top - 0.25f;
  for (int i = 0; i <= (lod == 0 ? 20 : 8); i++) {
    float t = float(i) / (lod == 0 ? 20 : 8);
    arm.push_back({-reach * t, y0 + 0.32f * std::sin(t * PI * 0.8f) - 0.24f * t * t, 0});
  }
  g.pipe(arm, 0.032f, kBlack, Metal, lod == 0 ? 8 : 5, false);
  if (lod == 0) {   // scroll bracket under the arm and a curl over the post
    std::vector<Vec3> scr;
    for (int i = 0; i <= 22; i++) { float t = float(i) / 22, a = 2.8f * PI * t, rad = 0.30f * (1 - 0.82f * t); scr.push_back({-(0.5f + rad * std::cos(a)), y0 - 0.32f + rad * std::sin(a), 0}); }
    g.pipe(scr, 0.016f, kBlack, Metal, 5, false);
    g.tube({-0.06f, y0 - 0.62f, 0}, {-0.36f, y0 - 0.1f, 0}, 0.018f, kBlack, Metal, 6);
    std::vector<Vec3> curl;
    for (int i = 0; i <= 14; i++) { float t = float(i) / 14, a = 1.8f * PI * t, rad = 0.12f * (1 - 0.5f * t); curl.push_back({-(1.35f + rad * std::cos(a)), y0 + 0.25f + rad * std::sin(a), 0}); }
    g.pipe(curl, 0.012f, kBlack, Metal, 5, false);
  }
  pendant(g, {-reach, y0 - 0.08f, 0}, lod);
}
}  // namespace

float gatewayPoleTop(int kind) {
  switch (kind) {
    case gatewaypoles::Promenade: return 9.0f;
    case gatewaypoles::Median: return 11.4f + 1.02f;
    default: return 9.95f + 1.02f;
  }
}

Mesh makeGatewayPole(int kind, int lod) {
  using namespace gatewaypoles;
  Geo g;
  g.reserve(lod == 0 ? 5200 : 1200, lod == 0 ? 6000 : 1200);
  if (kind == Promenade) { promenadeLamp(g, lod); return std::move(g.m); }
  const float H = kind == Median ? 11.4f : 9.95f, R = kind == Median ? 0.74f : 0.70f;
  swanPole(g, H, R, lod);
  if (kind == Median) {   // flag on the far side (+x), opposite the arm (Q_12772)
    const float t0 = medianFlagTop, t1 = medianFlagTop - medianFlagLen;
    rodPair(g, 1.f, medianFlagW + 0.06f, t0, t1, lod);
    qatarFlag(g, Drape{0.10f, 0.10f + medianFlagW, t0 - 0.03f, t1 + 0.03f, 0.04f, 2.2f, 0.7f}, lod);
  } else if (kind == Flag) {   // flag on the road side under the arm (Q_12784)
    const float t0 = flagTop, t1 = flagTop - flagLen;
    rodPair(g, -1.f, flagW + 0.06f, t0, t1, lod);
    qatarFlag(g, Drape{-0.10f, -0.10f - flagW, t0 - 0.03f, t1 + 0.03f, 0.045f, 2.4f, 1.9f}, lod);
  } else {   // white pennant over an orange graphic panel, both on the road side (Q_12800, Q_12808)
    rodPair(g, -1.f, pennantW + 0.06f, pennantTop, pennantBot, lod);
    Drape pc{-0.10f, -0.10f - pennantW, pennantTop - 0.03f, pennantBot + 0.03f, 0.035f, 1.8f, 0.4f};
    const Color red{0.80f, 0.09f, 0.13f};
    int cols = lod == 0 ? 12 : 4;
    for (int h = 0; h < cols; h++) clothStrip(g, pc, float(h) / cols, float(h + 1) / cols, 0, 0, 1, 1, lod == 0 ? 6 : 1, Color{0.96f, 0.96f, 0.95f});
    if (lod == 0) {   // abstract red mark (no lettering): three slanted strokes, both faces, riding the folds
      for (float side : {1.f, -1.f})
        for (int s = 0; s < 3; s++) {
          float va = 0.22f + 0.2f * s, vb = va + 0.11f;
          auto Q = [&](float u, float v) { Vec3 p = pc.P(u, v); p.z += side * 0.006f; return p; };
          Vec3 a = Q(0.18f, va + 0.06f), b = Q(0.82f, va), c2 = Q(0.82f, vb), d = Q(0.18f, vb + 0.06f);
          if (side > 0) g.quadUV(a, b, c2, d, red, Cloth, 0.3f, 0.3f, 0.7f, 0.7f); else g.quadUV(a, d, c2, b, red, Cloth, 0.3f, 0.3f, 0.7f, 0.7f);
        }
    }
    // rigid orange panel in a black frame, abstract graphic only
    const float p0 = panelTop - panelH, p1 = panelTop, x0 = -0.10f, x1 = -0.10f - panelW;
    rodPair(g, -1.f, panelW + 0.06f, p1, p0, lod);
    const Color orange{0.95f, 0.42f, 0.08f}, deep{0.83f, 0.27f, 0.05f}, cream{0.98f, 0.93f, 0.84f}, ink{0.14f, 0.13f, 0.16f};
    auto panel = [&](float xa, float ya, float xb, float yb, float z, Color col) {
      if (z >= 0) g.quadUV({xa, ya, z}, {xb, ya, z}, {xb, yb, z}, {xa, yb, z}, col, Sign, 0.1f, 0.1f, 0.9f, 0.9f);
      else g.quadUV({xa, ya, z}, {xa, yb, z}, {xb, yb, z}, {xb, ya, z}, col, Sign, 0.1f, 0.1f, 0.9f, 0.9f);
    };
    panel(x0, p0, x1, p1, 0.f, orange);
    if (lod == 0) for (float z : {0.007f, -0.007f}) {
      panel(x0 - 0.05f, p1 - 0.55f, x1 + 0.05f, p1 - 0.08f, z, deep);          // top field
      panel(x0 - 0.10f, p0 + 0.95f, x1 + 0.22f, p0 + 1.75f, z, cream);         // picture tile
      panel(x0 - 0.22f, p0 + 1.05f, x1 + 0.34f, p0 + 1.45f, z * 1.4f, ink);    // figure block in it
      panel(x0 - 0.05f, p0 + 0.10f, x1 + 0.05f, p0 + 0.30f, z, cream);         // foot strip
    }
    g.beam({x0, p0 - 0.02f, 0}, {x1, p0 - 0.02f, 0}, 0.035f, 0.03f, kBlack, Metal);
    g.beam({x0, p1 + 0.02f, 0}, {x1, p1 + 0.02f, 0}, 0.035f, 0.03f, kBlack, Metal);
  }
  return std::move(g.m);
}
}  // namespace pearl::landscape
