// StreetLife mesh templates: articulated pedestrians in Qatar day wear, motor yachts, speedboats, launches and
// street furniture. Portable C++20, Geo.hpp only.
#include "StreetLifeKit.hpp"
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
BoatDim boatDim(int t) {
  static const BoatDim d[kBoatTypes] = {{24.f, 6.0f}, {16.f, 4.6f}, {9.f, 2.9f}, {6.5f, 2.3f}};
  return d[std::clamp(t, 0, kBoatTypes - 1)];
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

Mesh boat(int type, int lod) {
  Geo g;
  BoatDim d = boatDim(type);
  Color white = C(.95f, .95f, .94f), navy = C(.08f, .11f, .2f), anti = C(.18f, .2f, .26f), deckW = C(.9f, .9f, .88f);
  if (lod >= 2) {  // far: hull silhouette, house and glass band only (~150 triangles)
    bool yacht = type <= 1;
    HullSpec h{d.len, d.beam, yacht ? (type ? 1.25f : 1.55f) : (type == 2 ? 0.95f : 0.72f), yacht ? 1.1f : 0.5f, yacht ? 0.5f : 0.25f, 1.0f, 5};
    hullFar(g, h, white, yacht ? navy : C(.1f, .3f, .55f), anti);
    if (yacht) {
      float hh = type ? 1.9f : 2.2f;
      g.box({0, h.D + hh * 0.5f, d.len * 0.04f}, {d.beam * 0.74f, hh, d.len * 0.48f}, white, Paint);
      g.box({0, h.D + hh * 0.55f, d.len * 0.04f}, {d.beam * 0.76f, hh * 0.45f, d.len * 0.44f}, C(.07f, .09f, .11f), Glass);
      if (!type) g.box({0, h.D + hh + 0.6f, d.len * 0.12f}, {d.beam * 0.6f, 1.2f, d.len * 0.28f}, white, Paint);
    } else g.box({0, h.D + 0.4f, 0}, {0.9f, 0.8f, 1.0f}, white, Paint);
    return std::move(g.m);
  }
  int st = lod ? 7 : 12;
  if (type <= 1) {
    bool big = type == 0;
    HullSpec h{d.len, d.beam, big ? 1.55f : 1.25f, big ? 1.3f : 1.0f, big ? 0.6f : 0.45f, 1.0f, st};
    hull(g, h, white, navy, anti, deckW, Paint, true);
    // swim platform
    g.box({0, 0.32f, h.L * 0.5f + 0.55f}, {h.B * 0.86f, 0.12f, 1.1f}, C(.6f, .43f, .28f), Wood);
    float L = h.L;
    house(g, L * 0.02f, h.D, big ? 2.2f : 1.9f, h.B * 0.4f, L * 0.52f, big ? 2.2f : 1.6f, white, 0.32f, 0.82f);
    if (!lod) {
      // aft cockpit lip and bulwark lines
      house(g, L * 0.14f, h.D + (big ? 2.2f : 1.9f), big ? 1.6f : 1.1f, h.B * 0.34f, L * 0.3f, big ? 1.6f : 1.0f, white, 0.3f, 0.75f, false);
      float fy = h.D + (big ? 2.2f : 1.9f) + (big ? 1.6f : 1.1f);
      // flybridge rail and hard top posts
      g.box({0, fy + 0.95f, L * 0.18f}, {h.B * 0.62f, 0.09f, L * 0.24f}, white, Paint);
      for (int s = -1; s <= 1; s += 2) for (int f = 0; f < 2; f++) g.tube({s * h.B * 0.28f, fy, L * (0.09f + 0.18f * f)}, {s * h.B * 0.28f, fy + 0.92f, L * (0.09f + 0.18f * f)}, 0.035f, C(.8f, .82f, .84f), Chrome, 6);
      // radar arch, mast, radome, antennas
      g.beam({-h.B * 0.2f, fy + 0.95f, L * 0.15f}, {0, fy + 1.9f, L * 0.13f}, 0.12f, 0.18f, white, Paint);
      g.beam({h.B * 0.2f, fy + 0.95f, L * 0.15f}, {0, fy + 1.9f, L * 0.13f}, 0.12f, 0.18f, white, Paint);
      g.tube({0, fy + 1.9f, L * 0.13f}, {0, fy + 2.12f, L * 0.13f}, 0.32f, white, Paint, 12);
      g.tube({0.25f, fy + 1.9f, L * 0.13f}, {0.25f, fy + 3.3f, L * 0.13f}, 0.012f, white, Paint, 4);
      g.tube({-0.25f, fy + 1.9f, L * 0.13f}, {-0.25f, fy + 2.9f, L * 0.13f}, 0.012f, C(.1f, .1f, .1f), Metal, 4);
      rails(g, h, 0.62f, 0.98f, 0.62f, 0.12f);
      rails(g, h, 0.0f, 0.3f, 0.75f, 0.12f);
      for (float t : {0.04f, 0.5f, 0.92f}) for (int s = -1; s <= 1; s += 2) { Vec3 p = deckAt(h, t, float(s)); p.x -= s * 0.2f; cleat(g, p); }
      for (float t : {0.18f, 0.32f, 0.46f, 0.6f}) for (int s = -1; s <= 1; s += 2) { Vec3 p = deckAt(h, t, float(s)); p.x += s * 0.13f; fender(g, {p.x, p.y * 0.55f, p.z}, (int(t * 10) % 2) ? navy : white); }
      g.box({0, deckAt(h, 0.99f, 0).y + 0.05f, -L * 0.48f}, {0.18f, 0.12f, 0.35f}, C(.75f, .76f, .78f), Chrome);  // anchor
      // stern cockpit seat and table, teak
      g.box({0, h.D + 0.25f, L * 0.4f}, {h.B * 0.7f, 0.5f, 0.5f}, white, Paint);
      g.box({0, h.D + 0.45f, L * 0.32f}, {0.9f, 0.06f, 0.6f}, C(.55f, .38f, .24f), Wood);
    }
  } else {
    bool cc = type == 2;
    HullSpec h{d.len, d.beam, cc ? 0.95f : 0.72f, cc ? 0.55f : 0.42f, cc ? 0.3f : 0.2f, 1.2f, lod ? 6 : 11};
    hull(g, h, white, cc ? C(.1f, .3f, .55f) : C(.15f, .35f, .45f), anti, deckW, Paint, false);
    float L = h.L;
    // inner cockpit sole (dark non-slip) slightly below deck edge, console
    g.box({0, h.D - 0.25f, L * 0.08f}, {h.B * 0.78f, 0.05f, L * 0.6f}, C(.78f, .78f, .75f), Paint);
    g.roundedBox({0, h.D + 0.35f, cc ? 0.f : L * 0.25f}, {cc ? 1.0f : 0.6f, 0.9f, cc ? 1.1f : 0.6f}, 0.12f, white, Paint, 0, 1);
    g.obox({0, h.D + 0.9f, (cc ? 0.f : L * 0.25f) - 0.45f}, {cc ? 0.95f : 0.55f, 0.35f, 0.03f}, C(.07f, .09f, .11f), Glass, 0, -0.45f, 0);
    if (cc && !lod) {
      for (int s = -1; s <= 1; s += 2) for (int f = -1; f <= 1; f += 2) g.tube({s * 0.55f, h.D + 0.1f, f * 0.6f}, {s * 0.55f, h.D + 2.05f, f * 0.55f}, 0.025f, C(.82f, .84f, .86f), Chrome, 6);
      g.roundedBox({0, h.D + 2.08f, 0}, {1.5f, 0.08f, 1.9f}, 0.03f, white, Paint, 0, 1);  // T-top
      g.box({0, h.D + 0.3f, -L * 0.22f}, {1.3f, 0.45f, 0.9f}, white, Paint);              // forward seat
    }
    // outboards
    int n = cc ? 2 : 1;
    for (int k = 0; k < n; k++) {
      float x = n == 1 ? 0.f : (k ? 0.42f : -0.42f);
      float k2 = cc ? 1.f : 0.72f;
      g.roundedBox({x, h.D + 0.15f * k2, L * 0.5f + 0.28f * k2}, Vec3{0.42f, 0.7f, 0.6f} * k2, 0.1f * k2, cc ? white : C(.1f, .1f, .1f), Paint, 0, 1);
      g.box({x, h.D - 0.5f * k2, L * 0.5f + 0.32f * k2}, Vec3{0.14f, 0.8f, 0.3f} * k2, C(.1f, .1f, .1f), Paint);
    }
    if (!lod) {
      rails(g, h, 0.65f, 0.98f, 0.45f, 0.08f);
      for (float t : {0.06f, 0.9f}) for (int s = -1; s <= 1; s += 2) { Vec3 p = deckAt(h, t, float(s)); p.x -= s * 0.15f; cleat(g, p); }
      for (float t : {0.3f, 0.55f}) for (int s = -1; s <= 1; s += 2) { Vec3 p = deckAt(h, t, float(s)); p.x += s * 0.12f; fender(g, {p.x, p.y * 0.4f, p.z}, white); }
    }
  }
  return std::move(g.m);
}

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
