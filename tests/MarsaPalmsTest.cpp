// Check the placed geometry and the moving cars, independently of the placement tables.
#include "ArrivalDrive.hpp"
#include "Map.hpp"
#include "MotionRoad.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace pearl;
using namespace marsa_span;
int failures;
void check(bool ok, const char* label) {
  if (!ok) { std::printf("FAIL %s\n", label); ++failures; }
}
bool site(Vec3 p) {
  float s = station(p);
  return s > -214 && s < -48 && std::abs(lateral(p)) < (s < -90 ? 12.5f : 14.f);
}

struct Road {
  Vec3 a, b;
  float half;
  float clear(Vec3 p) const {
    Vec3 ab = b - a;
    p.y = 0;
    return length((p - a) - ab * std::clamp(dot(p - a, ab) / dot(ab, ab), 0.f, 1.f)) - half;
  }
};
std::vector<Road> lanes(const MapData& map) {
  std::vector<Road> roads;
  for (const auto& w : map.ways) {
    if (w.get("pearl") != "road" || !isDrivable(w)) continue;
    for (size_t k = 1; k < w.pts.size() + w.closed; ++k) {
      Vec3 a = w.pts[k-1], b = w.pts[k % w.pts.size()];
      if (length(a - b) < .01f || std::min(station(a), station(b)) > -30 ||
          std::max(station(a), station(b)) < -230 || std::min(lateral(a), lateral(b)) > 32 ||
          std::max(lateral(a), lateral(b)) < -32) continue;
      roads.push_back({a, b, roadHalfWidth(w)});
    }
  }
  return roads;
}

// 720p video 01. Q_4971 and Q_5010 use the two calibrated poses in
// docs/MarsaPortal.md. Q_4962 is the approximate departure viewpoint.
struct View {
  Vec3 eye;
  float yaw, pitch;
  Vec3 project(Vec3 p) const {
    constexpr float rad = .01745329252f;
    auto basis = render::rotation(yaw * rad, pitch * rad, 0);
    Vec3 q = p - eye;
    float depth = -dot(q, basis.z), f = 360 / std::tan(25.471f * rad / 2);
    return {640 + f * dot(q, basis.x) / depth, 360 - f * dot(q, basis.y) / depth, depth};
  }
};
constexpr View start{{-1134,1.50f,-93.919f},107,5};
constexpr View early{{-1111.673f,1.50f,-86.036f},109.569f,4.730f};
constexpr View late{{-1033.552f,1.32f,-59.953f},107.839f,5.290f};

Vec3 world(const Instance& i, Vec3 v) {
  return i.p + render::rotation(i.yaw, i.pitch, i.roll) * Vec3{v.x*i.scale.x, v.y*i.scale.y, v.z*i.scale.z};
}

// Project the actual bark silhouette at trunk height, including the bend.
// The top is the uppermost projected leaf, not the mesh bounding box.
void imageCheck(const Scene& sc, const Instance& i, View view, float targetX, float targetY = 0) {
  float left = 1e6f, right = -1e6f, top = 1e6f;
  for (const auto& band : sc.objects) {
    if (length(band.p - i.p) > .001f) continue;
    const auto& mesh = sc.meshes[band.mesh];
    float distance = length(render::place(band, render::bounds(mesh)).world.centre - view.eye);
    if (distance < band.nearD || distance >= band.farD) continue;
    for (const auto& v : mesh.v) if (v.mat == Leaves)
      top = std::min(top, view.project(world(band, v.p)).y);
    for (size_t k = 0; k < mesh.i.size(); ++k) {
      auto& v = mesh.v[mesh.i[k]];
      if (v.mat != Bark) continue;
      Vec3 a = world(band, v.p), b = world(band, mesh.v[mesh.i[k % 3 == 2 ? k - 2 : k + 1]].p);
      if ((a.y < 2) == (b.y < 2)) continue;
      float x = view.project(a + (b - a) * ((2 - a.y) / (b.y - a.y))).x;
      left = std::min(left, x);
      right = std::max(right, x);
    }
  }
  float x = .5f * (left + right);
  std::printf("s %6.1f d %6.2f  x %6.1f px (%+.1f)  crown y %6.1f", station(i.p), lateral(i.p), x, x-targetX, top);
  if (targetY) std::printf(" (%+.1f)", top - targetY);
  std::puts("");
  check(right > left && std::abs(x - targetX) < (view.eye.x > -1050 ? 12 : 42), "projected trunk");
  if (targetY) check(std::abs(top - targetY) < 24, "projected crown");
}

