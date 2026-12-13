#pragma once
// WalkingClothes: tailored cloth, limbs, hands and shoes of the StreetLife walkers (docs/WalkingClothes.md).
// Internal to src/StreetLifeModels.cpp. Portable C++20, Geo.hpp only. Every part keeps the joint origins of
// src/StreetLifeKit.hpp (limbs hang along -y from their proximal joint, facing -z) and is mirror symmetric in x, because
// the same mesh serves the left and the right limb: the thumb sits on the front edge of the hand, which is where it is
// on both hands of a relaxed walker (palm to the thigh).
#include "Geo.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace pearl::streetlife::kit::wc {
constexpr float kPi = 3.14159265358979f;
struct Look { Color top, bottom, sleeve, skin, shoe, head; bool robe, headcloth, coverall; int oi; };
// One cross-section ring of a lofted part, round the part axis (y). t = 0 is the front (-z), t = pi/2 is +x.
struct Ring {
  float y, rx, rz, cz = 0;   // height on the axis, half width, half depth, centre offset (+ back)
  Color c{1, 1, 1};
  float fold = 0; int lobes = 0;   // radial ripple (fraction of the radius) round the ring, valleys shaded
  float crease = 0;                // pressed front crease (+) or seam dent (-), metres
  float tilt = 0;                  // ring height difference front to back (+ front higher), metres
  float back = 0;                  // extra fullness at the back, metres
  bool fine = false;               // dropped by the coarse (far) build
};
inline Ring R(float y, float rx, float rz, Color c, float cz = 0) { Ring r; r.y = y; r.rx = rx; r.rz = rz; r.c = c; r.cz = cz; return r; }
inline Ring F(Ring r) { r.fine = true; return r; }
inline Ring Fold(Ring r, float a, int n) { r.fold = a; r.lobes = n; return r; }
inline Ring Crease(Ring r, float c) { r.crease = c; return r; }
inline Ring Tilt(Ring r, float t) { r.tilt = t; return r; }
inline Ring Back(Ring r, float b) { r.back = b; return r; }

