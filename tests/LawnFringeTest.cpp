// Street 201 lawn fringe by drive 771916794 on the real built ground: emitted geometry, cost, clearances, guard.
// Portable C++26; lane: test (Linux).
#include "LawnFringe.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "StreetLife.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <vector>
using namespace pearl;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }  // owned by the Signs worker; no-op here only
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { if (fails++ < 25) { std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } } while (0)

namespace {
struct Tri { Vec3 a, b, c; uint32_t mat; };
bool area(Vec3 p) { return p.x > -390 && p.x < -368 && p.z > -786 && p.z < -756; }
struct Turf {
  std::map<long, std::vector<Tri>> bins;
  static long key(float x, float z) { return long(std::floor(x * 2)) * 100000 + long(std::floor(z * 2)); }
  explicit Turf(const Scene& sc) {
    for (const auto& o : sc.objects) {
      if (o.nearD || o.yaw || o.farD < 1000) continue;  // static ground only: no paint, furniture, LOD or fringe
      const Mesh& m = sc.meshes[o.mesh];
      for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
        Tri t{m.v[m.i[i]].p + o.p, m.v[m.i[i + 1]].p + o.p, m.v[m.i[i + 2]].p + o.p, m.v[m.i[i]].mat};
        float x0 = std::min({t.a.x, t.b.x, t.c.x}), x1 = std::max({t.a.x, t.b.x, t.c.x});
        float z0 = std::min({t.a.z, t.b.z, t.c.z}), z1 = std::max({t.a.z, t.b.z, t.c.z});
        if (x1 < -390 || x0 > -368 || z1 < -786 || z0 > -756) continue;
        for (float x = std::floor(x0 * 2) / 2; x <= x1; x += .5f) for (float z = std::floor(z0 * 2) / 2; z <= z1; z += .5f)
          bins[key(x + .01f, z + .01f)].push_back(t);
      }
    }
  }
  // highest face under (x, z)
  std::pair<float, uint32_t> at(float x, float z) const {
    float best = -100; uint32_t mat = Count;
    auto it = bins.find(key(x, z)); if (it == bins.end()) return {best, mat};
    for (const Tri& t : it->second) {
      Vec3 p{x, 0, z}, a = t.a, b = t.b, c = t.c;
      float d = cross(b - a, c - a).y; if (std::abs(d) < 1e-12f) continue;
      float f = cross(p - a, c - a).y / d, h = cross(b - a, p - a).y / d;
      if (f < -1e-5f || h < -1e-5f || f + h > 1.00001f) continue;
      float y = a.y + f * (b.y - a.y) + h * (c.y - a.y);
      if (y > best) { best = y; mat = t.mat; }
    }
    return {best, mat};
  }
};
}  // namespace

