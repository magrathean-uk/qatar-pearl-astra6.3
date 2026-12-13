// Real, unmodified Qanat start. At 291.367 s a Cruiser turning west into 618352038
// hit a car stopped at its line on the opposite lane. The lane follower saw no leader.
// Built with -fno-access-control: the Qanat bend, Corso Venezia merge and Al Safliya replays place
// recorded cars through Motion's private state (tests/check-meet.sh, docs/TrafficClearance.md).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

namespace {
using namespace pearl;

// A separating-axis gap is a lower bound on clearance. Use the complete public footprints,
// so crawling into the other car below the impact threshold cannot pass this check.
float clearance(const Pose& p, const TrafficCar& q, CarDims car = {4.95f, 1.98f}) {
  CarDims dims = carDims(q.style);
  Vec3 f = forward(p.yaw), r = right(p.yaw), g = forward(q.pose.yaw), s = right(q.pose.yaw);
  float gap = -100;
  for (Vec3 a : {f, r, g, s}) {
    float player = 0.5f * (car.length * std::abs(dot(f, a)) + car.width * std::abs(dot(r, a)));
    float other = 0.5f * (dims.length * std::abs(dot(g, a)) + dims.width * std::abs(dot(s, a)));
    gap = std::max(gap, std::abs(dot(q.pose.p - p.p, a)) - player - other);
  }
  return gap;
}

// Al Safliya replay. With the sealed-ring guard (docs/RingAccess.md) the natural key 0 drive
// no longer brings an adjacent pair beside the Cruiser at the entrance, so the merge
// encounter is replayed from a recorded state. Linux, build c2978bf (the last build before
// the guard), key 0, seed 12345, density 1, at 127.750 s: car 79 runs up the outside entry
// lane 255 towards car 108, which waits at the line of the inside entry lane 254. On that
// build they formed the near-player pair 218 steps (1.817 s) later, at 129.567 s, as the
// Cruiser reached path 185 s 0.37 on the inside ring.
// Fields: id, style, path, s, nextConn, prevConn, speed, acc, idle, vScale, T, yielding, why.
struct Recorded { uint32_t id, style; int path; float s; int next, prev; float speed, acc, idle, vScale, T; bool yielding; int why; };
constexpr Recorded kPair[] = {
    {79, 1, 255, 100.9887f, 5997, 6128, 4.9436f, 1.6377f, 0.0f, 0.8236f, 1.7556f, false, 0},
    {108, 5, 254, 107.8228f, 6000, 6126, 0.0f, -9.5f, 0.5f, 0.8630f, 1.3191f, true, 3},
};
// The Cruiser's arrival at the recorded encounter, coming round the ring from 5998 (a car joining
// from the entry connector lands near s 5), and the recorded lead of the snapshot.
constexpr int kArrivalPath = 185;
constexpr float kArrivalS = 0.37f;
constexpr int kLeadSteps = 218;

// Qanat bend. From 3c998bb the natural key 1 draw brings no oncoming car within 10 m in the box
// (nearest 45.6 m). Linux, build 8c720ea (06ad519 identical), key 1, seed 12345, density 1: car 156
// came off connector 12639 onto lane 3805 and through connector 11144 into the bend against the
// Cruiser. At 281.892 s it was 9.96 m away (closest 3.13 m) as the Cruiser reached path 2584
// s 0.403. The snapshot is 480 steps (4 s) earlier, on lane 3805.
constexpr Recorded kBendCar[] = {
    {156, 2, 3805, 8.7196f, 11144, 12639, 3.6265f, 1.9514f, 0.0f, 1.0086f, 1.5570f, false, 0},
};
// Corso Venezia merge. Linux, build 31e1c10 (3c998bb identical in src), key 6: car 141 stopped at
// the line of lane 4572 giving way (reason 6) and was 3.48 m from the Cruiser when the Cruiser
// entered the box at path 4574 s 4.641, 158.958 s. On 8c720ea the same wait was car 150 at 3.41 m.
// The snapshot is 480 steps earlier, as it came to rest.
constexpr Recorded kMergeCar[] = {
    {141, 5, 4572, 10.9134f, 11864, 9635, 0.0680f, -9.5f, 0.05f, 1.0374f, 1.1202f, true, 6},
};

struct Scene {
  const char* name;
  const Recorded* cars;
  int n;
  int arrivalPath;
  float arrivalS, arrivalBefore;
  int leadSteps;
  V2 centre;  // traffic within radius of it is cleared at placement, with or without the recorded cars
  float radius;
};
const Scene kSafliya{"Al Safliya", kPair, 2, kArrivalPath, kArrivalS, 1.5f, kLeadSteps, {-1170, -107}, 45};
const Scene kBend{"Qanat bend", kBendCar, 1, 2584, 0.40f, 1.5f, 480, {-1597, -248}, 45};
const Scene kMerge{"Corso Venezia merge", kMergeCar, 1, 4574, 4.60f, 6.0f, 480, {-439, -570}, 45};

struct Replay {
  const Scene& sc;
  explicit Replay(const Scene& scene) : sc(scene) {}
  // The recorded cars are placed leadSteps before the current Cruiser's own first arrival at the recorded
  // encounter point, measured on the natural drive (identical up to that step), so the recorded
  // timing between the pair and the Cruiser is kept although today's pilot is faster on the ring.
  int placeStep = -1;  // -1: survey only, record arrivalStep
  bool inject = true;  // false: the negative control clears the same area and adds nothing
  int arrivalStep = -1;
  int entryStep = -1;  // first step with the Cruiser in the test box (set by check)
  // Bend and merge witnesses keep the area clear of every other car from clearFrom to clearUntil, so a
  // car drawn from elsewhere cannot add or hide an encounter. -1: clear once at placeStep (Al Safliya).
  int clearFrom = -1, clearUntil = -1, held = 0;
  bool placed = false;
  float placedAt = -1;
  int cleared = 0;
  uint32_t ids[2] = {0, 0};
  bool alive[2] = {false, false}, left[2] = {false, false};
  float pairGap = 100;  // whole-run separation of the two recorded cars, anywhere on the map

