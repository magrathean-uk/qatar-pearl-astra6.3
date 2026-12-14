// Viva Bahriya roundabout entry race (docs/EntryRace.md). Mac arm64 -O2,
// key 2 seed 3201: car 885 spawned on circulating lane 419 18 m short of
// its line at 16.7 m/s while car 873 was 0.4 s from entering 6448 from
// lane 380. 885 could not stop before 23.85 m, inside 873's sweep, and
// the two held each other for good. Replays the 40 Hz Apple dump from
// t=534.5 s on the real lane graph at 120 Hz, injecting the three spawns
// through the real spawn speed fit. -DER_BASELINE builds against a
// pristine Motion.cpp (no hook) and expects the hold.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cstdlib>

namespace {
using namespace pearl;
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* why) { if (!ok) { std::printf("FAIL %s\n", why); ++failures; } }

// time, S = state (car already driving) or N = new spawn, then the dump's
// fields: id path next s speed acc yaw lat latTarget hl hw vScale T height
// x z decT waitingFor idle passId stoppedFor giveWay.
const char* kDump[] = {
    "534.500 S 780 381 6444 452.8374 8.80353 -2.157672 -1.36000 0.000000 0.000000 2.475000 0.990000 0.867947 1.57144 0.0000 776.75421 -220.378967 0.038333 855 0.000000 0 0.000000 0.000000",
    "534.500 S 855 6444 -1 5.8453 4.56610 2.066850 -0.41945 0.000000 0.000000 2.100000 0.900000 0.839074 1.63246 0.0000 753.11224 -231.459351 0.006667 0 0.000000 0 0.000000 0.000000",
    "534.500 S 880 377 6436 73.6753 18.54748 0.893985 1.74877 0.000000 0.000000 2.475000 0.990000 0.947803 1.79519 0.0000 821.00378 -192.856934 0.011667 0 0.000000 0 0.000000 0.000000",
    "534.500 S 873 380 6448 469.2802 6.87400 -0.593636 -1.22373 0.000000 0.000000 2.650000 0.975000 0.880936 1.47378 0.0000 758.21381 -222.795914 0.055000 0 0.000000 0 0.000000 0.000000",
    "534.500 S 816 381 6444 417.9687 14.06626 -2.470501 -1.36522 0.000000 0.000000 2.400000 0.925000 0.987138 1.46517 0.0000 811.13483 -214.763718 0.043333 780 0.000000 0 0.000000 0.000000",
    "534.525 N 885 419 6446 9.0934 16.74441 -9.500000 0.35723 0.000000 0.000000 2.475000 0.990000 0.946326 1.72565 0.0000 752.07153 -206.032150 0.090000 873 0.000000 0 0.000000 0.000000",
    "534.550 N 884 380 6448 401.1416 18.52257 0.552694 -1.36194 0.000000 0.000000 2.100000 0.900000 1.014148 1.18682 0.0000 824.63245 -208.476059 0.006667 0 0.000000 0 0.000000 0.000000",
    "534.925 N 886 376 6435 52.9062 16.83212 0.000000 1.74877 0.000000 0.000000 2.400000 0.925000 0.946807 1.59546 0.0000 800.03058 -200.084045 0.000000 0 0.000000 0 0.000000 0.000000",
    "536.150 S 889 376 6435 17.6953 14.70282 0.000000 1.40998 0.000000 0.000000 2.475000 0.990000 0.827033 1.47260 0.0000 765.15479 -202.451538 0.000000 0 0.000000 0 0.000000 0.000000",
};
struct Row { float t; char kind; Car c; };
Row parse(const char* line) {
  Row r{}; Car& c = r.c; unsigned id, wf, pass;
  float x, z;
  std::sscanf(line, "%f %c %u %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %u %f %u %f %f", &r.t, &r.kind, &id, &c.path,
              &c.nextConn, &c.s, &c.speed, &c.acc, &c.yaw, &c.lat, &c.latTarget, &c.hl, &c.hw, &c.vScale, &c.T, &c.h, &x, &z,
              &c.decT, &wf, &c.idle, &pass, &c.stoppedFor, &c.giveWay);
  c.id = id; c.waitingFor = wf; c.passId = pass; c.p = {x, z};
  return r;
}
// What trySpawn does for a chosen lane position: style from the footprint,
// lane speed scaled, then fitSpawnSpeed (which carries the hook).
Car spawnLike(Sim& s, const Car& d, bool fit = true) {
  Car c;  // only the fields trySpawn sets
  for (uint32_t st = 0; st < kCarStyles; ++st) {
    CarDims cd = carDims(st);
    if (std::fabs(cd.length * 0.5f - d.hl) < 1e-3f && std::fabs(cd.width * 0.5f - d.hw) < 1e-3f) c.style = st;
  }
  c.hl = d.hl; c.hw = d.hw; c.id = d.id; c.path = d.path; c.s = d.s; c.vScale = d.vScale; c.T = d.T; c.nextConn = d.nextConn;
  const auto at = sampleAt(s.paths[c.path], c.s);
  c.speed = s.paths[c.path].speed * c.vScale * 0.8f;
  c.p = at.p; c.yaw = yawOf(at.t); c.h = at.h;
  if (fit) s.fitSpawnSpeed(c);
  return c;
}
// The Mac spawn speed, read back from the dump's first state (one step of
// its acceleration later). On Linux fitSpawnSpeed's braking forecast caps
// 885 at 14.0 m/s against 873 (Apple did not), so the replay starts each
// spawn at the Mac speed and then applies only the new spawn rule.
Car spawnAsMac(Sim& s, const Car& d, float dt) {
  Car c = spawnLike(s, d, false);
  c.speed = d.speed - d.acc * dt;
#ifndef ER_BASELINE
  s.circleEntrySpawn(c);
#endif
  return c;
}
float overlap(const Car& a, const Car& b) {
  V2 n; float d;
  return satObb(mkObb(a.p, a.yaw, a.hl, a.hw), mkObb(b.p, b.yaw, b.hl, b.hw), n, d) ? d : 0.0f;
}
const Car* find(const Sim& s, uint32_t id) {
  for (const Car& c : s.cars) if (c.id == id) return &c;
  return nullptr;
}
struct Result { float held = 0, overlap = 0, spawn885 = 0, stand885 = 0, jump = 0, gain = 0; bool passed873 = false, passed885 = false; };

