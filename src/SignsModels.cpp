// Sign and roadside fitting templates (Signs worker). Local frame: ground at y=0, face towards +z. See Signs.hpp.
#include "Geo.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include <cmath>
#include <cstdlib>
#include <cstring>
namespace pearl::signs {
namespace {
constexpr float kPi = 3.14159265f;
const Color kBlackPaint{0.045f, 0.045f, 0.05f}, kGalv{0.86f, 0.87f, 0.88f}, kBack{0.80f, 0.81f, 0.82f}, kWhite{0.94f, 0.94f, 0.92f};
const Color kRed{0.78f, 0.07f, 0.12f}, kAmber{0.95f, 0.56f, 0.05f};

const AtlasPanel* findPanel(const std::string& n) {
  for (const AtlasPanel& p : kAtlas) if (n == p.name) return &p;
  return nullptr;
}
// Pixel (px,py inside the panel) -> atlas UV (u = 2 + x/size, v = y/size).
void uvPx(const AtlasPanel& p, float px, float py, float& u, float& v) { u = 2.f + (float(p.x) + px) / kAtlasSize; v = (float(p.y) + py) / kAtlasSize; }

// Solid (untextured) sign colour: Material Sign with u = v = 0.5 (CONTRACT: untextured Sign stays in [0,1]).
void solidTri(Geo& g, Vec3 a, Vec3 b, Vec3 c, Color col, Vec3 n) {
  uint32_t i0 = g.vtx(a, n, .5f, .5f, col, Sign), i1 = g.vtx(b, n, .5f, .5f, col, Sign), i2 = g.vtx(c, n, .5f, .5f, col, Sign);
  g.tri3(i0, i1, i2);
}
// Textured quad (text panel): centre, right axis, up axis (right x up = normal toward the viewer), size, atlas panel.
void texQuad(Geo& g, Vec3 c, Vec3 right, Vec3 up, float w, float h, const AtlasPanel& p, bool mirrorU = false, float inset = 4.f) {
  Vec3 n = unit(cross(right, up)), r = right * (w * 0.5f), u = up * (h * 0.5f);
  float u0, v0, u1, v1;
  uvPx(p, inset, inset, u0, v0); uvPx(p, float(p.w) - inset, float(p.h) - inset, u1, v1);
  if (mirrorU) std::swap(u0, u1);
  const float uv[4][2] = {{u0, v1}, {u1, v1}, {u1, v0}, {u0, v0}};
  g.face(c - r - u, c + r - u, c + r + u, c - r + u, n, uv, Color{1, 1, 1}, Sign);
}
// Textured triangle sign facing +z in the plane z=zf, apex up (warning) with side S. Base y0.
void texTriangle(Geo& g, const AtlasPanel& p, float x, float y0, float S, float zf) {
  float k = S / (2 * kTriHalf), H = (kTriBaseY - kTriApexY) * k, cx = float(p.w) * 0.5f;
  Vec3 n{0, 0, 1}, bl{x - S / 2, y0, zf}, br{x + S / 2, y0, zf}, ap{x, y0 + H, zf};
  float ul, vl, ur, vr, ua, va;
  uvPx(p, cx - kTriHalf + 1.5f, kTriBaseY - 1.5f, ul, vl); uvPx(p, cx + kTriHalf - 1.5f, kTriBaseY - 1.5f, ur, vr); uvPx(p, cx, kTriApexY + 3.f, ua, va);
  uint32_t a = g.vtx(bl, n, ul, vl, Color{1, 1, 1}, Sign), b = g.vtx(br, n, ur, vr, Color{1, 1, 1}, Sign), c = g.vtx(ap, n, ua, va, Color{1, 1, 1}, Sign);
  g.tri3(a, b, c);
}
// Textured regular n-gon / disc facing +z. The tile's own circle (radius = half width, less 2 px) maps onto the polygon.
void texDisc(Geo& g, const AtlasPanel& p, Vec3 c, float R, int sides, float phase) {
  Vec3 n{0, 0, 1};
  float cu, cv; uvPx(p, p.w * 0.5f, p.h * 0.5f, cu, cv);
  uint32_t ic = g.vtx(c, n, cu, cv, Color{1, 1, 1}, Sign), prev = 0;
  float rpx = p.w * 0.5f - 2.f;
  for (int k = 0; k <= sides; k++) {
    float t = phase + 2 * kPi * float(k % sides) / float(sides);
    float u, v; uvPx(p, p.w * 0.5f + rpx * std::cos(t), p.h * 0.5f - rpx * std::sin(t), u, v);
    uint32_t i = g.vtx(c + Vec3{R * std::cos(t), R * std::sin(t), 0}, n, u, v, Color{1, 1, 1}, Sign);
    if (k) g.tri3(ic, prev, i);
    prev = i;
  }
}
void backDisc(Geo& g, Vec3 c, float R, int sides, Color col) { g.disc(c, R, Vec3{0, 0, -1}, col, Metal, sides); }
void post(Geo& g, float x, float z, float h, float r, Color col, Material m = Paint) {
  g.tube({x, -0.15f, z}, {x, h, z}, r, col, m, 10);
  g.cone({x, -0.15f, z}, {x, 0.32f, z}, r * 2.0f, r * 1.12f, col, m, 10);                 // flared base
  g.torus({x, 0.34f, z}, {0, 1, 0}, r * 1.35f, r * 0.34f, col, m, 10, 5);                   // collar
}
float num(const std::string& s, size_t from) { return float(std::atof(s.c_str() + from)); }

// ---- individual templates -------------------------------------------------------------------------------------------
void pedPost(Geo& g, bool lamp) {
  const AtlasPanel& p = *findPanel("warn_ped");
  float S = 1.0f, y0 = 2.15f, H = S * 0.866f;
  post(g, 0, -0.05f, y0 + H * 0.55f, 0.05f, kBlackPaint);
  texTriangle(g, p, 0, y0, S, 0.0f);
  solidTri(g, {-S / 2, y0, -0.014f}, {0, y0 + H, -0.014f}, {S / 2, y0, -0.014f}, kBack, {0, 0, -1});   // plain back
  for (int e = 0; e < 3; e++) {   // sheet-metal rim so the sign has thickness
    Vec3 pts[3] = {{-S / 2, y0, 0}, {S / 2, y0, 0}, {0, y0 + H, 0}};
    Vec3 a = pts[e], b = pts[(e + 1) % 3];
    Vec3 d = unit(b - a), nrm = {d.y, -d.x, 0};
    g.quad(a, b, b + Vec3{0, 0, -0.014f}, a + Vec3{0, 0, -0.014f}, kBack, Metal);
    (void)nrm;
  }
  if (lamp) {   // black signal head with one amber lens, hood above it (q294, q310)
    g.box({0, 1.66f, 0.02f}, {0.30f, 0.56f, 0.17f}, kBlackPaint, Paint);
    g.box({0, 1.96f, 0.11f}, {0.26f, 0.03f, 0.13f}, kBlackPaint, Paint);                       // visor
    g.disc({0, 1.79f, 0.1065f}, 0.095f, {0, 0, 1}, kAmber, Lamp, 20);
    g.disc({0, 1.79f, 0.1055f}, 0.112f, {0, 0, 1}, kBlackPaint, Paint, 20);                    // bezel
    g.disc({0, 1.52f, 0.1065f}, 0.06f, {0, 0, 1}, Color{0.10f, 0.07f, 0.03f}, Paint, 12);      // dead lower lens
    g.box({0, 1.66f, -0.045f}, {0.14f, 0.5f, 0.05f}, kBlackPaint, Paint);                      // clamp to the post
  }
}
void roundPost(Geo& g) {
  const AtlasPanel& p = *findPanel("warn_round");
  float S = 0.9f, y0 = 2.0f, H = S * 0.866f;
  post(g, 0, -0.05f, y0 + H * 0.5f, 0.04f, kGalv, Metal);
  texTriangle(g, p, 0, y0, S, 0.0f);
  solidTri(g, {-S / 2, y0, -0.014f}, {0, y0 + H, -0.014f}, {S / 2, y0, -0.014f}, kBack, {0, 0, -1});
}
void yieldPost(Geo& g) {
  float S = 0.9f, H = S * 0.866f, top = 2.55f, bot = top - H;
  post(g, 0, -0.05f, top - 0.18f, 0.04f, kGalv, Metal);
  solidTri(g, {0, bot, 0.0f}, {S / 2, top, 0.0f}, {-S / 2, top, 0.0f}, kRed, {0, 0, 1});
  float k = 0.56f; Vec3 c{0, bot + H * 2 / 3.f, 0};
  auto sc = [&](Vec3 q) { return Vec3{c.x + (q.x - c.x) * k, c.y + (q.y - c.y) * k, 0.006f}; };
  solidTri(g, sc({0, bot, 0}), sc({S / 2, top, 0}), sc({-S / 2, top, 0}), kWhite, {0, 0, 1});
  solidTri(g, {0, bot, -0.014f}, {-S / 2, top, -0.014f}, {S / 2, top, -0.014f}, kBack, {0, 0, -1});
}
void discPost(Geo& g, const std::string& panel, float D, float h, Color postCol, Material pm) {
  const AtlasPanel& p = *findPanel(panel);
  post(g, 0, -0.05f, h - D * 0.45f, 0.045f, postCol, pm);
  texDisc(g, p, {0, h, 0}, D * 0.5f, 40, 0);
  backDisc(g, {0, h, -0.014f}, D * 0.5f, 40, kBack);
  g.tube({0, h - D * 0.5f - 0.01f, -0.014f}, {0, h + D * 0.5f + 0.01f, -0.014f}, 0.012f, kBack, Metal, 6);
}
void bladePost(Geo& g, const std::string& panel) {
  const AtlasPanel& p = *findPanel(panel);
  float W = 1.02f, H = W * float(p.h) / float(p.w), y = 2.55f;
  post(g, 0, -0.06f, y + H * 0.5f + 0.1f, 0.045f, kBlackPaint);
  g.box({0, y, -0.02f}, {W + 0.04f, H + 0.04f, 0.028f}, kBack, Metal);                          // plate
  texQuad(g, {0, y, 0.0f}, {1, 0, 0}, {0, 1, 0}, W, H, p);                                    // front
  texQuad(g, {0, y, -0.0405f}, {-1, 0, 0}, {0, 1, 0}, W, H, p);                               // back reads correctly from behind
  g.box({0, y + H * 0.5f - 0.03f, -0.06f}, {0.1f, 0.06f, 0.04f}, kBlackPaint, Paint);
  g.box({0, y - H * 0.5f + 0.03f, -0.06f}, {0.1f, 0.06f, 0.04f}, kBlackPaint, Paint);
}
void arrowPost(Geo& g, const std::string& panel) { discPost(g, panel, 0.65f, 2.3f, kGalv, Metal); }

void stopGo(Geo& g) {   // STOP and GO signs on two stanchions with sandbag weights, as at the guard post in q318
  const AtlasPanel& st = *findPanel("stop"); const AtlasPanel& go = *findPanel("go");
  for (int i = 0; i < 2; i++) {
    float x = i ? 0.42f : -0.42f, D = 0.62f, h = 1.75f;
    g.tube({x, 0.0f, 0}, {x, h - D * 0.45f, 0}, 0.018f, kBlackPaint, Paint, 6);
    g.box({x, 0.04f, 0}, {0.5f, 0.07f, 0.35f}, kBlackPaint, Paint);
    g.box({x - 0.12f, 0.12f, 0.04f}, {0.16f, 0.12f, 0.2f}, Color{0.55f, 0.42f, 0.25f}, Cloth);   // sandbags
    g.box({x + 0.12f, 0.12f, -0.04f}, {0.16f, 0.12f, 0.2f}, Color{0.55f, 0.42f, 0.25f}, Cloth);
    if (i == 0) texDisc(g, st, {x, h, 0.02f}, D * 0.5f, 8, 22.5f * kPi / 180.f); else texDisc(g, go, {x, h, 0.02f}, D * 0.5f, 40, 0);
    backDisc(g, {x, h, 0.0f}, D * 0.5f, i ? 40 : 8, kBack);
  }
}
void gantry(Geo& g, float span) {
  const AtlasPanel& pl = *findPanel("gantry_pearl"); const AtlasPanel& pr = *findPanel("gantry_porto");
  float hx = span * 0.5f;
  for (float s : {-1.f, 1.f}) {
    g.box({s * hx, 3.6f, 0.0f}, {0.5f, 7.4f, 0.5f}, kGalv, Metal);
    g.box({s * hx, -0.05f, 0.0f}, {1.3f, 0.4f, 1.3f}, Color{0.62f, 0.60f, 0.56f}, Concrete);
    g.box({s * hx, 7.3f, 0.0f}, {0.62f, 0.1f, 0.62f}, kGalv, Metal);
  }
  g.box({0, 7.1f, 0.0f}, {span + 0.5f, 0.55f, 0.55f}, kGalv, Metal);                              // box girder
  g.beam({-hx, 6.82f, 0.0f}, {hx, 6.82f, 0.0f}, 0.08f, 0.08f, kGalv, Metal);                    // lower chord
  g.beam({-hx, 7.45f, 0.0f}, {hx, 7.45f, 0.0f}, 0.06f, 0.06f, kGalv, Metal);                     // handrail
  float pw = 4.9f, ph = pw * float(pl.h) / float(pl.w), cy = 6.78f - ph * 0.5f - 0.05f;
  const AtlasPanel* ps[2] = {&pl, &pr};
  for (int i = 0; i < 2; i++) {
    float cx = (i ? 1.f : -1.f) * (hx * 0.5f - 0.1f);
    g.box({cx, cy, 0.34f}, {pw + 0.1f, ph + 0.1f, 0.07f}, Color{0.55f, 0.35f, 0.18f}, Metal);   // brown backing plate
    texQuad(g, {cx, cy, 0.3765f}, {1, 0, 0}, {0, 1, 0}, pw, ph, *ps[i], false, 3.f);
    for (float hxo : {-pw * 0.4f, pw * 0.4f}) g.beam({cx + hxo, cy + ph * 0.5f, 0.3f}, {cx + hxo, 6.83f, 0.3f}, 0.06f, 0.06f, kGalv, Metal);
  }
}
void shelter(Geo& g) {   // bus shelter, open front towards +z (the carriageway), bench and a bilingual stop sign beside it
  const Color frame{0.24f, 0.25f, 0.27f}, roof{0.30f, 0.33f, 0.36f};
  float W = 3.2f, D = 1.45f, H = 2.5f;
  for (float x : {-W / 2, W / 2}) for (float z : {-D / 2, D / 2}) g.tube({x, 0, z}, {x, H, z}, 0.045f, frame, Metal, 8);
  g.box({0, H + 0.07f, 0.05f}, {W + 0.5f, 0.1f, D + 0.5f}, roof, Metal);
  g.box({0, H + 0.14f, 0.05f}, {W + 0.5f, 0.04f, 0.12f}, kBlackPaint, Paint);
  g.box({0, 1.2f, -D / 2}, {W - 0.1f, 2.1f, 0.03f}, Color{0.55f, 0.72f, 0.78f}, Glass);
  g.box({-W / 2, 1.2f, 0}, {0.03f, 2.1f, D - 0.1f}, Color{0.55f, 0.72f, 0.78f}, Glass);
  g.box({W / 2, 1.2f, 0}, {0.03f, 2.1f, D - 0.1f}, Color{0.55f, 0.72f, 0.78f}, Glass);
  g.box({0, 0.47f, -0.45f}, {2.2f, 0.05f, 0.42f}, Color{0.44f, 0.32f, 0.20f}, Wood);
  for (float x : {-0.95f, 0.95f}) g.box({x, 0.22f, -0.45f}, {0.05f, 0.44f, 0.36f}, frame, Metal);
  g.box({0, -0.05f, 0}, {W + 0.4f, 0.14f, D + 0.4f}, Color{0.62f, 0.60f, 0.56f}, Concrete);     // pad
  const AtlasPanel& bs = *findPanel("bus_stop");
  float x = W / 2 + 0.55f;
  post(g, x, 0.1f, 2.3f, 0.04f, kGalv, Metal);
  float w = 0.6f, h = w * float(bs.h) / float(bs.w);
  g.box({x, 2.4f, 0.075f}, {w + 0.03f, h + 0.03f, 0.025f}, kBack, Metal);
  texQuad(g, {x, 2.4f, 0.0885f}, {1, 0, 0}, {0, 1, 0}, w, h, bs);
}
void signal(Geo& g, bool red) {
  post(g, 0, -0.05f, 3.35f, 0.06f, kBlackPaint);
  struct L { float y; Color on, off; };
  const L lens[3] = {{2.99f, {0.85f, 0.08f, 0.06f}, {0.20f, 0.03f, 0.03f}}, {2.74f, {0.95f, 0.58f, 0.05f}, {0.22f, 0.13f, 0.02f}}, {2.49f, {0.1f, 0.85f, 0.35f}, {0.03f, 0.16f, 0.07f}}};
  g.box({0, 2.74f, 0.02f}, {0.34f, 0.96f, 0.26f}, kBlackPaint, Paint);
  g.box({0, 2.74f, -0.1f}, {0.5f, 1.1f, 0.03f}, kBlackPaint, Paint);                          // backing board
  for (int i = 0; i < 3; i++) {
    bool lit = red ? i == 0 : i == 2;
    g.disc({0, lens[i].y, 0.1505f}, 0.095f, {0, 0, 1}, lit ? lens[i].on : lens[i].off, lit ? Lamp : Paint, 16);
    g.box({0, lens[i].y + 0.105f, 0.19f}, {0.22f, 0.025f, 0.12f}, kBlackPaint, Paint);        // visor
  }
  g.box({0.075f, 1.2f, 0.07f}, {0.13f, 0.18f, 0.06f}, Color{0.85f, 0.75f, 0.1f}, Paint);     // pedestrian push button
}
void stripedArm(Geo& g, Vec3 a, Vec3 b, float seg) {   // red and white barrier arm between two points, alternating segments
  Vec3 d = b - a; float L = length(d); int n = std::max(1, int(std::ceil(L / seg)));
  for (int i = 0; i < n; i++) {
    float t0 = float(i) / n, t1 = float(i + 1) / n;
    g.beam(a + d * t0, a + d * t1, 0.1f, 0.075f, (i & 1) ? kWhite : Color{0.78f, 0.07f, 0.10f}, Paint);
  }
}
void gate(Geo& g, float width, float openDeg) {   // lift gate; origin at the road centre, housing on the driver's right (+x)
  float x0 = width * 0.5f + 0.95f, a = openDeg * kPi / 180.f;
  g.box({x0, 0.55f, 0.1f}, {0.36f, 1.1f, 0.42f}, Color{0.80f, 0.30f, 0.08f}, Paint);
  g.box({x0, 1.12f, 0.1f}, {0.40f, 0.05f, 0.46f}, kBlackPaint, Paint);
  g.box({x0, -0.05f, 0.1f}, {0.7f, 0.12f, 0.8f}, Color{0.62f, 0.60f, 0.56f}, Concrete);
  Vec3 pivot{x0 - 0.2f, 1.0f, 0.2f}, tip = pivot + Vec3{-std::cos(a), std::sin(a), 0} * (width + 1.0f);
  stripedArm(g, pivot, tip, 0.8f);
  if (openDeg < 5.f) {
    const AtlasPanel& st = *findPanel("stop");
    float D = 0.55f, cy = 1.0f + D * 0.5f + 0.12f, cx = pivot.x * 0.0f - 0.2f;
    g.tube({cx, 1.0f, 0.2f}, {cx, cy - 0.1f, 0.2f}, 0.02f, kBack, Metal, 6);
    texDisc(g, st, {cx, cy, 0.24f}, D * 0.5f, 8, 22.5f * kPi / 180.f);
    backDisc(g, {cx, cy, 0.225f}, D * 0.5f, 8, kBack);
    g.tube({tip.x, 0, 0.2f}, {tip.x, 0.95f, 0.2f}, 0.025f, kBlackPaint, Paint, 6);                 // arm rest
    g.box({tip.x, -0.05f, 0.2f}, {0.3f, 0.12f, 0.3f}, Color{0.62f, 0.60f, 0.56f}, Concrete);
  }
}
void booth(Geo& g, bool leftHand) {   // twin arrival booth: blue walls, yellow trim and roof, big window to +z, door on the end
  const Color blue{0.03f, 0.26f, 0.68f}, yellow{0.95f, 0.74f, 0.08f}, glass{0.04f, 0.06f, 0.09f};
  float W = 2.3f, D = 2.0f, H = 2.45f;
  g.box({0, 0.09f, 0}, {W + 0.35f, 0.18f, D + 0.35f}, Color{0.66f, 0.63f, 0.58f}, Stone);
  g.box({0, 0.18f + H * 0.5f, 0}, {W, H, D}, blue, Paint);
  for (float x : {-W / 2, W / 2}) g.box({x, 0.18f + H * 0.5f, D / 2}, {0.12f, H, 0.12f}, yellow, Paint);
  g.box({0, 0.18f + 0.12f, D / 2 + 0.005f}, {W, 0.24f, 0.02f}, yellow, Paint);
  g.box({0, 0.18f + H * 0.5f + 0.1f, D / 2 + 0.01f}, {1.32f, 1.05f, 0.03f}, glass, Glass);      // window
  g.box({0, 0.18f + H * 0.5f - 0.43f, D / 2 + 0.05f}, {1.42f, 0.05f, 0.14f}, yellow, Paint);   // sill
  float sx = leftHand ? -1.f : 1.f;
  g.box({sx * (W / 2 + 0.01f), 0.18f + 1.05f, 0.1f}, {0.03f, 1.95f, 0.78f}, Color{0.02f, 0.20f, 0.56f}, Paint);   // door
  g.box({sx * (W / 2 + 0.04f), 0.18f + 1.0f, 0.38f}, {0.04f, 0.05f, 0.12f}, Color{0.8f, 0.8f, 0.82f}, Chrome);
  g.roundedBox({0, 0.18f + H + 0.16f, 0}, {W + 0.5f, 0.42f, D + 0.5f}, 0.17f, yellow, Paint, 0, 3);   // rounded yellow roof
  g.box({0, 0.18f + H + 0.38f, 0}, {W - 0.3f, 0.06f, D - 0.3f}, Color{0.8f, 0.62f, 0.07f}, Paint);
}
void flagpole(Geo& g) {
  const AtlasPanel& fl = *findPanel("flag_qatar");
  const Color pole{0.30f, 0.31f, 0.34f};
  g.box({0, 0.1f, 0}, {0.5f, 0.35f, 0.5f}, kBlackPaint, Paint);
  g.cone({0, 0.2f, 0}, {0, 3.5f, 0}, 0.115f, 0.07f, pole, Metal, 12);
  g.cone({0, 3.5f, 0}, {0, 8.0f, 0}, 0.07f, 0.04f, pole, Metal, 12);
  g.sphere({0, 8.06f, 0}, {0.06f, 0.06f, 0.06f}, Color{0.9f, 0.75f, 0.2f}, Chrome, 8, 5);
  g.tube({0, 7.1f, 0}, {0.06f, 7.1f, 0}, 0.012f, kGalv, Metal, 6);
  // cloth: 8 strips with a gentle ripple, 2.0 x 0.8 m, hoist on the pole
  const int N = 8; float L = 2.0f, Hh = 0.8f, y1 = 7.8f;
  float u0, v0, u1, v1; uvPx(fl, 3, 3, u0, v0); uvPx(fl, fl.w - 3.f, fl.h - 3.f, u1, v1);
  for (int side = 0; side < 2; side++) {
    std::vector<uint32_t> top, bot;
    for (int k = 0; k <= N; k++) {
      float t = float(k) / N, x = 0.06f + L * t, z = 0.09f * std::sin(t * 5.0f) * t * (side ? -1.f : 1.f) * 0.0f + 0.07f * std::sin(t * 6.0f) * t;
      float dz = 0.07f * (6.0f * std::cos(t * 6.0f) * t + std::sin(t * 6.0f)) / L; Vec3 nn = unit(Vec3{-dz, 0, 1}) * (side ? -1.f : 1.f);
      float u = side ? u0 + (u1 - u0) * (1 - t) : u0 + (u1 - u0) * t;   // back face mirrored so the hoist stays at the pole
      float zz = z + (side ? -0.004f : 0.004f);
      top.push_back(g.vtx({x, y1, zz}, nn, u, v0, Color{1, 1, 1}, Sign));
      bot.push_back(g.vtx({x, y1 - Hh, zz}, nn, u, v1, Color{1, 1, 1}, Sign));
    }
    for (int k = 0; k < N; k++) { if (!side) { g.tri3(bot[k], bot[k + 1], top[k + 1]); g.tri3(bot[k], top[k + 1], top[k]); } else { g.tri3(bot[k], top[k + 1], bot[k + 1]); g.tri3(bot[k], top[k], top[k + 1]); } }
  }
}
void pennantPost(Geo& g) {
  const Color pole{0.30f, 0.31f, 0.34f}, maroon{0.54f, 0.08f, 0.22f};
  g.box({0, 0.1f, 0}, {0.4f, 0.3f, 0.4f}, kBlackPaint, Paint);
  g.cone({0, 0.2f, 0}, {0, 4.6f, 0}, 0.09f, 0.045f, pole, Metal, 10);
  g.beam({-0.05f, 4.45f, 0}, {1.9f, 4.45f, 0}, 0.025f, 0.025f, kGalv, Metal);
  g.beam({-0.05f, 4.45f, 0}, {-1.9f, 4.45f, 0}, 0.025f, 0.025f, kGalv, Metal);
  for (int i = 0; i < 12; i++) {   // 12 swallow-tail pennants, maroon and white, double sided (Sign, u = v = 0.5)
    float side = (i < 6) ? 1.f : -1.f; int j = i % 6; float x = side * (0.22f + 0.3f * j);
    Color c = (j & 1) ? kWhite : maroon;
    for (int f = 0; f < 2; f++) {
      float zf = f ? -0.003f : 0.003f; Vec3 nn{0, 0, f ? -1.f : 1.f};
      Vec3 a{x - 0.1f, 4.45f, zf}, b{x + 0.1f, 4.45f, zf}, t{x, 3.98f, zf};
      if (f) solidTri(g, a, b, t, c, nn); else solidTri(g, a, t, b, c, nn);
    }
  }
}
void camera(Geo& g) {   // enforcement camera on a pole facing the driver
  const Color pole{0.62f, 0.63f, 0.66f};
  g.cone({0, 0, 0}, {0, 5.4f, 0}, 0.11f, 0.07f, pole, Metal, 10);
  g.box({0, 5.45f, 0.18f}, {0.5f, 0.32f, 0.5f}, Color{0.90f, 0.90f, 0.88f}, Paint);
  g.box({0, 5.45f, 0.44f}, {0.2f, 0.18f, 0.06f}, kBlackPaint, Paint);
  g.disc({0, 5.45f, 0.475f}, 0.065f, {0, 0, 1}, Color{0.06f, 0.07f, 0.12f}, Glass, 12);
  g.box({0, 5.72f, 0.18f}, {0.56f, 0.03f, 0.56f}, kBlackPaint, Paint);
}
}  // namespace

bool panelUV(const std::string& name, float& u0, float& v0, float& u1, float& v1, float inset) {
  const AtlasPanel* p = findPanel(name);
  if (!p) return false;
  uvPx(*p, inset, inset, u0, v0); uvPx(*p, float(p->w) - inset, float(p->h) - inset, u1, v1);
  return true;
}

Mesh makeTemplate(const std::string& key) {
  Geo g;
  auto has = [&](const char* pre) { return key.rfind(pre, 0) == 0; };
  if (key == "ped_post") pedPost(g, true);
  else if (key == "ped_plain") pedPost(g, false);
  else if (key == "round_post") roundPost(g);
  else if (key == "yield") yieldPost(g);
  else if (has("speed_")) { if (!findPanel(key)) return Mesh{}; discPost(g, key, 0.7f, 2.35f, kGalv, Metal); }
  else if (has("blade_")) { if (!findPanel(key)) return Mesh{}; bladePost(g, key); }
  else if (key == "arrow_left" || key == "arrow_right") arrowPost(g, key);
  else if (has("gantry_")) gantry(g, num(key, 7) / 10.f);
  else if (key == "shelter") shelter(g);
  else if (key == "signal_r") signal(g, true);
  else if (key == "signal_g") signal(g, false);
  else if (has("gate_closed_")) gate(g, num(key, 12) / 10.f, 0);
  else if (has("gate_open_")) gate(g, num(key, 10) / 10.f, 78);
  else if (key == "booth_L") booth(g, true);
  else if (key == "booth_R") booth(g, false);
  else if (key == "flagpole") flagpole(g);
  else if (key == "pennant") pennantPost(g);
  else if (key == "camera") camera(g);
  else if (key == "stopgo") stopGo(g);
  return std::move(g.m);
}
}  // namespace pearl::signs
