// Compare the actual private candidate list and narrow phase with an exhaustive scan.
// Keep access local to this test, without exposing test hooks in the simulator.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cstdlib>
#ifdef PEARL_KEY1
#include "Map.hpp"
#include "World.hpp"
#include "WorldObstacles.hpp"
#include <ctime>
#include <fstream>
#include <sstream>
#endif

using namespace pearl;
namespace {
void check(bool ok, const char* what) {
  if (!ok) { std::fprintf(stderr, "FAIL: %s\n", what); std::exit(1); }
}

int poses = 0, pairs = 0, hits = 0, planar = 0;
void compare(Motion& m, const Obb& o) {
  auto& sim = *m.m;
  std::vector<int> ids{-1}, expected, actual;
  sim.fixtureCandidates(o, ids);
  check(std::is_sorted(ids.begin(), ids.end()) && std::adjacent_find(ids.begin(), ids.end()) == ids.end(),
        "duplicate or out-of-order candidate");
  auto hit = [&](int i) {
    V2 n, cp; float depth;
    return sim.fixtureHit(o, sim.fixtures[i], n, depth, cp);
  };
  for (int i = 0; i < int(sim.fixtures.size()); ++i) {
    if (hit(i)) expected.push_back(i);
    // Independent planar reference, including tangency and fixtures on other decks.
    const auto& f = sim.fixtures[i];
    double dx = double(f.p.x) - o.c.x, dz = double(f.p.z) - o.c.z;
    double u = std::max(0., std::abs(dx * o.f.x + dz * o.f.z) - o.hl);
    double v = std::max(0., std::abs(dx * o.r.x + dz * o.r.z) - o.hw);
    if (u*u + v*v <= double(f.radius) * f.radius) {
      ++planar;
      check(std::binary_search(ids.begin(), ids.end(), i), "lost planar overlap");
    }
  }
  for (int i : ids) {
    check(i >= 0 && i < int(sim.fixtures.size()), "bad candidate index");
    if (hit(i)) actual.push_back(i);
  }
  check(actual == expected, "ordered contact set differs from exhaustive scan");
  ++poses; pairs += int(sim.fixtures.size()); hits += int(actual.size());
}

void sweep(Motion& m) {
  // Straddle signed cell boundaries, including corners extending beyond half-length + radius.
  for (float seam : {-2960.f, -8.f, 0.f, 8.f, 1032.f}) for (int axis : {0, 1})
    for (float sign : {-1.f, 1.f}) for (float r : {.0101f, .22f, 1.7f, 3.f}) {
      float edge = seam + sign * .002f;
      float centre = edge - sign * (std::hypot(HL, HW) + r - .003f);
      V2 c = axis ? V2{seam, centre} : V2{centre, seam};
      Vec3 p = axis ? Vec3{seam, 0, edge} : Vec3{edge, 0, seam};
      m.setFixtures({{p, r}}, true);
      int before = hits;
      compare(m, mkObb(c, axis ? std::atan2(HW, HL) : std::atan2(HL, HW), HL, HW));
      check(hits == before + 1, "expected seam-crossing corner contact");
    }

  for (V2 c : {V2{0, 0}, V2{-8.0001f, 7.9999f}, V2{-383.2f, -757.8f}, V2{2960, -1032}}) {
    for (int degree = 0; degree < 360; ++degree) {
      Obb o = mkObb(c, degree * (PI / 180), HL, HW);
      std::vector<Fixture> fs;
      for (float r : {.0101f, .2f, .75f, 3.f}) for (float a : {1.f, -1.f}) for (float b : {1.f, -1.f}) {
        V2 corner = c + o.f * (a * HL) + o.r * (b * HW);
        for (float angle : {0.f, .2f, PI/4, 1.3f, PI/2}) {
          V2 normal = o.f * (a * std::cos(angle)) + o.r * (b * std::sin(angle));
          for (float offset : {-.001f, 0.f, .001f}) {
            V2 p = corner + normal * (r + offset);
            fs.push_back({{p.x, 0, p.z}, r});
          }
        }
        V2 face = c + o.f * (a * (HL + .99f * r)) + o.r * (b * HW * .7f);
        fs.push_back({{face.x, 0, face.z}, r});
        fs.push_back({{face.x, 4, face.z}, r});
      }
      m.setFixtures(fs, true);
      compare(m, o);
    }
  }
}

void dense(Motion& m) {
  // Distinct IDs at the same position must all survive, even above the route's 48-pair budget.
  std::vector<Fixture> fs(96, {{1.1f, 0, 0}, .25f});
  for (int i = 0; i < 256; ++i) fs.push_back({{3.5f, 0, i * .01f}, .1f});
  fs.push_back({{30, 0, 30}, 3.f}); // global search radius covers the decoys, individual radii do not
  m.setFixtures(fs, true);
  m.reset({}, 0);
  int before = hits;
  compare(m, mkObb({}, 0, HL, HW));
  check(hits == before + 96, "truncated dense overlap");
  m.step(.004f, {});
  const auto& stats = m.fixtureStats();
  check(stats.passes == 2 && stats.maxPairs == 96 && stats.pairTests == 96 && stats.contacts == 1,
        "dense contact or pair accounting");
  // One planar miss at a rounded corner and one wrong-deck overlap still cost two narrow tests.
  m.setFixtures({{{1.18f, 0, 2.66f}, .2f}, {{0, 5, 0}, .2f}}, true);
  m.reset({}, 0);
  m.step(.004f, {});
  check(stats.passes == 1 && stats.pairTests == 2 && stats.maxPairs == 2 && !stats.contacts,
        "misses must count towards pair totals");
  m.setFixtures({}, true);
  compare(m, mkObb({}, 0, HL, HW));
}

#ifdef PEARL_KEY1
// Optional real-map replay. Sample the end of each 120 Hz step, without changing
// Motion's internal substepping or the official check's independent pass counters.
void key1() {
  MapData map = loadMap("assets/pearl.map");
  Motion m;
  m.init(map);
  { Scene scene; buildLandscape(scene, map); }
  check(applyWorldFixtures(m, map) > 1000, "missing world fixtures");
  std::ifstream spawns("assets/spawns.txt");
  std::string line;
  while (std::getline(spawns, line) && (line.empty() || line[0] == '#')) {}
  float x, z, bearing;
  check(bool(std::istringstream(line) >> x >> z >> bearing), "missing Key 1");
  m.reset({x, 0, z}, bearing * (PI / 180));
  auto& sim = *m.m;
  struct Sample { Obb box; float y, slope; };
  std::vector<Sample> samples;
  std::vector<int> ids, peak;
  Obb worst{};
  int before = hits;
  for (int step = 0; step < 75 * 120; ++step) {
    m.step(1.f / 120, m.autopilot());
    Obb o = mkObb(sim.P.p, sim.P.yaw, HL, HW);
    samples.push_back({o, sim.P.y, sim.P.slope});
    compare(m, o);
    sim.fixGrid.query(o.c, HL + sim.fixMaxR, ids);
    if (ids.size() > peak.size()) { peak = ids; worst = o; }
  }
  float nearest = 1e9f;
  for (int id : peak) {
    const auto& f = sim.fixtures[id];
    nearest = std::min(nearest, len(xz(f.p) - worst.c) - f.radius);
  }
  sim.fixtureCandidates(worst, ids);
  std::printf("Key 1: %zu poses x %zu fixtures, %d exhaustive contacts. Old peak at (%.3f, %.3f): "
              "%zu -> %zu candidates, nearest fixture edge %.3f m from centre, max radius %.3f m\n",
              samples.size(), sim.fixtures.size(), hits - before, worst.c.x, worst.c.z,
              peak.size(), ids.size(), nearest, sim.fixMaxR);

  // Time both queries plus every resulting circle test on identical samples.
  std::vector<double> times[2];
  constexpr int repeats = 20;
  for (int trial = 0; trial < 7; ++trial) for (int turn = 0; turn < 2; ++turn) {
    int filtered = (trial + turn) % 2, contacts = 0;
    auto start = std::clock();
    for (int rep = 0; rep < repeats; ++rep) for (const Sample& s : samples) {
      sim.P.y = s.y; sim.P.slope = s.slope;
      if (filtered) sim.fixtureCandidates(s.box, ids);
      else sim.fixGrid.query(s.box.c, HL + sim.fixMaxR, ids);
      for (int id : ids) {
        V2 n, cp; float depth;
        if (sim.fixtureHit(s.box, sim.fixtures[id], n, depth, cp)) ++contacts;
      }
    }
    double cpu = double(std::clock() - start) / CLOCKS_PER_SEC;
    times[filtered].push_back(cpu * 1e9 / (repeats * samples.size()));
    check(contacts == repeats * (hits - before), "replay contact count");
  }
  for (auto& t : times) std::sort(t.begin(), t.end());
  std::printf("Key 1: median CPU ns/query including narrow tests, old %.1f, filtered %.1f\n", times[0][3], times[1][3]);
}
#endif
}  // namespace

int main() {
  Motion m;
  m.init({});
  sweep(m);
  dense(m);
  std::printf("Synthetic: %d poses, %d exhaustive tests, %d planar overlaps, %d ordered contacts\n", poses, pairs, planar, hits);
#ifdef PEARL_KEY1
  key1();
#endif
  std::puts("fixturecandidates: ok");
}
