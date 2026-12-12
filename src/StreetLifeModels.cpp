// StreetLife mesh templates: articulated pedestrians in Qatar day wear, motor yachts, speedboats, launches and
// street furniture. Portable C++20, Geo.hpp only.
#include "StreetLifeKit.hpp"
#include "MarinaFleet.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace pearl::streetlife::kit {
namespace {
Color C(float r, float g, float b) { return {r, g, b}; }
struct Outfit { Color top, bottom, sleeve, skin, shoe, head; bool robe, headcloth, coverall; };
Outfit outfit(int o) {
  switch (o) {
    case 0: return {C(.94f, .94f, .92f), C(.94f, .94f, .92f), C(.94f, .94f, .92f), C(.62f, .44f, .32f), C(.36f, .24f, .16f), C(.96f, .96f, .95f), true, true, false};
    case 1: return {C(.88f, .84f, .76f), C(.88f, .84f, .76f), C(.88f, .84f, .76f), C(.55f, .38f, .27f), C(.22f, .16f, .12f), C(.95f, .95f, .94f), true, true, false};
    case 2: return {C(.05f, .05f, .06f), C(.05f, .05f, .06f), C(.05f, .05f, .06f), C(.66f, .48f, .37f), C(.08f, .08f, .08f), C(.05f, .05f, .06f), true, false, false};
    case 3: return {C(.95f, .95f, .95f), C(.16f, .17f, .2f), C(.95f, .95f, .95f), C(.36f, .24f, .17f), C(.92f, .92f, .9f), C(.07f, .06f, .05f), false, false, false};
    case 4: return {C(.12f, .17f, .3f), C(.3f, .4f, .55f), C(.12f, .17f, .3f), C(.7f, .52f, .4f), C(.3f, .2f, .14f), C(.12f, .09f, .07f), false, false, false};
    default: return {C(.13f, .3f, .62f), C(.13f, .3f, .62f), C(.13f, .3f, .62f), C(.45f, .3f, .2f), C(.15f, .13f, .12f), C(.93f, .93f, .9f), false, false, true};
  }
}
// elliptical lathe: build round, squash depth
void ell(Geo& g, Vec3 base, const std::vector<GeoPt>& prof, Color c, Material m, float depth, int sides = 12) {
  auto mk = g.mark();
  g.lathe({0, 0, 0}, {0, 1, 0}, prof, c, m, sides, false, 50);
  g.transform(mk, base, 0, 0, 0, {1, 1, depth});
}
void head(Geo& g, const Outfit& o, float y) {
  g.sphere({0, y + 0.115f, 0.005f}, {0.088f, 0.115f, 0.1f}, o.skin, Cloth, 12, 8);
  g.box({0, y + 0.10f, -0.098f}, {0.022f, 0.04f, 0.03f}, o.skin, Cloth);                      // nose
  if (o.headcloth) {                                                                         // ghutra and agal
    g.dome({0, y + 0.13f, 0.01f}, {0.104f, 0.115f, 0.112f}, o.head, Cloth, 12, 4);
    ell(g, {0, y - 0.17f, 0.035f}, {{0.19f, 0}, {0.16f, 0.1f}, {0.115f, 0.22f}, {0.104f, 0.30f}}, o.head, Cloth, 0.9f, 12);
    g.torus({0, y + 0.205f, 0.01f}, {0, 1, 0}, 0.092f, 0.011f, C(.05f, .05f, .05f), Cloth, 14, 5);
  } else if (!o.robe) {
    g.dome({0, y + 0.135f, 0.012f}, {0.094f, 0.1f, 0.106f}, o.head, Cloth, 12, 4);            // hair or cap
    if (o.coverall) g.box({0, y + 0.2f, -0.09f}, {0.16f, 0.015f, 0.09f}, o.head, Cloth);       // cap peak
  } else {                                                                                   // shayla
    g.dome({0, y + 0.125f, 0.012f}, {0.102f, 0.118f, 0.11f}, o.head, Cloth, 12, 4);
    ell(g, {0, y - 0.12f, 0.03f}, {{0.17f, 0}, {0.14f, 0.1f}, {0.105f, 0.24f}}, o.head, Cloth, 0.9f, 12);
  }
}
void torso(Geo& g, const Outfit& o) {
  float neck = kShoulderY + 0.05f;
  if (o.robe) {
    float hem = -(kThigh + kShin + kAnkle) + 0.10f;
    ell(g, {0, hem, 0}, {{0.29f, 0}, {0.245f, 0.25f}, {0.195f, 0.62f}, {0.17f, 0.8f}, {0.19f, 1.05f}, {0.215f, 1.25f},
                         {0.2f, 1.33f}, {0.12f, 1.38f}, {0.06f, neck - hem + 0.02f}}, o.top, Cloth, 0.86f, 14);
    if (!o.headcloth) g.box({0, 0.1f, -0.02f}, {0.005f, 0.6f, 0.005f}, o.top * 0.8f, Cloth);
  } else {
    ell(g, {0, -0.10f, 0}, {{0.165f, 0}, {0.175f, 0.12f}, {0.16f, 0.2f}}, o.bottom, Cloth, 0.72f, 12);
    ell(g, {0, 0.08f, 0}, {{0.165f, 0}, {0.155f, 0.18f}, {0.18f, 0.34f}, {0.205f, 0.43f}, {0.17f, 0.48f}, {0.07f, 0.5f}},
        o.top, Cloth, 0.62f, 14);
    g.box({0, 0.095f, 0}, {0.30f, 0.025f, 0.2f}, o.coverall ? o.top * 0.7f : C(.1f, .08f, .06f), Cloth);   // belt
  }
  g.tube({0, neck - 0.07f, 0.005f}, {0, neck + 0.04f, 0.005f}, 0.048f, o.robe && !o.headcloth ? o.top : o.skin, Cloth, 10);
  head(g, o, neck + 0.02f);
}
void thigh(Geo& g, const Outfit& o) { g.cone({0, 0.02f, 0}, {0, -kThigh - 0.01f, 0}, 0.085f, 0.06f, o.bottom, Cloth, 10); }
void shin(Geo& g, const Outfit& o) {
  if (o.robe) { g.cone({0, -kShin + 0.16f, 0}, {0, -kShin + 0.01f, 0}, 0.047f, 0.042f, o.headcloth ? o.top : o.skin, Cloth, 8); return; }  // only the ankle shows under the hem
  g.cone({0, 0.01f, 0}, {0, -kShin + 0.01f, 0}, 0.058f, 0.042f, o.bottom, Cloth, 10);
}
void foot(Geo& g, const Outfit& o) {
  g.roundedBox({0, -kAnkle * 0.55f, -0.045f}, {0.095f, kAnkle * 1.05f, 0.255f}, 0.03f, o.shoe, Cloth, 0, 1);
  g.sphere({0, -0.01f, 0}, {0.04f, 0.045f, 0.045f}, o.robe ? o.skin : o.bottom, Cloth, 8, 5);
}
void upper(Geo& g, const Outfit& o) {
  g.sphere({0, -0.01f, 0}, {0.06f, 0.06f, 0.06f}, o.sleeve, Cloth, 8, 5);
  bool shortSleeve = !o.robe && !o.coverall;
  if (shortSleeve) { g.cone({0, 0, 0}, {0, -0.15f, 0}, 0.058f, 0.05f, o.sleeve, Cloth, 10); g.cone({0, -0.15f, 0}, {0, -kUpper, 0}, 0.04f, 0.036f, o.skin, Cloth, 8); }
  else g.cone({0, 0, 0}, {0, -kUpper, 0}, o.robe ? 0.062f : 0.05f, o.robe ? 0.052f : 0.042f, o.sleeve, Cloth, 10);
}
void fore(Geo& g, const Outfit& o) {
  bool longSleeve = o.robe || o.coverall;
  g.cone({0, 0.01f, 0}, {0, -kFore + 0.02f, 0}, longSleeve ? (o.robe ? 0.05f : 0.04f) : 0.036f, longSleeve ? 0.042f : 0.03f, longSleeve ? o.sleeve : o.skin, Cloth, 8);
  g.roundedBox({0, -kFore - 0.035f, -0.005f}, {0.035f, 0.1f, 0.075f}, 0.016f, o.skin, Cloth, 0, 1);
}
}  // namespace