void palms(const Scene& sc) {
  struct Survey { float s, d, high; };
  constexpr Survey row[] = {{-177.5f,-.03f,6}, {-160.3f,.12f,8.7f}, {-145.1f,.19f,8.6f},
      {-126.9f,.39f,7.5f}, {-111.6f,.14f,8.3f}, {-94.3f,.12f,7.6f}, {-78.3f,.28f,8.1f},
      {-65,.03f,7.6f}, {-53.6f,.44f,8.4f}};
  float maxError = 0, minTip = 99, maxTip = 0;
  for (auto t : row) {
    Vec3 base = point(t.s, t.d);
    int hits = 0, bands = 0;
    for (const auto& f : landscapeSolids()) {
      Vec3 p = f.p; p.y = 0;
      if (length(p - base) > .01f || f.kind != LandscapeSolidKind::PalmTrunk) continue;
      maxError = std::max(maxError, length(p - base));
      ++hits;
      for (const auto& i : sc.objects) if (length(i.p - f.p) < .001f) {
        ++bands;
        float peak = 0;
        int solid = 0, atlas = 0;
        for (const auto& v : sc.meshes[i.mesh].v) if (v.mat == Leaves) {
          peak = std::max(peak, i.p.y + v.p.y * i.scale.y);
          if (v.u < 2) ++solid; else ++atlas;
        }
        check(peak >= t.high && peak < t.high + 1.1f, "fan height across LODs");
        if (i.nearD) continue;
        check(solid > 1000 && !atlas, "folded fan leaves");
        minTip = std::min(minTip, peak - t.high);
        maxTip = std::max(maxTip, peak - t.high);
        if (t.s == -177.5f) imageCheck(sc, i, early, 185);
        if (t.s == -160.3f) imageCheck(sc, i, early, 425, 67);
        if (t.s == -145.1f) imageCheck(sc, i, early, 485);
        if (t.s == -94.3f) imageCheck(sc, i, late, 225);
        if (t.s == -78.3f) imageCheck(sc, i, late, 463, 120);
        if (t.s == -53.6f) imageCheck(sc, i, late, 553);
      }
    }
    check(hits == 1 && bands == 3, "unique surveyed palm, fixture and three LODs");
  }
  std::printf("nine bases max error %.6f m, tips %.2f..%.2f m above upper observations\n", maxError, minTip, maxTip);
}

