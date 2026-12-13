// Real, unmodified Qanat start. At 291.367 s a Cruiser turning west into 618352038
// hit a car stopped at its line on the opposite lane. The lane follower saw no leader.
// Built with -fno-access-control: the Al Safliya replay places two recorded cars
// through Motion's private state (tests/check-meet.sh, docs/TrafficClearance.md).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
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
constexpr float kArrivalS = 0.37f, kArrivalBefore = 1.5f;
constexpr int kLeadSteps = 218;
const V2 kClock{-1170, -107};

struct Replay {
  // The pair is placed kLeadSteps before the current Cruiser's own first arrival at the recorded
  // encounter point, measured on the natural drive (identical up to that step), so the recorded
  // timing between the pair and the Cruiser is kept although today's pilot is faster on the ring.
  int placeStep = -1;  // -1: survey only, record arrivalStep
  bool inject = true;  // false: the negative control clears the same area and adds nothing
  int arrivalStep = -1;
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
    if (arrivalStep < 0 && s.ap.path == kArrivalPath && s.ap.s >= kArrivalS && s.ap.s < kArrivalBefore) arrivalStep = step;
    if (!placed && step == placeStep) {
      placed = true; placedAt = step / 120.f;
      // A local scene: the recorded pair alone within 45 m of the clock.
      size_t before = s.cars.size();
      std::erase_if(s.cars, [](const Sim::Car& c) { return len(c.p - kClock) < 45; });
      cleared = int(before - s.cars.size());
      if (inject) for (int k = 0; k < 2; ++k) {
        const Recorded& r = kPair[k];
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
    for (const auto& q : s.cars) for (int k = 0; k < 2; ++k) if (q.id == ids[k]) c[k] = &q;
    for (int k = 0; k < 2; ++k) {
      if (!c[k]) continue;
      alive[k] = true;
      if (c[k]->path != kPair[k].path) left[k] = true;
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
struct Result { bool ok = false, encounter = false, past = false; float gap = 100, pairGap = 100; uint32_t pairA = 0, pairB = 0; };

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
      if (p.p.x < drive.pastX) past = true;
      for (const auto& q : m.traffic()) {
        if (std::abs(q.pose.p.y - p.p.y) > 1.3f || length(q.pose.p - p.p) > 10) continue;
        if (dot(forward(p.yaw), forward(q.pose.yaw)) < -0.5f) met = true;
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
  std::printf("Key %d %d s, %.1f m, longest stop %.2f s, %d hits, encounter %d, passed %d, minimum player gap %.3f m, pair gap %.3f m\n",
              drive.key, drive.seconds, t.odometer, longest / 120.f, t.hits, encounter, past, gap, pairGap);
  if ((drive.needEncounter && !encounter) || !past || gap < 0.01f || pairGap < 0 || t.hits || longest > 15 * 120 ||
      t.odometer < drive.metres) {
    std::fputs(m.debugState().c_str(), stdout);
    return res;
  }
  res.ok = true;
  return res;
}
} // namespace

int main() {
  pearl::Motion m;
  m.init(pearl::loadMap("assets/pearl.map"));
  bool bend = check(m, {1, 300, -1605, -1555, -265, -240, -1585, 2040}).ok;
  // From Corso Venezia the skew merge caught the corner of a stationary car at
  // (-446,-562). A false leader stopped the player at 969.9 m for over 17 minutes.
  bool merge = check(m, {6, 180, -465, -439, -575, -542, -455, 1000}).ok;
  // Al Safliya. A car in the next lane stopped the car ahead of the player
  // on connector 20432 even though the two vehicles' paths were clear.
  // The natural drive keeps every threshold except the pair encounter, which
  // the sealed-ring guard has removed from this start; the replay below requires it.
  const Drive safliya{0, 240, -1185, -1150, -130, -105, -1175, 1290, false};
  Drive natural = safliya;
  natural.needEncounter = false;
  Replay survey;  // observes only
  bool ring = check(m, natural, &survey).ok;
  std::printf("Al Safliya natural drive: Cruiser at path %d s %.2f after %.3f s\n", kArrivalPath, kArrivalS, survey.arrivalStep / 120.f);

  Replay replay;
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
  Replay none;
  none.placeStep = replay.placeStep;
  none.inject = false;
  Result n = check(m, safliya, &none);
  bool control = none.placed && !n.ok && !n.encounter && n.past && n.gap >= 0.01f;
  std::printf("Al Safliya control without the pair: placed %d, encounter %d, check %s: %s\n", none.placed, n.encounter,
              n.ok ? "passed" : "failed", control ? "pass" : "FAIL");
  return bend && merge && ring && replayed && control ? 0 : 1;
}
