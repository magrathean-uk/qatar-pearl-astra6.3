// Film 01 causeway stations against the real Roads surfaces and Motion contacts.
#include "Geo.hpp"
#include "Map.hpp"
#include "Roads.hpp"
#include "WorldObstacles.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
namespace {
const Vec3 origin{-158.87f, 0, -660.92f}, along = unit({142.23f, 0, -31.58f}), across{-along.z, 0, along.x};
float station(Vec3 p) { return dot(p - origin, along); }
float offset(Vec3 p) { return dot(p - origin, across); }
float distance(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
void require(bool ok, const char* what, float t = 0) {
  if (!ok) { std::fprintf(stderr, "FAIL %s (t %.2f)\n", what, t); std::exit(1); }
}

// Independent picks from docs/MalazBridge.md, alternating left then right.
constexpr float stations[] = {-5.26f,-6.60f,-31.24f,-29.25f,-53.81f,-53.23f,-79.25f,-79.49f,
                             -107.27f,-106.35f,-128.72f,-128.19f,-153.43f,-153.62f,-177.99f,-177.13f,-197.90f};
constexpr float observed[] = {-6.63f, 6.35f, -6.21f, 6.61f, -6.36f, 6.49f, -6.53f, 6.43f, -6.48f, 6.51f, -6.41f, 6.41f};
using Row = std::array<LandscapeSolid, std::size(stations)>;
Row lamps() {
  Row row{};
  std::array<bool, std::size(stations)> seen{};
  for (auto s : landscapeSolids()) {
    float t = station(s.p), d = offset(s.p);
    if (s.kind != LandscapeSolidKind::Lamp || t < -202 || t > 0 || std::abs(d) > 8) continue;
    size_t j = d < 0 ? 0 : 1;
    while (j < row.size() && std::abs(stations[j] - t) > .002f) j += 2;
    require(j < row.size() && !seen[j], "duplicate or unsurveyed lamp", t);
    if (j < std::size(observed)) require(std::abs(d - observed[j]) < .002f, "off observed lateral", t);
    seen[j] = true;
    row[j] = s;
  }
  for (size_t j = 0; j < row.size(); ++j) require(seen[j], "missing lamp", stations[j]);
  return row;
}

void checkMeshes(const Scene& scene, const Row& row) {
  uint32_t mesh[2]{};
  for (size_t j = 0; j < row.size(); ++j) {
    int uses[2]{};
    for (const auto& o : scene.objects) if (length(o.p - row[j].p) < .001f) {
      int lod = o.nearD > 0;
      if (!j) mesh[lod] = o.mesh;
      ++uses[lod];
      require(mesh[lod] == o.mesh && length(o.scale - Vec3{1,1,1}) < .001f && !o.pitch && !o.roll,
              "shared upright lantern", stations[j]);
      require(lod ? o.nearD <= 95 && o.farD >= 220 && o.farD <= 600 : o.farD >= 95, "distance band", stations[j]);
    }
    require(uses[0] == 1 && uses[1] == 1, "one instance per band", stations[j]);
  }
  for (int lod : {0, 1}) {
    const Mesh& m = scene.meshes.at(mesh[lod]);
    require(Geo::validate(m).empty(), "lantern geometry");
    Vec3 lo, hi;
    Geo::bounds(m, lo, hi);
    float rim = 0;
    bool glass = false, glow = false;
    for (auto& v : m.v) {
      if (v.p.y < .06f) rim = std::max(rim, std::hypot(v.p.x, v.p.z));
      glass |= v.mat == Glass && v.p.y > 7.2f && v.c.x > v.c.z;
      glow |= v.mat == Lamp && v.p.y > 7.5f;
    }
    require(glass && glow && lo.y < -.005f && std::abs(hi.y - 7.95f) < .001f && hi.x - lo.x < .45f, "head and foot");
    for (auto s : row) require(std::abs(rim - s.radius) < .001f, "solid matches foot", station(s.p));
    require(m.i.size()/3 <= (lod ? 220u : 1000u), "lamp triangle budget");
    std::printf("LOD %d, %zu triangles, %zu bytes\n", lod, m.i.size()/3, m.v.size()*sizeof(Vertex) + m.i.size()*4);
  }
}

// Roads emits translated chunks. Probe the actual walk at the centre and all
// around each foot, including the two sides of the crossfall over open water.
struct Tri { Vec3 a, b, c; };
float segment(Vec3 p, Vec3 a, Vec3 b) {
  Vec3 u = b - a; u.y = 0;
  return distance(p, a + u * std::clamp(dot(p-a,u) / std::max(dot(u,u), 1e-9f), 0.f, 1.f));
}
float height(const std::vector<Tri>& walk, Vec3 p) {
  for (auto [a,b,c] : walk) {
    Vec3 u = b-a, v = c-a;
    float det = cross(u,v).y;
    if (std::abs(det) < 1e-7f) continue;
    float s = cross(p-a,v).y / det, t = cross(u,p-a).y / det;
    if (s >= -.0001f && t >= -.0001f && s+t <= 1.0001f) return a.y + s*u.y + t*v.y;
  }
  return -100;
}
void checkWalk(const Scene& roads, const MapData& map, const Row& row) {
  std::vector<Tri> walk, kerb;
  for (const auto& o : roads.objects) if (o.nearD == 0) {
    const auto& m = roads.meshes[o.mesh];
    for (size_t i = 0; i < m.i.size(); i += 3) {
      auto& a = m.v[m.i[i]];
      if ((a.mat != Pavers && a.mat != Concrete && a.mat != Stone) || a.n.y < .9f) continue;
      Vec3 p = o.p + a.p;
      if (std::abs(offset(p)) > 12 || station(p) < -215 || station(p) > 10) continue;
      if (a.mat == Stone && p.y > .25f) continue;  // raised bed coping, not a road kerb
      (a.mat == Stone ? kerb : walk).push_back({p, o.p + m.v[m.i[i+1]].p, o.p + m.v[m.i[i+2]].p});
    }
  }
  float path = 100, wall = 100;
  int atSea = 0;
  for (auto s : row) {
    Vec3 p = s.p;
    float t = station(p);
    atSea += !isLand(map, p.x, p.z);
    require(std::abs(height(walk, p)-p.y) < .002f, "centre off paving", t);
    for (int k = 0; k < 16; ++k)
      require(std::abs(height(walk, p + right(k*.39269908f)*s.radius)-p.y) < .005f, "unsupported rim", t);
    float clear = 100;
    for (auto [a,b,c] : kerb) clear = std::min({clear,segment(p,a,b),segment(p,b,c),segment(p,c,a)});
    if (t > -145.f) {
      require(clear - s.radius >= 2.69f && std::abs(clear - (std::abs(offset(p))-3.34f)) < .008f,
              "causeway walk width behind kerb", t);
    } else require(clear - s.radius >= 1.19f && clear < 1.43f, "approach walk width behind kerb", t);
    path = std::min(path, clear - s.radius);
    for (auto& b : roads.barriers) wall = std::min(wall, segment(p,b.a,b.b)-s.radius);
    std::printf("t %7.2f d %+6.3f x %.4f y %.5f z %.4f\n", t, offset(p), p.x, p.y, p.z);
  }
  require(wall > .05f, "foot intersects wall");
  std::printf("%d over sea, minimum walk %.3f m, wall clearance %.3f m\n", atSea, path, wall);
}

float clearance(const Pose& pose, CarDims body, const LandscapeSolid& s) {
  Vec3 v = s.p - pose.p;
  float x = std::abs(dot(v, right(pose.yaw))) - body.width * .5f;
  float z = std::abs(dot(v, forward(pose.yaw))) - body.length * .5f;
  return std::hypot(std::max(x, 0.f), std::max(z, 0.f)) - s.radius;
}

void checkContact(Motion& m, const MapData& map, const Row& row) {
  applyWorldFixtures(m, map);
  auto posts = signs::obstacles(signs::planSigns(map));
  require(!posts.empty() && !m.parked().empty(), "sign and parking plans");
  float solids = 1000, signGap = 1000, bays = 1000;
  for (auto s : row) {
    int kept = 0;
    for (auto f : m.fixtures()) if (length(f.p-s.p) < .001f && f.kind == FixtureKind::Lamp && f.radius == s.radius) ++kept;
    require(kept == 1, "Motion dropped or duplicated contact", station(s.p));
    for (auto b : landscapeSolids()) if (b.kind != LandscapeSolidKind::Lamp)
      solids = std::min(solids, distance(s.p,b.p)-s.radius-b.radius);
    for (auto& b : posts) signGap = std::min(signGap, distance(s.p,b.p)-s.radius-b.radius);
    for (auto& car : m.parked()) bays = std::min(bays, clearance(car.pose, carDims(car.style), s));
  }
  std::printf("Other landscape solids %.3f m, signs %.3f m, parked bodies %.3f m\n", solids, signGap, bays);
  require(solids > 2 && signGap > 1 && bays > 1, "fixture spacing");

  const auto& spawn = signs::kSpawns[6];
  m.reset({spawn.x, 0, spawn.z}, spawn.yawDeg * .01745329252f);
  float player = 1000, traffic = 1000;
  for (int i = 0; i < 40*60 && station(m.player().p) < -1; ++i) {
    m.step(1.f/60, m.autopilot());
    for (auto s : row) player = std::min(player, clearance(m.player(), {4.95f,1.98f}, s));
    for (auto& car : m.traffic()) {
      if (std::abs(offset(car.pose.p)) > 15) continue;
      for (auto s : row) traffic = std::min(traffic, clearance(car.pose, carDims(car.style), s));
    }
  }
  std::printf("Key 7 to t %.2f, player gap %.3f m, traffic gap %.3f m, fixture hits %llu\n",
              station(m.player().p), player, traffic, (unsigned long long)m.fixtureStats().hits);
  require(station(m.player().p) >= -1 && !m.fixtureStats().contacts && player > .5f && traffic > .25f && traffic < 10,
          "key 7 drive and traffic clearance");

  // Drive across the carriageway into one post. Its foot must arrest the car before the plinth.
  m.setTrafficDensity(0);
  Vec3 p = row[5].p;
  m.reset(origin + along * station(p), std::atan2(across.x, -across.z));
  Controls gas; gas.throttle = .65f;
  for (int i = 0; i < 3*120 && !m.fixtureStats().hits; ++i) m.step(1.f/120, gas);
  require(m.fixtureStats().hits && std::abs(clearance(m.player(), {4.95f,1.98f}, row[5])) < .04f, "direct lamp contact");
}
}  // namespace

int main() {
  MapData map = loadMap("assets/pearl.map");
  Scene roads, scene;
  buildRoads(roads, map);
  buildLandscape(scene, map);
  Row row = lamps();
  checkMeshes(scene, row);
  checkWalk(roads, map, row);
  Motion motion;
  motion.init(map);
  motion.setRoadBarriers(roads.barriers);
  checkContact(motion, map, row);
  auto st = landscapeStats();
  std::printf("Landscape %zu instances, %zu bytes\n", st.instances, st.meshBytes);
  require(st.instances <= 65000 && st.meshBytes < 35u*1024*1024, "landscape budget");
  scene = {};
  buildLandscape(scene, map);
  Row again = lamps();
  for (size_t i = 0; i < row.size(); ++i)
    require(length(row[i].p-again[i].p) == 0 && row[i].radius == again[i].radius, "repeat build", stations[i]);
  // Dropping the surveyed ID disables both the private templates and the
  // corridor mask. Keep the same road geometry and compare other districts.
  MapData other = map;
  for (auto& w : other.ways) if (w.id == 256498989) w.id = -w.id;
  Scene baseline;
  buildLandscape(baseline, other);
  require(scene.meshes.size() == baseline.meshes.size()+2, "unrelated map received private meshes");
  auto outside = [](const Scene& sc) {
    std::vector<Vec3> points;
    for (auto& o : sc.objects)
      if (std::abs(offset(o.p)) > 8 || station(o.p) < -202 || station(o.p) > 0) points.push_back(o.p);
    return points;
  };
  auto current = outside(scene), original = outside(baseline);
  std::printf("Outside corridor %zu placements, baseline %zu\n", current.size(), original.size());
  require(current.size() == original.size(), "decorative budget outside corridor");
  for (size_t i = 0; i < current.size(); ++i)
    require(length(current[i]-original[i]) == 0, "placement changed outside corridor");
  baseline = {};
  scene = {};
  landscapeAvoid({row.front().p});
  buildLandscape(scene, map);
  for (auto s : landscapeSolids()) require(distance(s.p,row.front().p) >= 2, "parked car mask");
  std::puts("17 surveyed lamps OK");
}
