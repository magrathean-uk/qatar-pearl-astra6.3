// How long a car has stood, and what removes it, on the real map. Cars are placed through Motion's private state.
// 1. Standing time is physics time: the same for every place in the fleet and every step length.
// 2. So is the time behind a standing Cruiser before a driver looks for a way round.
// 3. A car standing on a turn is not removed in front of the player within 120 m, however long it stands. Behind the
//    player or farther off it goes after ten seconds. One at a dead end goes after six.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
using namespace pearl;
using Sim = Motion::Impl;

static int fails = 0;
static void check(const char* what, bool ok) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); fails += !ok; }

static Sim::Car standing(const Sim& s, uint32_t id, int path, float at) {
  Sim::Car c; c.id = id; c.style = 1;
  c.hl = carDims(c.style).length / 2; c.hw = carDims(c.style).width / 2;
  c.path = path; c.s = at;
  const Smp here = sampleAt(s.paths[path], at);
  c.p = here.p; c.yaw = yawOf(here.t); c.h = here.h;
  return c;
}

// The Cruiser stands the given distance east of the first car and looks at it, or away from it. No car spawns and only
// traffic steps.
static void scene(Motion& m, std::vector<Sim::Car> cars, float away, bool looking = true) {
  Sim& s = *m.m;
  m.reset({cars[0].p.x + away, cars[0].h, cars[0].p.z}, looking ? -PI / 2 : PI / 2);
  s.spawnT = 1e9f;
  s.cars = std::move(cars);
}

int main() {
  Motion motion;
  motion.init(loadMap("assets/pearl.map"));
  motion.setTrafficDensity(0);
  Sim& s = *motion.m;

  std::vector<int> ends;
  for (int i = 0; i < int(s.paths.size()); ++i)
    if (!s.paths[i].conn && s.paths[i].nexts.empty() && s.paths[i].len > 12) ends.push_back(i);

  // Five cars, one for each decision interval, at the ends of five dead ends that are clear of one another.
  std::vector<Sim::Car> five;
  for (size_t first = 0; first < ends.size() && five.size() < 5; ++first) {
    five.clear();
    for (size_t k = first; k < ends.size() && five.size() < 5; ++k) {
      Sim::Car c = standing(s, uint32_t(five.size() + 1), ends[k], s.paths[ends[k]].len - 2);
      bool apart = five.empty() || len(c.p - five[0].p) < 200;
      for (const Sim::Car& q : five) apart &= len(c.p - q.p) > 20;
      if (apart) five.push_back(c);
    }
  }
  check("five dead ends near one another", five.size() == 5);
  if (five.size() != 5) return 1;
  for (int hz : {120, 60}) {
    scene(motion, five, 45);
    for (int i = 0; i < 4 * hz; ++i) s.stepTraffic(1.f / hz);
    float lo = 1e9f, hi = 0;
    for (const Sim::Car& c : s.cars) { lo = std::min(lo, c.idle); hi = std::max(hi, c.idle); }
    std::printf("%d Hz, %zu cars after 4 s: standing time %.3f to %.3f s\n", hz, s.cars.size(), lo, hi);
    check("every car has stood for 4 s", s.cars.size() == 5 && lo > 3.9f && hi < 4.1f);
  }

  int behind = 0, timed = 0;
  for (int lane = 0; lane < int(s.paths.size()) && behind < 20; ++lane) {
    const Path& road = s.paths[lane];
    if (road.conn || road.ring || road.len < 120 || road.nexts.empty()) continue;
    Sim::Car c = standing(s, 1, lane, 40);
    c.nextConn = road.nexts[0];
    const Smp ahead = sampleAt(road, 40 + c.hl + HL + 2);
    motion.reset({ahead.p.x, ahead.h, ahead.p.z}, yawOf(ahead.t));
    s.spawnT = 1e9f;
    s.cars = {c};
    bool held = true;
    for (int i = 0; i < 360; ++i) {
      s.stepTraffic(1.f / 120);
      held &= s.cars.size() == 1 && s.cars[0].leaderDbg == -1 && !s.cars[0].yielding && s.cars[0].speed < 0.2f;
      if (!held) break;
    }
    if (!held) continue;
    ++behind; timed += s.cars[0].stuck > 2.9f && s.cars[0].stuck < 3.1f;
  }
  std::printf("behind the standing Cruiser for 3 s: %d places, %d counted 3 s\n", behind, timed);
  check("the time behind the Cruiser is physics time", behind >= 5 && timed == behind);

  int turn = -1;
  for (int i = 0; i < int(s.paths.size()) && turn < 0; ++i) if (s.paths[i].conn && !s.paths[i].ring && s.paths[i].len > 6) turn = i;
  check("the map has a turn", turn >= 0);
  if (turn < 0 || ends.empty()) return 1;
  auto stays = [&](int path, float idle, float away, bool looking = true) {
    Sim::Car c = standing(s, 1, path, s.paths[path].len / 2);
    c.idle = idle; c.decT = 1;
    scene(motion, {c}, away, looking);
    s.stepTraffic(1.f / 120);
    return s.cars.size() == 1;
  };
  check("a car stands on a turn 50 m ahead for 59 s: it stays", stays(turn, 59, 50));
  check("70 s on a turn 110 m ahead: it stays", stays(turn, 70, 110));
  check("9 s on a turn 130 m ahead: it stays", stays(turn, 9, 130));
  check("11 s on a turn 130 m ahead: it goes", !stays(turn, 11, 130));
  check("11 s on a turn 50 m behind: it goes", !stays(turn, 11, 50, false));
  check("70 s on a turn 30 m behind: it stays", stays(turn, 70, 30, false));
  check("5 s at a dead end 50 m away: it stays", stays(ends[0], 5, 50));
  check("7 s at a dead end 50 m away: it goes", !stays(ends[0], 7, 50));
  check("7 s at a dead end 30 m away: it stays", stays(ends[0], 7, 30));

  std::printf("%s\n", fails ? "StandingTime: FAILED" : "StandingTime: ok");
  return fails ? 1 : 0;
}
