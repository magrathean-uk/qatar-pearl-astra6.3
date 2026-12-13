// Drive 23, Pearl Boulevard right-hand lawn. Survey evidence and tolerances in docs/VergeGroups.md.
// Measure the collision stems and their emitted meshes, independently of the planting tables.
#include "BoulevardGarden.hpp"
#include "Landscape.hpp"
#include "MotionRoad.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace pearl;
namespace bg = pearl::boulevardgarden;

namespace {
int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL "); std::printf(__VA_ARGS__); std::puts(""); } } while (0)

enum Kind { Date, Shade, Fan };
struct Survey {
  Kind kind;
  float s, d, p90;
  float radius = 1.5f, tolerance = 1.f;
};
// blvdClusters24, station and offset of the crown, upper foliage decile above the road.
// Merge the close returns at 225/226 and 270. The low partial return at 83 is checked separately.
constexpr Survey survey[] = {
    {Date,75.4f,7.1f,12.9f}, {Date,91.2f,10.8f,12.6f}, {Shade,95.5f,17.4f,5.6f}, {Date,98.2f,8.1f,13.2f},
    {Date,123,12.9f,11.8f}, {Date,148.8f,16,12.1f}, {Shade,154.6f,8,4.9f}, {Date,155.5f,13.8f,12.8f},
    {Date,162,13.5f,12.8f}, {Shade,162.8f,8.5f,4.8f}, {Date,171.5f,12.8f,12.6f},
    {Date,225.8f,11,11.5f}, {Date,232.4f,10.6f,11.5f}, {Date,240.1f,9.1f,11.4f},
    {Date,261.4f,9.9f,10.7f}, {Date,270.2f,10.6f,10.7f}, {Date,279,11.8f,9.6f}, {Date,285.4f,6,11.5f},
    {Shade,294.9f,9.5f,7.2f}, {Shade,301.9f,6.9f,7.6f}, {Shade,316,6.9f,7.4f}, {Shade,319.6f,12,8.3f},
    {Shade,343.8f,8.2f,3.7f}, {Shade,374.1f,8,5}, {Shade,380.8f,7.6f,7.1f},
    {Date,397.9f,8.5f,10.9f,5.5f}, {Date,420.5f,8.6f,9.8f},  // reuse an existing foot in the tower gap
    {Fan,439,10.9f,10.5f}, {Fan,439.2f,6.6f,9}, {Fan,447.4f,6.5f,11}, {Fan,447.5f,11.1f,11.6f},
    {Fan,454.1f,11.8f,7.1f,1.5f,1.5f}, {Fan,455,6.5f,9.7f}  // short outer fan, only 25 points
};

struct Edge {
  Vec3 a, dir;
  float len, lane, walk;
  float distance(Vec3 p) const {
    Vec3 d = p - a;
    d.y = 0;
    return length(d - dir * std::clamp(dot(d, dir), 0.f, len));
  }
};

std::vector<Edge> borders(const MapData& map) {
  std::vector<Edge> edges;
  for (const Way& w : map.ways) {
    const bool road = w.get("pearl") == "road" && isDrivable(w);
    if ((!road && w.get("pearl") != "path") || w.pts.size() < 2) continue;
    // BoulevardShoulder widens the slip to 2.50 m from centre while holding the back of the walk.
    // Keep this full width even where the shoulder tapers down again.
    const float lane = w.id == bg::kSlip ? 2.50f : road ? roadHalfWidth(w) : 0;
    const float walk = road ? roadHalfWidth(w) + 1.74f : std::max(.9f, .5f * tagFloat(w, "pearl:width", 2));
    for (size_t i = 1; i < w.pts.size() + w.closed; ++i) {
      const Vec3 a = w.pts[i - 1], b = w.pts[i % w.pts.size()];
      if (std::min(a.x,b.x) > -840 || std::max(a.x,b.x) < -1300 ||
          std::min(a.z,b.z) > -120 || std::max(a.z,b.z) < -490) continue;
      Vec3 d = b - a;
      d.y = 0;
      edges.push_back({a, unit(d), length(d), lane, walk});
    }
  }
  return edges;
}

struct Crown {
  Kind kind;
  bg::Frame stem, centre;
  float peak;
  bool used = false;
};

void compare(std::vector<Crown>& crowns) {
  int strict = 0, nearby = 0;
  float horizontal = 0, vertical = 0, nearest = 0;
  for (const auto& r : survey) {
    Crown* match = nullptr;
    float best = 1e9f, distanceToGroup = 1e9f;
    for (auto& c : crowns) {
      if ((c.kind == Shade) != (r.kind == Shade)) continue;
      const float distance = std::hypot(c.centre.s - r.s, c.centre.d - r.d);
      distanceToGroup = std::min(distanceToGroup, distance);
      if (!c.used && c.kind == r.kind && distance < best) { match = &c; best = distance; }
    }
    // Also score every observation with no cut-off, allowing a date as the nearest palm to a fan.
    nearest += distanceToGroup;
    // All primary match discs are disjoint. Reserve each crown only once, including the two looser fits.
    const bool found = match && best < r.radius;
    CHECK(found, "missing %c s%.1f d%.1f", "DSF"[r.kind], r.s, r.d);
    if (!found) continue;
    match->used = true;
    const float dh = std::fabs(match->peak - r.p90);
    CHECK(dh < r.tolerance, "s%.1f peak %.2f, measured p90 %.1f", r.s, match->peak, r.p90);
    ++nearby;
    strict += best < 1.5f && dh < 1.f;
    horizontal += best;
    vertical += dh;
    std::printf("%c s%5.1f d%4.1f -> stem %6.2f/%5.2f, foliage %6.2f/%5.2f peak %5.2f, errors %.2f/%.2f m\n",
                "DSF"[r.kind], r.s, r.d, match->stem.s, match->stem.d, match->centre.s, match->centre.d, match->peak, best, dh);
  }
  int partial = 0, open = 0;
  for (const Crown& c : crowns) {
    const float s = c.stem.s;
    if (s > 81 && s < 86 && c.kind == Date && c.peak > 9 && c.peak < 12) ++partial;
    if ((s > 174 && s < 224) || (s > 347 && s < 369)) ++open;
    CHECK(c.used || (c.kind == Date && ((s > 81 && s < 86) || (s > 405 && s < 411))),
          "unexpected stem s%.1f d%.1f", s, c.stem.d);
  }
  CHECK(!open, "%d extra stems in the two open intervals", open);
  CHECK(partial == 1, "the shorter Q_7944 date at s83, found %d", partial);
  std::printf("VergeGroups: %d/%zu within 1.5 m horizontally and 1 m of P90, %d paired, mean errors %.2f/%.2f m\n",
              strict, std::size(survey), nearby, horizontal / std::max(1,nearby), vertical / std::max(1,nearby));
  std::printf("Mean distance to nearest palm or broadleaf across all observations %.2f m, open lawn stems %d\n",
              nearest / std::size(survey), open);
}

// No mapped footpath cuts the surveyed groups. Exercise the local vetoes with the same registered garden.
void blocked(MapData map) {
  const Vec3 walk = bg::point(439.2f, 6.6f), crossing = bg::point(154.6f, 8), car = bg::point(402, 5.4f);
  map.ways.push_back({-1, false, {bg::point(436, 6.6f), bg::point(442, 6.6f)},
                      {{"pearl","path"}, {"highway","footway"}}});
  map.ways.push_back({-2, false, {crossing}, {{"pearl","point"}, {"highway","crossing"}}});
  landscapeAvoid({car});
  Scene scene;
  buildLandscape(scene, map);
  int kept = 0;
  for (const auto& s : landscapeSolids()) {
    if (s.kind != LandscapeSolidKind::PalmTrunk && s.kind != LandscapeSolidKind::Trunk) continue;
    CHECK(length(s.p - walk) > 1.4f && length(s.p - crossing) > 6 && length(s.p - car) > 2.2f,
          "stem by an obstruction at %.2f/%.2f", s.p.x, s.p.z);
    if (length(s.p - bg::point(439, 10.9f)) < .5f) ++kept;
  }
  CHECK(kept == 1, "clear second row must survive the new walk");
}
}  // namespace

