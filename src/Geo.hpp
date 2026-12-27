#pragma once
// Geo.hpp - procedural mesh builder for the Pearl simulator (city and vehicle modelling).
// Header only, C++26, depends only on Pearl.hpp. See docs/geometry.md for usage and examples.
//
// Conventions (docs/CONTRACT.md): metres, right handed, +x east, +y up, +z south, yaw zero = -z, positive to the
// right. Triangles are CCW seen from outside, vertex normals are unit length and agree with the winding.
// UVs are in texture tiles at 1 tile per metre. Closed loops (tube sides, spheres, torus, closed sweeps) are snapped
// to a whole number of tiles so the repeat is seamless.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace pearl {

struct GeoPt { float x = 0, y = 0; };            // 2D profile point: x = right (or radius), y = up (or along axis)
enum class ArchShape : uint8_t { Round, Segmental, Pointed };   // semi-ellipse, shallow circular segment, two-centre pointed (lancet)

namespace geo_detail {
constexpr float kPi = 3.14159265358979323846f;

// Local -> world rotation: roll (about forward, positive = right side down), then pitch (positive = nose up), then
// yaw (contract formula). With pitch = roll = 0 this is exactly the contract's rigid yaw map.
struct Rot {
  float cy, sy, cp, sp, cr, sr;
  Rot(float yaw, float pitch, float roll)
    : cy(std::cos(yaw)), sy(std::sin(yaw)), cp(std::cos(pitch)), sp(std::sin(pitch)), cr(std::cos(roll)), sr(std::sin(roll)) {}
  Vec3 operator()(Vec3 v) const {
    float x = v.x * cr + v.y * sr, y = -v.x * sr + v.y * cr, z = v.z;
    float y2 = y * cp - z * sp, z2 = y * sp + z * cp;
    return {x * cy - z2 * sy, y2, x * sy + z2 * cy};
  }
};
inline Vec3 unitOr(Vec3 v, Vec3 fb) { float l = length(v); return l > 1e-12f ? v / l : fb; }
inline void axisFrame(Vec3 d, Vec3& e1, Vec3& e2) {   // e1 x e2 = d
  Vec3 h = std::fabs(d.y) < 0.95f ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
  e1 = unit(cross(h, d)); e2 = cross(d, e1);
}
inline void planarUV(Vec3 p, Vec3 n, float& u, float& v) {   // world-axis projection, continuous across coplanar faces
  float ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);
  if (ay >= ax && ay >= az) { u = p.x; v = p.z; }
  else if (ax >= az) { u = p.z; v = p.y; }
  else { u = p.x; v = p.y; }
}

// ---------- concave-resilient ear clipping (standard math orientation: CCW = positive area) ----------
struct D2 { double x = 0, y = 0; };
inline double cross3(const D2& a, const D2& b, const D2& c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }
inline bool samePos(const D2& a, const D2& b) { double dx = a.x - b.x, dy = a.y - b.y; return dx * dx + dy * dy <= 1e-14; }
inline bool segCross(const D2& a, const D2& b, const D2& c, const D2& d) {
  double o1 = cross3(a, b, c), o2 = cross3(a, b, d), o3 = cross3(c, d, a), o4 = cross3(c, d, b);
  return ((o1 > 0 && o2 < 0) || (o1 < 0 && o2 > 0)) && ((o3 > 0 && o4 < 0) || (o3 < 0 && o4 > 0));
}
// P = outer ring [0,outerN) then holes; holeStart = start offsets of each hole (the last hole ends at P.size()).
// Result: CCW triangles (indices into P). Duplicate, collinear, spike and either-winding input is tolerated.
inline std::vector<uint32_t> earClip(const std::vector<D2>& P, size_t outerN, const std::vector<size_t>& holeStart) {
  struct Node { D2 p; uint32_t id; int prev, next; };
  std::vector<Node> nd; nd.reserve(P.size() + 2 * holeStart.size() + 8);
  std::vector<uint32_t> out; out.reserve(P.size() * 3);
  auto build = [&](size_t b, size_t e, bool ccw) -> int {
    std::vector<uint32_t> ids;
    for (size_t i = b; i < e; i++) { if (!ids.empty() && samePos(P[ids.back()], P[i])) continue; ids.push_back(uint32_t(i)); }
    while (ids.size() > 1 && samePos(P[ids.front()], P[ids.back()])) ids.pop_back();
    if (ids.size() < 3) return -1;
    double a = 0; size_t n = ids.size();
    for (size_t i = 0; i < n; i++) { const D2& p = P[ids[i]]; const D2& q = P[ids[(i + 1) % n]]; a += p.x * q.y - q.x * p.y; }
    if ((a > 0) != ccw) std::reverse(ids.begin(), ids.end());
    int first = int(nd.size());
    for (size_t i = 0; i < n; i++) nd.push_back({P[ids[i]], ids[i], 0, 0});
    for (size_t i = 0; i < n; i++) { nd[first + i].prev = first + int((i + n - 1) % n); nd[first + i].next = first + int((i + 1) % n); }
    return first;
  };
  int outer = build(0, outerN, true);
  if (outer < 0) return out;
  std::vector<int> holes;
  for (size_t h = 0; h < holeStart.size(); h++) {
    size_t e = h + 1 < holeStart.size() ? holeStart[h + 1] : P.size();
    int f = build(holeStart[h], e, false); if (f >= 0) holes.push_back(f);
  }
  auto leftmost = [&](int f) { int best = f, i = f; do { if (nd[i].p.x < nd[best].p.x) best = i; i = nd[i].next; } while (i != f); return best; };
  std::vector<std::pair<double, int>> order;
  for (size_t h = 0; h < holes.size(); h++) order.push_back({nd[leftmost(holes[h])].p.x, int(h)});
  std::sort(order.begin(), order.end());
  std::vector<bool> merged(holes.size(), false);
  for (auto& oh : order) {
    int hi = oh.second, M = leftmost(holes[hi]);
    std::vector<std::pair<double, int>> cand;
    int i = outer;
    do { double dx = nd[i].p.x - nd[M].p.x, dy = nd[i].p.y - nd[M].p.y; cand.push_back({dx * dx + dy * dy, i}); i = nd[i].next; } while (i != outer);
    std::sort(cand.begin(), cand.end());
    auto clear = [&](int v, int start) {
      int j = start;
      do {
        int k = nd[j].next;
        if (!samePos(nd[j].p, nd[v].p) && !samePos(nd[k].p, nd[v].p) && !samePos(nd[j].p, nd[M].p) && !samePos(nd[k].p, nd[M].p) &&
            segCross(nd[v].p, nd[M].p, nd[j].p, nd[k].p)) return false;
        j = k;
      } while (j != start);
      return true;
    };
    int pick = -1;
    for (auto& c : cand) {
      int v = c.second; bool ok = clear(v, outer);
      for (size_t h2 = 0; ok && h2 < holes.size(); h2++) if (!merged[h2]) ok = clear(v, holes[h2]);
      if (ok) { pick = v; break; }
    }
    if (pick < 0) pick = cand[0].second;
    Node ta = nd[pick]; nd.push_back(ta); int a2 = int(nd.size()) - 1;
    Node tb = nd[M]; nd.push_back(tb); int b2 = int(nd.size()) - 1;
    int an = nd[pick].next, bp = nd[M].prev;
    nd[pick].next = M; nd[M].prev = pick;
    nd[a2].next = an; nd[an].prev = a2; nd[a2].prev = b2;
    nd[b2].next = a2; nd[bp].next = b2; nd[b2].prev = bp;
    merged[hi] = true;
  }
  auto cr = [&](int e) { return cross3(nd[nd[e].prev].p, nd[e].p, nd[nd[e].next].p); };
  auto remove = [&](int e) { int p = nd[e].prev, n = nd[e].next; nd[p].next = n; nd[n].prev = p; };
  auto emit = [&](int e) { out.push_back(nd[nd[e].prev].id); out.push_back(nd[e].id); out.push_back(nd[nd[e].next].id); };
  auto isEar = [&](int e) {
    int p = nd[e].prev, n = nd[e].next; const D2& A = nd[p].p; const D2& B = nd[e].p; const D2& C = nd[n].p;
    for (int w = nd[n].next; w != p; w = nd[w].next) {
      const D2& Wp = nd[w].p;
      if (samePos(Wp, A) || samePos(Wp, B) || samePos(Wp, C)) continue;
      if (cross3(nd[nd[w].prev].p, Wp, nd[nd[w].next].p) <= 0 && cross3(A, B, Wp) >= 0 && cross3(B, C, Wp) >= 0 && cross3(C, A, Wp) >= 0) return false;
    }
    return true;
  };
  int cur = outer, count = 0;
  { int i = cur; do { count++; i = nd[i].next; } while (i != cur); }
  while (count > 3) {
    bool progressed = false; int e = cur;
    for (int s = 0; s < count; s++) {
      int p = nd[e].prev, n = nd[e].next;
      double a = cr(e);
      double l1 = std::hypot(nd[e].p.x - nd[p].p.x, nd[e].p.y - nd[p].p.y), l2 = std::hypot(nd[n].p.x - nd[e].p.x, nd[n].p.y - nd[e].p.y);
      if (std::fabs(a) <= 1e-9 * l1 * l2) { remove(e); count--; cur = p; progressed = true; break; }   // collinear / spike
      if (a > 0 && isEar(e)) { emit(e); remove(e); count--; cur = p; progressed = true; break; }
      e = n;
    }
    if (progressed) continue;
    int best = -1; double ba = 1e300; e = cur;                         // stuck (self touching input): clip the cheapest convex corner
    for (int s = 0; s < count; s++) { double a = cr(e); if (a > 0 && a < ba) { ba = a; best = e; } e = nd[e].next; }
    if (best >= 0) { emit(best); cur = nd[best].prev; remove(best); count--; }
    else { best = cur; double m = 1e300; e = cur; for (int s = 0; s < count; s++) { double a = std::fabs(cr(e)); if (a < m) { m = a; best = e; } e = nd[e].next; } cur = nd[best].prev; remove(best); count--; }
  }
  if (count == 3 && cr(cur) > 0) emit(cur);
  return out;
}
}  // namespace geo_detail

