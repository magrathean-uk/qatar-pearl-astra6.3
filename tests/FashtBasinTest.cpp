// FashtBasin checks on the real map: registration (fail closed), budget, bounds,
// winding and normals, seams, spray clock coherence, jet clearances, LOD and
// instancing. With -DFASHT_TERRAIN also the Terrain hook (no generic pool left,
// no duplicate basin, TerrainField Pool kept). Portable C++20.
#include "FashtBasin.hpp"
#include "Map.hpp"
#ifdef FASHT_TERRAIN
#include "Terrain.hpp"
#endif
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>

using namespace pearl;
namespace fb = pearl::fashtbasin;
static int fails = 0;
static const float kLane = float(medinaSpray::Boulevard), kCode = float(medinaSpray::Code);
static const float kKeys = float(int(medinaSpray::Kinds) * int(medinaSpray::Phases));
static const int kPhases = int(medinaSpray::Phases);
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FAIL %s:%d: ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static Way* find(MapData& m, int64_t id, const char* kind = nullptr) {
  for (auto& w : m.ways) if (w.id == id && (!kind || w.get("pearl") == kind)) return &w;
  return nullptr;
}
static Vec3 place(const Instance& in, Vec3 p) {
  float c = std::cos(in.yaw), s = std::sin(in.yaw);
  return {in.p.x + p.x * c - p.z * s, in.p.y + p.y, in.p.z + p.x * s + p.z * c};
}
static Vec3 turn(const Instance& in, Vec3 n) { float c = std::cos(in.yaw), s = std::sin(in.yaw); return {n.x * c - n.z * s, n.y, n.x * s + n.z * c}; }

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "assets/pearl.map";
  const MapData map = loadMap(path);
  const fb::Site site(map);
  CHECK(site.ok, "registration failed: %s", site.why.c_str());
  if (site.pool) std::printf("pool shape 0x%08x ring shape 0x%08x clearance %.2f m\n", fb::shape(*site.pool), site.ring ? fb::shape(*site.ring) : 0u, site.clearance());

  // ---- adversarial registrations
  struct Case { const char* name; std::function<void(MapData&)> f; };
  std::vector<Case> cases{
    {"pool missing", [](MapData& m) { find(m, fb::kPoolId)->id = 1; }},
    {"pool duplicated", [](MapData& m) { Way w = *find(m, fb::kPoolId); m.ways.push_back(w); }},
    {"pool tag changed", [](MapData& m) { find(m, fb::kPoolId)->tags["water"] = "pond"; }},
    {"pool tag added", [](MapData& m) { find(m, fb::kPoolId)->tags["amenity"] = "fountain"; }},
    {"pool open", [](MapData& m) { find(m, fb::kPoolId)->closed = false; }},
    {"pool node moved 2 cm", [](MapData& m) { find(m, fb::kPoolId)->pts[7].x += .02f; }},
    {"pool reversed", [](MapData& m) { auto& p = find(m, fb::kPoolId)->pts; std::reverse(p.begin(), p.end()); }},
    {"pool rotated start", [](MapData& m) { auto& p = find(m, fb::kPoolId)->pts; std::rotate(p.begin(), p.begin() + 1, p.end()); }},
    {"pool node dropped", [](MapData& m) { auto& p = find(m, fb::kPoolId)->pts; p.erase(p.begin() + 3); }},
    {"pool shifted 1 m", [](MapData& m) { for (auto& p : find(m, fb::kPoolId)->pts) p.x += 1; }},
    {"ring missing", [](MapData& m) { find(m, fb::kRingId, "road")->id = 2; }},
    {"ring duplicated", [](MapData& m) { Way w = *find(m, fb::kRingId, "road"); m.ways.push_back(w); }},
    {"ring lanes changed", [](MapData& m) { find(m, fb::kRingId, "road")->tags["lanes"] = "2"; }},
    {"ring width changed", [](MapData& m) { find(m, fb::kRingId, "road")->tags["pearl:width"] = "9.2"; }},
    {"ring node moved", [](MapData& m) { find(m, fb::kRingId, "road")->pts[20].z -= .05f; }},
    {"ring reversed", [](MapData& m) { auto& p = find(m, fb::kRingId, "road")->pts; std::reverse(p.begin(), p.end()); }},
  };
  for (auto& c : cases) {
    MapData m = map; c.f(m);
    fb::Site s(m);
    CHECK(!s.ok, "adversarial '%s' accepted", c.name);
    Scene sc; auto st = fb::build(sc, s);
    CHECK(sc.meshes.empty() && st.bytes == 0, "adversarial '%s' built geometry", c.name);
  }
  {  // record: only the registered way, only once
    fb::Site s(map);
    s.record(*site.ring, 3); CHECK(!s.owns(3), "ring recorded as pool");
    s.record(*s.pool, 9); CHECK(s.owns(9) && !s.owns(8), "pool index not tracked");
    s.record(*s.pool, 10); CHECK(!s.ok && !s.owns(9) && !s.owns(10), "second record not rejected");
    Way copy = *s.pool; fb::Site t(map); t.record(copy, 4); CHECK(!t.owns(4), "copy of pool way recorded");
  }

  // ---- build
  Scene scene;
  const fb::Stats st = fb::build(scene, site);
  std::printf("fasht: %zu meshes %zu instances %zu vertices %zu triangles %.3f MiB jets %zu\n", st.meshes, st.instances, st.vertices, st.triangles,
              st.bytes / 1048576.0, st.jets);
  CHECK(st.bytes < size_t(1.04 * 1048576), "%.3f MiB over 1.04 MiB", st.bytes / 1048576.0);
  CHECK(st.jets == fb::jetCount + fb::centreJets && fb::jetCount >= 18 && fb::jetCount <= 24, "jets %zu", st.jets);
  size_t bytes = 0;
  for (size_t i = 0; i < scene.meshes.size(); ++i) {
    const Mesh& m = scene.meshes[i];
    bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
    std::printf("  mesh %zu: %zu vertices %zu triangles\n", i, m.v.size(), m.i.size() / 3);
  }
  CHECK(bytes == st.bytes, "stats bytes %zu vs meshes %zu", st.bytes, bytes);

  std::set<uint32_t> used;
  std::map<uint32_t, int> uses;
  float worst = 1, minY = 1e9f, maxR = 0;
  size_t paint = 0, flatAtGrass = 0;
  std::vector<Vec3> sprayBases;
  for (const Instance& in : scene.objects) {
    CHECK(in.mesh < scene.meshes.size(), "instance mesh %u", in.mesh);
    if (uses[in.mesh]++) continue;  // geometry checks once per mesh (first placement)
  }
  for (const Instance& in : scene.objects) {
    const Mesh& m = scene.meshes[in.mesh];
    CHECK(m.i.size() % 3 == 0 && !m.i.empty(), "mesh %u indices", in.mesh);
    for (uint32_t k : m.i) if (k >= m.v.size()) { CHECK(false, "mesh %u index out of range", in.mesh); break; }
    for (const Vertex& v : m.v) {
      Vec3 p = place(in, v.p);
      CHECK(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z), "non-finite vertex");
      CHECK(std::abs(length(v.n) - 1) < 1e-3f, "normal not unit %f", length(v.n));
      float r = std::hypot(p.x - fb::cx, p.z - fb::cz);
      maxR = std::max(maxR, r); minY = std::min(minY, p.y);
      CHECK(p.y >= fb::footY - 1e-4f && p.y <= fb::drumTop + .05f + (v.mat == Paint ? 1.f : 0.f), "vertex height %.3f", p.y);
      CHECK(v.mat == Stone || v.mat == Tile || v.mat == Water || v.mat == Sand || v.mat == Paint, "material %u", v.mat);
      if (v.mat == Paint) {
        ++paint;
        CHECK(v.u >= kLane && v.u <= kLane + 2.25f, "spray clock %.4f outside Boulevard lane", v.u);
        float key = -v.v - kCode;
        CHECK(key >= 0 && key < kKeys, "spray key %.3f", key);
        CHECK(2 * (key - std::floor(key)) <= 1.001f, "spray weight %.3f", 2 * (key - std::floor(key)));
        CHECK(fb::admits(p.x, p.y, p.z), "spray vertex not admitted at (%.2f %.2f %.2f)", p.x, p.y, p.z);
        CHECK(std::max({v.c.x, v.c.y, v.c.z}) <= .99f && std::min({v.c.x, v.c.y, v.c.z}) >= .15f, "spray colour saturated");
      } else {
        CHECK(std::max({v.c.x, v.c.y, v.c.z}) <= .95f, "stone/water colour saturated");
        if (v.mat == Water) CHECK(v.c.y > .47f, "water green %.2f below pool branch", v.c.y);
      }
    }
    for (size_t t = 0; t < m.i.size(); t += 3) {
      const Vertex &A = m.v[m.i[t]], &B = m.v[m.i[t + 1]], &C = m.v[m.i[t + 2]];
      Vec3 n = cross(B.p - A.p, C.p - A.p);
      float L = length(n);
      CHECK(L > 1e-10f, "degenerate triangle in mesh %u", in.mesh);
      if (L <= 1e-10f) continue;
      n = n / L;
      for (const Vertex* v : {&A, &B, &C}) {
        float d = dot(n, v->n);
        if (d < worst && d <= .30f) std::printf("  normal %.3f mesh %u mat %u at (%.3f %.3f %.3f) u %.3f\n", d, in.mesh, v->mat, v->p.x, v->p.y, v->p.z, v->u);
        worst = std::min(worst, d);
      }
      Vec3 pa = place(in, A.p), pb = place(in, B.p), pc = place(in, C.p);
      if (std::abs(turn(in, n).y) > .99f && std::abs(pa.y - fb::grassY) < .03f && std::abs(pb.y - fb::grassY) < .03f && std::abs(pc.y - fb::grassY) < .03f) ++flatAtGrass;
    }
  }
  std::printf("worst normal alignment %.3f, lowest %.3f m, reach %.2f m, spray vertices %zu\n", worst, minY, maxR, paint);
  CHECK(worst > .30f, "normal to face alignment %.3f", worst);
  CHECK(flatAtGrass == 0, "%zu flat triangles within 3 cm of the island grass", flatAtGrass);
  CHECK(minY < fb::grassY - .05f, "walls do not pass below the grass (%.3f)", minY);
  CHECK(maxR < fb::planterRing + fb::planterHalf * 1.42f + .01f, "reach %.2f", maxR);
  CHECK(site.clearance() > 1.f, "kerb clearance %.2f", site.clearance());

  // ---- LOD pairs and instancing
  {
    std::map<uint32_t, std::pair<float, float>> range;
    for (auto& in : scene.objects) range[in.mesh] = {in.nearD, in.farD};
    int jetInstances = 0, drumInstances = 0;
    for (auto& in : scene.objects) {
      float r = std::hypot(in.p.x - fb::cx, in.p.z - fb::cz);
      if (std::abs(r - fb::jetRing) < .01f) ++jetInstances;
      if (std::abs(r - fb::drumOff * 1.41421356f) < .01f) ++drumInstances;
      CHECK(in.farD > in.nearD && in.farD <= fb::farStone, "LOD band %.0f..%.0f", in.nearD, in.farD);
      CHECK(in.nearD == 0 || in.nearD == fb::nearStone || in.nearD == fb::nearDrum || in.nearD == fb::nearJet, "far band starts at %.0f", in.nearD);
    }
    CHECK(jetInstances == 2 * fb::jetCount, "ring jet instances %d", jetInstances);
    CHECK(drumInstances == 8, "drum instances %d", drumInstances);
    CHECK(scene.meshes.size() <= 16, "%zu meshes, expected shared templates", scene.meshes.size());
  }

  // ---- spray: clock coherence, apex, clearance
  {
    for (const Instance& in : scene.objects) {
      const Mesh& m = scene.meshes[in.mesh];
      bool spray = false; for (auto& v : m.v) if (v.mat == Paint) { spray = true; break; }
      if (!spray) continue;
      std::map<int, std::pair<float, float>> ratio;  // seed -> min,max of elapsed/weight over jet rings
      float top = -1e9f, base = 1e9f;
      for (const Vertex& v : m.v) {
        if (v.mat != Paint) continue;
        float key = -v.v - kCode; int k = int(key);
        int kind = k / kPhases, seed = k % kPhases;
        float w = 2 * (key - std::floor(key)), e = v.u - kLane;
        Vec3 p = place(in, v.p);
        if (kind == int(medinaSpray::Jet)) {
          top = std::max(top, p.y); base = std::min(base, p.y);
          if (w > .1f) { auto& q = ratio.try_emplace(seed, 1e9f, -1e9f).first->second; q.first = std::min(q.first, e / w); q.second = std::max(q.second, e / w); }
          // clearances of the column from every stone body
          for (int d = 0; d < 4; ++d) { Vec3 c = fb::drumCentre(d); CHECK(std::hypot(p.x - c.x, p.z - c.z) > fb::drumR + .5f, "jet within .5 m of drum %d", d); }
          for (int s = 0; s < 4; ++s) { Vec3 c = fb::planterCentre(s);
            CHECK(std::max(std::abs(p.x - c.x), std::abs(p.z - c.z)) > fb::planterHalf + .5f, "jet within .5 m of planter %d", s); }
          float r = std::hypot(p.x - fb::cx, p.z - fb::cz);
          CHECK(r < fb::waterR - .5f && (r > fb::stepOuter + .5f || r < 1.2f), "jet at r %.2f clips stone", r);
        }
        if (kind == int(medinaSpray::Foam) || kind == int(medinaSpray::Ripple)) CHECK(e >= 0, "impact before launch");
      }
      for (auto& [seed, q] : ratio) CHECK(q.second - q.first < .02f, "seed %d clock incoherent %.3f..%.3f", seed, q.first, q.second);
      float rim = std::hypot(in.p.x - fb::cx, in.p.z - fb::cz) < 1 ? fb::centreWater : fb::waterY;
      if (top > -1e8f) {
        CHECK(base > rim - .01f && base < rim + .05f, "jet base %.3f vs water %.3f", base, rim);
        if (rim == fb::waterY) CHECK(top - rim > .95f && top - rim < 1.2f, "ring jet height %.2f", top - rim);
        else CHECK(top - rim > .4f && top - rim < 1.f, "central jet height %.2f", top - rim);
      }
    }
  }

  // ---- seams: water edges sit on the stone faces' vertices
  {
    const Mesh& near = scene.meshes[scene.objects[st.objectStart].mesh];
    const Mesh& water = scene.meshes[scene.objects[st.objectStart + 1].mesh];
    for (auto& v : water.v) CHECK(v.mat == Water, "water mesh mixes material %u", v.mat);
    std::set<std::pair<long, long>> stone;
    for (auto& v : near.v) { CHECK(v.mat != Water, "stone mesh holds water"); if (v.mat == Tile) stone.insert({std::lround(v.p.x * 1000), std::lround(v.p.z * 1000)}); }
    size_t edge = 0, open = 0;
    for (auto& v : water.v) {
      if (v.mat != Water) continue;
      float r = std::hypot(v.p.x - fb::cx, v.p.z - fb::cz);
      if (std::abs(r - fb::waterR) < 1e-3f || std::abs(r - fb::stepOuter) < 1e-3f || std::abs(r - fb::stepInner) < 1e-3f) {
        ++edge;
        bool hit = false;
        for (long dx = -1; dx <= 1 && !hit; ++dx) for (long dz = -1; dz <= 1 && !hit; ++dz)
          hit = stone.count({std::lround(v.p.x * 1000) + dx, std::lround(v.p.z * 1000) + dz}) > 0;
        if (!hit) ++open;
      }
    }
    CHECK(edge > 250 && open == 0, "water seams: %zu edge vertices, %zu without a stone face vertex", edge, open);
  }

  // ---- TerrainField sample
  {
    float y = 0;
    CHECK(site.sample(fb::cx + 14.5f, fb::cz, y) && std::abs(y - fb::waterY) < 1e-4f, "outer water %.3f", y);
    CHECK(site.sample(fb::cx, fb::cz, y) && std::abs(y - fb::centreWater) < 1e-4f, "central water %.3f", y);
    CHECK(site.sample(fb::cx + 11.8f, fb::cz, y) && std::abs(y - fb::stepTop(0)) < 1e-4f, "first step %.3f", y);
    Vec3 d = fb::drumCentre(1);
    CHECK(site.sample(d.x, d.z, y) && std::abs(y - fb::soilY) < 1e-4f, "drum pocket %.3f", y);
    CHECK(!site.sample(fb::cx + 17.f, fb::cz, y), "lip reported as pool");
  }

