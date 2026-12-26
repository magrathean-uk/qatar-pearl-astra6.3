#pragma once
// Road paint draping (docs/RoadPaint.md). Portable C++26, depends on Pearl.hpp only.
// Markings are laid out in the road frame (chain centreline, grade, no camber), while the finished
// asphalt carries crown, junction pads, vertical curves and deck ramps. drape() re-seats every paint
// vertex a fixed lift above the asphalt actually emitted under it, and bisects paint triangles whose
// interior would otherwise leave that band. Plan shapes, widths and layout stay as designed.
#include "Pearl.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace pearl::roadpaint {

// Asphalt triangles in world metres, binned on a flat grid over the painted area only.
// Use: wantMesh() for every paint mesh, addMesh() for every asphalt mesh, then finish().
struct Surface {
  float cell = 2.5f, x0 = 0, z0 = 0; int nx = 0, nz = 0;
  std::vector<std::array<float, 4>> paint;   // paint bounds (x0, z0, x1, z1) until the grid exists
  std::vector<uint8_t> want;                 // cells under paint
  std::vector<std::array<Vec3, 3>> tris;
  std::vector<uint32_t> start, ids;          // per-cell ranges into ids, after finish()
  bool cellRange(float ax, float az, float bx, float bz, int& i0, int& j0, int& i1, int& j1) const {
    i0 = std::max(0, int(std::floor((ax - x0) / cell))); j0 = std::max(0, int(std::floor((az - z0) / cell)));
    i1 = std::min(nx - 1, int(std::floor((bx - x0) / cell))); j1 = std::min(nz - 1, int(std::floor((bz - z0) / cell)));
    return i0 <= i1 && j0 <= j1;
  }
  void wantMesh(const Mesh& m, uint32_t mat) {
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      if (m.v[m.i[k]].mat != mat) continue;
      const Vec3 &a = m.v[m.i[k]].p, &b = m.v[m.i[k + 1]].p, &c = m.v[m.i[k + 2]].p;
      paint.push_back({std::min({a.x, b.x, c.x}), std::min({a.z, b.z, c.z}), std::max({a.x, b.x, c.x}), std::max({a.z, b.z, c.z})});
    }
  }
  void grid() {
    if (nx || paint.empty()) return;
    float a = 1e30f, b = 1e30f, c = -1e30f, d = -1e30f;
    for (auto& p : paint) { a = std::min(a, p[0]); b = std::min(b, p[1]); c = std::max(c, p[2]); d = std::max(d, p[3]); }
    x0 = a - cell; z0 = b - cell; nx = int((c - x0) / cell) + 2; nz = int((d - z0) / cell) + 2;
    want.assign(size_t(nx) * nz, 0);
    int i0, j0, i1, j1;
    for (auto& p : paint) if (cellRange(p[0], p[1], p[2], p[3], i0, j0, i1, j1))
      for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) want[size_t(j) * nx + i] = 1;
    paint.clear(); paint.shrink_to_fit();
  }
  void add(Vec3 a, Vec3 b, Vec3 c) {
    grid(); if (!nx) return;
    float d = (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x);
    if (std::fabs(d) < 1e-7f) return;  // vertical or degenerate: no height to offer
    int i0, j0, i1, j1;
    if (!cellRange(std::min({a.x, b.x, c.x}), std::min({a.z, b.z, c.z}), std::max({a.x, b.x, c.x}), std::max({a.z, b.z, c.z}), i0, j0, i1, j1)) return;
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) if (want[size_t(j) * nx + i]) { tris.push_back({a, b, c}); return; }
  }
  void addMesh(const Mesh& m, uint32_t mat, Vec3 offset = {}) {
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex& a = m.v[m.i[k]];
      if (a.mat != mat) continue;
      add(a.p + offset, m.v[m.i[k + 1]].p + offset, m.v[m.i[k + 2]].p + offset);
    }
  }
  void finish() {
    if (!nx) return;
    start.assign(size_t(nx) * nz + 1, 0);
    int i0, j0, i1, j1;
    auto each = [&](auto&& f) {
      for (uint32_t id = 0; id < tris.size(); id++) {
        const auto& t = tris[id];
        cellRange(std::min({t[0].x, t[1].x, t[2].x}), std::min({t[0].z, t[1].z, t[2].z}), std::max({t[0].x, t[1].x, t[2].x}), std::max({t[0].z, t[1].z, t[2].z}), i0, j0, i1, j1);
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { size_t c = size_t(j) * nx + i; if (want[c]) f(c, id); }
      }
    };
    each([&](size_t c, uint32_t) { start[c + 1]++; });
    for (size_t c = 1; c < start.size(); c++) start[c] += start[c - 1];
    ids.resize(start.back());
    std::vector<uint32_t> fill(start.begin(), start.end() - 1);
    each([&](size_t c, uint32_t id) { ids[fill[c]++] = id; });
  }
  // Surface under (x,z) closest in height to ref, within tol (never another deck); NAN if none. Where pads
  // are stacked within stack metres of it (junction patches over carriageway strips), the top one shows.
  float at(float x, float z, float ref, float tol = 0.3f, float stack = 0.025f, int* which = nullptr) const {
    if (which) *which = -1;
    if (start.empty()) return NAN;
    int i = int(std::floor((x - x0) / cell)), j = int(std::floor((z - z0) / cell));
    if (i < 0 || j < 0 || i >= nx || j >= nz) return NAN;
    size_t cidx = size_t(j) * nx + i;
    float best = NAN; float hs[16]; int idv[16]; int nh = 0, bestId = -1;
    for (uint32_t q = start[cidx]; q < start[cidx + 1]; q++) {
      uint32_t id = ids[q]; const auto& t = tris[id];
      float d = (t[1].z - t[2].z) * (t[0].x - t[2].x) + (t[2].x - t[1].x) * (t[0].z - t[2].z);
      float l1 = ((t[1].z - t[2].z) * (x - t[2].x) + (t[2].x - t[1].x) * (z - t[2].z)) / d;
      float l2 = ((t[2].z - t[0].z) * (x - t[2].x) + (t[0].x - t[2].x) * (z - t[2].z)) / d, l3 = 1 - l1 - l2;
      if (l1 < -1e-4f || l2 < -1e-4f || l3 < -1e-4f) continue;
      float h = l1 * t[0].y + l2 * t[1].y + l3 * t[2].y;
      if (std::fabs(h - ref) >= tol) continue;
      if (nh < 16) { hs[nh] = h; idv[nh++] = int(id); }
      if (std::isnan(best) || std::fabs(h - ref) < std::fabs(best - ref)) { best = h; bestId = int(id); }
    }
    float top = best; int topId = bestId;
    for (int k = 0; k < nh; k++) if (hs[k] > top && hs[k] <= best + stack) { top = hs[k]; topId = idv[k]; }
    if (which) *which = topId;
    return top;
  }
};

