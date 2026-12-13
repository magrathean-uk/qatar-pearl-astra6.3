#pragma once
// Large road underpass detail (Pearl Boulevard under the Abraj roundabout, ways 151542337 and 162348035).
// Portable C++20. Roads.cpp feeds the carriageway centre samples of a tunnel run;
// this header resamples them, finds the cut-and-cover portals and emits the wall profile, ceiling, portal
// headwalls, parapet rails, lamp runs, studs and service trays into chunked sinks. Design notes: docs/Underpass.md.
// The carriageway itself, its collision and its heights are never touched: every vertex here lies outside the
// carriageway edge (lateral offset >= half width) or above the clearance envelope.
#include "Pearl.hpp"
#include "RoadFaces.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pearl::underpass {

// Profile, metres. Heights h are above the road edge unless named absolute (y).
constexpr float kYOpen = -0.2f;     // trench run starts where the road drops below this (Roads kind 2)
constexpr float kYCover = -4.6f;    // cut-and-cover roof over road samples below this (unchanged datum)
constexpr float kSoffitY = -0.50f;  // ceiling underside, absolute (unchanged datum)
constexpr float kRoofTopY = -0.02f; // roof top, absolute (unchanged datum)
constexpr float kParapetY = 0.90f;  // open trench wall top, absolute (unchanged datum)
constexpr float kWallT = 0.35f;     // open wall thickness behind the edge; Terrain keeps clear to edge + 0.4
constexpr float kKerbH = 0.20f;     // raised maintenance walkway kerb
constexpr float kWalk = 0.80f;      // walkway width inside the covered section
constexpr float kToeH = 0.95f;      // battered barrier toe top above the road
constexpr float kToeRun = 0.12f;    // toe batter (horizontal run)
constexpr float kChamfer = 0.25f;   // cap seam cove between wall and ceiling
constexpr float kTileTop = 3.20f;   // light tile cladding band top above the road
constexpr float kTrayH = 3.42f;     // service tray / conduit height above the road
constexpr float kLampY = kSoffitY - kChamfer - 0.36f;  // luminaire centre, absolute; top clears bridge soffits at -0.95
constexpr float kTaper = 8.f;       // walkway and cove grow over this distance inside each portal
constexpr float kStepOpen = 8.f, kStepCover = 4.f;  // segments are straight between source rows; extra rows only carry the portal taper
constexpr float kLampNear = 3.0f, kLampFar = 6.0f, kThreshold = 24.f;  // denser threshold zone at each portal
constexpr float kPanelCover = 3.0f, kPanelOpen = 6.0f, kCeilPanel = 10.f, kStud = 6.f, kPost = 3.0f;

// open[0] left, open[1] right: another carriageway continues beyond that edge (merge or diverge), so no wall there
struct Sample { Vec3 c, r; float hw = 3, s = 0; bool tunnel = false; bool open[2] = {false, false}; };  // centre at road level, right unit, half width
struct Sec { Vec3 c, r; float hw, s; bool covered; float inside; bool open[2] = {false, false}; };  // inside: distance to the nearest portal (covered only)

struct Tally { int runs = 0, portals = 0, lamps = 0, studs = 0, panels = 0, posts = 0; size_t tris = 0; };
inline Tally& tally() { static Tally t; return t; }

