// Street 201 over the Qanat (docs/CanalLamps.md): the measured west lanterns a..e, the garden path lantern, no
// inferred east-verge lamps up the rise. Portable C++20; lane: test (Linux). Build: tests/check-canallamps.sh.
#include "CanalLamps.hpp"
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "MotionRoad.hpp"
#include "NightLights.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "VergeTrees.hpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cstdio>
#include <vector>
using namespace pearl;
namespace cl = pearl::canallamps;
namespace {
int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
using Kind = LandscapeSolidKind;
float dist(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }

struct Hit { float y = -100; uint32_t mat = Count; };
struct Surface {   // visible terrain and road triangles round the crest (as Garden201Test)
  struct Face { Vec3 a, b, c; uint32_t mat; };
  std::vector<Face> faces;
  void add(const Scene& scene) {
    for (const auto& o : scene.objects) {
      if (o.nearD || o.yaw || o.farD < 1000) continue;
      const auto& m = scene.meshes[o.mesh];
      for (size_t i = 0; i < m.i.size(); i += 3) {
        const auto& v = m.v[m.i[i]];
        Vec3 a = v.p + o.p, b = m.v[m.i[i + 1]].p + o.p, c = m.v[m.i[i + 2]].p + o.p;
        if (std::min({a.x, b.x, c.x}) > -300 || std::max({a.x, b.x, c.x}) < -395 || std::min({a.z, b.z, c.z}) > -780 ||
            std::max({a.z, b.z, c.z}) < -935 || cross(b - a, c - a).y < 1.e-7f || v.mat == RoadMark) continue;
        faces.push_back({a, b, c, v.mat});
      }
    }
  }
  Hit at(Vec3 p) const {
    Hit h;
    for (const auto& [a, b, c, mat] : faces) {
      if (p.x < std::min({a.x, b.x, c.x}) || p.x > std::max({a.x, b.x, c.x}) || p.z < std::min({a.z, b.z, c.z}) || p.z > std::max({a.z, b.z, c.z})) continue;
      float det = cross(b - a, c - a).y, u = cross(p - a, c - a).y / det, v = cross(b - a, p - a).y / det;
      if (u < -1.e-5f || v < -1.e-5f || u + v > 1.00001f) continue;
      float y = a.y + (b.y - a.y) * u + (c.y - a.y) * v;
      if (y > h.y) h = {y, mat};
    }
    return h;
  }
};
// Independent station and signed lateral (+ east) of a point against one way, northbound.
struct Local { float s = 0, lat = 0, d = 1e9f; };
Local local(const Way& w, Vec3 p) {
  std::vector<Vec3> q = w.pts; if (q.back().z > q.front().z) std::reverse(q.begin(), q.end());
  Local r; float acc = 0;
  for (size_t i = 1; i < q.size(); i++) {
    Vec3 a = q[i - 1], b = q[i], d = b - a; d.y = 0; float L = std::hypot(d.x, d.z);
    float t = std::clamp(((p.x - a.x) * d.x + (p.z - a.z) * d.z) / (L * L), 0.f, 1.f);
    Vec3 c = a + d * t; float dd = dist(p, c);
    if (dd < r.d) r = {acc + L * t, ((p.x - c.x) * -d.z + (p.z - c.z) * d.x) / L, dd};
    acc += L;
  }
  return r;
}
bool hasLamp(const Mesh& m) { return std::any_of(m.v.begin(), m.v.end(), [](const Vertex& v) { return v.mat == Lamp; }); }
Vec3 world(const Instance& i, Vec3 v) { return i.p + render::rotation(i.yaw, i.pitch, i.roll) * Vec3{v.x * i.scale.x, v.y * i.scale.y, v.z * i.scale.z}; }
}  // namespace

