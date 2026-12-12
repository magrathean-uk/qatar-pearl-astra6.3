// Vehicle fleet (see Vehicles.hpp and docs/Vehicles.md). Portable C++20.
#include "Vehicles.hpp"
#include "Motion.hpp"
#include "VehiclesLoft.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>

namespace pearl::vehicles {
using namespace veh;
namespace {
constexpr float kPi = 3.14159265358979f;

// ---------------------------------------------------------------- state
struct State {
  bool braking = false;
  Color paint{0.93f, 0.93f, 0.91f};
  float lodStart = 60.f, farCull = 450.f;
  struct Track { Vec3 p; float yaw; uint32_t style, seed; float seen; bool used; };
  std::vector<Track> tracks; uint32_t counter = 0; float lastTime = -1e9f;
} g_state;

uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
float rnd01(uint32_t h) { return float(h & 0xffffff) / float(0x1000000); }

Spec makeSpec(uint32_t style) {
  Spec s; s.style = style; s.kind = 0;
  CarDims d = carDims(style); s.L = d.length; s.W = d.width;
  switch (style % kCarStyles) {
    case 0: s.name = "sedan"; s.kind = 0; s.H = 1.46f; s.axleF = 1.0f; s.wheelbase = 2.82f; s.wr = 0.335f; s.tyreW = 0.215f; s.clear = 0.15f;
      s.belt = 0.99f; s.lip = 0.72f; s.hoodMid = 0.80f; s.hoodEnd = 0.87f; s.cowl = 0.275f; s.hdr = 0.435f; s.rdr0 = 0.60f; s.rdr1 = 0.79f; s.bPillar = 0.545f; s.cPillar = 0.65f; break;
    case 1: s.name = "lc300"; s.kind = 1; s.H = 1.95f; s.axleF = 0.97f; s.wheelbase = 2.85f; s.wr = 0.395f; s.tyreW = 0.265f; s.clear = 0.30f;
      s.belt = 1.20f; s.lip = 1.00f; s.hoodMid = 1.09f; s.hoodEnd = 1.12f; s.cowl = 0.345f; s.hdr = 0.470f; s.rdr0 = 0.925f; s.rdr1 = 0.985f; s.bPillar = 0.575f; s.cPillar = 0.805f; break;
    case 2: s.name = "van"; s.kind = 2; s.H = 1.98f; s.axleF = 1.05f; s.wheelbase = 3.2f; s.wr = 0.34f; s.tyreW = 0.205f; s.clear = 0.22f;
      s.belt = 1.06f; s.lip = 0.74f; s.hoodMid = 0.96f; s.hoodEnd = 1.04f; s.cowl = 0.135f; s.hdr = 0.215f; s.rdr0 = 0.985f; s.rdr1 = 0.998f; s.bPillar = 0.40f; s.cPillar = 0.64f; break;
    case 3: s.name = "compact"; s.kind = 3; s.H = 1.52f; s.axleF = 0.88f; s.wheelbase = 2.6f; s.wr = 0.32f; s.tyreW = 0.205f; s.clear = 0.17f;
      s.belt = 1.00f; s.lip = 0.72f; s.hoodMid = 0.82f; s.hoodEnd = 0.88f; s.cowl = 0.275f; s.hdr = 0.44f; s.rdr0 = 0.80f; s.rdr1 = 0.955f; s.bPillar = 0.56f; s.cPillar = 0.74f; break;
    case 4: s.name = "fullsuv"; s.kind = 1; s.H = 1.92f; s.axleF = 1.0f; s.wheelbase = 3.0f; s.wr = 0.405f; s.tyreW = 0.275f; s.clear = 0.28f;
      s.belt = 1.22f; s.lip = 1.02f; s.hoodMid = 1.12f; s.hoodEnd = 1.15f; s.cowl = 0.335f; s.hdr = 0.455f; s.rdr0 = 0.915f; s.rdr1 = 0.98f; s.bPillar = 0.56f; s.cPillar = 0.78f; break;
    case 5: s.name = "hatch"; s.kind = 3; s.H = 1.50f; s.axleF = 0.78f; s.wheelbase = 2.45f; s.wr = 0.30f; s.tyreW = 0.185f; s.clear = 0.15f;
      s.belt = 0.96f; s.lip = 0.68f; s.hoodMid = 0.77f; s.hoodEnd = 0.84f; s.cowl = 0.265f; s.hdr = 0.425f; s.rdr0 = 0.86f; s.rdr1 = 0.975f; s.bPillar = 0.55f; s.cPillar = 0.75f; break;
    case 6: s.name = "pickup"; s.kind = 4; s.H = 1.85f; s.axleF = 1.0f; s.wheelbase = 3.2f; s.wr = 0.375f; s.tyreW = 0.255f; s.clear = 0.27f;
      s.belt = 1.20f; s.lip = 1.00f; s.hoodMid = 1.08f; s.hoodEnd = 1.12f; s.cowl = 0.255f; s.hdr = 0.375f; s.rdr0 = 0.555f; s.rdr1 = 0.57f; s.bPillar = 0.47f; s.cPillar = 0.545f; break;
    default: s.name = "luxury"; s.kind = 0; s.H = 1.47f; s.axleF = 1.0f; s.wheelbase = 2.95f; s.wr = 0.345f; s.tyreW = 0.235f; s.clear = 0.15f;
      s.belt = 1.01f; s.lip = 0.70f; s.hoodMid = 0.81f; s.hoodEnd = 0.88f; s.cowl = 0.285f; s.hdr = 0.445f; s.rdr0 = 0.61f; s.rdr1 = 0.795f; s.bPillar = 0.55f; s.cPillar = 0.655f; break;
  }
  return s;
}
const std::array<Spec, kCarStyles>& specs() { static const auto t = [] { std::array<Spec, kCarStyles> a; for (uint32_t i = 0; i < kCarStyles; i++) a[i] = makeSpec(i); return a; }(); return t; }

// Colours (sRGB 0-1 vertex values).
const Color kBlack{0.035f, 0.035f, 0.038f}, kGlass{0.05f, 0.065f, 0.08f}, kTyre{0.03f, 0.03f, 0.032f};
const Color kWhite{1, 1, 1}, kChrome{0.86f, 0.87f, 0.88f}, kSteel{0.55f, 0.56f, 0.58f};
const Color kLeather{0.080f, 0.064f, 0.054f}, kSeat{0.100f, 0.080f, 0.068f}, kStitch{0.50f, 0.45f, 0.36f}, kHeadliner{0.60f, 0.57f, 0.51f};
const Color kCarpet{0.085f, 0.078f, 0.070f}, kTrimDark{0.115f, 0.105f, 0.095f};

float lerp(float a, float b, float t) { return a + (b - a) * t; }
float clampf(float v, float a, float b) { return std::max(a, std::min(b, v)); }
}  // namespace

const Spec& spec(uint32_t style) { return specs()[style % kCarStyles]; }
void setPlayerBraking(bool on) { g_state.braking = on; }
void setPlayerPaint(Color c) { g_state.paint = c; }
void setViewerDistances(float a, float b) { g_state.lodStart = a; g_state.farCull = b; }

bool isTaxi(uint32_t style, uint32_t seed) { return style % kCarStyles == 0 && rnd01(hash32(seed * 7919u + 11)) < 0.11f; }

Color paintColour(uint32_t style, uint32_t seed) {
  style %= kCarStyles; uint32_t h = hash32(seed * 2654435761u + style * 40503u + 17), h2 = hash32(h + 99);
  float r = rnd01(h), v = rnd01(h2);   // v: small shade variation
  if (isTaxi(style, seed)) return {0.05f, 0.58f, 0.62f};
  struct Pick { float w; Color c; };
  auto choose = [&](std::initializer_list<Pick> l) { float tot = 0; for (auto& p : l) tot += p.w; float t = r * tot; for (auto& p : l) { if (t < p.w) return p.c; t -= p.w; } return (l.end() - 1)->c; };
  Color white{0.93f - 0.04f * v, 0.93f - 0.04f * v, 0.91f - 0.04f * v}, pearl{0.95f, 0.945f, 0.92f}, silver{0.62f - 0.08f * v, 0.63f - 0.08f * v, 0.65f - 0.08f * v};
  Color grey{0.30f - 0.06f * v, 0.31f - 0.06f * v, 0.33f - 0.06f * v}, black{0.045f, 0.045f, 0.05f}, navy{0.06f, 0.09f + 0.04f * v, 0.20f}, maroon{0.28f, 0.05f, 0.07f};
  Color red{0.62f, 0.07f, 0.07f}, beige{0.66f, 0.58f, 0.46f}, blue{0.12f, 0.24f + 0.1f * v, 0.5f}, bronze{0.33f, 0.26f, 0.20f}, green{0.12f, 0.2f, 0.16f};
  switch (style) {
    case 1: return choose({{50, pearl}, {18, white}, {10, silver}, {8, black}, {7, grey}, {4, beige}, {3, navy}});
    case 4: return choose({{42, white}, {16, pearl}, {14, silver}, {12, black}, {8, grey}, {4, bronze}, {4, navy}});
    case 2: return choose({{80, white}, {10, silver}, {6, grey}, {4, blue}});
    case 6: return choose({{55, white}, {16, silver}, {12, grey}, {8, black}, {5, red}, {4, bronze}});
    case 0: return choose({{32, white}, {22, silver}, {14, grey}, {10, black}, {7, navy}, {5, maroon}, {4, blue}, {3, red}, {3, beige}});
    case 3: return choose({{30, white}, {20, silver}, {14, red}, {12, grey}, {10, blue}, {8, black}, {6, bronze}});
    case 5: return choose({{26, white}, {18, silver}, {16, red}, {12, blue}, {10, grey}, {8, black}, {6, green}, {4, maroon}});
    default: return choose({{34, black}, {28, white}, {18, silver}, {12, grey}, {5, navy}, {3, maroon}});
  }
}

Vec3 wheelCentre(const Spec& S, int w) {
  float zf = -S.L * 0.5f + S.axleF, zr = zf + S.wheelbase;
  float x = S.W * 0.5f - S.tyreW * 0.5f + 0.012f;   // outer tyre face just proud of the body side, as on real SUVs
  return {(w & 1) ? x : -x, S.wr, (w & 2) ? zr : zf};
}
Vec3 carToWorld(const Pose& p, Vec3 v) {
  // Identical to render::rotation(yaw, pitch, roll) in RenderScene.hpp so wheels stay rigid with the body instance.
  Vec3 r = right(p.yaw), f = forward(p.yaw), y{0, 1, 0};
  Vec3 u = y * std::cos(p.pitch) - f * std::sin(p.pitch);
  Vec3 bx = r * std::cos(p.roll) - u * std::sin(p.roll), by = u * std::cos(p.roll) + r * std::sin(p.roll), bz = -f * std::cos(p.pitch) - y * std::sin(p.pitch);
  return p.p + bx * v.x + by * v.y + bz * v.z;
}

// ---------------------------------------------------------------- wheel
namespace {
Mesh buildWheelMesh(const Spec& S, bool lod) {
  Geo g; const float R = S.wr, tw = S.tyreW, rimR = R - std::max(0.095f, 0.46f * tw * (S.kind == 1 || S.kind == 4 ? 0.62f : 0.78f));
  int sides = lod ? 10 : 36;
  g.lathe({-tw * 0.5f, 0, 0}, {1, 0, 0}, {{0, 0}, {rimR - 0.01f, 0}, {R - 0.07f, 0.010f}, {R - 0.018f, 0.040f}, {R - 0.003f, 0.085f}, {R, 0.125f}, {R, tw - 0.125f}, {R - 0.003f, tw - 0.085f},
                                         {R - 0.018f, tw - 0.040f}, {R - 0.07f, tw - 0.010f}, {rimR, tw}, {rimR - 0.014f, tw - 0.03f}, {0, tw - 0.03f}}, kTyre, Tyre, sides, true, 40.f);
  if (lod) return std::move(g.m);
  float xo = tw * 0.5f - 0.03f;
  g.lathe({xo + 0.0015f, 0, 0}, {1, 0, 0}, {{0, 0}, {rimR - 0.012f, 0}, {rimR - 0.012f, 0.002f}, {0, 0.002f}}, {0.035f, 0.035f, 0.04f}, Tyre, 28);   // brake disc / dark dish behind spokes
  g.lathe({xo, 0, 0}, {1, 0, 0}, {{rimR - 0.004f, 0}, {rimR + 0.004f, 0.0f}, {rimR + 0.004f, 0.026f}, {rimR - 0.012f, 0.030f}, {rimR - 0.014f, 0.0f}}, kChrome, Chrome, 36);   // rim lip
  int spokes = S.kind == 1 || S.kind == 4 ? 10 : 5;
  for (int i = 0; i < spokes; i++) {
    float a = 2 * kPi * (i + 0.5f) / spokes, ca = std::cos(a), sa = std::sin(a);
    float width = spokes == 10 ? 0.036f : 0.07f;
    g.beam({xo + 0.014f, 0.045f * ca, 0.045f * sa}, {xo + 0.010f, (rimR - 0.018f) * ca, (rimR - 0.018f) * sa}, 0.016f, width, {0.70f, 0.71f, 0.73f}, Metal);
  }
  g.lathe({xo + 0.004f, 0, 0}, {1, 0, 0}, {{0, 0}, {0.060f, 0}, {0.052f, 0.022f}, {0, 0.026f}}, kSteel, Metal, 16);   // hub cap
  return std::move(g.m);
}

// Flat disc fan on a vertical plane (normal +-x) restricted to y >= clipY. Used for wheel-house back walls and arch trim.
void archFan(Geo& g, float x, float zc, float yc, float r0, float r1, float clipY, Color col, Material mat, float nx) {
  const int N = 24;
  float a0 = r1 > 0 ? std::asin(clampf((clipY - yc) / r1, -1.f, 1.f)) : 0;
  float aStart = a0, aEnd = kPi - a0;
  for (int k = 0; k < N; k++) {
    float t0 = lerp(aStart, aEnd, float(k) / N), t1 = lerp(aStart, aEnd, float(k + 1) / N);
    Vec3 p0{x, yc + r1 * std::sin(t0), zc + r1 * std::cos(t0)}, p1{x, yc + r1 * std::sin(t1), zc + r1 * std::cos(t1)};
    Vec3 q0{x, yc + r0 * std::sin(t0), zc + r0 * std::cos(t0)}, q1{x, yc + r0 * std::sin(t1), zc + r0 * std::cos(t1)};
    if (r0 <= 0) { q0 = q1 = {x, yc, zc}; }
    Vec3 nn{nx, 0, 0};
    uint32_t a = g.vtx(q0, nn, q0.z, q0.y, col, mat), b = g.vtx(p0, nn, p0.z, p0.y, col, mat), c = g.vtx(p1, nn, p1.z, p1.y, col, mat), d = g.vtx(q1, nn, q1.z, q1.y, col, mat);
    Vec3 gn = cross(p0 - q0, p1 - q0) + cross(p1 - q0, q1 - q0);
    bool ok = dot(gn, nn) > 0;
    if (r0 <= 0) { if (ok) g.tri3(a, b, c); else g.tri3(a, c, b); continue; }   // centre fan: one triangle per step
    if (ok) { g.tri3(a, b, c); g.tri3(a, c, d); } else { g.tri3(a, c, b); g.tri3(a, d, c); }
  }
}
void archTunnel(Geo& g, float x0, float x1, float zc, float yc, float r, float clipY, Color col) {
  const int N = 20; float a0 = std::asin(clampf((clipY - yc) / r, -1.f, 1.f));
  for (int k = 0; k < N; k++) {
    float t0 = lerp(a0, kPi - a0, float(k) / N), t1 = lerp(a0, kPi - a0, float(k + 1) / N);
    Vec3 p0{x0, yc + r * std::sin(t0), zc + r * std::cos(t0)}, p1{x0, yc + r * std::sin(t1), zc + r * std::cos(t1)};
    Vec3 q0{x1, p0.y, p0.z}, q1{x1, p1.y, p1.z};
    Vec3 n0 = unit(Vec3{0, -std::sin(t0), -std::cos(t0)}), n1 = unit(Vec3{0, -std::sin(t1), -std::cos(t1)});   // facing the axis
    uint32_t a = g.vtx(p0, n0, 0, 0, col, Tyre), b = g.vtx(q0, n0, 1, 0, col, Tyre), c = g.vtx(q1, n1, 1, 1, col, Tyre), d = g.vtx(p1, n1, 0, 1, col, Tyre);
    Vec3 gn = cross(q0 - p0, q1 - p0); bool ok = dot(gn, n0 + n1) > 0;
    if (ok) { g.tri3(a, b, c); g.tri3(a, c, d); } else { g.tri3(a, c, b); g.tri3(a, d, c); }
  }
}

void plate(Geo& g, Vec3 c, float w, float h, float zdir) {
  // Qatar plate: pale body with a maroon strip along the top. Untextured Sign keeps u,v inside [0,1].
  float s = zdir;   // +1 faces +z (rear), -1 faces -z (front)
  auto Q = [&](float x0, float x1, float y0, float y1, Color col) {
    Vec3 a{c.x + x0, c.y + y0, c.z}, b{c.x + x1, c.y + y0, c.z}, cc{c.x + x1, c.y + y1, c.z}, d{c.x + x0, c.y + y1, c.z};
    if (s > 0) g.quadUV(a, b, cc, d, col, Sign, 0, 1, 1, 0); else g.quadUV(b, a, d, cc, col, Sign, 0, 1, 1, 0);
  };
  Q(-w / 2 - 0.006f, w / 2 + 0.006f, -h / 2 - 0.006f, h / 2 + 0.006f, {0.05f, 0.05f, 0.05f});
  c.z += 0.0015f * s;
  Q(-w / 2, w / 2, -h / 2, h / 2, {0.90f, 0.89f, 0.84f});
  c.z += 0.0015f * s;
  Q(-w / 2, w / 2, h * 0.30f, h / 2, {0.36f, 0.04f, 0.12f});
  for (int i = 0; i < 6; i++) { float x = -w * 0.34f + i * w * 0.136f; Q(x, x + w * 0.065f, -h * 0.38f, h * 0.16f, {0.06f, 0.06f, 0.07f}); }   // characters read as dark glyph blocks
}
}  // namespace

// ---------------------------------------------------------------- exterior body
namespace {
void bodyParts(const Spec& S, bool lod, Geo& P, Geo& T, Geo& B) {
  const float L = S.L, W = S.W, hw0 = W * 0.5f, z0 = -L * 0.5f, belt = S.belt, c = S.clear, H = S.H;
  Geo& TT = lod ? P : T;
  const bool suv = S.kind == 1, van = S.kind == 2, pick = S.kind == 4, sedan = S.kind == 0, hatch = S.kind == 3;
  const float tCowl = S.cowl * L, tHdr = S.hdr * L, tR0 = S.rdr0 * L, tR1 = S.rdr1 * L, tB = S.bPillar * L, tC = S.cPillar * L;
  const float tEnd = pick ? tR1 : L;
  auto Z = [&](float t) { return z0 + t; };
  Curve hwC{{0, .80f}, {0.05f, .89f}, {0.15f, .95f}, {0.35f, .985f}, {0.7f, 1.0f}, {L - 0.7f, 1.0f}, {L - 0.35f, .985f}, {L - 0.12f, .95f}, {L, .88f}};
  Curve ybC{{0, c + .22f}, {0.15f, c + .12f}, {0.5f, c + .02f}, {0.7f, c}, {L - 0.8f, c}, {L - 0.35f, c + .05f}, {L, c + .22f}};
  std::vector<std::pair<float, float>> yk{{0, S.lip - .07f}, {0.06f, S.lip - .02f}, {0.20f, S.lip}, {tCowl * 0.55f, S.hoodMid}, {tCowl, S.hoodEnd}, {tCowl + 0.12f, belt - .015f}};
  if (sedan) { yk.push_back({tR1, belt - .02f}); yk.push_back({L - 0.12f, belt - .04f}); yk.push_back({L, belt - .13f}); }
  else if (pick) { yk.push_back({tR1, belt - .02f}); yk.push_back({tR1 + 0.3f, belt - .02f}); }
  else { yk.push_back({L - 0.5f, belt - .015f}); yk.push_back({L - 0.08f, belt - .03f}); yk.push_back({L, belt - .10f}); }
  Curve ytC; ytC.k = yk;
  Curve roofC{{tCowl, S.hoodEnd - .03f}, {lerp(tCowl, tHdr, 0.5f), lerp(S.hoodEnd, H, 0.5f)}, {tHdr, H - .025f}, {lerp(tHdr, tR0, 0.18f), H - .003f}, {lerp(tHdr, tR0, 0.5f), H}, {tR0, H - .02f},
              {lerp(tR0, tR1, 0.5f), lerp(H, belt, sedan ? 0.62f : 0.5f)}, {tR1, ytC(tR1) - .03f}};

  // ---- stations
  const float zf = S.axleF, zr = S.axleF + S.wheelbase, Ra = S.wr * (suv || pick || S.kind == 1 ? 1.17f : 1.15f);
  auto stationsFor = [&](float tmax, bool greenhouse) {
    std::vector<std::pair<float, bool>> v;
    auto add = [&](float t, bool must) { if (t >= -1e-4f && t <= tmax + 1e-4f) v.push_back({clampf(t, 0.f, tmax), must}); };
    add(0, true); add(tmax, true);
    if (!greenhouse) {
      if (lod) { for (float t : {0.1f, 0.4f}) add(t, false); for (float t : {L - 0.3f}) add(t, false); }
      else { for (float t : {0.015f, 0.05f, 0.12f, 0.25f, 0.45f}) add(t, false); for (float t : {L - 0.5f, L - 0.25f, L - 0.1f, L - 0.03f}) add(t, false); }
      if (!lod) for (float ax : {zf, zr}) for (float t = ax - Ra - 0.08f; t <= ax + Ra + 0.08f; t += 0.045f) add(t, false);
    }
    for (float t : {tCowl, tHdr, tR0, tR1, tB - 0.055f, tB + 0.055f, tC - 0.055f, tC + 0.055f}) add(t, true);
    if (greenhouse) { add(tCowl + 0.5f * (tHdr - tCowl), true); if (suv) { add(tHdr + 0.6f, true); add(tHdr + 1.6f, true); add(tR0 - 0.14f, true); } }
    float step = lod ? 0.9f : 0.42f; for (float t = 0; t < tmax; t += step) add(t, false);
    std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first < b.first; });
    std::vector<float> out;
    for (auto& e : v) {
      if (!out.empty() && e.first - out.back() < 0.006f) { if (e.second) out.back() = e.first; continue; }
      out.push_back(e.first);
    }
    if (greenhouse) { std::vector<float> g; for (float t : out) if (t >= tCowl - 1e-4f && t <= tR1 + 1e-4f) g.push_back(t); out = g; }
    return out;
  };