inline float smooth01(float x) { x = std::clamp(x, 0.f, 1.f); return x * x * (3 - 2 * x); }
inline float hash01(int a, int b) {
  uint32_t x = uint32_t(a) * 73856093U ^ uint32_t(b) * 19349663U; x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
  return float(x & 0xffffff) / float(0xffffff);
}
inline Vec3 lerpv(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
inline Sec lerps(const Sec& a, const Sec& b, float t) {
  Sec q = a; q.c = lerpv(a.c, b.c, t); Vec3 r = lerpv(a.r, b.r, t); float l = std::hypot(r.x, r.z); q.r = l > 1e-6f ? Vec3{r.x / l, 0, r.z / l} : a.r;
  q.hw = a.hw + (b.hw - a.hw) * t; q.s = a.s + (b.s - a.s) * t; q.inside = a.inside + (b.inside - a.inside) * t;
  for (int k = 0; k < 2; k++) q.open[k] = a.open[k] || b.open[k];  // a wall needs both ends closed
  return q;
}

// Walkway width and cove at a section: zero in the open trench, growing over kTaper inside each portal.
inline float walkAt(const Sec& q) { return q.covered ? kWalk * smooth01(q.inside / kTaper) : 0.f; }
inline float coveAt(const Sec& q) { return q.covered ? kChamfer * smooth01(q.inside / 2.f) : 0.f; }
inline float faceAt(const Sec& q) { return walkAt(q) + kToeRun; }  // wall face offset beyond the edge
inline float topAt(const Sec& q) { return q.covered ? kSoffitY : kParapetY; }

// Runs of consecutive tunnel samples below kYOpen, extended to the exact crossing, resampled to kStep*, with the
// cut-and-cover portal inserted twice (open profile, covered profile) at the interpolated kYCover crossing.
inline std::vector<std::vector<Sec>> runs(const std::vector<Sample>& in) {
  std::vector<std::vector<Sec>> out;
  auto sec = [](const Sample& a) { return Sec{a.c, a.r, a.hw, a.s, a.c.y < kYCover, 0.f, {a.open[0], a.open[1]}}; };
  auto at = [&](size_t i, size_t j, float y) {  // crossing of y between samples i and j
    float t = std::clamp((y - in[i].c.y) / (in[j].c.y - in[i].c.y + 1e-9f), 0.f, 1.f);
    Sec q = lerps(sec(in[i]), sec(in[j]), t); return q; };
  size_t i = 0;
  while (i < in.size()) {
    if (!(in[i].tunnel && in[i].c.y < kYOpen)) { i++; continue; }
    size_t j = i; while (j + 1 < in.size() && in[j + 1].tunnel && in[j + 1].c.y < kYOpen) j++;
    std::vector<Sec> base;
    if (i > 0 && in[i - 1].c.y >= kYOpen) { Sec q = at(i - 1, i, kYOpen); q.covered = false; base.push_back(q); }
    for (size_t k = i; k <= j; k++) base.push_back(sec(in[k]));
    if (j + 1 < in.size() && in[j + 1].c.y >= kYOpen) { Sec q = at(j, j + 1, kYOpen); q.covered = false; base.push_back(q); }
    i = j + 1;
    if (base.size() < 2) continue;
    std::vector<Sec> run; run.push_back(base[0]);
    for (size_t k = 0; k + 1 < base.size(); k++) {
      const Sec &A = base[k], &B = base[k + 1];
      std::vector<float> cuts{0.f, 1.f}; float tp = -1;
      if (A.covered != B.covered) { tp = std::clamp((kYCover - A.c.y) / (B.c.y - A.c.y + 1e-9f), 0.f, 1.f); cuts.push_back(tp); }
      float len = std::hypot(B.c.x - A.c.x, B.c.z - A.c.z);
      int n = std::max(1, int(std::ceil(len / ((A.covered || B.covered) ? kStepCover : kStepOpen))));
      for (int q = 1; q < n; q++) cuts.push_back(float(q) / float(n));
      std::sort(cuts.begin(), cuts.end());
      for (size_t q = 1; q < cuts.size(); q++) {
        float t = cuts[q]; if (t - cuts[q - 1] < 1e-4f && t != tp) continue;
        Sec m = lerps(A, B, t);
        if (t == tp) {  // portal: the profile on the A side, then the B side, at the same place
          Sec o = m; o.covered = A.covered; run.push_back(o); m.covered = B.covered; run.push_back(m);
          continue;
        }
        m.covered = (tp >= 0 && t > tp) || t == 1.f ? B.covered : A.covered;
        run.push_back(m);
      }
    }
    // distance inside from the nearest portal (or run end that is still covered: none, treat as deep)
    std::vector<float> portals;
    for (size_t k = 0; k + 1 < run.size(); k++) if (run[k].covered != run[k + 1].covered) portals.push_back(run[k].s);
    for (Sec& q : run) {
      float d = 1e9f; for (float p : portals) d = std::min(d, std::fabs(q.s - p));
      q.inside = q.covered ? (portals.empty() ? 1e3f : d) : 0.f;
    }
    out.push_back(std::move(run));
  }
  return out;
}

// Lamp positions (arc length) for one covered stretch [a, b] with portals at the given ends: dense threshold zone.
inline std::vector<float> lampStations(float a, float b, bool portalA, bool portalB) {
  std::vector<float> s;
  auto fill = [&](float from, float to, float dir, bool portal) {
    float x = from + dir * 1.5f, run = 1.5f;
    while (dir * (to - x) > 0.4f) { s.push_back(x); float step = portal && run < kThreshold ? kLampNear : kLampFar; x += dir * step; run += step; }
  };
  const float mid = 0.5f * (a + b);
  if (portalA && portalB) { fill(a, mid, 1.f, true); fill(b, mid, -1.f, true); }
  else if (portalB) fill(b, a, -1.f, true);
  else fill(a, b, 1.f, portalA);
  std::sort(s.begin(), s.end());
  return s;
}

// ---------- emission ----------
template <class SinkT> struct Out {
  SinkT& s;
  static Vertex vx(Vec3 p, Vec3 n, float u, float v, Color c, Material m) { return Vertex{p, n, u, v, c, uint32_t(m)}; }
  void tri(Mesh& m, uint32_t a, uint32_t b, uint32_t c) {
    Vec3 fn = cross(m.v[b].p - m.v[a].p, m.v[c].p - m.v[a].p);
    if (dot(fn, fn) < 1e-7f) return;
    Vec3 ns = m.v[a].n + m.v[b].n + m.v[c].n;
    if (dot(fn, ns) < 0) std::swap(b, c);
    m.i.push_back(a); m.i.push_back(b); m.i.push_back(c); tally().tris++;
  }
  // quad a b c d (any winding), flat normal n, uv from (u0,v0)-(u1,v1)
  void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, Color col, Material mt, float u0 = 0, float u1 = 1, float v0 = 0, float v1 = 1) {
    Mesh& m = s.at((a + c) * 0.5f); uint32_t k = uint32_t(m.v.size());
    m.v.push_back(vx(a, n, u0, v0, col, mt)); m.v.push_back(vx(b, n, u1, v0, col, mt));
    m.v.push_back(vx(c, n, u1, v1, col, mt)); m.v.push_back(vx(d, n, u0, v1, col, mt));
    tri(m, k, k + 1, k + 2); tri(m, k, k + 2, k + 3);
  }
  // quad with per-edge colours (row A colour ca, row B colour cb) for soft gradients
  void quad2(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, Color ca, Color cb, Material mt, float u0, float u1, float v0, float v1) {
    Mesh& m = s.at((a + c) * 0.5f); uint32_t k = uint32_t(m.v.size());
    m.v.push_back(vx(a, n, u0, v0, ca, mt)); m.v.push_back(vx(b, n, u1, v0, ca, mt));
    m.v.push_back(vx(c, n, u1, v1, cb, mt)); m.v.push_back(vx(d, n, u0, v1, cb, mt));
    tri(m, k, k + 1, k + 2); tri(m, k, k + 2, k + 3);
  }
  void box(Vec3 c, Vec3 X, Vec3 Y, Vec3 Z, Vec3 h, Color col, Material mt, bool skipBack = false) {  // X along, Y up-ish, Z out of wall
    Vec3 ax[3] = {X, Y, Z}; float hh[3] = {h.x, h.y, h.z};
    for (int f = 0; f < 3; f++) for (int sg = -1; sg <= 1; sg += 2) {
      if (skipBack && f == 2 && sg > 0) continue;
      Vec3 N = ax[f] * float(sg), A = ax[(f + 1) % 3] * hh[(f + 1) % 3], B = ax[(f + 2) % 3] * hh[(f + 2) % 3], o = c + N * hh[f];
      quad(o - A - B, o + A - B, o + A + B, o - A + B, N, col, mt, 0, 2 * hh[(f + 1) % 3], 0, 2 * hh[(f + 2) % 3]);
    }
  }
};