void planting(const MapData& map, const Scene& sc) {
  auto roads = lanes(map);
  float low = 99, fixtures = 99, work = 99, last = -999, hedgeTop = 0, planter = 99, ladderSide = 99;
  int trees = 0, fans = 0, dates = 0, lamps = 0, boxes = 0, balls = 0, pink = 0, beds = 0, shoots = 0;
  for (const auto& f : landscapeSolids()) if (site(f.p)) {
    if (f.kind == LandscapeSolidKind::Lamp) ++lamps;
    if (f.kind == LandscapeSolidKind::Trunk) ++trees;
    for (const auto& road : roads) fixtures = std::min(fixtures, road.clear(f.p) - f.radius);
  }
  for (const auto& i : sc.objects) if (site(i.p) && i.nearD < 640) {
    int leaf = 0, atlas = 0, bracts = 0, bark = 0, sand = 0, clipped = 0;
    float peak = 0;
    for (const auto& v : sc.meshes[i.mesh].v) {
      Vec3 p = world(i, v.p);
      float s = station(p), d = lateral(p);
      peak = std::max(peak, p.y);
      if (s >= -83 && s <= -73 && d >= 1 && d <= 2.7f) work = std::min(work, p.y);
      if (s >= -83 && s <= -73 && d < 2.7f && p.y < 4.5f) ladderSide = std::min(ladderSide, 1 - d);
      if (p.y < 3.2f) {
        last = std::max(last, s);
        for (const auto& road : roads) {
          float gap = road.clear(p);
          low = std::min(low, gap);
          // The through lanes also have a second .24 m planter lip inside the plaza.
          if (s > -83 && p.y < .21f && std::abs(d) < 2) planter = std::min(planter, gap - .48f);
        }
      }
      if (v.mat == Leaves) {
        ++leaf;
        if (v.v == -65536.f) ++clipped;
        if (v.u >= 2) ++atlas;
        if (v.c.x > .65f && v.c.y < .35f && v.c.z > .36f) ++bracts;
      }
      if (v.mat == Bark) ++bark;
      if (v.mat == Sand) ++sand;
    }
    if (i.nearD) continue;
    if (bark && leaf && std::any_of(landscapeSolids().begin(), landscapeSolids().end(), [&](const auto& f) {
          return f.kind == LandscapeSolidKind::PalmTrunk && length(f.p - i.p) < .001f;
        })) {
      if (atlas) ++dates; else ++fans;
      if (std::abs(station(i.p) + 194) < .01f) imageCheck(sc, i, start, 423);
      if (station(i.p) > -90 && lateral(i.p) < -5) imageCheck(sc, i, late, 80, 144);
      if (station(i.p) > -90 && lateral(i.p) > 5) imageCheck(sc, i, late, 996, 182);
    }
    if (clipped && !bark) {
      ++boxes;
      if (std::abs(lateral(i.p)) < 2) hedgeTop = std::max(hedgeTop, peak);
    }
    if (clipped && bark) ++balls;
    if (leaf && bark && bracts && peak < 2) ++pink;
    if (leaf && sand && !bark) ++beds;
    if (bark && !leaf && std::abs(lateral(i.p)) < 1) ++shoots;
  }
  std::printf("fans %d dates %d shade %d boxes %d balls %d pink %d beds %d uprights %d side lamps %d\n",
              fans, dates, trees, boxes, balls, pink, beds, shoots, lamps);
  std::printf("fixture edge %.3f m, low mesh %.3f m (kerb %.3f m), ladder headroom %.3f m, last s %.3f, hedge top %.3f\n",
              fixtures, low, low-.24f, work, last, hedgeTop);
  std::printf("clearance behind divider planter lip %.3f m, ladder side %.3f m\n", planter, ladderSide);
  check(fans == 12 && dates == 4 && trees == 4 && lamps == 13, "real tree and lamp count");
  check(boxes == 66 && balls == 14 && pink == 8 && beds == 14 && shoots == 20, "real low planting count");
  check(fixtures > .24f && low > .24f && planter > 0 && planter < 1 && roads.size() > 25, "road and kerb");
  check(work > 4.5f && ladderSide > .02f && ladderSide < .2f && last < -48 &&
        hedgeTop > .84f && hedgeTop < .98f, "ladder, overrun and sightline");
}

void drive(const MapData& map) {
  Motion m;
  m.init(map);
  std::vector<Fixture> local;
  for (const auto& f : landscapeSolids()) if (site(f.p)) local.push_back(fixtureOf(f));
  check(local.size() == 33 && m.setFixtures(local) == local.size(), "no discarded contact fixtures");
  arrival::Drive driver;
  if (!driver.load(map) || !driver.start(m)) { check(false, "Street 110 route unavailable"); return; }
  float player = 999, traffic = 999, parked = 999;
  int ticks = 0, cars = 0;
  auto gap = [&](Pose pose, CarDims dims, float& best) {
    Vec3 f = forward(pose.yaw), r = right(pose.yaw);
    for (const auto& fx : local) {
      Vec3 d = fx.p - pose.p;
      float a = std::max(0.f, std::abs(dot(d, f)) - dims.length * .5f);
      float b = std::max(0.f, std::abs(dot(d, r)) - dims.width * .5f);
      best = std::min(best, std::hypot(a, b) - fx.radius);
    }
  };
  for (auto& car : m.parked()) gap(car.pose, carDims(car.style), parked);
  constexpr float dt = 1.f / 120;
  while (ticks < 45 * 120 && station(m.player().p) < -31) {
    m.step(dt, driver.step(m, dt));
    ++ticks;
    const auto& t = m.telemetry();
    if (t.hits || t.collided || !t.onRoad || m.fixtureStats().contacts) {
      check(false, "contact or off-road in J drive"); break;
    }
    gap(m.player(), {4.95f, 1.98f}, player);
    for (auto& car : m.traffic()) if (site(car.pose.p)) {
      gap(car.pose, carDims(car.style), traffic);
      ++cars;
    }
  }
  std::printf("J %.2f s to s %.2f, gaps (m) driver %.3f moving %.3f parked %.3f, %d traffic poses\n",
              ticks*dt, station(m.player().p), player, traffic, parked, cars);
  check(ticks > 1200 && station(m.player().p) >= -31 && cars > 0, "approach and traffic coverage");
  check(std::min({player, traffic, parked}) > 0, "vehicle envelope clearance");
}

