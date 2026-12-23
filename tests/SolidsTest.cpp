// Contact supplied by the features themselves (Scene::barriers and Scene::rounds, src/SolidShapes.hpp) on the real map:
// clear of every lane, unnoticed by the drives, solid where it shows, and a list of near-road pieces that still have none.
// Run: bash tests/check-solids.sh. docs/Fixtures.md.
#include "ArrivalDrive.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include "MotionRoad.hpp"
#include "RenderScene.hpp"
#include "SolidShapes.hpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace pearl;
namespace {
constexpr float dt = 1.f / 120, HL = 2.475f, HW = .99f;
int failures = 0;
void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL: %s\n", what); ++failures; } }
float flat(Vec3 a) { return std::hypot(a.x, a.z); }
// Planar distance from p to ab. at is how far along it, 0 to 1.
float distance(Vec3 p, Vec3 a, Vec3 b, float* at = nullptr) {
  Vec3 d = b - a, q = p - a; d.y = q.y = 0;
  float l = dot(d, d), t = l > 0 ? std::clamp(dot(q, d) / l, 0.f, 1.f) : 0;
  if (at) *at = t;
  return length(q - d * t);
}
bool crosses(Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
  auto side = [](Vec3 p, Vec3 q, Vec3 r) { return (q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x); };
  return side(a, b, c) * side(a, b, d) < 0 && side(c, d, a) * side(c, d, b) < 0;
}
float between(Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
  if (crosses(a, b, c, d)) return 0;
  return std::min({distance(a, c, d), distance(b, c, d), distance(c, a, b), distance(d, a, b)});
}

// Places whose own code supplies the contact, and how many metres of bumper-height geometry (see gaps()) may still be
// open to a car there. Everything else is counted by layer. Lower a ceiling when a gap is closed. Never raise one for a
// new piece: give the piece its contact, or name it as open in docs/Fixtures.md. -1: not recorded yet, which fails.
struct Place { const char* name; Vec3 a, b; float radius, ceiling; };
const Place places[] = {
  {"Marina Way 30 passage", {-670.4f, 0, 602.8f}, {-661.4f, 0, 612.1f}, 9, -1},
  {"Via Marsa Arabia passage", marsa_span::point(-34, 0), marsa_span::point(-6, 0), 9, -1},
  {"Street 110 showroom", marsa_span::point(-119, 16), marsa_span::point(-143, 20), 7, -1},
  {"Medina Centrale galleries", {136, 0, 187}, {134, 0, 201}, 5, -1},
  {"Medina Centrale galleries", {104, 0, 196}, {107, 0, 182}, 5, -1},
  {"Marsa Malaz lodge", {-158, 0, -668}, {-150, 0, -653}, 7, -1},
  {"St Regis bridge", marsa_span::point(1, 0), marsa_span::point(187, 0), 10, -1},
  {"Porto Arabia entrance", {-1243.7f, 0, -157.2f}, {-1242.6f, 0, -143.6f}, 13, -1},
  {"Viva Bahriya garden", {723.945f, 0, -215.842f}, {723.945f, 0, -215.842f}, 23, -1},
  {"Boulevard frames", {-1113.95f, 0, -247.75f}, {-1113.95f, 0, -247.75f}, 3, -1},
  {"Boulevard frames", {-1051.74f, 0, -293.32f}, {-1051.74f, 0, -293.32f}, 3, -1},
  {"Boulevard frames", {-1032.64f, 0, -311.82f}, {-1032.64f, 0, -311.82f}, 3, -1},
  {"Boulevard frames", {-914, 0, -410}, {-914, 0, -410}, 3, -1},
  {"Corso Venezia piers", {-307.9f, 0, -953.3f}, {-287.5f, 0, -974}, 5, -1},
};
struct Layer { const char* name; float ceiling; size_t first = 0; };
Layer layers[] = {{"Districts elsewhere", -1}, {"Landmarks elsewhere", -1}, {"Landscape elsewhere", -1},
                  {"Street life and signs elsewhere", -1}};
const Place* placeAt(Vec3 p) {
  for (const Place& x : places) if (distance(p, x.a, x.b) <= x.radius) return &x;
  return nullptr;
}

// ---- 1. Clear of the lanes ----
// Motion measures how far a round fixture reaches into a lane or connector at its own deck and drops it. Walk every new
// wall face with such rounds. The largest radius that keeps them all is the clearance.
constexpr float kClear = .5f;  // the railing of the Via Marsa Arabia passage is the closest, .58 m from the mapped lane
void clearance(Motion& m, const std::vector<RoadBarrier>& walls, const std::vector<RoundSolid>& rounds) {
  auto rejected = [&](float margin, bool report) {
    std::vector<Fixture> probes;
    for (const RoadBarrier& w : walls) {
      int n = std::max(1, int(std::ceil(flat(w.b - w.a) / .25f)));
      for (int i = 0; i <= n; ++i) {
        float t = float(i) / n;
        Vec3 p = w.a + (w.b - w.a) * t;
        p.y = w.lowA + (w.lowB - w.lowA) * t + solid::kBury;
        probes.push_back({p, margin, 1});
      }
    }
    for (const RoundSolid& r : rounds) probes.push_back({r.p, r.radius + margin, 1});
    m.setFixtures(probes);
    const FixtureStats s = m.fixtureStats();
    check(!s.invalid && s.kept + s.inLane == probes.size(), "every contact is finite and within Motion's radius limit");
    if (report && s.inLane) {
      size_t k = 0; int shown = 0;
      for (const Fixture& f : probes) {
        if (k < m.fixtures().size() && length(m.fixtures()[k].p - f.p) == 0) { ++k; continue; }
        if (shown++ < 12) std::printf("  near a lane: %.2f %.2f %.2f\n", f.p.x, f.p.y, f.p.z);
      }
    }
    return s.inLane;
  };
  check(!rejected(kClear, true), "a new contact is too close to a lane or connector");
  float margin = kClear;
  while (margin < 1.5f && !rejected(margin + .02f, false)) margin += .02f;
  std::printf("New contacts %zu faces, %zu rounds, tested from %.2f m, clear to %.2f m of every lane and connector\n",
              walls.size(), rounds.size(), kClear, margin);
}

// ---- 2. The drives never notice ----
struct Trace { Pose end; float metres; int hits; uint64_t touched; };
Trace trace(const Motion& m) { return {m.player(), m.telemetry().odometer, m.telemetry().hits, m.fixtureStats().contacts}; }
bool same(const Trace& a, const Trace& b) {
  return length(a.end.p - b.end.p) == 0 && a.end.yaw == b.end.yaw && a.end.speed == b.end.speed && a.metres == b.metres &&
         a.hits == b.hits && !a.touched;
}
void drives(const MapData& map, Motion& with, Motion& bare) {
  std::ifstream file("assets/spawns.txt");
  int starts = 0;
  for (std::string line; std::getline(file, line);) {
    float x, z, bearing;
    if (line.empty() || line[0] == '#' || !(std::istringstream(line) >> x >> z >> bearing)) continue;
    ++starts;
    Trace t[2];
    int k = 0;
    for (Motion* m : {&with, &bare}) {
      m->reset({x, 0, z}, bearing * 3.14159265f / 180);
      for (int i = 0; i < 60 * 120; ++i) m->step(dt, m->autopilot());
      t[k++] = trace(*m);
    }
    std::printf("Start %d: %.1f m, %d hits, %s\n", starts, t[0].metres, t[0].hits, same(t[0], t[1]) ? "unchanged" : "CHANGED");
    check(same(t[0], t[1]), "a start is changed by the new contacts");
  }
  check(starts == 10, "ten starts");
  Trace t[2];
  int k = 0;
  for (Motion* m : {&with, &bare}) {  // through the passage and over the bridge
    arrival::Drive drive;
    check(drive.load(map) && drive.start(*m), "guided arrival");
    for (int i = 0; i < 150 * 120; ++i) m->step(dt, drive.step(*m, dt));
    t[k++] = trace(*m);
  }
  std::printf("Arrival: %.1f m, %d hits, %s\n", t[0].metres, t[0].hits, same(t[0], t[1]) ? "unchanged" : "CHANGED");
  check(same(t[0], t[1]) && t[0].metres > 400, "the guided arrival is changed by the new contacts");
}

// ---- 3. One drive into each kind of piece ----
// nose: metres from the start to the drawn face, along the heading. Traffic and the other layers' posts are left out.
struct Ram { const char* name; Vec3 from, heading; float nose; };
Ram across(const char* name, float s, float d, float side, float face) {
  return {name, marsa_span::point(s, d), marsa_span::across * side, std::abs(face - d)};
}
void rams(Motion& m) {
  const Ram list[] = {
    {"Marina Way 30 pier", {-667.78f, 0, 605.53f}, {0.71684f, 0, -0.69723f}, 5.630f},
    {"Marina Way 30 pier, west", {-664.78f, 0, 608.61f}, {-0.71684f, 0, 0.69723f}, 5.630f},
    {"Marina Way 30 shop", {-666.28f, 0, 607.07f}, {0.71684f, 0, -0.69723f}, 8.000f},
    {"Marina Way 30 shop, west", {-666.28f, 0, 607.07f}, {-0.71684f, 0, 0.69723f}, 8.000f},
    across("Marsa passage railing, north", -26, -.5f, -1, -5.55f),
    across("Marsa passage railing, south", -10, 1, 1, 6.87f),
    across("Marsa passage shop, north", -15.9f, -.5f, -1, -7.39f),
    across("Marsa passage shop, south", -15.9f, 1, 1, 8.71f),
    {"showroom west display", {-1064.41f, 0, -65.00f}, {-0.15989f, 0, 0.98713f}, 7.876f},
    {"showroom west return", {-1079.81f, 0, -56.45f}, {0.98713f, 0, 0.15989f}, 8.000f},
    {"Medina gallery, east", {126.25f, 0, 192.03f}, {0.97892f, 0, 0.20425f}, 8.000f},
    {"Medina gallery, west", {114.25f, 0, 190.22f}, {-0.98763f, 0, -0.15681f}, 8.000f},
    {"lodge balustrade, west", {-151.10f, 0, -671.29f}, {-0.99941f, 0, 0.03443f}, 6.815f},
    {"lodge balustrade, east", {-161.98f, 0, -649.88f}, {0.96432f, 0, -0.26473f}, 6.815f},
    across("St Regis pavilion", 47.82f, -2, 1, 5.94f), across("St Regis pavilion, north", 102, 2, -1, -5.94f),
    across("St Regis lamp", 40.59f, -2, 1, 5.805f), across("St Regis bollard", 44.09f, 2, -1, -5.672f),
    across("St Regis cabinet", 185.24f, -2, 1, 5.69f),
    {"Porto Arabia tower", {-1245.69f, 0, -136.24f}, {0.39218f, 0, -0.91989f}, 7.085f},
    {"Porto Arabia pool", {-1253.22f, 0, -153.01f}, {0.91517f, 0, -0.40307f}, 5.994f},
    {"Viva Bahriya pool", {714.02f, 0, -237.15f}, {0.80448f, 0, 0.59398f}, 6.000f},
    {"Viva Bahriya pool, east", {733.87f, 0, -194.53f}, {-0.80448f, 0, -0.59398f}, 6.000f},
    {"Boulevard frame 1", {-1118.64f, 0, -242.55f}, {0.67010f, 0, -0.74227f}, 6.829f},
    {"Boulevard frame 2", {-1057.30f, 0, -289.06f}, {0.79397f, 0, -0.60796f}, 6.829f},
    {"Boulevard frame 3", {-1037.70f, 0, -306.98f}, {0.72296f, 0, -0.69089f}, 6.829f},
    {"Boulevard frame 4", {-918.92f, 0, -405.02f}, {0.70328f, 0, -0.71091f}, 6.829f},
  };
  for (const Ram& r : list) {
    m.reset(r.from, std::atan2(r.heading.x, -r.heading.z));
    float reached = 0, impact = 0;
    for (int i = 0; i < 4 * 120; ++i) {
      Controls c;
      c.throttle = m.player().speed < 5.5f ? .6f : 0;
      m.step(dt, c);
      Vec3 d = m.player().p - r.from; d.y = 0;
      reached = std::max(reached, dot(d, r.heading) + HL);
      impact = std::max(impact, m.telemetry().impact);
    }
    bool stopped = m.telemetry().hits > 0 && std::abs(reached - r.nose) < .12f;
    std::printf("%-30s nose at %.2f of %.2f m, impact %.1f m/s%s\n", r.name, reached, r.nose, impact, stopped ? "" : "  <--");
    check(stopped, "the car does not stop at the drawn face");
  }
}

// ---- 4. Near-road pieces without contact ----
struct Block { Vec3 a, b; float radius, low, top; };
struct Cells {
  std::unordered_map<int64_t, std::vector<int>> bins;
  static constexpr float size = 8;
  static int64_t key(int x, int z) { return (int64_t(x) << 32) ^ int64_t(uint32_t(z)); }
  static int cell(float v) { return int(std::floor(v / size)); }
  void add(int id, Vec3 a, Vec3 b, float pad) {
    constexpr float h = size * .5f;
    for (int x = cell(std::min(a.x, b.x) - pad); x <= cell(std::max(a.x, b.x) + pad); ++x)
      for (int z = cell(std::min(a.z, b.z) - pad); z <= cell(std::max(a.z, b.z) + pad); ++z)
        if (distance({x * size + h, 0, z * size + h}, a, b) <= pad + h * 1.4143f) bins[key(x, z)].push_back(id);
  }
  const std::vector<int>* at(Vec3 p) const {
    auto i = bins.find(key(cell(p.x), cell(p.z)));
    return i == bins.end() ? nullptr : &i->second;
  }
};
struct Street { Vec3 a, b; float half; };
constexpr float kNear = 3;      // how far past the carriageway edge a slip off the road is likely to go
constexpr float kBumper = .4f;  // above the .25 m the car steps over, below the bonnet
constexpr float kGrain = .25f;

// Plants, water, paint on the road, cloth and spray give way. Trunks and hedge rounds have their own contact.
bool soft(const Vertex& v) {
  switch (v.mat) {
    case Leaves: case Bark: case Water: case Grass: case RoadMark: case Cloth: return true;
    case Paint: return v.u > 3290 && v.u < 3310;
    default: return false;
  }
}

void gaps(const MapData& map, const Scene& scene, const Motion& m) {
  std::vector<Street> streets;
  Cells roads, solids;
  constexpr float search = kNear + 3;
  for (const Way& w : map.ways) {
    if (!isDrivable(w)) continue;
    for (size_t i = 1; i < w.pts.size() + w.closed; ++i) {
      streets.push_back({w.pts[i - 1], w.pts[i % w.pts.size()], roadHalfWidth(w)});
      roads.add(int(streets.size() - 1), streets.back().a, streets.back().b, streets.back().half + search + 12);
    }
  }
  // Metres outside the nearest carriageway edge, and the point on that centreline a car would come from.
  auto road = [&](Vec3 p, Vec3& from) {
    float best = 1e9f;
    if (auto ids = roads.at(p)) for (int i : *ids) {
      float t, d = distance(p, streets[i].a, streets[i].b, &t) - streets[i].half;
      if (d < best) { best = d; from = streets[i].a + (streets[i].b - streets[i].a) * t; }
    }
    return best;
  };
  // Everything Motion can stop the car with. The mapped edges follow Motion::buildSolids, less what lies on a carriageway.
  std::vector<Block> blocks;
  auto block = [&](Block b) { blocks.push_back(b); solids.add(int(blocks.size() - 1), b.a, b.b, b.radius + HW + .2f); };
  auto mapped = [&](Vec3 a, Vec3 b) {
    int n = std::max(1, int(std::ceil(flat(b - a))));
    for (int i = 0; i < n; ++i) {
      Vec3 p = a + (b - a) * (float(i) / n), q = a + (b - a) * (float(i + 1) / n), from;
      if (road((p + q) * .5f, from) > -.3f) block({p, q, 0, -1.3f, 1.3f});
    }
  };
  for (const Way& w : map.ways) {
    std::string bar = w.get("barrier"), natural = w.get("natural");
    if (w.pts.size() == 1) {
      float r = natural == "tree" ? .4f : bar == "bollard" ? .2f : w.get("highway") == "street_lamp" ? .25f : 0;
      if (r > 0) block({w.pts[0], w.pts[0], r, -1.3f, 1.3f});
      continue;
    }
    bool house = w.closed && !w.get("building").empty() && w.get("building") != "roof";
    bool wall = bar == "wall" || bar == "fence" || bar == "hedge" || bar == "retaining_wall" || bar == "guard_rail" ||
                bar == "jersey_barrier" || bar == "city_wall";
    if (!house && !wall && natural != "coastline" && !(natural == "water" && w.closed)) continue;
    for (size_t i = 1; i < w.pts.size() + w.closed; ++i) mapped(w.pts[i - 1], w.pts[i % w.pts.size()]);
  }
  for (const RoadBarrier& b : scene.barriers)
    block({b.a, b.b, 0, std::min(b.lowA, b.lowB), std::max(b.a.y, b.b.y)});
  for (const Fixture& f : m.fixtures()) block({f.p, f.p, f.radius, f.p.y - 1.2f, f.p.y + f.height});
  // Straight off the road towards the piece: does anything stop the car by the time its nose is half a metre in?
  auto stopped = [&](Vec3 from, Vec3 p, float ground) {
    Vec3 d = p - from; d.y = 0;
    Vec3 to = p + unit(d) * .5f;
    int n = std::max(1, int(std::ceil(flat(to - from))));
    for (int i = 0; i <= n; ++i) if (auto ids = solids.at(from + (to - from) * (float(i) / n))) for (int id : *ids) {
      const Block& b = blocks[id];
      if (b.top > ground + .25f && b.low < ground + 1.95f && between(from, to, b.a, b.b) <= b.radius + HW * .9f) return true;
    }
    return false;
  };

  struct Total { float metres = 0; std::map<std::pair<int, int>, float> spots; };
  std::map<std::string, Total> totals;
  std::map<std::string, float> ceilings;
  for (const Place& p : places) { totals[p.name]; ceilings[p.name] = p.ceiling; }
  for (const Layer& l : layers) { totals[l.name]; ceilings[l.name] = l.ceiling; }
  std::vector<render::Bounds> bounds;
  for (const Mesh& mesh : scene.meshes) bounds.push_back(render::bounds(mesh));
  std::unordered_set<uint64_t> seen;
  size_t near = 0;
  for (size_t k = layers[0].first; k < scene.objects.size(); ++k) {
    const Instance& o = scene.objects[k];
    if (o.nearD > 0) continue;
    const Mesh& mesh = scene.meshes[o.mesh];
    // Most pieces are small. Drop those away from any road, and their upper parts, before looking at the triangles.
    const auto ball = render::place(o, bounds[o.mesh]).world;
    const bool small = ball.radius < 12;
    float floor = 0;
    if (small) {
      Vec3 from{};
      if (road(ball.centre, from) > search + ball.radius) continue;
      from.y = 0;
      floor = m.groundHeight(from, ball.centre.y - ball.radius);
    }
    const auto axes = render::rotation(o.yaw, o.pitch, o.roll);
    auto world = [&](Vec3 p) { return o.p + axes * Vec3{p.x * o.scale.x, p.y * o.scale.y, p.z * o.scale.z}; };
    size_t layer = 0;
    while (layer + 1 < std::size(layers) && k >= layers[layer + 1].first) ++layer;
    for (size_t i = 0; i + 2 < mesh.i.size(); i += 3) {
      const Vertex &u = mesh.v[mesh.i[i]], &v = mesh.v[mesh.i[i + 1]], &w = mesh.v[mesh.i[i + 2]];
      if (soft(u)) continue;
      const Vec3 t[3] = {world(u.p), world(v.p), world(w.p)};
      const float lo = std::min({t[0].y, t[1].y, t[2].y}), hi = std::max({t[0].y, t[1].y, t[2].y});
      if (small ? hi < floor - 1.5f || lo > floor + 2 : hi < -7 || lo > 14) continue;
      // A long wall can pass a road with its middle far away. Try the corners too.
      Vec3 from{}, best = (t[0] + t[1] + t[2]) / 3;
      float off = road(best, from);
      for (Vec3 p : t) { Vec3 f; if (float d = road(p, f); d < off) { off = d; from = f; } }
      if (off > search) continue;
      from.y = 0;
      const float ground = m.groundHeight(from, lo), level = ground + kBumper;
      if (lo >= level || hi < level) continue;
      Vec3 cut[2]; int n = 0;
      for (int e = 0; e < 3 && n < 2; ++e) {
        Vec3 a = t[e], b = t[(e + 1) % 3];
        if ((a.y < level) != (b.y < level)) cut[n++] = a + (b - a) * ((level - a.y) / (b.y - a.y));
      }
      if (n < 2) continue;
      const int steps = std::max(1, int(std::ceil(flat(cut[1] - cut[0]) / (kGrain * .5f))));
      for (int s = 0; s <= steps; ++s) {
        Vec3 p = cut[0] + (cut[1] - cut[0]) * (float(s) / steps), f;
        const float d = road(p, f);
        if (d <= .1f || d > kNear) continue;
        const uint64_t x = uint64_t(int64_t(std::floor(p.x / kGrain)) + (1 << 20)), z = uint64_t(int64_t(std::floor(p.z / kGrain)) + (1 << 20)),
                       y = uint64_t(int64_t(std::floor(level / 2)) + 64);
        if (!seen.insert((x << 40) | (z << 16) | y).second) continue;
        ++near;
        if (stopped(f, p, ground)) continue;
        const Place* place = placeAt(p);
        Total& total = totals[place ? place->name : layers[layer].name];
        total.metres += kGrain;
        total.spots[{int(std::floor(p.x / 12)), int(std::floor(p.z / 12))}] += kGrain;
      }
    }
  }
  std::printf("Bumper-height geometry within %.0f m of a carriageway: %.0f m\n", kNear, near * kGrain);
  for (auto& [name, total] : totals) {
    const float ceiling = ceilings[name];
    std::printf("%-32s open %.2f m, ceiling %.2f", name.c_str(), total.metres, ceiling);
    std::vector<std::pair<float, std::pair<int, int>>> worst;
    for (auto& [cell, metres] : total.spots) worst.push_back({metres, cell});
    std::sort(worst.rbegin(), worst.rend());
    for (size_t i = 0; i < std::min<size_t>(4, worst.size()); ++i)
      std::printf("%s%.1f m near %d, %d", i ? "; " : "  | ", worst[i].first, worst[i].second.first * 12 + 6, worst[i].second.second * 12 + 6);
    std::printf("\n");
    check(ceiling >= 0, "record the ceiling of this feature from the figure above");
    check(ceiling < 0 || total.metres <= ceiling + .001f, "a near-road piece has no contact: give it one, or name it as open");
  }
}
}  // namespace