bool robed(int o) { return outfit(o).robe; }

Mesh personPart(int oi, Part p) {
  Outfit o = outfit(oi);
  Geo g;
  switch (p) {
    case Torso: torso(g, o); break;
    case Thigh: thigh(g, o); break;
    case Shin: shin(g, o); break;
    case Foot: foot(g, o); break;
    case UpperArm: upper(g, o); break;
    case Forearm: fore(g, o); break;
    default: {  // far LOD: mid-stride figure from the same parts, coarse
      float drop = kThigh + kShin + kAnkle;
      auto put = [&](auto fn, Vec3 at, float pitch) { Geo q; fn(q, o); g.append(q.m, at, 0, {1, 1, 1}, {1, 1, 1}, pitch, 0); };
      Geo t; torso(t, o); g.append(t.m, {0, drop, 0});
      for (int s = -1; s <= 1; s += 2) {
        float a = 0.22f * s;
        Vec3 hip{s * kHipX, drop, 0};
        Vec3 knee = hip + Vec3{0, -kThigh * std::cos(a), -kThigh * std::sin(a)};
        Vec3 ank = knee + Vec3{0, -kShin * std::cos(a), -kShin * std::sin(a)};
        if (!o.robe) put(thigh, hip, a);
        put(shin, knee, a); put(foot, ank, 0);
        Vec3 sh{s * kShoulderX, drop + kShoulderY, 0};
        put(upper, sh, -a * 0.8f);
        put(fore, sh + Vec3{0, -kUpper * std::cos(a * .8f), kUpper * std::sin(a * .8f)}, -a * 0.8f + 0.25f);
      }
    }
  }
  return std::move(g.m);
}

