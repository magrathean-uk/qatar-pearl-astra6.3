// Street 201 registration on the shipped map. No renderer or native app.
#include "QanatGardens.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#ifdef EAST_GARDEN_FIXTURES
#include "Landscape.hpp"
#include "Motion.hpp"
#include "Signs.hpp"
#endif
#include <cstdio>
#include <cstdlib>

using namespace pearl;

static void check(bool ok, const char* why, Vec3 p = {}) {
  if (!ok) {
    std::fprintf(stderr, "East garden: %s at %.3f %.3f\n", why, p.x, p.z);
    std::exit(1);
  }
}

// Top surface of untransformed terrain chunks, excluding far LOD.
static uint32_t surface(const Scene& s, float x, float z) {
  float y = -100;
  uint32_t mat = Count;
  for (const Instance& o : s.objects) {
    if (o.nearD || length(o.p) || o.yaw) continue;
    const Mesh& m = s.meshes[o.mesh];
    for (size_t i = 0; i < m.i.size(); i += 3) {
      const Vertex& v = m.v[m.i[i]];
      Vec3 a = v.p, b = m.v[m.i[i + 1]].p, c = m.v[m.i[i + 2]].p;
      if (std::max({a.y,b.y,c.y}) <= y) continue;
      Vec3 p{x, a.y, z};
      if (cross(b - a, c - a).y > 0 && cross(b - a, p - a).y >= 0 &&
          cross(c - b, p - b).y >= 0 && cross(a - c, p - c).y >= 0) {
        // The garden walk now climbs to the drive. Test the top face at
        // this point, including sloping faces rather than just flat ones.
        float h = a.y + ((b.y-a.y)*cross(p-a,c-a).y + (c.y-a.y)*cross(b-a,p-a).y)/cross(b-a,c-a).y;
        if (h>y) { y=h; mat=v.mat; }
      }
    }
  }
  return mat;
}

struct Segment {
  Vec3 a, b;
  float radius;
  float gap(Vec3 p) const {
    Vec3 d = b - a;
    Vec3 q = a + d * std::clamp(dot(p - a, d) / std::max(.000001f, dot(d, d)), 0.f, 1.f);
    return length(p - q) - radius;
  }
};

static float nearest(const std::vector<Segment>& edges, Vec3 p) {
  float gap = 1e6f;
  for (auto& edge : edges) gap = std::min(gap, edge.gap(p));
  return gap;
}

struct PathTriangle {
  Vec3 a, b, c;
  float gap(Vec3 p) const {
    if (cross(b-a,p-a).y >= 0 && cross(c-b,p-b).y >= 0 && cross(a-c,p-c).y >= 0) return 0;
    return std::min({Segment{a,b,0}.gap(p), Segment{b,c,0}.gap(p), Segment{c,a,0}.gap(p)});
  }
};

static void centroid() {
  // An offset mainland quadrilateral. Double-counting the first vertex sends
  // the old query off this island. Rotating the start must not change the paint.
  MapData map;
  map.ways.push_back({1, true, {{900,0,900}, {940,0,900}, {940,0,940}, {900,0,940}},
                      {{"pearl","land"}, {"pearl:mainland","yes"}}});
  map.ways.push_back({2, true, {{910,0,910}, {932,0,910}, {930,0,930}, {910,0,930}},
                      {{"pearl","area"}, {"landuse","brownfield"}}});
  for (int i = 0; i < 2; ++i) {
    Scene s; buildTerrain(s, map);
    check(surface(s, 920, 919) == Sand, "mainland plot classified as city lawn");
    auto& p = map.ways.back().pts;
    std::rotate(p.begin(), p.begin() + 1, p.end());
  }
}