  // ---- lower body
  {
    auto ts = stationsFor(tEnd, false);
    std::vector<Station> st;
    const int ns = lod ? 2 : 8;
    for (float t : ts) {
      float hw = hw0 * hwC(t), yb = ybC(t), yt = ytC(t);
      float hf = 1.f - smooth01((t - tCowl * 0.8f) / 0.4f); float crease = 0.022f * hf * smooth01(t / 0.25f);
      Station s; s.z = Z(t);
      float ys = std::max(yb + 0.30f, yt - 0.26f);
      s.half.push_back({0, yb}); s.half.push_back({hw * .80f, yb}); s.half.push_back({hw * .95f, yb + .05f}); s.half.push_back({hw, yb + .20f});
      for (int j = 1; j <= ns; j++) s.half.push_back({hw, lerp(yb + .20f, ys, float(j) / ns)});
      s.half.push_back({hw * .992f, yt - .095f}); s.half.push_back({hw * .955f, yt - .03f}); s.half.push_back({hw * .84f, yt + crease});
      s.half.push_back({hw * .5f, yt - .006f * hf}); s.half.push_back({hw * .2f, yt - .002f * hf}); s.half.push_back({0, yt + .003f * hf});
      st.push_back(s);
    }
    const int sideEnd = 3 + ns;   // last side point index; segments 3..sideEnd-1 are side wall
    auto fn = [&](int i, int sg) -> Seg {
      if (sg <= 2) return (sg == 2 && sedan) ? Seg{0, Paint, kWhite} : Seg{0, Tyre, kBlack};
      if (!lod && sg >= 3 && sg < sideEnd + 0) {   // cut wheel openings where the whole quad sits inside the arch circle
        for (float ax : {zf, zr}) {
          float zc = Z(ax); bool in = true;
          for (int a = 0; a < 2 && in; a++) for (int b = 0; b < 2 && in; b++) {
            float zz = st[i + a].z, yy = st[i + a].half[sg + b].y, dz = zz - zc, dy = yy - S.wr; in = dz * dz + dy * dy < Ra * Ra * 0.985f;
          }
          if (in) return Seg{-1};
        }
      }
      return Seg{0, Paint, kWhite};
    };
    loft({&P, &TT}, st, fn, true, true, kWhite, Paint, 0);
    // wheel houses and arch trim
    if (!lod) {
      for (int w = 0; w < 4; w++) {
        Vec3 wc = wheelCentre(S, w); float sx = wc.x > 0 ? 1.f : -1.f, x = sx * (hw0 + 0.004f), zc = wc.z;
        float clipY = c + 0.012f;
        archFan(P, x, zc, S.wr, Ra * 0.80f, Ra * 1.09f, clipY, suv || pick ? kBlack : Color{0.02f, 0.02f, 0.02f}, Tyre, sx);
        archFan(TT, sx * (hw0 - 0.36f), zc, S.wr, 0, Ra * 0.97f, clipY, {0.015f, 0.015f, 0.015f}, Tyre, -sx);
        archTunnel(TT, sx * (hw0 - 0.36f), sx * (hw0 + 0.001f), zc, S.wr, Ra * 0.968f, clipY, {0.02f, 0.02f, 0.02f});
      }
    }
  }

