#pragma once
// Pearl Boulevard west slip divider: the planting treatment of the slip-side half of the bed (docs/BoulevardGarden.md,
// "Bed planting"). Drive 23 boulevardRoll22 lampFit22 Q_7986..Q_8040 against the native lowbeam19 stills: the real bed
// alternates short clipped green with densely mounded bedding (red and white, then saturated yellow round the fifth pole,
// then red and white again), always backed by the boulevard-side hedge, with no bare mulch between them.
// Included by BoulevardGarden.hpp after its portable section, inside no namespace; private to Landscape.cpp and the
// BoulevardGarden tests. Pure functions of the slip frame, so the tests can rebuild the plan exactly.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <vector>
namespace pearl::boulevardgarden::bloom {

// What fills the slip side of the bed between its kerb and the boulevard-side hedge, by slip station.
enum Fill : uint8_t { Clipped, RedWhite, Yellow };
struct Zone { float s0, s1; Fill fill; float top; };   // top: clipped green height above the mulch, metres
inline constexpr Zone kZones[] = {
  {0.f, 195.5f, Clipped, .30f},      // Q_7986..Q_7995: short clipped green and the small tree
  {195.5f, 221.f, RedWhite, 0},      // Q_7998..Q_8007: red and white mounds round the speed disc and the s 206.4 pole
  {221.f, 242.5f, Clipped, .42f},    // Q_8010..Q_8019: hedge and the green shrub
  {242.5f, 268.5f, Yellow, 0},       // Q_8019..Q_8028: saturated yellow mounds round the fifth pole (s 254.3)
  {268.5f, 289.5f, Clipped, .46f},   // Q_8031..Q_8037: trimmed shrubs
  {289.5f, 1e9f, RedWhite, 0}};      // Q_8040..: red and white again round the s 298.8 pole
inline const Zone& zoneAt(float s) {
  for (const Zone& z : kZones) if (s < z.s1) return z;
  return kZones[std::size(kZones) - 1];
}

// The three bed poles of BoulevardLamps.hpp (stations and offset; the test checks they still match) and their clearance:
// the 0.28 m stem radius plus 0.30 m of open mulch round each plinth.
inline constexpr float kPoleS[] = {206.4f, 254.3f, 298.8f}, kPoleD = -3.98f, kPoleClear = .58f;

// The kit flower bed (makeBed, 2 x 1 m, colour 1 white, 2 yellow, 3 orange-red): leaf lumps reach 1.16 m along and
// 0.58 m across its origin, its mulch disc lies at y 0.03 and its lumps go below y 0.
inline constexpr float kAlong = 1.16f, kAcross = .58f, kDisc = .03f;
inline constexpr uint8_t kWhite = 1, kYellow = 2, kRed = 3;
// Vertex tints: red loses some green and blue so the orange-red reads as the real red; yellow loses blue (rich, not
// lemon); white stays white. The leaves under them stay green.
inline Color tint(uint8_t v) { return v == kYellow ? Color{1.03f, 1.f, .70f} : v == kRed ? Color{1.f, .76f, .86f} : Color{1.f, 1.f, 1.f}; }

// Bed planting steps along the curve: identical to the boulevard hedge pieces in BoulevardGarden.hpp.
struct Steps { float from, step; int n; };
inline Steps steps() {
  const auto p = bedPieces();
  const float from = p.front().s0 + kKerbW, to = p.back().s1 - kKerbW;
  const int n = int(std::ceil((to - from) / kPlant));
  return {from, (to - from) / n, n};
}
// Slip-side kerb's inner face and the boulevard hedge's inner flank at its foot (that hedge is centred at
// bedOuter + kKerbW + kHedgeW / 2 + 0.02 and flares to 1.03 of its half width).
inline float frontFace() { return bedInner() - kKerbW - .02f; }
inline float hedgeFace(float s) { return bedOuter(s) + kKerbW + .02f + kHedgeW * (.5f + .5f * 1.03f); }
inline bool clipped(float s) { return zoneAt(s).fill == Clipped; }

// Clipped green on the slip side of a step: the kit Abraj hedge stretched across from the kerb to 8 cm short of the
// boulevard hedge, at the zone's height. Width zero for a flowering step.
struct Low { float d, width, height; };
inline Low lowHedge(float s) {
  const Zone& z = zoneAt(s);
  if (z.fill != Clipped) return {0, 0, 0};
  const float w = frontFace() - hedgeFace(s) - .08f;
  return {frontFace() - .5f * w * 1.03f, w, z.top};
}

inline float hash01(uint32_t a, uint32_t b) {
  uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u;
  h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
  return float(h & 0xFFFFFFu) / 16777216.f;
}
inline float rnd(uint32_t a, uint32_t b, float lo, float hi) { return lo + (hi - lo) * hash01(a, b); }

// Kerb edging of each flowering run: the kit Abraj ribbon, one piece per bed step (2 m template doubled along, as the
// earlier rows), widened to a 0.7 m band and raised 1.6 to 2.0 times so the blooms stand off the mulch and tilt enough
// to read in perspective. Red and white is ribbon 0 as built; yellow is the white-and-pink ribbon 1 with its blue
// channel cut, which turns the white blooms rich yellow and the pink ones orange. Pieces open round the bed poles.
struct Edge { float s, len, d, sy, sz, lift; uint8_t ribbon; Color tint; };
inline constexpr float kEdgeW = .42f * 1.75f;   // ribbon template is 0.42 m across
inline std::vector<Edge> edges() {
  std::vector<Edge> out;
  const Steps st = steps();
  for (int k = 0; k < st.n; ++k) {
    const float s = st.from + (k + .5f) * st.step;
    const Zone& z = zoneAt(s);
    if (z.fill == Clipped) continue;
    float a = s - .5f * st.step, b = s + .5f * st.step;
    std::vector<std::pair<float, float>> parts{{a, b}};
    for (float p : kPoleS) {
      std::vector<std::pair<float, float>> next;
      for (auto [u, v] : parts) {
        if (p - kPoleClear - .05f > v || p + kPoleClear + .05f < u) { next.push_back({u, v}); continue; }
        if (p - kPoleClear - .05f - u > .3f) next.push_back({u, p - kPoleClear - .05f});
        if (v - (p + kPoleClear + .05f) > .3f) next.push_back({p + kPoleClear + .05f, v});
      }
      parts.swap(next);
    }
    for (auto [u, v] : parts) {
      const uint32_t id = uint32_t(7000 + k * 7 + int(u));
      Edge e{};
      e.s = .5f * (u + v); e.len = v - u + .02f;
      e.sy = rnd(id, 1, 1.6f, 2.0f); e.sz = 1.75f;
      e.d = frontFace() + .02f - .5f * kEdgeW;
      e.lift = -.02f * e.sy - .004f;
      e.ribbon = z.fill == Yellow ? 1 : 0;
      e.tint = z.fill == Yellow ? Color{1.f, .95f, .12f} : Color{1.f, 1.f, 1.f};
      out.push_back(e);
    }
  }
  return out;
}

// Flower mounds behind the edging: kit beds at about 2.4 m pitch in one or two staggered rows, each a slightly different length, height,
// width and heading, so the rows never read as lines. Their mulch discs sit 4 to 10 mm under the bed's mulch.
struct Clump { float s, d, yaw, sx, sy, sz, lift; uint8_t variant; };
// Things the mounds stay clear of, as station, offset and radius: the poles, the shaped topiary and the bed's trees.
struct Keep { float s, d, r; };
inline std::vector<Keep> keepOut() {
  std::vector<Keep> k;
  for (float s : kPoleS) k.push_back({s, kPoleD, kPoleClear});
  k.push_back({kLimitS, kLimitD, .28f});  // 170 mm disc base plus the outer leaves
  for (const Shaped& t : kShaped) k.push_back({t.s, middle(t.s), t.form ? .95f : .62f});
  for (const Tree& t : kTrees) if (t.d < 0) k.push_back({t.s, middle(t.s), .55f});
  return k;
}
// Half extents of a mound's leaf lumps across the slip, given its heading relative to the slip.
inline float halfAcross(float yaw, float sx, float sz) { return kAcross * sz * std::cos(yaw) + kAlong * sx * std::fabs(std::sin(yaw)); }
inline bool hits(const Clump& c, const Keep& k) {
  const float ds = k.s - c.s, dd = k.d - c.d, cy = std::cos(c.yaw), sy = std::sin(c.yaw);
  const float u = ds * cy + dd * sy, v = -ds * sy + dd * cy;
  const float a = kAlong * c.sx + k.r, b = kAcross * c.sz + k.r;
  return (u * u) / (a * a) + (v * v) / (b * b) < 1.f;
}

inline std::vector<Clump> clumps() {
  std::vector<Clump> out;
  const Steps st = steps();
  const std::vector<Keep> keep = keepOut();
  const float lo = st.from + .05f, hi = st.from + st.step * float(st.n) - .05f, front = frontFace();
  // Flowering runs: consecutive steps whose centre is not clipped. Each run reaches the clipped pieces on both sides.
  for (int k = 0; k < st.n;) {
    if (clipped(st.from + (k + .5f) * st.step)) { ++k; continue; }
    int e = k; while (e < st.n && !clipped(st.from + (e + .5f) * st.step)) ++e;
    const float a = st.from + k * st.step, b = st.from + e * st.step;
    const Fill fill = zoneAt(.5f * (a + b)).fill;
    const int m = std::max(1, int(std::lround((b - a) / 2.5f)));
    const float P = (b - a) / float(m);
    for (int row = 0; row < 3; ++row)
      for (int j = -1; j <= m; ++j) {
        const uint32_t id = uint32_t(k * 1000 + row * 100 + j + 1);
        Clump c{};
        c.s = a + P * (float(j) + .5f + (row % 2 ? .5f : 0.f) - (row == 2 ? .25f : 0.f)) + rnd(id, 1, -.22f, .22f);
        if (c.s < a - .25f || c.s > b + .25f) continue;   // ragged ends tuck into the clipped pieces
        const float back = front - kEdgeW + .15f, W = back - hedgeFace(c.s);   // behind the edging, overlapping it
        const int rows = W > 1.7f ? 2 : 1;
        if (row >= rows) continue;
        const float rowW = W / float(rows);
        c.yaw = rnd(id, 2, -.09f, .09f);
        c.sx = P * rnd(id, 3, .54f, .62f);
        c.sz = rowW * rnd(id, 4, 1.42f, 1.58f) * (rows == 1 ? .8f : 1.f);
        c.sy = fill == Yellow ? rnd(id, 5, 1.08f, 1.38f) : rnd(id, 5, .92f, 1.22f);
        c.d = back - rowW * (float(row) + .5f) + rnd(id, 6, -.05f, .05f);
        c.d = std::min(c.d, front - .02f - halfAcross(c.yaw, c.sx, c.sz));   // never over the kerb
        c.lift = -kDisc * c.sy - rnd(id, 7, .004f, .010f);
        // Red and white in bands that change every few metres; yellow throughout, with the odd paler mound.
        if (fill == Yellow) c.variant = kYellow;
        else c.variant = ((row + int((c.s - a) / 4.3f)) % 2) ? kWhite : kRed;
        // Clear of poles, topiary and trunks: slide along the bed, then shorten, else leave the gap open.
        bool ok = false;
        for (int t = 0; t < 7 && !ok; ++t) {
          const Keep* hit = nullptr;
          for (const Keep& q : keep) if (hits(c, q)) { hit = &q; break; }
          if (!hit) { ok = true; break; }
          if (t < 4) c.s += hit->s > c.s ? -.3f : .3f; else c.sx *= .78f;
        }
        if (!ok || c.sx < .3f) continue;
        c.s = std::clamp(c.s, lo + kAlong * c.sx, hi - kAlong * c.sx);
        if (std::any_of(keep.begin(), keep.end(), [&](const Keep& q) { return hits(c, q); })) continue;
        out.push_back(c);
      }
    k = e;
  }
  return out;
}
}  // namespace pearl::boulevardgarden::bloom
