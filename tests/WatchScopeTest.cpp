// WatchScope (docs/WatchBend.md, Scope): the turned-box confirmation in
// BrakeWatch applies only to two neighbouring short tight doglegs. This test
// formalises the boundary on the real map and shows that the neighbouring
// classes (ordinary turns, crossing turns, shared exits, opposing flows,
// through routes, the player, ghosts, lane changes) keep the stock envelope.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
using namespace pearl;

namespace {
using Sim = Motion::Impl;
using Car = Sim::Car;
int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}
const float kHl = carDims(4).length / 2, kHw = carDims(4).width / 2;

int connAt(const Sim& sim, V2 mouth) {
  for (int i = 0; i < int(sim.paths.size()); ++i)
    if (sim.paths[i].conn && len(sim.paths[i].pts.front() - mouth) < .01f) return i;
  std::fprintf(stderr, "Missing connector near %.3f,%.3f\n", mouth.x, mouth.z);
  std::exit(2);
}
// s on the connector's entry lane at its mouth.
float mouthS(const Sim& sim, int conn) {
  const Path& lane = sim.paths[sim.paths[conn].from];
  float best = 0, bd = 1e9f;
  for (float s = 0; s <= lane.len; s += 0.05f) {
    const float dd = len(sampleAt(lane, s).p - sim.paths[conn].pts.front());
    if (dd < bd) { bd = dd; best = s; }
  }
  return best;
}
Car onApproach(const Sim& sim, int conn, float back, float speed, uint32_t id) {
  Car c;
  c.path = sim.paths[conn].from; c.nextConn = conn; c.s = std::max(0.0f, mouthS(sim, conn) - back);
  c.style = 4; c.hl = kHl; c.hw = kHw; c.id = id;
  const auto sm = sampleAt(sim.paths[c.path], c.s);
  c.p = sm.p; c.h = sm.h; c.yaw = yawOf(sm.t); c.speed = speed;
  return c;
}
Sim::Drv drv(const Sim& sim, int i) {
  const Car& c = sim.cars[i];
  return {i, c.p, c.yaw, c.speed, c.path, c.s, c.nextConn, c.lat, c.hl, c.hw, c.vScale, c.T, c.id};
}
// Bodies of the two test cars only (no player or pedestrians in the way).
std::vector<Sim::Body> bodies(const Sim& sim, bool ghost) {
  std::vector<Sim::Body> B;
  sim.buildBodies(B);
  std::erase_if(B, [](const Sim::Body& b) { return b.owner != 0 && b.owner != 1; });
  if (ghost) for (auto& b : B) b.ghost = true;
  return B;
}
int watch(const Sim& sim, const Sim::Drv& d, const std::vector<Sim::Body>& B) {
  std::vector<Sim::FS> fs; float dStop; int stopConn;
  sim.walk(d.path, d.s, d.nextConn, d.lat, 48.0f, 2.0f, false, 0, 0, fs, dStop, stopConn);
  int leader = -99; float vl = 0, gap = 1e9f;
  sim.brakeWatch(d, fs, B, false, 0, 0, gap, leader, vl);
  return leader;
}
// A pose for car 1 (facing the driver's present heading) that the stock
// envelope reports on a sharp stretch of the driver's connector, that no
// coarse sample sees, and that the driver's box, turned with its lagging
// heading as BrakeWatch filters it, never touches: the case the
// confirmation would drop. False if the geometry offers none.
bool cornerPose(const Sim& sim, V2& p, float& yaw, int side) {
  const Sim::Drv d = drv(sim, 0);
  const Car& q = sim.cars[1];
  std::vector<Sim::FS> fs, fine; float dStop; int stopConn;
  sim.walk(d.path, d.s, d.nextConn, d.lat, 48.0f, 2.0f, false, 0, 0, fs, dStop, stopConn);
  sim.walk(d.path, d.s, d.nextConn, d.lat, 8.0f, Sim::kWatchStep, false, 0, 0, fine, dStop, stopConn);
  const float near = d.speed * d.speed / (2 * Sim::kComfortBrake) + Sim::kStandstillGap + Sim::kWatchCoarse;
  auto turn = [&](size_t i) {
    return (sim.paths[fs[i].path].conn || sim.paths[fs[i + 1].path].conn) &&
           std::fabs(wrap(yawOf(fs[i + 1].t) - yawOf(fs[i].t))) > Sim::kWatchTurn;
  };
  std::vector<float> yaws(fine.size(), d.yaw);
  const float follow = 1 - std::exp(-Sim::kWatchStep / (Sim::kWatchYawLag * std::max(d.speed, 1e-3f)));
  for (size_t j = 1; j < fine.size(); ++j) yaws[j] = wrap(yaws[j - 1] + wrap(yawOf(fine[j].t) - yaws[j - 1]) * follow);
  auto hit = [&](const Sim::FS& f, V2 bp, float by) { return Sim::brakeWatchHit(f.p, f.t, bp, by, q.hl, q.hw, d.hl, d.hw); };
  auto box = [&](size_t k, V2 bp, float by) {
    V2 n; float depth;
    return satObb(mkObb(fine[k].p, yaws[k], d.hl + 0.1f, d.hw + 0.25f), mkObb(bp, by, q.hl, q.hw), n, depth);
  };
  for (size_t k = 0; k < fine.size(); ++k) {
    const Sim::FS& f = fine[k];
    const size_t i = size_t(f.d / Sim::kWatchCoarse);
    if (f.d >= near || i + 1 >= fs.size() || !turn(i)) continue;
    for (float lat = -4; lat <= 4.01f; lat += 0.1f)
      for (float lon = -4.5f; lon <= 4.51f; lon += 0.25f) {
        const V2 bp = f.p + perp(f.t) * lat + f.t * lon;
        const float by = d.yaw;
        const float along = dot(bp - d.p, sampleAt(sim.paths[d.nextConn], 0).t);
        if ((side < 0 && along > -0.5f) || (side > 0 && along < 0.5f)) continue;  // behind / ahead of the driver
        if (!hit(f, bp, by) || box(k, bp, by)) continue;
        if (std::any_of(fs.begin(), fs.end(), [&](const Sim::FS& c) { return hit(c, bp, by); })) continue;
        bool boxed = false;  // no fine sample's turned box touches it at all
        for (size_t j = 0; j < fine.size() && !boxed; ++j) boxed = box(j, bp, by);
        V2 n; float depth;
        if (boxed || satObb(mkObb(d.p, d.yaw, d.hl, d.hw), mkObb(bp, by, q.hl, q.hw), n, depth)) continue;
        p = bp; yaw = by;
        return true;
      }
  }
  return false;
}
// Driver on its approach to 'a', car 1 on its approach to 'b' (moved to a
// corner pose). Returns the BrakeWatch leader, or -2 if no corner pose.
// side -1: a pose behind the driver if the geometry has one, else anywhere
// (reported in 'where'); +1: ahead only. Tries a few approach distances.
const char* where = "";
int corner(Sim& sim, int a, int b, bool ghost = false, bool player = false, float qLatTarget = 0, int side = -1) {
  const int wants[2] = {side < 0 ? -1 : side, 0};
  for (int w = 0; w < (side < 0 ? 2 : 1); ++w)
    for (float back : {2.0f, 1.0f, 0.5f}) {
      Car c = onApproach(sim, a, back, 1.5f, 1);
      Car q = b >= 0 ? onApproach(sim, b, back, 0.0f, 2) : onApproach(sim, a, back, 0.0f, 2);
      if (b < 0) q.nextConn = -1;
      sim.cars = {c, q};
      V2 p; float yaw;
      if (!cornerPose(sim, p, yaw, wants[w])) continue;
      where = wants[w] < 0 ? "behind" : wants[w] > 0 ? "ahead" : "anywhere";
      sim.cars[1].p = p; sim.cars[1].yaw = yaw; sim.cars[1].latTarget = qLatTarget;
      Sim::Drv d = drv(sim, 0);
      if (player) d.self = int(sim.cars.size());
      return watch(sim, d, bodies(sim, ghost));
    }
  return -2;
}
}  // namespace