struct Look {
  Color kerb{0.80f, 0.79f, 0.76f}, walk{0.74f, 0.72f, 0.68f}, toe{0.67f, 0.665f, 0.64f}, tile{0.86f, 0.845f, 0.80f},
        upper{0.79f, 0.78f, 0.75f}, cove{0.56f, 0.55f, 0.53f}, ceil{0.74f, 0.72f, 0.68f}, joint{0.42f, 0.41f, 0.40f},
        open{0.78f, 0.77f, 0.73f}, coping{0.93f, 0.90f, 0.82f}, head{0.81f, 0.80f, 0.76f}, rail{0.93f, 0.93f, 0.91f},
        housing{0.50f, 0.51f, 0.52f}, lamp{1.0f, 0.80f, 0.52f}, stud{0.80f, 0.64f, 0.30f}, tray{0.58f, 0.59f, 0.60f};
};

// Graduated interior shade: daylight at the portal fading over ~25 m, warm pools near the lamp row.
inline float depthShade(const Sec& q) { return q.covered ? 1.f - 0.16f * smooth01(q.inside / 25.f) : 1.f; }
// Warm pool along the lamp rows: full once the run is lit, fading in over the dark-adaptation threshold.
inline float poolAt(const Sec& q) { return q.covered ? 0.45f + 0.55f * smooth01((q.inside - 2.f) / kThreshold) : 0.f; }
inline Color warm(Color c, float k, float pool) {  // shade then warm lift
  return Color{c.x * k * (1 + 0.16f * pool), c.y * k * (1 + 0.11f * pool), c.z * k * (1 + 0.03f * pool)};
}

