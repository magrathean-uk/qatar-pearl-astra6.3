// The Cruiser held for good at the roundabout exit of the motion test city
// (docs/RingGhost.md). Replays MotionTest section 8 and probes the release
// rule on the recorded standstill. -DRG_BASELINE builds against a
// Motion.cpp without the pilotLeaves hook and expects the hold.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#define main motionTestMain
#include "MotionTest.cpp"
#undef main

namespace rg {
using Impl = Motion::Impl;
int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}

// Independent rectangle geometry: corners, overlap and clearance.
struct Box { V2 k[4]; };
Box box(V2 p, float yaw, float hl, float hw) {
  V2 f{std::sin(yaw), -std::cos(yaw)}, r{-f.z, f.x};
  return {{p + f * hl + r * hw, p + f * hl - r * hw, p - f * hl - r * hw, p - f * hl + r * hw}};
}
float pointSeg(V2 p, V2 a, V2 b) {
  V2 ab = b - a; float t = std::clamp(dot(p - a, ab) / dot(ab, ab), 0.0f, 1.0f);
  return len(p - (a + ab * t));
}
bool apart(const Box& a, const Box& b) {
  for (const Box* s : {&a, &b}) for (int e = 0; e < 2; e++) {
    V2 ax = s->k[e + 1] - s->k[e];
    float lo1 = 1e9f, hi1 = -1e9f, lo2 = 1e9f, hi2 = -1e9f;
    for (V2 q : a.k) { lo1 = std::min(lo1, dot(q, ax)); hi1 = std::max(hi1, dot(q, ax)); }
    for (V2 q : b.k) { lo2 = std::min(lo2, dot(q, ax)); hi2 = std::max(hi2, dot(q, ax)); }
    if (hi1 < lo2 || hi2 < lo1) return true;
  }
  return false;
}
float clearance(const Box& a, const Box& b) {
  if (!apart(a, b)) return -1;
  float d = 1e9f;
  for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) {
    d = std::min(d, pointSeg(a.k[i], b.k[j], b.k[(j + 1) % 4]));
    d = std::min(d, pointSeg(b.k[i], a.k[j], a.k[(j + 1) % 4]));
  }
  return d;
}

// MotionTest section 8: autopilot from the west arm through the ring.
void replay() {
  Sim s(true); Pose sp = s.mo.spawnNear(P(340, 300), 3.14159265f / 2); s.mo.reset(sp.p, sp.yaw);
  Impl& I = *s.mo.m;
  float minC = 1e9f, lock = 0, maxLock = 0, gap = 1e9f, firstRelease = -1; bool passed = false; int releases = 0;
  for (int k = 0; k < 120 * 60; k++) {
    Controls c = s.mo.autopilot();
#ifndef RG_BASELINE
    for (const auto& q : I.cars)
      if (q.speed < 0.05f && I.pilotLeaves(q, I.pilotContact(mkObb(q.p, q.yaw, q.hl, q.hw), q.h, 0.15f))) {
        if (firstRelease < 0) firstRelease = k / 60.0f;
        releases++;
      }
#endif
    s.mo.step(1.0f / 60, c);
    Pose p = s.mo.player(); float d = std::hypot(p.p.x - 450, p.p.z - 300);
    minC = std::min(minC, d); if (minC < 24 && d > 60) passed = true;
    bool held = false;
    for (const auto& q : I.cars) {
      if (len(q.p - I.P.p) < 10) gap = std::min(gap, clearance(box(I.P.p, I.P.yaw, HL, HW), box(q.p, q.yaw, q.hl, q.hw)));
      held |= std::fabs(I.P.u) < 0.05f && I.ap.waitingFor == q.id && q.waitingFor == Impl::kPlayerPass && q.speed < 0.05f;
    }
    lock = held ? lock + 1.0f / 60 : 0; maxLock = std::max(maxLock, lock);
  }
  std::printf("replay: passed %d, min dist to centre %.1f, longest mutual hold %.2f s, min body gap %.3f m, hits %d, releases %d from %.2f s\n",
              int(passed), minC, maxLock, gap, s.mo.telemetry().hits, releases, firstRelease);
#ifdef RG_BASELINE
  check(!passed && maxLock > 60, "baseline reproduces the exit hold");
#else
  check(passed, "left the roundabout");
  check(maxLock < 2, "no lasting mutual hold");
  check(releases > 0, "the release fired in the replay");
#endif
  check(minC < 26, "reached the ring");
  check(gap > 0, "bodies never overlap");
  check(s.mo.telemetry().hits == 0, "no hits");
}