  // ---- greenhouse
  if (!pick || true) {
    auto ts = stationsFor(tR1, true);
    std::vector<Station> st;
    for (float t : ts) {
      float hwB = hw0 * hwC(t) * 0.935f;
      float tap = t <= tHdr ? 0.07f * smooth01((t - tCowl) / std::max(0.05f, tHdr - tCowl)) : (t < tR0 ? 0.07f : 0.07f + 0.10f * smooth01((t - tR0) / std::max(0.05f, tR1 - tR0)));
      float hwG = hwB * (0.935f - tap);
      float yb = ytC(t) - 0.03f, yR = std::max(yb + 0.004f, roofC(t)), hh = yR - yb;
      Station s; s.z = Z(t);
      s.half.push_back({0, yb}); s.half.push_back({hwB, yb}); s.half.push_back({hwB - .012f, yb + std::min(0.6f * hh, std::max(0.04f, belt - yb + 0.02f))});
      s.half.push_back({hwG, yb + 0.9f * hh}); s.half.push_back({hwG - .075f, yR - .012f}); s.half.push_back({hwG * .62f, yR}); s.half.push_back({0, yR + .014f});
      st.push_back(s);
    }
    auto fn = [&](int i, int sg) -> Seg {
      float t = 0.5f * (st[i].z + st[i + 1].z) - z0;
      bool ws = t < tHdr, rw = t > tR0, bp = std::fabs(t - tB) < 0.056f, cp = std::fabs(t - tC) < 0.056f, dp = (suv || van || pick) && t > tR0 - 0.14f;
      switch (sg) {
        case 0: return Seg{-1};
        case 1: return (suv || S.style == 7) ? Seg{1, Chrome, kChrome} : Seg{0, Tyre, kBlack};
        case 2:
          if (ws) return Seg{0, Paint, kWhite};
          if (bp) return Seg{0, Paint, kBlack};
          if (cp) return Seg{0, Paint, sedan ? kBlack : kWhite};
          if (dp || rw) return Seg{0, Paint, kWhite};
          return Seg{1, Glass, kGlass};
        case 3: return Seg{0, Paint, kWhite};
        case 4: if (ws || (rw && !van)) return Seg{1, Glass, kGlass}; return Seg{0, Paint, kWhite};
        default:
          if (ws || (rw && !van)) return Seg{1, Glass, kGlass};
          if (suv && t > tHdr + 0.6f && t < tHdr + 1.6f) return Seg{1, Glass, kGlass};   // sunroof
          return Seg{0, Paint, kWhite};
      }
    };
    if (!(van && false)) loft({&P, &TT}, st, fn, false, false);
    // van: flat rear window panel
    if (van) TT.box({0, H - 0.55f, Z(L) + 0.003f}, {W * 0.72f, 0.62f, 0.01f}, kGlass, Glass);
  }
  if (lod) {   // dark tyres only, nothing else
    for (int w = 0; w < 4; w++) { Vec3 wc = wheelCentre(S, w); float sx = wc.x > 0 ? 1.f : -1.f; P.tube({wc.x - sx * 0.0f - S.tyreW * 0.5f, wc.y, wc.z}, {wc.x + S.tyreW * 0.5f, wc.y, wc.z}, S.wr, kTyre, Tyre, 8); }
    return;
  }

