// Sealed roundabout lanes at Al Safliya by the Pearl entrance clock
// (docs/RingAccess.md): the lane graph, then the real drive with and without
// the trap guard.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <fstream>
#include <map>
#include <set>
#include <sstream>
using namespace pearl;

namespace {
using Sim = Motion::Impl;
int failures = 0;
void check(bool ok, const char* why) {
  if (!ok) { std::printf("FAIL %s\n", why); ++failures; }
}
const V2 kClock{-1170, -107};

bool nearClock(const Path& P, float r) {
  for (V2 q : P.pts) if (len(q - kClock) < r) return true;
  return false;
}

void graph(Motion& m) {
  auto& s = *m.m;
  s.buildRingAccess();
  const int n = int(s.paths.size());
  int sealed = 0, trapped = 0, forks = 0, mainTrap = 0; float lanes = 0;
  for (int p = 0; p < n; p++) {
    const Path& P = s.paths[p];
    sealed += s.ringSealed[p];
    if (!s.ringTrap[p]) continue;
    trapped++; if (!P.conn) lanes += P.len; mainTrap += s.mainNet[p];
    std::printf("trap %d %s ring=%d sealed=%d len=%.1f main=%d at (%.1f,%.1f)\n", p, P.conn ? "conn" : "lane", int(P.ring),
                int(s.ringSealed[p]), P.len, int(s.mainNet[p]), P.pts[0].x, P.pts[0].z);
  }
  for (int p = 0; p < n; p++) if (s.ringAccessFork(p)) {
    forks++;
    std::printf("fork %d at (%.1f,%.1f) nexts", p, s.paths[p].pts.back().x, s.paths[p].pts.back().z);
    for (int c : s.paths[p].nexts) std::printf(" %d%s", c, s.ringTrap[c] ? "(trap)" : "");
    std::printf("\n");
  }
  std::printf("graph paths=%d sealed=%d trapped=%d trapped-lane-metres=%.1f trapped-in-mainNet=%d gated-forks=%d\n",
              n, sealed, trapped, lanes, mainTrap, forks);
  // The Al Safliya inside lane and its ring connectors are sealed.
  for (int p : {185, 187, 189, 4562, 4564, 4566, 4568, 4570, 5998, 6001, 6004, 6009, 8308, 6184, 12364, 6133})
    check(p < n && s.ringSealed[p] && s.paths[p].ring && nearClock(s.paths[p], 30), "Al Safliya inside lane not sealed");
  // Their outside lane and every exit are open.
  for (int p : {186, 188, 190, 4563, 4565, 4567, 4569, 4571, 6003, 6008, 6183, 6132, 255})
    check(p < n && !s.ringTrap[p], "open lane marked trapped");
  // The entry lane the pilot uses stays in mainNet: only traffic is guarded.
  check(s.ringTrap[254] && s.ringTrap[6000] && s.mainNet[254], "entry lane 254");
  // Sealed sets consist only of ring paths whose successors stay inside.
  for (int p = 0; p < n; p++) if (s.ringSealed[p]) {
    check(s.paths[p].ring, "sealed non-ring path");
    if (s.paths[p].conn) check(s.ringSealed[s.paths[p].to], "sealed connector leaves");
    else for (int c : s.paths[p].nexts) check(s.ringSealed[c], "sealed lane has an exit");
  }
}

// The reported state at t = 105.9 s: the Cruiser at the Al Safliya give-way
// line on lane 254 (s 106, next 6000) and seven cars circulating the inside
// lane. No car can leave that lane, so the entry stays full.
float replay(Motion& m, bool off, int& stillSealed) {
  auto& s = *m.m;
  s.ringAccessOff = off;
  m.setSeed(3201);
  const Path& in = s.paths[254];
  Smp at = sampleAt(in, 106);
  m.reset({at.p.x, 0, at.p.z}, yawOf(at.t));
  s.cars.clear();
  std::vector<uint32_t> ids;
  for (int lane : {185, 187, 189, 4562, 4566, 4568, 4570}) {
    const Path& P = s.paths[lane];
    Sim::Car c; c.style = 0; c.hl = kDims[0].length * 0.5f; c.hw = kDims[0].width * 0.5f;
    c.id = s.nextId++; c.path = lane; c.s = P.len * 0.5f; c.vScale = 1; c.T = 1.4f;
    c.nextConn = P.nexts.front(); c.speed = 3;
    Smp q = sampleAt(P, c.s); c.p = q.p; c.yaw = yawOf(q.t); c.h = q.h;
    s.cars.push_back(c); ids.push_back(c.id);
  }
  float held = 0, longest = 0;
  for (int i = 1; i <= 120 * 150; i++) {
    m.step(1.f / 120, m.autopilot());
    held = std::fabs(m.player().speed) < .3f ? held + 1.f / 120 : 0;
    longest = std::max(longest, held);
  }
  stillSealed = 0;
  for (const auto& c : s.cars) if (std::find(ids.begin(), ids.end(), c.id) != ids.end() && s.ringSealed[c.path]) stillSealed++;
  std::printf("replay %s held=%.1fs of 150s ring-cars-still-circulating=%d/7 ringCap(6000)=%d\n", off ? "baseline" : "guarded",
              longest, stillSealed, s.ringCap[6000]);
  s.ringAccessOff = false;
  return longest;
}

// Occupancy is measured only on cars seen arriving on a sealed path during the drive (entry or mid-drive spawn),
// never on cars the reset populated there: peak at once, car-seconds, and the longest distance one of them drove on
// the Al Safliya sealed loop (a full loop length proves it circulated with no way out).
struct DriveOut { float longest = 0, held = 0, odo = 0; int hits = 0, entered = 0, spawned = 0, onSealed = 0, peak = 0, arrived = 0; double fleet = 0;
                  float passAt = -1, fill = 0, dwell = 0, lap = 0; };
float clockLoop(const Sim& s) {
  float l = 0;
  for (int p = 0; p < int(s.paths.size()); p++) if (s.ringSealed[p] && nearClock(s.paths[p], 60)) l += s.paths[p].len;
  return l;
}

DriveOut drive(Motion& m, int key, int seconds, uint32_t seed, bool off) {
  std::ifstream starts("assets/spawns.txt");
  Vec3 x{}; float yaw = 0; int row = 0; const int startRow = key ? key : 10;
  for (std::string line; std::getline(starts, line);) {
    if (line.empty() || line.front() == '#') continue;
    if (++row == startRow) { std::istringstream(line) >> x.x >> x.z >> yaw; break; }
  }
  m.setSeed(seed);
  auto& s = *m.m;
  s.ringAccessOff = off;
  s.buildRingAccess();
  m.reset(x, yaw * float(PI / 180));
  DriveOut o; int held = 0; bool close = false; double want = 0;
  std::set<uint32_t> seen, sealedIds, witnessed; std::map<uint32_t, V2> last; std::map<uint32_t, float> metres;
  for (const auto& c : s.cars) { seen.insert(c.id); if (s.ringSealed[c.path]) { sealedIds.insert(c.id); o.spawned++; } }
  for (int i = 1; i <= 120 * seconds; i++) {
    auto ctl = m.autopilot();
    m.step(1.f / 120, ctl);
    auto p = m.player();
    held = std::fabs(p.speed) < .3f ? held + 1 : 0;
    o.longest = std::max(o.longest, held / 120.f);
    V2 q{p.p.x, p.p.z};
    if (len(q - kClock) < 30) close = true;
    if (close && o.passAt < 0 && len(q - kClock) > 80) o.passAt = i / 120.f;
    o.fleet += double(s.cars.size());
    if (i % 48 == 0) want += double(std::min(Sim::kFleetLimit, int(s.nearLen / 110.0f * s.density))) * 48;
    for (const auto& c : s.cars) {
      bool fresh = seen.insert(c.id).second;
      if (s.ringSealed[c.path] && sealedIds.insert(c.id).second) { (fresh ? o.spawned : o.entered)++; witnessed.insert(c.id); }
    }
    int now = 0;
    for (const auto& c : s.cars) {
      if (!witnessed.count(c.id) || !s.ringSealed[c.path] || !nearClock(s.paths[c.path], 60)) { last.erase(c.id); continue; }
      now++;
      if (auto it = last.find(c.id); it != last.end()) o.lap = std::max(o.lap, metres[c.id] += len(c.p - it->second));
      last[c.id] = c.p;
    }
    o.peak = std::max(o.peak, now); o.dwell += now / 120.f;
  }
  for (const auto& c : s.cars) o.onSealed += s.ringSealed[c.path];
  o.arrived = int(witnessed.size());
  o.fleet /= 120.0 * seconds; o.fill = float(o.fleet / (want / (120.0 * seconds)));
  o.odo = m.telemetry().odometer; o.hits = m.telemetry().hits;
  std::printf("drive key=%d seed=%u %s %ds odo=%.1fm hits=%d longest-hold=%.1fs clock-passed=%.1fs fleet=%.1f fill=%.3f sealed-entries=%d sealed-spawns=%d on-sealed-end=%d witnessed-arrivals=%d on-loop peak=%d car-s=%.1f longest-run=%.1fm of loop %.1fm\n",
              key, seed, off ? "baseline" : "guarded", seconds, o.odo, o.hits, o.longest, o.passAt, o.fleet, o.fill, o.entered, o.spawned, o.onSealed,
              o.arrived, o.peak, o.dwell, o.lap, clockLoop(s));
  s.ringAccessOff = false;
  return o;
}

// A deterministic encounter on the gated fork (lanes 249 and 250, the exit of
// the small ring west of the clock: 6126/6127 into 254 is trapped, 6129/6130
// stays on that ring). No natural traffic (density 0). The cars ahead of the
// Cruiser make their turn at the fork through the real chooseRandom, hook
// included, each with an RNG state pinned to a draw that sends the unguarded
// choice into 254. Guarded, the same draws must keep to the open turn.
Rng pinned(Sim& s, int fork, int k) {
  const bool was = s.ringAccessOff; const Rng saved = s.rng; Rng out{};
  s.ringAccessOff = true;
  for (uint64_t st = 1, found = 0;; st++) {
    s.rng.s = st * 0x9E3779B97F4A7C15ull; out = s.rng;
    if (s.ringTrap[s.chooseRandom(fork)] && int(found++) == k) break;
  }
  s.ringAccessOff = was; s.rng = saved;
  return out;
}
int drawAt(Sim& s, int fork, const Rng& r) { const Rng saved = s.rng; s.rng = r; int c = s.chooseRandom(fork); s.rng = saved; return c; }

constexpr int kStream = 12;
struct Meet { float held = 0, passAt = -1; int trapTurns = 0, sealed = 0, peak = 0, hits = 0; bool via254 = false; };
Meet encounter(Motion& m, uint32_t seed, bool off) {
  auto& s = *m.m;
  m.setTrafficDensity(0); m.setSeed(seed);
  s.ringAccessOff = off; s.buildRingAccess();
  Smp at = sampleAt(s.paths[246], 10);
  m.reset({at.p.x, 0, at.p.z}, yawOf(at.t));
  s.cars.clear();
  std::vector<uint32_t> ids; std::vector<int> drawn; int k = 0; Meet o;
  auto ours = [&](uint32_t id) { return std::count(ids.begin(), ids.end(), id) > 0; };
  auto turn = [&](Sim::Car& c) {
    c.nextConn = drawAt(s, c.path, pinned(s, c.path, k++));
    o.trapTurns += s.ringTrap[c.nextConn];
    drawn.push_back(int(c.id));
  };
  // A stream of kStream cars joins lane 249 or 250 at s 4 every 2.5 s while
  // the Cruiser waits 40 s on lane 246, then the pilot drives for 150 s.
  bool close = false; float held = 0;
  for (int i = 1; i <= 120 * 190; i++) {
    if (i % 300 == 0 && int(ids.size()) < kStream) {
      const int lane = 249 + int(ids.size() % 2); const Path& P = s.paths[lane];
      Sim::Car c; c.style = 0; c.hl = kDims[0].length * 0.5f; c.hw = kDims[0].width * 0.5f;
      c.id = s.nextId++; c.path = lane; c.s = 4; c.vScale = .85f + .05f * float(ids.size() % 5); c.T = 1.4f; c.speed = 6;
      Smp q = sampleAt(P, c.s); c.p = q.p; c.yaw = yawOf(q.t); c.h = q.h;
      turn(c); s.cars.push_back(c); ids.push_back(c.id);
    }
    for (auto& c : s.cars)
      if ((c.path == 249 || c.path == 250) && ours(c.id) && !std::count(drawn.begin(), drawn.end(), int(c.id))) turn(c);
    Controls ctl = m.autopilot();
    if (i <= 120 * 40) ctl = Controls{0, 1, 0, true};
    m.step(1.f / 120, ctl);
    auto p = m.player(); V2 q{p.p.x, p.p.z};
    if (i > 120 * 40) { held = std::fabs(p.speed) < .3f ? held + 1.f / 120 : 0; o.held = std::max(o.held, held); }
    o.via254 = o.via254 || s.onPath(254, q).dist < 2.5f;
    if (len(q - kClock) < 30) close = true;
    if (close && o.passAt < 0 && len(q - kClock) > 80) o.passAt = i / 120.f - 40;
    int now = 0; for (const auto& c : s.cars) now += ours(c.id) && s.ringSealed[c.path];
    o.peak = std::max(o.peak, now);
  }
  for (const auto& c : s.cars) o.sealed += ours(c.id) && s.ringSealed[c.path];
  o.hits = m.telemetry().hits;
  std::printf("encounter seed=%u %s turns=%d trapped-turns=%d cruiser-on-254=%d longest-hold=%.1fs clock-passed=%.1fs ours-on-sealed peak=%d end=%d/%d hits=%d\n",
              seed, off ? "baseline" : "guarded", k, o.trapTurns, int(o.via254), o.held, o.passAt, o.peak, o.sealed, kStream, o.hits);
  s.ringAccessOff = false; m.setTrafficDensity(1);
  return o;
}

// Every draw value at the fork, not one seed's: over 512 RNG states the
// unguarded choice reaches the trap for its weight share, the guarded never.
void draws(Motion& m) {
  auto& s = *m.m; s.buildRingAccess();
  int trapOff = 0, trapOn = 0; const Rng saved = s.rng;
  for (int fork : {249, 250}) for (uint64_t st = 1; st <= 512; st++) {
    Rng r{}; r.s = st * 0x9E3779B97F4A7C15ull;
    s.ringAccessOff = true; trapOff += s.ringTrap[drawAt(s, fork, r)];
    s.ringAccessOff = false; trapOn += s.ringTrap[drawAt(s, fork, r)];
  }
  s.rng = saved;
  std::printf("fork draws 2x512: unguarded into 254 %d, guarded %d\n", trapOff, trapOn);
  check(trapOff > 300 && trapOff < 724 && trapOn == 0, "fork draw shares");
}
}  // namespace