// Smooth closed-ring grid: rows of n points each; a row whose points coincide is a pole. Normals from the surface
// tangents, turned outward from each row's centre; each triangle is wound to agree with its normals.
inline void grid(Geo& g, const std::vector<std::vector<Vec3>>& P, const std::vector<std::vector<Color>>& C, Material mt) {
  size_t rows = P.size(); if (rows < 2) return;
  size_t n = P[0].size();
  auto centre = [&](size_t i) { Vec3 s{}; for (auto& p : P[i]) s += p; return s / float(n); };
  auto pole = [&](size_t i) { return length(P[i][0] - P[i][n / 2]) < 1e-6f && length(P[i][0] - P[i][n / 4]) < 1e-6f; };
  uint32_t base = uint32_t(g.m.v.size());
  // one orientation for the whole surface (so lips turned back inside a hem face the inside), poles point away
  std::vector<Vec3> N(rows * n); std::vector<char> isPole(rows); double sense = 0;
  for (size_t i = 0; i < rows; i++) {
    Vec3 ci = centre(i); isPole[i] = pole(i);
    for (size_t j = 0; j < n; j++) {
      Vec3 p = P[i][j], nn;
      if (isPole[i]) nn = unit(p - centre(i == 0 ? 1 : i - 1));
      else {
        Vec3 dT = P[i][(j + 1) % n] - P[i][(j + n - 1) % n];
        Vec3 dS = P[std::min(i + 1, rows - 1)][j] - P[i == 0 ? 0 : i - 1][j];
        nn = cross(dS, dT);
        if (length(nn) < 1e-12f) nn = p - ci;
        nn = unit(nn);
        sense += dot(nn, p - ci);
      }
      N[i * n + j] = nn;
    }
  }
  for (size_t i = 0; i < rows; i++)
    for (size_t j = 0; j < n; j++) g.vtx(P[i][j], !isPole[i] && sense < 0 ? -N[i * n + j] : N[i * n + j], float(j) / float(n), P[i][j].y, C[i][j], mt);
  for (size_t i = 0; i + 1 < rows; i++)
    for (size_t j = 0; j < n; j++) {
      uint32_t a = base + uint32_t(i * n + j), b = base + uint32_t(i * n + (j + 1) % n), c = base + uint32_t((i + 1) * n + (j + 1) % n),
               d = base + uint32_t((i + 1) * n + j);
      for (auto [x, y, z] : {std::array<uint32_t, 3>{a, b, c}, std::array<uint32_t, 3>{a, c, d}}) {
        const Vertex &A = g.m.v[x], &B = g.m.v[y], &Cc = g.m.v[z];
        Vec3 gn = cross(B.p - A.p, Cc.p - A.p); float l = length(gn);
        if (l < 2e-9f) continue;
        float agree = dot(gn / l, A.n + B.n + Cc.n);
        if (std::fabs(agree) <= 0.35f) {   // across a turned-back hem or collar fold: own flat-shaded corners
          Vec3 fn = gn / l; Vertex a2 = A, b2 = B, c2 = Cc; a2.n = b2.n = c2.n = fn;
          uint32_t k = uint32_t(g.m.v.size()); g.m.v.push_back(a2); g.m.v.push_back(b2); g.m.v.push_back(c2); g.tri3(k, k + 1, k + 2);
          continue;
        }
        if (agree < 0) g.tri3(x, z, y); else g.tri3(x, y, z);
      }
    }
}
inline Vec3 ringPoint(const Ring& r, float t) {
  float s = std::sin(t), c = std::cos(t), w = t > kPi ? t - 2 * kPi : t;
  float m = 1 + r.fold * std::cos(float(r.lobes) * t);
  float cr = r.crease * std::exp(-(w * w) / 0.05f);
  float bk = r.back * std::max(0.f, -c) * std::max(0.f, -c);
  return {(r.rx * m + cr) * s, r.y + r.tilt * c, r.cz - (r.rz * m + cr) * c + bk};
}
inline Color ringColour(const Ring& r, float t) {
  float k = 1 + (r.lobes ? 2.2f * r.fold * std::cos(float(r.lobes) * t) : 0.f);
  k = std::clamp(k, 0.78f, 1.06f);
  return {std::min(1.f, r.c.x * k), std::min(1.f, r.c.y * k), std::min(1.f, r.c.z * k)};
}
// Loft a ring list (in order along the part); q > 0 drops the fine rings and uses fewer sides.
inline void loft(Geo& g, const std::vector<Ring>& rings, int sides, int q, Material mt = Cloth) {
  std::vector<std::vector<Vec3>> P; std::vector<std::vector<Color>> C;
  for (const Ring& r : rings) {
    if (q > 0 && r.fine) continue;
    std::vector<Vec3> row; std::vector<Color> col;
    for (int j = 0; j < sides; j++) {
      float t = 2 * kPi * float(j) / float(sides);
      if (r.rx < 1e-6f) { row.push_back({0, r.y, r.cz}); col.push_back(r.c); continue; }
      row.push_back(ringPoint(r, t)); col.push_back(ringColour(r, t));
    }
    P.push_back(std::move(row)); C.push_back(std::move(col));
  }
  grid(g, P, C, mt);
}
// Front surface z of a ring list at height y and lateral x (no folds), for straps, plackets and bags.
inline float frontZ(const std::vector<Ring>& rings, float y, float x) {
  for (size_t i = 0; i + 1 < rings.size(); i++) {
    const Ring &a = rings[i], &b = rings[i + 1];
    if ((y - a.y) * (y - b.y) > 0 || std::fabs(b.y - a.y) < 1e-6f) continue;
    float f = (y - a.y) / (b.y - a.y), rx = a.rx + (b.rx - a.rx) * f, rz = a.rz + (b.rz - a.rz) * f, cz = a.cz + (b.cz - a.cz) * f;
    float u = std::clamp(x / std::max(rx, 1e-4f), -0.99f, 0.99f);
    return cz - rz * std::sqrt(1 - u * u);
  }
  return 0;
}
// Placket or zip strip lying on the front column of a lofted body, one slab per ring interval (at most maxSeg).
inline void placket(Geo& g, const std::vector<Ring>& s, float y0, float y1, float width, Color col, int maxSeg) {
  std::vector<float> ys{y0};
  for (const Ring& r : s) if (r.y > y0 + .02f && r.y < y1 - .02f && int(ys.size()) < maxSeg) ys.push_back(r.y);
  ys.push_back(y1); std::sort(ys.begin(), ys.end());
  for (size_t k = 0; k + 1 < ys.size(); k++) {
    float a = ys[k], b = ys[k + 1], za = frontZ(s, a, 0), zb = frontZ(s, b, 0);
    g.obox({0, (a + b) / 2, (za + zb) / 2 - .003f}, {width, std::hypot(b - a, zb - za), .005f}, col, Cloth, 0, std::atan2(zb - za, b - a), 0);
  }
}
inline Color mul(Color c, float k) { return {std::min(1.f, c.x * k), std::min(1.f, c.y * k), std::min(1.f, c.z * k)}; }