// ---------------------------------------------------------------- boats
BoatDim boatDim(int t) {  // the representative design of each class (src/MarinaFleet.hpp)
  const fleet::Design& d = fleet::design(fleet::first(std::clamp(t, 0, kBoatTypes - 1)));
  return {d.len, d.beam};
}
namespace {
struct HullSpec { float L, B, D, draft, sheer, bowRake; int st; };
void quadSafe(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color col, Material mat) {
  float A1 = length(cross(b - a, c - a)), A2 = length(cross(c - a, d - a));
  if (A1 > 1e-5f && A2 > 1e-5f) { g.quad(a, b, c, d, col, mat); return; }
  if (A1 > 1e-5f) g.tri(a, b, c, col, mat);
  if (A2 > 1e-5f) g.tri(a, c, d, col, mat);
}
float halfBreadth(const HullSpec& h, float t) {  // t 0 stern .. 1 bow
  float b = t < 0.42f ? 0.94f + 0.06f * std::sin(t / 0.42f * PI * 0.5f) : std::pow(std::max(0.f, 1 - std::pow((t - 0.42f) / 0.58f, 2.1f)), 0.62f);
  return std::max(0.015f, 0.5f * h.B * b);
}
// Hull from hard-chined strips: keel, deadrise, chine, waterline, boot stripe top, knuckle, gunwale.
void hull(Geo& g, const HullSpec& h, Color topside, Color stripe, Color bottom, Color deckC, Material deckM, bool teakDeck) {
  const int N = h.st;
  const int K = 7;
  std::vector<std::vector<Vec3>> sec(N + 1, std::vector<Vec3>(K));
  for (int i = 0; i <= N; i++) {
    float t = float(i) / N, z = h.L * (0.5f - t);
    float b = halfBreadth(h, t), ys = h.D + h.sheer * std::pow(t, 2.4f);
    float yk = -h.draft * (t < 0.7f ? 1.f : std::max(0.f, 1 - (t - 0.7f) / 0.3f)) + (t > 0.7f ? (t - 0.7f) / 0.3f * ys * 0.35f : 0.f);
    float zb = z - (t > 0.85f ? (t - 0.85f) / 0.15f * h.bowRake * (ys - yk) * 0.3f : 0.f);
    float yc = std::min(-0.04f, yk * 0.2f);
    sec[i][0] = {0, yk, zb};
    sec[i][1] = {0.5f * b, yk + (yc - yk) * 0.55f, zb};
    sec[i][2] = {0.9f * b, yc, zb};
    sec[i][3] = {0.93f * b, 0.0f, zb};
    sec[i][4] = {0.95f * b, 0.16f, zb};
    sec[i][5] = {0.99f * b, 0.16f + (ys - 0.16f) * 0.55f, zb};
    sec[i][6] = {b, ys, zb};
  }
  Color col[K - 1] = {bottom, bottom, bottom, stripe, topside, topside};
  for (int side = -1; side <= 1; side += 2)
    for (int k = 0; k < K - 1; k++)
      for (int i = 0; i < N; i++) {
        auto P = [&](int ii, int kk) { Vec3 p = sec[ii][kk]; p.x *= side; return p; };
        Vec3 a = P(i, k), b = P(i + 1, k), c = P(i + 1, k + 1), d = P(i, k + 1);
        if (side > 0) quadSafe(g, a, b, c, d, col[k], Paint); else quadSafe(g, a, d, c, b, col[k], Paint);
      }
  // transom
  std::vector<Vec3> tr;
  for (int k = 0; k < K; k++) tr.push_back(sec[0][k]);
  for (int k = K - 1; k >= 0; k--) { Vec3 p = sec[0][k]; p.x = -p.x; tr.push_back(p); }
  for (size_t k = 1; k + 1 < K; k++) {
    Vec3 a = sec[0][k], b = sec[0][k + 1], bb = {-b.x, b.y, b.z}, aa = {-a.x, a.y, a.z};
    quadSafe(g, aa, bb, b, a, k < 3 ? bottom : k == 3 ? stripe : topside, Paint);
  }
  // deck: strips between port and starboard gunwale
  for (int i = 0; i < N; i++) {
    Vec3 a = sec[i][6], b = sec[i + 1][6];
    Vec3 aa{-a.x, a.y, a.z}, bb{-b.x, b.y, b.z};
    float t = float(i) / N;
    bool teak = teakDeck && (t < 0.3f || t > 0.62f);
    quadSafe(g, aa, a, b, bb, teak ? C(.6f, .43f, .28f) : deckC, teak ? Wood : deckM);
  }
  // gunwale rub rail
  std::vector<Vec3> rp, rs;
  for (int i = 0; i <= N; i++) { Vec3 p = sec[i][6]; p.y -= 0.03f; rp.push_back({-p.x - 0.02f, p.y, p.z}); rs.push_back({p.x + 0.02f, p.y, p.z}); }
  g.pipe(rp, 0.03f, C(.8f, .82f, .84f), Chrome, 4);
  g.pipe(rs, 0.03f, C(.8f, .82f, .84f), Chrome, 4);
}
void hullFar(Geo& g, const HullSpec& h, Color topside, Color stripe, Color bottom) {
  const int N = h.st;
  std::vector<std::array<Vec3, 4>> sec(N + 1);
  for (int i = 0; i <= N; i++) {
    float t = float(i) / N, z = h.L * (0.5f - t), b = halfBreadth(h, t), ys = h.D + h.sheer * std::pow(t, 2.4f);
    float yk = std::min(-0.12f, t < 0.75f ? -h.draft : -h.draft + (t - 0.75f) / 0.25f * (h.draft + ys * 0.35f));
    sec[i] = {Vec3{0, yk, z}, Vec3{0.9f * b, -0.05f, z}, Vec3{0.95f * b, 0.16f, z}, Vec3{b, ys, z}};
  }
  Color col[3] = {bottom, stripe, topside};
  for (int side = -1; side <= 1; side += 2) for (int k = 0; k < 3; k++) for (int i = 0; i < N; i++) {
    auto P = [&](int ii, int kk) { Vec3 p = sec[ii][kk]; p.x *= side; return p; };
    Vec3 a = P(i, k), b = P(i + 1, k), c = P(i + 1, k + 1), dd = P(i, k + 1);
    if (side > 0) quadSafe(g, a, b, c, dd, col[k], Paint); else quadSafe(g, a, dd, c, b, col[k], Paint);
  }
  for (int k = 0; k < 3; k++) { Vec3 a = sec[0][k], b = sec[0][k + 1]; quadSafe(g, {-a.x, a.y, a.z}, {-b.x, b.y, b.z}, b, a, col[k], Paint); }
  for (int i = 0; i < N; i++) { Vec3 a = sec[i][3], b = sec[i + 1][3]; quadSafe(g, {-a.x, a.y, a.z}, a, b, {-b.x, b.y, b.z}, C(.9f, .9f, .88f), Paint); }
}
Vec3 deckAt(const HullSpec& h, float t, float side) {
  float ys = h.D + h.sheer * std::pow(t, 2.4f);
  return {side * halfBreadth(h, t), ys, h.L * (0.5f - t)};
}
// Bow rail with stanchions from t0 to t1 on both sides, height hgt above deck edge, inset.
void rails(Geo& g, const HullSpec& h, float t0, float t1, float hgt, float inset) {
  Color st = C(.82f, .84f, .86f);
  for (int side = -1; side <= 1; side += 2) {
    std::vector<Vec3> path;
    int n = std::max(4, int((t1 - t0) * h.L / 0.8f));
    for (int i = 0; i <= n; i++) {
      float t = t0 + (t1 - t0) * i / n;
      Vec3 p = deckAt(h, t, float(side)); p.x -= side * std::min(inset, std::fabs(p.x) * 0.6f); p.y += hgt; path.push_back(p);
    }
    g.pipe(path, 0.018f, st, Chrome, 5);
    for (int i = 0; i <= n; i += 2) { Vec3 top = path[i]; g.tube({top.x, top.y - hgt, top.z}, top, 0.013f, st, Chrome, 5); }
  }
}
// Superstructure deck house: loft from a plan outline (half-width w, length l, rounded front) between y0 and y1,
// top inset rake at front; glass band between gy0 and gy1 (fractions).
void house(Geo& g, float zc, float y0, float hgt, float w, float l, float rake, Color body, float gy0, float gy1, bool glassAll = false) {
  auto ring = [&](float f) {  // f 0 bottom .. 1 top
    std::vector<Vec3> r;
    float ww = w * (1 - 0.08f * f), front = -l * 0.5f + rake * f, back = l * 0.5f - 0.15f * f;
    const int M = 6;
    for (int k = 0; k <= M; k++) { float a = PI * 0.5f * k / M; r.push_back({ww * std::cos(a) * (k == 0 ? 1.f : 1.f), 0, front + (l * 0.3f) * (1 - std::sin(a)) - 0}); }
    // the loop above runs starboard side -> nose; build full loop: starboard aft, starboard fwd arc, port fwd arc, port aft
    std::vector<Vec3> full;
    full.push_back({ww, 0, back});
    for (int k = 0; k <= M; k++) { float a = PI * 0.5f * k / M; full.push_back({ww * std::cos(a), 0, front + l * 0.3f * (1 - std::sin(a))}); }
    for (int k = M - 1; k >= 0; k--) { float a = PI * 0.5f * k / M; full.push_back({-ww * std::cos(a), 0, front + l * 0.3f * (1 - std::sin(a))}); }
    full.push_back({-ww, 0, back});
    for (auto& p : full) { p.y = y0 + hgt * f; p.z += zc; }
    return full;
  };
  float fs[4] = {0, gy0, gy1, 1};
  for (int band = 0; band < 3; band++) {
    auto A = ring(fs[band]), B = ring(fs[band + 1]);
    bool glass = band == 1 || glassAll;
    Color c = glass ? C(.07f, .09f, .11f) : body;
    for (size_t k = 0; k < A.size(); k++) {
      size_t k2 = (k + 1) % A.size();
      // ring runs clockwise seen from above (starboard aft -> nose -> port): outside face = a, a2, b2, b reversed
      g.quad(A[k2], A[k], B[k], B[k2], c, glass ? Glass : Paint);
    }
  }
  auto T = ring(1.f);
  g.polygon(T, body, Paint);
}
void fender(Geo& g, Vec3 p, Color c) { g.lathe(p - Vec3{0, 0.32f, 0}, {0, 1, 0}, {{0.0f, 0}, {0.09f, 0.04f}, {0.11f, 0.15f}, {0.11f, 0.5f}, {0.09f, 0.61f}, {0.0f, 0.65f}}, c, Paint, 6); }
void cleat(Geo& g, Vec3 p) { g.box(p + Vec3{0, 0.03f, 0}, {0.06f, 0.06f, 0.26f}, C(.85f, .86f, .88f), Chrome); }
}  // namespace

