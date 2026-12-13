// Exact terrain ground packing: synthetic cases, then the supplied map. See docs/TerrainPack.md.
#include "TerrainPack.hpp"
#include "Map.hpp"
#include "Terrain.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static bool sameBytes(const Vertex& a, const Vertex& b) { return std::memcmp(&a, &b, sizeof(Vertex)) == 0; }
// Every index position of the packed mesh selects the same 48 bytes as before.
static bool sameStream(const Mesh& a, const Mesh& b) {
  if (a.i.size() != b.i.size()) return false;
  for (size_t k = 0; k < a.i.size(); ++k)
    if (a.i[k] >= a.v.size() || b.i[k] >= b.v.size() || !sameBytes(a.v[a.i[k]], b.v[b.i[k]])) return false;
  return true;
}
static size_t repeats(Mesh m) { std::vector<uint32_t> t, r; return terrain_pack::compact(m, t, r); }
static Vertex vx(float x, float y, float z, uint32_t mat = Grass) { Vertex v; v.p = {x, y, z}; v.n = {0, 1, 0}; v.mat = mat; return v; }

static void synthetic() {
  std::vector<uint32_t> t, r;
  Vertex a = vx(0, 0, 0), b = vx(1, 0, 0), c = vx(0, 0, 1), negz = vx(-0.f, 0, 0), seam = a, unused = vx(9, 9, 9);
  seam.u = 1;
  Mesh m;
  m.v = {a, b, c, a, unused, b, c, negz, seam, unused};
  m.i = {0, 1, 2, 3, 5, 6, 7, 1, 2, 8, 5, 6, 2, 1, 0};
  const Mesh o = m;
  CHECK(terrain_pack::compact(m, t, r) == 4, "synthetic removed %zu", o.v.size() - m.v.size());
  CHECK(sameStream(o, m), "synthetic stream changed");
  CHECK(m.v.size() == 6 && sameBytes(m.v[0], a) && sameBytes(m.v[1], b) && sameBytes(m.v[2], c) && sameBytes(m.v[3], unused) &&
        sameBytes(m.v[4], negz) && sameBytes(m.v[5], seam), "first occurrences, order, signed zero, UV seam or unused unique vertex");
  Mesh again = m;
  CHECK(terrain_pack::compact(again, t, r) == 0 && again.v.size() == m.v.size() && again.i == m.i, "not idempotent");
  for (uint32_t mat : {uint32_t(Water), uint32_t(Lamp)}) {
    Mesh w = o; w.v[6].mat = mat; const Mesh w0 = w;
    CHECK(terrain_pack::compact(w, t, r) == 0 && w.v.size() == w0.v.size() && w.i == w0.i, "material %u packed", mat);
  }
  Mesh bad = o; bad.i.back() = uint32_t(bad.v.size()); const Mesh bad0 = bad;
  CHECK(terrain_pack::compact(bad, t, r) == 0 && bad.v.size() == bad0.v.size() && bad.i == bad0.i, "out-of-range mesh packed");
  Mesh empty;
  CHECK(terrain_pack::compact(empty, t, r) == 0, "empty mesh");
  std::vector<Mesh> run = {o, bad0, o};
  auto res = terrain_pack::pack(run);
  CHECK(res.meshes == 3 && res.packed == 2 && res.removed == 8 && sameStream(o, run[2]) && run[1].v.size() == bad0.v.size(), "pack run");
}

// The near and far ground sinks: one placement each in these two distance bands.
static bool groundBand(const Instance& in) { return (in.nearD == 0 && in.farD == 2000) || (in.nearD == 1200 && in.farD == 16000); }

// Writes every expanded triangle corner, then the instances and barriers, in order.
static int dump(const char* path) {
  MapData map = loadMap("assets/pearl.map");
  Scene s; TerrainStats st = buildTerrainStats(s, map);
  std::FILE* f = std::fopen(path, "wb");
  if (!f) return 2;
  uint64_t n = s.meshes.size(); std::fwrite(&n, 8, 1, f);
  for (const Mesh& m : s.meshes) {
    n = m.i.size(); std::fwrite(&n, 8, 1, f);
    for (uint32_t i : m.i) { Vertex v{}; if (i < m.v.size()) v = m.v[i]; std::fwrite(&v, sizeof v, 1, f); }
  }
  n = s.objects.size(); std::fwrite(&n, 8, 1, f); std::fwrite(s.objects.data(), sizeof(Instance), s.objects.size(), f);
  n = s.barriers.size(); std::fwrite(&n, 8, 1, f); std::fwrite(s.barriers.data(), sizeof(RoadBarrier), s.barriers.size(), f);
  std::fclose(f);
  std::printf("dump: %zu B, %zu verts, %zu triangles, %zu meshes, %zu instances\n", st.bytes, st.vertices, st.triangles, st.meshes, st.instances);
  return 0;
}

static void island(bool hooked) {
  MapData map = loadMap("assets/pearl.map");
  Scene s;
  auto t0 = std::chrono::steady_clock::now();
  TerrainStats st = buildTerrainStats(s, map);
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  size_t bytes = 0, verts = 0;
  for (const Mesh& m : s.meshes) { bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4; verts += m.v.size(); }
  CHECK(bytes == st.bytes && verts == st.vertices, "statistics %zu B %zu verts, scene %zu B %zu verts", st.bytes, st.vertices, bytes, verts);
  std::vector<int> uses(s.meshes.size()); std::vector<char> band(s.meshes.size());
  for (const Instance& in : s.objects) { uses[in.mesh]++; band[in.mesh] = groundBand(in); }
  std::vector<uint32_t> t, r;
  size_t chunks = 0, removed = 0, other = 0;
  double packMs = 0;
  for (size_t k = 0; k < s.meshes.size(); ++k) {
    const Mesh& o = s.meshes[k];
    if (!band[k] || uses[k] != 1) { other += repeats(o); continue; }
    ++chunks;
    Mesh m = o;
    auto p0 = std::chrono::steady_clock::now();
    removed += terrain_pack::compact(m, t, r);
    packMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - p0).count();
    CHECK(sameStream(o, m), "mesh %zu: expanded stream differs", k);
  }
  std::printf("terrain %.1f ms: %zu B, %zu verts, %zu triangles, %zu meshes, %zu ground and far chunks\n", ms, st.bytes, st.vertices, st.triangles,
              st.meshes, chunks);
  std::printf("chunks: %zu repeat vertices (%zu B) packed in %.1f ms; other non-water, non-lamp meshes: %zu (%zu B) left\n", removed,
              removed * sizeof(Vertex), packMs, other, other * sizeof(Vertex));
  CHECK(chunks >= 600, "only %zu ground chunks selected", chunks);
  if (hooked) CHECK(removed == 0, "hook left %zu repeat vertices in ground chunks", removed);
  else CHECK(removed * sizeof(Vertex) > 500000, "saving %zu B is below 500 kB", removed * sizeof(Vertex));
}

int main(int argc, char** argv) {
  if (argc == 3 && std::string(argv[1]) == "dump") return dump(argv[2]);
  synthetic();
  island(argc == 2 && std::string(argv[1]) == "--hooked");
  std::printf(fails ? "%d terrain pack failures\n" : "terrain pack ok\n", fails);
  return fails ? 1 : 0;
}