// ---------------------------------------------------------------- torso cloth (pivot at the hip joint centre)
struct TorsoBuilt { std::vector<Ring> shirt; };
inline TorsoBuilt torso(Geo& g, const Look& o, int q, float neck, float hem) {
  TorsoBuilt tb;
  int sides = o.robe ? (q ? 10 : 12) : (q ? 8 : 10);
  const Color bag = o.oi == 2 ? Color{.55f, .4f, .27f} : Color{.08f, .08f, .09f};
  if (o.robe) {
    bool abaya = !o.headcloth;
    float hx = abaya ? .272f : .262f, hz = abaya ? .256f : .246f, fl = abaya ? .04f : .03f;
    Color t = o.top;
    std::vector<Ring> s = {
      F(R(hem + .014f, hx - .014f, hz - .014f, mul(t, .62f))),
      Fold(Tilt(R(hem, hx, hz, t, .004f), -.006f), fl, 6),
      Fold(R(hem + .035f, hx - .003f, hz - .003f, t, .004f), fl, 6),
      F(Fold(R(hem + .2f, hx - .03f, hz - .03f, t, .002f), fl * .8f, 6)),
      Fold(R(hem + .38f, hx - .055f, hz - .056f, t), fl * .5f, 6),
      F(Fold(R(hem + .58f, .19f, .172f, t), fl * .25f, 5)),
      R(-.08f, .172f, .152f, t),
      R(.2f, .163f, .128f, t),
      R(.33f, .182f, .132f, t, -.006f),
      R(.43f, .2f, .128f, t, -.004f),
      R(.5f, .198f, .117f, t),
      R(.55f, .13f, .09f, t),
      R(neck + .016f, .062f, .058f, t, .004f),
      R(neck + .004f, .05f, .048f, mul(t, .8f), .004f)};
    for (auto& r : s) if (abaya && r.y < .3f) r.back = .012f;
    loft(g, s, sides, q);
    tb.shirt = s;
    if (!q) {
      if (!abaya) {   // collar: Qatari stand with short points (white), plain mandarin band (cream); hidden front placket
        std::vector<Ring> c = {R(neck - .004f, .066f, .062f, mul(t, .95f), .004f), R(neck + .028f, .058f, .055f, t, .004f)};
        if (o.oi == 0) { c.push_back(R(neck + .022f, .064f, .061f, t, .004f)); c.push_back(Crease(R(neck - .002f, .072f, .069f, mul(t, .96f), .004f), .006f)); }
        else c.push_back(R(neck + .024f, .052f, .049f, mul(t, .85f), .004f));
        loft(g, c, 10, 0);
        placket(g, s, .30f, neck - .01f, .026f, mul(t, .9f), 4);
      } else g.box({0, .1f, frontZ(s, .1f, 0) - .001f}, {.006f, .5f, .004f}, mul(t, .55f), Cloth);   // abaya front edge
    }
  } else {
    Color b = o.bottom, t = o.top;
    bool tee = o.oi == 3;
    std::vector<Ring> p = {R(-.13f, 0, 0, b), R(-.11f, .12f, .085f, b), R(0.f, .17f, .12f, b), R(.11f, .16f, .112f, b)};
    loft(g, p, sides, q);
    std::vector<Ring> s;
    if (tee) s = {F(R(.04f, .162f, .114f, mul(t, .7f))), Fold(R(.03f, .178f, .128f, t), .02f, 5), Fold(R(.07f, .176f, .126f, t), .016f, 5)};
    else s = {R(.1f, .158f, .11f, t), Fold(R(.13f, .174f, .125f, t), .028f, 5)};
    for (Ring r : {R(.26f, .178f, .124f, t, -.004f), R(.38f, .19f, .128f, t, -.008f), R(.45f, .2f, .124f, t, -.004f),
                   R(.51f, .195f, .114f, t), R(.55f, .13f, .085f, t)}) s.push_back(r);
    if (tee) { s.push_back(R(neck + .012f, .066f, .06f, mul(t, .9f), .002f)); s.push_back(R(neck + .004f, .05f, .047f, mul(t, .75f), .002f)); }
    else s.push_back(R(neck + .004f, .055f, .052f, t, .002f));
    loft(g, s, sides, q);
    tb.shirt = s;
    if (!tee) {   // belt (polo: leather with a brass buckle; coverall: own cloth)
      Color bc = o.coverall ? mul(t, .7f) : Color{.2f, .12f, .07f};
      loft(g, {R(.081f, .166f, .116f, bc), R(.084f, .173f, .123f, bc), R(.112f, .173f, .123f, bc)}, sides, q);
      if (!q && !o.coverall) g.box({0, .097f, -.123f - .003f}, {.044f, .03f, .006f}, Color{.62f, .55f, .38f}, Cloth);
    }
    if (!q) {
      if (!tee) placket(g, s, .45f, neck - .005f, o.coverall ? .012f : .03f, mul(t, o.coverall ? .55f : .82f), 2);
      if (!tee) {   // knit polo collar / coverall point collar: stand and fall, points at the front
        Color cc = mul(t, o.coverall ? .92f : 1.08f);
        loft(g, {R(neck + .022f, .06f, .056f, cc, .004f), Crease(R(neck - .014f, .088f, .084f, mul(cc, .95f), .002f), o.coverall ? .012f : .008f)}, 10, 0);
      }
    }
  }
  // small crossbody bag: navy-polo walker (black sling, front left) and abaya (tan, front right, strap from under the shayla)
  if (o.oi == 4 || o.oi == 2) {
    const auto& s = tb.shirt; float side = o.oi == 4 ? -1.f : 1.f;
    Vec3 pc{side * .06f, .1f, frontZ(s, .1f, side * .06f) - (o.oi == 4 ? .027f : .03f)};
    if (!q) {
      std::vector<Vec3> path;
      float ys = o.oi == 4 ? .548f : .34f, xs = o.oi == 4 ? -side * .11f : -side * .13f;
      int seg = o.oi == 4 ? 2 : 4;
      for (int k = 0; k <= seg; k++) {
        float f = float(k) / float(seg), y = ys + (pc.y + .06f - ys) * f, x = xs + (pc.x + side * .07f - xs) * f;
        path.push_back({x, y, frontZ(s, y, x) - .005f});
      }
      g.pipe(path, .006f, mul(bag, .8f), Cloth, 4);
    }
    g.box(pc, {o.oi == 4 ? .15f : .17f, o.oi == 4 ? .095f : .12f, o.oi == 4 ? .045f : .05f}, bag, Cloth);
    if (!q && o.oi == 2) g.box(pc + Vec3{0, .035f, -.026f}, {.03f, .012f, .006f}, Color{.75f, .62f, .35f}, Cloth);
  }
  return tb;
}

