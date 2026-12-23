// Lane taper (docs/LaneTaper.md). Pure geometry checks of LaneTaper.hpp, without the engine.
// Built with -DLANETAPER_SURVEY it surveys instead: build the shipped map's road graph (Motion::init only) and list
// every near-straight connector that joins lane ends with a lateral step, with the room each lane end has to take
// part of the step legally.
#include "LaneTaper.hpp"
#include <cmath>
#include <cstdio>
#ifdef LANETAPER_SURVEY
#include <bits/stdc++.h>
#define private public
#include "Motion.cpp"
#undef private
#include "Map.hpp"
using namespace pearl;
#endif
using namespace pearl::lanetaper;

#ifdef LANETAPER_SURVEY
int main() {
  const auto map = loadMap("assets/pearl.map");
  Motion mo; mo.init(map);
  auto& I = *mo.m;
  const float kRes = reserveCurvature();
  int n = 0, over = 0, legalFix = 0, twoToOne = 0;
  std::printf("conn len step turn | in(off half ow len) out(off half ow len) | peakK bezK cosLen | roomIn roomOut resid tight\n");
  for (int pi = 0; pi < int(I.paths.size()); pi++) {
    const Path& C = I.paths[pi];
    if (!C.conn || std::fabs(C.turn) > 0.3f) continue;
    const Path& A = I.paths[C.from]; const Path& B = I.paths[C.to];
    Smp s0 = sampleAt(A, A.len - C.inTrim), s1 = sampleAt(B, C.outTrim);
    V2 dlt = s1.p - s0.p; float step = dot(dlt, perp(s0.t)), along = dot(dlt, s0.t);
    if (std::fabs(step) < 0.3f) continue;
    n++;
    float peak = 0; for (float k : C.kap) peak = std::max(peak, k);
    bool left = step < 0;  // perp(t) is +right of travel (laneOffset convention)
    const Edge& ea = I.edges[A.edge]; const Edge& eb = I.edges[B.edge];
    float rIn = legalRoom(A.off, ea.half, ea.oneway, left, HW);
    float rOut = legalRoom(B.off, eb.half, eb.oneway, !left, HW);
    float resid = std::max(0.0f, std::fabs(step) - rIn - rOut);
    float bz = bezierShiftCurvature(step, along);
    over += bz > kRes; legalFix += resid < 0.05f; twoToOne += !ea.oneway && eb.oneway;
    std::printf("%5d %5.2f %5.2f %+5.2f | %+5.2f %4.2f %d %6.1f  %+5.2f %4.2f %d %6.1f | %5.3f %5.3f %5.1f | %4.2f %4.2f %4.2f %d\n",
                pi, C.len, step, C.turn, A.off, ea.half, int(ea.oneway), A.len, B.off, eb.half, int(eb.oneway), B.len,
                peak, bz, minShiftLength(step, kRes), rIn, rOut, resid, int(C.tight));
  }
  std::printf("SURVEY lane-offset straight connectors %d, Bezier over reserve %d, two-way into one-way %d, fully absorbable by legal lane room %d (reserve k %.3f)\n",
              n, over, twoToOne, legalFix, kRes);
  return 0;
}
#else
static int fails = 0;
static void expect(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); fails += !ok; }

int main() {
  const float kRes = reserveCurvature();
  expect(std::fabs(kRes - 0.1585f) < 0.002f, "reserve curvature 0.158 1/m at 0.425 rad on 2.85 m");
  // ChassisArc's synthetic case: 1.55 m in 5.5 m Bezier with parallel ends sits around the reserve
  float b55 = bezierShiftCurvature(1.55f, 5.5f);
  expect(b55 > 0.2f, "1.55 m step in 5.5 m Bezier peaks above the reserve");
  // 11863: 1.48 m in 1.73 m is far beyond full lock (0.5 rad -> 0.191 1/m)
  expect(bezierShiftCurvature(1.48f, 1.73f) > 1.0f, "1.48 m in 1.73 m needs curvature over 1 1/m");
  // the gentlest shift of 1.55 m within the reserve needs about 7 m
  float L = minShiftLength(1.55f, kRes);
  expect(L > 6.8f && L < 7.1f, "1.55 m shift within reserve needs ~6.9 m along");
  expect(std::fabs(cosineShiftCurvature(1.55f, L) - kRes) < 1e-3f, "cosine length inverse");
  // a two-way right lane (off 1.55, half 3.10) has 0.31 m towards the centre line; a one-way lane on half 1.55
  // has 0.46 m to its right
  expect(std::fabs(legalRoom(1.55f, 3.10f, false, true) - 0.31f) < 0.01f, "two-way lane room to centre 0.31 m");
  expect(std::fabs(legalRoom(0.0f, 1.55f, true, false) - 0.46f) < 0.01f, "one-way lane room right 0.46 m");
  std::printf("LANETAPER %s\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
#endif