// Use the portable renderer's actual view and shadow selection, without
// claiming GPU timings. No buildings or other layers in these counts.
void cost(const Scene& sc, const char* name) {
  std::vector<render::Bounds> bounds;
  for (auto& m : sc.meshes) bounds.push_back(render::bounds(m));
  std::vector<render::Placement> fixed;
  for (auto& i : sc.objects) fixed.push_back(render::place(i, bounds[i.mesh]));
  render::Visibility::sortByMesh(fixed);
  auto tris = [&](const render::DrawList& list) {
    size_t n = 0;
    for (auto b : list.batches) n += b.count * sc.meshes[b.mesh].i.size() / 3;
    return n;
  };
  std::printf("%s landscape triangles camera/combined shadows", name);
  for (View v : {start, early, late}) {
    Frame f;
    f.camera = {v.eye, v.yaw * .01745329252f, v.pitch * .01745329252f, 0, 25.471f * .01745329252f};
    render::Visibility lists;
    lists.collect(render::View(f, 1280, 720), fixed, {}, bounds);
    size_t shadows = 0;
    for (auto& layer : lists.shadows) shadows += tris(layer);
    std::printf(" %zu/%zu", tris(lists.opaque), shadows);
  }
  std::puts("");
}

void compare(MapData map, const Scene& sc) {
  // Remove the recognition cue in memory only. The generic tree_row tag
  // does not generate placements, so this isolates the replacement pass.
  for (auto& w : map.ways) if (w.id == 1041616154) w.id = -1;
  Scene plain;
  buildLandscape(plain, map);
  auto outside = [](const Scene& s) {
    std::vector<Instance> result;
    for (auto i : s.objects) if (i.nearD < 640 && !site(i.p)) result.push_back(i);
    return result;
  };
  auto a = outside(sc), b = outside(plain);
  check(std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const Instance& x, const Instance& y) {
    return x.mesh == y.mesh && length(x.p - y.p) == 0 && length(x.scale - y.scale) == 0 &&
           length(x.tint - y.tint) == 0 && x.yaw == y.yaw && x.pitch == y.pitch && x.roll == y.roll &&
           x.nearD == y.nearD && x.farD == y.farD;
  }), "unaffected placements");
  std::printf("generic %zu instances %zu bytes, unaffected %zu\n",
              plain.objects.size(), landscapeStats().meshBytes, a.size());
  cost(plain, "generic");
  cost(sc, "survey");
}
} // namespace

int main() {
  auto map = loadMap("assets/pearl.map");
  Scene sc;
  buildLandscape(sc, map);
  auto st = landscapeStats();
  std::printf("landscape %zu instances, %zu bytes, %zu trees, %zu palms\n", st.instances, st.meshBytes, st.trees, st.palms);
  check(st.instances <= 65000 && st.meshBytes < 35u * 1048576u && st.palms + st.trees >= 9900, "landscape budgets");
  palms(sc);
  planting(map, sc);
  drive(map);
  compare(map, sc);
  Vec3 reserved = point(-78.3f, .28f);
  landscapeAvoid({reserved});
  Scene avoided;
  buildLandscape(avoided, map);
  for (auto& i : avoided.objects) if (!i.nearD) {
    Vec3 p = i.p; p.y = 0;
    check(length(p - reserved) > 2, "parked car exclusion");
  }
  std::printf("check-marsapalms %d failures\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