// ---------------------------------------------------------------- Porto Arabia fleet (src/MarinaFleet.hpp)
namespace {
using fleet::Design;
enum Kind { Tiered, Fly, Coupe, Dhow, Express, Console, Launch, Rib };
struct Spec {
  Design d; Kind kind; float D, draft, sheer;
  Color top, boot, bottom, house, accent;   // topside, boot stripe, antifouling, superstructure, trim (canvas, tubes)
  int decks, domes; bool fly, hullWin, mast, canvas; int outboards;
};
const Color kWhite = C(.95f, .95f, .94f), kIvory = C(.93f, .91f, .85f), kNavy = C(.07f, .1f, .19f), kAnti = C(.18f, .2f, .26f),
            kChar = C(.2f, .21f, .23f), kSilver = C(.6f, .62f, .64f), kGlass = C(.05f, .07f, .09f), kTint = C(.16f, .19f, .22f),
            kSteel = C(.82f, .84f, .86f), kTeak = C(.6f, .43f, .28f), kCanvasN = C(.13f, .17f, .27f), kCanvasB = C(.78f, .73f, .62f);
const Spec& spec(int i) {
  static const Spec s[fleet::kDesigns] = {
    {{"tri-deck 42", 0, 42.f, 8.4f, 1300}, Tiered, 2.7f, 2.1f, 1.0f, kWhite, kNavy, kAnti, kWhite, kCanvasB, 3, 2, true, true, true, false, 0},
    {{"navy tri-deck 36", 0, 36.f, 7.6f, 1300}, Tiered, 2.5f, 1.9f, 0.9f, kNavy, kSilver, kAnti, kWhite, kCanvasB, 2, 2, true, true, true, false, 0},
    {{"raised pilothouse 30", 0, 30.f, 6.9f, 1200}, Tiered, 2.3f, 1.7f, 0.8f, kWhite, kChar, kAnti, kWhite, kCanvasN, 2, 1, true, true, true, true, 0},
    {{"silver explorer 33", 0, 33.f, 7.4f, 1200}, Tiered, 2.6f, 1.9f, 1.3f, kSilver, kChar, kAnti, kWhite, kCanvasB, 2, 2, false, true, true, false, 0},
    {{"dhow 26", 0, 26.f, 7.0f, 1200}, Dhow, 2.2f, 1.6f, 1.6f, C(.42f, .27f, .15f), C(.25f, .16f, .09f), C(.2f, .16f, .12f), C(.5f, .34f, .2f), C(.3f, .2f, .12f), 2, 0, false, false, false, false, 0},
    {{"flybridge 24", 1, 24.f, 6.0f, 1100}, Fly, 1.95f, 1.4f, 0.6f, kWhite, kNavy, kAnti, kWhite, kCanvasN, 1, 1, true, true, true, false, 0},
    {{"charcoal flybridge 21", 1, 21.f, 5.5f, 1100}, Fly, 1.8f, 1.3f, 0.55f, kChar, kSilver, kAnti, kWhite, kCanvasB, 1, 1, true, true, true, true, 0},
    {{"sport coupe 20", 1, 20.f, 5.2f, 1100}, Coupe, 1.6f, 1.2f, 0.5f, kWhite, kTint, kAnti, kTint, kCanvasN, 1, 0, false, true, false, false, 0},
    {{"ivory flybridge 18", 1, 18.f, 5.0f, 1000}, Fly, 1.6f, 1.1f, 0.5f, kIvory, C(.12f, .32f, .42f), kAnti, kIvory, kCanvasB, 1, 0, true, false, true, true, 0},
    {{"express cruiser 13", 2, 13.f, 3.9f, 750}, Express, 1.2f, 0.75f, 0.35f, kWhite, kNavy, kAnti, kWhite, kCanvasN, 0, 0, false, false, false, false, 0},
    {{"centre console 11", 2, 11.f, 3.3f, 700}, Console, 1.0f, 0.6f, 0.3f, kWhite, C(.1f, .3f, .55f), kAnti, kWhite, kCanvasN, 0, 0, false, false, false, false, 2},
    {{"grey walkaround 12", 2, 12.f, 3.6f, 700}, Express, 1.1f, 0.7f, 0.32f, C(.34f, .36f, .39f), kWhite, kAnti, kWhite, kCanvasN, 0, 0, false, false, false, true, 2},
    {{"sport cruiser 12.5", 2, 12.5f, 3.8f, 750}, Express, 1.15f, 0.7f, 0.35f, kWhite, kChar, kAnti, kTint, kCanvasB, 0, 0, false, true, false, true, 0},
    {{"launch 8", 3, 8.f, 2.7f, 450}, Launch, 0.85f, 0.45f, 0.22f, kWhite, kNavy, kAnti, kWhite, kCanvasN, 0, 0, false, false, false, true, 1},
    {{"teal bowrider 7.5", 3, 7.5f, 2.6f, 450}, Launch, 0.8f, 0.42f, 0.2f, C(.32f, .72f, .7f), kWhite, kAnti, kWhite, kCanvasB, 0, 0, false, false, false, false, 1},
    {{"rib 7", 3, 7.f, 2.6f, 400}, Rib, 0.7f, 0.4f, 0.15f, C(.36f, .38f, .41f), C(.2f, .2f, .22f), kAnti, kWhite, C(.3f, .32f, .35f), 0, 0, false, false, false, false, 1},
    {{"open launch 6.5", 3, 6.5f, 2.3f, 400}, Launch, 0.72f, 0.42f, 0.2f, kWhite, C(.15f, .35f, .45f), kAnti, kWhite, kCanvasN, 0, 0, false, false, false, false, 1},
    {{"navy tender 8.5", 3, 8.5f, 2.8f, 450}, Console, 0.85f, 0.45f, 0.22f, kNavy, kWhite, kAnti, kWhite, kCanvasN, 0, 0, false, false, false, false, 1},
  };
  return s[std::clamp(i, 0, fleet::kDesigns - 1)];
}
// dark hull side windows between hull fractions t0..t1 (0 stern, 1 bow) and heights y0..y1, n panes per side
void hullWindows(Geo& g, const HullSpec& h, float t0, float t1, float y0, float y1, int n, Color c) {
  auto at = [&](float t, float y, float side) {
    float b = halfBreadth(h, t), ys = h.D + h.sheer * std::pow(t, 2.4f);
    float f = std::clamp((y - 0.16f) / std::max(0.3f, ys - 0.16f) * 1.6f, 0.f, 1.f);
    return Vec3{side * (b * (0.95f + 0.05f * f) + 0.025f), y, h.L * (0.5f - t)};
  };
  float span = (t1 - t0) / n;
  for (int k = 0; k < n; k++) {
    float a = t0 + span * k + span * 0.08f, b = t0 + span * (k + 1) - span * 0.08f, m = 0.5f * (a + b);
    for (int s = -1; s <= 1; s += 2) {
      float sd = float(s);
      Vec3 A = at(a, y0, sd), M0 = at(m, y0, sd), B = at(b, y0, sd), A1 = at(a, y1, sd), M1 = at(m, y1, sd), B1 = at(b, y1 - 0.08f, sd);
      if (s > 0) { quadSafe(g, A, M0, M1, A1, c, Glass); quadSafe(g, M0, B, B1, M1, c, Glass); }
      else { quadSafe(g, A, A1, M1, M0, c, Glass); quadSafe(g, M0, M1, B1, B, c, Glass); }
    }
  }
}
void flag(Geo& g, Vec3 staff, float h) {  // Qatar ensign on a raked stern staff, maroon fly with white hoist
  Vec3 top = staff + Vec3{0, h, 0.35f};
  g.tube(staff, top, 0.02f, kSteel, Chrome, 4);
  Vec3 a = top - Vec3{0, 0.04f, 0}, b = a + Vec3{0, -0.5f, 0.04f}, w = Vec3{0, 0, 0.22f}, f = Vec3{0.03f, -0.06f, 0.78f};
  g.quad(a, a + w, b + w, b, C(.97f, .97f, .96f), Cloth);
  g.quad(a + w, a + f, b + f, b + w, C(.45f, .07f, .16f), Cloth);
}
void radome(Geo& g, Vec3 p, float r, int lod) {
  if (lod >= 2) { g.box(p + Vec3{0, r * 0.5f, 0}, {r * 1.8f, r, r * 1.8f}, kWhite, Paint); return; }
  g.tube(p - Vec3{0, 0.25f, 0}, p, r * 0.25f, kWhite, Paint, 6);
  g.dome(p, {r, r * 1.05f, r}, kWhite, Paint, lod ? 8 : 12, lod ? 3 : 5, true);
}
// a deck tier: lofted house (rounded nose, raked dark windscreen), or two boxes at far LOD
void tier(Geo& g, int lod, float zc, float y0, float hgt, float w, float l, float rake, Color body, float g0, float g1, bool glassAll = false) {
  if (lod >= 2) {
    g.box({0, y0 + hgt * 0.5f, zc + rake * 0.25f}, {2 * w, hgt, l - rake * 0.5f}, glassAll ? kTint : body, glassAll ? Glass : Paint);
    g.box({0, y0 + hgt * 0.5f * (g0 + g1), zc + rake * 0.15f}, {2 * w + 0.06f, hgt * (g1 - g0), l - rake * 0.2f}, kGlass, Glass);
    return;
  }
  house(g, zc, y0, hgt, w, l, rake, body, g0, g1, glassAll);
}
// hard top on posts with radar arch, mast, radomes and aerials
void hardtop(Geo& g, int lod, float zc, float y0, float w, float l, float postH, int domes, bool mast, Color roof) {
  float yt = y0 + postH;
  if (lod >= 2) {
    g.box({0, yt + 0.08f, zc}, {2 * w, 0.16f, l}, roof, Paint);
    if (mast) g.box({0, yt + 0.9f, zc + l * 0.15f}, {0.5f, 1.6f, 0.5f}, roof, Paint);
    if (domes) g.box({0, yt + 1.9f, zc + l * 0.15f}, {domes > 1 ? 2.2f : 0.85f, 0.6f, 0.85f}, kWhite, Paint);
    return;
  }
  g.roundedBox({0, yt + 0.08f, zc}, {2 * w, 0.16f, l}, 0.12f, roof, Paint, 0, 1);
  for (int s = -1; s <= 1; s += 2) for (int f = 0; f < 2; f++)
    g.tube({s * w * 0.82f, y0, zc + (f ? 0.32f : -0.32f) * l}, {s * w * 0.82f, yt, zc + (f ? 0.32f : -0.32f) * l}, 0.045f, kSteel, Chrome, lod ? 4 : 6);
  if (!lod) g.obox({0, y0 + 0.55f, zc - l * 0.46f}, {2 * w * 0.8f, 0.5f, 0.03f}, kGlass, Glass, 0, -0.5f, 0);  // flybridge screen
  if (mast) {
    Vec3 base{0, yt + 0.16f, zc + l * 0.15f};
    for (int s = -1; s <= 1; s += 2) g.beam({s * w * 0.5f, yt + 0.16f, zc + l * 0.25f}, base + Vec3{0, 1.3f, 0}, 0.12f, 0.2f, roof, Paint);
    g.box(base + Vec3{0, 1.3f, 0}, {w * 0.9f, 0.1f, 0.5f}, roof, Paint);
    for (int k = 0; k < domes; k++) radome(g, base + Vec3{domes > 1 ? (k ? 0.65f : -0.65f) : 0.f, 1.6f, 0}, 0.42f, lod);
    if (!lod) {
      g.tube(base + Vec3{0.35f, 1.35f, 0.15f}, base + Vec3{0.35f, 3.4f, 0.15f}, 0.014f, kWhite, Paint, 4);
      g.tube(base + Vec3{-0.35f, 1.35f, 0.15f}, base + Vec3{-0.35f, 2.8f, 0.15f}, 0.012f, C(.1f, .1f, .1f), Metal, 4);
      g.box(base + Vec3{0, 1.42f, -0.35f}, {1.3f, 0.08f, 0.18f}, C(.12f, .12f, .14f), Metal);  // open-array radar
    }
  }
}
void moorGear(Geo& g, const HullSpec& h, const Spec& s, float fy) {  // near only: cleats, fenders, anchor, deck furniture
  for (float t : {0.04f, 0.5f, 0.92f}) for (int k = -1; k <= 1; k += 2) { Vec3 p = deckAt(h, t, float(k)); p.x -= k * 0.2f; cleat(g, p); }
  Color fc = s.top.x < 0.5f ? kWhite : kNavy;
  for (float t : {0.16f, 0.3f, 0.44f, 0.58f}) for (int k = -1; k <= 1; k += 2) { Vec3 p = deckAt(h, t, float(k)); p.x += k * 0.13f; fender(g, {p.x, p.y * 0.55f, p.z}, fc); }
  g.box({0, deckAt(h, 0.99f, 0).y + 0.05f, -h.L * 0.48f}, {0.18f, 0.12f, 0.35f}, C(.75f, .76f, .78f), Chrome);
  g.box({0, h.D + 0.25f, h.L * 0.42f}, {h.B * 0.7f, 0.5f, 0.5f}, kWhite, Paint);
  g.box({0, h.D + 0.45f, h.L * 0.35f}, {1.1f, 0.06f, 0.7f}, C(.55f, .38f, .24f), Wood);
  if (fy > 0) for (int k = -1; k <= 1; k += 2) g.box({k * h.B * 0.22f, fy + 0.3f, h.L * 0.05f}, {0.7f, 0.12f, 1.9f}, kCanvasB, Cloth);  // sun pads
}
void bigBoat(Geo& g, const Spec& s, int lod) {
  const Design& d = s.d;
  HullSpec h{d.len, d.beam, s.D, s.draft, s.sheer, 1.0f, lod == 2 ? 5 : lod ? 7 : 12};
  float L = h.L, B = h.B;
  if (lod >= 2) hullFar(g, h, s.top, s.boot, s.bottom); else hull(g, h, s.top, s.boot, s.bottom, C(.9f, .9f, .88f), Paint, true);
  if (s.hullWin) {
    if (lod >= 2) { if (!d.cls) for (int k = -1; k <= 1; k += 2) g.box({k * (B * 0.5f - 0.02f), s.D * 0.55f, -L * 0.06f}, {0.08f, s.D * 0.22f, L * 0.3f}, kGlass, Glass); }
    else hullWindows(g, h, 0.32f, 0.66f, s.D * 0.45f, s.D * 0.68f, d.cls ? 2 : 3, kGlass);
  }
  if (lod < 2) g.box({0, 0.36f, L * 0.5f + 0.55f}, {B * 0.86f, 0.12f, 1.1f}, kTeak, Wood);  // swim platform
  else g.box({0, 0.36f, L * 0.5f + 0.4f}, {B * 0.8f, 0.14f, 0.8f}, kTeak, Wood);
  // tiers step back and narrow; the main deck house reaches well forward, upper decks overhang the aft deck
  float y = s.D, fy = -1;
  float hl = s.kind == Coupe ? 0.56f : 0.6f, th = d.cls ? 2.05f : 2.45f;
  for (int k = 0; k < s.decks; k++) {
    float l = L * (hl - 0.13f * k), zc = L * (0.06f + 0.035f * k), w = B * (0.44f - 0.025f * k), hh = th - 0.12f * k;
    if (s.kind == Coupe) tier(g, lod, zc, y, hh, w, l, L * 0.2f, s.house, 0.18f, 0.9f, true);
    else tier(g, lod, zc, y, hh, w, l, L * (0.075f + 0.02f * k), s.house, 0.36f, 0.84f);
    y += hh;
  }
  if (s.fly) {  // open flybridge: solid bulwark, then hard top on posts
    float l = L * (hl - 0.13f * s.decks - 0.02f), zc = L * (0.06f + 0.035f * s.decks) + L * 0.02f, w = B * (0.42f - 0.025f * s.decks);
    tier(g, lod, zc, y, 0.95f, w, l, 0.6f, s.house, 0.98f, 0.99f);
    fy = y;
    hardtop(g, lod, zc + l * 0.12f, y + 0.95f, w * 0.95f, l * 0.6f, 1.25f, s.domes, s.mast, s.house);
    if (s.canvas && lod < 2) g.box({0, y + 0.95f + 1.25f + 0.25f, zc + l * 0.12f + l * 0.42f}, {2 * w * 0.9f, 0.05f, l * 0.28f}, s.accent, Cloth);  // bimini aft of the hard top
  } else if (s.domes || s.mast) {
    hardtop(g, lod, L * 0.12f, y, B * 0.3f, L * 0.16f, 0.25f, s.domes, s.mast, s.house);
  }
  if (lod >= 2) return;
  if (s.kind == Tiered && s.d.len > 31 && lod == 0) {  // tender on the upper aft deck under cover
    float zt = L * 0.06f + L * (hl - 0.13f) * 0.5f - 2.4f;
    g.roundedBox({0, s.D + th + 0.45f, zt}, {1.7f, 0.6f, 4.2f}, 0.25f, kWhite, Paint, 0, 1);
    g.box({0, s.D + th + 0.78f, zt}, {1.6f, 0.06f, 3.0f}, s.accent, Cloth);
  }
  if (lod == 1) return;
  rails(g, h, 0.62f, 0.98f, 0.85f, 0.14f);
  rails(g, h, 0.0f, 0.16f, 0.9f, 0.14f);
  {  // upper deck rails round the aft overhangs
    float yy = s.D;
    for (int k = 0; k + 1 < s.decks + (s.fly ? 1 : 0); k++) {
      float l = L * (hl - 0.13f * k), zc = L * (0.06f + 0.035f * k), w = B * (0.44f - 0.025f * k), hh = th - 0.12f * k;
      yy += hh;
      float zA = zc + l * 0.5f - 0.15f, zF = zA - l * 0.45f;
      for (int sd = -1; sd <= 1; sd += 2) {
        std::vector<Vec3> p{{sd * (w - 0.1f), yy + 0.95f, zF}, {sd * (w - 0.1f), yy + 0.95f, zA}};
        g.pipe(p, 0.02f, kSteel, Chrome, 5);
        for (int q = 0; q <= 4; q++) { float z = zF + (zA - zF) * q / 4; g.tube({sd * (w - 0.1f), yy, z}, {sd * (w - 0.1f), yy + 0.95f, z}, 0.015f, kSteel, Chrome, 4); }
      }
      std::vector<Vec3> aft{{-(w - 0.1f), yy + 0.95f, zA}, {w - 0.1f, yy + 0.95f, zA}};
      g.pipe(aft, 0.02f, kSteel, Chrome, 5);
    }
  }
  moorGear(g, h, s, fy);
  flag(g, {0, s.D + 0.9f, L * 0.5f - 0.25f}, 1.6f);
}
void dhow(Geo& g, const Spec& s, int lod) {
  const Design& d = s.d;
  HullSpec h{d.len, d.beam, s.D, s.draft, s.sheer, 1.6f, lod == 2 ? 5 : lod ? 7 : 12};
  float L = h.L, B = h.B;
  Color wood = s.top, dark = s.boot;
  if (lod >= 2) hullFar(g, h, wood, dark, s.bottom); else hull(g, h, wood, dark, s.bottom, C(.55f, .4f, .26f), Wood, false);
  // high transom poop and two-storey timber deck house with dark openings
  g.box({0, s.D + 0.6f, L * 0.36f}, {B * 0.86f, 1.2f, L * 0.24f}, wood, Wood);
  g.box({0, s.D + 1.2f + 1.2f, L * 0.06f}, {B * 0.8f, 2.4f, L * 0.52f}, s.house, Wood);
  g.box({0, s.D + 1.2f + 1.3f, L * 0.06f}, {B * 0.82f, 0.9f, L * 0.46f}, C(.1f, .08f, .06f), Glass);
  g.box({0, s.D + 3.6f + 1.05f, L * 0.12f}, {B * 0.7f, 2.1f, L * 0.34f}, s.house, Wood);
  g.box({0, s.D + 3.6f + 1.1f, L * 0.12f}, {B * 0.72f, 0.8f, L * 0.3f}, C(.1f, .08f, .06f), Glass);
  g.box({0, s.D + 5.7f + 0.08f, L * 0.1f}, {B * 0.8f, 0.16f, L * 0.4f}, C(.6f, .45f, .3f), Wood);  // shade roof
  Vec3 stem = deckAt(h, 1.0f, 0);
  g.beam({0, stem.y - 0.6f, stem.z + 0.4f}, {0, stem.y + 1.6f, stem.z - 1.3f}, 0.3f, 0.35f, dark, Wood);  // raked stem head
  if (lod >= 2) return;
  for (int k = -1; k <= 1; k += 2) {  // timber balcony rails on the upper deck
    std::vector<Vec3> p{{k * B * 0.42f, s.D + 3.6f + 0.95f, L * 0.06f - L * 0.25f}, {k * B * 0.42f, s.D + 3.6f + 0.95f, L * 0.06f + L * 0.25f}};
    g.pipe(p, 0.06f, dark, Wood, 4);
  }
  if (lod == 1) return;
  for (float t : {0.25f, 0.4f, 0.55f, 0.7f}) for (int k = -1; k <= 1; k += 2) {  // old tyres as fenders
    Vec3 p = deckAt(h, t, float(k));
    g.torus({p.x + k * 0.08f, s.D * 0.55f, p.z}, {1, 0, 0}, 0.32f, 0.1f, C(.06f, .06f, .065f), Tyre, 10, 5);
  }
  for (int k = 0; k < 10; k++) for (int sd = -1; sd <= 1; sd += 2) {  // bulwark posts
    float t = 0.1f + 0.08f * k; Vec3 p = deckAt(h, t, float(sd)); p.x -= sd * 0.1f;
    g.box(p + Vec3{0, 0.45f, 0}, {0.12f, 0.9f, 0.12f}, dark, Wood);
  }
  flag(g, {0, s.D + 1.2f, L * 0.5f - 0.3f}, 2.2f);
}
void smallBoat(Geo& g, const Spec& s, int lod) {
  const Design& d = s.d;
  HullSpec h{d.len, d.beam, s.D, s.draft, s.sheer, 1.2f, lod == 2 ? 4 : lod ? 6 : 11};
  float L = h.L;
  Color deck = C(.9f, .9f, .88f);
  if (lod >= 1) hullFar(g, h, s.top, s.boot, s.bottom); else hull(g, h, s.top, s.boot, s.bottom, deck, Paint, false);
  if (lod == 1) lod = 2;  // mid range reads as the far silhouette on a finer hull (keeps the marina inside budget)
  if (s.kind == Rib) {  // grey inflatable collar round the gunwale
    std::vector<Vec3> p;
    int n = lod ? 3 : 12;
    for (int i = 0; i <= n; i++) { float t = 0.02f + 0.9f * i / n; Vec3 q = deckAt(h, t, 1); p.push_back({q.x - 0.1f, q.y + 0.05f, q.z}); }
    for (int i = n; i >= 0; i--) { float t = 0.02f + 0.9f * i / n; Vec3 q = deckAt(h, t, -1); p.push_back({q.x + 0.1f, q.y + 0.05f, q.z}); }
    g.pipe(p, 0.24f, s.accent, Cloth, lod ? 3 : 8);
  }
  bool express = s.kind == Express;
  if (express) {  // enclosed hard top with a wrap-round tinted screen, cabin trunk forward
    float zc = -L * 0.02f, w = h.B * 0.42f, l = L * 0.4f;
    if (lod >= 2) {
      g.box({0, h.D + 0.3f, -L * 0.22f}, {h.B * 0.7f, 0.6f, L * 0.3f}, s.top.x < 0.5f ? kWhite : s.top, Paint);
      tier(g, 2, zc, h.D, 1.75f, w, l, 1.1f, s.house, 0.35f, 0.85f);
    } else {
      g.roundedBox({0, h.D + 0.25f, -L * 0.2f}, {h.B * 0.72f, 0.5f, L * 0.32f}, 0.2f, kWhite, Paint, 0, 1);  // cabin trunk
      house(g, zc, h.D, 1.75f, w, l, 1.1f, s.house, 0.3f, 0.86f, s.house.x < 0.3f);
      if (s.canvas) g.box({0, h.D + 1.6f, zc + l * 0.5f + 1.0f}, {2 * w, 0.05f, 2.0f}, s.accent, Cloth);  // aft canopy
    }
  } else {
    float zc = s.kind == Console ? -L * 0.02f : L * 0.18f;
    if (lod >= 2) {  // low console with a dark raked screen, not a cube
      g.box({0, h.D + 0.3f, zc + 0.1f}, {s.kind == Console ? 1.0f : 0.75f, 0.6f, 0.8f}, kWhite, Paint);
      g.obox({0, h.D + 0.72f, zc - 0.2f}, {s.kind == Console ? 0.95f : 0.7f, 0.32f, 0.05f}, kGlass, Glass, 0, -0.5f, 0);
    }
    else {
      g.box({0, h.D - 0.25f, L * 0.08f}, {h.B * 0.78f, 0.05f, L * 0.6f}, C(.78f, .78f, .75f), Paint);  // cockpit sole
      g.roundedBox({0, h.D + 0.35f, zc}, {s.kind == Console ? 1.0f : 0.7f, 0.9f, 1.0f}, 0.12f, kWhite, Paint, 0, 1);
      g.obox({0, h.D + 0.92f, zc - 0.45f}, {s.kind == Console ? 0.95f : 0.65f, 0.35f, 0.03f}, kGlass, Glass, 0, -0.45f, 0);
    }
    if (s.kind == Console) {  // T-top on stainless legs
      if (lod >= 2) g.box({0, h.D + 2.05f, zc}, {1.6f, 0.1f, 2.0f}, kWhite, Paint);
      else {
        for (int k = -1; k <= 1; k += 2) for (int f = -1; f <= 1; f += 2) g.tube({k * 0.55f, h.D + 0.1f, zc + f * 0.6f}, {k * 0.55f, h.D + 2.05f, zc + f * 0.55f}, 0.025f, kSteel, Chrome, lod ? 4 : 6);
        g.roundedBox({0, h.D + 2.08f, zc}, {1.6f, 0.08f, 2.0f}, 0.03f, kWhite, Paint, 0, 1);
      }
    }
    if (s.canvas && lod < 2) g.roundedBox({0, h.D + 0.12f, -L * 0.25f}, {h.B * 0.7f, 0.3f, L * 0.3f}, 0.1f, s.accent, Cloth, 0, 1);  // bow cover
    if (s.kind == Launch && lod == 0 && !s.canvas) g.box({0, h.D + 0.2f, -L * 0.24f}, {1.2f, 0.4f, 0.9f}, kWhite, Paint);  // bow seat
  }
  for (int k = 0; k < s.outboards; k++) {
    float x = s.outboards == 1 ? 0.f : (k ? 0.42f : -0.42f), k2 = d.cls == 2 ? 1.f : 0.75f;
    Color cowl = (k2 > 0.9f || s.top.x < 0.5f) ? kWhite : C(.1f, .1f, .1f);
    if (lod >= 2) { g.box({x, h.D + 0.1f * k2, L * 0.5f + 0.3f * k2}, Vec3{0.42f, 0.8f, 0.6f} * k2, cowl, Paint); continue; }
    g.roundedBox({x, h.D + 0.15f * k2, L * 0.5f + 0.28f * k2}, Vec3{0.42f, 0.7f, 0.6f} * k2, 0.1f * k2, cowl, Paint, 0, 1);
    g.box({x, h.D - 0.5f * k2, L * 0.5f + 0.32f * k2}, Vec3{0.14f, 0.8f, 0.3f} * k2, C(.1f, .1f, .1f), Paint);
  }
  if (!s.outboards && lod < 2) g.box({0, 0.3f, L * 0.5f + 0.4f}, {h.B * 0.8f, 0.1f, 0.8f}, kTeak, Wood);  // inboard cruisers: swim platform
  if (lod) return;
  rails(g, h, 0.65f, 0.98f, express ? 0.55f : 0.45f, 0.08f);
  for (float t : {0.06f, 0.9f}) for (int k = -1; k <= 1; k += 2) { Vec3 p = deckAt(h, t, float(k)); p.x -= k * 0.15f; cleat(g, p); }
  if (s.kind != Rib) for (float t : {0.3f, 0.55f}) for (int k = -1; k <= 1; k += 2) { Vec3 p = deckAt(h, t, float(k)); p.x += k * 0.12f; fender(g, {p.x, p.y * 0.4f, p.z}, s.top.x < 0.5f ? kWhite : kNavy); }
  if (d.cls == 2) flag(g, {0, h.D + 0.3f, L * 0.5f - 0.2f}, 1.1f);
}
}  // namespace
}  // namespace pearl::streetlife::kit