  using Sim = Motion::Impl;
  static TrafficCar pub(const Sim::Car& c) {
    TrafficCar t; t.pose.p = {c.p.x, c.h, c.p.z}; t.pose.yaw = c.yaw; t.style = c.style; t.id = c.id;
    return t;
  }
  void after(Motion& m, int step) {
    Sim& s = *m.m;
    if (arrivalStep < 0 && s.ap.path == sc.arrivalPath && s.ap.s >= sc.arrivalS && s.ap.s < sc.arrivalBefore) arrivalStep = step;
    if (clearUntil >= 0 && step >= clearFrom && step <= clearUntil && step != placeStep) {
      size_t before = s.cars.size();
      std::erase_if(s.cars, [this](const Sim::Car& c) {
        return c.id != ids[0] && c.id != ids[1] && len(c.p - sc.centre) < sc.radius;
      });
      held += int(before - s.cars.size());
    }
    if (!placed && step == placeStep) {
      placed = true; placedAt = step / 120.f;
      // A local scene: the recorded cars alone within the radius.
      size_t before = s.cars.size();
      std::erase_if(s.cars, [this](const Sim::Car& c) { return len(c.p - sc.centre) < sc.radius; });
      cleared = int(before - s.cars.size());
      if (inject) for (int k = 0; k < sc.n; ++k) {
        const Recorded& r = sc.cars[k];
        Sim::Car c;
        c.id = ids[k] = s.nextId++;
        c.style = r.style; c.path = r.path; c.s = r.s; c.nextConn = r.next; c.prevConn = r.prev;
        c.speed = r.speed; c.acc = r.acc; c.idle = r.idle; c.vScale = r.vScale; c.T = r.T;
        c.yielding = r.yielding; c.why = r.why; c.braking = r.acc < 0;
        c.hl = carDims(c.style).length / 2; c.hw = carDims(c.style).width / 2;
        Smp sm = sampleAt(s.paths[r.path], r.s);
        c.p = sm.p; c.yaw = yawOf(sm.t); c.h = sm.h;
        s.cars.push_back(c);
      }
    }
    if (!placed || !inject) return;
    const Sim::Car* c[2] = {nullptr, nullptr};
    for (const auto& q : s.cars) for (int k = 0; k < sc.n; ++k) if (q.id == ids[k]) c[k] = &q;
    for (int k = 0; k < sc.n; ++k) {
      if (!c[k]) continue;
      alive[k] = true;
      if (c[k]->path != sc.cars[k].path) left[k] = true;
    }
    if (c[0] && c[1] && std::abs(c[0]->h - c[1]->h) <= 1.3f) {
      TrafficCar a = pub(*c[0]), b = pub(*c[1]);
      pairGap = std::min(pairGap, clearance(a.pose, b, carDims(a.style)));
    }
  }
};

struct Drive {
  int key, seconds;
  float minX, maxX, minZ, maxZ, pastX, metres;
  bool opposing = true;
  bool needEncounter = true;
};
struct Result {
  bool ok = false, encounter = false, past = false; float gap = 100, pairGap = 100; uint32_t pairA = 0, pairB = 0;
  std::set<uint32_t> met;  // every opposing car within 10 m of the Cruiser in the box
};

Result check(Motion& m, const Drive& drive, Replay* replay = nullptr) {
  Result res;
  std::ifstream starts("assets/spawns.txt");
  Vec3 start{};
  float yaw = 0;
  int row = 0, wanted = drive.key ? drive.key : 10;
  for (std::string line; std::getline(starts, line);) {
    if ((std::istringstream(line) >> start.x >> start.z >> yaw) && ++row == wanted) break;
  }
  if (row != wanted) return res;
  m.reset(start, yaw * (3.14159265358979323846f / 180.f));
  int held = 0, longest = 0;
  bool past = false, met = false;
  float gap = 100, pairGap = 100;
  for (int i = 1; i <= drive.seconds * 120; ++i) {
    m.step(1.f / 120, m.autopilot());
    if (replay) replay->after(m, i);
    Pose p = m.player();
    held = std::abs(p.speed) < 0.3f ? held + 1 : 0;
    longest = std::max(longest, held);
    if (p.p.z > drive.minZ && p.p.z < drive.maxZ && p.p.x > drive.minX && p.p.x < drive.maxX) {
      if (replay && replay->entryStep < 0) replay->entryStep = i;
      if (p.p.x < drive.pastX) past = true;
      for (const auto& q : m.traffic()) {
        if (std::abs(q.pose.p.y - p.p.y) > 1.3f || length(q.pose.p - p.p) > 10) continue;
        if (dot(forward(p.yaw), forward(q.pose.yaw)) < -0.5f) { met = true; res.met.insert(q.id); }
        gap = std::min(gap, clearance(p, q));
        // A driver clearing a neighbouring merge must keep its rear corner clear too. Every
        // neighbour within 7 m of a car near the Cruiser counts, whichever was spawned first.
        for (const auto& b : m.traffic()) {
          if (b.id == q.id || std::abs(q.pose.p.y - b.pose.p.y) > 1.3f || length(q.pose.p - b.pose.p) > 7) continue;
          float g = clearance(q.pose, b, carDims(q.style));
          if (g < pairGap) { pairGap = g; res.pairA = q.id; res.pairB = b.id; }
        }
      }
    }
  }
  const auto& t = m.telemetry();
  bool encounter = drive.opposing ? met : pairGap < 100;
  res.encounter = encounter; res.past = past; res.gap = gap; res.pairGap = pairGap;
  std::printf("Key %d %d s, %.1f m, longest stop %.2f s, %d hits, encounter %d (%zu oncoming cars within 10 m), passed %d, "
              "minimum player gap %.3f m, pair gap %.3f m\n",
              drive.key, drive.seconds, t.odometer, longest / 120.f, t.hits, encounter, res.met.size(), past, gap, pairGap);
  if ((drive.needEncounter && !encounter) || !past || gap < 0.01f || pairGap < 0 || t.hits || longest > 15 * 120 ||
      t.odometer < drive.metres) {
    std::fputs(m.debugState().c_str(), stdout);
    return res;
  }
  res.ok = true;
  return res;
}

// One opposing witness: the natural drive survey gives the Cruiser's arrival, the replay places the
// recorded car(s) leadSteps earlier and must meet them with every threshold of the original case, and
// the control clears the same area at the same step without them and must fail on the encounter alone.
bool witness(pearl::Motion& m, const Drive& drive, const Scene& sc, const Replay& survey) {
  Replay replay(sc);
  replay.placeStep = survey.arrivalStep - sc.leadSteps;
  // Clear from a second before the Cruiser enters the box (or from placement) until 6 s after its arrival.
  replay.clearFrom = std::min(replay.placeStep, survey.entryStep - 120);
  replay.clearUntil = survey.arrivalStep + 720;
  Result r = check(m, drive, &replay);
  bool allMet = true, allLeft = true, allAlive = true;
  for (int k = 0; k < sc.n; ++k) {
    allMet = allMet && r.met.count(replay.ids[k]);
    allLeft = allLeft && replay.left[k];
    allAlive = allAlive && replay.alive[k];
  }
  bool replayed = survey.arrivalStep > sc.leadSteps && r.ok && replay.placed && allMet && allAlive && allLeft;
  std::printf("%s replay: Cruiser in box after %.3f s, at path %d s %.2f after %.3f s, placed %d at %.3f s, cleared %d + %d, car %u met %d, "
              "left lane %d, player gap %.3f m: %s\n",
              sc.name, survey.entryStep / 120.f, sc.arrivalPath, sc.arrivalS, survey.arrivalStep / 120.f, replay.placed, replay.placedAt,
              replay.cleared, replay.held,
              replay.ids[0], allMet, allLeft, r.gap, replayed ? "pass" : "FAIL");
  Replay none(sc);
  none.placeStep = replay.placeStep;
  none.clearFrom = replay.clearFrom;
  none.clearUntil = replay.clearUntil;
  none.inject = false;
  Result n = check(m, drive, &none);
  bool control = none.placed && !n.ok && !n.encounter && n.past && n.gap >= 0.01f;
  std::printf("%s control without the car: placed %d, cleared %d + %d, encounter %d, check %s: %s\n", sc.name, none.placed,
              none.cleared, none.held, n.encounter,
              n.ok ? "passed" : "failed", control ? "pass" : "FAIL");
  return replayed && control;
}
} // namespace

