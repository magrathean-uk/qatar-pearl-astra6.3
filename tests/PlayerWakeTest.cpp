// PlayerWake (docs/PlayerWake.md): the Cruiser's straight look-ahead ghosts
// against a turning car the pilot already waits on. Portable C++26, lane test.
// Built with -fno-access-control (as PassCreepTest) to read and stage Motion::Impl state.
//   playerwake            incident start 7 / 3201 trace, controls and drives; prints PLAYERWAKE PASS/FAIL
//   playerwake trace      the same, plus the Cruiser once a second from 10 s (odometer, speed, wait)
// Built with -DPEARL_PLAYERWAKE_OFF the same program measures the stock rule (side by side; the phantom stop must
// still be there, else the witness is lost).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#define EXITRELEASE_LIBRARY
#include "Motion.cpp"
#include "ExitReleaseTest.cpp"
using namespace pearl;
using Sim = Motion::Impl;

namespace {
#ifdef PEARL_PLAYERWAKE_OFF
constexpr bool kOn = false;
#else
constexpr bool kOn = true;
#endif
constexpr uint32_t kTurning = 20;  // the turning car of the incident trace (test only; the rule names no car)
int idx(const Sim& s, uint32_t id) { for (int i = 0; i < int(s.cars.size()); ++i) if (s.cars[i].id == id) return i; return -1; }
bool start(Motion& m, int key, uint32_t seed) {
  std::ifstream starts("assets/spawns.txt"); Vec3 at; float yaw = 0; int row = 0;
  for (std::string l; std::getline(starts, l);) if ((std::istringstream(l) >> at.x >> at.z >> yaw) && ++row == key) break;
  if (row != key) return false;
  m.setSeed(seed); m.reset(at, yaw * (3.14159265358979323846f / 180.f));
  return true;
}
Sim::DrvOut evalCar(const Sim& s, int k) {
  const auto& c = s.cars[size_t(k)];
  std::vector<Sim::Body> B; s.buildBodies(B);
  Sim::Drv d{k, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, c.id};
  return s.evalDrv(d, B, false, 0, 0);
}
bool ghostStop(const Sim::DrvOut& o) { return o.leader == -1 && o.gap < 1.0f; }
struct Drive { float odo75 = 0, odo120 = 0, minAcc = 99, minGap = 1e9f, longest = 0; int hits = 0; unsigned spared = 0; bool traced = false; };
}  // namespace

