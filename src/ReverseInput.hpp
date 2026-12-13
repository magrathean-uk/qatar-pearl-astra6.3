#pragma once
// One key to back up: S or Down (docs/Controls.md). Input only. It reshapes the
// player's manual pedals before Motion::step and leaves physics, AI and the
// explicit R + W reverse untouched. Portable, header only.
//   At rest (or creeping, or already rolling back) a fresh press backs up at once.
//   Held from speed it brakes to a complete stop, pauses kPause, then backs up.
//   W or Up while rolling backwards brakes to a stop before driving forwards.
//   Letting go of every pedal after reversing parks the car (the App's start hold),
//   so neither forward nor backward idle creep follows.
//   Both pedals, the handbrake or R keep their own meaning and never add reverse.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
namespace pearl::reverseinput {
inline constexpr float kStill = .05f; // m/s: braked to a standstill (Motion holds a braked car at 0 below .04)
inline constexpr float kCreep = 2.5f; // m/s: idle creep tops out at 2.2, so a fresh press below this is "at rest"
inline constexpr float kPause = .9f;  // s: stationary pause when S is held through a stop from speed
struct State {
  bool held = false;      // S or Down down at the previous tick
  bool quick = false;     // this press began at rest or creeping: back up as soon as stopped
  bool backing = false;   // S or Down now drives backwards
  bool reversing = false; // the driver has reversed since last driving forwards
  float still = 0;        // seconds stopped while S or Down brakes
  // Keys cleared by focus loss or Command: forget the press, keep the parking intent.
  void release() { held = quick = backing = false; still = 0; }
};
// c: keyboard and gamepad as read (S or Down already braking at 1). back: S or
// Down held. speed: Pose::speed, positive forwards. park is set once when the
// driver lets go of every pedal after reversing.
inline Controls drive(State &s, Controls c, bool back, float speed, float dt, bool &park) {
  const bool fresh = back && !s.held, still = std::fabs(speed) < kStill;
  s.held = back;
  park = false;
  if (!back || c.throttle > 0 || c.handbrake || c.reverse) {
    s.quick = s.backing = false;
    s.still = 0;
    if (c.throttle > 0 && !c.reverse && speed < -kStill) { // forwards while rolling back: stop first
      c.brake = std::max(c.brake, c.throttle);
      c.throttle = 0;
    }
  } else {
    if (fresh) {
      s.quick = speed < kCreep;
      s.backing = speed < kStill; // at rest or already rolling backwards
    }
    if (!s.backing) {
      s.still = still ? s.still + dt : 0;
      s.backing = still && (s.quick || s.still >= kPause - dt * .5f);
    }
    if (s.backing) {
      c.throttle = 1;
      c.brake = 0;
      c.reverse = true;
    }
  }
  if (c.reverse)
    s.reversing = true;
  else if (c.throttle > 0)
    s.reversing = false;
  else if (s.reversing && c.brake <= 0 && !c.handbrake) {
    park = true;
    s.reversing = false;
  }
  return c;
}
} // namespace pearl::reverseinput