int main() {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  MapData map = loadMap("assets/pearl.map");
  Scene scene;
  buildRoads(scene, map);
  const size_t roadWalls = scene.barriers.size();
  layers[0].first = scene.objects.size();
  buildDistricts(scene, map);
  layers[1].first = scene.objects.size();
  buildLandmarks(scene, map);
  layers[2].first = scene.objects.size();
  buildLandscape(scene, map);
  layers[3].first = scene.objects.size();
  buildStreetLife(scene, map);

  // Only the listed places. The walls of the older sites have checks of their own.
  std::vector<RoadBarrier> walls;
  for (size_t i = roadWalls; i < scene.barriers.size(); ++i)
    if (placeAt((scene.barriers[i].a + scene.barriers[i].b) * .5f)) walls.push_back(scene.barriers[i]);
  check(walls.size() > 150 && scene.rounds.size() > 180, "the features supply their contacts");
  std::vector<Fixture> rounds;
  for (const RoundSolid& r : scene.rounds) rounds.push_back({r.p, r.radius, r.height});

  Motion with, bare;
  with.init(map);
  bare.init(map);
  clearance(with, walls, scene.rounds);

  with.setRoadBarriers(scene.barriers);
  applyWorldFixtures(with, map, scene);
  check(worldFixtures(map, Scene{}).size() == worldFixtures(map).size() &&
        worldFixtures(map, scene).size() == worldFixtures(map).size() + scene.rounds.size(), "the scene adds its rounds and nothing else");
  gaps(map, scene, with);

  check(with.setRoadBarriers(walls) == walls.size() && with.setFixtures(rounds) == rounds.size(), "new contacts accepted");
  drives(map, with, bare);
  with.setTrafficDensity(0);
  rams(with);
  std::printf("%s, %d failures\n", failures ? "FAILED" : "ok", failures);
  return failures ? 1 : 0;
}
