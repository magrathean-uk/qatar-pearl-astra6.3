// Recorded traffic for the arrival queue check (tests/check-arrivalqueue.sh,
// docs/ArrivalDrive.md). Included by tests/ArrivalDriveTest.cpp inside its
// anonymous namespace, built with Motion.cpp and -fno-access-control.
//
// Each encounter was recorded on Linux at 1ef2825, the last build on which
// natural traffic produced all five witnesses: the critical car(s) 360 ticks
// (3 s) before the old witness locked on, and the Cruiser's odometer then.
// The replay drives the same seed. When the Cruiser reaches that odometer
// the local scene is cleared and the recorded cars are placed; until the
// witness has cleared, no other car may enter the scene. The cars keep their
// recorded turn at each listed fork (a test-only override of the random
// draw); everything else, including the pilot and every car's yielding, is
// the present Motion logic.
using Sim = Motion::Impl;

// Fields: id, style, path, s, nextConn, prevConn, speed, acc, idle, vScale, T,
// yielding, why, braking, then the connectors it takes at its next forks.
struct Recorded {
  uint32_t id, style; int path; float s; int next, prev; float speed, acc, idle, vScale, T;
  bool yielding; int why; bool braking; int turns[3];
};

struct Encounter {
  const char *name; int seed;
  float from;      // crossing window start on the odometer, or -1 for the court exit
  float place;     // Cruiser odometer at the recorded snapshot
  V2 centre; float radius;  // the local scene
  int via[3];      // connector each car must actually drive through (0: none)
  int count; Recorded cars[3];
};

// Street 110: cars 3, 43 and 46 crossed the Cruiser's path from lane 2725 by
// connector 6273 (gaps 2.834, 1.495, 1.336 m). Uphill: car 79 turned left
// across the climbing drive by 11722 (1.302 m) once car 74 had gone by. Court: car 89 waited at the
// entry while car 84 left the court past it (0.181 m), both held until car
// 86 had gone out ahead of 84.
constexpr Encounter kEncounters[] = {
  {"street crossing", 116351795, 40, 24.907f, {-1075, -82}, 30, {6273, 0, 0}, 1,
   {{3, 3, 4029, 132.9434f, 8304, -1, 4.6265f, .0001f, 0, .8262f, 1.5423f, false, 0, false, {8304, 6273, 0}}}},
  {"street crossing", 608723301, 40, 25.164f, {-1075, -82}, 30, {6273, 0, 0}, 1,
   {{43, 2, 4029, 132.7215f, 8304, -1, 5.446f, .0003f, 0, .9725f, 1.2786f, false, 0, false, {8304, 6273, 0}}}},
  {"street crossing", 659870306, 40, 24.328f, {-1075, -82}, 30, {6273, 0, 0}, 1,
   {{46, 6, 1213, 49.2115f, 8299, -1, 9.1374f, -1.1908f, 0, .8335f, 1.1887f, false, 0, true, {8299, 6273, 0}}}},
  {"uphill left turn", 600161220, 445, 439.912f, {-698, 63}, 22, {11722, 0, 0}, 2,
   {{79, 3, 4753, 82.9279f, 11722, -1, .0695f, -.0585f, 1.1f, 1.0482f, 1.5562f, true, 5, true, {11722, 0, 0}},
    {74, 5, 11720, 4.1489f, -1, -1, 3.688f, -.2147f, 0, .8644f, 1.1841f, false, 0, false, {0, 0, 0}}}},
  {"court exit", 144171462, -1, 452.202f, {-616, 58}, 20, {12899, 12898, 0}, 3,
   {{89, 2, 4752, 84.6339f, 12899, -1, 0, -9.5f, .15f, 1.0463f, 1.1075f, true, 5, true, {12899, 0, 0}},
    {84, 2, 4256, 7.0593f, 12903, 12902, 0, -9.5f, 4.8f, .9797f, 1.5236f, true, 2, true, {12903, 12898, 0}},
    {86, 1, 12898, 1.0611f, -1, -1, 1.9968f, 1.4228f, 0, 1.0324f, 1.6431f, false, 0, false, {0, 0, 0}}}},
};

struct Replay : Tick {
  const Encounter &e;
  bool insert = true;    // control: clear the scene and place nothing
  int divert = 0;        // control: the first car takes this connector instead
  const bool *done = nullptr;
  float until = 1e6f;    // release the scene after this odometer even if not done
  bool placed = false;
  int cleared = 0;
  uint32_t ids[3] = {0, 0, 0};
  bool alive[3] = {false, false, false}, via[3] = {false, false, false};
  int forced[3] = {0, 0, 0};

