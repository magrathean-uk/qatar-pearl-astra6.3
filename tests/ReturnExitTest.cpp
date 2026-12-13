// Hands-free route choice at a closed service loop mapped as one way (docs/ReturnExit.md).
// The witness is the customer turning circle at The Diplomatic Club by Al Safliya Street
// (OSM 548147990, reached by the two-way access 1258955844). Before the fix the autopilot
// went round it for ever: each arrival at the loop's node preferred the straight return onto
// the loop over the real exit back to the access road. Every run here uses the app's walls
// and fixtures and the public Motion interface only.
#include "Map.hpp"
#include "Motion.hpp"
#ifdef PEARL_WORLD_MEASURE
#include "World.hpp"
#include "WorldObstacles.hpp"
#endif
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace {
using namespace pearl;
constexpr float kPi = 3.14159265358979f;

struct Witness {
  Vec3 node{};     // loop vertex shared with the access road
  Vec3 centre{};   // mean of the loop's vertices
  float radius = 0, perimeter = 0;
  const Way* loop = nullptr;
  const Way* access = nullptr;
};

// Find the loop and its access road from the map's own geometry: the access is the service
// way that ends exactly on a loop vertex. A changed survey fails here rather than passing.
bool findWitness(const MapData& map, Witness& w) {
  for (const Way& x : map.ways)
    if (x.id == 548147990 && x.closed && x.get("highway") == "service" && x.pts.size() > 8) w.loop = &x;
  if (!w.loop) return false;
  const auto& lp = w.loop->pts;
  for (const Way& x : map.ways) {
    if (&x == w.loop || x.closed || x.pts.size() < 2 || x.get("highway") != "service") continue;
    for (const Vec3& v : lp)
      if (x.pts.back().x == v.x && x.pts.back().z == v.z) { w.access = &x; w.node = v; }
  }
  if (!w.access) return false;
  for (const Vec3& v : lp) w.centre += v * (1.0f / float(lp.size()));
  for (size_t i = 0; i < lp.size(); ++i) {
    w.radius = std::fmax(w.radius, length(lp[i] - w.centre));
    w.perimeter += length(lp[(i + 1) % lp.size()] - lp[i]);
  }
  return true;
}

float planar(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
float bearing(Vec3 a, Vec3 b) { return std::atan2(b.x - a.x, -(b.z - a.z)); }

struct Run {
  const char* name;
  Vec3 at;
  float yaw;
  float density;
  uint32_t seed;
  int seconds;
  uint64_t maxContacts = 0;
};

struct Outcome {
  int passes = 0;         // times round the loop's far side
  float exitAt = -1;      // first time 30 m clear of the node after visiting the loop
  float loopMetres = 0;   // odometer gained inside the loop disc
  float afterMetres = 0;  // odometer gained after the exit
  float endFromNode = 0;
  int hits = 0;
  float offRoad = 0;
  uint64_t contacts = 0;
  float contactAt = -1;   // first fixture contact, time and place
  Vec3 contactPos{};
};

Outcome drive(Motion& m, const Witness& w, const Run& r) {
  Outcome o;
  m.setSeed(r.seed);
  m.setTrafficDensity(r.density);
  const Pose start = m.spawnNear(r.at, r.yaw);
  m.reset(start.p, start.yaw);
  const float awayYaw = bearing(w.centre, w.node) + kPi;  // far side of the loop from its node
  const float disc = w.radius + 4.0f;
  bool visited = false, farSide = false;
  float exitOdo = 0, lastOdo = 0;
  for (int i = 1; i <= 120 * r.seconds; ++i) {
    m.step(1.f / 120, m.autopilot());
    const Pose p = m.player();
    const auto& t = m.telemetry();
    if (!m.onRoad(p.p)) o.offRoad += 1.f / 120;
    if (o.contactAt < 0 && m.fixtureStats().contacts) { o.contactAt = i / 120.f; o.contactPos = p.p; }
    const bool inside = planar(p.p, w.centre) < disc;
    if (inside) { visited = true; o.loopMetres += t.odometer - lastOdo; }
    lastOdo = t.odometer;
    float d = std::remainder(bearing(w.centre, p.p) - awayYaw, 2 * kPi);
    const bool far = inside && std::fabs(d) < 0.5f;
    if (far && !farSide) ++o.passes;
    farSide = far;
    if (visited && o.exitAt < 0 && planar(p.p, w.node) > 30.0f) { o.exitAt = i / 120.f; exitOdo = t.odometer; }
  }
  const auto& t = m.telemetry();
  if (o.exitAt >= 0) o.afterMetres = t.odometer - exitOdo;
  o.endFromNode = planar(m.player().p, w.node);
  o.hits = t.hits;
  o.contacts = m.fixtureStats().contacts;
  return o;
}
}  // namespace

int main(int argc, char** argv) {
  const bool extended = argc == 2 && std::string_view(argv[1]) == "--long";
  if (argc != 1 && !extended) return 2;
  const auto map = loadMap("assets/pearl.map");
  Witness w;
  if (!findWitness(map, w)) { std::puts("Stale survey: no closed service loop 548147990 with an access road"); return 3; }
  std::printf("Witness loop %lld node %.2f %.2f radius %.1f perimeter %.1f access %lld\n", (long long)w.loop->id, w.node.x,
              w.node.z, w.radius, w.perimeter, (long long)w.access->id);
  Motion m;
  m.init(map);
#ifdef PEARL_WORLD_MEASURE
  {
    Scene scene;
    buildRoads(scene, map);
    buildLandmarks(scene, map);
    buildLandscape(scene, map);
    const size_t faces = m.setRoadBarriers(scene.barriers);
    if (!faces) return 3;
    std::printf("Barrier faces %zu\n", faces);
  }
  const size_t fixtures = applyWorldFixtures(m, map);
  if (!fixtures || m.fixtureStats().invalid) return 3;
  std::printf("Fixtures %zu\n", fixtures);
#endif
  // Starts from the geometry: on the access road towards the loop, and on the loop itself in
  // both directions at the near and far side of the node.
  const auto& ap = w.access->pts;
  const auto& lp = w.loop->pts;
  const size_t half = lp.size() / 2;
  const Vec3 near = lp[2], far = lp[half];
  const float alongNear = bearing(lp[1], lp[3]), alongFar = bearing(lp[half - 1], lp[half + 1]);
  std::vector<Run> runs = {
      {"access", ap[1], bearing(ap[1], ap[2]), 0, 12345, 150},
      {"loop-near-forward", near, alongNear, 0, 12345, 150},
      {"loop-near-reverse", near, alongNear + kPi, 0, 12345, 150},
      {"loop-far-forward", far, alongFar, 0, 12345, 150},
      // Just short of the node against the way's order: the only exit is the tight 136 deg bend back
      // onto the access road. Before the fix this start went round for ever.
      {"loop-node-reverse", lp[1], bearing(lp[1], lp[0]), 0, 12345, 150},
      // The same tight exit taken at more speed. The body brushes a roadside fixture on the access
      // road 23 m on (28 resolved contacts, no hit), identically before the fix: a property of the
      // bend and the pursuit, outside route choice (docs/ReturnExit.md).
      {"loop-far-reverse", far, alongFar + kPi, 0, 12345, 150, 40},
      {"access-traffic-12345", ap[1], bearing(ap[1], ap[2]), 1, 12345, 150},
      {"access-traffic-3201", ap[1], bearing(ap[1], ap[2]), 1, 3201, 150},
  };
  if (extended)
    for (Run& r : runs) r.seconds = 600;
  bool ok = true;
  for (const Run& r : runs) {
    const Outcome o = drive(m, w, r);
    // One pass of the loop at most, out through the real exit, on into the network: at least
    // 300 m driven beyond the exit and 100 m from the node at the end. Driving inside the loop
    // stays under two and a half perimeters (no false kilometres). No hits, kerbs or fixtures.
    const bool pass = o.passes <= 1 && o.exitAt >= 0 && o.afterMetres > 300 && o.endFromNode > 100 &&
                      o.loopMetres < 2.5f * w.perimeter + 30 && o.hits == 0 && o.offRoad == 0 && o.contacts <= r.maxContacts;
    std::printf("%s %-22s passes %d exit %.1fs loop %.0fm after %.0fm end %.0fm from node hits %d off-road %.2fs contacts %llu\n",
                pass ? "PASS" : "FAIL", r.name, o.passes, o.exitAt, o.loopMetres, o.afterMetres, o.endFromNode, o.hits, o.offRoad,
                (unsigned long long)o.contacts);
    if (o.contactAt >= 0)
      std::printf("  first fixture contact %.1fs at %.2f %.2f, %.0f m from the node\n", o.contactAt, o.contactPos.x, o.contactPos.z,
                  planar(o.contactPos, w.node));
    ok &= pass;
  }
  return ok ? 0 : 1;
}