int main() {
  centroid();
  const MapData map = loadMap("assets/pearl.map");
  Scene all;
  auto stats = buildTerrainStats(all, map);
  check(stats.bytes < 55u * 1048576u, "terrain budget");
  for (Vec3 p : {Vec3{-341,0,-785}, {-316,0,-768}, {-289,0,-884}, {-252,0,-920}})
    check(surface(all, p.x, p.z) == Sand, "sand covered", p);
  for (Vec3 p : {Vec3{-358,0,-794}, {-322,0,-884}, {-304,0,-915}, {-266,0,-949}, {-2643,0,-1221}})
    check(surface(all, p.x, p.z) == Grass, "lawn changed", p);
  check(surface(all, -314, -844) == Water, "canal filled");
  // At z=-797, way 771916787 is two metres wide and centred at x=-365.85.
  // Check both halves of that path and the lawn where the second strip used to run.
  for (float x : {-366.55f, -365.85f, -365.15f})
    check(surface(all, x, -797) == Pavers, "park walk covered", {x, 0, -797});
  check(surface(all, -360, -797) == Grass, "extra path across lawn", {-360, 0, -797});

  Scene edges;
  MapData partial;
  for (const Way& w : map.ways)
    if (qanat::garden(w) || w.get("barrier") == "wall") partial.ways.push_back(w);
  qanat::build(edges, partial);
  check(edges.objects.empty(), "decorated a partial extract");
  qanat::build(edges, map);
  check(edges.meshes.size() == qanat::Parts && !edges.objects.empty() && edges.objects.size() < 180, "batch count");
  size_t bytes = 0, triangles = 0, samples = 0;
  for (const Mesh& m : edges.meshes) {
    auto issue = Geo::validate(m);
    check(issue.empty(), issue.c_str());
    bytes += m.v.size() * sizeof(Vertex) + m.i.size() * sizeof(uint32_t);
    for (const Vertex& v : m.v) {
      if (v.mat == Leaves) check((v.u >= 0 && v.u <= 1) ||
          (v.u > 2.005f && v.u < 2.995f && v.v > .005f && v.v < .995f), "leaf atlas UV");
      check(v.mat != Water && v.mat != Sign, "unexpected material");
    }
  }
  // Verify the new instances actually reached the integrated scene.
  auto start = std::find_if(all.objects.begin(), all.objects.end(), [&](const Instance& o) {
    return length(o.p - edges.objects.front().p) < .001f && o.farD == edges.objects.front().farD;
  });
  check(size_t(all.objects.end() - start) >= edges.objects.size(), "garden missing from terrain");

  TerrainField ground(map);
  RoadFootprint roads(map);
  std::vector<Segment> paths, asphalt, water, walls;
  for (const auto& w : map.ways) {
    auto k = w.get("pearl");
    auto* out = k == "path" ? &paths : k == "road" ? &asphalt :
                k == "water" || k == "land" ? &water : w.get("barrier") == "wall" ? &walls : nullptr;
    if (!out) continue;
    float half = out == &paths ? .5f * tagFloat(w, "pearl:width", 2) + .12f :
                 out == &asphalt ? .5f * surveyedRoadWidth(w) : 0.f;
    for (size_t i = 1; i < w.pts.size() + w.closed; ++i) {
      Vec3 a = w.pts[i - 1], b = w.pts[i % w.pts.size()];
      if (std::max(a.x,b.x) < -420 || std::min(a.x,b.x) > -130 ||
          std::max(a.z,b.z) < -1050 || std::min(a.z,b.z) > -670) continue;
      a.y = b.y = 0;
      out->push_back({a,b,half});
    }
  }

  // Include the mapped park walk and its crossing connection as built by Terrain.
  std::vector<PathTriangle> park;
  for (const Instance& o : all.objects) {
    if (o.nearD || length(o.p) || o.yaw) continue;
    const Mesh& m = all.meshes[o.mesh];
    for (size_t i = 0; i < m.i.size(); i += 3) {
      Vec3 a = m.v[m.i[i]].p, b = m.v[m.i[i+1]].p, c = m.v[m.i[i+2]].p;
      const Vertex& v=m.v[m.i[i]];
      bool level=a.y>=-.019f && a.y<=-.011f && a.y==b.y && a.y==c.y;
      bool graded=(v.mat==Pavers || v.mat==Sand) && v.c.x>.70f && v.c.y>.65f && a.y>-.055f;
      if (!level && !graded) continue;
      if (std::max({a.x,b.x,c.x}) < -400 || std::min({a.x,b.x,c.x}) > -340 ||
          std::max({a.z,b.z,c.z}) < -840 || std::min({a.z,b.z,c.z}) > -730) continue;
      if (cross(b-a,c-a).y <= 0) continue;
      a.y = b.y = c.y = 0;
      park.push_back({a,b,c});
    }
  }
  check(!park.empty(), "missing park walk");

#ifdef EAST_GARDEN_FIXTURES
  Scene landscape; buildLandscape(landscape, map);
  Motion motion; motion.init(map);
  std::vector<Segment> solids, screens, cars, posts;
  for (auto& o : landscapeSolids()) {
    Vec3 p{o.p.x, 0, o.p.z};
    if (p.x > -420 && p.x < -130 && p.z > -1050 && p.z < -670) solids.push_back({p, p, o.radius});
  }
  for (auto& o : landscape.objects) {
    if (o.nearD || o.farD != 46 || o.p.x < -420 || o.p.x > -130 || o.p.z < -1050 || o.p.z > -670) continue;
    Vec3 p{o.p.x, 0, o.p.z}, r = right(o.yaw) * o.scale.x;
    screens.push_back({p-r, p+r, .56f});
  }
  for (auto& car : motion.parked()) {
    Vec3 p = car.pose.p; p.y = 0;
    cars.push_back({p, p, 3.f});
  }
  for (auto& o : signs::obstacles(signs::planSigns(map))) {
    Vec3 p{o.p.x, 0, o.p.z};
    if (p.x > -420 && p.x < -130 && p.z > -1050 && p.z < -670) posts.push_back({p, p, o.radius});
  }
  check(!solids.empty() && !screens.empty() && !cars.empty() && !posts.empty(), "missing fixtures");
  float solidGap = 1e6f, screenGap = 1e6f, carGap = 1e6f, signGap = 1e6f;
#endif
  float pathGap = 1e6f, roadGap = 1e6f, bankGap = 1e6f, parkGap = 1e6f, wallError = 0;
  unsigned palms = 0, piers = 0;
  bool landing = false, gate = false;
  for (const auto& o : edges.objects) {
    const auto& actual = *start++;
    const auto& mesh = edges.meshes[o.mesh];
    check(length(actual.p-o.p) < .001f && all.meshes[actual.mesh].i.size() == mesh.i.size(), "integration", o.p);
    triangles += mesh.i.size() / 3;
    Vec3 lo, hi; Geo::bounds(mesh, lo, hi);
    check(lo.y * o.scale.y <= -.105f, "floating base", o.p);
    if (o.mesh == qanat::Pier) {
      ++piers;
      wallError = std::max(wallError, nearest(walls, o.p));
    }
    if (o.mesh == qanat::Palm) {
      ++palms;
      check(ground.kind(o.p.x, o.p.z) == Ground::Grass, "palm outside garden", o.p);
      // Video 01, frame 304, near palm at about 0.69 of the image width.
      Vec3 d = o.p - Vec3{-353.19f,0,-850.68f};
      float yaw = 24.08f * .0174532925f;
      float u = .5f + (1560.5f/1280) * dot(d,right(yaw)) / dot(d,forward(yaw));
      if (o.p.z < -907 && o.p.z > -918 && std::abs(u - .69f) < .025f) landing = true;
      if (o.p.z < -975 && o.p.x > -260) gate = true;
      lo.x = lo.z = -.25f; hi.x = hi.z = .25f; // Trunk only. Crown clears ground traffic.
    }
    // Sample the transformed footprint, including caps and foliage, at <=20 cm.
    int nx = int(std::ceil((hi.x-lo.x)*o.scale.x/.2f)), nz = int(std::ceil((hi.z-lo.z)*o.scale.z/.2f));
    for (int ix = 0; ix <= nx; ++ix) for (int iz = 0; iz <= nz; ++iz) {
      Vec3 p = o.p + right(o.yaw) * ((lo.x+(hi.x-lo.x)*ix/nx)*o.scale.x)
                   - forward(o.yaw) * ((lo.z+(hi.z-lo.z)*iz/nz)*o.scale.z);
      ++samples;
      check(!ground.water(p.x,p.z) && !roads.onPaved(p.x,p.z), "water or pavement", p);
      check(p.x > -375 && p.x < -160 && p.z < -710 && p.z > -1005, "outside east frontage", p);
      // Keep the gatehouse reserve used by Landscape and the striped arm clear.
      Vec3 v = p - Vec3{-280.66f, 0, -967.92f};
      float along = dot(v, {.607f, 0, -.795f}), lateral = dot(v, {.795f, 0, .607f});
      check(along <= -18 || along >= 5 || lateral <= 1.2f || lateral >= 15, "gatehouse reserve", p);
      if (p.x < -325 && p.z > -855)
        for (const auto& t : park) parkGap = std::min(parkGap, t.gap(p));
      pathGap = std::min(pathGap, nearest(paths,p));
      roadGap = std::min(roadGap, nearest(asphalt,p));
      bankGap = std::min(bankGap, nearest(water,p));
#ifdef EAST_GARDEN_FIXTURES
      solidGap = std::min(solidGap, nearest(solids,p));
      screenGap = std::min(screenGap, nearest(screens,p));
      carGap = std::min(carGap, nearest(cars,p));
      signGap = std::min(signGap, nearest(posts,p));
#endif
    }
  }
  std::printf("East garden: %zu meshes, %zu placements, %zu bytes, %zu placed triangles, %zu samples\n",
              edges.meshes.size(), edges.objects.size(), bytes, triangles, samples);
  std::printf("Piers %u max wall offset %.3f m, palms %u, gaps path %.3f road %.3f water %.3f m\n",
              piers, wallError, palms, pathGap, roadGap, bankGap);
  std::printf("South park paths and connectors %.3f m minimum gap\n", parkGap);
#ifdef EAST_GARDEN_FIXTURES
  std::printf("Gaps landscape %.3f screen %.3f parked envelope %.3f signs %.3f m\n", solidGap, screenGap, carGap, signGap);
  check(solidGap > .15f && screenGap > .15f && carGap > .5f && signGap > .15f, "fixture collision");
#endif
  check(triangles < 15000 && bytes < 220000, "detail budget");
  check(piers >= 40 && wallError < .35f && palms == 4 && landing && gate, "registration");
  check(pathGap > .15f && roadGap > 3.24f && bankGap > 1.f && parkGap > 1.f, "route or bank gap");
}
