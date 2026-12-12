// Landscape templates: cast-metal black lanterns (park, single street, twin boulevard) and benches. See docs/Landscape.md.
#include "LandscapeKit.hpp"
#include "AbrajLandscape.hpp"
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
  g.cone({0, 0.9f, 0}, {0, H, 0}, 0.105f, 0.058f, kBlack, Metal, sd);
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
    if (lod == 0) {   // inner scroll bracing the neck
      std::vector<Vec3> scr;
      for (int i = 0; i <= 16; i++) { float t = float(i) / 16, a = 2.6f * PI * t, rad = 0.2f * (1 - 0.8f * t); scr.push_back({sg * (0.36f + rad * std::cos(a)), H + 0.12f + rad * std::sin(a), 0}); }
      g.pipe(scr, 0.013f, kBlack, Metal, 5, false);
    }
    pendant(g, {sg * 2 * R * 1.02f, H - 0.10f, 0}, lod);
  }
  if (lod == 0) g.cone({0, H + 0.62f, 0}, {0, H + 0.95f, 0}, 0.03f, 0.f, kBlack, Metal, 8);
  return std::move(g.m);
}
}  // namespace

Mesh makeLantern(int kind, int lod) {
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
Mesh makeBoxHedge(float L, float H, float W, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 7 + 3);
  const Color body{0.10f, 0.21f, 0.06f};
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
      g.vtx({x, prof[i].second + wob * n.y, prof[i].first + wob * n.z}, n, 0.05f + 0.9f * float(e) / cols, 0.05f + 0.9f * float(i) / float(np - 1), mulc(body, 0.92f + 0.12f * r.f()), Leaves);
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
    for (size_t i = 0; i < np; i++) g.vtx(ring[i], n, 0.5f, 0.05f + 0.9f * float(i) / float(np - 1), body, Leaves);
    for (size_t i = 1; i + 1 < np; i++) { if (e) g.tri3(c0, c0 + uint32_t(i), c0 + uint32_t(i + 1)); else g.tri3(c0, c0 + uint32_t(i + 1), c0 + uint32_t(i)); }
  }
  // flush cutout sprigs: texture on the clipped faces without breaking the silhouette
  int n = lod == 0 ? 54 : 14;
  for (int i = 0; i < n; i++) {
    float sz = (lod ? 0.42f : 0.28f) * r.r(0.85f, 1.15f), x = r.r(-L * 0.5f + sz * 0.6f, L * 0.5f - sz * 0.6f);
    Color col = mulc({0.60f, 0.80f, 0.40f}, r.r(0.88f, 1.1f));
    int face = i % 3;
    if (face == 0) {   // top
      float z = r.r(-hw + rs, hw - rs - sz * 0.3f);
      Vec3 up = unit(Vec3{r.s(), 0, r.s() * 0.4f});
      card(g, Vec3{x, H + 0.012f, z} - up * (sz * 0.5f), up, perpTo(up, 0.f), sz, sz, Leaf::Hedge, col, {0, 1, 0}, 0.75f, 0.0f, r.f() < 0.5f, 1);
    } else {           // flanks
      float s = face == 1 ? -1.f : 1.f, y = r.r(0.12f, H - rs - sz * 0.6f);
      Vec3 up = unit(Vec3{r.s() * 0.3f, 1, 0});
      card(g, Vec3{x, y, s * (hw + 0.012f)}, up, {1, 0, 0}, sz, sz * 0.9f, Leaf::Hedge, col, {0, 0, s}, 0.75f, 0.0f, r.f() < 0.5f, 1);
    }
  }
  return std::move(g.m);
}