struct Stats { size_t triangles = 0, split = 0, added = 0, orphans = 0, moved = 0, levelled = 0; float worstShift = 0; };

// Re-seat triangles of material mat (world coordinates) lift metres above s. A triangle is bisected
// along its longest edge while any of its interior samples misses the lift by more than tol, down
// to minEdge. Vertices with no surface under them (paint lapping a kerb line) follow the mean
// shift of the paint around them. Other materials in the mesh are left as they are.
inline void drape(Mesh& m, const Surface& s, uint32_t mat, float lift, float tol, float minEdge, Stats& st) {
  const size_t n0 = m.v.size();
  std::vector<char> use(n0, 0);
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) if (m.v[m.i[k]].mat == mat) use[m.i[k]] = use[m.i[k + 1]] = use[m.i[k + 2]] = 1;
  std::vector<float> y(n0, NAN);
  std::vector<int> under(n0, -1);  // asphalt triangle each paint vertex rests on
  for (size_t j = 0; j < n0; j++) if (use[j]) {
    float h = s.at(m.v[j].p.x, m.v[j].p.z, m.v[j].p.y - lift, 0.3f, 0.025f, &under[j]);
    if (!std::isnan(h)) y[j] = h + lift;
  }
  // orphans: mean shift of the found corners of the triangles they belong to
  std::vector<float> sum(n0, 0.f); std::vector<int> cnt(n0, 0);
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    if (m.v[m.i[k]].mat != mat) continue;
    float ds = 0; int dn = 0;
    for (int e = 0; e < 3; e++) { uint32_t j = m.i[k + e]; if (!std::isnan(y[j])) { ds += y[j] - m.v[j].p.y; dn++; } }
    if (dn) for (int e = 0; e < 3; e++) { uint32_t j = m.i[k + e]; if (std::isnan(y[j])) { sum[j] += ds / dn; cnt[j]++; } }
  }
  for (size_t j = 0; j < n0; j++) if (use[j]) {
    if (std::isnan(y[j])) { st.orphans++; y[j] = m.v[j].p.y + (cnt[j] ? sum[j] / cnt[j] : 0.f); }
    float sh = std::fabs(y[j] - m.v[j].p.y); st.worstShift = std::max(st.worstShift, sh);
    if (sh > 1e-4f) st.moved++;
    m.v[j].p.y = y[j];
  }
  // bisect where the paint plane departs from the surface
  std::unordered_map<uint64_t, uint32_t> mid;
  auto surfAt = [&](Vec3 p) { float h = s.at(p.x, p.z, p.y - lift); return std::isnan(h) ? NAN : h + lift; };
  auto split = [&](uint32_t a, uint32_t b) {
    uint64_t k = a < b ? (uint64_t(a) << 32 | b) : (uint64_t(b) << 32 | a);
    if (auto it = mid.find(k); it != mid.end()) return it->second;
    const Vertex &A = m.v[a], &B = m.v[b];
    Vertex v = A; v.p = (A.p + B.p) * 0.5f; v.n = unit(A.n + B.n); v.u = (A.u + B.u) * 0.5f; v.v = (A.v + B.v) * 0.5f; v.c = (A.c + B.c) * 0.5f;
    int w = -1; float h = s.at(v.p.x, v.p.z, v.p.y - lift, 0.3f, 0.025f, &w); if (!std::isnan(h)) v.p.y = h + lift;
    m.v.push_back(v); under.push_back(w); st.added++;
    uint32_t id = uint32_t(m.v.size() - 1); mid[k] = id; return id;
  };
  auto bad = [&](uint32_t a, uint32_t b, uint32_t c) {
    const Vec3 &A = m.v[a].p, &B = m.v[b].p, &C = m.v[c].p;
    // all corners on one asphalt triangle, and so is the middle: the paint is coplanar with it
    if (under[a] >= 0 && under[a] == under[b] && under[a] == under[c]) {
      Vec3 ce = (A + B + C) / 3.f; int w = -1; s.at(ce.x, ce.z, ce.y - lift, 0.3f, 0.025f, &w);
      if (w == under[a]) return false;
    }
    for (int i = 0; i <= 4; i++) for (int j = 0; i + j <= 4; j++) {
      int k = 4 - i - j; if (i == 4 || j == 4 || k == 4) continue;
      Vec3 p = (A * float(i) + B * float(j) + C * float(k)) * 0.25f;
      float h = surfAt(p); if (!std::isnan(h) && std::fabs(h - p.y) > tol) return true;
    }
    return false;
  };
  std::vector<uint32_t> out; out.reserve(m.i.size());
  struct Job { uint32_t a, b, c; int depth; };
  std::vector<Job> stack;
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    uint32_t a = m.i[k], b = m.i[k + 1], c = m.i[k + 2];
    if (m.v[a].mat != mat) { out.insert(out.end(), {a, b, c}); continue; }
    st.triangles++;
    stack.push_back({a, b, c, 0});
    while (!stack.empty()) {
      Job t = stack.back(); stack.pop_back();
      float lab = length(m.v[t.a].p - m.v[t.b].p), lbc = length(m.v[t.b].p - m.v[t.c].p), lca = length(m.v[t.c].p - m.v[t.a].p);
      float L = std::max({lab, lbc, lca});
      if (t.depth >= 16 || L < minEdge || !bad(t.a, t.b, t.c)) { out.insert(out.end(), {t.a, t.b, t.c}); continue; }
      st.split++;
      // rotate so that (a,b) is the longest edge, keeping the winding
      uint32_t A = t.a, B = t.b, C = t.c;
      if (lbc >= lab && lbc >= lca) { A = t.b; B = t.c; C = t.a; } else if (lca >= lab && lca >= lbc) { A = t.c; B = t.a; C = t.b; }
      uint32_t M = split(A, B);
      stack.push_back({A, M, C, t.depth + 1}); stack.push_back({M, B, C, t.depth + 1});
    }
  }
  // A paint triangle bridging a real step in the asphalt (a deck joint, a kerb ramp) would stand up on edge.
  // Give it its own corners at the highest of its three heights so it lies flat and is never buried.
  for (size_t k = 0; k + 2 < out.size(); k += 3) {
    if (m.v[out[k]].mat != mat) continue;
    const Vertex &A = m.v[out[k]], &B = m.v[out[k + 1]], &C = m.v[out[k + 2]];
    Vec3 fn = cross(B.p - A.p, C.p - A.p), ns = A.n + B.n + C.n;
    float l = length(fn); if (l > 1e-9f && dot(fn / l, unit(ns)) > 0.4f) continue;
    float top = std::max({A.p.y, B.p.y, C.p.y});
    for (int e = 0; e < 3; e++) { Vertex v = m.v[out[k + e]]; v.p.y = top; m.v.push_back(v); out[k + e] = uint32_t(m.v.size() - 1); st.added++; }
    st.levelled++;
  }
  m.i = std::move(out);
}
}  // namespace pearl::roadpaint
