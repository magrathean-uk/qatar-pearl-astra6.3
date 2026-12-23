#!/bin/bash
# Quays checks (docs/Quays.md): Qanat canal-front terraces on the real map over the Terrain, Roads and Landscape layers.
# Portable C++23; lane: test (Linux). tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-quays.XXXXXX")"
trap 'rm -rf "$out"' EXIT
cat > "$out/quays-test.cpp" <<'EOF'
#include "Quays.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include "Map.hpp"
#include <chrono>
#include <cstdio>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
struct View { const char* name; Vec3 eye; float yawDeg, pitchDeg, vfovDeg; int minItems; };
int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene sc;
  buildTerrain(sc, map); buildRoads(sc, map); buildLandscape(sc, map);
  const size_t before = sc.objects.size(), meshesBefore = sc.meshes.size();
  std::vector<Instance> prior(sc.objects.begin(), sc.objects.end());
  RoadFootprint fp(map);
  auto t0 = std::chrono::steady_clock::now();
  quays::Stats st = quays::build(sc, map, fp);
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  std::printf("quays: %.0f ms, %zu meshes, %zu instances, %zu tris, %.2f MB, %zu venues (%zu by cafe POIs), %zu tables, %zu parasols, "
              "%zu umbrellas, %zu planters, %zu host stands, %zu stanchions, %zu lanterns, %.0f m canal edge\n",
              ms, st.meshes, st.instances, st.triangles, st.bytes / 1048576.0, st.venues, st.poiVenues, st.tables, st.parasols, st.umbrellas,
              st.planters, st.hosts, st.stanchions, st.lanterns, st.frontageM);
  for (auto& n : st.notes) CHECK(false, "note: %s", n.c_str());
  CHECK(sc.meshes.size() - meshesBefore == st.meshes && sc.objects.size() - before == st.instances, "stats match the scene");
  for (size_t i = meshesBefore; i < sc.meshes.size(); i++) {
    std::string e = Geo::validate(sc.meshes[i]); CHECK(e.empty(), "mesh %zu: %s", i, e.c_str());
    for (auto& v : sc.meshes[i].v) if (v.mat == Leaves || v.mat == Sign || v.mat == Facade) { CHECK(false, "mesh %zu uses an atlas material", i); break; }
  }
  CHECK(st.bytes <= 10u * 1048576u, "unique geometry %.2f MB over 10 MiB", st.bytes / 1048576.0);
  CHECK(st.instances <= 3500, "%zu instances over 3500", st.instances);
  CHECK(st.venues >= 20 && st.tables >= 120 && st.parasols >= 40 && st.umbrellas >= 2 && st.planters >= 20 && st.hosts >= 10 && st.stanchions >= 40,
        "too little quay life");
  TerrainField tf(map);
  std::vector<std::vector<Vec3>> bld;
  for (const Way& w : map.ways) { std::string k = w.get("pearl"); if (w.closed && (k == "building" || k == "buildingpart")) bld.push_back(w.pts); }
  const auto& items = quays::items();
  size_t wet = 0, inB = 0, road = 0, overlap = 0, palm = 0;
  for (size_t i = 0; i < items.size(); i++) {
    const quays::Item& it = items[i];
    for (int k = 0; k <= 8; k++) {
      float a = 6.2832f * k / 8, r = k == 8 ? 0 : it.r; float x = it.p.x + r * std::cos(a), z = it.p.z + r * std::sin(a);
      if (tf.water(x, z)) { wet++; break; }
      bool b = false; for (auto& ring : bld) if (pointInRing(ring, x, z)) { b = true; break; }
      if (b) { inB++; break; }
      if (fp.onCarriageway(x, z, 0)) { road++; break; }
    }
    if (it.kind == quays::Kind::Umbrella || it.kind == quays::Kind::Parasol) continue;   // overhead canopies
    for (size_t j = i + 1; j < items.size(); j++) {
      const quays::Item& o = items[j]; if (o.kind == quays::Kind::Umbrella || o.kind == quays::Kind::Parasol) continue;
      if (std::hypot(o.p.x - it.p.x, o.p.z - it.p.z) < o.r + it.r - 0.02f) overlap++;
    }
    for (const Instance& in : prior) {   // tree trunks and lamp posts of earlier layers
      if (std::fabs(in.p.x - it.p.x) > 2 || std::fabs(in.p.z - it.p.z) > 2 || in.nearD > 60) continue;
      Vec3 lo, hi; Geo::bounds(sc.meshes[in.mesh], lo, hi);
      if (hi.y * in.scale.y > 3.f && hi.x - lo.x < 30 && std::hypot(in.p.x - it.p.x, in.p.z - it.p.z) < it.r + 0.1f) palm++;
    }
  }
  std::printf("footprints: %zu items, %zu wet, %zu in buildings, %zu on carriageway, %zu overlaps, %zu over tall trunks\n", items.size(), wet, inB, road, overlap, palm);
  CHECK(wet == 0 && inB == 0 && road == 0 && overlap == 0 && palm == 0, "footprint conflicts");
  size_t bridgeBlock = 0;
  for (const Way& w : map.ways) {
    if (w.get("bridge").empty() || w.pts.size() < 2 || (w.get("pearl") != "path" && w.get("pearl") != "road")) continue;
    for (Vec3 e : {w.pts.front(), w.pts.back()}) for (auto& it : items) if (std::hypot(it.p.x - e.x, it.p.z - e.z) < 5.f + it.r) bridgeBlock++;
  }
  CHECK(bridgeBlock == 0, "%zu items within 5 m of a bridge end", bridgeBlock);
  CHECK(!quays::blocked(-356.5f, -861.4f), "Street 201 crest blocked");
  const View views[] = {
    {"west (Street 201 crest)", {-356.5f, 4.03f, -861.4f}, -69, -6, 50, 6}, {"westclose", {-366, 2.25f, -862}, -66, -3, 50, 6},
    {"lcstop", {-349.3f, 1.6f, -858.7f}, -71, -1, 50, 6}, {"canal", {-451.5f, 3.8f, -803.3f}, -6, -9, 55, 4},
    {"canal2", {-462.5f, 2.8f, -748.8f}, 6, -6, 52, 0}, {"market", {-467.6f, 3.55f, -735.9f}, 7, -3, 56, 0},
    {"market2 (Corso Venezia)", {-700.2f, 2.97f, -799.9f}, 210, -3, 54, 0}, {"market3 (Corso Venezia)", {-641.9f, 4.2f, -758}, 76, -5, 50, 6},
    {"arrival", {-466.57f, 3.4f, -728}, 179, -8, 52, 0}, {"Corso Venezia south bridge", {-594, 2.6f, -920}, 60, -4, 50, 4}};
  for (const View& v : views) {
    float yaw = v.yawDeg * 0.0174533f, tv = std::tan(v.vfovDeg * 0.0087266f), th = tv * 16.f / 9.f;
    Vec3 f = forward(yaw), r = right(yaw);
    auto inView = [&](Vec3 p, float rad) { Vec3 d = p - v.eye; float z = dot(d, f); if (z < -rad) return false; float x = dot(d, r), y = d.y;
      return std::fabs(x) <= z * th + rad * 1.2f && std::fabs(y) <= z * tv + rad * 1.2f; };
    int n = 0; for (auto& it : items) { float d = std::hypot(it.p.x - v.eye.x, it.p.z - v.eye.z); if (d > 8 && d < 260 && inView(it.p + Vec3{0, 1, 0}, 0.5f)) n++; }
    size_t tri = 0, inst = 0;
    for (size_t i = before; i < sc.objects.size(); i++) {
      const Instance& o = sc.objects[i]; Vec3 lo, hi; Geo::bounds(sc.meshes[o.mesh], lo, hi); float rad = length(hi - lo) * 0.5f;
      float d = length(o.p - v.eye); if (d < o.nearD || d >= o.farD || !inView(o.p, rad)) continue;
      tri += sc.meshes[o.mesh].i.size() / 3; inst++;
    }
    std::printf("view %-28s %3d items in view, %4zu instances, %6zu tris\n", v.name, n, inst, tri);
    CHECK(n >= v.minItems, "%s: only %d quay items in view", v.name, n);
    CHECK(tri < 45000, "%s: %zu quay triangles", v.name, tri);
  }
  { Scene s2; s2.objects = prior; s2.meshes.assign(sc.meshes.begin(), sc.meshes.begin() + long(meshesBefore));
    std::vector<quays::Item> a = quays::items(); quays::build(s2, map, fp); const auto& b = quays::items();
    bool same = a.size() == b.size(); for (size_t i = 0; same && i < a.size(); i++) same = a[i].p.x == b[i].p.x && a[i].p.z == b[i].p.z && a[i].kind == b[i].kind;
    CHECK(same, "rebuild differs"); }
  if (fails) { std::printf("check-quays: %d failure(s)\n", fails); return 1; }
  std::printf("check-quays: ok\n");
  return 0;
}
EOF
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc "$out/quays-test.cpp" src/Terrain*.cpp src/Roads.cpp src/Landscape*.cpp src/Map.cpp -o "$out/quays-test"
"$out/quays-test" assets/pearl.map
