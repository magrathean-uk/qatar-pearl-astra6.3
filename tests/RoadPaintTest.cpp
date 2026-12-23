// Dense road paint check (docs/RoadPaint.md): every painted triangle, sampled at its corners, edges and interior,
// must sit 4..30 mm above the detail asphalt under it, on the same deck. Samples with no asphalt within 0.3 m are
// held to the counts below. Portable C++23.
#include "Roads.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <vector>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); fails++; } } while (0)
// Samples with no asphalt within 0.3 m of their height, mostly paint lapping past the asphalt edge, and those of them
// with asphalt 0.3..2 m above or below. Lower them when paint is repaired, never raise them for a new fault.
constexpr size_t kOffAsphalt = 3027, kDetached = 0;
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
// Samples grouped by 5 m cell, at most 15 lines, in the order given or fullest cell first. Returns the number of cells.
static size_t places(const std::vector<Bad>& bad, const char* what, bool fullest = false) {
  struct Cell { Bad first; size_t n; };
  std::vector<Cell> cells; std::unordered_map<uint64_t, size_t> at;
  for (const Bad& b : bad) {
    auto [it, fresh] = at.emplace(Grid::k(int(std::floor(b.p.x / 5)), int(std::floor(b.p.z / 5))), cells.size());
    if (fresh) cells.push_back({b, 0});
    cells[it->second].n++;
  }
  if (fullest) std::stable_sort(cells.begin(), cells.end(), [](const Cell& a, const Cell& b) { return a.n > b.n; });
  for (size_t k = 0; k < cells.size() && k < 15; k++)
    std::printf("  %s %+.3f m at %.2f %.2f y %.2f (%zu samples in its 5 m cell)\n", what, cells[k].first.d, cells[k].first.p.x, cells[k].first.p.z, cells[k].first.p.y, cells[k].n);
  return cells.size();
}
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
  std::vector<Bad> worst, bare, detached;  // bare: no asphalt within 2 m
  for (const Tri& t : paint) {
    Vec3 ce = (t.a + t.b + t.c) / 3.f;
    for (int i = 0; i <= 4; i++) for (int j = 0; i + j <= 4; j++) {
      Vec3 p = (t.a * float(i) + t.b * float(j) + t.c * float(4 - i - j)) * 0.25f;
      p = p + (ce - p) * 0.04f;  // just inside, off shared edges
      float h = surf.at(p.x, p.z, p.y, 0.3f);
      if (std::isnan(h)) {
        none++; float far = surf.at(p.x, p.z, p.y, 2.f);
        if (std::isnan(far)) bare.push_back({2, p}); else detached.push_back({p.y - far, p});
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
  std::printf("paint defects in %zu cells of 5 m\n", places(worst, "worst"));  // worst first
  std::sort(detached.begin(), detached.end(), [](const Bad& a, const Bad& b) { return std::fabs(a.d) > std::fabs(b.d); });
  std::printf("paint off the asphalt: %zu samples (ceiling %zu), %zu of them 0.3..2 m from it (ceiling %zu)\n", none, kOffAsphalt, detached.size(), kDetached);
  if (detached.size() > kDetached || none > kOffAsphalt) {
    places(detached, "detached");
    std::printf("no asphalt within 2 m in %zu cells of 5 m\n", places(bare, "bare, over", true));
  }
  for (int z = 0; z < 2; z++) std::printf("street 201 zebra %d at %.1f,%.1f: %zu samples, %zu off\n", z + 1, zebra[z].x, zebra[z].z, zs[z], zbad[z]);
  CHECK(paint.size() > 50000 && samples > paint.size() * 10, "paint coverage %zu triangles %zu samples", paint.size(), samples);
  for (int z = 0; z < 2; z++) CHECK(zs[z] > 400 && zbad[z] == 0, "Street 201 zebra %d: %zu of %zu samples under or floating", z + 1, zbad[z], zs[z]);
  CHECK(floatN + sunk <= size_t(0), "paint off the surface: %zu floating, %zu sunk", floatN, sunk);
  CHECK(detached.size() <= kDetached, "%zu paint samples hang over or lie under the asphalt, %zu recorded", detached.size(), kDetached);
  CHECK(none <= kOffAsphalt, "%zu paint samples without asphalt, %zu recorded", none, kOffAsphalt);
  CHECK(st.bytes < 98u * 1048576u, "geometry %.1f MB over 98 MB", st.bytes / 1048576.0);
  std::printf(fails ? "roadpaint: %d failures\n" : "roadpaint: ok\n", fails);
  return fails ? 1 : 0;
}