int main(int argc, char** argv) {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  m.setTrafficDensity(1);
  std::string mode = argc > 1 ? argv[1] : "check";
  if (mode == "drive") {
    // drive key seconds seed [baseline]
    drive(m, std::atoi(argv[2]), std::atoi(argv[3]), uint32_t(std::strtoul(argv[4], nullptr, 10)), argc > 5);
    return 0;
  }
  if (mode == "sweep") {
    // sweep seconds seed... : key 0 (Al Safliya) and key 1 (control) both ways
    int sec = std::atoi(argv[2]);
    for (int a = 3; a < argc; a++) for (int key : {0, 1}) for (bool off : {true, false})
      drive(m, key, sec, uint32_t(std::strtoul(argv[a], nullptr, 10)), off);
    return 0;
  }
  if (mode == "encounter") {
    draws(m);
    for (uint32_t seed : {17u, 3201u}) for (bool off : {true, false}) encounter(m, seed, off);
    return failures;
  }
  graph(m);
  draws(m);
  // The original fault as a fixed encounter, under two seeds (no natural traffic).
  for (uint32_t seed : {17u, 3201u}) {
    Meet b = encounter(m, seed, true), g = encounter(m, seed, false);
    check(b.trapTurns == kStream && b.via254 && b.passAt < 0 && b.held > 100 && b.sealed >= 5, "encounter baseline did not jam at the clock");
    check(g.trapTurns == 0 && g.via254 && g.passAt > 0 && g.peak == 0 && g.hits == 0 && b.hits == 0, "encounter guarded did not clear the clock");
  }
  int base0 = 0, fix0 = 0;
  float baseHeld = replay(m, true, base0), fixHeld = replay(m, false, fix0);
  check(baseHeld > 140 && base0 == 7, "replay did not reproduce the sealed-lane hold");
  check(fixHeld > 140 && fix0 == 7, "guard changed cars already circulating");
  // Regression on the reported start: the Pearl entrance clock under seed 3201.
  DriveOut base = drive(m, 0, 240, 3201, true);
  DriveOut fix = drive(m, 0, 240, 3201, false);
  check(fix.entered == 0 && fix.spawned == 0 && fix.onSealed == 0, "traffic entered a sealed lane");
  check(fix.passAt > 0, "pilot did not get past the clock");
  check(fix.hits == 0, "player hits");
  check(fix.fill > 0.95 * base.fill, "traffic volume dropped");
  // Seed 17 from the same start. Which natural draw jams at the clock shifts
  // with traffic changes (docs/RingAccess.md), so the jam is only reported
  // here; the fixed encounter above is the witness, including the cars still
  // on the sealed lane at its end.
  DriveOut base17 = drive(m, 0, 240, 17, true);
  DriveOut fix17 = drive(m, 0, 240, 17, false);
  // Negative control: in at least one baseline draw a car is seen arriving on a
  // sealed path during the drive (entry or mid-drive spawn, not populated by the
  // reset) and one such car drives at least a full Al Safliya loop on it, so it
  // circulated with no way out. Whether it is still there at the end depends on
  // when the pilot leaves it 300 m behind, so the end count is only reported.
  const float loop = clockLoop(*m.m);
  auto trapped = [&](const DriveOut& o) { return o.arrived > 0 && o.peak > 0 && o.lap >= loop; };
  check(loop > 50 && (trapped(base) || trapped(base17)), "neither baseline draw reached the sealed lane (negative control lost)");
  check(fix17.passAt > 0 && fix17.entered + fix17.spawned == 0 && fix17.hits == 0, "seed 17 guarded drive");
  check(fix17.fill > 0.95 * base17.fill, "seed 17 traffic volume dropped");
  std::printf("%s\n", failures ? "ringaccess FAIL" : "ringaccess ok");
  return failures ? 1 : 0;
}