int main() {
  const MapData map = loadMap("assets/pearl.map");
  CHECK(lawnfringe::mapMatches(map), "map guard rejects the shipped map");
  Scene land, own, own2, life;
  auto ts = buildTerrainStats(land, map);
  buildRoadsStats(land, map);
  streetlife::buildStats(life, map);
  auto st = lawnfringe::build(own, map);
  lawnfringe::build(own2, map);
  Turf ground(land);

  // the same two chunks reach the scene through the Terrain hook, near band only
  size_t hooked = 0;
  for (auto& o : land.objects) {
    const Mesh& m = land.meshes[o.mesh];
    bool same = false;
    for (auto& f : own.meshes) same |= m.v.size() == f.v.size() && m.i == f.i && m.v[0].p.x == f.v[0].p.x && m.v[0].p.z == f.v[0].p.z;
    if (!same) continue;
    hooked++; CHECK(o.nearD == 0 && o.farD == lawnfringe::kFar && o.p.x == 0 && o.p.y == 0 && o.p.z == 0, "fringe instance offset or band");
  }
  CHECK(hooked == 2 && st.meshes == 2, "expected 2 fringe chunks, hooked %zu built %zu", hooked, st.meshes);
  CHECK(lawnfringe::kFar >= 40 && lawnfringe::kFar <= 60, "near band");
  size_t tris = 0, bytes = 0;
  for (auto& m : own.meshes) { tris += m.i.size() / 3; bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4; }
  CHECK(own2.meshes.size() == own.meshes.size() && own2.meshes[0].v.size() == own.meshes[0].v.size(), "not deterministic");
  CHECK(tris <= 3600 && tris >= 1200, "triangles %zu", tris);
  CHECK(bytes <= 450000, "bytes %zu", bytes);
  std::printf("fringe: %zu chunks, %zu clumps, %zu petals, %zu triangles, %zu bytes, terrain meshes %zu\n", st.meshes, st.clumps, st.petals, tris, bytes, ts.meshes);

  // every blade foot and petal on grass, sunk (never floating), tips above the turf, clear of kerbs and fixtures
  std::vector<Vec3> fixtures;
  for (auto& p : streetlife::props()) if (area(p.p)) fixtures.push_back(p.p);
  for (Vec3 h : streetlife::lawnheads::kHeads) fixtures.push_back(h);
  float worstFoot = -1, worstSink = 0, worstPetal = 0, nearestFix = 9, maxTip = 0; size_t blades = 0, petals = 0;
  for (auto& m : own.meshes) for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    const Vertex &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &c = m.v[m.i[i + 2]];
    CHECK(dot(cross(b.p - a.p, c.p - a.p), a.n + b.n + c.n) > 0, "blade or petal faces down at %.3f %.3f", a.p.x, a.p.z);
    CHECK(area(a.p) && (a.mat == Grass || a.mat == Paint), "outside area or material %u", a.mat);
    for (Vec3 f : fixtures) nearestFix = std::min(nearestFix, std::hypot(a.p.x - f.x, a.p.z - f.z));
    if (a.mat == Paint) {
      petals++;
      for (const Vertex* v : {&a, &b, &c}) {
        auto [y, mat] = ground.at(v->p.x, v->p.z);
        CHECK(mat == Grass, "petal off grass at %.3f %.3f", v->p.x, v->p.z);
        worstPetal = std::max(worstPetal, std::abs(v->p.y - y));
      }
      continue;
    }
    blades++;
    for (const Vertex* v : {&a, &b}) {
      auto [y, mat] = ground.at(v->p.x, v->p.z);
      CHECK(mat == Grass, "blade foot off grass at %.3f %.3f (mat %u)", v->p.x, v->p.z, mat);
      worstFoot = std::max(worstFoot, v->p.y - y); worstSink = std::min(worstSink, v->p.y - y);
      for (float dx : {-.07f, .07f}) for (float dz : {-.07f, .07f})
        CHECK(ground.at(v->p.x + dx, v->p.z + dz).second == Grass, "kerb or path within 7 cm of %.3f %.3f", v->p.x, v->p.z);
    }
    auto [yt, mt] = ground.at(c.p.x, c.p.z);
    CHECK(c.p.y - yt > .003f && c.p.y - yt < .075f, "tip height %.3f at %.3f %.3f", c.p.y - yt, c.p.x, c.p.z);
    maxTip = std::max(maxTip, c.p.y - yt);
    CHECK(mt == Grass, "tip over %u", mt);
  }
  std::printf("blades %zu petals %zu; foot vs turf %.4f .. %.4f m; petal |dy| %.4f m; tallest %.3f m; nearest fixture %.3f m\n",
              blades, petals, worstSink, worstFoot, worstPetal, maxTip, nearestFix);
  CHECK(worstFoot <= .002f, "a blade foot floats %.4f m", worstFoot);
  CHECK(worstSink >= -.045f, "a blade foot buried %.4f m", worstSink);
  CHECK(worstPetal <= .012f, "petal off the turf by %.4f m", worstPetal);
  CHECK(nearestFix >= .12f, "too close to a post or head %.3f", nearestFix);

  // changed map: nothing
  MapData moved = map;
  for (auto& w : moved.ways) if (w.id == 771916794 && w.get("pearl") == "road") w.pts[1].x += .05f;
  Scene none; CHECK(lawnfringe::build(none, moved).meshes == 0 && none.meshes.empty(), "guard ignored a moved drive");
  std::printf(fails ? "lawnfringe: %d failures\n" : "lawnfringe: ok\n", fails);
  return fails ? 1 : 0;
}