struct Geo {
  Mesh m;

  struct Mark { size_t v = 0, i = 0; };           // position in the buffers, to transform or mirror what was added after it
  Mark mark() const { return {m.v.size(), m.i.size()}; }
  void reserve(size_t verts, size_t tris) { m.v.reserve(verts); m.i.reserve(tris * 3); }
  size_t triangles() const { return m.i.size() / 3; }
  bool empty() const { return m.i.empty(); }

  // ----- raw building blocks -----
  uint32_t vtx(Vec3 p, Vec3 n, float u, float v, Color c, Material mt) {
    m.v.push_back(Vertex{p, n, u, v, c, uint32_t(mt)}); return uint32_t(m.v.size() - 1);
  }
  void tri3(uint32_t a, uint32_t b, uint32_t c) { m.i.push_back(a); m.i.push_back(b); m.i.push_back(c); }
  void quad4(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { tri3(a, b, c); tri3(a, c, d); }
  // flat quad with explicit normal and UV per corner (corner order CCW seen from outside)
  void face(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, const float uv[4][2], Color col, Material mt) {
    uint32_t i0 = vtx(a, n, uv[0][0], uv[0][1], col, mt), i1 = vtx(b, n, uv[1][0], uv[1][1], col, mt);
    uint32_t i2 = vtx(c, n, uv[2][0], uv[2][1], col, mt), i3 = vtx(d, n, uv[3][0], uv[3][1], col, mt);
    quad4(i0, i1, i2, i3);
  }
  void facePlanar(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, Color col, Material mt) {   // continuous world planar UV
    float uv[4][2]; Vec3 p[4] = {a, b, c, d};
    for (int k = 0; k < 4; k++) geo_detail::planarUV(p[k], n, uv[k][0], uv[k][1]);
    face(a, b, c, d, n, uv, col, mt);
  }

  // ----- required primitives -----
  // Quad a,b,c,d CCW seen from the front. UV is a planar projection with u along a->b and v along a->d at u,v tiles
  // per metre (default 1 tile per metre). For an explicit texture rectangle use quadUV.
  void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color color, Material mat = Stucco, float u = 1, float v = 1) {
    using namespace geo_detail;
    Vec3 n = cross(c - a, d - b); float l = length(n); if (l < 1e-12f) return; n = n / l;
    Vec3 eu = unitOr(b - a, unitOr(c - d, Vec3{1, 0, 0}));
    Vec3 dv = d - a; dv = dv - eu * dot(dv, eu);
    Vec3 ev = unitOr(dv, unitOr(cross(n, eu), Vec3{0, 1, 0}));
    float uv[4][2]; Vec3 p[4] = {a, b, c, d};
    for (int k = 0; k < 4; k++) { uv[k][0] = dot(p[k] - a, eu) * u; uv[k][1] = dot(p[k] - a, ev) * v; }
    face(a, b, c, d, n, uv, color, mat);
  }
  void quadUV(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color color, Material mat, float u0, float v0, float u1, float v1) {
    Vec3 n = cross(c - a, d - b); float l = length(n); if (l < 1e-12f) return; n = n / l;
    const float uv[4][2] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}};
    face(a, b, c, d, n, uv, color, mat);
  }
  void tri(Vec3 a, Vec3 b, Vec3 c, Color color, Material mat = Stucco) {
    Vec3 n = cross(b - a, c - a); float l = length(n); if (l < 1e-12f) return; n = n / l;
    float u, v; uint32_t i[3]; Vec3 p[3] = {a, b, c};
    for (int k = 0; k < 3; k++) { geo_detail::planarUV(p[k], n, u, v); i[k] = vtx(p[k], n, u, v, color, mat); }
    tri3(i[0], i[1], i[2]);
  }
  // Axis frame box: centre, orthonormal right handed axes X,Y,Z (X x Y = Z), half sizes. 24 vertices, 12 triangles.
  void boxAxes(Vec3 c, Vec3 X, Vec3 Y, Vec3 Z, Vec3 half, Color color, Material mat) {
    struct F { int n; float sn; int t; float st; int b; float sb; };
    static const F faces[6] = {{0, 1, 2, -1, 1, 1}, {0, -1, 2, 1, 1, 1}, {2, 1, 0, 1, 1, 1}, {2, -1, 0, -1, 1, 1}, {1, 1, 0, 1, 2, -1}, {1, -1, 0, 1, 2, 1}};
    Vec3 ax[3] = {X, Y, Z}; float h[3] = {half.x, half.y, half.z};
    for (const F& f : faces) {
      Vec3 N = ax[f.n] * f.sn, T = ax[f.t] * f.st, B = ax[f.b] * f.sb; float hT = h[f.t], hB = h[f.b];
      Vec3 o = c + N * h[f.n];
      const float uv[4][2] = {{0, 0}, {2 * hT, 0}, {2 * hT, 2 * hB}, {0, 2 * hB}};
      face(o - T * hT - B * hB, o + T * hT - B * hB, o + T * hT + B * hB, o - T * hT + B * hB, N, uv, color, mat);
    }
  }
  void box(Vec3 center, Vec3 fullSize, Color color, Material mat = Stucco, float yaw = 0) {
    obox(center, fullSize, color, mat, yaw, 0, 0);
  }
  // Box with full orientation (yaw, then pitch, then roll as in geo_detail::Rot).
  void obox(Vec3 center, Vec3 fullSize, Color color, Material mat, float yaw, float pitch, float roll) {
    geo_detail::Rot R(yaw, pitch, roll);
    boxAxes(center, R({1, 0, 0}), R({0, 1, 0}), R({0, 0, 1}), fullSize * 0.5f, color, mat);
  }
  // Rectangular bar from a to b. width is the horizontal side (perpendicular to the bar and to up), depth the other.
  void beam(Vec3 a, Vec3 b, float width, float depth, Color color, Material mat = Metal) {
    Vec3 d = b - a; float L = length(d); if (L < 1e-9f) return; d = d / L;
    Vec3 s = cross(d, Vec3{0, 1, 0}); s = length(s) < 1e-4f ? Vec3{1, 0, 0} : unit(s);
    Vec3 u = cross(s, d);                      // X=s, Y=u, Z=-d  (right handed)
    boxAxes((a + b) * 0.5f, s, u, -d, {width * 0.5f, depth * 0.5f, L * 0.5f}, color, mat);
  }

  // ----- surfaces of revolution and swept profiles -----
  // lathe: profile points (x = radius, y = distance along axis), traversed so the solid is on the left (bottom to top
  // on the outside; end at radius 0 gives a cap). Rings are shared where adjacent segments differ by less than smoothDeg.
  void lathe(Vec3 base, Vec3 axis, const std::vector<GeoPt>& profile, Color color, Material mat = Metal, int sides = 12,
             bool closedProfile = false, float smoothDeg = 40) {
    float maxR = 0; for (GeoPt p : profile) maxR = std::max(maxR, std::fabs(p.x));
    latheCore(base, axis, profile, color, mat, sides, closedProfile, smoothDeg, std::max(1.f, std::round(2 * geo_detail::kPi * maxR)), 1.f);
  }
  void tube(Vec3 a, Vec3 b, float radius, Color color, Material mat = Metal, int sides = 8) { cone(a, b, radius, radius, color, mat, sides); }
  void cone(Vec3 a, Vec3 b, float ra, float rb, Color color, Material mat = Metal, int sides = 10) {
    float L = length(b - a); if (L < 1e-9f) return;
    std::vector<GeoPt> pr = {{0, 0}, {ra, 0}, {rb, L}, {0, L}};
    lathe(a, b - a, pr, color, mat, sides, false, 40);
  }
  // Flat disc facing along normal.
  void disc(Vec3 center, float radius, Vec3 normal, Color color, Material mat = Concrete, int sides = 16) {
    std::vector<GeoPt> pr = {{0, 0}, {radius, 0}};
    lathe(center, -normal, pr, color, mat, sides, false, 40);
  }
  // Ring (tyre, pipe bend, rail): axis through the hole, major radius R, tube radius r.
  void torus(Vec3 center, Vec3 axis, float R, float r, Color color, Material mat = Tyre, int sides = 20, int ringSides = 10) {
    std::vector<GeoPt> pr; ringSides = std::max(3, ringSides);
    for (int k = 0; k < ringSides; k++) { float a = 2 * geo_detail::kPi * k / ringSides; pr.push_back({R + r * std::cos(a), r * std::sin(a)}); }
    lathe(center, axis, pr, color, mat, sides, true, 100);
  }
  void sphere(Vec3 center, Vec3 radii, Color color, Material mat = Stucco, int slices = 12, int stacks = 8) {
    stacks = std::max(2, stacks); std::vector<GeoPt> pr;
    for (int k = 0; k <= stacks; k++) {
      float a = -geo_detail::kPi * 0.5f + geo_detail::kPi * k / stacks;
      pr.push_back({k == 0 || k == stacks ? 0.f : std::cos(a), k == 0 ? -1.f : k == stacks ? 1.f : std::sin(a)});
    }
    Mark mk = mark();
    float rh = std::max(radii.x, radii.z);
    latheCore({0, 0, 0}, {0, 1, 0}, pr, color, mat, slices, false, 170, std::max(1.f, std::round(2 * geo_detail::kPi * rh)), (rh + radii.y) * 0.5f);
    transform(mk, center, 0, 0, 0, radii);
  }
  // Upper hemisphere (dome, cupola); base=true adds the downward facing floor disc.
  void dome(Vec3 center, Vec3 radii, Color color, Material mat = Stucco, int slices = 16, int stacks = 6, bool base = false) {
    stacks = std::max(2, stacks); std::vector<GeoPt> pr;
    if (base) pr.push_back({0, 0});
    for (int k = 0; k <= stacks; k++) { float a = 0.5f * geo_detail::kPi * k / stacks; pr.push_back({k == stacks ? 0.f : std::cos(a), std::sin(a)}); }
    Mark mk = mark(); float rh = std::max(radii.x, radii.z);
    latheCore({0, 0, 0}, {0, 1, 0}, pr, color, mat, slices, false, 80, std::max(1.f, std::round(2 * geo_detail::kPi * rh)), (rh + radii.y) * 0.5f);
    transform(mk, center, 0, 0, 0, radii);
  }

  // sweep: extrude profile (x = right, y = up, CCW with the solid on the left) along a polyline. UV u = profile arc
  // length, v = distance along the path. Horizontal widths are mitred at corners. capEnds needs a closed profile.
  void sweep(const std::vector<Vec3>& path, const std::vector<GeoPt>& profile, Color color, Material mat = Metal,
             bool closedPath = false, bool closedProfile = false, bool capEnds = false, float smoothDeg = 40) {
    using namespace geo_detail;
    std::vector<Vec3> P;
    for (Vec3 p : path) if (P.empty() || length(p - P.back()) > 1e-5f) P.push_back(p);
    if (closedPath) while (P.size() > 1 && length(P.front() - P.back()) <= 1e-5f) P.pop_back();
    size_t n = P.size(); if (n < 2 || profile.size() < 2) return; if (closedPath && n < 3) closedPath = false;
    std::vector<GeoPt> prof = profile;
    if (closedProfile) {   // enforce CCW
      float a = 0; for (size_t i = 0; i < prof.size(); i++) { GeoPt p = prof[i], q = prof[(i + 1) % prof.size()]; a += p.x * q.y - q.x * p.y; }
      if (a < 0) std::reverse(prof.begin(), prof.end());
    }
    size_t segN = closedPath ? n : n - 1;
    std::vector<Vec3> dir(segN);
    for (size_t j = 0; j < segN; j++) dir[j] = unit(P[(j + 1) % n] - P[j]);
    std::vector<Station> st; Vec3 prevS{1, 0, 0}; float run = 0;
    size_t count = closedPath ? n + 1 : n;
    for (size_t j = 0; j < count; j++) {
      size_t k = j % n; Vec3 T; float cosH = 1;
      if (closedPath) { Vec3 a = dir[(k + segN - 1) % segN], b = dir[k]; T = unitOr(a + b, b); cosH = dot(T, b); }
      else if (k == 0) T = dir[0];
      else if (k == n - 1) T = dir[n - 2];
      else { T = unitOr(dir[k - 1] + dir[k], dir[k]); cosH = dot(T, dir[k]); }
      Vec3 S = cross(T, Vec3{0, 1, 0}); S = length(S) < 1e-4f ? prevS : unit(S); prevS = S;
      Station s; s.o = P[k]; s.A = S; s.B = cross(S, T); s.s = 1 / std::max(0.25f, cosH);
      if (j > 0) run += length(P[k] - P[j - 1]);
      s.coord = run; st.push_back(s);
    }
    if (closedPath && run > 1e-6f) { float f = std::max(1.f, std::round(run)) / run; for (Station& s : st) s.coord *= f; }
    Mark mk = mark();
    surface(st, prof, closedProfile, smoothDeg, 1.f, true, false, color, mat);
    if (capEnds && closedProfile && !closedPath && prof.size() >= 3) {
      std::vector<geo_detail::D2> pts; for (GeoPt p : prof) pts.push_back({p.x, p.y});
      std::vector<uint32_t> tr = geo_detail::earClip(pts, pts.size(), {});
      for (int end = 0; end < 2; end++) {
        const Station& s = st[end == 0 ? 0 : st.size() - 1]; Vec3 T = cross(s.B, s.A);   // = forward (A x B = -T)
        Vec3 nrm = end == 0 ? -T : T; uint32_t base = uint32_t(m.v.size());
        for (GeoPt p : prof) { Vec3 pos = s.o + s.A * (p.x * s.s) + s.B * p.y; float u, v; planarUV(pos, nrm, u, v); vtx(pos, nrm, u, v, color, mat); }
        for (size_t k = 0; k + 2 < tr.size(); k += 3) { if (end == 0) tri3(base + tr[k], base + tr[k + 1], base + tr[k + 2]); else tri3(base + tr[k], base + tr[k + 2], base + tr[k + 1]); }
      }
    }
    (void)mk;
  }
  // Flat strip along a polyline facing up (roads, kerbs, paths). u across, v along, metres.
  void ribbon(const std::vector<Vec3>& path, float width, Color color, Material mat = Asphalt, float yOffset = 0, bool closed = false) {
    std::vector<Vec3> p = path; for (Vec3& q : p) q.y += yOffset;
    std::vector<GeoPt> prof = {{width * 0.5f, 0}, {-width * 0.5f, 0}};
    sweep(p, prof, color, mat, closed, false, false, 180);
  }
  // Round pipe along a polyline (rails, cables, handrails, trunks with a bend).
  void pipe(const std::vector<Vec3>& path, float radius, Color color, Material mat = Metal, int sides = 8, bool closedPath = false) {
    std::vector<GeoPt> prof; sides = std::max(3, sides);
    for (int k = 0; k < sides; k++) { float a = 2 * geo_detail::kPi * k / sides; prof.push_back({radius * std::cos(a), radius * std::sin(a)}); }
    sweep(path, prof, color, mat, closedPath, true, !closedPath, 100);
  }

  // ----- polygons -----
  // Triangulate a ring (x,z plane; y ignored) with optional holes. Returns CCW-from-above triangle indices into the
  // concatenation ring + holes[0] + holes[1] ... Either winding, repeated closing vertex, duplicates, collinear and
  // concave input are accepted.
  static std::vector<uint32_t> triangulate(const std::vector<Vec3>& ring, const std::vector<std::vector<Vec3>>& holes = {}) {
    std::vector<geo_detail::D2> P; std::vector<size_t> hs;
    for (Vec3 p : ring) P.push_back({p.x, -p.z});
    for (const auto& h : holes) { hs.push_back(P.size()); for (Vec3 p : h) P.push_back({p.x, -p.z}); }
    return geo_detail::earClip(P, ring.size(), hs);
  }
  // Horizontal polygon (ground, roof, plaza) facing up. Normal is the ring's best fit normal flipped upward.
  void polygon(const std::vector<Vec3>& ring, Color color, Material mat = Concrete) { polygon(ring, {}, color, mat); }
  void polygon(const std::vector<Vec3>& ring, const std::vector<std::vector<Vec3>>& holes, Color color, Material mat = Concrete) {
    std::vector<Vec3> all = ring; for (const auto& h : holes) all.insert(all.end(), h.begin(), h.end());
    std::vector<uint32_t> tr = triangulate(ring, holes); if (tr.empty()) return;
    Vec3 n{0, 0, 0};
    for (size_t i = 0; i < ring.size(); i++) { Vec3 a = ring[i], b = ring[(i + 1) % ring.size()];
      n.x += (a.y - b.y) * (a.z + b.z); n.y += (a.z - b.z) * (a.x + b.x); n.z += (a.x - b.x) * (a.y + b.y); }
    if (n.y < 0) n = -n;
    n = length(n) < 1e-9f ? Vec3{0, 1, 0} : unit(n);
    if (n.y < 0.2f) n = {0, 1, 0};
    std::vector<uint32_t> remap(all.size(), UINT32_MAX);
    for (size_t k = 0; k < tr.size(); k++) {
      uint32_t& r = remap[tr[k]];
      if (r == UINT32_MAX) r = vtx(all[tr[k]], n, all[tr[k]].x, all[tr[k]].z, color, mat);
      m.i.push_back(r);
    }
  }
  // Ring cleaned and forced CCW seen from above (same orientation polygon() produces).
  static std::vector<Vec3> cleanRing(const std::vector<Vec3>& ring) {
    std::vector<Vec3> r;
    for (Vec3 p : ring) if (r.empty() || std::fabs(p.x - r.back().x) + std::fabs(p.z - r.back().z) > 1e-5f) r.push_back(p);
    while (r.size() > 1 && std::fabs(r.front().x - r.back().x) + std::fabs(r.front().z - r.back().z) <= 1e-5f) r.pop_back();
    double a = 0; for (size_t i = 0; i < r.size(); i++) { Vec3 p = r[i], q = r[(i + 1) % r.size()]; a += double(p.z) * q.x - double(p.x) * q.z; }
    if (a < 0) std::reverse(r.begin(), r.end());
    return r;
  }
  // Vertical walls on a ring (outward facing) from y0 to y1. u = distance along the perimeter, v = y.
  // inward = faces to the inside of the ring (walls of a hole or courtyard).
  void walls(const std::vector<Vec3>& ring, float y0, float y1, Color color, Material mat = Stucco, bool closed = true, bool inward = false) {
    std::vector<Vec3> r = closed ? cleanRing(ring) : ring; if (inward) std::reverse(r.begin(), r.end());
    size_t n = r.size(); if (n < 2) return;
    float run = 0; size_t segs = closed ? n : n - 1;
    for (size_t i = 0; i < segs; i++) {
      Vec3 a = r[i], b = r[(i + 1) % n]; float L = std::hypot(b.x - a.x, b.z - a.z); if (L < 1e-6f) continue;
      Vec3 nn{-(b.z - a.z) / L, 0, (b.x - a.x) / L};
      const float uv[4][2] = {{run, y0}, {run + L, y0}, {run + L, y1}, {run, y1}};
      face({a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}, nn, uv, color, mat);
      run += L;
    }
  }
  void extrude(const std::vector<Vec3>& ring, float baseY, float height, Color color, Material mat = Stucco) {
    prism(ring, {}, baseY, height, color, mat, true, false);
  }
  // Extruded footprint with optional holes (courtyards); roof and floor are optional. Floor faces down.
  void prism(const std::vector<Vec3>& ring, const std::vector<std::vector<Vec3>>& holes, float baseY, float height, Color color,
             Material mat = Stucco, bool roof = true, bool floor = false) {
    if (height < 0) { baseY += height; height = -height; }
    std::vector<Vec3> r = cleanRing(ring); if (r.size() < 3) return;
    walls(r, baseY, baseY + height, color, mat, true);
    std::vector<std::vector<Vec3>> hs;
    for (const auto& h : holes) { std::vector<Vec3> c = cleanRing(h); if (c.size() < 3) continue;
      walls(c, baseY, baseY + height, color, mat, true, true); hs.push_back(c); }   // hole walls face into the hole
    if (roof || floor) {
      auto lift = [&](std::vector<Vec3> v, float y) { for (Vec3& p : v) p.y = y; return v; };
      std::vector<std::vector<Vec3>> top; for (const auto& h : hs) top.push_back(lift(h, baseY + height));
      if (roof) polygon(lift(r, baseY + height), top, color, mat);
      if (floor) { Mark mk = mark(); std::vector<std::vector<Vec3>> bot; for (const auto& h : hs) bot.push_back(lift(h, baseY));
        polygon(lift(r, baseY), bot, color, mat);
        for (size_t k = mk.v; k < m.v.size(); k++) m.v[k].n = {0, -1, 0};
        for (size_t k = mk.i; k + 2 < m.i.size(); k += 3) std::swap(m.i[k + 1], m.i[k + 2]); }
    }
  }

  // ----- rounded boxes -----
  // Box with all edges rounded to radius (clamped to half the smallest size). seg = tessellation per 45 degrees of the
  // corner (1 chamfer-like, 2 default, 4 smooth). Each face is one flat quad plus the rounded rims: 216 verts, 300 tris at seg=2.
  void roundedBox(Vec3 center, Vec3 fullSize, float radius, Color color, Material mat = Stucco, float yaw = 0, int seg = 2,
                  float pitch = 0, float roll = 0) {
    using namespace geo_detail;
    Vec3 h = fullSize * 0.5f; float hv[3] = {h.x, h.y, h.z};
    float r = std::min(radius, std::min(h.x, std::min(h.y, h.z)));
    if (r < 1e-4f) { obox(center, fullSize, color, mat, yaw, pitch, roll); return; }
    seg = std::max(1, seg); float hi[3] = {hv[0] - r, hv[1] - r, hv[2] - r};
    struct F { int n; float sn; int t; float st; int b; float sb; };
    static const F faces[6] = {{0, 1, 2, -1, 1, 1}, {0, -1, 2, 1, 1, 1}, {2, 1, 0, 1, 1, 1}, {2, -1, 0, -1, 1, 1}, {1, 1, 0, 1, 2, -1}, {1, -1, 0, 1, 2, 1}};
    auto samples = [&](float hiA) {
      std::vector<float> s;
      for (int j = seg; j >= 0; j--) s.push_back(-(hiA + r * std::tan(j * (kPi * 0.25f) / seg)));
      for (int j = 0; j <= seg; j++) { if (j == 0 && hiA < 1e-6f) continue; s.push_back(hiA + r * std::tan(j * (kPi * 0.25f) / seg)); }
      return s;
    };
    Mark mk = mark();
    for (const F& f : faces) {
      std::vector<float> ss = samples(hi[f.t]), tt = samples(hi[f.b]); size_t ns = ss.size(), nt = tt.size();
      uint32_t base = uint32_t(m.v.size());
      for (size_t j = 0; j < nt; j++) for (size_t i = 0; i < ns; i++) {
        float P[3]; P[f.n] = f.sn * hv[f.n]; P[f.t] = f.st * ss[i]; P[f.b] = f.sb * tt[j];
        float q[3]; for (int a = 0; a < 3; a++) q[a] = std::max(-hi[a], std::min(hi[a], P[a]));
        Vec3 d{P[0] - q[0], P[1] - q[1], P[2] - q[2]}; Vec3 nn = unit(d);
        Vec3 pos{q[0] + nn.x * r, q[1] + nn.y * r, q[2] + nn.z * r};
        float pa[3] = {pos.x, pos.y, pos.z};
        vtx(pos, nn, f.st * pa[f.t] + hv[f.t], f.sb * pa[f.b] + hv[f.b], color, mat);
      }
      for (size_t j = 0; j + 1 < nt; j++) for (size_t i = 0; i + 1 < ns; i++)
        quad4(base + uint32_t(j * ns + i), base + uint32_t(j * ns + i + 1), base + uint32_t((j + 1) * ns + i + 1), base + uint32_t((j + 1) * ns + i));
    }
    transform(mk, center, yaw, pitch, roll);
  }

  // ----- arches -----
  // Arch curve left to right, relative to the spring line, x in [-halfW, halfW]. rise<0 picks a default for the shape.
  static std::vector<GeoPt> archCurve(float halfW, float rise, ArchShape shape = ArchShape::Round, int segs = 8) {
    using namespace geo_detail;
    segs = std::max(2, segs); if (shape == ArchShape::Pointed) segs += segs & 1;
    if (rise < 0) rise = shape == ArchShape::Round ? halfW : shape == ArchShape::Segmental ? halfW * 0.35f : halfW * 1.35f;
    if (shape == ArchShape::Segmental) rise = std::min(rise, halfW);   // taller than a semicircle would overhang the spring points
    std::vector<GeoPt> pts;
    if (shape == ArchShape::Round) {
      for (int i = 0; i <= segs; i++) { float a = kPi * i / segs; pts.push_back({-halfW * std::cos(a), rise * std::sin(a)}); }
    } else if (shape == ArchShape::Pointed) {
      float cx = (rise * rise - halfW * halfW) / (2 * halfW), R = halfW + cx;   // left arc centre (cx,0), radius R
      float aEnd = std::atan2(rise, -cx), half = segs / 2;
      for (int i = 0; i <= segs / 2; i++) { float a = kPi + (aEnd - kPi) * i / half; pts.push_back({cx + R * std::cos(a), R * std::sin(a)}); }
      for (int i = int(segs / 2) - 1; i >= 0; i--) pts.push_back({-pts[i].x, pts[i].y});
    } else {   // circular arc through both spring points and the crown
      float R = (halfW * halfW + rise * rise) / (2 * rise), cyc = rise - R;
      float aL = std::atan2(-cyc, -halfW), aR = std::atan2(-cyc, halfW); if (aL < 0) aL += 2 * kPi;
      for (int i = 0; i <= segs; i++) { float a = aL + (aR - aL) * i / segs; pts.push_back({R * std::cos(a), cyc + R * std::sin(a)}); }
    }
    return pts;
  }
  // Wall with an arched opening. Local layout: opening centred on baseCenter.x, floor at baseCenter.y, thickness along
  // local z (front face +z = south at yaw 0, back -z). totalW = wall width, openW = opening width, springH = height of
  // the spring line, wallH = wall height. No floor face. rise<0 uses the shape default (clamped to fit under wallH).
  void archway(Vec3 baseCenter, float totalW, float wallH, float openW, float springH, float depth, Color color,
               Material mat = Stucco, float yaw = 0, ArchShape shape = ArchShape::Round, int segs = 8, float rise = -1) {
    Mark mk = mark(); archLocal(0, totalW, wallH, openW, springH, depth, color, mat, shape, segs, rise, true, true);
    transform(mk, baseCenter, yaw);
  }
  // Row of arches from a to b (ground line, y of a is the floor). Front faces the right hand side of a->b. Piers of
  // pierW between bays, bayH to the spring line.
  void arcade(Vec3 a, Vec3 b, int bays, float pierW, float wallH, float springH, float depth, Color color, Material mat = Stucco,
              ArchShape shape = ArchShape::Round, int segs = 8, float rise = -1) {
    float L = std::hypot(b.x - a.x, b.z - a.z); bays = std::max(1, bays); if (L < 1e-4f) return;
    float pitch = L / bays; Mark mk = mark();
    for (int i = 0; i < bays; i++)
      archLocal((i + 0.5f) * pitch - L * 0.5f, pitch, wallH, std::max(0.1f, pitch - pierW), springH, depth, color, mat, shape, segs, rise, i == 0, i == bays - 1);
    transform(mk, (a + b) * 0.5f, std::atan2(b.z - a.z, b.x - a.x));
  }

  // ----- transforms on what was added after a mark -----
  void transform(Mark from, Vec3 t, float yaw = 0, float pitch = 0, float roll = 0, Vec3 s = {1, 1, 1}) {
    geo_detail::Rot R(yaw, pitch, roll);
    auto safe = [](float v) { return std::fabs(v) < 1e-6f ? 1e-6f : v; };
    s = {safe(s.x), safe(s.y), safe(s.z)};
    for (size_t k = from.v; k < m.v.size(); k++) {
      Vertex& q = m.v[k]; q.p = R({q.p.x * s.x, q.p.y * s.y, q.p.z * s.z}) + t; q.n = unit(R({q.n.x / s.x, q.n.y / s.y, q.n.z / s.z}));
    }
    if (s.x * s.y * s.z < 0) for (size_t k = from.i; k + 2 < m.i.size(); k += 3) std::swap(m.i[k + 1], m.i[k + 2]);
  }
  // Append a mirrored (x -> 2*planeX - x) copy of everything added after the mark: build one side of a vehicle, mirror it.
  void mirrorCopyX(Mark from, float planeX = 0) {
    uint32_t off = uint32_t(m.v.size() - from.v); size_t nv = m.v.size(), ni = m.i.size();
    for (size_t k = from.v; k < nv; k++) { Vertex q = m.v[k]; q.p.x = 2 * planeX - q.p.x; q.n.x = -q.n.x; m.v.push_back(q); }
    for (size_t k = from.i; k + 2 < ni; k += 3) { m.i.push_back(m.i[k] + off); m.i.push_back(m.i[k + 2] + off); m.i.push_back(m.i[k + 1] + off); }
  }
  // Bake another mesh into this one (chunk merging). tint multiplies vertex colour.
  void append(const Mesh& src, Vec3 p = {0, 0, 0}, float yaw = 0, Vec3 scale = {1, 1, 1}, Color tint = {1, 1, 1}, float pitch = 0, float roll = 0) {
    Mark mk = mark(); uint32_t off = uint32_t(m.v.size());
    m.v.insert(m.v.end(), src.v.begin(), src.v.end());
    for (uint32_t i : src.i) m.i.push_back(i + off);
    for (size_t k = mk.v; k < m.v.size(); k++) { m.v[k].c = {m.v[k].c.x * tint.x, m.v[k].c.y * tint.y, m.v[k].c.z * tint.z}; }
    transform(mk, p, yaw, pitch, roll, scale);
  }
  // Move the mesh into the scene (trimming spare capacity), clear this builder, return the mesh id. No instance is added.
  uint32_t finish(Scene& scene) {
    if (m.v.capacity() > m.v.size() + m.v.size() / 8) m.v.shrink_to_fit();
    if (m.i.capacity() > m.i.size() + m.i.size() / 8) m.i.shrink_to_fit();
    uint32_t id = scene.add(std::move(m)); m = Mesh{}; return id;
  }

  // ----- diagnostics (tests and integration asserts) -----
  // Empty string = fine. Checks indices, finite values, unit normals, non-degenerate triangles, winding vs normals.
  static std::string validate(const Mesh& mm) {
    std::string err; size_t bad = 0, deg = 0, wind = 0, nrm = 0, oob = 0, nan = 0;
    if (mm.i.size() % 3) err += "index count not a multiple of 3; ";
    for (const Vertex& q : mm.v) {
      if (!std::isfinite(q.p.x + q.p.y + q.p.z + q.n.x + q.n.y + q.n.z + q.u + q.v)) nan++;
      else if (std::fabs(length(q.n) - 1) > 1e-3f) nrm++;
    }
    for (size_t k = 0; k + 2 < mm.i.size(); k += 3) {
      uint32_t a = mm.i[k], b = mm.i[k + 1], c = mm.i[k + 2];
      if (a >= mm.v.size() || b >= mm.v.size() || c >= mm.v.size()) { oob++; continue; }
      Vec3 g = cross(mm.v[b].p - mm.v[a].p, mm.v[c].p - mm.v[a].p); float l = length(g);
      if (l < 1e-9f) { deg++; continue; }
      Vec3 an = mm.v[a].n + mm.v[b].n + mm.v[c].n;
      if (dot(g / l, an) <= 0.3f) wind++;
    }
    bad = nan + nrm + deg + wind + oob;
    if (bad) err += std::to_string(nan) + " non-finite, " + std::to_string(nrm) + " non-unit normals, " + std::to_string(oob) + " bad indices, " +
                    std::to_string(deg) + " degenerate tris, " + std::to_string(wind) + " tris whose winding disagrees with normals";
    return err;
  }
  static float area(const Mesh& mm) {
    double s = 0; for (size_t k = 0; k + 2 < mm.i.size(); k += 3) s += 0.5 * length(cross(mm.v[mm.i[k + 1]].p - mm.v[mm.i[k]].p, mm.v[mm.i[k + 2]].p - mm.v[mm.i[k]].p));
    return float(s);
  }
  // Signed volume (positive when winding is outward). Exact for closed meshes; faces lying in planes through the origin
  // may be omitted without changing it, so a wall set standing on y=0 measures correctly.
  static float volume(const Mesh& mm) {
    double s = 0; for (size_t k = 0; k + 2 < mm.i.size(); k += 3) s += dot(mm.v[mm.i[k]].p, cross(mm.v[mm.i[k + 1]].p, mm.v[mm.i[k + 2]].p)) / 6.0;
    return float(s);
  }
  static void bounds(const Mesh& mm, Vec3& lo, Vec3& hi) {
    lo = {1e30f, 1e30f, 1e30f}; hi = {-1e30f, -1e30f, -1e30f};
    for (const Vertex& q : mm.v) { lo = {std::min(lo.x, q.p.x), std::min(lo.y, q.p.y), std::min(lo.z, q.p.z)}; hi = {std::max(hi.x, q.p.x), std::max(hi.y, q.p.y), std::max(hi.z, q.p.z)}; }
  }

 private:
  struct Station { Vec3 o, A, B; float s = 1, coord = 0; };    // position = o + A*(px*s) + B*py, normal = A*(nx/s) + B*ny

  void latheCore(Vec3 base, Vec3 axis, const std::vector<GeoPt>& profile, Color color, Material mat, int sides, bool closedProfile,
                 float smoothDeg, float uTotal, float vScale) {
    using namespace geo_detail;
    float L = length(axis); if (L < 1e-9f || profile.size() < 2) return;
    sides = std::max(3, sides); Vec3 d = axis / L, e1, e2; axisFrame(d, e1, e2);
    std::vector<Station> st;
    for (int i = 0; i <= sides; i++) {
      float a = 2 * kPi * i / sides, c = std::cos(a), s = std::sin(a);
      if (i == sides) { c = 1; s = 0; }
      Station t; t.o = base; t.A = e1 * c + e2 * s; t.B = d; t.coord = uTotal * i / sides; st.push_back(t);
    }
    surface(st, profile, closedProfile, smoothDeg, vScale, false, true, color, mat);
  }

  // Generic grid builder shared by lathe and sweep. Profile CCW with the solid on its left; stations run so that
  // station direction x profile direction points outward (A x B = -station direction).
  void surface(const std::vector<Station>& st, const std::vector<GeoPt>& profileIn, bool closed, float smoothDeg, float profScale,
               bool profileIsU, bool apexAxis, Color color, Material mat) {
    using namespace geo_detail;
    std::vector<GeoPt> pr;
    for (GeoPt p : profileIn) if (pr.empty() || std::fabs(p.x - pr.back().x) + std::fabs(p.y - pr.back().y) > 1e-6f) pr.push_back(p);
    if (closed) while (pr.size() > 1 && std::fabs(pr.front().x - pr.back().x) + std::fabs(pr.front().y - pr.back().y) <= 1e-6f) pr.pop_back();
    if (closed && pr.size() >= 3) pr.push_back(pr.front());
    else closed = false;
    if (pr.size() < 2 || st.size() < 2) return;
    size_t np = pr.size(), segN = np - 1;
    std::vector<float> sx(segN), sy(segN), arc(np, 0.f);
    for (size_t k = 0; k < segN; k++) {
      float dx = pr[k + 1].x - pr[k].x, dy = pr[k + 1].y - pr[k].y, l = std::hypot(dx, dy);
      sx[k] = dy / l; sy[k] = -dx / l; arc[k + 1] = arc[k] + l;
    }
    float arcSnap = 1; if (closed && arc.back() * profScale > 1e-6f) arcSnap = std::max(1.f, std::round(arc.back() * profScale)) / (arc.back() * profScale);
    struct Col { float x, y, nx, ny, arc; };
    std::vector<Col> cols; std::vector<int> outCol(np, -1), inCol(np, -1);
    float cs = std::cos(smoothDeg * kPi / 180);
    for (size_t k = 0; k < np; k++) {
      int is = k > 0 ? int(k) - 1 : (closed ? int(segN) - 1 : -1), os = k < segN ? int(k) : (closed ? 0 : -1);
      float a = arc[k] * profScale * arcSnap;
      bool smooth = is >= 0 && os >= 0 && sx[is] * sx[os] + sy[is] * sy[os] >= cs;
      if (smooth) { float nx = sx[is] + sx[os], ny = sy[is] + sy[os], l = std::hypot(nx, ny); nx /= l; ny /= l;
        cols.push_back({pr[k].x, pr[k].y, nx, ny, a}); inCol[k] = outCol[k] = int(cols.size()) - 1; }
      else {
        if (is >= 0) { cols.push_back({pr[k].x, pr[k].y, sx[is], sy[is], a}); inCol[k] = int(cols.size()) - 1; }
        if (os >= 0) { cols.push_back({pr[k].x, pr[k].y, sx[os], sy[os], a}); outCol[k] = int(cols.size()) - 1; }
      }
    }
    size_t C = cols.size(), S = st.size();
    std::vector<bool> apex(C, false);
    if (apexAxis) for (size_t c = 0; c < C; c++) apex[c] = std::fabs(cols[c].x) < 1e-6f;
    uint32_t base = uint32_t(m.v.size());
    std::vector<uint32_t> id(S * C, UINT32_MAX);
    for (size_t j = 0; j < S; j++) for (size_t c = 0; c < C; c++) {
      if (apex[c]) continue;
      const Station& s = st[j]; const Col& q = cols[c];
      Vec3 p = s.o + s.A * (q.x * s.s) + s.B * q.y, n = unitOr(s.A * (q.nx / s.s) + s.B * q.ny, s.B);
      float u = profileIsU ? q.arc : s.coord, v = profileIsU ? s.coord : q.arc;
      id[j * C + c] = vtx(p, n, u, v, color, mat);
    }
    (void)base;
    auto apexVertex = [&](size_t j, size_t c, uint32_t n1, uint32_t n2) {
      const Station& s = st[j]; const Col& q = cols[c];
      Vec3 n = unitOr(m.v[n1].n + m.v[n2].n, s.B * q.ny);
      return vtx(s.o + s.B * q.y, n, (m.v[n1].u + m.v[n2].u) * 0.5f, (m.v[n1].v + m.v[n2].v) * 0.5f, color, mat);
    };
    for (size_t j = 0; j + 1 < S; j++) for (size_t k = 0; k < segN; k++) {
      size_t ca = size_t(outCol[k]), cb = size_t(inCol[k + 1]);
      if (apex[ca] && apex[cb]) continue;
      if (apex[ca]) { uint32_t c = id[(j + 1) * C + cb], d = id[j * C + cb]; uint32_t a = apexVertex(j, ca, c, d); tri3(a, c, d); }
      else if (apex[cb]) { uint32_t a = id[j * C + ca], b = id[(j + 1) * C + ca]; uint32_t c = apexVertex(j, cb, a, b); tri3(a, b, c); }
      else quad4(id[j * C + ca], id[(j + 1) * C + ca], id[(j + 1) * C + cb], id[j * C + cb]);
    }
  }

  // Wall bay with an arched opening, built around local x = cx, floor y = 0, z = +-depth/2.
  void archLocal(float cx, float totalW, float wallH, float openW, float springH, float depth, Color col, Material mat,
                 ArchShape shape, int segs, float rise, bool sideL, bool sideR) {
    float hw = std::min(openW, totalW) * 0.5f, W2 = totalW * 0.5f, z1 = depth * 0.5f, z0 = -z1;
    springH = std::max(0.f, std::min(springH, wallH - 0.05f));
    std::vector<GeoPt> cv = archCurve(hw, rise, shape, segs);
    float maxy = 0; for (GeoPt p : cv) maxy = std::max(maxy, p.y);
    float room = wallH - 0.02f - springH;
    if (maxy > room && maxy > 1e-6f) { float f = std::max(0.f, room) / maxy; for (GeoPt& p : cv) p.y *= f; }
    size_t n = cv.size();
    auto P = [&](float x, float y, float z) { return Vec3{cx + x, y, z}; };
    for (int side = 0; side < 2; side++) {          // front (+z) and back (-z)
      float z = side == 0 ? z1 : z0; Vec3 nn{0, 0, side == 0 ? 1.f : -1.f};
      auto F = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d) { if (side == 0) facePlanar(a, b, c, d, nn, col, mat); else facePlanar(b, a, d, c, nn, col, mat); };
      // for the back face use the mirrored corner order: (b,a,d,c) turns CCW about +z into CCW about -z
      if (W2 > hw + 1e-5f) { F(P(-W2, 0, z), P(-hw, 0, z), P(-hw, wallH, z), P(-W2, wallH, z)); F(P(hw, 0, z), P(W2, 0, z), P(W2, wallH, z), P(hw, wallH, z)); }
      for (size_t i = 0; i + 1 < n; i++)
        F(P(cv[i].x, springH + cv[i].y, z), P(cv[i + 1].x, springH + cv[i + 1].y, z), P(cv[i + 1].x, wallH, z), P(cv[i].x, wallH, z));
    }
    if (springH > 1e-4f) {                          // jambs below the spring line, facing into the opening
      const float uvL[4][2] = {{z0, 0}, {z0, springH}, {z1, springH}, {z1, 0}};
      face(P(-hw, 0, z0), P(-hw, springH, z0), P(-hw, springH, z1), P(-hw, 0, z1), {1, 0, 0}, uvL, col, mat);
      const float uvR[4][2] = {{z1, 0}, {z1, springH}, {z0, springH}, {z0, 0}};
      face(P(hw, 0, z1), P(hw, springH, z1), P(hw, springH, z0), P(hw, 0, z0), {-1, 0, 0}, uvR, col, mat);
    }
    float run = 0;                                   // intrados (soffit), normals toward the opening
    for (size_t i = 0; i + 1 < n; i++) {
      Vec3 a{cx + cv[i].x, springH + cv[i].y, 0}, b{cx + cv[i + 1].x, springH + cv[i + 1].y, 0}; float L = std::hypot(b.x - a.x, b.y - a.y);
      Vec3 inward = unit(Vec3{b.y - a.y, -(b.x - a.x), 0});
      if (dot(inward, Vec3{cx, springH * 0.5f, 0} - (a + b) * 0.5f) < 0) inward = -inward;
      Vec3 a0{a.x, a.y, z0}, a1{a.x, a.y, z1}, b0{b.x, b.y, z0}, b1{b.x, b.y, z1};
      if (dot(cross(b0 - a0, a1 - a0), inward) >= 0) { const float uv[4][2] = {{run, z0}, {run + L, z0}, {run + L, z1}, {run, z1}}; face(a0, b0, b1, a1, inward, uv, col, mat); }
      else { const float uv[4][2] = {{run, z1}, {run + L, z1}, {run + L, z0}, {run, z0}}; face(a1, b1, b0, a0, inward, uv, col, mat); }
      run += L;
    }
    { const float uv[4][2] = {{-W2, z0}, {-W2, z1}, {W2, z1}, {W2, z0}};      // top
      face(P(-W2, wallH, z0), P(-W2, wallH, z1), P(W2, wallH, z1), P(W2, wallH, z0), {0, 1, 0}, uv, col, mat); }
    if (sideL) { const float uv[4][2] = {{z0, 0}, {z1, 0}, {z1, wallH}, {z0, wallH}};
      face(P(-W2, 0, z0), P(-W2, 0, z1), P(-W2, wallH, z1), P(-W2, wallH, z0), {-1, 0, 0}, uv, col, mat); }
    if (sideR) { const float uv[4][2] = {{z1, 0}, {z0, 0}, {z0, wallH}, {z1, wallH}};
      face(P(W2, 0, z1), P(W2, 0, z0), P(W2, wallH, z0), P(W2, wallH, z1), {1, 0, 0}, uv, col, mat); }
  }
};

}  // namespace pearl
