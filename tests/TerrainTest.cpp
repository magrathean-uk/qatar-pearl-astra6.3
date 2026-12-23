// Terrain layer checks on the real map: budgets, surveyed features, water grouping, far sheet, coverage, ground probe, trench, roads, key 1 park, railings, footbridges.
#include "Terrain.hpp"
#include "Geo.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "Roads.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <vector>
using namespace pearl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct TriIndex {
  struct T { Vec3 a, b, c; uint32_t mat; uint32_t mesh; };
  std::vector<T> t; std::unordered_map<int64_t, std::vector<int>> g; float cell = 20;
  static int64_t key(int x, int z) { return (int64_t(x) << 32) ^ uint32_t(z); }
  void add(const Mesh& m, uint32_t id) {
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      const Vertex &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &c = m.v[m.i[i + 2]];
      int idx = int(t.size()); t.push_back({a.p, b.p, c.p, a.mat, id});
      float x0 = std::min({a.p.x, b.p.x, c.p.x}), x1 = std::max({a.p.x, b.p.x, c.p.x}), z0 = std::min({a.p.z, b.p.z, c.p.z}), z1 = std::max({a.p.z, b.p.z, c.p.z});
      if (x1 - x0 > 4000 || z1 - z0 > 4000) continue;  // horizon sea
      for (int x = int(std::floor(x0 / cell)); x <= int(std::floor(x1 / cell)); x++)
        for (int z = int(std::floor(z0 / cell)); z <= int(std::floor(z1 / cell)); z++) g[key(x, z)].push_back(idx);
    }
  }
  // all surface heights at (x,z) with their materials
  template <class F> void at(float x, float z, F f) const {
    auto it = g.find(key(int(std::floor(x / cell)), int(std::floor(z / cell)))); if (it == g.end()) return;
    for (int id : it->second) {
      const T& q = t[id];
      float d = (q.b.z - q.c.z) * (q.a.x - q.c.x) + (q.c.x - q.b.x) * (q.a.z - q.c.z); if (std::fabs(d) < 1e-9f) continue;
      float l1 = ((q.b.z - q.c.z) * (x - q.c.x) + (q.c.x - q.b.x) * (z - q.c.z)) / d, l2 = ((q.c.z - q.a.z) * (x - q.c.x) + (q.a.x - q.c.x) * (z - q.c.z)) / d, l3 = 1 - l1 - l2;
      if (l1 < -1e-5f || l2 < -1e-5f || l3 < -1e-5f) continue;
      f(q.a.y * l1 + q.b.y * l2 + q.c.y * l3, q.mat, q.mesh);
    }
  }
};

