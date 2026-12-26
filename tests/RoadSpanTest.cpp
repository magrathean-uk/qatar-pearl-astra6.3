// Road LOD handoff and Ras Saihan bridge checks (docs/RoadSpan.md). Portable C++26, lane test.
// Emulates RenderScene::collect exactly (place, bounds, centre distance and frustum) on the real road layer and asks,
// for every sampled asphalt point in view, whether some instance that the renderer would draw covers it at deck height.
#include "Roads.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "RenderScene.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <vector>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)
constexpr float kPi = 3.14159265f, kDeg = kPi / 180.f;
constexpr int64_t kRasSaihan = 251205915;
// Asphalt samples without a far surface: junction aprons, islands and other detail-only pieces. The cameras skip them, so
// a road that loses its far mesh must show here. Lower it when a piece gains one, never raise it for a new fault.
constexpr size_t kFarless = 4341;

struct Tri { Vec3 a, b, c; int inst; };
struct Grid {
  float cell = 6; std::unordered_map<uint64_t, std::vector<int>> g; std::vector<Tri> tris;
  static uint64_t k(int x, int z) { return (uint64_t(uint32_t(x)) << 32) | uint32_t(z); }
  void add(const Tri& t) {
    int id = int(tris.size()); tris.push_back(t);
    float x0 = std::fmin(t.a.x, std::fmin(t.b.x, t.c.x)), x1 = std::fmax(t.a.x, std::fmax(t.b.x, t.c.x));
    float z0 = std::fmin(t.a.z, std::fmin(t.b.z, t.c.z)), z1 = std::fmax(t.a.z, std::fmax(t.b.z, t.c.z));
    for (int x = int(std::floor(x0 / cell)); x <= int(std::floor(x1 / cell)); x++)
      for (int z = int(std::floor(z0 / cell)); z <= int(std::floor(z1 / cell)); z++) g[k(x, z)].push_back(id);
  }
  // heights of triangles under (x,z): calls f(inst, y)
  template <class F> void under(float x, float z, F f) const {
    auto it = g.find(k(int(std::floor(x / cell)), int(std::floor(z / cell)))); if (it == g.end()) return;
    for (int id : it->second) {
      const Tri& t = tris[id];
      float d = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z); if (std::fabs(d) < 1e-9f) continue;
      float l1 = ((t.b.z - t.c.z) * (x - t.c.x) + (t.c.x - t.b.x) * (z - t.c.z)) / d, l2 = ((t.c.z - t.a.z) * (x - t.c.x) + (t.a.x - t.c.x) * (z - t.c.z)) / d, l3 = 1 - l1 - l2;
      if (l1 < -1e-4f || l2 < -1e-4f || l3 < -1e-4f) continue;
      f(t.inst, l1 * t.a.y + l2 * t.b.y + l3 * t.c.y);
    }
  }
};
struct Sample { Vec3 p; bool farCovered = false; bool bridge = false; };
struct Cam { const char* name; Vec3 eye; float yaw, pitch, vfov; };  // degrees

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene scene; scene.meshes.push_back({}); scene.objects.push_back({});
  RoadsStats st = buildRoadsStats(scene, map);
  const size_t n = scene.objects.size();
  std::vector<render::Placement> place(n);
  std::vector<char> layer(n, 0);  // 1 detail surface, 2 far
  size_t nDetail = 0, nFar = 0; float maxDetailFar = 0, sumDetailFar = 0;
  Grid grid; grid.cell = 6;
  for (size_t i = 1; i < n; i++) {
    const Instance& in = scene.objects[i]; const Mesh& m = scene.meshes[in.mesh];
    place[i] = render::place(in, render::bounds(m));
    if (in.nearD > 0) layer[i] = 2; else if (in.farD >= 1000) layer[i] = 1; else continue;
    if (layer[i] == 1) { nDetail++; maxDetailFar = std::max(maxDetailFar, in.farD); sumDetailFar += in.farD; } else nFar++;
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
      if (a.mat != Asphalt || a.n.y < 0.5f) continue;
      grid.add({a.p + in.p, b.p + in.p, c.p + in.p, int(i)});
    }
  }
  std::printf("roadspan: %zu meshes, %zu detail surface, %zu far, detail farD max %.0f mean %.0f, %.1f MB (far %.2f MB)\n", st.meshes, nDetail, nFar,
              maxDetailFar, sumDetailFar / std::max<size_t>(1, nDetail), st.bytes / 1048576.0, st.bytesFar / 1048576.0);
  CHECK(st.bytes < 98u * 1048576u, "geometry %.1f MB over 98 MB", st.bytes / 1048576.0);

  // samples: one detail asphalt point per 5 m cell (triangle centroids), then the Ras Saihan deck every 2 m
  std::vector<Sample> samples; std::unordered_map<uint64_t, int> taken;
  for (const Tri& t : grid.tris) {
    if (layer[t.inst] != 1) continue;
    Vec3 c = (t.a + t.b + t.c) / 3.f; uint64_t key = Grid::k(int(std::floor(c.x / 5)), int(std::floor(c.z / 5)));
    if (taken.count(key)) continue;
    taken[key] = 1; samples.push_back({c});
  }
  const Way* bridge = nullptr; for (const Way& w : map.ways) if (w.id == kRasSaihan && !w.get("highway").empty()) bridge = &w;
  CHECK(bridge, "bridge %lld missing", (long long)kRasSaihan);
  float L = bridge ? wayLength(*bridge) : 0; Vec3 mid{};
  auto along = [&](float s, Vec3& p, Vec3& t) {
    float acc = 0; for (size_t i = 1; i < bridge->pts.size(); i++) {
      Vec3 a = bridge->pts[i - 1], b = bridge->pts[i]; float l = std::hypot(b.x - a.x, b.z - a.z);
      if (s <= acc + l || i + 1 == bridge->pts.size()) { float f = std::clamp((s - acc) / l, 0.f, 1.f);
        p = {a.x + (b.x - a.x) * f, wayHeight(*bridge, s, L), a.z + (b.z - a.z) * f}; t = unit(Vec3{b.x - a.x, 0, b.z - a.z}); return; }
      acc += l; } };
  size_t firstBridge = samples.size();
  if (bridge) {
    Vec3 t; along(L * 0.5f, mid, t);
    for (float s = 1; s < L - 1; s += 2) for (float off : {-2.5f, 0.f, 2.5f}) { Vec3 p; along(s, p, t); p = p + Vec3{-t.z, 0, t.x} * off; samples.push_back({p, false, true}); }
  }
  size_t farless = 0;
  for (Sample& s : samples) {
    grid.under(s.p.x, s.p.z, [&](int inst, float y) { if (layer[inst] == 2 && std::fabs(y - s.p.y) < 0.15f) s.farCovered = true; });
    if (!s.farCovered) farless++;
  }
  std::printf("roadspan: %zu samples (%zu on the Ras Saihan deck), %zu with no far surface (detail-only aprons and islands, ceiling %zu)\n", samples.size(), samples.size() - firstBridge, farless, kFarless);
  if (farless > kFarless) {  // the emptiest 60 m cells, a missing street or chunk first
    struct Cell { Vec3 p; size_t n; };
    std::vector<Cell> cells; std::unordered_map<uint64_t, size_t> at;
    for (const Sample& s : samples) if (!s.farCovered) {
      auto [it, fresh] = at.emplace(Grid::k(int(std::floor(s.p.x / 60)), int(std::floor(s.p.z / 60))), cells.size());
      if (fresh) cells.push_back({s.p, 0});
      cells[it->second].n++;
    }
    std::stable_sort(cells.begin(), cells.end(), [](const Cell& a, const Cell& b) { return a.n > b.n; });
    for (size_t k = 0; k < cells.size() && k < 20; k++) std::printf("no far surface: %zu samples in the 60 m cell round %.1f, %.1f\n", cells[k].n, cells[k].p.x, cells[k].p.z);
  }
  CHECK(farless <= kFarless, "%zu asphalt samples have no far surface, %zu recorded", farless, kFarless);
  for (size_t i = firstBridge; i < samples.size(); i++) CHECK(samples[i].farCovered, "Ras Saihan deck (%.1f, %.1f) has no far surface at grade", samples[i].p.x, samples[i].p.z);

  // cameras: the native nearfar13 and rand13 channel shots, a ring round the bridge, and a general sweep over the map
  std::vector<Cam> cams = {
      {"d300", {2114.692f, 127.606f, 1430.841f}, 38.961f, -24.752f, 31.638f}, {"d470", {2017.618f, 198.783f, 1550.885f}, 38.961f, -24.752f, 20.502f},
      {"d615", {1934.819f, 259.493f, 1653.274f}, 38.961f, -24.752f, 15.738f}, {"d650", {1914.833f, 274.147f, 1677.989f}, 38.961f, -24.752f, 15},
      {"d750", {1857.731f, 316.016f, 1748.603f}, 38.961f, -24.752f, 15}, {"d810", {1823.469f, 341.137f, 1790.971f}, 38.961f, -24.752f, 15},
      {"d870", {1789.207f, 366.258f, 1833.339f}, 38.961f, -24.752f, 15}, {"d950", {1743.525f, 399.754f, 1889.830f}, 38.961f, -24.752f, 15},
      {"d1010", {1709.264f, 424.875f, 1932.199f}, 38.961f, -24.752f, 15}, {"d1075", {1672.147f, 452.089f, 1978.098f}, 38.961f, -24.752f, 15},
      {"d1150", {1629.320f, 483.491f, 2031.058f}, 38.961f, -24.752f, 15}, {"d1200", {1600.769f, 504.425f, 2066.365f}, 38.961f, -24.752f, 15},
      {"d1350", {1515.115f, 567.229f, 2172.285f}, 38.961f, -24.752f, 15}, {"d1530", {1412.330f, 642.592f, 2299.390f}, 38.961f, -24.752f, 15},
      {"d1800", {1258.153f, 755.638f, 2490.047f}, 38.961f, -24.752f, 15}, {"d2200", {1029.743f, 923.113f, 2772.502f}, 38.961f, -24.752f, 15},
      {"channel", {1652, 484, 2010}, 40, -20, 38}, {"span", {2300, 2.94f, 1298}, -9.0f, -1.7f, 38}};
  const size_t named = cams.size();
  auto aim = [](Vec3 eye, Vec3 at, float vfov) {
    Vec3 d = at - eye; float yaw = std::atan2(d.x, -d.z) / kDeg, pitch = std::atan2(d.y, std::hypot(d.x, d.z)) / kDeg;
    return Cam{"ring", eye, yaw, pitch, vfov}; };
  const float ringD[] = {300, 450, 600, 750, 900, 1000, 1050, 1075, 1100, 1150, 1250, 1400, 1600, 1800, 2000, 2200};
  for (float d : ringD) for (int az = 0; az < 8; az++) for (float el : {12.f, 30.f}) {
    float a = (az * 45 + 10) * kDeg, h = d * std::sin(el * kDeg), r = d * std::cos(el * kDeg);
    cams.push_back(aim(mid + Vec3{std::sin(a) * r, h, std::cos(a) * r}, mid, std::max(15.f, 2 * std::atan(110 / d) / kDeg)));
  }
  const size_t ring = cams.size();
  for (int k = 0; k < 24; k++) {  // general: any road, any direction
    const Sample& target = samples[(k * 7919u) % firstBridge];
    for (float d : {500.f, 1075.f, 1500.f}) {
      float a = (k * 137.5f + d) * kDeg, h = d * 0.35f, r = std::sqrt(d * d - h * h);
      Cam c = aim(target.p + Vec3{std::sin(a) * r, h, std::cos(a) * r}, target.p, 45); c.name = "sweep"; cams.push_back(c);
    }
  }
  size_t gapsNamed = 0, gapsRing = 0, gapsSweep = 0, bridgeGaps = 0, both = 0, viewed = 0, worst = 0; float nearestFar = 1e9f;
  for (size_t ci = 0; ci < cams.size(); ci++) {
    const Cam& cam = cams[ci]; Frame f; f.camera.p = cam.eye; f.camera.yaw = cam.yaw * kDeg; f.camera.pitch = cam.pitch * kDeg; f.camera.fov = cam.vfov * kDeg;
    render::View view(f, 1280, 720);
    std::vector<char> vis(n, 0);
    for (size_t i = 1; i < n; i++) if (layer[i]) {
      const auto& p = place[i]; Vec3 d = p.world.centre - view.eye; float d2 = dot(d, d);
      vis[i] = d2 >= p.start2 && d2 < p.end2 && view.inCamera(d, p.world.radius);
    }
    size_t gaps = 0, bgaps = 0, inView = 0;
    for (const Sample& s : samples) {
      Vec3 d = s.p - view.eye; float z = dot(d, view.front);
      if (z < 1 || std::fabs(dot(d, view.rightAxis)) > z * view.data.right.w || std::fabs(dot(d, view.upAxis)) > z * view.data.up.w) continue;
      if (!s.farCovered) continue;  // detail-only surfaces end at their own distance; not a handoff
      inView++;
      bool hit = false, hd = false, hf = false; float best = 1e9f;
      grid.under(s.p.x, s.p.z, [&](int inst, float y) {
        if (!vis[inst] || std::fabs(y - s.p.y) > 0.15f) return;
        hit = true; (layer[inst] == 1 ? hd : hf) = true; best = std::min(best, std::fabs(y - s.p.y)); });
      if (hd && hf) both++;
      if (hf) nearestFar = std::min(nearestFar, length(d));
      if (!hit) { gaps++; if (s.bridge) bgaps++; }
    }
    viewed += inView;
    if (gaps && (ci < named || bgaps)) std::printf("gap: camera %s %zu (%.0f %.0f %.0f) %zu of %zu points uncovered, %zu on the Ras Saihan deck\n", cam.name, ci,
                                                   cam.eye.x, cam.eye.y, cam.eye.z, gaps, inView, bgaps);
    (ci < named ? gapsNamed : ci < ring ? gapsRing : gapsSweep) += gaps; bridgeGaps += bgaps; worst = std::max(worst, gaps);
  }
  std::printf("roadspan: %zu cameras, %zu point views, gaps named %zu ring %zu sweep %zu (deck %zu), double-drawn %.2f%%, nearest far surface %.0f m\n",
              cams.size(), viewed, gapsNamed, gapsRing, gapsSweep, bridgeGaps, 100.0 * both / std::max<size_t>(1, viewed), nearestFar);
  CHECK(gapsNamed == 0 && gapsRing == 0 && gapsSweep == 0, "LOD handoff leaves %zu uncovered road points", gapsNamed + gapsRing + gapsSweep);
  CHECK(nearestFar > 500, "far LOD drawn %.0f m from the eye (close-range z-fighting)", nearestFar);
  CHECK(both < viewed / 4, "detail and far overlap on %zu of %zu points", both, viewed);

  // ---- Ras Saihan structure: paired piers at 1/4, 1/2, 3/4 into the sea, abutments, water between, lanes clear, far deck sides
  if (bridge) {
    struct T3 { Vec3 c, n; uint32_t mat; int lay; float lo, hi; };  // centroid, normal, lowest and highest vertex
    std::vector<T3> near;
    for (size_t i = 1; i < n; i++) {
      const Instance& in = scene.objects[i]; if (std::hypot(in.p.x - mid.x, in.p.z - mid.z) > 700) continue;
      int lay = in.nearD > 0 ? 2 : in.farD >= 1000 ? 1 : 0; const Mesh& m = scene.meshes[in.mesh];
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
        const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
        near.push_back({(a.p + b.p + c.p) / 3.f + in.p, a.n, a.mat, lay, std::min({a.p.y, b.p.y, c.p.y}) + in.p.y, std::max({a.p.y, b.p.y, c.p.y}) + in.p.y});
      }
    }
    auto frame = [&](float s, Vec3& p, Vec3& r) { Vec3 t; along(s, p, t); r = {-t.z, 0, t.x}; return t; };
    for (float f : {0.25f, 0.5f, 0.75f}) {
      Vec3 p, r; Vec3 t = frame(L * f, p, r);
      for (int lay : {1, 2}) for (int sd = -1; sd <= 1; sd += 2) {
        int below = 0; float top = -9;
        for (const T3& q : near) {
          if (q.lay != lay || q.mat != Concrete) continue;
          Vec3 d = q.c - p; float lat = dot(d, r) * sd, al = dot(d, t);
          if (lat < 4 || lat > 12 || std::fabs(al) > 1.5f) continue;
          if (q.lo < -1.6f) below++;
          top = std::max(top, q.hi);
        }
        CHECK(below >= 2, "Ras Saihan %s pier at %.2f L side %d does not reach the sea (%d faces)", lay == 1 ? "detail" : "far", f, sd, below);
        CHECK(top < p.y + 1.4f, "Ras Saihan pier at %.2f L side %d rises to %.2f over deck %.2f", f, sd, top, p.y);
      }
    }
    for (float f : {0.125f, 0.375f, 0.625f, 0.875f}) {  // open water between piers: nothing under the soffit
      Vec3 p, r; Vec3 t = frame(L * f, p, r); int under = 0;
      for (const T3& q : near) { Vec3 d = q.c - p; if (q.lay == 1 && std::fabs(dot(d, t)) < 3 && std::fabs(dot(d, r)) < 8 && q.lo < p.y - 1.3f) under++; }
      CHECK(under == 0, "Ras Saihan bay at %.3f L blocked by %d faces under the soffit", f, under);
    }
    for (float s : {1.2f, L - 1.2f}) {
      Vec3 p, r; Vec3 t = frame(s, p, r); int wall = 0;
      for (const T3& q : near) { Vec3 d = q.c - p; if (q.lay == 1 && q.mat == Stucco && std::fabs(dot(d, t)) < 2.5f && q.lo < -1.6f) wall++; }
      CHECK(wall > 0, "Ras Saihan abutment missing at s %.1f (%.1f, %.2f, %.1f)", s, p.x, p.y, p.z);
      if (!wall) for (const T3& q : near) { Vec3 d = q.c - p; if (q.mat == Stucco && length(Vec3{d.x, 0, d.z}) < 6) std::printf("  stucco layer %d along %.2f lateral %.2f lo %.2f hi %.2f\n", q.lay, dot(d, t), dot(d, r), q.lo, q.hi); }
    }
    int lane = 0, farSide = 0, pierFaces = 0;
    for (float s = 0; s <= L; s += 1) {
      Vec3 p, r; Vec3 t = frame(s, p, r);
      for (const T3& q : near) {
        Vec3 d = q.c - p; if (std::fabs(dot(d, t)) > 0.5f) continue;
        float lat = std::fabs(dot(d, r));
        if (lat < 3.f && q.hi > p.y + 0.05f && q.lo < p.y + 4.5f && q.mat != Asphalt && q.mat != RoadMark && q.mat != Paint) { lane++; if (lane < 6) std::printf("lane face mat %u layer %d at s %.1f lateral %.2f height %.2f\n", q.mat, q.lay, s, dot(d, r), q.c.y - p.y); }
        if (q.lay == 2 && q.mat == Stucco && std::fabs(q.n.y) < 0.2f && lat > 4) farSide++;
      }
    }
    for (const T3& q : near) if (q.lay == 1 && q.mat == Concrete && q.lo < -1.6f && length(Vec3{q.c.x - mid.x, 0, q.c.z - mid.z}) < L * 0.5f + 3) pierFaces++;
    CHECK(lane == 0, "Ras Saihan: %d structure faces in the vehicle envelope", lane);
    CHECK(farSide > 40, "Ras Saihan far deck has no sides (%d)", farSide);
    std::printf("roadspan: Ras Saihan %.1f m, crest %.2f m, %d pier faces under the sea line, far side faces %d\n", L, mid.y, pierFaces, farSide);
  }
  std::printf(fails ? "roadspan: %d FAILED\n" : "roadspan: ok\n", fails);
  return fails ? 1 : 0;
}
