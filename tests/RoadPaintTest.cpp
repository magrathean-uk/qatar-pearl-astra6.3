// Dense road paint check (docs/RoadPaint.md): every painted triangle, sampled at its corners, edges and interior,
// must sit 4..30 mm above the detail asphalt under it, on the same deck. Portable C++20.
#include "Roads.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <vector>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); fails++; } } while (0)
struct Tri { Vec3 a, b, c; };
struct Grid {
  float cell = 4; std::unordered_map<uint64_t, std::vector<int>> g; std::vector<Tri> tris;
  static uint64_t k(int x, int z) { return (uint64_t(uint32_t(x)) << 32) | uint32_t(z); }
  void add(const Tri& t) {
    int id = int(tris.size()); tris.push_back(t);
    for (int x = int(std::floor(std::min({t.a.x, t.b.x, t.c.x}) / cell)); x <= int(std::floor(std::max({t.a.x, t.b.x, t.c.x}) / cell)); x++)
      for (int z = int(std::floor(std::min({t.a.z, t.b.z, t.c.z}) / cell)); z <= int(std::floor(std::max({t.a.z, t.b.z, t.c.z}) / cell)); z++) g[k(x, z)].push_back(id);
  }
  // closest-in-y surface under (x,z) within tol of y; NAN if none
  float at(float x, float z, float y, float tol) const {
    auto it = g.find(k(int(std::floor(x / cell)), int(std::floor(z / cell)))); if (it == g.end()) return NAN;
    float best = NAN;
    for (int id : it->second) {
      const Tri& t = tris[id];
      float d = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z); if (std::fabs(d) < 1e-9f) continue;
      float l1 = ((t.b.z - t.c.z) * (x - t.c.x) + (t.c.x - t.b.x) * (z - t.c.z)) / d;
      float l2 = ((t.c.z - t.a.z) * (x - t.c.x) + (t.a.x - t.c.x) * (z - t.c.z)) / d, l3 = 1 - l1 - l2;
      if (l1 < -1e-4f || l2 < -1e-4f || l3 < -1e-4f) continue;
      float h = l1 * t.a.y + l2 * t.b.y + l3 * t.c.y;
      if (std::fabs(h - y) < tol && (std::isnan(best) || std::fabs(h - y) < std::fabs(best - y))) best = h;
    }
    return best;
  }
};
struct Bad { float d; Vec3 p; };
int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene scene; RoadsStats st = buildRoadsStats(scene, map);
  for (auto& n : st.notes) if (n.rfind("road paint", 0) == 0) std::printf("note: %s\n", n.c_str());
  std::printf("roads: %.2f MB (markings+decals %.2f), cap 98\n", st.bytes / 1048576.0, st.bytesMarkings / 1048576.0);
  Grid surf; std::vector<Tri> paint;
  for (const Instance& in : scene.objects) {
    if (in.nearD > 0) continue;  // far LOD
    const Mesh& m = scene.meshes[in.mesh];
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex& a = m.v[m.i[k]];
      Tri t{a.p + in.p, m.v[m.i[k + 1]].p + in.p, m.v[m.i[k + 2]].p + in.p};
      if (a.mat == Asphalt && in.farD > 1000) surf.add(t);  // detail surface, not decal patches
      if (a.mat == RoadMark) paint.push_back(t);
    }
  }
  // Street 201 main approach crossings (Q_0882, Q_0933)
  const Vec3 zebra[2] = {{-377.99f, 0, -793.07f}, {-315.41f, 0, -920.48f}};
  size_t samples = 0, none = 0, floatN = 0, sunk = 0, band = 0, zs[2] = {0, 0}, zbad[2] = {0, 0};
  std::vector<Bad> worst; size_t detached = 0; Bad worstDetached{0, {}};
  for (const Tri& t : paint) {
    Vec3 ce = (t.a + t.b + t.c) / 3.f;
    for (int i = 0; i <= 4; i++) for (int j = 0; i + j <= 4; j++) {
      Vec3 p = (t.a * float(i) + t.b * float(j) + t.c * float(4 - i - j)) * 0.25f;
      p = p + (ce - p) * 0.04f;  // just inside, off shared edges
      float h = surf.at(p.x, p.z, p.y, 0.3f);
      if (std::isnan(h)) {
        none++; float far = surf.at(p.x, p.z, p.y, 2.f);
        if (!std::isnan(far)) { detached++; if (std::fabs(p.y - far) > std::fabs(worstDetached.d)) worstDetached = {p.y - far, p}; }
        continue;
      }
      samples++; float d = p.y - h;
      bool off = d > 0.03f || d < 0.004f;
      if (d > 0.03f) floatN++;
      if (d < 0.004f) sunk++;
      if (d < 0.005f || d > 0.015f) band++;
      for (int z = 0; z < 2; z++) if (std::hypot(p.x - zebra[z].x, p.z - zebra[z].z) < 3.f) { zs[z]++; if (off) zbad[z]++; }
      if (off) worst.push_back({d, p});
    }
  }
  std::sort(worst.begin(), worst.end(), [](const Bad& a, const Bad& b) { return std::fabs(a.d - .01f) > std::fabs(b.d - .01f); });
  std::printf("paint: %zu triangles, %zu samples on asphalt, %zu off it, %zu floating >30 mm, %zu sunk <4 mm, %zu outside 5..15 mm\n",
              paint.size(), samples, none, floatN, sunk, band);
  {  // remaining defects grouped by 5 m cell, worst first
    std::vector<std::pair<uint64_t, Bad>> cells; std::unordered_map<uint64_t, size_t> at; std::vector<size_t> n;
    for (const Bad& b : worst) {
      uint64_t key = (uint64_t(uint32_t(int(std::floor(b.p.x / 5)))) << 32) | uint32_t(int(std::floor(b.p.z / 5)));
      auto [it, fresh] = at.emplace(key, cells.size()); if (fresh) { cells.push_back({key, b}); n.push_back(0); } n[it->second]++;
    }
    for (size_t k = 0; k < cells.size() && k < 15; k++)
      std::printf("  worst %+.3f m at %.2f %.2f y %.2f (%zu samples in its 5 m cell)\n", cells[k].second.d, cells[k].second.p.x, cells[k].second.p.z, cells[k].second.p.y, n[k]);
    std::printf("paint defects in %zu cells of 5 m\n", cells.size());
  }
  std::printf("paint 0.3..2 m from the nearest asphalt (FAULT gap/grade sites): %zu samples, worst %+.3f m at %.2f %.2f\n", detached, worstDetached.d, worstDetached.p.x, worstDetached.p.z);
  for (int z = 0; z < 2; z++) std::printf("street 201 zebra %d at %.1f,%.1f: %zu samples, %zu off\n", z + 1, zebra[z].x, zebra[z].z, zs[z], zbad[z]);
  CHECK(paint.size() > 50000 && samples > paint.size() * 10, "paint coverage %zu triangles %zu samples", paint.size(), samples);
  for (int z = 0; z < 2; z++) CHECK(zs[z] > 400 && zbad[z] == 0, "Street 201 zebra %d: %zu of %zu samples under or floating", z + 1, zbad[z], zs[z]);
  CHECK(floatN + sunk <= size_t(0), "paint off the surface: %zu floating, %zu sunk", floatN, sunk);
  CHECK(st.bytes < 98u * 1048576u, "geometry %.1f MB over 98 MB", st.bytes / 1048576.0);
  std::printf(fails ? "roadpaint: %d failures\n" : "roadpaint: ok\n", fails);
  return fails ? 1 : 0;
}