  // ---- pickup bed
  if (pick) {
    float bz0 = Z(tR1) + 0.04f, bz1 = z0 + L, bl = bz1 - bz0, bw = W * 0.96f;
    P.roundedBox({0, belt - 0.42f, bz0 + bl / 2}, {bw, 0.10f, bl}, 0.03f, kBlack, Tyre);   // bed floor and liner
    for (float sx : {-1.f, 1.f}) { P.roundedBox({sx * (bw / 2 - 0.05f), belt - 0.18f, bz0 + bl / 2}, {0.10f, 0.58f, bl}, 0.03f, kWhite, Paint); TT.roundedBox({sx * (bw / 2 - 0.05f), belt + 0.115f, bz0 + bl / 2}, {0.115f, 0.03f, bl + 0.01f}, 0.012f, kBlack, Tyre); }
    P.roundedBox({0, belt - 0.18f, bz0 + 0.04f}, {bw - 0.1f, 0.58f, 0.08f}, 0.03f, kWhite, Paint);
    P.roundedBox({0, belt - 0.22f, bz1 - 0.04f}, {bw, 0.50f, 0.08f}, 0.03f, kWhite, Paint);
    P.roundedBox({0, c + 0.15f, bz1 - 0.1f}, {bw * 0.94f, 0.22f, 0.20f}, 0.05f, kBlack, Tyre);
  }

