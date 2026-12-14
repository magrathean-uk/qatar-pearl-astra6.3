#pragma once
// Shoulder lock (docs/ShoulderLock.md). Pure decision and box geometry, no
// engine types, so the rule can be checked on its own. Motion's Impl gathers
// the facts in src/ShoulderLock.inl.
//
// A traffic car that has just entered a tight turning connector stops beside
// the standing hands-free Cruiser: its turn meets the Cruiser, and the Cruiser
// holds it as its leader. unlockBack plans a short withdrawal whose end pose
// clears the Cruiser's sweep, but the per-step reverse check refuses any step
// whose 0.1 m box meets the Cruiser, and the two already stand closer than
// that. The first step is refused, the plan is dropped and made again every
// step, for good. Let a reverse step through only when the Cruiser is the one
// body in that box, the pair hold each other, the Cruiser stands, and the step
// leaves the bodies apart and no closer than they stand now.
#include <algorithm>
#include <cmath>

namespace pearl::shoulderlock {

// An oriented footprint: centre, unit forward and right axes, half extents.
struct Box { float cx = 0, cz = 0, fx = 0, fz = 0, rx = 0, rz = 0, hl = 0, hw = 0; };

// Separation of two footprints along the best of their four face axes: positive
// when apart, zero or negative when they touch or overlap.
inline float gap(const Box& a, const Box& b) {
  const float dx = b.cx - a.cx, dz = b.cz - a.cz;
  const float axes[4][2] = {{a.fx, a.fz}, {a.rx, a.rz}, {b.fx, b.fz}, {b.rx, b.rz}};
  float best = -1e9f;
  for (const auto& u : axes) {
    auto half = [&](const Box& k) {
      return k.hl * std::fabs(k.fx * u[0] + k.fz * u[1]) + k.hw * std::fabs(k.rx * u[0] + k.rz * u[1]);
    };
    best = std::max(best, std::fabs(dx * u[0] + dz * u[1]) - half(a) - half(b));
  }
  return best;
}

struct Facts {
  // Cruiser
  bool sweep = false;            // hands-free: a predicted sweep exists this step
  float speed = 0;               // |forward speed| m/s
  bool waitsOnCar = false;       // its wait edge is this car
  // Car, taking one step of a planned withdrawal
  bool onConn = false;           // it stands on a junction connector
  bool waitsOnCruiser = false;   // its wait edge is the Cruiser
  bool alongside = false;        // the Cruiser is beside or facing it (sideBy or headOn)
  bool otherInBox = false;       // another traffic body meets the step's 0.1 m box
  float gapNow = 0;              // body separation from the Cruiser where it stands
  float gapAfter = 0;            // the same after the step
};

constexpr float kStill = 0.05f;   // m/s: the Cruiser stands, as for the planning allowance in reverseClear
constexpr float kNoise = 1e-4f;   // m: float noise on an unchanged separation, as for exitBackStep

// The cheap facts, checked before any geometry.
inline bool candidate(const Facts& f) {
  return f.sweep && f.speed < kStill && f.waitsOnCar && f.onConn && f.waitsOnCruiser;
}

// The step may go: every fact holds and the separation does not shrink.
inline bool step(const Facts& f) {
  return candidate(f) && f.alongside && !f.otherInBox && f.gapAfter > 0 && f.gapAfter >= f.gapNow - kNoise;
}

}  // namespace pearl::shoulderlock