// ---------------------------------------------------------------- legs (pivot at the hip, then the knee)
inline void thigh(Geo& g, const Look& o, int q) {
  Color b = o.bottom; float cr = o.oi == 3 ? .004f : 0;   // the dark trousers are pressed, jeans and coverall are not
  loft(g, {R(.035f, .072f, .08f, b), Crease(R(-.05f, .082f, .088f, b), cr), F(Crease(R(-.16f, .078f, .082f, b), cr)), Crease(R(-.3f, .068f, .071f, b, -.002f), cr),
           F(Crease(R(-.4f, .062f, .064f, b, -.003f), cr)), Fold(R(-.44f, .061f, .062f, b, -.004f), .015f, 4), R(-.468f, .05f, .052f, b, -.002f),
           F(R(-.49f, .028f, .03f, b)), R(-.497f, 0, 0, b)}, q ? 7 : 12, q);
}
inline void shin(Geo& g, const Look& o, int q) {
  int n = q ? 7 : 12;
  if (o.robe) {   // bare lower leg and ankle under the hem (sandals)
    Color k = o.skin;
    loft(g, {R(-.335f, .036f, .04f, k), Back(R(-.365f, .034f, .038f, k), .003f), F(R(-.393f, .03f, .033f, k)), Fold(R(-.415f, .029f, .031f, k), -.08f, 2),
             R(-.44f, .032f, .04f, k, .008f), R(-.455f, 0, 0, k, .01f)}, q ? 6 : 12, q);
    return;
  }
  Color b = o.bottom; float cr = o.oi == 3 ? .004f : 0;
  std::vector<Ring> r = {R(.04f, 0, 0, b), F(R(.032f, .03f, .032f, b)), R(.012f, .052f, .055f, b), Fold(R(-.02f, .058f, .06f, b), .015f, 4), F(Crease(R(-.12f, .056f, .059f, b), cr)),
                         Crease(R(-.25f, .053f, .056f, b), cr), F(Crease(R(-.34f, .051f, .054f, b), cr))};
  if (o.coverall) { Color rf{.78f, .79f, .76f}; for (Ring x : {R(-.3f, .052f, .055f, b), R(-.302f, .052f, .055f, rf), R(-.328f, .052f, .055f, rf), R(-.33f, .052f, .055f, b)}) { x.fine = true; r.push_back(x); } }
  for (Ring x : {F(Fold(R(-.395f, .053f, .057f, b, -.002f), .03f, 3)), Tilt(Back(R(-.425f, .054f, .06f, b), .006f), .014f), Tilt(Back(R(-.44f, .055f, .062f, mul(b, .9f)), .01f), .014f),
                 Tilt(Back(R(-.436f, .042f, .046f, mul(b, .4f)), .006f), .014f)}) r.push_back(x);
  std::sort(r.begin(), r.end(), [](const Ring& a, const Ring& c) { return a.y > c.y; });
  std::swap(r[r.size() - 1], r[r.size() - 2]);   // the lining lip goes back up inside the hem
  loft(g, r, n, q);
}
// Shoe or sandal on the foot pivot (ankle); sole flat at y = -kAnkle * 1.075, heel at +z, toe at -z.
inline void foot(Geo& g, const Look& o, int q, float ankle) {
  const float Y0 = -ankle * 1.075f;
  struct St { float z, w, yb, yt; bool fine; };
  auto slices = [&](const std::vector<St>& st, auto colourOf, float lift, int nPer) {
    // cross-section: top centre round to the bottom centre and back (x symmetric); explicit points at the sole line
    std::vector<std::vector<Vec3>> P; std::vector<std::vector<Color>> C;
    for (const St& s : st) {
      if (q && s.fine) continue;
      std::vector<Vec3> row; std::vector<Color> col;
      float h = s.yt - s.yb, sl = std::min(lift / std::max(h, 1e-4f), .9f);
      std::vector<std::pair<float, float>> half = {{0, 1}, {.55f, .96f}, {.86f, .8f}, {1, .5f}, {1, sl + .06f}, {1.04f, sl}, {1.02f, .03f}, {.82f, 0}};
      if (q) half = {{0, 1}, {.8f, .85f}, {1, .5f}, {1.02f, sl}, {.85f, 0}};
      std::vector<std::pair<float, float>> ring = half;
      ring.push_back({0, 0});
      for (int k = int(half.size()) - 1; k >= 1; k--) ring.push_back({-half[size_t(k)].first, half[size_t(k)].second});
      (void)nPer;
      for (auto [u, v] : ring) {
        Vec3 p{u * s.w, s.yb + v * h, s.z};
        if (s.w < 1e-6f) p = {0, s.yb + .5f * h, s.z};
        row.push_back(p); col.push_back(colourOf(v * h <= lift + 1e-5f ? 1 : 0, s));
      }
      P.push_back(std::move(row)); C.push_back(std::move(col));
    }
    grid(g, P, C, Cloth);
  };
  if (!o.robe) {
    bool sneaker = o.oi == 3; float soleT = sneaker ? .02f : o.coverall ? .016f : .011f;
    Color up = o.shoe, sole = sneaker ? Color{.8f, .8f, .78f} : o.coverall ? Color{.07f, .07f, .07f} : Color{.12f, .09f, .07f};
    std::vector<St> st = {{.084f, 0, Y0 + .012f, -.03f, false}, {.078f, .026f, Y0 + .002f, -.012f, true}, {.06f, .036f, Y0, 0, false}, {.03f, .041f, Y0, .006f, true},
                          {0, .043f, Y0 + .003f, 0, false}, {-.04f, .045f, Y0 + .005f, -.018f, true}, {-.08f, .048f, Y0 + .001f, -.036f, false}, {-.115f, .047f, Y0, -.048f, true},
                          {-.145f, .04f, Y0 + .003f, -.056f, false}, {-.163f, .028f, Y0 + .007f, -.062f, true}, {-.1725f, .012f, Y0 + .011f, -.064f, false}, {-.175f, 0, Y0 + .012f, -.06f, false}};
    slices(st, [&](int s, const St& x) { (void)x; return s ? sole : up; }, soleT, 0);
    return;
  }
  // sandals: thin leather sole, bare foot with a wide forefoot strap (Qatari na'al), dark straps for the abaya
  Color strap = o.shoe, sole = mul(o.shoe, .75f), k = o.skin;
  std::vector<St> ss = {{.08f, 0, Y0 + .004f, Y0 + .012f, false}, {.075f, .03f, Y0, Y0 + .014f, true}, {.04f, .042f, Y0, Y0 + .014f, false}, {-.06f, .05f, Y0, Y0 + .014f, false},
                        {-.13f, .05f, Y0 + .001f, Y0 + .014f, true}, {-.165f, .036f, Y0 + .004f, Y0 + .016f, false}, {-.178f, .016f, Y0 + .006f, Y0 + .017f, false}, {-.181f, 0, Y0 + .008f, Y0 + .016f, false}};
  slices(ss, [&](int, const St&) { return sole; }, 1, 0);
  const float Yf = Y0 + .013f;
  std::vector<St> fs = {{.072f, 0, Yf + .015f, -.035f, false}, {.066f, .024f, Yf, -.02f, true}, {.04f, .033f, Yf, .012f, false}, {0, .036f, Yf, .008f, true},
                        {-.025f, .039f, Yf, -.012f, false}, {-.028f, .041f, Yf, -.012f, false}, {-.075f, .046f, Yf, -.035f, false}, {-.078f, .044f, Yf, -.037f, false},
                        {-.12f, .044f, Yf, -.05f, true}, {-.152f, .036f, Yf, -.058f, false}, {-.166f, .02f, Yf + .002f, -.062f, false}, {-.17f, 0, Yf + .004f, -.064f, false}};
  slices(fs, [&](int, const St& x) { return x.z < -.026f && x.z > -.077f ? strap : k; }, 0, 0);
}