  // ---- front fascia
  const float yb0 = c + 0.22f, ytop0 = S.lip - 0.07f, zF = Z(0);
  {
    float gx = (suv ? 0.50f : van ? 0.40f : 0.42f) * hw0, gy0 = yb0 + (suv ? 0.16f : 0.12f), gy1 = ytop0 - (suv ? 0.05f : 0.08f);
    if (sedan || hatch) { gy0 = yb0 + 0.10f; gy1 = yb0 + 0.26f; }
    float gym = 0.5f * (gy0 + gy1);
    TT.roundedBox({0, gym, zF + 0.02f}, {2 * gx + 0.06f, gy1 - gy0 + 0.06f, 0.07f}, 0.02f, {0.60f, 0.61f, 0.63f}, Chrome);
    TT.roundedBox({0, gym, zF + 0.015f}, {2 * gx, gy1 - gy0, 0.07f}, 0.012f, {0.02f, 0.02f, 0.02f}, Tyre);
    int slats = suv ? 8 : 4;
    for (int i = 0; i < slats; i++) { float y = lerp(gy0 + 0.035f, gy1 - 0.035f, (i + 0.5f) / slats - 0.5f / slats + (slats > 1 ? float(i) / (slats - 1) * 0 : 0)); y = lerp(gy0 + 0.03f, gy1 - 0.03f, slats > 1 ? float(i) / (slats - 1) : 0.5f);
      TT.roundedBox({0, y, zF - 0.012f}, {2 * gx - 0.03f, suv ? 0.017f : 0.012f, 0.024f}, 0.005f, {0.85f, 0.86f, 0.88f}, Chrome, 0, 1); }
    // headlamps
    float lw = suv ? 0.34f : 0.30f, lh = suv ? 0.15f : 0.12f, lx = gx + 0.04f + lw / 2, ly = ytop0 - lh / 2 - (suv ? 0.03f : 0.05f);
    for (float sx : {-1.f, 1.f}) {
      TT.roundedBox({sx * lx, ly, zF + 0.05f}, {lw, lh, 0.12f}, 0.035f, {0.10f, 0.12f, 0.14f}, Glass, 0, 1);
      TT.roundedBox({sx * lx, ly + lh * 0.18f, zF - 0.012f}, {lw - 0.07f, 0.02f, 0.01f}, 0.004f, {0.80f, 0.86f, 0.95f}, Lamp, 0, 1);
      for (int k = 0; k < 2; k++) TT.disc({sx * (lx + (k ? 0.07f : -0.07f)), ly - lh * 0.12f, zF - 0.006f}, 0.032f, {0, 0, -1}, {0.8f, 0.82f, 0.85f}, Chrome, 14);
      TT.roundedBox({sx * (lx + lw / 2 - 0.04f), ly - lh * 0.38f, zF - 0.008f}, {0.05f, 0.016f, 0.01f}, 0.004f, {0.30f, 0.13f, 0.02f}, Lamp, 0, 1);
      // lower bumper corner vents + fog lamps
      TT.roundedBox({sx * (hw0 * 0.62f), yb0 + 0.07f, zF + 0.03f}, {0.24f, 0.10f, 0.05f}, 0.02f, {0.02f, 0.02f, 0.02f}, Tyre, 0, 1);
      TT.disc({sx * (hw0 * 0.62f), yb0 + 0.07f, zF - 0.002f}, 0.032f, {0, 0, -1}, {0.8f, 0.82f, 0.85f}, Chrome, 12);
    }
    P.roundedBox({0, yb0 + 0.02f, zF + 0.05f}, {W * (suv ? 0.74f : 0.70f), 0.12f, 0.13f}, 0.04f, kBlack, Tyre);   // lower valance
    TT.roundedBox({0, yb0 + 0.015f, zF + 0.0f}, {0.60f, 0.07f, 0.03f}, 0.010f, {0.18f, 0.18f, 0.19f}, Metal);   // skid plate
    plate(TT, {0, yb0 + 0.13f - 0.0f, zF - 0.006f}, 0.52f, 0.11f, -1.f);
    // wiper cowl + wipers
    TT.box({0, ytC(tCowl) + 0.0f, Z(tCowl) - 0.02f}, {W * 0.78f, 0.02f, 0.09f}, kBlack, Tyre);
    for (float sx : {-1.f, 1.f}) TT.beam({sx * 0.15f, ytC(tCowl) + 0.01f, Z(tCowl) - 0.03f}, {sx * 0.66f, ytC(tCowl) + 0.045f, Z(tCowl) + 0.09f}, 0.012f, 0.012f, kBlack, Tyre);
  }
  // ---- rear
  {
    float zR = Z(L), yt = suv || van || hatch || pick ? belt - 0.10f : belt - 0.13f;
    float tlH = sedan ? 0.14f : van ? 0.42f : 0.40f, tlW = sedan ? 0.40f : 0.17f, ty = sedan ? yt - 0.10f : belt - 0.30f, tx = hw0 * (sedan ? 0.62f : 0.74f);
    if (pick) { ty = belt - 0.35f; tlH = 0.26f; }
    for (float sx : {-1.f, 1.f}) {
      TT.roundedBox({sx * tx, ty, zR - 0.02f}, {tlW, tlH, 0.09f}, 0.03f, {0.34f, 0.015f, 0.015f}, Lamp, 0, 1);
      TT.roundedBox({sx * tx, ty + tlH * 0.30f, zR + 0.006f}, {tlW * 0.8f, tlH * 0.14f, 0.012f}, 0.004f, {0.80f, 0.80f, 0.78f}, Chrome, 0, 1);   // reverse lens
      B.roundedBox({sx * tx, ty, zR - 0.02f}, {tlW, tlH, 0.09f}, 0.03f, {1.0f, 0.04f, 0.03f}, Lamp, 0, 1);
      TT.roundedBox({sx * tx, c + 0.12f, zR - 0.01f}, {0.20f, 0.05f, 0.03f}, 0.012f, {0.55f, 0.05f, 0.05f}, Lamp, 0, 1);   // bumper reflector
      TT.tube({sx * hw0 * 0.55f, c + 0.1f, zR + 0.015f}, {sx * hw0 * 0.55f, c + 0.1f, zR + 0.10f}, 0.035f, {0.45f, 0.46f, 0.48f}, Chrome, 10);   // exhaust tip
    }
    B.roundedBox({0, belt + (sedan ? -0.12f : 0.02f), zR - 0.01f}, {0.5f, 0.025f, 0.03f}, 0.006f, {1.0f, 0.04f, 0.03f}, Lamp, 0, 1);   // high stop lamp
    plate(TT, {0, belt - (sedan ? 0.17f : 0.32f), zR + 0.004f}, 0.52f, 0.11f, 1.f);
    P.roundedBox({0, c + 0.12f, zR - 0.05f}, {W * 0.86f, 0.20f, 0.12f}, 0.04f, kBlack, Tyre);   // rear bumper insert
    TT.roundedBox({0, belt - 0.12f, zR + 0.002f}, {0.22f, 0.030f, 0.02f}, 0.008f, kChrome, Chrome, 0, 1);    // tailgate handle
  }
  // ---- doors: shut lines, handles, mirrors, rails
  float tDoorF = tCowl + 0.30f;
  float yLo = c + 0.30f, yHi = belt - 0.02f;
  for (float sx : {-1.f, 1.f}) {
    float xs = sx * (hw0 + 0.003f);
    for (float t : {tDoorF, tB, tC}) if (t < tEnd - 0.2f) TT.box({xs, 0.5f * (yLo + yHi), Z(t)}, {0.004f, yHi - yLo, 0.007f}, {0.02f, 0.02f, 0.02f}, Tyre);
    TT.box({xs, yLo, 0.5f * (Z(tDoorF) + Z(tC))}, {0.004f, 0.007f, tC - tDoorF}, {0.02f, 0.02f, 0.02f}, Tyre);
    for (float t : {tB - 0.30f, tC - 0.30f}) if (t < tEnd - 0.3f) TT.roundedBox({sx * (hw0 + 0.012f), belt - 0.11f, Z(t)}, {0.025f, 0.035f, 0.16f}, 0.012f, kChrome, Chrome, 0, 1);
    // mirror
    float tm = 0.5f * (tCowl + tHdr) + 0.05f;
    P.roundedBox({sx * (hw0 + 0.12f), belt + 0.02f, Z(tm)}, {0.12f, 0.17f, 0.25f}, 0.05f, kWhite, Paint, 0, 2);
    TT.beam({sx * (hw0 - 0.02f), belt - 0.03f, Z(tm) + 0.02f}, {sx * (hw0 + 0.07f), belt + 0.0f, Z(tm) + 0.02f}, 0.04f, 0.04f, kBlack, Tyre);
    TT.box({sx * (hw0 + 0.12f), belt + 0.02f, Z(tm) + 0.126f}, {0.10f, 0.14f, 0.008f}, {0.62f, 0.64f, 0.66f}, Chrome);   // mirror glass
    TT.roundedBox({sx * (hw0 + 0.12f), belt + 0.025f, Z(tm) - 0.128f}, {0.03f, 0.015f, 0.01f}, 0.004f, {0.30f, 0.13f, 0.02f}, Lamp, 0, 1);   // repeater
    if (suv || van || pick) {   // roof rails
      float tA = tHdr + 0.12f, tZ = std::min(tR0 - 0.2f, tEnd - 0.3f); float hwr = hw0 * hwC(0.5f * (tA + tZ)) * 0.935f * (0.935f - 0.07f) - 0.03f;
      float yr = roofC(0.5f * (tA + tZ)) + 0.012f;
      TT.beam({sx * hwr, yr, Z(tA)}, {sx * hwr, yr, Z(tZ)}, 0.035f, 0.030f, {0.62f, 0.63f, 0.65f}, Metal);
    }
  }
  if (suv) { P.roundedBox({0, roofC(tR0 - 0.3f) + 0.03f, Z(tR0) - 0.22f}, {0.16f, 0.05f, 0.40f}, 0.02f, kWhite, Paint, 0, 1); }   // roof antenna fin
  if (S.style == 1 || S.style == 4) {   // rear spoiler lip
    P.roundedBox({0, roofC(tR0) + 0.01f, Z(tR0) - 0.02f}, {hw0 * 1.25f, 0.035f, 0.13f}, 0.015f, kWhite, Paint, 0, 1);
  }
}
}  // namespace

CarParts buildCar(uint32_t style) {
  const Spec& S = spec(style);
  CarParts out;
  for (int pass = 0; pass < 2; pass++) {
    Geo P, T, B; bodyParts(S, pass == 1, P, T, B);
    if (pass == 0) { out.paint = std::move(P.m); out.trim = std::move(T.m); out.brake = std::move(B.m); }
    else out.lod = std::move(P.m);
  }
  out.wheel = buildWheelMesh(S, false);
  Mesh lodWheel; (void)lodWheel;
  {
    Geo g; g.m = out.trim;   // parked: trim plus four static wheels
    for (int w = 0; w < 4; w++) { Vec3 wc = wheelCentre(S, w); g.append(out.wheel, wc, wc.x > 0 ? 0.f : kPi); }
    out.parked = std::move(g.m);
  }
  return out;
}