int main(int argc, char** argv) {
  MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const Way* way[3] = {}; const Way* walk = nullptr;
  for (const Way& w : map.ways) {
    for (int k = 0; k < 3; k++) if (w.id == cl::kChain[k]) way[k] = &w;
    if (w.id == cl::kGardenWalk) walk = &w;
  }
  CHECK(way[0] && way[1] && way[2] && walk, "crest chain or garden walk missing");
  if (!way[0] || !way[1] || !way[2] || !walk) return 1;
  auto wayOf = [&](int64_t id) { for (auto* w : way) if (w->id == id) return w; return way[0]; };
  Surface floor;
  { Scene s; buildTerrainStats(s, map); floor.add(s); }
  { Scene s; buildRoadsStats(s, map); floor.add(s); }
  RoadFootprint roads(map);
  Scene scene; buildLandscape(scene, map);
  const auto solids = landscapeSolids();
  const auto st = cl::stats();
  auto night = render::collectNightLights(scene);
  std::printf("canallamps: placed %d shared %d absent %d blocked %d removed %d path %d\n", st.placed, st.shared, st.absent, st.blocked, st.removed, st.path);
  CHECK(st.placed == 4 && st.shared == 1 && st.absent == 0 && st.blocked == 0 && st.removed == 2 && st.path == 1, "placement counts");

  std::vector<Fixture> fixtures;
  auto lampsNear = [&](Vec3 p, float r) { int n = 0; for (auto& s : solids) if (s.kind == Kind::Lamp && dist(s.p, p) < r) ++n; return n; };
  auto lightsNear = [&](Vec3 p, float r, Vec3* at = nullptr) { int n = 0; for (auto& e : night.emitters) if (dist(render::xyz(e.centre), p) < r) { ++n; if (at) *at = render::xyz(e.centre); } return n; };
  // lamp body: LOD bands, low geometry clear of every carriageway, flared foot supported by the named surface
  auto body = [&](const LandscapeSolid& s, uint32_t surf, const char* name) {
    int bands = 0; float low = 100, end = 0;
    for (const Instance& i : scene.objects) {
      if (dist(i.p, s.p) > .01f) continue;
      const Mesh& m = scene.meshes[i.mesh];
      CHECK(std::fabs(i.p.y - s.p.y) < .002f && Geo::validate(m).empty() && hasLamp(m), "%s: shared seat and valid lamp mesh", name);
      CHECK(i.nearD <= end && i.farD > end, "%s: overlapping LODs", name);
      end = i.farD; ++bands;
      for (const Vertex& v : m.v) {
        Vec3 q = world(i, v.p);
        if (q.y < s.p.y + 3.2f && roads.onCarriageway(q.x, q.z, s.p.y)) low = -1;
        if (q.y < s.p.y && v.mat == Metal) { Hit h = floor.at(q); CHECK(q.y <= h.y + .002f && h.mat == surf, "%s: flared foot supported (%.3f over %.3f mat %u)", name, q.y, h.y, h.mat); }
      }
    }
    CHECK(bands == 2 && end >= 390 && low > 0, "%s: %d LOD bands to %.0f m, low geometry on a carriageway %d", name, bands, end, low < 0);
    for (int j = -1; j < 32; ++j) {
      Vec3 q = j < 0 ? s.p : s.p + right(j * .19634954f) * s.radius;
      Hit h = floor.at(q);
      CHECK(h.mat == surf && std::fabs(h.y - q.y) < .013f && !roads.onCarriageway(q.x, q.z, q.y), "%s: foot ring on surface (%.3f vs %.3f mat %u)", name, q.y, h.y, h.mat);
    }
    fixtures.push_back(fixtureOf(s));
  };

  // --- heads a..d on the west pavement centre, glass 7.48 m over the deck; e is Garden201's standard
  for (const auto& h : cl::kHeads) {
    const Way& w = *wayOf(h.way);
    cl::Seat seat = cl::seat(map, h);
    CHECK(seat.ok, "head %c: no seat", h.name);
    int n = lampsNear(seat.foot, cl::kShared);
    CHECK(n == 1, "head %c: %d lamp contacts within %.0f m (duplicate or missing)", h.name, n, cl::kShared);
    const LandscapeSolid* s = nullptr; for (auto& q : solids) if (q.kind == Kind::Lamp && dist(q.p, seat.foot) < cl::kShared) s = &q;
    if (!s) continue;
    Local L = local(w, s->p);
    Vec3 glass{}; int lights = lightsNear(s->p, 1.f, &glass);
    std::printf("head %c way %lld s %.2f (survey %.2f) lat %+.2f foot (%.2f, %.3f, %.2f) glass %.3f over foot, lights %d\n", h.name, (long long)h.way, L.s, h.s, L.lat, s->p.x, s->p.y, s->p.z, glass.y - s->p.y, lights);
    CHECK(lights == 1, "head %c: %d night sources", h.name, lights);
    if (h.name == 'e') {   // Garden201's near west standard is the same lantern
      CHECK(dist(s->p, {-329.63f, 0, -908.76f}) < .01f && std::fabs(s->radius - cl::kFoot) < .002f, "head e: Garden201 standard");
      // It stands on the lower paving outside the parapet where the deck comes down (docs/Garden201.md), 1.13 m from
      // the film 01 solve (s 38.37, d -5.78); CanalLamps adds no second standard there.
      CHECK(std::fabs(L.s - h.s) < 1.5f && std::fabs(L.lat + 5.78f) < .3f && dist(s->p, {-328.98f, 0, -909.69f}) < 1.2f, "head e: station %.2f lat %.2f", L.s, L.lat);
      fixtures.push_back(fixtureOf(*s));
      continue;
    }
    float hw = roadHalfWidth(w), centre = hw + cl::kKerbW + cl::kPave * .5f;
    CHECK(std::fabs(L.s - h.s) < .05f, "head %c: station %.2f, survey %.2f", h.name, L.s, h.s);
    CHECK(std::fabs(L.lat + centre) < .05f, "head %c: lateral %.2f, west pavement centre %.2f", h.name, L.lat, -centre);
    CHECK(-L.lat - hw - cl::kKerbW > s->radius + .9f && cl::kPave + cl::kKerbW + hw + L.lat > s->radius + .9f, "head %c: foot clear of kerb and parapet", h.name);
    CHECK(std::fabs(s->radius - cl::kFoot) < .002f, "head %c: contact radius %.3f", h.name, s->radius);
    Hit deck = floor.at(s->p);
    CHECK(deck.mat == Pavers && std::fabs(deck.y - s->p.y) < .006f, "head %c: deck %.3f mat %u, foot %.3f", h.name, deck.y, deck.mat, s->p.y);
    CHECK(std::fabs(glass.y - deck.y - cl::kGlass) < .01f && dist(glass, s->p) < .05f, "head %c: glass %.3f over the deck", h.name, glass.y - deck.y);
    body(*s, Pavers, "west lantern");
  }

  // --- the inferred east-verge lamps are gone: contact, mesh and night pool; surveyed pair kept
  for (Vec3 p : {Vec3{-359.96f, 0, -828.05f}, Vec3{-356.89f, 0, -835.53f}}) {
    CHECK(lampsNear(p, .75f) == 0 && lightsNear(p, .75f) == 0, "inferred lamp at (%.2f, %.2f) still stands", p.x, p.z);
    for (const Instance& i : scene.objects) if (dist(i.p, p) < .75f) CHECK(!hasLamp(scene.meshes[i.mesh]), "inferred lamp mesh at (%.2f, %.2f)", p.x, p.z);
  }
  int eastRise = 0;
  for (auto& s : solids) {
    if (s.kind != Kind::Lamp || s.p.z >= cl::kRiseZ0 || s.p.z <= cl::kRiseZ1) continue;
    Local best; for (auto* w : way) { Local L = local(*w, s.p); if (L.d < best.d) best = L; }
    if (best.lat > 0 && best.lat < 8.f) { ++eastRise; std::printf("east rise lamp (%.2f, %.2f) lat %.2f\n", s.p.x, s.p.z, best.lat); }
  }
  CHECK(eastRise == 0, "%d lamps on the east verge between z -800 and crossing B", eastRise);
  for (const float* q : {verge::kStreetLantern, verge::kPathLantern}) {
    Vec3 p{q[0], 0, q[1]};
    CHECK(lampsNear(p, .2f) == 1 && lightsNear(p, 1.f) == 1, "surveyed lantern at (%.2f, %.2f)", p.x, p.z);
  }

  // --- the low path lantern beyond the east rail, beside walk 772666895 on the lawn
  {
    cl::Seat ps = cl::pathSeat(map);
    CHECK(ps.ok && lampsNear(ps.foot, cl::kShared) == 1, "path lantern contacts");
    for (auto& s : solids) if (s.kind == Kind::Lamp && dist(s.p, ps.foot) < .01f) {
      Local L = local(*way[2], s.p), Wk = local(*walk, s.p);
      Vec3 glass{}; int lights = lightsNear(s.p, 1.f, &glass);
      float off = dist(s.p, {cl::kPathSolve[0], 0, cl::kPathSolve[1]});
      std::printf("path lantern (%.2f, %.3f, %.2f) on 256499042 s %.2f lat %+.2f, walk offset %.2f, from solve %.2f, glass %.2f, lights %d\n", s.p.x, s.p.y, s.p.z, L.s, L.lat, Wk.d, off, glass.y - s.p.y, lights);
      CHECK(L.lat > 8.f && std::fabs(L.s - 17.02f) < 6.f && off < 4.5f, "path lantern beyond the rail near the solve");
      CHECK(std::fabs(Wk.d - cl::kWalkOff) < .02f && Wk.d - 1.f > s.radius + .3f, "path lantern clear of the walk");
      CHECK(lights == 1 && glass.y - s.p.y > 3.f && glass.y - s.p.y < 4.5f, "path lantern: low single night source");
      body(s, Grass, "path lantern");
    }
  }

  // --- no duplicates in the cluster; Motion keeps the new contacts clear of parked cars
  int dup = 0;
  for (size_t i = 0; i < solids.size(); i++) for (size_t j = i + 1; j < solids.size(); j++) {
    const auto &a = solids[i], &b = solids[j];
    if (a.kind != Kind::Lamp || b.kind != Kind::Lamp || a.p.x < -400 || a.p.x > -280 || a.p.z > -780 || a.p.z < -960) continue;
    if (dist(a.p, b.p) < 3.f) { ++dup; std::printf("duplicate (%.2f, %.2f) (%.2f, %.2f)\n", a.p.x, a.p.z, b.p.x, b.p.z); }
  }
  CHECK(dup == 0, "%d lamp pairs closer than 3 m round the crest", dup);
  Motion motion; motion.init(map);
  CHECK(fixtures.size() == 6 && motion.setFixtures(fixtures) == fixtures.size(), "Motion keeps every contact (%zu)", fixtures.size());
  for (auto& car : motion.parked()) for (auto& f : fixtures) {
    Vec3 d = f.p - car.pose.p;
    float x = std::abs(dot(d, right(car.pose.yaw))) - carDims(car.style).width * .5f, z = std::abs(dot(d, forward(car.pose.yaw))) - carDims(car.style).length * .5f;
    CHECK(std::hypot(std::max(0.f, x), std::max(0.f, z)) > f.radius, "parked car on lamp (%.2f, %.2f)", f.p.x, f.p.z);
  }
  // supplied parked cars win: a reserved car on head b leaves the seat empty
  {
    cl::Seat b = cl::seat(map, cl::kHeads[1]);
    landscapeAvoid({b.foot});
    Scene s2; buildLandscape(s2, map);
    int n = 0; for (auto& s : landscapeSolids()) if (s.kind == Kind::Lamp && dist(s.p, b.foot) < 2.f) ++n;
    CHECK(n == 0 && cl::stats().blocked == 1, "reserved car at head b: %d lamps, blocked %d", n, cl::stats().blocked);
  }
  { Scene s3; buildLandscape(s3, map); CHECK(s3.objects.size() == scene.objects.size() && landscapeSolids().size() == solids.size(), "non-deterministic build"); }
  std::printf("canallamps: %d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