// ---------------------------------------------------------------- arms (pivot at the shoulder, then the elbow)
inline void upperArm(Geo& g, const Look& o, int q) {
  int n = q ? 7 : 12;
  Color s = o.sleeve;
  bool shortSleeve = !o.robe && !o.coverall;
  if (shortSleeve) {   // set-in sleeve with the shoulder cap; rolled hem; bare upper arm
    loft(g, {R(.04f, 0, 0, s, .004f), F(R(.032f, .032f, .034f, s, .004f)), R(.016f, .05f, .052f, s, .002f), F(R(-.004f, .057f, .057f, mul(s, .88f))), R(-.02f, .058f, .058f, s),
             F(R(-.06f, .057f, .056f, s)), Fold(R(-.11f, .054f, .054f, s), .02f, 3), Tilt(R(-.142f, .054f, .055f, s), .01f), F(Tilt(R(-.148f, .058f, .059f, mul(s, 1.03f)), .01f)),
             Tilt(R(-.16f, .056f, .057f, mul(s, .9f)), .01f), Tilt(R(-.164f, .045f, .046f, mul(s, .45f)), .01f)}, n, q);
    Color k = o.skin;
    loft(g, {R(-.13f, .04f, .042f, k), R(-.2f, .04f, .043f, k, .002f), F(R(-.255f, .035f, .036f, k)), R(-.285f, .034f, .034f, k), F(R(-.305f, .027f, .027f, k)), R(-.322f, 0, 0, k)}, q ? 6 : 12, q);
    return;
  }
  bool abaya = o.robe && !o.headcloth;
  float r0 = o.coverall ? .056f : abaya ? .066f : .062f, r1 = o.coverall ? .053f : abaya ? .07f : .06f, r2 = o.coverall ? .05f : abaya ? .072f : .058f;
  std::vector<Ring> r = {R(.042f, 0, 0, s, .004f), F(R(.034f, .034f, .036f, s, .004f)), R(.016f, .052f, .054f, s, .002f), F(R(-.006f, r0, r0, mul(s, o.robe ? .93f : .88f))),
                         R(-.03f, r0, r0, s), F(R(-.12f, r1, r1, s)), Fold(R(-.22f, r2, r2, s), .02f, 3), Back(Fold(R(-.27f, r2 * .97f, r2 * .97f, s), .05f, 4), .004f),
                         R(-.3f, r2 * .84f, r2 * .84f, s), F(R(-.325f, r2 * .5f, r2 * .5f, s)), R(-.336f, 0, 0, s)};
  if (o.coverall) { Color rf{.78f, .79f, .76f}; for (Ring x : {R(-.14f, r1, r1, s), R(-.142f, r1, r1, rf), R(-.166f, r1, r1, rf), R(-.168f, r1, r1, s)}) { x.fine = true; r.push_back(x); } }
  std::sort(r.begin(), r.end(), [](const Ring& a, const Ring& c) { return a.y > c.y; });
  loft(g, r, n, q);
}
inline void hand(Geo& g, const Look& o, int q, float y0) {
  Color k = o.skin;
  // palm to the thigh, fingers relaxed and curling forward; the thumb lies along the front edge (both hands)
  loft(g, {R(y0, .018f, .025f, k), R(-.27f, .02f, .031f, k, .001f), F(R(-.295f, .019f, .036f, k, .001f)), R(-.322f, .017f, .038f, k),
           F(R(-.345f, .0135f, .034f, mul(k, .96f), -.004f)), R(-.365f, .012f, .029f, mul(k, .94f), -.01f), F(R(-.382f, .0105f, .022f, mul(k, .94f), -.017f)),
           R(-.393f, .008f, .014f, mul(k, .94f), -.022f), R(-.397f, 0, 0, k, -.025f)}, q ? 6 : 12, q);
  if (q) return;
  auto mk = g.mark();
  loft(g, {R(.004f, .0135f, .014f, k), R(-.028f, .0125f, .012f, k), R(-.05f, .0105f, .0105f, k), R(-.062f, .008f, .008f, k), R(-.067f, 0, 0, k)}, 6, 0);
  g.transform(mk, {0, -.262f, -.02f}, 0, .62f, 0);
}
inline void forearm(Geo& g, const Look& o, int q) {
  int n = q ? 7 : 12;
  bool longSleeve = o.robe || o.coverall;
  if (!longSleeve) {
    Color k = o.skin;
    loft(g, {R(.035f, 0, 0, k), F(R(.025f, .026f, .028f, k)), R(.005f, .035f, .037f, k), R(-.04f, .037f, .041f, k), F(R(-.12f, .031f, .037f, k)), R(-.2f, .023f, .03f, k),
             R(-.245f, .019f, .026f, k), R(-.262f, 0, 0, k)}, q ? 6 : 12, q);
    hand(g, o, q, -.25f);
    return;
  }
  Color s = o.sleeve;
  bool abaya = o.robe && !o.headcloth;
  float e = o.coverall ? .048f : abaya ? .06f : .054f, w = o.coverall ? .04f : abaya ? .066f : .045f;
  Color cuff = abaya ? Color{.15f, .13f, .13f} : mul(s, .97f);
  float cuffF = o.coverall ? .06f : 0; int cuffL = o.coverall ? 7 : 0;
  loft(g, {R(.04f, 0, 0, s), F(R(.03f, .03f, .032f, s)), Fold(R(.008f, e, e + .002f, s), .05f, 4), F(Fold(R(-.05f, e - .003f, e, s), .03f, 5)), R(-.13f, (e + w) / 2, (e + w) / 2 + .002f, s),
           F(R(-.2f, w, w + .002f, s)), Fold(R(-.215f, w + .002f, w + .004f, cuff), cuffF, cuffL), Fold(R(-.245f, w + .002f, w + .004f, cuff), cuffF, cuffL),
           R(-.249f, w - .002f, w, mul(cuff, .85f)), R(-.247f, w - .012f, w - .01f, mul(s, .35f))}, n, q);
  hand(g, o, q, -.235f);
}
}  // namespace pearl::streetlife::kit::wc