Mesh buildTaxiSign() {
  Geo g;   // origin on the roof centre line
  g.roundedBox({0, 0.07f, 0}, {0.46f, 0.12f, 0.17f}, 0.035f, {0.92f, 0.92f, 0.88f}, Paint, 0, 2);
  g.roundedBox({0, 0.08f, 0.0f}, {0.40f, 0.075f, 0.175f}, 0.02f, {0.70f, 0.62f, 0.34f}, Lamp, 0, 1);
  g.box({0, 0.005f, 0}, {0.34f, 0.012f, 0.12f}, kBlack, Tyre);
  return std::move(g.m);
}

// ---------------------------------------------------------------- steering wheel
namespace { constexpr float kWheelTilt = 0.436f; const Vec3 kHub{-0.45f, 1.18f, -0.44f}; }
Mesh buildSteeringWheel() {
  Geo g;   // axis +z towards the driver, hub at origin; Instance.pitch tilts it, Instance.roll turns it
  const float R = 0.195f;
  g.torus({0, 0, 0}, {0, 0, 1}, R, 0.0175f, kLeather, Interior, 40, 12);
  for (int i = 0; i < 36; i++) {   // stitching along the rim
    float a = 2 * kPi * i / 36, a2 = a + 0.08f;
    g.beam({(R + 0.0f) * std::cos(a), (R + 0.0f) * std::sin(a), 0.0178f}, {(R + 0.0f) * std::cos(a2), (R + 0.0f) * std::sin(a2), 0.0178f}, 0.004f, 0.002f, kStitch, Cloth);
  }
  g.roundedBox({0, 0, 0}, {0.12f, 0.085f, 0.05f}, 0.02f, kLeather, Interior);   // airbag hub
  for (float s : {-1.f, 1.f}) g.beam({s * 0.05f, -0.01f, 0}, {s * (R - 0.01f), -0.028f, 0}, 0.03f, 0.022f, kLeather, Interior);
  g.beam({0, -0.04f, 0}, {0, -(R - 0.01f), 0}, 0.03f, 0.02f, kLeather, Interior);
  for (float s : {-1.f, 1.f}) { for (int k = 0; k < 3; k++) g.roundedBox({s * (0.10f + 0.022f * k), -0.016f - 0.001f * k, 0.014f}, {0.016f, 0.012f, 0.006f}, 0.003f, {0.12f, 0.12f, 0.13f}, Metal, 0, 1); }   // cruise / audio buttons
  g.disc({0, 0, 0.0255f}, 0.026f, {0, 0, 1}, {0.55f, 0.56f, 0.58f}, Chrome, 16);
  return std::move(g.m);
}

