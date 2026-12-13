#pragma once
// Street 201 east lawn, private to StreetLife: the chain rule at the service-drive openings and the five
// pop-up sprinkler heads measured in Q_0869 .. Q_0878. Visual only: no props, no collision, no water.
#include "Geo.hpp"
#include <array>
#include <cmath>
#include <cstddef>

namespace pearl::streetlife::lawnheads {
// Posts stand every kPostStep metres along the park edge. A pair further apart than kMaxLink straddles a
// skipped post (a drive opening); no chain is hung across it.
constexpr float kPostStep = 2.2f, kMaxLink = 2.2f * 1.25f;
constexpr int64_t kDrive = 771916794;  // second east service drive, Street 201

// Head centres on the DrivewayTurf surface (x, turf y, z), world metres.
constexpr std::array<Vec3, 5> kHeads{{{-381.200f, .132f, -765.280f},   // A island front
                                      {-377.240f, .134f, -780.120f},   // B
                                      {-378.200f, .134f, -776.800f},   // C
                                      {-376.840f, .135f, -774.480f},   // D at the turf boundary
                                      {-375.120f, .129f, -775.960f}}}; // E
constexpr float kTip = .038f, kFlange = .042f, kBody = .034f, kSink = .012f;

inline bool linkable(Vec3 a, Vec3 b) { return std::hypot(b.x - a.x, b.z - a.z) <= kMaxLink; }

// One flush pop-up head: charcoal flange seated kSink into the turf, short body, aged nozzle turret whose
// orifice faces +x (the jets blow to the driver's right, into the garden). About 200 vertices.
inline void head(Geo& g, Vec3 c) {
  const Color body{.045f, .045f, .048f}, flange{.06f, .058f, .055f}, aged{.17f, .15f, .11f}, slot{.02f, .02f, .02f};
  g.lathe(c, {0, 1, 0}, {{0, -kSink}, {kFlange, -kSink}, {kFlange, .003f}, {.038f, .007f}, {kBody, .008f}}, flange, Paint, 12, false, 30);
  g.lathe(c, {0, 1, 0}, {{kBody, .008f}, {kBody, .029f}, {.030f, .034f}, {.013f, .034f}, {0, .034f}}, body, Paint, 12, false, 30);
  g.lathe(c, {0, 1, 0}, {{.011f, .033f}, {.011f, .036f}, {.009f, kTip}, {0, kTip}}, aged, Metal, 8, false, 30);
  g.box(c + Vec3{.0105f, .0355f, 0}, {.003f, .0025f, .006f}, slot, Paint);
}
}  // namespace pearl::streetlife::lawnheads