// One tunnel run: walls on both sides, ceiling, headwalls, rails and fixtures.
// Rows of vertices joined into quads where link[j] is set and use[k] allows segment k; a row is shared by both of its
// segments when they land in the same chunk (the road layer budget is counted in bytes).
template <class SinkT> void stripRows(Out<SinkT>& o, const std::vector<std::vector<Vertex>>& rows, const std::vector<char>& link, const std::vector<char>& use) {
  Mesh* last = nullptr; uint32_t base = 0;
  for (size_t k = 0; k + 1 < rows.size(); k++) {
    if (!use[k]) { last = nullptr; continue; }
    const auto &A = rows[k], &B = rows[k + 1]; Mesh& m = o.s.at((A[0].p + B[0].p) * 0.5f);
    uint32_t a0 = base;
    if (&m != last) { a0 = uint32_t(m.v.size()); m.v.insert(m.v.end(), A.begin(), A.end()); }
    uint32_t b0 = uint32_t(m.v.size()); m.v.insert(m.v.end(), B.begin(), B.end());
    for (size_t j = 0; j + 1 < A.size(); j++) if (link[j]) { o.tri(m, a0 + j, a0 + j + 1, b0 + j + 1); o.tri(m, a0 + j, b0 + j + 1, b0 + j); }
    last = &m; base = b0;
  }
}

