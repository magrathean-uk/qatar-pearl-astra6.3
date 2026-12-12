// Focused portable checks for the twin Corso Venezia lions (docs/VeneziaLions.md).
#include "VeneziaLions.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

using namespace pearl;
static int failures = 0;
static void require(bool ok, const std::string& what) {
  if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
static Vec3 world(const Instance& o, Vec3 p) {
  float c = std::cos(o.yaw), s = std::sin(o.yaw);
  return Vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c} + o.p;
}
static float segDist(Vec3 p, Vec3 a, Vec3 b) {
  float dx = b.x - a.x, dz = b.z - a.z, L = dx * dx + dz * dz;
  float t = L > 0 ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / L, 0.f, 1.f) : 0.f;
  return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t);
}

int main() {
  MapData map = loadMap("assets/pearl.map");
  require(venezia::present(map), "real map has the Corso Venezia mouth");
  require(!venezia::present(MapData{}), "empty map has no mouth");
  {
    MapData moved = map;
    for (Way& w : moved.ways)
      if (w.id == venezia::kCorso) w.pts.back().x += 5;
    Scene s;
    venezia::build(s, moved);
    require(s.meshes.empty() && s.objects.empty(), "nothing is generated for a map whose mouth does not match");
  }

  Scene scene;
  auto info = venezia::build(scene, map);
  require(scene.meshes.size() == 5 && scene.objects.size() == 8, "five meshes, eight instances");

  // cost and mesh health
  size_t bytes = 0;
  for (const Mesh& m : scene.meshes) {
    bytes += m.v.size() * sizeof(Vertex) + m.i.size() * sizeof(uint32_t);
    std::string err = Geo::validate(m);
    size_t tris = m.i.size() / 3, wind = 0;
    if (!err.empty()) {  // allow a sliver of grazing surface-net triangles, nothing else
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
        const Vertex &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
        if (dot(cross(b.p - a.p, c.p - a.p), a.n + b.n + c.n) <= 0) ++wind;
      }
      std::printf("  validate: %s\n", err.c_str());
      require(err.find("non-finite") == 0 || err.rfind("0 non-finite, 0 non-unit normals, 0 bad indices, 0 degenerate", 0) == 0,
              "mesh has finite, unit, indexed, non-degenerate triangles");
      require(wind * 400 < tris, "under 0.25% of triangles face against their normals");
    }
  }
  const Mesh &nearM = scene.meshes[info.nearMesh], &farM = scene.meshes[info.farMesh], &bareM = scene.meshes[info.bareMesh];
  size_t nearTris = nearM.i.size() / 3, farTris = farM.i.size() / 3, bareTris = bareM.i.size() / 3;
  std::printf("lions: %zu bytes, near %zu tris, far %zu tris, bare %zu tris, wings %zu+%zu tris, lion scale %.3f\n", bytes, nearTris,
              farTris, bareTris, scene.meshes[info.wing[0]].i.size() / 3, scene.meshes[info.wing[1]].i.size() / 3, info.lionScale);
  require(bytes < 4u * 1024 * 1024, "incremental geometry under 4 MB");
  require(nearTris > 12000 && nearTris < 60000, "near carving is full detail but bounded");
  require(farTris < 4000 && bareTris <= 48, "distant bands are cheap");
  require(info.lionScale > .9f && info.lionScale < 1.12f, "carving fits the survey without distortion");

  // instancing and bands
  std::map<uint32_t, int> uses;
  for (const Instance& o : scene.objects) uses[o.mesh]++;
  require(uses[info.nearMesh] == 2 && uses[info.farMesh] == 2 && uses[info.bareMesh] == 2, "the pair shares one carved mesh per band");
  for (int k = 0; k < 2; ++k) {
    const Instance &n = scene.objects[3 * k], &f = scene.objects[3 * k + 1], &b = scene.objects[3 * k + 2];
    require(n.farD == f.nearD && f.farD == b.nearD && n.nearD == 0, "bands meet");
    require(n.farD >= 50 && f.farD >= 160, "full detail inside 50 m, silhouette past 160 m");
    require(length(n.p - venezia::posts[k]) < 1e-4f, "pier base on the surveyed post");
  }

  // survey fit: crowns, caps, facing
  const Vec3 crowns[2] = {{-305.20f, 7.19f, -956.25f}, {-292.24f, 7.19f, -972.16f}};
  const Vec3 caps[2] = {{-305.12f, 5.22f, -956.62f}, {-292.32f, 5.15f, -972.11f}};
  Vec3 d = venezia::facing();
  require(d.x > .74f && d.x < .80f && d.z > .60f && d.z < .67f, "pair faces the street along +x+z");
  for (int k = 0; k < 2; ++k) {
    const Instance& n = scene.objects[3 * k];
    Vec3 topP{0, -1e9f, 0}, snout{};
    float most = -1e9f;
    for (const Vertex& v : nearM.v) {
      Vec3 w = world(n, v.p);
      if (w.y > topP.y) topP = w;
      if (v.p.y > venezia::kCapTop + .3f && dot(w - n.p, d) > most) { most = dot(w - n.p, d); snout = w; }
    }
    std::printf("  pier %d crown %.2f %.2f %.2f, snout %.2f m ahead at y %.2f\n", k, topP.x, topP.y, topP.z, most, snout.y);
    require(std::fabs(topP.y - crowns[k].y) < .06f, "lion crown at the surveyed height");
    require(std::hypot(topP.x - crowns[k].x, topP.z - crowns[k].z) < .55f, "lion crown within 0.55 m of the survey");
    float capTop = n.p.y + venezia::kCapTop;
    require(std::fabs(capTop - .11f - caps[k].y) < .2f, "cap block centre near the surveyed cap");
    require(most > .45f && snout.y > capTop + 1.2f, "snout leads the head towards the street");
  }

  // ground: base on the local grade, plinth buried below the lowest ground under it
  TerrainField terrain(map);
  for (int k = 0; k < 2; ++k) {
    Vec3 p = venezia::posts[k];
    require(std::fabs(terrain.height(p.x, p.z) - p.y) < .03f, "post base sits on the terrain grade");
    float lo = 1e9f, hi = -1e9f;
    for (float dx = -1.3f; dx <= 1.3f; dx += .26f)
      for (float dz = -1.3f; dz <= 1.3f; dz += .26f) { float h = terrain.height(p.x + dx, p.z + dz); lo = std::min(lo, h); hi = std::max(hi, h); }
    require(p.y - .30f < lo - .05f && hi < p.y + .40f, "plinth spans the local ground");
  }

  // road clearance: every vertex of every instance against carriageways and mapped vehicle routes
  RoadFootprint roads(map);
  std::vector<const Way*> routes;
  for (const Way& w : map.ways)
    if (w.get("pearl") == "road" && w.pts.size() >= 2) routes.push_back(&w);
  float closest = 1e9f, slips = 1e9f;
  size_t onRoad = 0;
  for (const Instance& o : scene.objects) {
    if (o.nearD > 0) continue;  // the far bands sit inside the near footprint
    for (const Vertex& v : scene.meshes[o.mesh].v) {
      Vec3 w = world(o, v.p);
      if (w.y > 4.6f) continue;  // the cornice overhang is above any vehicle
      if (roads.onCarriageway(w.x, w.z, 0)) ++onRoad;
      for (const Way* r : routes) {
        std::string ws = r->get("pearl:width");
        float half = (ws.empty() ? 6.2f : std::strtof(ws.c_str(), nullptr)) * .5f;
        for (size_t i = 1; i < r->pts.size(); ++i) {
          float clear = segDist(w, r->pts[i - 1], r->pts[i]) - half;
          closest = std::min(closest, clear);
          if (r->id == venezia::kSlipEast || r->id == venezia::kSlipNorth || r->id == 256499031 || r->id == 256499042)
            slips = std::min(slips, clear);
        }
      }
    }
  }
  std::printf("  clearance: %.2f m to the nearest mapped carriageway edge, %.2f m to the slips and Street 201\n", closest, slips);
  require(onRoad == 0, "no geometry on a carriageway");
  require(closest > .6f && slips > 1.5f, "approaches and slip lanes stay clear");

  // obstacle contact: radius covers the shaft, sits inside the plinth corners
  require(venezia::postRadius >= .775f && venezia::postRadius < 1.24f, "post radius between shaft face and plinth corner");

  // silhouette agreement between bands
  Vec3 a, b, c, e;
  Geo::bounds(nearM, a, b);
  Geo::bounds(farM, c, e);
  require(std::fabs(b.y - e.y) < .08f && std::fabs((b.x - a.x) - (e.x - c.x)) < .12f, "far band keeps the near silhouette");

  if (failures) { std::printf("%d failure(s)\n", failures); return 1; }
  std::printf("lions ok\n");
  return 0;
}