static void checkClockPond(const MapData& map, const TerrainField& field, const TriIndex& ti) {
  auto pond = std::find_if(map.ways.begin(), map.ways.end(), [](const Way& w) { return w.id == 446414603; });
  bool surveyed = pond != map.ways.end() && pond->closed && pond->pts.size() == 27 && pond->get("water") == "pond";
  CHECK(surveyed, "clock pond survey missing");
  if (!surveyed) return;
  const auto& ring = pond->pts;
  // Measure the emitted surface independently of the polygon triangulator.
  double area = 0;
  for (const auto& t : ti.t) {
    if (t.mat != Water || t.a.y != .245f || t.b.y != .245f || t.c.y != .245f) continue;
    Vec3 p = (t.a + t.b + t.c) / 3.f;
    if (std::abs(p.x + 1322) > 45 || std::abs(p.z + 158) > 30) continue;
    CHECK(pointInRing(ring, p.x, p.z), "clock water outside survey at %.2f,%.2f", p.x, p.z);
    area += .5 * cross(t.b - t.a, t.c - t.a).y;
  }
  CHECK(std::abs(area - 2169.50) < .05, "clock pond %.3f m2, expected 2169.50", area);
  auto wet = [&](Vec3 p) {
    float top = .20f; // Roads' island grass
    uint32_t mat = Grass;
    bool bank = false;
    ti.at(p.x, p.z, [&](float y, uint32_t m, uint32_t) {
      if (m == Sand && y < -.4f) bank = true;
      if (y > top) { top = y; mat = m; }
    });
    return !bank && mat == Water && std::abs(top - .245f) < .001f && field.kind(p.x, p.z) == Ground::Lagoon &&
           field.water(p.x, p.z) && !field.sea(p.x, p.z) && field.height(p.x, p.z) == .245f;
  };
  CHECK(wet({-1322, 0, -158}), "clock centre not above the island grass");
  // Probe both sides of every surveyed edge, including the four planting recesses.
  int edges = 0;
  for (size_t i = 0; i < ring.size(); ++i) {
    Vec3 a = ring[i], b = ring[(i + 1) % ring.size()], mid = (a + b) * .5f;
    Vec3 out = unit(cross(b - a, Vec3{0, 1, 0})) * .10f;
    if (pointInRing(ring, mid.x + out.x, mid.z + out.z)) out = -out;
    bool lip = false;
    ti.at(mid.x + out.x, mid.z + out.z, [&](float y, uint32_t m, uint32_t) {
      if (m == Stone && std::abs(y - .325f) < .001f) lip = true;
    });
    if (lip && wet(mid - out)) ++edges;
  }
  CHECK(edges == 27, "clock pond water and stone lip on %d/27 edges", edges);
  std::printf("clock pond: %.2f m2 above grass, %d/27 edges with water and stone lip\n", area, edges);
  for (Vec3 p : {Vec3{-1334,0,-170}, Vec3{-1306,0,-177}, Vec3{-1291,0,-160}, Vec3{-1345,0,-149}, Vec3{-1322,0,-132}}) {
    bool spill = false;
    ti.at(p.x, p.z, [&](float y, uint32_t m, uint32_t) { if (m == Water && y > -1.4f) spill = true; });
    CHECK(!spill && !field.water(p.x, p.z), "clock water on dry ground at %.1f,%.1f", p.x, p.z);
  }
  Way land{1, true, {{-1400,0,-220}, {-1100,0,-220}, {-1100,0,-100}, {-1400,0,-100}}, {{"pearl","land"}}};
  MapData dry{{land}};
  TerrainField absent(dry);
  CHECK(!absent.water(-1322, -158) && absent.height(-1322, -158) < .20f, "clock pond created without map water");
  MapData other{{land, *pond, *pond}};
  other.ways[1].id = 2;
  for (auto& p : other.ways[2].pts) p.x += 150;
  TerrainField fallback(other);
  CHECK(fallback.height(-1322, -158) == -.32f && fallback.height(-1172, -158) == -.32f,
        "unrelated or relocated pond received the clock datum");
}