int main(int argc, char** argv) {
  const bool trace = argc > 1 && std::string_view(argv[1]) == "trace";
  const auto map = loadMap("assets/pearl.map");
  MapData incident; if (!incidentMap(map, incident)) return 3;
  Motion inc, shipped; inc.init(incident); shipped.init(map);
  { Scene scene; buildRoads(scene, map); buildLandmarks(scene, map); buildLandscape(scene, map);
    for (Motion* m : {&inc, &shipped}) if (!m->setRoadBarriers(scene.barriers)) return 3; }
  for (Motion* m : {&inc, &shipped}) if (!applyWorldFixtures(*m, map) || m->fixtureStats().invalid) return 3;
  bool ok = true;
  auto check = [&](bool c, const char* what) { std::printf("  %s %s\n", c ? "ok  " : "FAIL", what); ok &= c; };

  std::printf("PlayerWake %s\n", kOn ? "ON" : "OFF (stock rule)");
  auto drive = [&](Motion& m, const char* name, bool incidentTrace) {
    Drive r; auto& s = *m.m; float held = 0;
    if (!start(m, 7, 3201)) { ok = false; return r; }
    for (int i = 1; i <= 120 * 120; ++i) {
      const float T = i / 120.f;
      auto ctl = m.autopilot();
      const int k = incidentTrace ? idx(s, kTurning) : -1;
      if (kOn && k >= 0 && std::fabs(T - 12.75f) < 0.5f / 120) {
        // Controls on the exact incident state, then restore it.
        auto& c = s.cars[size_t(k)];
        std::printf("  state 12.75 s: car %u v %.2f, Cruiser %.2f m ahead along its heading, u %.2f, pilot waits on %u, sweep %zu to %.1f m\n",
                    c.id, c.speed, dot(s.P.p - c.p, fwd2(c.yaw)), s.P.u, s.ap.waitingFor, s.pilotSweep.size(),
                    s.pilotSweep.empty() ? 0.f : s.pilotSweep.back().d);
        const auto sweep = s.pilotSweep; const uint32_t waits = s.ap.waitingFor;
        const unsigned spared0 = s.playerWakeSpared;
        Sim::DrvOut real = evalCar(s, k);
        std::printf("  real sweep: gap %.2f leader %d acc %.2f\n", real.gap, real.leader, real.acc);
        check(!ghostStop(real) && real.acc > -Sim::kComfortBrake, "real curved sweep clear of the car: straight ghost spared");
        s.pilotSweep.clear();
        Sim::DrvOut manual = evalCar(s, k);
        std::printf("  manual (no sweep): gap %.2f leader %d acc %.2f\n", manual.gap, manual.leader, manual.acc);
        check(ghostStop(manual), "manual control: every ghost stands");
        // Adjacent real risk: the Cruiser really drives on head-on at the turning car (oncoming).
        if (!sweep.empty()) for (float d = 0; d <= sweep.back().d; d += 0.25f) {
          V2 f = (c.p - s.P.p) * (1.0f / len(c.p - s.P.p));
          s.pilotSweep.push_back({{s.P.p + f * d, f, perp(f), HL, HW}, d, sweep.front().h});
        }
        Sim::DrvOut straight = evalCar(s, k);
        std::printf("  straight sweep at the car (oncoming): gap %.2f leader %d acc %.2f\n", straight.gap, straight.leader, straight.acc);
        check(ghostStop(straight), "Cruiser driving at the turning car: ghost hit kept");
        // Side slip: the real sweep moved 4 m toward the car.
        s.pilotSweep = sweep;
        for (auto& a : s.pilotSweep) a.box.c = a.box.c - fwd2(c.yaw) * 4.0f;
        Sim::DrvOut slip = evalCar(s, k);
        std::printf("  sweep 4 m on toward the car: gap %.2f leader %d acc %.2f\n", slip.gap, slip.leader, slip.acc);
        check(ghostStop(slip), "sweep reaching the car: ghost hit kept");
        // Same car, same place, heading away from the Cruiser: the sweep test alone still spares it, the bend class does not.
        s.pilotSweep = sweep;
        { const float yaw0 = c.yaw; const unsigned ex0 = s.playerWakeExcluded;
          c.yaw = yaw0 + 3.14159265f;
          Sim::DrvOut away = evalCar(s, k);
          c.yaw = yaw0;
          std::printf("  car heading away: gap %.2f leader %d acc %.2f, excluded pairs %u\n", away.gap, away.leader, away.acc, s.playerWakeExcluded - ex0);
          check(ghostStop(away) && s.playerWakeExcluded > ex0, "car heading away (sweep test alone would spare): ghost hit kept");
          s.playerWakeExcluded = ex0; }
        s.pilotSweep = sweep; s.ap.waitingFor = 0;
        Sim::DrvOut free = evalCar(s, k);
        std::printf("  pilot not waiting on it: gap %.2f leader %d acc %.2f\n", free.gap, free.leader, free.acc);
        check(ghostStop(free), "pilot not waiting on this car: ghost hit kept");
        s.ap.waitingFor = waits;
        Sim::DrvOut again = evalCar(s, k);
        check(again.gap == real.gap && again.acc == real.acc, "state restored");
        s.playerWakeSpared = spared0;
      }
      m.step(1.f / 120, ctl);
      if (incidentTrace) {
        const int j = idx(s, kTurning);
        if (j >= 0) {
          const auto& c = s.cars[size_t(j)];
          if (T >= 12.5f && T <= 13.5f) { r.traced = true; r.minAcc = std::min(r.minAcc, c.acc); }
          if (T >= 12.0f && T <= 40.0f)
            r.minGap = std::min(r.minGap, Sim::exitGap(mkObb(c.p, c.yaw, c.hl, c.hw), mkObb(s.P.p, s.P.yaw, HL, HW)));
          if (T >= 12.6f && T <= 13.1f && i % 6 == 0)
            std::printf("  T %.3f car %u v %.2f acc %6.2f gap %.2f leader %d | Cruiser u %.2f, %.2f m centre to centre\n", T, c.id, c.speed,
                        c.acc, c.gapDbg, c.leaderDbg, s.P.u, len(c.p - s.P.p));
        }
      }
      if (trace && i % 120 == 0 && T >= 10)
        std::printf("  TR %s %.1f odo %.1f u %.2f wait %u why %d path %d p %.1f,%.1f\n", name, T, s.tel.odometer, s.P.u, s.ap.waitingFor, s.ap.why, s.ap.path, s.P.p.x, s.P.p.z);
      held = std::fabs(s.P.u) < 0.3f ? held + 1.f / 120 : 0; r.longest = std::max(r.longest, held);
      if (i == 120 * 75) r.odo75 = s.tel.odometer;
    }
    r.odo120 = s.tel.odometer; r.hits = s.tel.hits; r.spared = s.playerWakeSpared;
    std::printf("DRIVE %s 7/3201: %.1f m @75 s, %.1f m @120 s, hits %d, longest stop %.2f s, spared pairs %u",
                name, r.odo75, r.odo120, r.hits, r.longest, r.spared);
    if (incidentTrace) std::printf(", car %u min acc %.2f (12.5-13.5 s), min gap to Cruiser %.2f m (12-40 s)", kTurning, r.minAcc, r.minGap);
    std::printf("\n");
    return r;
  };
  Drive a = drive(inc, "incident", true);
  check(a.traced, "incident car traced");
  check(a.hits == 0 && a.minGap > 0.3f, "no contact, real separation kept");
  if (kOn) {
    check(a.minAcc > -Sim::kComfortBrake, "no phantom emergency stop");
    // The 900 m at 120 s spillback threshold belongs to tests/check-exitrelease.sh; reported here, not required.
    std::printf("  info spillback distance %.1f m at 120 s (exitrelease needs 900)\n", a.odo120);
  } else {
    check(a.minAcc <= -9.0f, "witness: stock rule still stops hard for the straight ghost");
  }
  Drive b = drive(shipped, "shipped", false);
  check(b.hits == 0 && b.odo75 >= 450, "shipped 7/3201: no contact, 450 m at 75 s");
  // Excluded approach, real world (check-routequeue key 7 / 12345, plain map). At 91.92 s the pilot waits on a car
  // 32 m ahead crossing its nearly straight course (sweep turns 12 degrees); the ghost meets that car's corridor 24 m down
  // it. The sweep test alone spared that pair and retimed the fleet into a 144 m/s^2 stop at 262.7 s.
  {
    Motion plain; plain.init(map); auto& s = *plain.m;
    if (!start(plain, 7, 12345)) ok = false;
    std::vector<float> last; float peak = 0, firstT = -1; uint32_t firstCar = 0;
    for (int i = 1; i <= 120 * 300; ++i) {
      auto ctl = plain.autopilot();
      const unsigned ex0 = s.playerWakeExcluded; const uint32_t waits = s.ap.waitingFor;
      plain.step(1.f / 120, ctl);
      if (firstT < 0 && s.playerWakeExcluded > ex0) { firstT = i / 120.f; firstCar = waits; }
      for (const auto& c : s.cars) {
        if (c.id < last.size() && last[c.id] >= 0) peak = std::max(peak, 120 * (last[c.id] - c.speed));
      }
      std::fill(last.begin(), last.end(), -1.f);
      for (const auto& c : s.cars) { if (c.id >= last.size()) last.resize(c.id + 1, -1.f); last[c.id] = c.speed; }
    }
    std::printf("ROUTE 7/12345 plain map: %.1f m @300 s, hits %d, fleet peak braking %.2f m/s^2\n", s.tel.odometer, s.tel.hits, peak);
    std::printf("  spared pairs %u, excluded pairs %u, first excluded %.3f s (pilot waiting on car %u)\n", s.playerWakeSpared,
                s.playerWakeExcluded, firstT, firstCar);
    check(s.tel.hits == 0 && peak < 9.6f, "route 7/12345: no contact, fleet braking within 9.6 m/s^2");
    if (kOn) {
      check(s.playerWakeSpared == 0, "route 7/12345: nothing outside the bend class spared");
      check(s.playerWakeExcluded > 0 && firstT > 91.5f && firstT < 92.5f, "route 7/12345: the 91.9 s crossing approach reaches the sweep test and is excluded");
    }
  }
  std::printf("PLAYERWAKE %s %s\n", kOn ? "ON" : "OFF", ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