// ---------------------------------------------------------------- cockpit
Mesh buildCockpit() {
  Geo g;
  const Color paint = kWhite;
  // ---- hood and wings, lowered so the hood reads as a narrow reflective strip at the foot of the 54 degree view
  {
    Curve ytC{{0.60f, 1.000f}, {1.2f, 1.003f}, {1.6f, 0.986f}, {1.92f, 0.969f}, {2.05f, 0.936f}, {2.20f, 0.862f}, {2.30f, 0.775f}, {2.40f, 0.700f}};
    Curve hwC{{0.60f, 0.99f}, {1.4f, 0.985f}, {2.0f, 0.94f}, {2.3f, 0.86f}, {2.40f, 0.80f}};
    std::vector<Station> st;
    for (float s : {0.60f, 0.9f, 1.2f, 1.5f, 1.7f, 1.85f, 1.95f, 2.03f, 2.10f, 2.17f, 2.23f, 2.29f, 2.34f, 2.40f}) {
      float y = ytC(s), hw = hwC(s); float hf = smooth01((2.2f - s) / 1.0f);
      Station t; t.z = -s;
      t.half = {{0, y - 0.30f}, {hw * .93f, y - 0.30f}, {hw, y - 0.14f}, {hw * .985f, y - 0.055f}, {hw * .93f, y - 0.012f}, {hw * .84f, y + 0.022f * hf}, {hw * .5f, y - 0.007f * hf}, {hw * .2f, y - 0.003f * hf}, {0, y + 0.003f * hf}};
      st.push_back(t);
    }
    std::reverse(st.begin(), st.end());
    loft({&g}, st, [](int, int s) { return s == 0 ? Seg{0, Tyre, kBlack} : Seg{0, Paint, kWhite}; }, true, false);
    // wiper cowl strip and washer jets below the dash line (hidden behind the dash edge)
    g.box({0, 1.005f, -0.62f}, {1.55f, 0.02f, 0.1f}, kBlack, Tyre);
  }
  // ---- dash (only the top strip falls in the frame)
  {
    Curve yt{{0.80f, 1.280f}, {0.70f, 1.325f}, {0.66f, 1.350f}, {0.60f, 1.372f}, {0.55f, 1.335f}, {0.50f, 1.296f}, {0.42f, 1.22f}, {0.32f, 1.16f}, {0.22f, 1.10f}, {0.14f, 0.98f}, {0.10f, 0.80f}};
    std::vector<Station> st;
    for (float s : {0.80f, 0.74f, 0.70f, 0.66f, 0.63f, 0.60f, 0.575f, 0.55f, 0.52f, 0.50f, 0.46f, 0.42f, 0.32f, 0.22f, 0.14f, 0.10f}) {
      float y = yt(s); Station t; t.z = -s;
      t.half = {{0, 0.70f}, {0.88f, 0.70f}, {0.96f, 0.82f}, {0.98f, y - 0.10f}, {0.955f, y - 0.03f}, {0.80f, y - 0.002f}, {0.4f, y + 0.002f}, {0, y + 0.004f}};
      st.push_back(t);
    }
    std::reverse(st.begin(), st.end());
    loft({&g}, st, [](int, int) { return Seg{0, Interior, kLeather}; }, true, true, kLeather, Interior);
    // stitched seams on the dash top, vent, defroster slot
    auto top = [&](float s) { return yt(s) + 0.0035f; };
    for (float s : {0.600f, 0.575f, 0.550f}) g.beam({-0.88f, top(s), -s}, {0.88f, top(s), -s}, 0.0055f, 0.004f, kStitch, Cloth);
    g.box({0.10f, yt(0.59f) + 0.0010f, -0.615f}, {0.36f, 0.002f, 0.075f}, {0.015f, 0.015f, 0.016f}, Tyre);
    for (int i = 0; i < 8; i++) g.box({0.10f, yt(0.6f) + 0.0020f, -0.585f - i * 0.0095f}, {0.34f, 0.0015f, 0.0035f}, {0.10f, 0.10f, 0.11f}, Metal);
    g.box({-0.20f, yt(0.66f) - 0.003f, -0.66f}, {1.5f, 0.002f, 0.028f}, {0.02f, 0.02f, 0.02f}, Tyre);   // defroster slot
    g.box({0.0f, 1.28f, -0.36f}, {0.40f, 0.20f, 0.04f}, {0.01f, 0.012f, 0.015f}, Glass);                // centre screen on the dash face
    g.box({0.0f, 1.10f, -0.29f}, {0.34f, 0.06f, 0.03f}, kTrimDark, Interior);
    for (int i = 0; i < 5; i++) g.roundedBox({-0.14f + i * 0.07f, 1.08f, -0.272f}, {0.03f, 0.025f, 0.012f}, 0.005f, {0.5f, 0.5f, 0.52f}, Chrome, 0, 1);   // climate controls
    // instrument binnacle behind the wheel
    g.roundedBox({-0.45f, 1.26f, -0.36f}, {0.46f, 0.20f, 0.22f}, 0.05f, kLeather, Interior);
    g.roundedBox({-0.45f, 1.235f, -0.248f}, {0.34f, 0.12f, 0.012f}, 0.01f, {0.02f, 0.03f, 0.04f}, Glass, 0, 1);
    // steering column shroud and stalks
    g.roundedBox({-0.45f, 1.02f, -0.30f}, {0.22f, 0.16f, 0.30f}, 0.04f, kLeather, Interior);
    g.tube({-0.64f, 1.075f, -0.34f}, {-0.50f, 1.085f, -0.36f}, 0.009f, kTrimDark, Interior, 8);
    g.tube({-0.26f, 1.075f, -0.34f}, {-0.40f, 1.085f, -0.36f}, 0.009f, kTrimDark, Interior, 8);
  }
  // ---- pillars, header, roof (open windows: no glass anywhere in the cabin mesh)
  for (float sx : {-1.f, 1.f}) {
    Vec3 b{sx * 0.90f, 1.349f, -0.66f}, t{sx * 0.78f, 1.90f, -0.15f}, o{sx * 0.05f, 0, 0};   // inner edge calibrated to the approved mock (left pillar enters the frame low on the left)
    g.beam(b + o + Vec3{0, 0, -0.02f}, t + o, 0.07f, 0.06f, kTrimDark, Interior);
    g.beam(Vec3{sx * 0.975f, 1.05f, -0.80f}, b + o + Vec3{0, 0, -0.02f}, 0.05f, 0.05f, kTrimDark, Interior);
    g.roundedBox({sx * 0.955f, 0.64f, -1.15f}, {0.07f, 0.56f, 0.9f}, 0.03f, paint, Paint, 0, 1);   // front wing top, level with the hood
  }
  g.pipe({{-0.78f, 1.92f, -0.15f}, {-0.45f, 1.96f, -0.40f}, {0, 1.965f, -0.50f}, {0.45f, 1.96f, -0.40f}, {0.78f, 1.92f, -0.15f}}, 0.028f, kTrimDark, Interior, 8);
  g.roundedBox({-0.02f, 1.94f, -0.40f}, {0.20f, 0.055f, 0.07f}, 0.02f, kTrimDark, Interior, 0, 1);   // interior mirror, tucked above the frame
  {
    Station dummy; (void)dummy;
    // tub: floor, door cards, B/C/D pillars and headliner
    std::vector<float> zs{-0.62f, -0.30f, 0.0f, 0.3f, 0.6f, 0.78f, 1.0f, 1.3f, 1.6f, 1.9f, 1.95f, 2.15f, 2.30f};
    std::vector<Station> st;
    for (float z : zs) {
      Station t; t.z = z;
      t.half = {{0, 0.38f}, {0.82f, 0.38f}, {0.915f, 0.55f}, {0.935f, 0.90f}, {0.93f, 1.19f}, {0.86f, 1.215f}, {0.835f, 1.30f}, {0.80f, 1.905f}, {0.55f, 1.945f}, {0, 1.958f}};
      st.push_back(t);
    }
    auto fn = [&](int i, int sg) -> Seg {
      float zm = 0.5f * (zs[i] + zs[i + 1]);
      if (sg <= 1) return {0, Cloth, kCarpet};
      if (sg <= 5) return {0, Interior, sg == 3 ? kLeather : kTrimDark};
      bool pillar = (zm > 0.6f && zm < 0.78f) || (zm > 1.95f);
      if (sg == 6) return pillar ? Seg{0, Interior, kTrimDark} : Seg{-1};   // window opening: pillars only, no glass anywhere
      if (zm < -0.30f) return Seg{-1};
      return {0, Interior, kHeadliner};
    };
    loft({&g}, st, fn, false, false);
    // rear wall below the glass line, with a tailgate liner and cargo floor
    g.box({0, 0.80f, 2.31f}, {1.7f, 0.86f, 0.03f}, kTrimDark, Interior);
    g.box({0, 0.52f, 1.95f}, {1.7f, 0.04f, 0.7f}, kCarpet, Cloth);
  }
  // ---- seats (driver at the eye x = -0.365, passenger mirrored), rear bench
  for (float sx : {-0.365f, 0.365f}) {
    g.roundedBox({sx, 0.60f, 0.30f}, {0.54f, 0.16f, 0.58f}, 0.05f, kSeat, Interior, 0, 2);
    g.roundedBox({sx, 1.07f, 0.64f}, {0.52f, 0.74f, 0.17f}, 0.06f, kSeat, Interior, 0, 2, 0.16f);
    g.roundedBox({sx, 1.59f, 0.70f}, {0.30f, 0.20f, 0.11f}, 0.05f, kSeat, Interior, 0, 2, 0.16f);
    for (float s : {-1.f, 1.f}) g.roundedBox({sx + s * 0.27f, 0.98f, 0.54f}, {0.06f, 0.52f, 0.14f}, 0.025f, kSeat, Interior, 0, 1, 0.16f);
    g.beam({sx - 0.25f, 1.075f, 0.552f - 0.0f}, {sx + 0.25f, 1.075f, 0.552f}, 0.004f, 0.002f, kStitch, Cloth);
    g.tube({sx, 1.50f, 0.70f}, {sx, 1.64f, 0.68f}, 0.014f, kChrome, Chrome, 8);
  }
  g.roundedBox({0, 0.62f, 1.35f}, {1.62f, 0.16f, 0.58f}, 0.05f, kSeat, Interior, 0, 2);
  g.roundedBox({0, 1.07f, 1.66f}, {1.62f, 0.74f, 0.16f}, 0.06f, kSeat, Interior, 0, 2, 0.12f);
  for (float x : {-0.52f, 0.0f, 0.52f}) g.roundedBox({x, 1.58f, 1.70f}, {0.28f, 0.18f, 0.10f}, 0.05f, kSeat, Interior, 0, 2);
  // ---- centre console, shifter, cup holders, door cards
  g.roundedBox({0, 0.70f, 0.18f}, {0.28f, 0.52f, 1.30f}, 0.05f, kLeather, Interior, 0, 2);
  g.roundedBox({0, 0.97f, 0.45f}, {0.25f, 0.08f, 0.55f}, 0.035f, kSeat, Interior, 0, 2);
  g.roundedBox({0, 0.94f, -0.18f}, {0.22f, 0.04f, 0.30f}, 0.02f, kTrimDark, Interior, 0, 1);
  g.tube({0, 0.96f, -0.18f}, {0, 1.07f, -0.14f}, 0.012f, kTrimDark, Interior, 8); g.sphere({0, 1.085f, -0.135f}, {0.026f, 0.03f, 0.026f}, kLeather, Interior, 12, 8);
  for (float z : {-0.02f, 0.10f}) g.disc({0.0f, 0.945f, z}, 0.032f, {0, 1, 0}, {0.01f, 0.01f, 0.012f}, Tyre, 12);
  for (float sx : {-1.f, 1.f}) {
    g.roundedBox({sx * 0.87f, 1.02f, 0.05f}, {0.12f, 0.08f, 0.52f}, 0.03f, kSeat, Interior, 0, 2);                     // armrests
    g.box({sx * 0.915f, 0.78f, 0.28f}, {0.02f, 0.012f, 0.70f}, kStitch, Cloth);                                        // door card stitch
    g.roundedBox({sx * 0.90f, 1.12f, -0.05f}, {0.06f, 0.05f, 0.20f}, 0.015f, kTrimDark, Interior, 0, 1);               // window switches
    g.roundedBox({sx * 0.915f, 0.62f, 0.05f}, {0.03f, 0.10f, 0.42f}, 0.02f, kTrimDark, Interior, 0, 1);               // door pocket
    g.roundedBox({sx * 0.905f, 1.12f, 1.35f}, {0.06f, 0.05f, 0.5f}, 0.015f, kSeat, Interior, 0, 1);                    // rear armrest line
    // door mirrors seen through the open windows
    g.roundedBox({sx * 1.07f, 1.26f, -0.60f}, {0.12f, 0.17f, 0.25f}, 0.05f, paint, Paint, 0, 2);
    g.beam({sx * 0.93f, 1.22f, -0.58f}, {sx * 1.03f, 1.25f, -0.58f}, 0.045f, 0.045f, kBlack, Tyre);
    g.box({sx * 1.07f, 1.26f, -0.468f}, {0.10f, 0.14f, 0.008f}, {0.62f, 0.64f, 0.66f}, Chrome);
    g.roundedBox({sx * 0.93f, 1.12f, 0.69f}, {0.05f, 0.62f, 0.06f}, 0.02f, kTrimDark, Interior, 0, 1);               // B pillar trim
  }
  // ---- roof lining details: grab handles and sunroof surround
  for (float sx : {-0.78f, 0.78f}) g.beam({sx, 1.86f, 0.3f}, {sx, 1.86f, 0.55f}, 0.03f, 0.03f, kTrimDark, Interior);
  g.beam({-0.4f, 1.945f, 0.2f}, {0.4f, 1.945f, 0.2f}, 0.1f, 0.02f, kTrimDark, Interior);
  return std::move(g.m);
}

// ---------------------------------------------------------------- scene API
void buildFleet(Scene& sc, Fleet& f) {
  f = Fleet{};
  f.extra.assign(kExtraCount, 0);
  for (uint32_t s = 0; s < kCarStyles; s++) {
    CarParts p = buildCar(s);
    f.body[s] = sc.add(std::move(p.paint));
    f.wheels[s] = sc.add(std::move(p.wheel));
    f.extra[kTrim + s] = sc.add(std::move(p.trim));
    f.extra[kBrake + s] = sc.add(std::move(p.brake));
    f.extra[kParked + s] = sc.add(std::move(p.parked));
    f.extra[kLod + s] = sc.add(std::move(p.lod));
  }
  f.cabin = sc.add(buildCockpit());
  f.steering = sc.add(buildSteeringWheel());
  f.extra[kTaxiSign] = sc.add(buildTaxiSign());
}