int main(int argc, char** argv) {
  const MapData map = loadMap(argc > 1 ? argv[1] : "assets/pearl.map");
  const auto edges = borders(map);
  Scene scene;
  buildLandscape(scene, map);
  const auto& solids = landscapeSolids();
  std::vector<Crown> crowns;
  float gap = 1e9f, road = 1e9f, path = 1e9f, east = -1e9f;
  for (const auto& stem : solids) {
    if (stem.kind != LandscapeSolidKind::PalmTrunk && stem.kind != LandscapeSolidKind::Trunk) continue;
    const auto f = bg::frame(stem.p);
    if (f.s < 55 || f.s > 457 || f.d < 1.7f || f.d > 17 || !bg::inLawn(stem.p.x, stem.p.z)) continue;
    std::vector<const Instance*> bands;
    for (const auto& o : scene.objects) if (length(o.p - stem.p) < .01f) bands.push_back(&o);
    CHECK(bands.size() == 3, "s%.1f has %zu bands", f.s, bands.size());
    if (bands.size() != 3) continue;
    std::sort(bands.begin(), bands.end(), [](auto a, auto b){ return a->nearD < b->nearD; });
    CHECK(bands[0]->nearD == 0 && bands[0]->farD > bands[1]->nearD && bands[1]->farD > bands[2]->nearD &&
          bands[2]->farD >= 680, "broken detail handover at s%.1f", f.s);
    for (const auto& other : solids) if (&other != &stem)
      gap = std::min(gap, std::hypot(other.p.x - stem.p.x, other.p.z - stem.p.z) - stem.radius - other.radius);

    std::vector<Edge> nearby;
    for (const Edge& e : edges) if (e.distance(stem.p) < e.walk + 10) nearby.push_back(e);
    int leaves = 0, cards = 0;
    Vec3 sum{};
    float peak = -1e9f;
    for (const Instance* o : bands) {
      CHECK(o->yaw == bands[0]->yaw && length(o->scale - bands[0]->scale) < .001f,
            "band transform differs at s%.1f", f.s);
      const float co = std::cos(o->yaw), si = std::sin(o->yaw);
      for (const Vertex& v : scene.meshes[o->mesh].v) {
        const float x = v.p.x * o->scale.x, z = v.p.z * o->scale.z;
        const Vec3 offset{x * co - z * si, v.p.y * o->scale.y, x * si + z * co};
        const Vec3 p = o->p + offset;
        east = std::max(east, p.x);
        if (p.y < 4.5f) for (const Edge& e : nearby) {
          const float d = e.distance(p);
          if (e.lane > 0) road = std::min(road, d - e.lane);
          if (p.y < 2.4f) path = std::min(path, d - e.walk);
        }
        if (o->nearD == 0 && v.mat == Leaves) {
          sum += offset;
          peak = std::max(peak, p.y);
          ++leaves;
          cards += v.u >= 2 && v.u <= 3;
        }
      }
    }
    CHECK(leaves > 0, "no foliage on s%.1f", f.s);
    if (!leaves) continue;
    const Kind kind = stem.kind == LandscapeSolidKind::Trunk ? Shade : cards ? Date : Fan;
    if (kind == Fan) {
      Vec3 lo, hi;
      Geo::bounds(scene.meshes[bands[0]->mesh], lo, hi);
      const float spread = (hi.x - lo.x + hi.z - lo.z) * .25f * bands[0]->scale.x;
      CHECK(leaves > 1000 && spread > 1.7f && spread < 2.8f, "fan s%.1f radius %.2f", f.s, spread);
    }
    crowns.push_back({kind, f, bg::frame(stem.p + sum / float(leaves)), peak});
  }
  compare(crowns);
  CHECK(gap > 1 && east < -884, "solid gap %.2f, furthest x %.2f", gap, east);
  CHECK(road > .3f && path > 0, "low lane margin %.2f, walk margin %.2f", road, path);
  const auto& st = landscapeStats();
  CHECK(st.instances < 64700 && st.meshBytes < 35u * 1048576u, "landscape budget");
  std::printf("%zu stems, solid gap %.2f, lane %.2f, path %.2f, east %.2f. %zu instances, %zu mesh bytes\n",
              crowns.size(), gap, road, path, east, st.instances, st.meshBytes);
  blocked(map);
  return failures ? 1 : 0;
}