int main() {
  pearl::Motion m;
  m.init(pearl::loadMap("assets/pearl.map"));
  // Natural drives keep every original threshold (box, travel past the conflict, distance, player gap,
  // pair gap, hits, 15 s stop) and print the natural encounter count, which depends on the traffic draw.
  // Each encounter is then required from an independent replay of a recorded car in the same box.
  const Drive bendCase{1, 300, -1605, -1555, -265, -240, -1585, 2040};
  Drive bendNatural = bendCase;
  bendNatural.needEncounter = false;
  Replay bendSurvey(kBend);
  bool bend = check(m, bendNatural, &bendSurvey).ok;
  bool bendReplay = witness(m, bendCase, kBend, bendSurvey);
  // From Corso Venezia the skew merge caught the corner of a stationary car at
  // (-446,-562). A false leader stopped the player at 969.9 m for over 17 minutes.
  const Drive mergeCase{6, 180, -465, -439, -575, -542, -455, 1000};
  Drive mergeNatural = mergeCase;
  mergeNatural.needEncounter = false;
  Replay mergeSurvey(kMerge);
  Result mergeRun = check(m, mergeNatural, &mergeSurvey);
  bool merge = mergeRun.ok;
  std::printf("Corso Venezia natural drive: %zu oncoming cars within 10 m\n", mergeRun.met.size());
  bool mergeReplay = witness(m, mergeCase, kMerge, mergeSurvey);
  // Al Safliya. A car in the next lane stopped the car ahead of the player
  // on connector 20432 even though the two vehicles' paths were clear.
  // The natural drive keeps every threshold except the pair encounter, which
  // the sealed-ring guard has removed from this start; the replay below requires it.
  const Drive safliya{0, 240, -1185, -1150, -130, -105, -1175, 1290, false};
  Drive natural = safliya;
  natural.needEncounter = false;
  Replay survey(kSafliya);  // observes only
  bool ring = check(m, natural, &survey).ok;
  std::printf("Al Safliya natural drive: Cruiser at path %d s %.2f after %.3f s\n", kArrivalPath, kArrivalS, survey.arrivalStep / 120.f);

  Replay replay(kSafliya);
  replay.placeStep = survey.arrivalStep - kLeadSteps;
  Result r = check(m, safliya, &replay);
  bool pairMet = (r.pairA == replay.ids[0] && r.pairB == replay.ids[1]) || (r.pairA == replay.ids[1] && r.pairB == replay.ids[0]);
  bool replayed = survey.arrivalStep > kLeadSteps && r.ok && replay.placed && pairMet && replay.alive[0] && replay.alive[1] && replay.left[0] && replay.left[1] &&
                  replay.pairGap >= 0;
  std::printf("Al Safliya replay: placed %d at %.3f s, cleared %d, cars %u %u, encounter pair %u %u, left lanes %d %d, "
              "whole-run pair gap %.3f m: %s\n",
              replay.placed, replay.placedAt, replay.cleared, replay.ids[0], replay.ids[1], r.pairA, r.pairB,
              replay.left[0], replay.left[1], replay.pairGap, replayed ? "pass" : "FAIL");

  // Negative control: the same trigger and cleared area without the pair must fail on the encounter alone.
  Replay none(kSafliya);
  none.placeStep = replay.placeStep;
  none.inject = false;
  Result n = check(m, safliya, &none);
  bool control = none.placed && !n.ok && !n.encounter && n.past && n.gap >= 0.01f;
  std::printf("Al Safliya control without the pair: placed %d, encounter %d, check %s: %s\n", none.placed, n.encounter,
              n.ok ? "passed" : "failed", control ? "pass" : "FAIL");
  std::printf("meet: bend natural %d replay %d, merge natural %d replay %d, Al Safliya natural %d replay %d control %d\n", bend,
              bendReplay, merge, mergeReplay, ring, replayed, control);
  return bend && bendReplay && merge && mergeReplay && ring && replayed && control ? 0 : 1;
}