namespace {
bool built(const Fleet& f) { return f.extra.size() >= kExtraCount; }
constexpr float kStaticLod = 110.f, kStaticFar = 420.f;

Instance inst(uint32_t mesh, Vec3 p, float yaw, Color tint, float nearD, float farD, float pitch = 0, float roll = 0) {
  Instance i; i.mesh = mesh; i.p = p; i.yaw = yaw; i.tint = tint; i.nearD = nearD; i.farD = farD; i.pitch = pitch; i.roll = roll; return i;
}
}  // namespace

void placeParked(Scene& sc, const Fleet& f, const std::vector<TrafficCar>& parked) {
  if (!built(f)) return;
  // Exactly once per car: skip a car whose full-detail instance already sits in the scene (a second call adds nothing).
  struct Key { int32_t x, z; uint32_t mesh; bool operator<(const Key& o) const { return std::tie(mesh, x, z) < std::tie(o.mesh, o.x, o.z); } };
  std::map<Key, bool> have;
  for (const Instance& o : sc.objects) for (uint32_t s = 0; s < kCarStyles; s++) if (o.mesh == f.extra[kParked + s]) have[{int32_t(std::lround(o.p.x * 20)), int32_t(std::lround(o.p.z * 20)), o.mesh}] = true;
  sc.objects.reserve(sc.objects.size() + parked.size() * 3);
  for (const TrafficCar& c : parked) {
    uint32_t s = c.style % kCarStyles; const Pose& p = c.pose;
    Key k{int32_t(std::lround(p.p.x * 20)), int32_t(std::lround(p.p.z * 20)), f.extra[kParked + s]};
    if (have.count(k)) continue;
    have[k] = true;
    uint32_t seed = hash32(uint32_t(k.x) * 73856093u ^ uint32_t(k.z) * 19349663u ^ (s + 1) * 83492791u);
    Color paint = paintColour(s, seed);
    Instance body = inst(f.body[s], p.p, p.yaw, paint, 0, kStaticLod, p.pitch, p.roll);
    Instance trim = inst(f.extra[kParked + s], p.p, p.yaw, {1, 1, 1}, 0, kStaticLod, p.pitch, p.roll);
    Instance far = inst(f.extra[kLod + s], p.p, p.yaw, paint, kStaticLod, kStaticFar, p.pitch, p.roll);
    sc.objects.push_back(body); sc.objects.push_back(trim); sc.objects.push_back(far);
    if (isTaxi(s, seed)) {
      Pose q = p; q.pitch = p.pitch; Vec3 at = carToWorld(q, {0, spec(s).H + 0.0f, 0.15f});
      sc.objects.push_back(inst(f.extra[kTaxiSign], at, p.yaw, {1, 1, 1}, 0, kStaticLod, p.pitch, p.roll));
    }
  }
}

namespace {
void pushCar(std::vector<Instance>& out, const Fleet& f, uint32_t s, const Pose& p, Color paint, bool braking, bool taxi, bool full, float farD) {
  const Spec& S = spec(s);
  float roll = p.roll;
  if (std::fabs(roll) < 1e-3f) roll = clampf(-p.steer * p.speed * 0.0035f, -0.04f, 0.04f);   // body lean when the pose carries none
  if (!full) { out.push_back(inst(f.extra[kLod + s], p.p, p.yaw, paint, 0, farD, p.pitch, roll)); return; }
  out.push_back(inst(f.body[s], p.p, p.yaw, paint, 0, farD, p.pitch, roll));
  out.push_back(inst(f.extra[kTrim + s], p.p, p.yaw, {1, 1, 1}, 0, farD, p.pitch, roll));
  if (braking) out.push_back(inst(f.extra[kBrake + s], p.p, p.yaw, {1, 1, 1}, 0, farD, p.pitch, roll));
  if (taxi) { Pose q = p; q.roll = roll; out.push_back(inst(f.extra[kTaxiSign], carToWorld(q, {0, S.H, 0.15f}), p.yaw, {1, 1, 1}, 0, farD, p.pitch, roll)); }
  Pose q = p; q.roll = roll;
  for (int w = 0; w < 4; w++) {
    Vec3 wc = wheelCentre(S, w); bool leftSide = wc.x < 0, frontAxle = w < 2;
    float yaw = p.yaw + (frontAxle ? p.steer : 0.f) + (leftSide ? kPi : 0.f);
    float spin = std::fmod(p.spin, 2 * kPi);
    out.push_back(inst(f.wheels[s], carToWorld(q, wc), yaw, {1, 1, 1}, 0, farD, leftSide ? spin : -spin, 0));
  }
}
}  // namespace

void drawFleet(Frame& f, const Fleet& fl, const Pose& player, const std::vector<TrafficCar>& traffic, bool cockpit) {
  if (!built(fl)) return;
  const Vec3 cam = f.camera.p;
  const float lod2 = g_state.lodStart * g_state.lodStart, far2 = g_state.farCull * g_state.farCull;
  f.dynamic.reserve(f.dynamic.size() + 8 + traffic.size() * 8);
  const bool hidden = !(std::fabs(player.p.x) < 1e6f && std::fabs(player.p.z) < 1e6f);
  if (!hidden) {
    if (cockpit) {
      // The cabin carries its own lowered hood, so the exterior LC300 is not drawn: no second player in the cockpit.
      f.dynamic.push_back(inst(fl.cabin, player.p, player.yaw, g_state.paint, 0, 1e9f, player.pitch, player.roll));
      float wheelAngle = clampf(player.steer * 11.f, -3.2f, 3.2f);
      f.dynamic.push_back(inst(fl.steering, carToWorld(player, kHub), player.yaw, {1, 1, 1}, 0, 1e9f, player.pitch - kWheelTilt, player.roll + wheelAngle));
    } else {
      pushCar(f.dynamic, fl, 1, player, g_state.paint, g_state.braking, false, true, 1e9f);
    }
  }
  // Traffic identity: the contract gives no ids, so match cars to the previous frame by style and proximity to keep paint stable.
  auto& T = g_state.tracks;
  float dt = f.time - g_state.lastTime; if (dt < 0 || dt > 2.f) T.clear(); g_state.lastTime = f.time;
  for (auto& t : T) t.used = false;
  for (const TrafficCar& c : traffic) {
    uint32_t s = c.style % kCarStyles; float reach = std::max(3.f, std::fabs(c.pose.speed) * std::max(dt, 0.05f) * 1.5f + 2.f);
    int best = -1; float bd = reach * reach;
    for (size_t j = 0; j < T.size(); j++) {
      if (T[j].used || T[j].style != s) continue;
      Vec3 d = T[j].p - c.pose.p; float d2 = d.x * d.x + d.z * d.z; if (d2 < bd) { bd = d2; best = int(j); }
    }
    uint32_t seed;
    if (best >= 0) { T[best].p = c.pose.p; T[best].yaw = c.pose.yaw; T[best].used = true; T[best].seen = f.time; seed = T[best].seed; }
    else { seed = hash32(g_state.counter++ * 0x9E3779B9u + s * 977u + 5); T.push_back({c.pose.p, c.pose.yaw, s, seed, f.time, true}); }
    Vec3 d = c.pose.p - cam; float d2 = dot(d, d);
    if (d2 > far2) continue;
    pushCar(f.dynamic, fl, s, c.pose, paintColour(s, seed), c.braking, isTaxi(s, seed), d2 < lod2, g_state.farCull + 60.f);
  }
  T.erase(std::remove_if(T.begin(), T.end(), [&](const State::Track& t) { return !t.used && f.time - t.seen > 1.0f; }), T.end());
}
}  // namespace pearl::vehicles

namespace pearl {
void buildVehicles(Scene& s, Fleet& f) { vehicles::buildFleet(s, f); }
void buildParked(Scene& s, const Fleet& f, const std::vector<TrafficCar>& p) { vehicles::placeParked(s, f, p); }
void drawVehicles(Frame& fr, const Fleet& fl, const Pose& pl, const std::vector<TrafficCar>& t, bool cockpit) { vehicles::drawFleet(fr, fl, pl, t, cockpit); }
}