// One tunnel run: walls on both sides, ceiling, headwalls, rails and fixtures.
template <class SinkT> void build(SinkT& structure, SinkT& fixtures, const std::vector<Sec>& run, uint32_t seed,
                                 roads_detail::RoadFaces faces = {}, bool (*railMoved)(Vec3, Vec3) = nullptr) {
  if (run.size() < 2) return;
  Out<SinkT> S{structure}, F{fixtures}; Look L; Tally& T = tally(); T.runs++;
  const Vec3 up{0, 1, 0};
  auto VX = [](Vec3 p, Vec3 n, float u, float v, Color c, Material m) { return Vertex{p, n, u, v, c, uint32_t(m)}; };
  std::vector<float> lamps;
  for (size_t k = 0; k < run.size();) {
    if (!run[k].covered) { k++; continue; }
    size_t j = k; while (j + 1 < run.size() && run[j + 1].covered) j++;
    auto st = lampStations(run[k].s, run[j].s, k > 0, j + 1 < run.size()); lamps.insert(lamps.end(), st.begin(), st.end());
    k = j + 1;
  }
  auto secAt = [&](float s) {
    for (size_t k = 0; k + 1 < run.size(); k++) if (run[k].s <= s && run[k + 1].s >= s && run[k + 1].s > run[k].s)
      return lerps(run[k], run[k + 1], (s - run[k].s) / (run[k + 1].s - run[k].s));
    return run.back(); };
  auto segUse = [&](int si) { std::vector<char> u(run.size(), 1);
    for (size_t k = 0; k + 1 < run.size(); k++) u[k] = !(run[k].open[si] || run[k + 1].open[si]) && std::hypot(run[k + 1].c.x - run[k].c.x, run[k + 1].c.z - run[k].c.z) > 1e-4f;
    return u; };

  for (int side = -1; side <= 1; side += 2) {
    const int si = side > 0 ? 1 : 0;
    struct Prof { Vec3 p[9]; Vec3 n; Sec q; float shade, pool; };
    std::vector<Prof> P; std::vector<std::vector<Vertex>> rows;
    for (const Sec& q : run) {
      Prof f; f.q = q; f.n = q.r * float(side);
      Vec3 E = q.c + f.n * q.hw; float y0 = q.c.y, top = topAt(q), w = walkAt(q), face = faceAt(q), ch = coveAt(q);
      auto at = [&](float o, float y) { Vec3 p = E + f.n * o; p.y = y; return p; };
      float toe = std::min(y0 + kToeH, top - ch - 0.05f), tile = q.covered ? std::clamp(y0 + kTileTop, toe, top - ch) : top;
      f.p[0] = at(0, y0); f.p[1] = at(0, y0 + kKerbH); f.p[2] = at(w, y0 + kKerbH); f.p[3] = at(face, toe);
      f.p[4] = at(face, tile); f.p[5] = at(face, top - ch); f.p[6] = at(face - ch, top);
      float back = q.covered ? face - ch : kWallT;  // open: coping to the original wall back, never wider
      f.p[7] = at(back, top); f.p[8] = at(back, q.covered ? top : -0.4f);
      f.shade = depthShade(q); f.pool = poolAt(q);
      Vec3 in = -f.n, toeN = unit(in + up * 0.16f), coveN = unit(in - up); float a = q.s, sh = f.shade;
      float var = 1.f + 0.04f * (hash01(int(std::floor(q.s / kPanelCover)), int(seed) * 2 + si) - 0.5f) * 2.f;
      Color tileC = q.covered ? L.tile * (var * sh) : L.open * var, upperC = warm(L.upper, sh, f.pool), coveC = warm(L.cove, sh, f.pool);
      Material tileM = q.covered ? Tile : Concrete;
      rows.push_back({VX(f.p[0], in, a, f.p[0].y, L.kerb * sh, Concrete), VX(f.p[1], in, a, f.p[1].y, L.kerb * sh, Concrete),
                      VX(f.p[1], up, a, 0, L.walk * sh, Pavers), VX(f.p[2], up, a, w, L.walk * sh, Pavers),
                      VX(f.p[2], toeN, a, 0, L.toe * sh, Concrete), VX(f.p[3], toeN, a, 0.75f, L.toe * sh, Concrete),
                      VX(f.p[3], in, a, f.p[3].y, tileC, tileM), VX(f.p[4], in, a, f.p[4].y, tileC, tileM),
                      VX(f.p[4], in, a, f.p[4].y, upperC, Concrete), VX(f.p[5], in, a, f.p[5].y, upperC, Concrete),
                      VX(f.p[5], coveN, a, 0, coveC, Concrete), VX(f.p[6], coveN, a, ch, coveC, Concrete),
                      VX(f.p[6], up, a, 0, L.coping, Stucco), VX(f.p[7], up, a, kWallT, L.coping, Stucco),
                      VX(f.p[7], f.n, a, f.p[7].y, L.open, Concrete), VX(f.p[8], f.n, a, f.p[8].y, L.open, Concrete)});
      P.push_back(f);
    }
    auto use = segUse(si);
    stripRows(S, rows, {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1}, use);
    // The wall panels and joints share the mesh's merge and duplicate-portal mask.
    for (size_t k = 0; k + 1 < P.size(); k++) {
      if (!use[k]) continue;
      const Prof &A = P[k], &B = P[k + 1]; bool open = !A.q.covered; float pl = open ? kPanelOpen : kPanelCover;
      // From the top of the battered toe to the start of the cove. These
      // edges share x,z, including where the maintenance walkway widens.
      faces.add(A.p[5],B.p[5],A.p[3].y,B.p[3].y);
      if (open) faces.add(A.p[7],B.p[7],A.p[8].y,B.p[8].y);
      // Tension joints (panel ends) and the tile course line: 20 mm dark strips, 3 mm proud.
      Vec3 inward = -A.n, j = inward * 0.003f;
      for (float x = std::ceil(A.q.s / pl) * pl; x < B.q.s; x += pl) {
        float t = (x - A.q.s) / (B.q.s - A.q.s);
        Vec3 a0 = lerpv(A.p[3], B.p[3], t), top = lerpv(open ? A.p[6] : A.p[4], open ? B.p[6] : B.p[4], t), along = unit(Vec3{B.p[3].x - A.p[3].x, 0, B.p[3].z - A.p[3].z}) * 0.01f;
        F.quad(a0 - along + j, a0 + along + j, top + along + j, top - along + j, inward, L.joint, Concrete); T.panels++;
      }
    }
    {
      std::vector<std::vector<Vertex>> cl; std::vector<char> cu;
      for (size_t k = 0; k < P.size(); k++) { Vec3 m = lerpv(P[k].p[3], P[k].p[4], 0.5f) - P[k].n * 0.003f; Vec3 in = -P[k].n;
        cl.push_back({VX(m - up * 0.008f, in, 0, 0, L.joint, Concrete), VX(m + up * 0.008f, in, 0, 0, L.joint, Concrete)});
        cu.push_back(k + 1 < P.size() && use[k] && P[k].q.covered && P[k + 1].q.covered); }
      stripRows(F, cl, {1}, cu);
    }
    // close the profile where the trench meets street level (ramp tops)
    for (int endI = 0; endI < 2; endI++) {
      const Prof& f = endI ? P.back() : P.front(); const Prof& g = endI ? P[P.size() - 2] : P[1];
      if (f.q.covered || f.q.open[si]) continue;
      Vec3 tn = f.q.c - g.q.c; tn.y = 0; float l = std::hypot(tn.x, tn.z); if (l < 1e-4f) continue; tn = tn / l;
      Vec3 foot = f.p[0]; foot.y = f.p[8].y;
      Vec3 ring[7] = {foot, f.p[0], f.p[1], f.p[3], f.p[5], f.p[7], f.p[8]};
      // At the trench lip the cap has a sloping toe and a level coping.
      faces.add(f.p[1],f.p[3],foot.y,foot.y);
      faces.add(f.p[5],f.p[7],foot.y,f.p[8].y);
      Mesh& m = S.s.at(f.p[0]); uint32_t b = uint32_t(m.v.size());
      for (Vec3 p : ring) m.v.push_back(VX(p, tn, dot(p, f.n), p.y, L.open, Concrete));
      for (uint32_t q = 0; q + 2 < 7; q++) S.tri(m, b + 6, b + q, b + q + 1);
    }
    // luminous studs on the walkway kerb face
    for (float s = std::ceil(run.front().s / kStud) * kStud; s <= run.back().s; s += kStud) {
      Sec q = secAt(s); if (!q.covered || q.inside < 1.f || q.open[si]) continue;
      Vec3 n = q.r * float(side), E = q.c + n * q.hw - n * 0.004f; E.y = q.c.y + 0.10f;
      Vec3 t = unit(cross(up, n)) * 0.05f;
      F.quad(E - t - up * 0.02f, E + t - up * 0.02f, E + t + up * 0.02f, E - t + up * 0.02f, -n, L.stud, Lamp);
      T.studs++;
    }
    // service tray (right wall) or conduit (left wall): continuous, below the lamp row, past the walkway taper
    {
      std::vector<std::vector<Vertex>> tr; std::vector<char> tu;
      for (size_t k = 0; k < run.size(); k++) {
        const Sec& q = run[k]; Vec3 n = q.r * float(side), W = q.c + n * (q.hw + faceAt(q)); W.y = std::min(q.c.y + kTrayH, kLampY - 0.07f - 0.30f);
        float d = side > 0 ? 0.24f : 0.08f, hh = side > 0 ? 0.09f : 0.07f; Vec3 Wb = W - n * d;
        tr.push_back({VX(W, -up, 0, 0, L.tray * 0.8f, Metal), VX(Wb, -up, 0, d, L.tray * 0.8f, Metal), VX(Wb, -n, 0, 0, L.tray, Metal), VX(Wb + up * hh, -n, 0, hh, L.tray, Metal)});
        tu.push_back(k + 1 < run.size() && use[k] && q.covered && run[k + 1].covered && q.inside >= kTaper && run[k + 1].inside >= kTaper);
      }
      stripRows(F, tr, {1, 0, 1}, tu);
    }
    // lamp run: wall-mounted luminaires under the cove, warm downward lens; housing faces that can be seen only
    for (float s : lamps) {
      // past the walkway taper: the wall face is straight there, so the housing sits flush on it
      Sec q = secAt(s); if (!q.covered || q.open[si] || q.inside < kTaper) continue;
      Vec3 n = q.r * float(side), X = unit(cross(n, up)), Z = -n;
      float face = faceAt(q), ch = coveAt(q);
      Vec3 c = q.c + n * (q.hw + face - 0.13f); c.y = kLampY + (kChamfer - ch);
      // only beyond the carriageway edge and above the walkway headroom: never in the traffic envelope
      if (face - 0.26f < 0.05f || c.y - 0.07f < q.c.y + 3.0f) continue;
      const float hx = 0.30f, hy = 0.07f, hz = 0.13f;
      Vec3 f0 = c + Z * hz;
      F.quad(f0 - X * hx - up * hy, f0 + X * hx - up * hy, f0 + X * hx + up * hy, f0 - X * hx + up * hy, Z, L.housing, Metal);
      for (int e = -1; e <= 1; e += 2) { Vec3 e0 = c + X * (hx * e);
        F.quad(e0 - Z * hz - up * hy, e0 + Z * hz - up * hy, e0 + Z * hz + up * hy, e0 - Z * hz + up * hy, X * float(e), L.housing, Metal); }
      Vec3 lc = c - up * hy;
      F.quad(lc - X * hx - Z * hz, lc + X * hx - Z * hz, lc + X * hx + Z * hz, lc - X * hx + Z * hz, -up, L.lamp, Lamp);
      T.lamps++;
    }
    // light horizontal rails on the open parapet coping: two flat bars on posts
    {
      std::vector<std::vector<Vertex>> rl; std::vector<char> ru; std::vector<std::pair<Vec3, Vec3>> line; const float r = 0.022f;
      for (size_t k = 0; k < run.size(); k++) {
        const Sec& q = run[k]; Vec3 n = q.r * float(side), c = q.c + n * (q.hw + 0.5f * (faceAt(q) + kWallT)); c.y = kParapetY;
        std::vector<Vertex> row;
        for (float hh : {0.30f, 0.56f}) { Vec3 b = c + up * hh;
          for (Vertex v : {VX(b + up * r - n * r, up, 0, 0, L.rail, Metal), VX(b + up * r + n * r, up, 0, 0, L.rail, Metal),
                           VX(b - n * r + up * r, -n, 0, 0, L.rail, Metal), VX(b - n * r - up * r, -n, 0, 0, L.rail, Metal)}) row.push_back(v); }
        rl.push_back(row);
        bool ok = k + 1 < run.size() && use[k] && !q.covered && !run[k + 1].covered;
        if (ok && railMoved && railMoved(c,n)) ok=false;
        ru.push_back(ok);
        if (!q.covered && !q.open[si]) line.push_back({c, n});
      }
      stripRows(F, rl, {1, 0, 1, 0, 1, 0, 1}, ru);
      float acc = 0, last = -1e9f;
      for (size_t k = 0; k < line.size(); k++) {
        if (k) acc += std::hypot(line[k].first.x - line[k - 1].first.x, line[k].first.z - line[k - 1].first.z);
        if (k && acc - last < kPost && k + 1 < line.size()) continue;
        if (k && acc - last > 3 * kPost) { acc = 0; last = 0; }  // a new rail stretch
        last = acc; Vec3 nn = line[k].second, X = unit(cross(nn, up)), b = line[k].first;
        if (railMoved && railMoved(b,nn)) continue;  // preserve post spacing on the other approach
        // two faces (road side and along): rendered two sided, the post reads as a solid 50 mm square tube
        F.quad(b - X * 0.025f - nn * 0.025f, b + X * 0.025f - nn * 0.025f, b + X * 0.025f - nn * 0.025f + up * 0.6f, b - X * 0.025f - nn * 0.025f + up * 0.6f, -nn, L.rail, Metal);
        F.quad(b - X * 0.025f - nn * 0.025f, b - X * 0.025f + nn * 0.025f, b - X * 0.025f + nn * 0.025f + up * 0.6f, b - X * 0.025f - nn * 0.025f + up * 0.6f, -X, L.rail, Metal);
        T.posts++;
      }
    }
  }
  // ceiling: soffit with warm edges along both lamp rows and a darker crown, roof top at the unchanged width
  {
    std::vector<std::vector<Vertex>> cr; std::vector<char> cu;
    for (size_t k = 0; k < run.size(); k++) {
      const Sec& q = run[k]; float e = q.hw + faceAt(q) - coveAt(q), l = q.open[0] ? q.hw : e, r = q.open[1] ? q.hw : e;
      float xs[5] = {-l, -0.55f * q.hw, 0, 0.55f * q.hw, r}, sh = depthShade(q), pl = poolAt(q);
      std::vector<Vertex> row;
      for (int c = 0; c < 5; c++) { Vec3 p = q.c + q.r * xs[c]; p.y = kSoffitY; bool edge = c == 0 || c == 4;
        row.push_back(VX(p, -up, xs[c] * .5f, q.s * .5f, warm(L.ceil * (edge ? 1.f : 0.9f), sh, edge ? pl : pl * 0.25f), Concrete)); }
      float wl = q.hw + (q.open[0] ? 0.f : kWallT), wr = q.hw + (q.open[1] ? 0.f : kWallT);
      Vec3 a = q.c - q.r * wl, b = q.c + q.r * wr; a.y = b.y = kRoofTopY;
      row.push_back(VX(a, up, -wl, q.s, L.ceil, Concrete)); row.push_back(VX(b, up, wr, q.s, L.ceil, Concrete));
      cr.push_back(row);
      cu.push_back(k + 1 < run.size() && q.covered && run[k + 1].covered && std::hypot(run[k + 1].c.x - q.c.x, run[k + 1].c.z - q.c.z) > 1e-4f);
    }
    stripRows(S, cr, {1, 1, 1, 1, 0, 1}, cu);
    for (size_t k = 0; k + 1 < run.size(); k++) {  // transverse ceiling joints
      if (!cu[k]) continue;
      const Sec &A = run[k], &B = run[k + 1];
      float j = std::ceil(A.s / kCeilPanel) * kCeilPanel; if (j < A.s || j >= B.s) continue;
      Sec q = lerps(A, B, (j - A.s) / std::max(1e-4f, B.s - A.s)); Vec3 t = unit(cross(q.r, up)) * 0.012f;
      float e = q.hw + faceAt(q) - coveAt(q), l = q.open[0] ? q.hw : e, r = q.open[1] ? q.hw : e;
      Vec3 a = q.c - q.r * (l - 0.02f), b = q.c + q.r * (r - 0.02f); a.y = b.y = kSoffitY - 0.003f;
      F.quad(a - t, b - t, b + t, a + t, -up, L.joint, Concrete);
    }
  }
  // portal headwalls: lintel, projecting cream coping, top and back to ground, rails across
  for (size_t k = 0; k + 1 < run.size(); k++) {
    if (run[k].covered == run[k + 1].covered) continue;
    const Sec& q = run[k];  // portal pair shares position
    size_t inK = run[k].covered ? (k > 0 ? k - 1 : k) : std::min(run.size() - 1, k + 2);
    Vec3 dir = run[inK].c - q.c; dir.y = 0; float dl = std::hypot(dir.x, dir.z); if (dl < 1e-4f) continue;
    Vec3 t = dir / dl;  // into the tunnel
    float W = q.hw + kWallT;
    auto P = [&](float x, float y, float d) { Vec3 p = q.c + q.r * x + t * d; p.y = y; return p; };
    const float lip = 0.06f, depth = 0.45f, copeY = 0.58f, Y = kParapetY + 0.04f;
    S.quad(P(-W, kSoffitY, 0), P(W, kSoffitY, 0), P(W, copeY, 0), P(-W, copeY, 0), -t, L.head, Concrete, -W, W, kSoffitY, copeY);
    S.quad(P(-W, copeY, 0), P(W, copeY, 0), P(W, copeY, -lip), P(-W, copeY, -lip), -up, L.coping * 0.86f, Stucco);
    S.quad(P(-W, copeY, -lip), P(W, copeY, -lip), P(W, Y, -lip), P(-W, Y, -lip), -t, L.coping, Stucco, -W, W, copeY, Y);
    S.quad(P(-W, Y, -lip), P(W, Y, -lip), P(W, Y, depth), P(-W, Y, depth), up, L.coping, Stucco);
    S.quad(P(-W, Y, depth), P(W, Y, depth), P(W, 0.f, depth), P(-W, 0.f, depth), t, L.head, Concrete);
    for (int sd = -1; sd <= 1; sd += 2)  // ends against the ground
      S.quad(P(sd * W, 0.f, -lip), P(sd * W, Y, -lip), P(sd * W, Y, depth), P(sd * W, 0.f, depth), q.r * float(sd), L.head, Concrete);
    // rails across the coping
    Vec3 X = q.r;
    for (float hh : {0.30f, 0.56f}) {
      Vec3 a = P(-W, Y + hh, 0.18f), b = P(W, Y + hh, 0.18f); const float r = 0.022f;
      F.quad(a + up * r - t * r, b + up * r - t * r, b + up * r + t * r, a + up * r + t * r, up, L.rail, Metal);
      F.quad(a - t * r - up * r, b - t * r - up * r, b - t * r + up * r, a - t * r + up * r, -t, L.rail, Metal);
    }
    for (float x = -W + 0.1f; x <= W - 0.1f + 1e-3f; x += std::max(1.f, (2 * W - 0.2f) / std::ceil((2 * W - 0.2f) / kPost))) {
      Vec3 b = P(x, Y, 0.18f) - t * 0.025f;
      F.quad(b - X * 0.025f, b + X * 0.025f, b + X * 0.025f + up * 0.6f, b - X * 0.025f + up * 0.6f, -t, L.rail, Metal); T.posts++;
    }
    T.portals++;
  }
}

}  // namespace pearl::underpass