#ifndef RG_BASELINE
// The recorded standstill on the stock build (from 40.6 s): the Cruiser
// just off the exit, 0.43 m off its lane centre with the wheel still
// turned, and the entering car standing beside its rear corner.
int laneAt(const Impl& I, V2 p, float yaw) {
  int best = -1; float bd = 1e9f;
  for (int i = 0; i < int(I.paths.size()); i++) {
    const Path& L = I.paths[i]; if (L.conn) continue;
    for (float s = 0; s < L.len; s += 0.5f) {
      Smp m = sampleAt(L, s);
      if (dot(fwd2(yaw), m.t) > 0.9f && len(m.p - p) < bd) { bd = len(m.p - p); best = i; }
    }
  }
  return best;
}
void probes() {
  Sim s(false); s.mo.reset(P(422.718f, 298.881f), -1.8181f);
  Impl& I = *s.mo.m;
  I.P.steer = 0.2433f;  // wheel still turned from the exit
  Impl::Car c; c.id = 2; c.style = 0; c.hl = 2.45f; c.hw = 0.93f;
  c.p = {420.855f, 301.55f}; c.yaw = 1.571f; c.path = laneAt(I, c.p, c.yaw);
  c.s = dot(c.p - I.paths[c.path].pts.front(), fwd2(c.yaw)); c.h = sampleAt(I.paths[c.path], c.s).h;
  c.leaderDbg = -1; c.waitingFor = Impl::kPlayerPass; c.idle = 6;
  auto leaves = [&](Impl::Car q, float* margin = nullptr) {
    I.cars = {q}; I.publish(); s.mo.autopilot(); I.cars = {q};
    float g = I.pilotContact(mkObb(q.p, q.yaw, q.hl, q.hw), q.h, 0.15f);
    if (margin) *margin = g;
    return I.pilotLeaves(q, g);
  };
  float g = -1, g0 = I.pilotContact(mkObb(c.p, c.yaw, c.hl, c.hw), c.h, 0);
  bool base = leaves(c, &g);
  g0 = I.pilotContact(mkObb(c.p, c.yaw, c.hl, c.hw), c.h, 0);
  std::printf("standstill: margin contact at %.2f m, body contact %s, release %d\n", g, g0 > 1e8f ? "none" : "yes", int(base));
  check(g == 0 && g0 > 1e8f && base, "recorded standstill is released");
  // The same pose with the wheel straight: the rear corner first swings
  // 3 cm closer, so the margin brake stays.
  I.P.steer = 0; check(!leaves(c), "straight wheel keeps the brake"); I.P.steer = 0.2433f;
  Impl::Car m = c; m.speed = 1; check(!leaves(m), "moving car keeps the brake");
  m = c; m.leaderDbg = 4; check(!leaves(m), "car not waiting on the Cruiser keeps the brake");
  m = c; m.p = m.p - V2{0, 0.25f}; check(!leaves(m), "touching car keeps the brake");
  // Nose to nose 8 cm ahead of the Cruiser: same margin contact, but the sweep closes.
  m = c; m.yaw = I.P.yaw + 3.14159265f; m.p = I.P.p + fwd2(I.P.yaw) * (HL + m.hl + 0.08f);
  m.path = laneAt(I, m.p, m.yaw); m.s = 0; m.h = c.h;
  float gm = -1; bool closing = leaves(m, &gm);
  std::printf("closing sweep: margin contact at %.2f m, release %d\n", gm, int(closing));
  check(gm == 0 && !closing, "closing sweep keeps the brake");
}
#endif
}  // namespace rg

int main() {
  rg::replay();
#ifndef RG_BASELINE
  rg::probes();
#endif
  std::printf(rg::failures ? "ringghost: %d failed\n" : "ringghost: ok\n", rg::failures);
  return rg::failures ? 1 : 0;
}