  explicit Replay(const Encounter &en) : e(en) {}
  bool ours(uint32_t id) const { return id && (id == ids[0] || id == ids[1] || id == ids[2]); }
  void before(Motion &m, int) override {
    Sim &s = *m.m;
    float odo = m.telemetry().odometer;
    if (!placed && odo >= e.place) {
      placed = true;
      size_t was = s.cars.size();
      std::erase_if(s.cars, [&](const Sim::Car &c) { return len(c.p - e.centre) < e.radius; });
      cleared = int(was - s.cars.size());
      if (insert) for (int k = 0; k < e.count; ++k) {
        const Recorded &r = e.cars[k];
        Sim::Car c;
        c.id = ids[k] = s.nextId++;
        c.style = r.style; c.path = r.path; c.s = r.s; c.nextConn = r.next; c.prevConn = r.prev;
        c.speed = r.speed; c.acc = r.acc; c.idle = r.idle; c.vScale = r.vScale; c.T = r.T;
        c.yielding = r.yielding; c.why = r.why; c.braking = r.braking;
        c.hl = carDims(c.style).length / 2; c.hw = carDims(c.style).width / 2;
        Smp sm = sampleAt(s.paths[r.path], r.s);
        c.p = sm.p; c.yaw = yawOf(sm.t); c.h = sm.h;
        check(len(c.p - e.centre) < e.radius, "recorded car outside its scene");
        s.cars.push_back(c);
      }
    }
    if (!placed) return;
    bool hold = !(done && *done) && odo < until;
    if (hold)
      std::erase_if(s.cars, [&](const Sim::Car &c) { return !ours(c.id) && len(c.p - e.centre) < e.radius; });
    for (auto &c : s.cars) for (int k = 0; k < e.count; ++k) {
      if (c.id != ids[k]) continue;
      alive[k] = true;
      via[k] = via[k] || c.path == e.via[k];
      // The recorded turn at each fork, set once as the car enters the lane.
      int turn = forced[k] < 3 ? e.cars[k].turns[forced[k]] : 0;
      if (turn && c.path == s.paths[turn].from) {
        bool other = !k && divert && turn == e.via[0];
        check(!other || s.paths[divert].from == c.path, "diverted turn leaves another lane");
        c.nextConn = other ? divert : turn;
        ++forced[k];
      }
    }
  }
};

// Only the placed car may become the crossing witness (none before it is placed).
struct Witnessed : Tick {
  Replay &r;
  Crossing &c;
  Witnessed(Replay &replay, Crossing &crossing) : r(replay), c(crossing) {}
  void before(Motion &m, int i) override {
    r.before(m, i);
    c.want = r.ids[0] ? r.ids[0] : ~0u;
  }
};

// A shortened drive for the controls: the same pilot and traffic, no route checks.
void probe(Motion &m, arrival::Drive &driver, int seed, float stop, Tick &tick,
           Crossing *crossing, CourtExit *court) {
  m.setSeed(seed);
  check(driver.start(m), "control departure");
  for (int i = 1; i <= 205 * 120 && m.telemetry().odometer < stop; ++i) {
    tick.before(m, i);
    m.step(dt, driver.step(m, dt));
    check(!m.telemetry().hits && !m.telemetry().collided, "control contact", i);
    if (crossing) crossing->observe(m);
    if (court) court->observe(m);
  }
}