#ifdef FASHT_TERRAIN
  {
    Scene s;
    TerrainStats ts = buildTerrainStats(s, map);
    std::printf("terrain with fasht: %.2f MiB, %zu meshes, %zu instances, pools %zu\n", ts.bytes / 1048576.0, ts.meshes, ts.instances, ts.pools);
    CHECK(ts.bytes < 55u * 1048576u, "terrain %.2f MiB over 55", ts.bytes / 1048576.0);
    for (auto& n : ts.notes) if (n.find("fashtbasin") != std::string::npos) CHECK(false, "terrain note: %s", n.c_str());
    size_t generic = 0, basinMeshes = 0;
    for (size_t i = 0; i < s.meshes.size(); ++i) {
      bool basin = false;
      for (auto& v : s.meshes[i].v) {
        if (v.mat != Water) continue;
        if (!pointInRing(site.pool->pts, v.p.x, v.p.z)) continue;
        if (std::abs(v.p.y - fb::waterY) < 1e-4f) basin = true;
        else if (std::abs(v.p.y - fb::centreWater) > 1e-4f) ++generic;
      }
      basinMeshes += basin;
    }
    CHECK(generic == 0, "%zu generic water vertices left in the pool ring", generic);
    CHECK(basinMeshes == 2, "%zu basin water meshes (want near and far)", basinMeshes);
    TerrainField f(map);
    CHECK(f.kind(fb::cx + 14.5f, fb::cz) == Ground::Pool, "field kind at the water changed");
    CHECK(std::abs(f.height(fb::cx + 14.5f, fb::cz) - fb::waterY) < 1e-3f, "field height %.3f", f.height(fb::cx + 14.5f, fb::cz));
    CHECK(f.kind(fb::cx, fb::cz) == Ground::Pool && std::abs(f.height(fb::cx, fb::cz) - fb::centreWater) < 1e-3f, "field centre");
    // adversarial map: the generic pool comes back, no basin
    MapData m = map; find(m, fb::kPoolId)->pts[2].z += .1f;
    Scene s2; TerrainStats t2 = buildTerrainStats(s2, m);
    bool noted = false; for (auto& n : t2.notes) noted |= n.find("fashtbasin") != std::string::npos;
    CHECK(noted, "rejected site not noted in terrain stats");
    std::printf("terrain without fasht (perturbed pool): %.2f MiB, delta %.3f MiB\n", t2.bytes / 1048576.0, (double(ts.bytes) - double(t2.bytes)) / 1048576.0);
    CHECK(double(ts.bytes) - double(t2.bytes) < 1.04 * 1048576, "terrain grows %.3f MiB", (double(ts.bytes) - double(t2.bytes)) / 1048576.0);
  }
#endif
  std::printf(fails ? "FashtBasin: %d failures\n" : "FashtBasin: all checks passed\n", fails);
  return fails ? 1 : 0;
}