int main() {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& sim = *m.m;
  sim.resetPlayer({-829.9f, -472.36f}, 56.72f * PI / 180);
  sim.spawnT = 100;
  sim.cars.clear();

  // 1. The G 7 lane-pinch pair (docs/LanePinch.md) is in scope both ways.
  const int A = connAt(sim, {-821.216f, -480.241f}), C = connAt(sim, {-820.071f, -477.040f});
  auto axes = [&](int i) {
    const Path& P = sim.paths[i];
    return std::pair{yawOf(sampleAt(P, 0).t), yawOf(sampleAt(P, P.len).t)};
  };
  const auto [ai, ao] = axes(A);
  const auto [ci, co] = axes(C);
  std::printf("G 7 pair: lengths %.2f/%.2f m, in-out %.3f/%.3f rad, neighbour in %.3f out %.3f rad\n", sim.paths[A].len,
              sim.paths[C].len, wrap(ao - ai), wrap(co - ci), wrap(ci - ai), wrap(co - ao));
  check(sim.doglegPair(A, kHl, C, kHl) && sim.doglegPair(C, kHl, A, kHl), "G 7 pair is a dogleg pair both ways");

  // 2. One condition broken at a time on a copy of the pair: each leaves scope.
  auto without = [&](const char* what, auto change) {
    const std::vector<Path> keep = sim.paths;
    change();
    const bool in = sim.doglegPair(A, kHl, C, kHl) || sim.doglegPair(C, kHl, A, kHl);
    sim.paths = keep;
    std::printf("  %-44s %s\n", what, in ? "IN SCOPE" : "out");
    check(!in, what);
  };
  without("neighbour connector not tight", [&] { sim.paths[C].tight = false; });
  without("neighbour connector on a ring", [&] { sim.paths[C].ring = true; });
  without("neighbour longer than its car", [&] { sim.paths[C].len = 2 * kHl + 0.01f; });
  without("same exit lane", [&] { sim.paths[C].to = sim.paths[A].to; });
  without("exit lanes on different roads", [&] { sim.paths.push_back(sim.paths[sim.paths[C].to]);
                                                   sim.paths.back().edge = -7; sim.paths[C].to = int(sim.paths.size()) - 1; });
  without("other node", [&] { sim.paths[C].node = -7; });
  without("entry lanes not neighbours", [&] { sim.paths[sim.paths[C].from].laneIdx += 2 * (sim.paths[sim.paths[C].from].laneIdx - sim.paths[sim.paths[A].from].laneIdx); });
  without("entry lanes on different roads (opposing)", [&] { sim.paths.push_back(sim.paths[sim.paths[C].from]);
                                                             sim.paths.back().edge = -7; sim.paths[C].from = int(sim.paths.size()) - 1; });
  auto rotate = [&](int i, float r, bool tailOnly) {
    Path& P = sim.paths[i];
    const V2 o = tailOnly ? P.pts[P.pts.size() - 2] : P.pts.front();
    const float cs = std::cos(r), sn = std::sin(r);
    for (size_t k = tailOnly ? P.pts.size() - 1 : 0; k < P.pts.size(); ++k) {
      const V2 v = P.pts[k] - o;
      P.pts[k] = o + V2{v.x * cs - v.z * sn, v.x * sn + v.z * cs};
    }
    rebuildCum(P);
  };
  without("neighbour exit turned 0.25 rad (ordinary turn)", [&] { rotate(C, 0.25f, true); });
  without("neighbour turned 0.25 rad off the axis", [&] { rotate(C, 0.25f, false); });
  without("neighbour turned -0.25 rad off the axis", [&] { rotate(C, -0.25f, false); });
  without("neighbour exit swapped across (crossing)", [&] { Path& P = sim.paths[C];
    P.pts.back() = sim.paths[A].pts.back() * 2 - P.pts.back(); rebuildCum(P); });
  {
    const std::vector<Path> keep = sim.paths;
    rotate(C, 0.10f, false);
    const bool in = sim.doglegPair(A, kHl, C, kHl);
    sim.paths = keep;
    std::printf("  %-44s %s\n", "neighbour turned 0.10 rad (inside kScopeAxis)", in ? "in scope" : "OUT");
    check(in, "a pair within kScopeAxis stays in scope");
  }

  // 3. Census on the real map: every pair of connectors at one node from
  // neighbouring lanes of one edge, by the first condition that fails.
  int pairs = 0, inScope = 0, notTight = 0, longer = 0, sameExit = 0, otherRoad = 0, turned = 0, crossing = 0;
  int exTurn = -1, exTurnB = -1, exCross = -1, exCrossB = -1, exExit = -1, exExitB = -1, exThru = -1, exThruB = -1;
  for (int i = 0; i < int(sim.paths.size()); ++i)
    for (int j = 0; j < int(sim.paths.size()); ++j) {
      const Path &P = sim.paths[i], &Q = sim.paths[j];
      if (i == j || !P.conn || !Q.conn || P.ring || Q.ring || P.node != Q.node || P.from < 0 || Q.from < 0 || P.to < 0 ||
          Q.to < 0 || sim.paths[P.from].edge != sim.paths[Q.from].edge ||
          std::abs(sim.paths[P.from].laneIdx - sim.paths[Q.from].laneIdx) != 1)
        continue;
      ++pairs;
      const bool in = sim.doglegPair(i, kHl, j, kHl);
      inScope += in;
      if (in) continue;
      if (!P.tight || !Q.tight) { ++notTight; if (exThru < 0 && !P.tight) { exThru = i; exThruB = j; } continue; }
      if (P.len > 2 * kHl || Q.len > 2 * kHl) { ++longer; continue; }
      if (P.to == Q.to) { ++sameExit; if (exExit < 0) { exExit = i; exExitB = j; } continue; }
      if (sim.paths[P.to].edge != sim.paths[Q.to].edge) { ++otherRoad; continue; }
      bool cross = false;
      for (size_t a = 0; a + 1 < P.pts.size(); ++a)
        for (size_t b = 0; b + 1 < Q.pts.size(); ++b) cross |= segIntersect(P.pts[a], P.pts[a + 1], Q.pts[b], Q.pts[b + 1]);
      if (cross) { ++crossing; if (exCross < 0) { exCross = i; exCrossB = j; } continue; }
      ++turned;
      if (exTurn < 0) { exTurn = i; exTurnB = j; }
    }
  std::printf("Census: %d ordered neighbour-lane connector pairs; in scope %d; out: not tight %d, longer than car %d, "
              "same exit %d, exits on other roads %d, crossing %d, turned or side swapped %d\n",
              pairs, inScope, notTight, longer, sameExit, otherRoad, crossing, turned);
  check(inScope >= 2 && inScope * 10 < pairs, "dogleg pairs are a narrow class of neighbour-lane connector pairs");

  // 4. Behaviour: a corner pose the turned box would drop. Inside scope it is
  // dropped; in every neighbouring class the stock envelope still reports it.
  auto expect = [&](const char* what, int got, bool named) {
    std::printf("  %-52s %s%s%s\n", what, got == -2 ? "no corner pose" : got == 1 ? "names it" : "drops it", got == -2 ? "" : ", neighbour ", got == -2 ? "" : where);
    if (got != -2) check((got == 1) == named, what);
    return got != -2;
  };
  const int g7 = corner(sim, C, A);
  check(g7 == -2 || std::string_view(where) == "behind", "G 7 corner pose lies behind the driver");
  check(expect("G 7 dogleg pair, neighbour on its approach", g7, false), "G 7 corner pose exists");
  int stockSeen = 0;
  stockSeen += expect("G 7 pair, neighbour ahead of the driver", corner(sim, C, A, false, false, 0, 1), true);
  stockSeen += expect("G 7 driver, player driving", corner(sim, C, A, false, true), true);
  stockSeen += expect("G 7 pair, neighbour body a look-ahead ghost", corner(sim, C, A, true), true);
  stockSeen += expect("G 7 pair, neighbour shifting lane", corner(sim, C, A, false, false, 0.5f), true);
  stockSeen += expect("G 7 driver, neighbour on no connector (through lane)", corner(sim, C, -1), true);
  // Ordinary tight turns and crossing turns are absent among neighbour-lane
  // pairs (census above), so take them anywhere on the map: a tight turn of
  // more than kScopeAxis beside another connector at its node, and one
  // whose centreline crosses another's. Each class tries examples until the
  // geometry offers a corner pose behind the driver.
  std::vector<std::pair<int, int>> turns, crossings;
  for (int i = 0; i < int(sim.paths.size()); ++i) {
    const Path& P = sim.paths[i];
    if (!P.conn || P.ring || !P.tight || P.from < 0) continue;
    const auto [pi, po] = axes(i);
    if (std::fabs(wrap(po - pi)) <= Sim::kScopeAxis) continue;
    for (int j = 0; j < int(sim.paths.size()); ++j) {
      const Path& Q = sim.paths[j];
      if (j == i || !Q.conn || Q.node != P.node || Q.from < 0) continue;
      bool cross = false;
      for (size_t a = 0; a + 1 < P.pts.size(); ++a)
        for (size_t b = 0; b + 1 < Q.pts.size(); ++b) cross |= segIntersect(P.pts[a], P.pts[a + 1], Q.pts[b], Q.pts[b + 1]);
      (cross ? crossings : turns).push_back({i, j});
    }
  }
  auto firstPose = [&](const char* what, const std::vector<std::pair<int, int>>& list) {
    int tried = 0;
    for (auto [i, j] : list) {
      if (++tried > 200) break;
      const int got = corner(sim, i, j);
      if (got != -2) return expect(what, got, true);
    }
    return expect(what, -2, true);
  };
  stockSeen += firstPose("ordinary tight turns side by side", turns);
  stockSeen += firstPose("crossing turns", crossings);
  if (exExit >= 0) stockSeen += expect("turns into one exit lane", corner(sim, exExit, exExitB), true);
  if (exThru >= 0) stockSeen += expect("through or gentle connector beside", corner(sim, exThru, exThruB), true);
  // Opposing flow: the neighbour's connector from the other carriageway at the same node.
  int opp = -1;
  for (int j = 0; j < int(sim.paths.size()) && opp < 0; ++j) {
    const Path& Q = sim.paths[j];
    if (Q.conn && Q.node == sim.paths[C].node && Q.from >= 0 && sim.paths[Q.from].edge != sim.paths[sim.paths[C].from].edge) opp = j;
  }
  if (opp >= 0) stockSeen += expect("opposing flow at the same node", corner(sim, C, opp), true);
  check(stockSeen >= 4, "the stock envelope is shown on at least four neighbouring classes");

  // 5. The neighbour's place along the pair's entry axis: beside or behind is
  // in scope, ahead (the driver's nose can reach its rear) is not.
  {
    sim.cars = {onApproach(sim, A, 2.0f, 1.5f, 1), onApproach(sim, C, 2.0f, 0.0f, 2)};
    const V2 axis = sampleAt(sim.paths[A], 0).t;
    const Sim::Drv d = drv(sim, 0);
    const Car& q = sim.cars[1];
    auto at = [&](float lon) {
      const V2 p = d.p + axis * lon + perp(axis) * dot(q.p - d.p, perp(axis));
      return sim.watchScope(d, Sim::Body{p, {}, q.yaw, q.hl, q.hw, 1, false, q.h});
    };
    std::printf("  neighbour 3 m behind %d, 0.1 m behind %d, 0.1 m ahead %d, 3 m ahead %d (1 = in scope)\n", at(-3), at(-0.1f), at(0.1f), at(3));
    check(at(-3) && at(-0.1f) && !at(0.1f) && !at(3), "only a neighbour beside or behind is in scope");
    Sim::Drv p = d; p.self = int(sim.cars.size());
    check(!sim.watchScope(p, Sim::Body{q.p, {}, q.yaw, q.hl, q.hw, 1, false, q.h}), "player driver out of scope");
    check(!sim.watchScope(d, Sim::Body{q.p, {}, q.yaw, q.hl, q.hw, -1, false, q.h}), "player or pedestrian body out of scope");
    sim.cars[1].backLeft = 1;
    check(!sim.watchScope(d, Sim::Body{q.p, {}, q.yaw, q.hl, q.hw, 1, false, q.h}), "neighbour backing off out of scope");
  }

  std::printf(failures ? "WatchScopeTest FAILED\n" : "WatchScopeTest passed\n");
  return failures ? 1 : 0;
}