void queue(Motion &m, arrival::Drive &driver, const Survey &survey, const RoadFootprint &roads,
           SoundScene &sound) {
  // 1. The five seeded drives exactly as found, with every route, safety,
  // comfort, timing and hold check. Incidental encounters are only reported.
  int natural = 0;
  for (const auto &e : kEncounters) {
    Crossing crossing{e.from};
    CourtExit court;
    bool street = e.from >= 0;
    run(m, driver, survey, roads, sound, e.seed, street ? &crossing : nullptr, street ? nullptr : &court);
    if (street) {
      std::printf("  natural %s: car %u, gap %.3f m, cleared %d\n", e.name, crossing.id, crossing.gap, crossing.cleared);
      check(!crossing.id || crossing.gap > .35f, "natural crossing too close");
      natural += crossing.cleared;
    } else {
      std::printf("  natural %s: cars %u %u, gap %.3f m, cleared %d\n", e.name, court.inbound, court.outbound, court.gap, court.cleared);
      check(!court.inbound || court.gap > .15f, "natural court movements too close");
      natural += court.cleared;
    }
  }

  // 2. The recorded encounters, replayed under the present logic. Each is
  // again a complete drive with every check, and must be witnessed in full.
  for (const auto &e : kEncounters) {
    Replay replay{e};
    if (e.from >= 0) {
      Crossing crossing{e.from};
      replay.done = &crossing.cleared;
      replay.until = e.from + 25;
      // Only the placed car can be the witness, so incidental traffic cannot stand in.
      Witnessed want{replay, crossing};
      run(m, driver, survey, roads, sound, e.seed, &crossing, nullptr, &want);
      std::printf("  replay %s seed %d: placed %d (cleared %d), car %u via %d %d, witness %u, gap %.3f m, cleared %d\n",
                  e.name, e.seed, replay.placed, replay.cleared, replay.ids[0], e.via[0], replay.via[0],
                  crossing.id, crossing.gap, crossing.cleared);
      check(replay.placed && replay.alive[0] && replay.via[0] && crossing.id == replay.ids[0] &&
            crossing.cleared && crossing.gap > .35f && crossing.gap < 6, "replayed crossing not witnessed safely");
    } else {
      CourtExit court;
      replay.done = &court.cleared;
      run(m, driver, survey, roads, sound, e.seed, nullptr, &court, &replay);
      std::printf("  replay %s seed %d: placed %d (cleared %d), cars %u %u via %d %d, witness %u %u, gap %.3f m, cleared %d\n",
                  e.name, e.seed, replay.placed, replay.cleared, replay.ids[0], replay.ids[1], replay.via[0],
                  replay.via[1], court.inbound, court.outbound, court.gap, court.cleared);
      check(replay.placed && replay.via[0] && replay.via[1] && court.inbound == replay.ids[0] &&
            court.outbound == replay.ids[1] && court.cleared && court.gap > .15f && court.gap < 2,
            "replayed court exit not witnessed safely");
    }
  }

  // 3. Negative witnesses. The same scene with nothing placed yields no
  // witness, and the first street car sent along 6272 into the Cruiser's own
  // lane (the draw that broke the old fixture) is not counted as a crossing.
  {
    const auto &e = kEncounters[0];
    Replay empty{e};
    empty.insert = false;
    Crossing crossing{e.from};
    probe(m, driver, e.seed, e.from + 30, empty, &crossing, nullptr);
    std::printf("  control %s, nothing placed: cleared %d, witness %u\n", e.name, empty.cleared, crossing.id);
    check(empty.placed && !crossing.id && !crossing.cleared, "empty street scene produced a witness");
    Replay turned{e};
    turned.divert = 6272;
    Crossing other{e.from};
    Witnessed want{turned, other};
    probe(m, driver, e.seed, e.from + 30, want, &other, nullptr);
    std::printf("  control %s, car %u turned along 6272: via 6273 %d, witness %u, cleared %d\n",
                e.name, turned.ids[0], turned.via[0], other.id, other.cleared);
    check(turned.placed && turned.alive[0] && turned.forced[0] >= 2 && !turned.via[0] && !other.cleared,
          "a car joining the Cruiser's lane counted as a crossing");
  }
  {
    const auto &e = kEncounters[3];
    Replay empty{e};
    empty.insert = false;
    Crossing crossing{e.from};
    probe(m, driver, e.seed, e.from + 30, empty, &crossing, nullptr);
    std::printf("  control %s, nothing placed: cleared %d, witness %u\n", e.name, empty.cleared, crossing.id);
    check(empty.placed && !crossing.id, "empty uphill scene produced a witness");
  }
  {
    const auto &e = kEncounters[4];
    Replay empty{e};
    empty.insert = false;
    CourtExit court;
    probe(m, driver, e.seed, e.place + 60, empty, nullptr, &court);
    std::printf("  control %s, nothing placed: cleared %d, witness %u %u\n", e.name, empty.cleared, court.inbound, court.outbound);
    check(empty.placed && !court.inbound && !court.cleared, "empty court scene produced a witness");
  }
  std::printf("Natural witnesses %d of 5; replayed 3 street crossings, 1 uphill left turn, 1 court exit\n", natural);
}