// A closed path way keeps its last edge: the walk, its joint at the seam and the probe all cover it.
static void checkClosedPath() {
  auto ring = [](int64_t id, bool closed, std::vector<Vec3> pts, std::unordered_map<std::string, std::string> tags) {
    Way w; w.id = id; w.closed = closed; w.pts = std::move(pts);
    for (auto& [k, v] : tags) w.tags[k] = v;
    return w;
  };
  MapData map;
  map.ways.push_back(ring(1, true, {{-60, 0, -60}, {60, 0, -60}, {60, 0, 60}, {-60, 0, 60}}, {{"pearl", "land"}}));
  map.ways.push_back(ring(2, true, {{-20, 0, -20}, {20, 0, -20}, {20, 0, 20}, {-20, 0, 20}},
                          {{"pearl", "path"}, {"highway", "footway"}, {"pearl:width", "2.0"}}));
  Scene s; buildTerrainStats(s, map);
  TriIndex ti; for (size_t i = 0; i < s.meshes.size(); i++) ti.add(s.meshes[i], uint32_t(i));
  TerrainField field(map);
  int covered = 0, probed = 0, samples = 0;
  for (float z = -20.9f; z <= 20.9f; z += .55f) for (float x : {-20.9f, -20.f, -19.1f}) {  // the edge from the last point to the first
    if (std::fabs(z) > 20 && std::hypot(x + 20, std::fabs(z) - 20) > .9f) continue;         // round corner joints
    samples++;
    ti.at(x, z, [&, hit = false](float y, uint32_t m, uint32_t) mutable { if (!hit && m == Pavers && std::fabs(y + .018f) < .001f) { hit = true; covered++; } });
    probed += field.kind(x, z) == Ground::Paved && std::fabs(field.height(x, z) + .018f) < .001f;
  }
  CHECK(samples > 200 && covered == samples && probed == samples, "closed path: %d drawn and %d probed of %d points on its last edge", covered, probed, samples);
  CHECK(field.kind(0, 0) == Ground::Land && field.kind(-23, 0) == Ground::Land, "closed path spills over the land beside it");
}
// The far sheet has the holes of the near one: a pond and a canal stay open beyond the range of the near ground.
static void checkFarSheet(const Scene& s, size_t first) {
  std::vector<char> distant(s.meshes.size(), 0);
  for (auto& o : s.objects) if (o.mesh >= first && o.nearD == 1200.f && length(o.p) < 1e-3f) distant[o.mesh] = 1;
  TriIndex ti; for (size_t i = first; i < s.meshes.size(); i++) if (distant[i]) ti.add(s.meshes[i], uint32_t(i));
  auto top = [&](float x, float z) { float y = -99; ti.at(x, z, [&](float h, uint32_t, uint32_t) { y = std::max(y, h); }); return y; };
  float pond = top(-1192, -183), canal = top(-411, -942), bank = top(-1192, -230);
  CHECK(pond < -.33f, "far ground over the pond at -1192,-183 (y %.3f)", pond);
  CHECK(canal < -1.51f, "far ground over the canal at -411,-942 (y %.3f)", canal);
  CHECK(bank > -.32f && bank < 0, "no far ground beside the pond (y %.3f)", bank);
}
// The probe against the ground that is drawn: at random points on land its height is the topmost ground or water
// triangle, or the surface of a surveyed garden above that, and lawn and water are told from paving.
static void checkProbe(const Scene& s, size_t first, const TerrainField& field, const RoadFootprint& roads, const TriIndex& all) {
  std::vector<char> sheet(s.meshes.size(), 0);
  for (auto& o : s.objects) if (o.mesh >= first && o.nearD == 0 && (o.farD == 2000.f || o.farD == 24000.f) && length(o.p) < 1e-3f) sheet[o.mesh] = 1;
  TriIndex ground; for (size_t i = first; i < s.meshes.size(); i++) if (sheet[i]) ground.add(s.meshes[i], uint32_t(i));
  size_t n = 0, miss = 0; uint32_t r = 777;
  auto rnd = [&]() { r = r * 1664525u + 1013904223u; return float(r >> 8) / 16777216.f; };
  for (int k = 0; k < 30000; k++) {
    float x = -2600; x += 3800 * rnd(); float z = -1600; z += 2400 * rnd();
    Ground g = field.kind(x, z); float h = field.height(x, z), top = -99, near = 1; uint32_t mat = 0;
    if (g == Ground::Sea || g == Ground::Canal || g == Ground::Trench || roads.onCarriageway(x, z, 0)) continue;
    ground.at(x, z, [&](float y, uint32_t m, uint32_t) { if (y > top) { top = y; mat = m; } });
    all.at(x, z, [&](float y, uint32_t, uint32_t) { near = std::min(near, std::fabs(y - h)); });
    bool drawn = std::fabs(top - h) < .0015f && (mat == Water) == field.water(x, z) && (mat == Grass) == (g == Ground::Grass);
    bool garden = h > top && near < .0015f;
    n++;
    if (!drawn && !garden) { if (miss < 5) std::printf("  probe %.1f,%.1f kind %d y %.3f, drawn %.3f mat %u\n", x, z, int(g), h, top, mat); miss++; }
  }
  std::printf("probe: %zu of %zu points match the drawn ground\n", n - miss, n);
  CHECK(n > 10000 && miss * 200 < n, "probe differs from the drawn ground at %zu of %zu points", miss, n);
  CHECK(field.kind(-1320, -263) == Ground::Paved && std::fabs(field.height(-1320, -263) + .035f) < 1e-4f, "parking area under the garden it overlaps");
  CHECK(field.kind(-387, -613) == Ground::Pool && std::fabs(field.height(-387, -613) - .34f) < 1e-4f, "fountain water height %.3f", field.height(-387, -613));
}

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  Scene s; s.meshes.push_back({}); size_t m0 = s.meshes.size();
  auto t0 = std::chrono::steady_clock::now();
  TerrainStats st = buildTerrainStats(s, map);
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  std::printf("terrain: %.0f ms, %zu meshes, %zu instances, %zu verts, %zu tris, %.1f MB (water %zu meshes %.1f MB), chunks %zu near %zu far\n", ms, st.meshes,
              st.instances, st.vertices, st.triangles, st.bytes / 1048576.0, st.waterMeshes, st.waterBytes / 1048576.0, st.groundChunks, st.farChunks);
  std::printf("coast %.1f km (%zu edges: quay %zu armour %zu beach %zu), quay %.1f km, canal cuts %zu, trench cuts %zu, breakwaters %zu\n", st.coastKm,
              st.coastEdges, st.quayEdges, st.armourEdges, st.beachEdges, st.quayKm, st.canalCuts, st.trenchCuts, st.breakwaters);
  std::printf("paths %zu (%.1f km), areas %zu, inland water %zu, pools %zu, footbridges %zu, rail panels %zu (%.1f km), piers %zu, balusters %zu, rocks %zu\n",
              st.paths, st.pathKm, st.areas, st.inlandWater, st.pools, st.footbridges, st.railPanels, st.railKm, st.piers, st.balusters, st.rocks);
  for (auto& n : st.notes) std::printf("note: %s\n", n.c_str());
  for (auto& n : st.rejected) CHECK(false, "surveyed feature missing from the tracked map: %s", n.c_str());
  CHECK(st.bytes < 55u * 1048576u, "terrain %.1f MB over 55 MB", st.bytes / 1048576.0);
  CHECK(st.footbridges >= 20, "only %zu footbridges", st.footbridges);
  CHECK(st.railPanels >= 300, "only %zu rail panels", st.railPanels);
  CHECK(st.coastKm > 20 && st.quayKm > 5, "coast %.1f km quay %.1f km", st.coastKm, st.quayKm);
  CHECK(st.trenchCuts > 0, "no sea cell cut for tunnels");
  // water purity and validity
  size_t bad = 0, waterMeshes = 0, tris = 0, flipped = 0, invalidTemplates = 0;
  for (size_t i = m0; i < s.meshes.size(); i++) {
    const Mesh& m = s.meshes[i]; size_t w = 0;
    for (const auto& v : m.v) if (v.mat == Water) {
      ++w;
      if (v.p.y == .245f && std::abs(v.p.x + 1322) < 45 && std::abs(v.p.z + 158) < 30)
        CHECK(v.c.z > v.c.y && v.c.y > .72f && v.c.x < .5f, "clock water missing pool-blue tint");
    }
    if (w && w != m.v.size()) bad++;
    if (w) waterMeshes++;
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]]; Vec3 n = cross(b.p - a.p, c.p - a.p); tris++;
      if (length(n) < 1e-9f || dot(n, a.n + b.n + c.n) < 0) { if (flipped < 400 && flipped % 40 == 0) std::printf("  folded tri mesh %zu mat %u at %.2f,%.2f,%.2f\n", i, a.mat, a.p.x, a.p.y, a.p.z); flipped++; }
    }
    if (i + 7 >= s.meshes.size()) { std::string e = Geo::validate(m); if (!e.empty()) { invalidTemplates++; std::printf("  template %zu: %s\n", i, e.c_str()); } }
  }
  CHECK(bad == 0, "%zu meshes mix Water with other materials", bad);
  CHECK(invalidTemplates == 0, "%zu instanced templates fail Geo::validate", invalidTemplates);
  CHECK(flipped * 1000 < tris, "%zu of %zu triangles fold against their normals", flipped, tris);
  std::printf("winding: %zu of %zu triangles folded (sharp shore corners)\n", flipped, tris);
  CHECK(waterMeshes >= 5, "water meshes %zu", waterMeshes);
  // origin-placed meshes (chunks, footbridges) into a triangle index; instanced templates are excluded
  std::vector<char> atOrigin(s.meshes.size(), 0), instanced(s.meshes.size(), 0);
  for (auto& o : s.objects) { if (o.mesh < m0) continue; if (length(o.p) < 1e-3f && o.yaw == 0 && o.nearD < 1) atOrigin[o.mesh] = 1; else instanced[o.mesh] = 1; }
  TriIndex ti; for (size_t i = m0; i < s.meshes.size(); i++) if (atOrigin[i] && !instanced[i]) ti.add(s.meshes[i], uint32_t(i));
  // Abraj trench: nothing from Terrain over the sunk carriageway
  for (Vec3 p : {Vec3{-1309.4f, 0, -195.9f}, Vec3{-1300.f, 0, -197.f}}) {
    float top = -99; ti.at(p.x, p.z, [&](float y, uint32_t, uint32_t) { top = std::max(top, y); });
    CHECK(top < -6.2f, "terrain covers the Abraj trench at %.1f,%.1f (y %.2f)", p.x, p.z, top);
  }
  RoadFootprint fp(map); TerrainField tf(map);
  checkClockPond(map, tf, ti);
  checkClosedPath();
  checkFarSheet(s, m0);
  checkProbe(s, m0, tf, fp, ti);
  CHECK(tf.kind(-1309.4f, -195.9f) == Ground::Trench, "field: Abraj point not trench");
  // no terrain above any at-grade carriageway
  size_t roadPts = 0, poke = 0;
  for (const Way& w : map.ways) {
    if (w.get("pearl") != "road" || w.pts.size() < 2 || isBridge(w) || isTunnel(w) || wayHasExplicitHeight(w)) continue;
    for (size_t i = 1; i < w.pts.size(); i++) for (float t : {0.25f, 0.75f}) {
      Vec3 p = w.pts[i - 1] + (w.pts[i] - w.pts[i - 1]) * t; roadPts++;
      float top = -99; ti.at(p.x, p.z, [&](float y, uint32_t, uint32_t) { top = std::max(top, y); });
      if (top > -0.005f) { if (poke < 5) std::printf("  poke %.1f,%.1f y %.3f way %lld\n", p.x, p.z, top, (long long)w.id); poke++; }
    }
  }
  CHECK(poke * 1000 < roadPts, "terrain pokes above %zu of %zu carriageway samples", poke, roadPts);
  // tunnel portals: no ground over any ramp deck (preview7 strip at -1502,-189 where the deck sank through the pavers
  // between -0.035 and -0.2 m), and ground still meets both deck edges where the ramp is shallow (no side gaps)
  size_t tunnels = 0, rampPts = 0, strip = 0, sidePts = 0, sideGap = 0, boulevard = 0, deepCover = 0;
  for (const Way& w : map.ways) {
    if (w.get("pearl") != "road" || w.pts.size() < 2 || isBridge(w) || !isTunnel(w)) continue;
    tunnels++; float L = wayLength(w), hw = roadHalfWidth(w), acc = 0;
    for (size_t i = 1; i < w.pts.size(); i++) {
      Vec3 a = w.pts[i - 1], b = w.pts[i]; a.y = b.y = 0; float l = std::hypot(b.x - a.x, b.z - a.z); if (l < 0.05f) continue;
      Vec3 d = (b - a) / l, r{-d.z, 0, d.x};
      for (float t = 0; t < l; t += 0.5f) {
        Vec3 c = a + d * t; float y = wayHeight(w, acc + t, L); if (y > -0.005f) continue;
        bool deep = y <= -0.2f;   // covered boxes may carry ground over their roof; the portal ramps above -0.2 m are open
        for (float o : {-0.85f, 0.f, 0.85f}) {
          Vec3 p = c + r * (hw * o); float top = -99; rampPts++;
          ti.at(p.x, p.z, [&](float h, uint32_t m, uint32_t) { if (m != Water && h < 0.3f) top = std::max(top, h); });
          if (deep) { deepCover += top > y - 0.005f; continue; }
          if (top > y - 0.005f) {
            if (strip < 5) std::printf("  ground over ramp %.1f,%.1f deck %.3f ground %.3f way %lld\n", p.x, p.z, y, top, (long long)w.id);
            strip++; if (std::hypot(p.x + 1502.f, p.z + 189.f) < 40.f) boulevard++;
          }
        }
        if (y <= -0.2f) continue;
        for (float sd : {-1.f, 1.f}) {
          Vec3 p = c + r * (sd * (hw + 0.12f)); Ground g = tf.kind(p.x, p.z);
          if (fp.onCarriageway(p.x, p.z, y) || fp.onCarriageway(p.x, p.z, 0)) continue;   // a joining carriageway
          if (g != Ground::Land && g != Ground::Grass && g != Ground::Paved && g != Ground::Beach) continue;
          bool has = false; sidePts++;
          ti.at(p.x, p.z, [&](float h, uint32_t m, uint32_t) { if (m != Water && h > -0.12f && h < 0.3f) has = true; });
          if (!has) { if (sideGap < 5) std::printf("  side gap %.1f,%.1f deck %.3f way %lld\n", p.x, p.z, y, (long long)w.id); sideGap++; }
        }
      }
      acc += l;
    }
  }
  std::printf("tunnel ramps: %zu ways, %zu deck samples, %zu under ground (%zu at Pearl Boulevard), side %zu gaps of %zu, deep covered %zu\n", tunnels,
              rampPts, strip, boulevard, sideGap, sidePts, deepCover);
  CHECK(tunnels >= 2 && rampPts > 1000, "tunnel ramps: %zu ways %zu samples", tunnels, rampPts);
  CHECK(strip == 0, "ground lies over %zu of %zu tunnel deck samples (%zu at Pearl Boulevard)", strip, rampPts, boulevard);
  CHECK(sidePts > 100 && sideGap == 0, "%zu of %zu shallow ramp edge samples have no ground", sideGap, sidePts);
  // coverage: land, sea and the key 1 park
  size_t landN = 0, landMiss = 0, seaN = 0, seaMiss = 0; uint32_t r = 12345;
  auto rnd = [&]() { r = r * 1664525u + 1013904223u; return float(r >> 8) / 16777216.f; };
  for (int k = 0; k < 6000; k++) {
    float x = -2600 + 3800 * rnd(), z = -1600 + 2400 * rnd();
    Ground g = tf.kind(x, z); bool hasLand = false, hasWater = false;
    ti.at(x, z, [&](float y, uint32_t mat, uint32_t) { if (mat == Water && std::fabs(y + 1.5f) < 0.01f) hasWater = true; if (mat != Water && y > -0.12f && y < 0.5f) hasLand = true; });
    if (g == Ground::Land || g == Ground::Grass || g == Ground::Paved || g == Ground::Beach) { landN++; if (!hasLand) { if (landMiss < 5) std::printf("  land gap %.1f,%.1f\n", x, z); landMiss++; } }
    if (g == Ground::Sea) { seaN++; if (!hasWater) { if (seaMiss < 5) std::printf("  sea gap %.1f,%.1f\n", x, z); seaMiss++; } }
  }
  std::printf("coverage: land %zu/%zu, sea %zu/%zu\n", landN - landMiss, landN, seaN - seaMiss, seaN);
  CHECK(landN > 1000 && landMiss * 200 < landN, "land coverage gaps %zu of %zu", landMiss, landN);
  CHECK(seaN > 500 && seaMiss == 0, "sea gaps %zu of %zu", seaMiss, seaN);
  int grassHits = 0, roseHits = 0;
  for (float dz = -10; dz <= 40; dz += 2) for (float dx = 6; dx <= 24; dx += 2) {
    float top = -99; uint32_t mat = 0;
    ti.at(-378.f + dx, -770.f - dz, [&](float y, uint32_t m, uint32_t) { if (y > top) { top = y; mat = m; } });
    if (mat == Grass) grassHits++;
    if (mat == Pavers && top > -0.03f) roseHits++;
  }
  std::printf("key 1 park: grass %d, walk %d samples\n", grassHits, roseHits);
  CHECK(grassHits > 120 && roseHits > 10, "key 1 park lawn %d / walk %d", grassHits, roseHits);
  // railings: never on a carriageway; Gewan entrance gets no pedestrian duplicate
  size_t railOnRoad = 0, rails = 0;
  for (auto& o : s.objects) {
    if (o.mesh < m0 || !instanced[o.mesh] || o.farD > 150 || o.nearD > 0 || s.meshes[o.mesh].v.empty() || s.meshes[o.mesh].v[0].mat != Metal) continue;
    if (std::fabs(o.pitch) > 1e-4f) continue;  // footbridge panels
    rails++;
    Vec3 f = forward(o.yaw); float L = 2.4f * o.scale.z;
    for (float t : {0.f, 0.5f, 1.f}) { Vec3 q = o.p + f * (L * t); if (fp.onCarriageway(q.x, q.z, 0)) { railOnRoad++; break; } }
  }
  size_t rockOnRoad = 0, rocksN = 0;
  for (auto& o : s.objects) {
    if (o.mesh < m0 || !instanced[o.mesh] || s.meshes[o.mesh].v.empty() || s.meshes[o.mesh].v[0].mat != Stone || o.farD != 450.f) continue;
    rocksN++; if (fp.onCarriageway(o.p.x, o.p.z, 0)) rockOnRoad++;
  }
  CHECK(rockOnRoad == 0, "%zu of %zu stone instances on a carriageway", rockOnRoad, rocksN);
  CHECK(rails > 200 && railOnRoad == 0, "%zu of %zu quay rail panels on a carriageway", railOnRoad, rails);
  size_t gewanDup = 0;
  for (size_t i = m0; i < s.meshes.size(); i++) if (atOrigin[i] && s.meshes[i].v.size() < 60000) {
    Vec3 lo, hi; Geo::bounds(s.meshes[i], lo, hi); if (hi.y < 0.5f) continue;   // only raised (bridge) meshes
    Vec3 c = (lo + hi) * 0.5f; if (std::hypot(c.x + 1770.f, c.z + 230.f) < 120.f && hi.x - lo.x < 300) gewanDup++;
  }
  CHECK(gewanDup == 0, "%zu raised terrain meshes near the Gewan entrance", gewanDup);
  // optional top-down picture of the top terrain surface colour: TERRAIN_PPM=file x0 z0 metres-per-pixel
  if (const char* ppm = std::getenv("TERRAIN_PPM")) {
    float x0 = std::getenv("TERRAIN_X0") ? std::atof(std::getenv("TERRAIN_X0")) : -720.f, z0 = std::getenv("TERRAIN_Z0") ? std::atof(std::getenv("TERRAIN_Z0")) : -1060.f;
    float mpp = std::getenv("TERRAIN_MPP") ? std::atof(std::getenv("TERRAIN_MPP")) : 0.5f; int W = 1000, H = 1000;
    FILE* f = std::fopen(ppm, "wb"); std::fprintf(f, "P6 %d %d 255\n", W, H);
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
      float x = x0 + i * mpp, z = z0 + j * mpp, top = -99; Color c{0, 0, 0}; uint32_t mat = 0;
      ti.at(x, z, [&](float y, uint32_t m, uint32_t) { if (y > top) { top = y; mat = m; } });
      static const Color pal[] = {{.9f,.9f,.85f},{.3f,.3f,.3f},{.85f,.7f,.6f},{.7f,.7f,.7f},{.95f,.92f,.8f},{.95f,.85f,.6f},{.35f,.65f,.25f},{.5f,.35f,.2f},{.6f,.8f,.9f},{.2f,.15f,.1f}};
      c = mat < 10 ? pal[mat] : (mat == Water ? Color{.1f, .4f, .6f} : Color{1, 0, 1});
      if (mat == Water && top > -1.4f) c = {.3f, .75f, .85f};
      if (top < -50) c = {0, 0, 0};
      if (top > 0.2f && mat != Water) c = c * 0.75f;
      unsigned char px[3] = {(unsigned char)(c.x * 255), (unsigned char)(c.y * 255), (unsigned char)(c.z * 255)}; std::fwrite(px, 1, 3, f);
    }
    std::fclose(f);
  }
  std::printf(fails ? "terrain: %d FAILED\n" : "terrain: all checks passed\n", fails);
  return fails ? 1 : 0;
}
