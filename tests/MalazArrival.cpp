// Focused portable checks for the Marsa Malaz arrival court (docs/MalazArrival.md).
#include "MalazArrival.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include "World.hpp"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

using namespace pearl;
namespace mz = pearl::landmarks::malaz;
static int failures = 0;
static void require(bool ok, const std::string& what) {
  if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
static Vec3 world(const Instance& o, Vec3 p) {
  p = {p.x * o.scale.x, p.y * o.scale.y, p.z * o.scale.z};
  float c = std::cos(o.yaw), s = std::sin(o.yaw);
  return Vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c} + o.p;
}
static float segDist(Vec3 p, Vec3 a, Vec3 b) {
  float dx = b.x - a.x, dz = b.z - a.z, L = dx * dx + dz * dz;
  float t = L > 0 ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / L, 0.f, 1.f) : 0.f;
  return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t);
}
static bool inside(const std::vector<Vec3>& r, float x, float z) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
  return in;
}

int main() {
  MapData map = loadMap("assets/pearl.map");
  const Way* hotel = nullptr;
  for (const Way& w : map.ways) if (w.id == 10705010) hotel = &w;
  require(hotel && hotel->pts.size() == 88, "surveyed hotel ring");
  if (!hotel) return 1;
  const auto& p = hotel->pts;
  Vec3 rear = (p[86] + p[1]) * .5f;
  float yaw = landmarks::angle(p[1] - p[86]);

  Scene scene;
  mz::arrival(scene, p);
  {
    Scene none;
    mz::arrival(none, std::vector<Vec3>(p.begin(), p.end() - 1));
    require(none.objects.empty() && none.barriers.empty(), "nothing without the surveyed ring");
  }
  size_t bytes = 0, tris = 0;
  for (const Mesh& m : scene.meshes) {
    bytes += m.v.size() * sizeof(Vertex) + m.i.size() * 4;
    tris += m.i.size() / 3;
    std::string err = Geo::validate(m);
    require(err.empty(), "valid mesh: " + err);
    for (const Vertex& v : m.v)
      if (v.mat == Leaves) require(v.u < 1.0001f || (v.u >= 2 && v.u <= 3) || v.u >= 4, "leaf UV outside the atlas guard");
  }
  std::map<uint32_t, int> uses;
  size_t nearTris = 0;
  for (const Instance& o : scene.objects) {
    uses[o.mesh]++;
    if (o.nearD == 0) nearTris += scene.meshes[o.mesh].i.size() / 3;
  }
  std::printf("arrival: %zu meshes, %zu instances, %zu barriers, %zu bytes, %zu mesh tris, %zu near-band instanced tris\n",
              scene.meshes.size(), scene.objects.size(), scene.barriers.size(), bytes, tris, nearTris);
  require(scene.meshes.size() <= 10, "a handful of shared meshes");
  require(bytes < 3u * 1024 * 1024, "incremental geometry under 3 MB");
  require(nearTris < 220000, "near-band instanced triangles bounded");
  int urns = 0;
  for (auto [m, n] : uses) if (n == 6 && scene.meshes[m].i.size() / 3 > 400) urns = n;
  require(urns == 6, "palms, planters and urns are instanced");
  for (const Instance& o : scene.objects) require(o.farD <= 1500.5f && o.farD > o.nearD, "every band has a finite cutoff");

  // Ground, roads, hotel shell, existing fixtures.
  TerrainField terrain(map);
  RoadFootprint roads(map);
  struct Route { Vec3 a,b; float half; bool drive; };
  std::vector<Route> routes;
  for (const Way& w : map.ways) {
    if (w.get("pearl") != "road" || w.pts.size() < 2) continue;
    std::string ws = w.get("pearl:width");
    float half = (ws.empty() ? 6.2f : std::strtof(ws.c_str(), nullptr)) * .5f;
    for (size_t i = 1; i < w.pts.size() + w.closed; ++i) {
      Vec3 a=w.pts[i-1], b=w.pts[i%w.pts.size()];
      if (segDist(mz::island,a,b)-half < 65)
        routes.push_back({a,b,half,w.id == 771886317 || w.id == 771886318 || w.id == 718313710});
    }
  }
  Scene site;
  buildLandscape(site, map);
  Scene marks;
  buildLandmarks(marks, map);
  std::vector<Vec3> fixtures;  // trunks, poles and posts of the other layers near the court
  for (const Scene* sc : {&site, &marks})
    for (const Instance& o : sc->objects) {
      if (o.nearD > 0 || o.p.x < -150 || o.p.x > -88 || o.p.z < -700 || o.p.z > -630) continue;
      Vec3 lo, hi;
      Geo::bounds(sc->meshes[o.mesh], lo, hi);
      if (hi.x - lo.x > 12) continue;  // hotel bays and portico: checked against the ring instead
      bool mine = false;
      for (const Instance& q : scene.objects) mine |= length(q.p - o.p) < 1e-3f && std::fabs(q.yaw - o.yaw) < 1e-5f;
      if (!mine) fixtures.push_back(o.p);
    }
  float closest = 1e9f, drive = 1e9f, fixture = 1e9f, sink = 1e9f;
  size_t onRoad = 0, onPave = 0, inShell = 0;
  uint32_t vestibuleMesh = 0;
  for (const Instance& o : scene.objects) if (length(o.p - rear) < 1e-4f) vestibuleMesh = o.mesh;
  for (size_t k = 0; k < scene.objects.size(); ++k) {
    const Instance& o = scene.objects[k];
    if (o.nearD > 0) continue;
    bool vest = o.mesh == vestibuleMesh;
    size_t pave0 = onPave, shell0 = inShell;
    float drive0 = drive, fix0 = fixture, sink0 = sink;
    for (const Vertex& v : scene.meshes[o.mesh].v) {
      Vec3 w = world(o, v.p);
      require(length(w-mz::island)<55, "inside surveyed approach");
      if (!vest && inside(p, w.x, w.z) && w.y < 12) ++inShell;
      if (w.y > 4.6f) continue;
      if (roads.onCarriageway(w.x, w.z, 0)) ++onRoad;
      if (!vest && roads.onPaved(w.x, w.z, 0)) ++onPave;
      for (const Route& r : routes) {
        float c = segDist(w, r.a, r.b) - r.half;
        closest = std::min(closest, c);
        if (r.drive) drive = std::min(drive, c);
      }
      if (!vest && w.y < 2.5f)
        for (Vec3 f : fixtures) fixture = std::min(fixture, std::hypot(w.x - f.x, w.z - f.z));
      if (!vest && v.p.y < -.1f) sink = std::min(sink, terrain.height(w.x, w.z) - w.y);
    }
    if (onPave > pave0 || inShell > shell0 || drive < drive0 || fixture < fix0 || sink < sink0)
      std::printf("    instance %zu mesh %u at %.2f %.2f: paving %zu, shell %zu, drive %.2f, fixture %.2f, sink %.2f\n", k, o.mesh,
                  o.p.x, o.p.z, onPave - pave0, inShell - shell0, drive, fixture, sink);
  }
  std::printf("  clearance: %.2f m to any mapped carriageway edge, %.2f m to the drop-off lane, %.2f m to other fixtures,"
              " foundations %.2f m below grade\n", closest, drive, fixture, sink);
  std::printf("  %zu vertices on carriageway, %zu on paving, %zu inside the hotel ring\n", onRoad, onPave, inShell);
  require(onRoad == 0, "nothing on a carriageway");
  require(closest > 1.0f && drive > 1.5f, "drive and service lanes stay clear");
  require(inShell == 0, "garden stays outside the hotel walls");
  require(fixture > .5f, "clear of the flags, trees and posts already planted");
  require(sink > .05f, "every base starts below the local grade");

  // Island fits the mapped fountain and stays inside the roundabout.
  float ring = 1e9f;
  for (const Way& w : map.ways)
    if (w.id == 617706988)
      for (const Instance& o : scene.objects)
        if (o.nearD == 0 && std::hypot(o.p.x - mz::island.x, o.p.z - mz::island.z) < 6)
          for (const Vertex& v : scene.meshes[o.mesh].v) {
            Vec3 q = world(o, v.p);
            for (size_t i = 0; i < w.pts.size(); ++i) ring = std::min(ring, segDist(q, w.pts[i], w.pts[(i + 1) % w.pts.size()]) - 1.55f);
          }
  std::printf("  island: %.2f m inside the roundabout lane edge\n", ring);
  require(ring > 2.0f, "cascade stays on the island");

  // Hard contacts: tall enough to block, low enough to be the bed itself.
  for (const RoadBarrier& b : scene.barriers) {
    float h = std::min(b.a.y, b.b.y) - std::max(terrain.height(b.a.x, b.a.z), terrain.height(b.b.x, b.b.z));
    require(h > .3f && h < 1.2f, "barrier height matches the solid bed");
    require(!roads.onCarriageway(b.a.x, b.a.z, 0) && !roads.onCarriageway(b.b.x, b.b.z, 0), "barrier off the carriageway");
  }
  require(scene.barriers.size() == 6 * 8 + 2 * 4 + 4 + 2 * 3 + std::size(mz::grove::wings) * 8, "barriers ring the planters, beds and cascade");

  // Vestibule sits on the threshold, behind the reveal of the main arch.
  const Instance& vest = *std::find_if(scene.objects.begin(), scene.objects.end(), [&](const Instance& o) { return o.mesh == vestibuleMesh; });
  Vec3 lo, hi;
  Geo::bounds(scene.meshes[vest.mesh], lo, hi);
  std::printf("  vestibule local z %.2f..%.2f, y %.2f..%.2f, x %.2f..%.2f\n", lo.z, hi.z, lo.y, hi.y, lo.x, hi.x);
  require(lo.z > 1.0f && hi.z < 2.5f && lo.y >= .41f && hi.y < 7.5f && hi.x < 4.96f, "door screen between columns and threshold");
  require(length(vest.p - rear) < 1e-4f && std::fabs(vest.yaw - yaw) < 1e-6f, "vestibule in the portico frame");

  if (failures) { std::printf("%d failure(s)\n", failures); return 1; }
  std::printf("malaz arrival ok\n");
  return 0;
}
