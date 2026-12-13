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

// Flower mounds behind the edging, as kit beds (Clump). Their mulch discs sit 4 to 10 mm under the bed's mulch.
// Layout 0 is the earlier one (about 2.5 m pitch, one or two rows stretched across the whole strip); layout 1 onwards
// (docs/BlossomSpacing.md) spends exactly the same number of mounds per flowering run, but packs a tight front row of
// near-kit-scale mounds behind the edging, stretches only the back rows towards the hedge, interlocks the rows and
// puts the mounds that collide with a pole, the disc or a trunk back into the largest open patch of the same run.
struct Clump { float s, d, yaw, sx, sy, sz, lift; uint8_t variant; };
// Things the mounds stay clear of, as station, offset and radius: the poles, the shaped topiary and the bed's trees.
struct Keep { float s, d, r; };
inline std::vector<Keep> keepOut(float treeClear = .55f) {
  std::vector<Keep> k;
  for (float s : kPoleS) k.push_back({s, kPoleD, kPoleClear});
  k.push_back({kLimitS, kLimitD, .28f});  // 170 mm disc base plus the outer leaves
  for (const Shaped& t : kShaped) k.push_back({t.s, middle(t.s), t.form ? .95f : .62f});
  for (const Tree& t : kTrees) if (t.d < 0) k.push_back({t.s, middle(t.s), treeClear});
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

// Flowering runs: consecutive bed steps whose centre is not clipped. Each run reaches the clipped pieces on both sides.
struct Run { int k, e; float a, b; Fill fill; };
inline std::vector<Run> runs() {
  std::vector<Run> out;
  const Steps st = steps();
  for (int k = 0; k < st.n;) {
    if (clipped(st.from + (k + .5f) * st.step)) { ++k; continue; }
    int e = k; while (e < st.n && !clipped(st.from + (e + .5f) * st.step)) ++e;
    const float a = st.from + k * st.step, b = st.from + e * st.step;
    out.push_back({k, e, a, b, zoneAt(.5f * (a + b)).fill});
    k = e;
  }
  return out;
}

// Layout 0: kit beds at about 2.5 m pitch in one or two staggered rows across the whole strip, each a slightly different
// length, height, width and heading. Kept verbatim for comparison in the native app and as the per-run mound budget.
inline void legacyRun(const Run& r, const std::vector<Keep>& keep, std::vector<Clump>& out) {
  const Steps st = steps();
  const float lo = st.from + .05f, hi = st.from + st.step * float(st.n) - .05f, front = frontFace();
  const int k = r.k; const float a = r.a, b = r.b; const Fill fill = r.fill;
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
}
inline std::vector<Clump> legacyClumps() {
  std::vector<Clump> out; const std::vector<Keep> keep = keepOut();
  for (const Run& r : runs()) legacyRun(r, keep, out);
  return out;
}

// ---- Layout 1 onwards (docs/BlossomSpacing.md)
// Flower footprint of a kit bed round its origin: its 80 bracts lie within 0.9 m along and 0.4 m across, plus the
// 6 cm bract, so a mound at scale (sx, sz) shows petals over an ellipse of 0.96 sx by 0.46 sz half axes.
inline constexpr float kPetalAlong = .96f, kPetalAcross = .46f;
// One layout as numbers, so the native app can try the variants side by side (PEARL_BLOSSOM_SPACING).
struct Spacing {
  int id;
  float budget;      // mounds per flowering run, times layout 0's count there (1: no new instances)
  float frontShare;  // share of the strip depth given to the front row (layout 0: an even split)
  float frontWeight; // mounds per metre of the front row against a back row (above 1: denser behind the edging)
  float frontTuck;   // how far the front row's leaves reach under the raised edging, metres
  float sxSpan;      // mound length as a share of its row pitch (petals interlock above 0.52)
  float backSzMax;   // cap on the across stretch of any mound, so petals stay credible
  float treeClear;   // mulch kept round the two bed trunks (layout 0: 0.55 m)
  float yellowLift;  // extra mound height for yellow (fuller marigold mounds), times sy
  int bunch;         // red-white: longest run of one colour along a row, mounds
};
inline constexpr Spacing kSpacings[] = {
  {0, 1.f, .5f, 1.f, 0.f, .58f, 2.2f, .55f, 1.f, 0},           // the earlier layout (legacyClumps)
  {1, 1.f, .40f, 1.5f, .18f, .62f, 2.3f, .42f, 1.17f, 2},      // default: denser front row, gaps repaired, short bunches
  {2, 1.f, .38f, 1.8f, .20f, .62f, 2.4f, .42f, 1.08f, 2},      // front row denser still, back row thinner and wider
  {3, 1.f, .45f, 1.25f, .16f, .60f, 2.3f, .42f, 1.08f, 2},     // milder: nearer layout 0's even split
  // Opt-in, instances only (each mound is two distance-band instances): BoulevardGardenTest's +420 site instance cap
  // (default +404) has to rise to about +440 for layout 4 and +470 for layout 5 before either can ship.
  {4, 1.3f, .40f, 1.5f, .18f, .62f, 2.2f, .42f, 1.08f, 2},     // 30% more mounds of the same kit
  {5, 1.6f, .40f, 1.5f, .18f, .64f, 2.0f, .42f, 1.08f, 2},     // 60% more mounds of the same kit
};
#ifndef PEARL_BLOSSOM_SPACING
#define PEARL_BLOSSOM_SPACING 1
#endif
inline const Spacing& spacing(int id = PEARL_BLOSSOM_SPACING) {
  for (const Spacing& s : kSpacings) if (s.id == id) return s;
  return kSpacings[1];
}

// Petal and leaf footprints of a mound contain a point of the bed (station, offset).
inline bool petalsOver(const Clump& c, float s, float d, float grow = 1.f) {
  const float ds = s - c.s, dd = d - c.d, cy = std::cos(c.yaw), sy = std::sin(c.yaw);
  const float u = ds * cy + dd * sy, v = -ds * sy + dd * cy, a = kPetalAlong * c.sx * grow, b = kPetalAcross * c.sz * grow;
  return (u * u) / (a * a) + (v * v) / (b * b) < 1.f;
}
inline bool keepAt(const std::vector<Keep>& keep, float s, float d) {
  for (const Keep& k : keep) if ((s - k.s) * (s - k.s) + (d - k.d) * (d - k.d) < k.r * k.r) return true;
  return false;
}
// Slides a mound clear of the keep-outs: along the bed either way, then across, then shortens it. False if no fit.
inline bool fitClear(Clump& c, const std::vector<Keep>& keep, float lo, float hi, float dMin, float dMax) {
  const Clump c0 = c;
  static constexpr float kAlongTry[] = {0, .15f, -.15f, .3f, -.3f, .45f, -.45f, .6f, -.6f};
  static constexpr float kAcrossTry[] = {0, -.2f, .2f};
  static constexpr float kShrink[] = {1.f, .85f, .72f, .6f};
  for (float sh : kShrink) for (float dd : kAcrossTry) for (float ds : kAlongTry) {
    c = c0; c.sx *= sh; c.sz *= sh < 1.f ? std::max(.75f, sh + .1f) : 1.f;
    c.s = std::clamp(c0.s + ds, lo + kAlong * c.sx, hi - kAlong * c.sx);
    c.d = std::clamp(c0.d + dd, dMin + kAcross * c.sz * .5f, dMax - halfAcross(c.yaw, c.sx, c.sz));
    if (std::none_of(keep.begin(), keep.end(), [&](const Keep& q) { return hits(c, q); })) return true;
  }
  c = c0; return false;
}

inline void spacedRun(const Run& r, const Spacing& L, const std::vector<Keep>& keep, int budget, std::vector<Clump>& out) {
  const Steps st = steps();
  const float lo = st.from + .05f, hi = st.from + st.step * float(st.n) - .05f, front = frontFace();
  const float a = r.a, b = r.b, back = front - kEdgeW + .15f;
  const bool yellow = r.fill == Yellow;
  const float kerbMax = front - .02f;   // leaves never over the kerb
  auto height = [&](uint32_t id) { return yellow ? rnd(id, 5, 1.08f, 1.38f) * L.yellowLift : rnd(id, 5, .92f, 1.22f); };
  // Strip behind the edging at a station (as layout 0) and whether it takes two rows.
  auto depth = [&](float s) { return back - hedgeFace(s); };
  auto twoRows = [&](float s) { return depth(s) > 1.7f; };
  float len1 = 0;
  for (float s = a + .25f; s < b; s += .5f) len1 += twoRows(s) ? .5f : 0.f;
  // A few mounds stay back for the open patches round the keep-outs (filled below); the rest split between the rows
  // by length, the front row weighted denser.
  const int reserve = std::clamp(budget / 8, 1, 2), rowBudget = budget - reserve;
  const float w0 = (b - a) * L.frontWeight, w1 = len1;
  const int n0 = std::clamp(int(std::lround(float(rowBudget) * w0 / std::max(1e-3f, w0 + w1))), 1, rowBudget);
  const int n1 = rowBudget - n0;
  std::vector<Clump> mine;
  for (int row = 0; row < 2; ++row) {
    const int n = row ? n1 : n0;
    if (n <= 0) continue;
    const float len = row ? len1 : b - a, P = len / float(n);
    // the back row only runs where the strip takes two rows: walk its stations through those stretches
    std::vector<float> stations;
    if (!row) for (int j = 0; j < n; ++j) stations.push_back(a + P * (float(j) + .5f));
    else {
      float acc = 0, next = P * .5f;
      for (float t = a + .05f; t < b && int(stations.size()) < n; t += .1f) {
        if (!twoRows(t)) continue;
        acc += .1f;
        if (acc >= next) { stations.push_back(t); next += P; }
      }
    }
    for (size_t j = 0; j < stations.size(); ++j) {
      const uint32_t id = uint32_t(r.k * 1000 + 500 + row * 100 + int(j));
      const float s0 = stations[j], D = depth(s0), two = twoRows(s0) ? 1.f : 0.f;
      const float rowW = two > 0 ? (row ? D * (1.f - L.frontShare) : D * L.frontShare) : D;
      Clump c{};
      c.s = s0 + rnd(id, 1, -.10f, .10f) * P;
      c.yaw = rnd(id, 2, -.10f, .10f);
      c.sx = std::min(P * L.sxSpan * rnd(id, 3, .94f, 1.06f), 2.2f);
      c.sz = std::min(rowW * rnd(id, 4, 1.42f, 1.58f) * (two > 0 ? 1.f : .8f), L.backSzMax);
      c.sy = height(id) * (row ? .97f : 1.f);
      // front row: leaves tucked under the edging; back row: centred in its share, reaching the hedge foot
      c.d = row ? back - D * L.frontShare - rowW * .5f : back + L.frontTuck - rowW * .5f * (two > 0 ? 1.f : .9f);
      c.d += rnd(id, 6, -.05f, .05f);
      c.d = std::min(c.d, kerbMax - halfAcross(c.yaw, c.sx, c.sz));
      c.lift = -kDisc * c.sy - rnd(id, 7, .004f, .010f);
      c.variant = 0;
      mine.push_back(c);
    }
  }
  // Clear of poles, the disc, topiary and trunks; a mound that cannot fit is respent below.
  std::vector<Clump> placed;
  for (Clump c : mine) {
    if (!fitClear(c, keep, lo, hi, hedgeFace(c.s) - .08f, kerbMax)) continue;
    placed.push_back(c);
  }
  // Open patches: the rest of the budget goes, one kit-scale or smaller mound at a time, to the 1.2 m window of the run with the
  // most bare cells (petal cover on a 10 cm grid from the front row's back to the hedge, keep-outs counted as covered).
  const int ns = int((b - a) / .1f), nd = 40;
  std::vector<uint8_t> bare(size_t(ns) * nd);
  auto cellSD = [&](int i, int j, float& s, float& d) {
    s = a + (float(i) + .5f) * .1f;
    const float d0 = back, d1 = hedgeFace(s) - .02f;
    d = d0 + (d1 - d0) * (float(j) + .5f) / float(nd);
  };
  auto refresh = [&]() {
    for (int i = 0; i < ns; ++i) for (int j = 0; j < nd; ++j) {
      float s, d; cellSD(i, j, s, d);
      bool cov = keepAt(keep, s, d);
      for (const Clump& c : placed) if (!cov && petalsOver(c, s, d)) cov = true;
      bare[size_t(i) * nd + j] = !cov;
    }
  };
  refresh();
  for (int guard = 0; int(placed.size()) < budget && guard < 3 * budget; ++guard) {
    int bestI = -1, best = 0; const int win = 12;
    for (int i = 0; i + win <= ns; i += 2) {
      int n = 0; for (int q = i; q < i + win; ++q) for (int j = 0; j < nd; ++j) n += bare[size_t(q) * nd + j];
      if (n > best) { best = n; bestI = i; }
    }
    if (bestI < 0 || best < win * nd / 10) break;   // under a tenth bare: the run is full
    // Candidate centres: the window's bare cells, nearest its bare centroid first; mounds from kit scale down to about
    // half (petals shrink with it, never grow), first one that clears every keep-out.
    std::vector<std::pair<float, float>> cand;
    float ss = 0, sd = 0;
    for (int q = bestI; q < bestI + win; ++q) for (int j = 0; j < nd; ++j) if (bare[size_t(q) * nd + j]) { float s, d; cellSD(q, j, s, d); cand.push_back({s, d}); ss += s; sd += d; }
    ss /= float(cand.size()); sd /= float(cand.size());
    std::sort(cand.begin(), cand.end(), [&](auto p, auto q) {
      return (p.first - ss) * (p.first - ss) + (p.second - sd) * (p.second - sd) < (q.first - ss) * (q.first - ss) + (q.second - sd) * (q.second - sd); });
    const uint32_t id = uint32_t(r.k * 1000 + 900 + guard);
    Clump c{};
    c.yaw = rnd(id, 2, -.12f, .12f); c.sy = height(id); c.lift = -kDisc * c.sy - rnd(id, 7, .004f, .010f); c.variant = 0;
    static constexpr float kFill[][2] = {{.85f, 1.15f}, {.7f, .95f}, {.58f, .78f}, {.5f, .66f}};
    bool ok = false;
    for (const auto& f : kFill) {
      for (size_t q = 0; q < cand.size() && !ok; q += 3) {
        c.s = cand[q].first; c.d = cand[q].second; c.sx = f[0] * rnd(id, 3, .94f, 1.06f); c.sz = f[1] * rnd(id, 4, .94f, 1.06f);
        c.d = std::min(c.d, kerbMax - halfAcross(c.yaw, c.sx, c.sz));
        c.d = std::max(c.d, hedgeFace(c.s) - .08f + kAcross * c.sz * .5f);
        c.s = std::clamp(c.s, lo + kAlong * c.sx, hi - kAlong * c.sx);
        ok = std::none_of(keep.begin(), keep.end(), [&](const Keep& k) { return hits(c, k); });
      }
      if (ok) break;
    }
    if (ok) { placed.push_back(c); refresh(); }
    else for (int q = bestI; q < bestI + win; ++q) for (int j = 0; j < nd; ++j) bare[size_t(q) * nd + j] = 0;   // no fit: leave it open
  }
  // Colours. Yellow throughout. Red and white: short alternating bunches along each row (one to L.bunch mounds), the
  // rows out of step so a white bunch sits beside red ones, as in the film's mixed beds.
  std::sort(placed.begin(), placed.end(), [](const Clump& p, const Clump& q) { return p.s < q.s; });
  int runLeft[3] = {0, 0, 0}; uint8_t cur[3] = {kWhite, kWhite, kRed};
  for (size_t i = 0; i < placed.size(); ++i) {
    Clump& c = placed[i];
    if (yellow) { c.variant = kYellow; continue; }
    const float rel = (back - c.d) / std::max(.5f, back - hedgeFace(c.s));
    const int band = rel < .33f ? 0 : rel < .66f ? 1 : 2;
    if (runLeft[band] <= 0) {
      cur[band] = cur[band] == kRed ? kWhite : kRed;
      runLeft[band] = 1 + int(hash01(uint32_t(r.k * 31 + band), uint32_t(i)) * float(std::max(1, L.bunch)));
    }
    c.variant = cur[band]; --runLeft[band];
  }
  out.insert(out.end(), placed.begin(), placed.end());
}

// The mounds of a layout: each flowering run spends exactly as many mounds as layout 0 placed there.
inline std::vector<Clump> clumps(const Spacing& L) {
  if (L.id == 0) return legacyClumps();
  std::vector<Clump> out;
  const std::vector<Keep> legacyKeep = keepOut(), keep = keepOut(L.treeClear);
  for (const Run& r : runs()) {
    std::vector<Clump> base; legacyRun(r, legacyKeep, base);
    spacedRun(r, L, keep, int(std::floor(float(base.size()) * L.budget + .5f)), out);
  }
  return out;
}
inline std::vector<Clump> clumps() { return clumps(spacing()); }
}  // namespace pearl::boulevardgarden::bloom
