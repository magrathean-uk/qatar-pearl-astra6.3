// Vehicle fleet (see Vehicles.hpp and docs/Vehicles.md). Portable C++23.
#include "Vehicles.hpp"
#include "DrivingLights.hpp"
#include "Motion.hpp"
#include "VehiclesLoft.hpp"
#include "WheelRadius.hpp"
#include "TrafficGlass.metal.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <map>
#include <tuple>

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

static_assert(std::size(kWheelRadius) == kCarStyles);
Spec makeSpec(uint32_t style) {
  Spec s; s.style = style; s.kind = 0; s.wr = wheelRadius(style);
  CarDims d = carDims(style); s.L = d.length; s.W = d.width;
  switch (style % kCarStyles) {
    case 0: s.name = "sedan"; s.kind = 0; s.H = 1.46f; s.axleF = 1.0f; s.wheelbase = 2.82f; s.tyreW = 0.215f; s.clear = 0.15f;
      s.belt = 0.99f; s.lip = 0.72f; s.hoodMid = 0.80f; s.hoodEnd = 0.87f; s.cowl = 0.275f; s.hdr = 0.435f; s.rdr0 = 0.60f; s.rdr1 = 0.79f; s.bPillar = 0.545f; s.cPillar = 0.65f; break;
    case 1: s.name = "lc300"; s.kind = 1; s.H = 1.95f; s.axleF = 0.97f; s.wheelbase = 2.85f; s.tyreW = 0.265f; s.clear = 0.30f;   // tall blunt nose, high belt (measured off the VXR side view)
      s.belt = 1.31f; s.lip = 1.13f; s.hoodMid = 1.23f; s.hoodEnd = 1.27f; s.cowl = 0.318f; s.hdr = 0.478f; s.rdr0 = 0.935f; s.rdr1 = 0.988f; s.bPillar = 0.556f; s.cPillar = 0.742f; break;
    case 2: s.name = "van"; s.kind = 2; s.H = 1.98f; s.axleF = 1.05f; s.wheelbase = 3.2f; s.tyreW = 0.205f; s.clear = 0.22f;
      s.belt = 1.06f; s.lip = 0.74f; s.hoodMid = 0.96f; s.hoodEnd = 1.04f; s.cowl = 0.135f; s.hdr = 0.215f; s.rdr0 = 0.985f; s.rdr1 = 0.998f; s.bPillar = 0.40f; s.cPillar = 0.64f; break;
    case 3: s.name = "compact"; s.kind = 3; s.H = 1.52f; s.axleF = 0.88f; s.wheelbase = 2.6f; s.tyreW = 0.205f; s.clear = 0.17f;
      s.belt = 1.00f; s.lip = 0.72f; s.hoodMid = 0.82f; s.hoodEnd = 0.88f; s.cowl = 0.275f; s.hdr = 0.44f; s.rdr0 = 0.80f; s.rdr1 = 0.955f; s.bPillar = 0.56f; s.cPillar = 0.74f; break;
    case 4: s.name = "fullsuv"; s.kind = 1; s.H = 1.92f; s.axleF = 1.0f; s.wheelbase = 3.0f; s.tyreW = 0.275f; s.clear = 0.28f;
      s.belt = 1.22f; s.lip = 1.02f; s.hoodMid = 1.12f; s.hoodEnd = 1.15f; s.cowl = 0.335f; s.hdr = 0.455f; s.rdr0 = 0.915f; s.rdr1 = 0.98f; s.bPillar = 0.56f; s.cPillar = 0.78f; break;
    case 5: s.name = "hatch"; s.kind = 3; s.H = 1.50f; s.axleF = 0.78f; s.wheelbase = 2.45f; s.tyreW = 0.185f; s.clear = 0.15f;
      s.belt = 0.96f; s.lip = 0.68f; s.hoodMid = 0.77f; s.hoodEnd = 0.84f; s.cowl = 0.265f; s.hdr = 0.425f; s.rdr0 = 0.86f; s.rdr1 = 0.975f; s.bPillar = 0.55f; s.cPillar = 0.75f; break;
    case 6: s.name = "pickup"; s.kind = 4; s.H = 1.85f; s.axleF = 1.0f; s.wheelbase = 3.2f; s.tyreW = 0.255f; s.clear = 0.27f;
      s.belt = 1.20f; s.lip = 1.00f; s.hoodMid = 1.08f; s.hoodEnd = 1.12f; s.cowl = 0.255f; s.hdr = 0.375f; s.rdr0 = 0.555f; s.rdr1 = 0.57f; s.bPillar = 0.47f; s.cPillar = 0.545f; break;
    default: s.name = "luxury"; s.kind = 0; s.H = 1.47f; s.axleF = 1.0f; s.wheelbase = 2.95f; s.tyreW = 0.235f; s.clear = 0.15f;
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
#include "VehiclesBody.inl"
#include "VehiclesTraffic.inl"

// LC300 VXR. Wheel local +x is outboard. The tyre, barrel and swept spoke
// faces rotate together. The four callipers belong to the stationary trim.
Mesh cruiserWheel(const Spec& S) {
  Geo g;
  const float R = S.wr, w = S.tyreW * .5f;
  const Vec3 axle{1, 0, 0};
  const Color rubber{.072f,.074f,.079f}, graphite{.19f,.20f,.22f}, alloy{.57f,.59f,.62f};
  auto polar = [](float x, float r, float a) -> Vec3 { return {x, r * std::cos(a), r * std::sin(a)}; };

  // A continuous carcass, rounded shoulders, three recessed water channels,
  // a moulded sidewall rib and the rolled bead of a 20 inch rim.
  g.lathe({}, axle, {{.252f,-.106f}, {.278f,-.12f}, {.324f,-w}, {.356f,-.124f}, {.38f,-.107f},
    {R-.002f,-.085f}, {R,-.061f}, {R-.007f,-.058f}, {R-.007f,-.051f}, {R,-.048f},
    {R,-.006f}, {R-.007f,-.003f}, {R-.007f,.003f}, {R,.006f},
    {R,.048f}, {R-.007f,.051f}, {R-.007f,.058f}, {R,.061f}, {R-.002f,.085f},
    {.38f,.107f}, {.361f,.122f}, {.339f,.13f}, {.314f,w}, {.291f,.129f},
    {.284f,.13f}, {.28f,.126f}, {.254f,.116f}, {.248f,.098f}}, rubber, Tyre, 40, true, 48);
  for (auto& v : g.m.v) {
    float r=std::hypot(v.p.y,v.p.z);
    if (std::fabs(v.p.x)<.08f && r<R-.004f) v.c=kTyre;
    if (r>.282f && r<.285f) v.c={.105f,.107f,.11f};
  }
  // Offset the shoulder blocks by half a pitch across the tread. Their ends
  // run around the shoulder, where the sipes are visible in three-quarter view.
  for (int i = 0; i < 40; ++i) for (float s : {-1.f, 1.f}) {
    float a = (i + (s > 0 ? .5f : 0.f)) * kPi / 20;
    Vec3 lastA{}, lastB{};
    for (auto [x,r] : {P2{.064f,R+.0005f}, P2{.086f,R-.0005f}, P2{.108f,.382f}, P2{.122f,.365f}}) {
      float angle = a + (x-.064f) * .82f;
      Vec3 p = polar(s*x,r,angle), q = polar(s*x,r,angle+.123f);
      if (lastA.x != 0) {
        if (s > 0) g.quad(lastA,lastB,q,p,{.105f,.107f,.11f},Tyre);
        else g.quad(lastB,lastA,p,q,{.105f,.107f,.11f},Tyre);
      }
      lastA = p; lastB = q;
    }
  }
  g.lathe({}, axle, {{.231f,.095f},{.231f,-.105f},{.256f,-.107f},{.259f,.11f}},
          graphite, Metal, 36, true);
  g.lathe({}, axle, {{.258f,.106f},{.261f,.116f},{.256f,.122f},{.245f,.122f},{.237f,.114f},{.231f,.095f}},
          alloy, Metal, 48);
  g.lathe({}, axle, {{.259f,.118f},{.256f,.123f},{.252f,.123f}}, kChrome, Chrome, 48);
  // Ventilated rotor and centre bell. Keep the void between rim and disc.
  g.lathe({}, axle, {{.078f,-.027f},{.181f,-.027f},{.181f,-.005f},{.173f,0},{.095f,0},{.078f,.011f}},
          {.34f,.335f,.32f}, Metal, 32, true);
  g.lathe({}, axle, {{0,-.09f},{.082f,-.09f},{.085f,.052f},{.073f,.093f},{.058f,.103f},{0,.103f}},
          graphite, Metal, 24);

  // Six pairs of milled, dished spokes. Each blade opens out at the rim.
  // A skewed centre ridge catches a different reflection to the return facet.
  for (int i = 0; i < 6; ++i) {
    float a = i*kPi/3;
    for (float s : {-1.f,1.f}) {
      Vec3 prev[5]{};
      for (auto [r,x,spread] : {Vec3{.061f,.097f,.19f}, Vec3{.115f,.112f,.215f},
                                Vec3{.191f,.121f,.256f}, Vec3{.249f,.113f,.303f}}) {
        float centre = a + s*spread, width = .101f + .055f * std::fabs(r-.15f)/.10f;
        Vec3 row[] = {polar(x-.038f,r,centre-width), polar(x-.006f,r,centre-width),
                      polar(x+.003f,r,centre+.043f*s), polar(x-.011f,r,centre+width),
                      polar(x-.038f,r,centre+width)};
        if (prev[0].x != 0) for (int k=0; k<4; ++k) {
          bool bright = k == (s>0 ? 1 : 2);
          g.quad(prev[k],row[k],row[k+1],prev[k+1],
                 bright ? alloy : (k==1 || k==2 ? kSteel : graphite), bright ? Chrome : Metal);
        }
        std::copy_n(row,5,prev);
      }
    }
    Vec3 nut = polar(.102f,.052f,a);
    g.disc(nut+axle*.002f,.0125f,axle,kBlack,Tyre,10);
    g.tube(nut,nut+axle*.012f,.0085f,kChrome,Chrome,6);
  }
  g.lathe({},axle,{{.035f,.098f},{.035f,.113f},{.031f,.118f},{.027f,.118f}},alloy,Metal,24);
  g.disc({.117f,0,0},.029f,axle,kBlack,Glass,24);
  toyotaMark(g,{{.118f,0,0},{0,0,-1},{0,1,0},axle},0,0,.046f);
  return std::move(g.m);
}

Mesh buildWheelMesh(const Spec& S, bool lod) {
  if (S.style == 1 && !lod) return cruiserWheel(S);
  Geo g; const float R = S.wr, tw = S.tyreW, rimR = R - std::max(0.095f, 0.46f * tw * (S.kind == 1 || S.kind == 4 ? 0.62f : 0.78f));
  int sides = lod ? 10 : 36;
  g.lathe({-tw * 0.5f, 0, 0}, {1, 0, 0}, {{0, 0}, {rimR - 0.01f, 0}, {R - 0.07f, 0.010f}, {R - 0.018f, 0.040f}, {R - 0.003f, 0.085f}, {R, 0.125f}, {R, tw - 0.125f}, {R - 0.003f, tw - 0.085f},
                                         {R - 0.018f, tw - 0.040f}, {R - 0.07f, tw - 0.010f}, {rimR, tw}, {rimR - 0.014f, tw - 0.03f}, {0, tw - 0.03f}}, kTyre, Tyre, sides, true, 40.f);
  if (lod) return std::move(g.m);
  float xo = tw * 0.5f - 0.03f;
  g.lathe({xo + 0.0015f, 0, 0}, {1, 0, 0}, {{0, 0}, {rimR - 0.012f, 0}, {rimR - 0.012f, 0.002f}, {0, 0.002f}}, {0.035f, 0.035f, 0.04f}, Tyre, 28);   // dark dish behind the spokes
  g.lathe({xo, 0, 0}, {1, 0, 0}, {{rimR - 0.004f, 0}, {rimR + 0.004f, 0.0f}, {rimR + 0.004f, 0.026f}, {rimR - 0.012f, 0.030f}, {rimR - 0.014f, 0.0f}}, kChrome, Chrome, 36);   // rim lip
  if (S.kind != 2) { tbWheelFace(g, xo, rimR, S.kind == 1 || S.kind == 4); return std::move(g.m); }   // twin or split spokes (VehiclesTraffic.inl)
  for (int i = 0; i < 5; i++) {   // shuttle van: unchanged five flat spokes and hub cap
    float a = 2 * kPi * (i + 0.5f) / 5, ca = std::cos(a), sa = std::sin(a);
    g.beam({xo + 0.014f, 0.045f * ca, 0.045f * sa}, {xo + 0.010f, (rimR - 0.018f) * ca, (rimR - 0.018f) * sa}, 0.016f, 0.07f, {0.70f, 0.71f, 0.73f}, Metal);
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

#include "VehiclesLC.inl"
#include "VehiclesLCDetails.inl"
#include "VehiclesVan.inl"
#include "VehiclesPanelVan.inl"
#include "VehiclesGlass.inl"
#include "VehiclesPickup.inl"
#include "VehiclesExecutive.inl"
}  // namespace

// ---------------------------------------------------------------- exterior body
namespace {
void bodyParts(const Spec& S, bool lod, Geo& P, Geo& T, Geo& B) {
  const float L = S.L, W = S.W, hw0 = W * 0.5f, z0 = -L * 0.5f, belt = S.belt, c = S.clear, H = S.H;
  Geo& TT = lod ? P : T;
  static const char* kPlates[kCarStyles] = {"416302", "73519", "281064", "10947", "635280", "58213", "90371", "724136"};
  const char* num = kPlates[S.style % kCarStyles];
  if (S.style == 1) { lc300::body(S, lod, P, TT, B, num); return; }
  if (S.kind == 2) { vanBody(S, lod, P, TT, B); return; }   // dedicated shuttle van (VehiclesVan.inl)
  if (S.kind == 4) { pickupBody(S, lod, P, TT, B, num); return; }   // crew-cab pickup (VehiclesPickup.inl)
  if (S.style == 7) { executiveBody(S, lod, P, TT, B, num); return; }   // full-size executive saloon (VehiclesExecutive.inl)
  const bool suv = S.kind == 1, van = S.kind == 2, pick = S.kind == 4, sedan = S.kind == 0, hatch = S.kind == 3;
  const float tCowl = S.cowl * L, tHdr = S.hdr * L, tR0 = S.rdr0 * L, tR1 = S.rdr1 * L, tB = S.bPillar * L, tC = S.cPillar * L;
  const float tEnd = pick ? tR1 : L;
  auto Z = [&](float t) { return z0 + t; };
  Curve hwC = suv ? Curve{{0, .90f}, {0.05f, .95f}, {0.15f, .978f}, {0.35f, .99f}, {0.7f, 1.0f}, {L - 0.7f, 1.0f}, {L - 0.35f, .985f}, {L - 0.12f, .95f}, {L, .88f}}   // broad SUV nose
                  : Curve{{0, .80f}, {0.05f, .89f}, {0.15f, .95f}, {0.35f, .985f}, {0.7f, 1.0f}, {L - 0.7f, 1.0f}, {L - 0.35f, .985f}, {L - 0.12f, .95f}, {L, .88f}};
  Curve ybC{{0, c + .22f}, {0.15f, c + .12f}, {0.5f, c + .02f}, {0.7f, c}, {L - 0.8f, c}, {L - 0.35f, c + .05f}, {L, c + .22f}};
  std::vector<std::pair<float, float>> yk{{0, S.lip - (suv ? .035f : .07f)}, {0.06f, S.lip - (suv ? .008f : .02f)}, {0.20f, S.lip}, {tCowl * 0.55f, S.hoodMid}, {tCowl, S.hoodEnd}, {tCowl + 0.12f, belt - .015f}};
  if (sedan) { yk.push_back({tR1, belt - .02f}); yk.push_back({L - 0.12f, belt - .04f}); yk.push_back({L, belt - .13f}); }
  else if (pick) { yk.push_back({tR1, belt - .02f}); yk.push_back({tR1 + 0.3f, belt - .02f}); }
  else if (suv) { yk.push_back({L - 0.5f, belt - .015f}); yk.push_back({L - 0.06f, belt - .02f}); yk.push_back({L, belt - .04f}); }   // square tailgate shoulder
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
        const bool clad = pick || S.style == 4;
        archFan(P, x, zc, S.wr, Ra * 0.80f, Ra * 0.975f, clipY, Color{0.02f, 0.02f, 0.02f}, Tyre, sx);   // liner edge hides the stepped cut
        archFan(P, x, zc, S.wr, Ra * 0.975f, Ra * 1.06f, c + 0.17f, clad ? kBlack : kWhite, clad ? Tyre : Paint, sx);
        archLip(P, TT, x, sx, zc, S.wr, Ra, c + 0.17f, clad);
        archFan(TT, sx * (hw0 - 0.36f), zc, S.wr, 0, Ra * 0.97f, clipY, {0.015f, 0.015f, 0.015f}, Tyre, -sx);
        archTunnel(TT, sx * (hw0 - 0.36f), sx * (hw0 + 0.001f), zc, S.wr, Ra * 0.968f, clipY, {0.02f, 0.02f, 0.02f});
      }
    }
  }

  // ---- greenhouse
  if (suv) {
    LCShape G{L, hw0, z0, H, tCowl, tHdr, tR0, tR1, tB, tC, lerp(tC, tR0, 0.75f), hwC, ytC, roofC};
    lcGreenhouse(G, lod, P, TT);
  } else {
    auto ts = stationsFor(tR1, true);
    std::vector<Station> st;
    for (float t : ts) {
      float hwB = hw0 * hwC(t) * 0.935f;
      float tap = t <= tHdr ? 0.07f * smooth01((t - tCowl) / std::max(0.05f, tHdr - tCowl)) : (t < tR0 ? 0.07f : 0.07f + (suv ? 0.035f : 0.10f) * smooth01((t - tR0) / std::max(0.05f, tR1 - tR0)));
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
    loft({&P, &TT}, st, fn, false, false);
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
  if (suv) tbSuvFront(P, TT, zF, hw0, yb0, ytop0, hw0 * hwC(0), num);   // traffic fronts: VehiclesTraffic.inl
  else tbCarFront(S, P, TT, zF, hw0, yb0, ytop0, hw0 * hwC(0), num);
  {
    // wiper cowl + wipers
    TT.box({0, ytC(tCowl) + 0.0f, Z(tCowl) - 0.02f}, {W * 0.78f, 0.02f, 0.09f}, kBlack, Tyre);
    // both arms park along the screen base towards the passenger side, blades resting on the glass
    for (float px : {-0.58f, 0.02f}) tbWiper(TT, {px, ytC(tCowl) + 0.012f, Z(tCowl) - 0.03f}, {px + (px < 0 ? 0.66f : 0.50f), ytC(tCowl) + 0.042f, Z(tCowl) + 0.085f}, {0, 1, 0});
  }
  // ---- rear
  if (suv) {
    RearKit k{Z(L), hw0 * hwC(L), ytC(L), ybC(L), c, belt, z0, tR0, tR1, hw0, num};
    suvRear(k, roofC, P, TT, B);
  } else {
    float zR = Z(L), yt = suv || van || hatch || pick ? belt - 0.10f : belt - 0.13f;
    float tlH = sedan ? 0.14f : van ? 0.42f : 0.40f, tlW = sedan ? 0.40f : 0.17f, ty = sedan ? yt - 0.10f : belt - 0.30f, tx = hw0 * (sedan ? 0.62f : 0.74f);
    if (pick) { ty = belt - 0.35f; tlH = 0.26f; }
    for (float sx : {-1.f, 1.f}) {
      tbTailLamp(TT, B, zR, sx, tx, sedan ? ty : ty - 0.015f, tlW, sedan ? tlH : tlH - 0.03f);   // inset unit, LED guide, brake overlay inside the rim
      TT.roundedBox({sx * tx, c + 0.30f, zR + 0.002f}, {0.20f, 0.05f, 0.03f}, 0.012f, {0.55f, 0.05f, 0.05f}, Lamp, 0, 1);   // bumper reflector
      TT.tube({sx * hw0 * 0.55f, c + 0.1f, zR + 0.015f}, {sx * hw0 * 0.55f, c + 0.1f, zR + 0.10f}, 0.035f, {0.45f, 0.46f, 0.48f}, Chrome, 10);   // exhaust tip
    }
    B.roundedBox({0, belt + (sedan ? -0.12f : 0.02f), zR - 0.01f}, {0.5f, 0.025f, 0.03f}, 0.006f, {1.0f, 0.04f, 0.03f}, Lamp, 0, 1);   // high stop lamp
    tbPlate(TT, {0, belt - (sedan ? 0.17f : 0.32f), zR + 0.004f}, 1.f, num);
    P.roundedBox({0, c + 0.12f, zR - 0.05f}, {W * 0.86f, 0.20f, 0.12f}, 0.04f, kBlack, Tyre);   // rear bumper insert
    TT.roundedBox({0, belt - 0.12f, zR + 0.002f}, {0.22f, 0.030f, 0.02f}, 0.008f, kChrome, Chrome, 0, 1);    // tailgate handle
  }
  // ---- doors: shut lines, handles, mirrors, rails
  float tDoorF = suv ? tCowl + 0.03f : tCowl + 0.30f;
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
    if (suv) runningBoard(P, TT, sx, hw0, c + 0.04f, Z(zf + Ra + 0.05f), Z(zr - Ra - 0.05f));
    if (van || pick) {   // roof rails (SUVs: footed rails in lcGreenhouse)
      float tA = tHdr + 0.12f, tZ = std::min(tR0 - 0.2f, tEnd - 0.3f); float hwr = hw0 * hwC(0.5f * (tA + tZ)) * 0.935f * (0.935f - 0.07f) - 0.03f;
      float yr = roofC(0.5f * (tA + tZ)) + 0.012f;
      TT.beam({sx * hwr, yr, Z(tA)}, {sx * hwr, yr, Z(tZ)}, 0.035f, 0.030f, {0.62f, 0.63f, 0.65f}, Metal);
    }
  }
  if (suv) { P.roundedBox({0, roofC(tR0 - 0.3f) + 0.03f, Z(tR0) - 0.22f}, {0.16f, 0.05f, 0.40f}, 0.02f, kWhite, Paint, 0, 1); }   // roof antenna fin
}
}  // namespace

CarParts buildCar(uint32_t style) {
  const Spec& S = spec(style);
  CarParts out;
  for (int pass = 0; pass < 2; pass++) {
    Geo P, T, B; bodyParts(S, pass == 1, P, T, B);
    if (pass == 0) tagTrafficGlass(T.m, S);   // near trim only: analytic cabin behind clear glass (VehiclesGlass.inl)
    tintGlass(P.m, S.belt, S.H); tintGlass(T.m, S.belt, S.H);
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

#include "VehiclesCockpit.inl"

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
  for (uint32_t k = 0; k < 10; k++) f.extra[kDigit + k] = sc.add(buildDigit(k));
  for (uint32_t k = 0; k < 3; k++) f.extra[kGear + k] = sc.add(buildGearLetter(k));
  f.extra[kNeedle] = sc.add(buildNeedle());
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
  const Instance *panelNear = nullptr, *panelFar = nullptr;
  for (const Instance& o : sc.objects) {
    for (uint32_t s = 0; s < kCarStyles; s++) if (o.mesh == f.extra[kParked + s])
      have[{int32_t(std::lround(o.p.x * 20)), int32_t(std::lround(o.p.z * 20)), o.mesh}] = true;
    // The one-off panel body includes its trim and wheels, so it has no stock parked mesh.
    if ((o.farD == delivery::switchDistance || o.nearD == delivery::switchDistance) &&
        delivery::inBay(o.p, o.yaw, o.pitch, o.roll, true)) {
      if (o.nearD == 0 && o.farD == delivery::switchDistance) panelNear = &o;
      if (o.nearD == delivery::switchDistance && o.farD == kStaticFar) panelFar = &o;
    }
  }
  bool panelPlaced = panelNear && panelFar && panelNear->mesh + 1 == panelFar->mesh &&
                     length(panelNear->p - panelFar->p) < .001f;
  if (panelPlaced)
    have[{int32_t(std::lround(panelNear->p.x * 20)), int32_t(std::lround(panelNear->p.z * 20)), f.extra[kParked + 1]}] = true;
  sc.objects.reserve(sc.objects.size() + parked.size() * 3);
  for (const TrafficCar& c : parked) {
    uint32_t s = c.style % kCarStyles; const Pose& p = c.pose;
    Key k{int32_t(std::lround(p.p.x * 20)), int32_t(std::lround(p.p.z * 20)), f.extra[kParked + s]};
    if (have.count(k)) continue;
    have[k] = true;
    if (delivery::matches(c, true)) {
      if (panelPlaced) continue;
      // Add both bands lazily to this scene. No new moving style or fleet slot.
      for (bool lod : {false,true}) {
        uint32_t mesh = sc.add(delivery::model(lod));
        sc.objects.push_back(inst(mesh, p.p, p.yaw, kWhite, lod ? delivery::switchDistance : 0,
                                  lod ? kStaticFar : delivery::switchDistance, p.pitch, p.roll));
      }
      panelPlaced = true;
      continue;
    }
    uint32_t seed = hash32(uint32_t(k.x) * 73856093u ^ uint32_t(k.z) * 19349663u ^ (s + 1) * 83492791u);
    const bool navySaloon = c.id == 20101 && s == 0;
    Color paint = navySaloon ? Color{.097f,.174f,.337f} :
                  delivery::matches(c, false) ? delivery::pearlWhite : paintColour(s, seed);
    Instance body = inst(f.body[s], p.p, p.yaw, paint, 0, kStaticLod, p.pitch, p.roll);
    Instance trim = inst(f.extra[kParked + s], p.p, p.yaw, {1, 1, 1}, 0, kStaticLod, p.pitch, p.roll);
    Instance far = inst(f.extra[kLod + s], p.p, p.yaw, paint, kStaticLod, kStaticFar, p.pitch, p.roll);
    sc.objects.push_back(body); sc.objects.push_back(trim); sc.objects.push_back(far);
    if (!navySaloon && isTaxi(s, seed)) {
      Pose q = p; q.pitch = p.pitch; Vec3 at = carToWorld(q, {0, spec(s).H + 0.0f, 0.15f});
      sc.objects.push_back(inst(f.extra[kTaxiSign], at, p.yaw, {1, 1, 1}, 0, kStaticLod, p.pitch, p.roll));
    }
  }
}

namespace {
// The near models remain the authority when a car switches detail. Store
// the optical centre on the right. The opposite unit mirrors it across x.
struct Lenses { Vec3 head, rear; };
Lenses mounts(const Spec& s) {
  const float half=s.L*.5f, hw=s.W*.5f;
  // tbHeadlamp uses the first projector at 24% of the housing span.
  auto projector=[&](float a,float b,float top,bool tall) -> Vec3 {
    return {lerp(a,b,.24f),top-.5f*(tall ? .105f : .075f)+.004f,-half-.019f};
  };
  switch (s.style) {
    case 1: { // central reflector well and the LED brake strip on the curved end panels
      lc300::End front{half,1,-1}, back{half,1,1};
      return {front(.768f,1.061f,.006f-.0185f),back(.795f,1.079f,-.034f)};
    }
    case 2: return {vanShape(s).nose(.67f,.88f,.013f),{.8625f,.985f,half+.009f}};
    case 4: return {projector(.52f*hw+.085f,.90f*hw-.03f,s.lip-.065f,true),
                    {.5f*(.47f+.88f*hw-.01f),s.belt-.09f,half+.017f}};
    case 6: return {projector(.515f,.835f,1.03f,true),{.91f,1.01f,half+.0195f}};
    case 7: return {projector(.43f,.775f,.672f,false),{.615f,.846f,half+.0195f}};
    default: return {projector(.40f*hw+.045f,.80f*hw-.025f,s.lip-.074f,false),
                     s.kind==0 ? Vec3{.62f*hw,s.belt-.23f,half+.0195f}
                               : Vec3{.74f*hw,s.belt-.315f,half+.0195f}};
  }
}

float bodyRoll(const Pose& p) {
  if (std::fabs(p.roll)<1e-3f) return clampf(-p.steer*p.speed*.0035f,-.04f,.04f);
  return p.roll;
}

void appendLight(Frame& f, Pose p, uint32_t style, bool brake, bool cockpit, float fade, float power) {
  static const auto units=[] {
    std::array<Lenses,kCarStyles> a;
    for (uint32_t i=0;i<kCarStyles;++i) a[i]=mounts(spec(i));
    return a;
  }();
  if (!cockpit) p.roll=bodyRoll(p);
  const auto& l=units[style%kCarStyles];
  auto light=render::driveLight(p,l.head,l.rear,brake,fade,power);
  auto& list=f.drivingLights;
  if (list.count<render::DriveLimit && render::validDriveLight(light)) list.cars[list.count++]=light;
}

// Hold one runner-up. Fade down to zero before the next car displaces
// this one, even in a queue. No dependence on fleet order or camera yaw.
struct Nearby {
  struct Candidate { const TrafficCar* car; float d2; };
  std::array<Candidate,render::DriveLimit+1> nearest{};
  unsigned count=0;
  void consider(const TrafficCar& car,float d2) {
    if (!(d2<88.f*88.f) || !std::isfinite(car.pose.yaw) ||
        !std::isfinite(car.pose.pitch) || !std::isfinite(car.pose.roll)) return;
    auto key=[](const TrafficCar& c,float d) {
      const Pose& p=c.pose;
      return std::tuple{d,c.id,p.p.x,p.p.z,p.p.y,p.yaw,p.pitch,p.roll,c.style,c.braking};
    };
    unsigned i=count;
    while (i && key(car,d2)<key(*nearest[i-1].car,nearest[i-1].d2)) {
      if (i<nearest.size()) nearest[i]=nearest[i-1];
      --i;
    }
    if (i<nearest.size()) nearest[i]={&car,d2};
    if (count<nearest.size()) ++count;
  }
  void append(Frame& f) const {
    const unsigned slots=render::DriveLimit-f.drivingLights.count;
    auto ramp=[](float x) { x=clampf(x,0,1); return x*x*(3-2*x); };
    const float limit=std::min(88.f,g_state.farCull);
    if (limit<=0) return;
    const float cutoff=count>slots ? std::sqrt(nearest[slots].d2) : limit;
    for (unsigned i=0;i<std::min(count,slots);++i) {
      const auto& c=*nearest[i].car;
      float d=std::sqrt(nearest[i].d2);
      float fade=ramp((limit-d)/std::min(34.f,.45f*limit));
      fade*=ramp((cutoff-d)/5.f);
      if (fade>0) appendLight(f,c.pose,c.style,c.braking,false,fade,.78f);
    }
  }
};

// Ground under each rigid wheel centre, NaN where unusable (non-finite, other tier). False when no wheel is usable.
bool wheelGround(const WheelGround& g, const Spec& S, const Pose& p, float h[4]) {
  if (!std::isfinite(p.p.x + p.p.y + p.p.z + p.yaw + p.pitch + p.roll)) return false;
  Pose q = p; q.roll = bodyRoll(p); bool any = false;
  for (int w = 0; w < 4; w++) {
    Vec3 at = carToWorld(q, wheelCentre(S, w));
    float y = g.height(g.ctx, at, p.p.y), gap = at.y - S.wr - y;
    bool ok = std::isfinite(y) && std::fabs(gap) < kWheelTier;
    h[w] = ok ? y : NAN; any |= ok;
  }
  return any;
}
// Traffic pitch carries acceleration only: add the axle ground difference over the wheelbase.
void gradeBody(const Spec& S, Pose& p, const float h[4]) {
  auto axle = [&](int a) { return std::isfinite(h[a]) && std::isfinite(h[a + 1]) ? .5f * (h[a] + h[a + 1]) : std::isfinite(h[a]) ? h[a] : h[a + 1]; };
  float rise = axle(0) - axle(2);
  if (std::isfinite(rise)) p.pitch += clampf(std::atan2(rise, S.wheelbase), -kGradeMax, kGradeMax);
}

void pushCar(std::vector<Instance>& out, const Fleet& f, uint32_t s, const Pose& p, Color paint, bool braking, bool taxi, bool full, float farD,
             const float* seat = nullptr) {
  const Spec& S = spec(s);
  float roll = bodyRoll(p);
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
    Vec3 at = carToWorld(q, wc);
    if (seat && std::isfinite(seat[w])) at.y = clampf(seat[w] + S.wr, at.y - kWheelTravel, at.y + kWheelTravel);
    out.push_back(inst(f.wheels[s], at, yaw, {1, 1, 1}, 0, farD, leftSide ? spin : -spin, 0));
  }
}

// Speed and direction on the centre display, and the needle of the speed dial. Everything follows from the pose, so the
// same pose always gives the same picture. A car that shows 0 km/h shows P.
void pushReadout(std::vector<Instance>& out, const Fleet& f, const Pose& p) {
  const float kph = std::isfinite(p.speed) ? std::min(std::fabs(p.speed) * 3.6f, 999.f) : 0.f;
  const uint32_t shown = uint32_t(std::lround(kph));
  auto put = [&](uint32_t mesh, float x) { out.push_back(inst(f.extra[mesh], carToWorld(p, readoutSlot(x)), p.yaw, {1, 1, 1}, 0, 1e9f, p.pitch, p.roll)); };
  put(kGear + (shown == 0 ? 0 : p.speed < 0 ? 1 : 2), kGearX);
  uint32_t left = shown;
  for (int k = 0; k < 3 && (k == 0 || left > 0); k++) { put(kDigit + left % 10, kUnitsX - kDigitPitch * float(k)); left /= 10; }
  // The needle turns about the dial axis, so it takes the axis tilt as pitch, like the steering wheel.
  out.push_back(inst(f.extra[kNeedle], carToWorld(p, dialCentre(1)), p.yaw, {1, 1, 1}, 0, 1e9f, p.pitch - kDialTilt, p.roll - dialAngle(kph / kDialTop)));
}
}  // namespace

void drawVehicles(Frame& f, const Fleet& fl, const Pose& player, const std::vector<TrafficCar>& traffic, bool cockpit, const WheelGround& ground) {
  f.drivingLights={};
  if (!built(fl)) return;
  const Vec3 cam = f.camera.p;
  const float lod2 = g_state.lodStart * g_state.lodStart, far2 = g_state.farCull * g_state.farCull;
  f.dynamic.reserve(f.dynamic.size() + 8 + traffic.size() * 8);
  const bool hidden = !(std::fabs(player.p.x) < 1e6f && std::fabs(player.p.z) < 1e6f);
  Nearby nearby;
  const WheelGround* g = ground.height ? &ground : nullptr;
  // Keep the key on the emitted part, before culling, sorting, or switching
  // LOD. Wheel bases include axle travel, steering and mirrored spin.
  auto* parts = ground.motionParts;
  if (parts) parts->assign(f.dynamic.size(), 0);
  auto tag = [&](uint32_t vehicle, uint32_t style) {
    if (!parts) return;
    unsigned wheel = 0;
    for (size_t i = parts->size(); i < f.dynamic.size(); ++i) {
      const uint32_t mesh = f.dynamic[i].mesh;
      uint32_t part = 0; // body, trim, brake lights and rigid cabin
      if (mesh == fl.wheels[style]) part = ++wheel;
      else if (mesh == fl.steering) part = 5;
      else if (mesh == fl.extra[kTaxiSign]) part = 6;
      else if (mesh == fl.extra[kLod + style]) part = 7;
      // Keys are transported exactly in a float. Never alias a recycled
      // anonymous car or an ID beyond the exact integer range.
      parts->push_back(vehicle && vehicle < (1u<<21) ? vehicle*8 + part : 0);
    }
  };
  const float reach = g ? std::max(0.f, std::min(g->reach, g_state.lodStart)) : 0.f;
  std::vector<TrafficCar> graded;   // near traffic with its ground pitch; reserved so Nearby pointers stay valid
  if (g) graded.reserve(traffic.size());
  if (!hidden) {
    if (f.night) appendLight(f,player,1,g_state.braking,cockpit,1.f,1.f);
    if (cockpit) {
      // The cabin carries its own lowered hood, so the exterior LC300 is not drawn: no second player in the cockpit.
      f.dynamic.push_back(inst(fl.cabin, player.p, player.yaw, g_state.paint, 0, 1e9f, player.pitch, player.roll));
      float wheelAngle = clampf(player.steer * 11.f, -3.2f, 3.2f);
      f.dynamic.push_back(inst(fl.steering, carToWorld(player, kHub), player.yaw, {1, 1, 1}, 0, 1e9f, player.pitch - kWheelTilt, player.roll + wheelAngle));
      pushReadout(f.dynamic, fl, player);
    } else {
      float h[4], h0 = g ? g->height(g->ctx, player.p, player.p.y) : NAN;
      bool airborne = std::isfinite(h0) && player.p.y - h0 > kWheelAir;
      bool seat = g && !airborne && wheelGround(*g, spec(1), player, h);
      pushCar(f.dynamic, fl, 1, player, g_state.paint, g_state.braking, false, true, 1e9f, seat ? h : nullptr);
    }
    tag(1, 1);
  }
  // Simulated cars have stable IDs. Only anonymous test or preview inputs need position matching.
  auto& T = g_state.tracks;
  float dt = f.time - g_state.lastTime; if (dt < 0 || dt > 2.f) T.clear(); g_state.lastTime = f.time;
  for (auto& t : T) t.used = false;
  for (const TrafficCar& c : traffic) {
    uint32_t s = c.style % kCarStyles;
    uint32_t seed = hash32(c.id * 0x9E3779B9u + s * 977u + 5);
    if (!c.id) {
      float reach = std::max(3.f, std::fabs(c.pose.speed) * std::max(dt, 0.05f) * 1.5f + 2.f);
      int best = -1; float bd = reach * reach;
      for (size_t j = 0; j < T.size(); j++) {
        if (T[j].used || T[j].style != s) continue;
        Vec3 d = T[j].p - c.pose.p; float d2 = d.x * d.x + d.z * d.z; if (d2 < bd) { bd = d2; best = int(j); }
      }
      if (best >= 0) { T[best].p = c.pose.p; T[best].yaw = c.pose.yaw; T[best].used = true; T[best].seen = f.time; seed = T[best].seed; }
      else { seed = hash32(g_state.counter++ * 0x9E3779B9u + s * 977u + 5); T.push_back({c.pose.p, c.pose.yaw, s, seed, f.time, true}); }
    }
    Vec3 d = c.pose.p - cam; float d2 = dot(d, d);
    if (d2 > far2) continue;
    const TrafficCar* car = &c; float h[4]; bool seat = false;
    if (g && d2 < reach * reach && wheelGround(*g, spec(s), c.pose, h)) {
      graded.push_back(c); gradeBody(spec(s), graded.back().pose, h); car = &graded.back(); seat = true;
    }
    if (f.night) nearby.consider(*car,d2);
    pushCar(f.dynamic, fl, s, car->pose, paintColour(s, seed), c.braking, isTaxi(s, seed), d2 < lod2, g_state.farCull + 60.f, seat ? h : nullptr);
    tag(c.id ? c.id+1u : 0u, s);
  }
  if (f.night) nearby.append(f);
  T.erase(std::remove_if(T.begin(), T.end(), [&](const State::Track& t) { return !t.used && f.time - t.seen > 1.0f; }), T.end());
}
}  // namespace pearl::vehicles

namespace pearl {
void buildVehicles(Scene& s, Fleet& f) { vehicles::buildFleet(s, f); }
void buildParked(Scene& s, const Fleet& f, const std::vector<TrafficCar>& p) { vehicles::placeParked(s, f, p); }
}