Result replay(Motion& m, float secs, const std::vector<const char*>& dump) {
  Sim& s = *m.m;
  s.cars.clear();
  std::vector<Row> rows;
  for (const char* l : dump) rows.push_back(parse(l));
  for (const Row& r : rows) s.nextId = std::max(s.nextId, r.c.id + 1);
  const float t0 = 534.5f, dt = 1.f / 120;
  std::vector<bool> in(rows.size(), false);
  std::unordered_map<uint32_t, V2> last;
  std::unordered_map<uint32_t, float> lastV;
  Controls hold; hold.brake = 1;
  Result res;
  for (int k = 0; k < int(secs * 120); ++k) {
    const float t = t0 + k * dt;
    for (size_t i = 0; i < rows.size(); ++i) {
      // A spawn joins one step before the dump shows it after its first step.
      const float join = rows[i].kind == 'N' ? rows[i].t - dt : rows[i].t;
      if (in[i] || t + 1e-4f < join) continue;
      in[i] = true;
      Car c = rows[i].kind == 'N' ? spawnAsMac(s, rows[i].c, dt) : rows[i].c;
      if (c.id == 885 && dump.size() > 2) {
        Car fitted = spawnLike(s, rows[i].c);
        std::printf("885 through this build's fitSpawnSpeed: %.2f m/s\n", fitted.speed);
        res.spawn885 = c.speed;
        std::printf("885 spawns at %.3f s on 419 s=%.2f at %.2f m/s (dump %.2f one step later)\n", t, c.s, c.speed, rows[i].c.speed);
      }
      s.cars.push_back(c);
    }
    m.step(dt, hold);
    if (dump.size() > 2 && k % 60 == 0 && k <= 360)
      for (const Car& c : s.cars) if (c.id == 873 || c.id == 885)
        std::printf("  t %.3f %u path %d s %.2f v %.2f acc %.2f wait %u\n", t + dt, c.id, c.path, c.s, c.speed, c.acc, c.waitingFor);
    for (const Car& c : s.cars) {
      // No car gains speed faster than the traffic model's 2.2 m/s² or moves
      // further in a step than its speed allows.
      if (last.count(c.id)) {
        res.gain = std::max(res.gain, (c.speed - lastV[c.id]) / dt);
        res.jump = std::max(res.jump, len(c.p - last[c.id]) - std::max(c.speed, lastV[c.id]) * dt - 0.02f);
      }
      last[c.id] = c.p; lastV[c.id] = c.speed;
      for (const Car& q : s.cars) if (q.id < c.id && len(q.p - c.p) < 8) res.overlap = std::max(res.overlap, overlap(c, q));
    }
    const Car *a = find(s, 873), *b = find(s, 885);
    if (a && a->path != 380 && a->path != 6448) res.passed873 = true;
    if (b && b->path != 419) res.passed885 = true;
    if (a && b && a->speed < 0.05f && b->speed < 0.05f) {
      res.held += dt;
      if (b->path == 419) res.stand885 = b->s;
    } else if (!(a && b && a->speed < 0.05f && b->speed < 0.05f)) {
      if (res.held < 30) res.held = 0;
    }
    if (b && b->path == 419 && b->speed < 0.05f) res.stand885 = b->s;
  }
  return res;
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  m.setTrafficDensity(0);
  m.setSeed(1);
  Sim& s = *m.m;
  // The Cruiser stands braked on the roundabout's central island, clear of
  // every lane and within 40 m of the site. On the Mac it queued on 381 from
  // t=548 s; a standing car at a turn end is despawned after 6 s idle when
  // the Cruiser is more than 40 m away, which would hide the hold.
  V2 centre{0, 0}; int n = 0;
  for (const Path& P_ : s.paths)
    if (P_.ring && !P_.conn) for (V2 p : P_.pts) if (len(p - V2{752, -215}) < 70) { centre = centre + p; ++n; }
  centre = centre * (1.0f / std::max(n, 1));
  float clear = 1e9f;
  for (const Path& P_ : s.paths) for (V2 p : P_.pts) clear = std::min(clear, len(p - centre));
  std::printf("Cruiser parked at %.1f,%.1f, %.1f m from the nearest lane point, %.1f m from 873's stand\n", centre.x, centre.z, clear,
              len(centre - V2{753.5f, -224.9f}));
  m.reset({centre.x, 0, centre.z}, 0);
  check(s.paths[6448].from == 380 && s.paths[6446].from == 419 && s.paths[6448].to == s.paths[6446].to &&
        s.paths[s.paths[6448].to].ring, "site topology changed");

  Result r = replay(m, 50, std::vector<const char*>(std::begin(kDump), std::end(kDump)));
  std::printf("replay from 534.5 s: mutual hold %.1f s, 885 stand %.2f m on 419, 873 through %d, 885 through %d, "
              "overlap %.3f m, peak gain %.2f m/s², jump %.3f m\n",
              r.held, r.stand885, r.passed873, r.passed885, r.overlap, r.gain, r.jump);
  check(r.overlap < 0.02f, "no body overlap");
  check(r.gain < 2.25f && r.jump < 0.01f, "no speeding up or jumping");
  // The same race with only the two drivers: 885 spawned anywhere the
  // spawner allows on 419 (s 3..12.2 m) at the Mac spawn speed, while 873 is
  // committed at 2.9..6 m before its turn or has just entered it.
  int locks = 0, bad = 0, runs = 0; float gain = 0, jump = 0;
  char a[256], b[256];
  for (float es : {466.3f, 467.8f, 469.4f, 472.3f})
    for (float bs : {3.f, 5.f, 7.f, 9.09f, 11.f, 12.f}) {
      std::snprintf(a, sizeof a, "534.500 S 873 380 6448 %.2f 6.874 -0.59 0 0 0 2.65 0.975 0.880936 1.47378 0 0 0 0.055 0 0 0 0 0", es);
      std::snprintf(b, sizeof b, "534.525 N 885 419 6446 %.2f 16.74441 -9.5 0 0 0 2.475 0.99 0.946326 1.72565 0 0 0 0 0 0 0 0 0", bs);
      const auto at = sampleAt(s.paths[380], es);
      std::snprintf(a, sizeof a, "534.500 S 873 380 6448 %.2f 6.874 -0.59 %.5f 0 0 2.65 0.975 0.880936 1.47378 %.3f %.3f %.3f 0.055 0 0 0 0 0", es,
                    yawOf(at.t), at.h, at.p.x, at.p.z);
      Result g = replay(m, 40, {a, b});
      ++runs; locks += g.held > 30; bad += g.overlap > 0.02f;
      gain = std::max(gain, g.gain); jump = std::max(jump, g.jump);
      if (g.held > 30) std::printf("  grid hold: 873 at %.1f on 380, 885 spawned at %.1f on 419\n", es, bs);
    }
  std::printf("pair grid: %d holds, %d overlaps, %d runs, peak gain %.2f m/s², jump %.3f m\n", locks, bad, runs, gain, jump);
  check(!bad && gain < 2.25f && jump < 0.01f, "pair grid: no overlap, speeding up or jumping");
#ifdef ER_BASELINE
  check(locks > 0, "baseline pair grid should hold somewhere");
  check(r.held > 30 && !r.passed873 && !r.passed885, "baseline should reproduce the Mac hold");
#else
  check(!locks, "pair grid: no mutual hold");
  check(r.held < 30 && r.passed873 && r.passed885, "873 and 885 both get through");
  check(r.spawn885 < 10.f, "885 spawns slow enough to give way at its line");
  check(r.stand885 == 0 || r.stand885 < 22.f, "885 stands no deeper than its give-way");

  // Spawn rule controls on the real site, against 873's dumped state.
  Row e = parse(kDump[3]), q = parse("534.525 N 885 419 6446 9.0934 16.74441 -9.5 0.35723 0 0 2.475 0.99 0.946326 1.72565 0 752.07 -206.03 0.09 0 0 0 0 0");
  check(e.c.id == 873, "dump row order");
  const float free = s.paths[419].speed * q.c.vScale * 0.8f;
  auto spawnWith = [&](std::vector<Car> others) { s.cars = others; return spawnLike(s, q.c).speed; };
  check(spawnWith({e.c}) < 10.f, "committed entrant: spawn capped");
  check(std::fabs(spawnWith({}) - free) < 1e-3f, "empty junction: lane speed kept");
  Car back = e.c; back.s -= 40; back.p = sampleAt(s.paths[380], back.s).p;
  check(std::fabs(spawnWith({back}) - free) < 1e-3f, "entrant 40 m back is not committed: lane speed kept");
  Car waiting = e.c; waiting.s = 466; waiting.speed = 0; waiting.p = sampleAt(s.paths[380], waiting.s).p;
  check(std::fabs(spawnWith({waiting}) - free) < 1e-3f, "entrant standing at its line: lane speed kept");
  Car in = e.c; in.path = 6448; in.s = 1; in.nextConn = -1; in.speed = 5; in.p = sampleAt(s.paths[6448], 1).p;
  check(spawnWith({in}) < 10.f, "entrant in the turn: spawn capped");
#endif
  std::printf(failures ? "EntryRaceTest FAILED\n" : "EntryRaceTest passed\n");
  return failures ? 1 : 0;
}