Mesh makeConeTopiary(float H, float R, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 13 + 5);
  const Color dark{0.10f, 0.20f, 0.06f};
  g.tube({0, -0.08f, 0}, {0, 0.30f, 0}, 0.05f, {0.30f, 0.23f, 0.17f}, Bark, 6);
  // solid clipped cone, slightly convex flanks, blunt tip; u,v kept in [0.05,0.95] (solid Leaves, never a cutout)
  int S = lod == 0 ? 14 : 8, T = lod == 0 ? 7 : 3;
  const float y0 = 0.18f;
  uint32_t base = uint32_t(g.m.v.size());
  for (int j = 0; j <= T; j++) {
    float t = float(j) / T, y = y0 + (H - y0) * t;
    float rr = R * (1 - t) * (1 + 0.22f * std::sin(t * PI)) + (j == T ? 0.f : 0.03f * (1 - t));
    if (j == 0) rr = R * 0.82f;
    for (int k = 0; k <= S; k++) {
      float a = 2 * PI * k / S;
      Vec3 d{std::cos(a), 0, std::sin(a)};
      Vec3 n = unit(d * (H - y0) + Vec3{0, R, 0});
      g.vtx({d.x * rr, y, d.z * rr}, n, 0.05f + 0.9f * k / S, 0.05f + 0.9f * t, mulc(dark, 0.9f + 0.2f * t), Leaves);
    }
  }
  for (int j = 0; j < T; j++) for (int k = 0; k < S; k++) {
    uint32_t a = base + j * (S + 1) + k, b = a + 1, c = a + (S + 1), d = c + 1;
    g.quad4(a, c, d, b);
  }
  // clipped box-leaf texture over the surface
  int n = lod == 0 ? 70 : 18;
  for (int i = 0; i < n; i++) {
    float t = std::pow(r.f(), 1.3f) * 0.92f, a = r.r(0, 2 * PI), y = y0 + (H - y0) * t;
    float rr = R * (1 - t) * (1 + 0.22f * std::sin(t * PI));
    Vec3 d{std::cos(a), 0, std::sin(a)}, out = unit(d * (H - y0) + Vec3{0, R, 0});
    float h = (lod ? 0.45f : 0.36f) * r.r(0.85f, 1.15f) * (0.6f + 0.4f * (1 - t));
    Vec3 up = unit(Vec3{0, 1, 0} + out * 0.4f);
    // one draw per statement: argument evaluation order differs between compilers
    const Vec3 side = perpTo(up, r.r(0, 6.28f)); const Color col = mulc({0.60f, 0.80f, 0.40f}, r.r(0.9f, 1.1f)); const bool mirror = r.f() < 0.5f;
    card(g, Vec3{d.x * rr, y, d.z * rr} - up * (h * 0.45f), up, side, h, h, Leaf::Hedge, col, out, 0.65f, 0.04f, mirror, 1);
  }
  return std::move(g.m);
}

Mesh makeFlowerRibbon(int colour, uint64_t seed, int lod) {
  Geo g; Rng r(seed * 19 + uint64_t(colour));
  static const Color fl[3] = {{0.86f, 0.12f, 0.16f}, {0.95f, 0.94f, 0.90f}, {0.92f, 0.38f, 0.62f}};
  const float L = 1.0f, W = 0.21f;
  g.quad({-L, 0.02f, W}, {L, 0.02f, W}, {L, 0.02f, -W}, {-L, 0.02f, -W}, {0.15f, 0.10f, 0.07f}, Sand);
  int nl = lod == 0 ? 6 : 3;   // low foliage mats
  for (int i = 0; i < nl; i++) lump(g, {-L + 2 * L * (float(i) + 0.5f) / nl, 0.07f, r.s() * 0.03f}, {L / nl * 1.15f, 0.09f, W * 0.92f}, {0.13f, 0.25f, 0.07f}, r, 7, 3, 0.12f);
  int nf = lod == 0 ? 60 : 18;
  float s = lod == 0 ? 0.055f : 0.09f;
  for (int i = 0; i < nf; i++) {   // blooms: two small crossed quads each, solid (u in [0,1])
    Vec3 p{r.s() * L * 0.97f, 0.13f + r.f() * 0.07f, r.s() * W * 0.85f};
    Color c = mulc(fl[colour % 3], r.r(0.85f, 1.08f));
    float a = r.r(0, PI);
    Vec3 e1{std::cos(a) * s, 0, std::sin(a) * s}, e2{-std::sin(a) * s, 0, std::cos(a) * s};
    g.quad(p - e1 - Vec3{0, s, 0}, p + e1 - Vec3{0, s, 0}, p + e1 + Vec3{0, s * 0.4f, 0}, p - e1 + Vec3{0, s * 0.4f, 0}, c, Leaves, 0.5f, 0.5f);
    g.quad(p - e2 - Vec3{0, s, 0}, p + e2 - Vec3{0, s, 0}, p + e2 + Vec3{0, s * 0.4f, 0}, p - e2 + Vec3{0, s * 0.4f, 0}, c, Leaves, 0.5f, 0.5f);
  }
  return std::move(g.m);
}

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
}  // namespace pearl::landscape