namespace pearl::streetlife::fleet {
using namespace kit;
const Design& design(int i) { return spec(i).d; }
int first(int cls) { for (int i = 0; i < kDesigns; i++) if (spec(i).d.cls == cls) return i; return 0; }
int pick(int cls, float r) {
  int ids[kDesigns], n = 0;
  for (int i = 0; i < kDesigns; i++) if (spec(i).d.cls == cls) ids[n++] = i;
  if (!n) return 0;
  return ids[std::clamp(int(r * n), 0, n - 1)];
}
Mesh yacht(int i, int lod) {
  Geo g;
  const Spec& s = spec(i);
  lod = std::clamp(lod, 0, 2);
  if (s.kind == Dhow) dhow(g, s, lod);
  else if (s.d.cls <= 1) bigBoat(g, s, lod);
  else smallBoat(g, s, lod);
  return std::move(g.m);
}
}  // namespace pearl::streetlife::fleet

namespace pearl::streetlife::kit {
// kit::boat keeps its contract: the representative design of each class
Mesh boat(int type, int lod) { return fleet::yacht(fleet::first(std::clamp(type, 0, kBoatTypes - 1)), lod); }

// ---------------------------------------------------------------- furniture
Mesh hydrant() {
  Geo g;
  Color red = C(.72f, .06f, .05f), dark = C(.45f, .05f, .04f);
  g.lathe({0, 0, 0}, {0, 1, 0}, {{0.17f, 0}, {0.17f, 0.04f}, {0.12f, 0.06f}, {0.105f, 0.09f}, {0.1f, 0.5f}, {0.115f, 0.52f},
                                 {0.115f, 0.57f}, {0.1f, 0.6f}, {0.085f, 0.68f}, {0.05f, 0.73f}, {0.0f, 0.745f}}, red, Paint, 14, false, 35);
  g.tube({0, 0.73f, 0}, {0, 0.79f, 0}, 0.025f, dark, Paint, 5);                                  // operating nut
  for (int s = -1; s <= 1; s += 2) {                                                             // side outlets with caps
    g.tube({0, 0.40f, 0}, {s * 0.17f, 0.40f, 0}, 0.045f, red, Paint, 10);
    g.tube({s * 0.17f, 0.40f, 0}, {s * 0.2f, 0.40f, 0}, 0.055f, dark, Paint, 6);
  }
  g.tube({0, 0.36f, 0}, {0, 0.36f, -0.17f}, 0.06f, red, Paint, 10);                              // pumper outlet
  g.tube({0, 0.36f, -0.17f}, {0, 0.36f, -0.2f}, 0.07f, dark, Paint, 6);
  for (int k = 0; k < 6; k++) { float a = k * PI / 3; g.box({0.135f * std::cos(a), 0.05f, 0.135f * std::sin(a)}, {0.03f, 0.02f, 0.03f}, dark, Metal); }
  return std::move(g.m);
}
Mesh guardU() {
  Geo g;
  std::vector<Vec3> p;
  const float w = 0.25f, h = 0.78f, r = 0.12f;
  p.push_back({-w, -0.05f, 0});
  p.push_back({-w, h - r, 0});
  for (int k = 1; k < 8; k++) { float a = PI - PI * k / 8; p.push_back({(w - r) * (a > PI * 0.5f ? -1.f : 1.f) + r * std::cos(a) * 1.f, h - r + r * std::sin(a), 0}); }
  p.clear();  // rebuild cleanly: left leg, arc of radius w, right leg
  p.push_back({-w, -0.05f, 0});
  p.push_back({-w, h - w, 0});
  for (int k = 1; k < 10; k++) { float a = PI - PI * k / 10; p.push_back({w * std::cos(a), h - w + w * std::sin(a), 0}); }
  p.push_back({w, h - w, 0});
  p.push_back({w, -0.05f, 0});
  g.pipe(p, 0.03f, C(.75f, .07f, .06f), Paint, 8);
  for (int s = -1; s <= 1; s += 2) g.box({s * w, 0.005f, 0}, {0.1f, 0.012f, 0.1f}, C(.5f, .06f, .05f), Metal);
  return std::move(g.m);
}
Mesh bin() {
  Geo g;
  Color c = C(.1f, .22f, .15f);
  g.lathe({0, 0, 0}, {0, 1, 0}, {{0.2f, 0}, {0.22f, 0.04f}, {0.23f, 0.8f}, {0.25f, 0.82f}, {0.25f, 0.88f}, {0.18f, 0.95f}, {0.0f, 0.97f}}, c, Paint, 14, false, 30);
  g.box({0, 0.84f, -0.23f}, {0.18f, 0.06f, 0.04f}, C(.03f, .03f, .03f), Metal);
  return std::move(g.m);
}
Mesh chainPost() {
  Geo g;
  Color k = C(.03f, .03f, .035f), gold = C(.8f, .62f, .25f);
  g.lathe({0, 0, 0}, {0, 1, 0}, {{0.09f, 0}, {0.09f, 0.06f}, {0.06f, 0.1f}, {0.045f, 0.16f}, {0.042f, 0.78f}, {0.055f, 0.8f}, {0.055f, 0.84f}, {0.0f, 0.845f}}, k, Metal, 10, false, 35);
  g.sphere({0, 0.89f, 0}, {0.05f, 0.05f, 0.05f}, gold, Metal, 10, 6);
  g.torus({0, 0.8f, 0}, {0, 1, 0}, 0.055f, 0.008f, gold, Metal, 12, 4);
  return std::move(g.m);
}
Mesh cone() {
  Geo g;
  g.box({0, 0.015f, 0}, {0.38f, 0.03f, 0.38f}, C(.05f, .05f, .05f), Tyre);
  g.cone({0, 0.03f, 0}, {0, 0.32f, 0}, 0.15f, 0.085f, C(.95f, .35f, .05f), Paint, 12);
  g.cone({0, 0.32f, 0}, {0, 0.46f, 0}, 0.085f, 0.055f, C(.95f, .95f, .93f), Paint, 12);
  g.cone({0, 0.46f, 0}, {0, 0.7f, 0}, 0.055f, 0.012f, C(.95f, .35f, .05f), Paint, 12);
  return std::move(g.m);
}
}  // namespace pearl::streetlife::kit
