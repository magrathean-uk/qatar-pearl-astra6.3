#pragma once
// One key to back up: S or Down (docs/Controls.md). Input only. It reshapes the
// player's manual pedals before Motion::step and leaves physics, AI and the
// explicit R + W reverse untouched. Portable, header only.
//   At rest (or creeping, or already rolling back) a fresh press backs up at once.
//   Held from speed it brakes to a complete stop, pauses kPause, then backs up.
//   W or Up while rolling backwards brakes to a stop before driving forwards.
//   Letting go of every pedal after reversing parks the car (the App's start hold),
//   so neither forward nor backward idle creep follows.
//   Both pedals, the handbrake, the left trigger or R keep their own meaning and
//   never add reverse. Any left-trigger brake past its dead zone wins over S or
//   Down in either order, at its own strength or more.
//   Parking needs an accepted reverse: gear -1 or rolling back. R or B tapped at
//   forward speed (the gearbox refuses reverse above 1.5 m/s) just coasts.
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
  bool asked = false;     // reverse requested (S, Down, R or B) since last driving forwards
  bool reversing = false; // and accepted: gear -1 or rolling backwards
  float still = 0;        // seconds stopped while S or Down brakes
  // Keys cleared by focus loss or Command: forget the press, keep the parking intent.
  void release() { held = quick = backing = false; still = 0; }
};
// c: keyboard and gamepad as read (S or Down already braking at 1). back: S or
// Down held. pad: the left trigger after its dead zone, 0 without a controller.
// speed: Pose::speed, positive forwards. gear: Telemetry::gear from the last
// step, -1 in reverse. park is set once when the driver lets go of every pedal
// after an accepted reverse.
inline Controls drive(State &s, Controls c, bool back, float pad, float speed, int gear, float dt,
                      bool &park) {
  const bool fresh = back && !s.held, still = std::fabs(speed) < kStill;
  s.held = back;
  park = false;
  c.brake = std::max(c.brake, pad);
  if (!back || c.throttle > 0 || c.handbrake || c.reverse || pad > 0) {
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
    s.asked = true;
  else if (c.throttle > 0)
    s.asked = s.reversing = false;
  if (s.asked && (gear < 0 || speed < -kStill))
    s.reversing = true;
  if (!c.reverse && c.throttle <= 0 && c.brake <= 0 && !c.handbrake) {
    park = s.reversing;
    s.asked = s.reversing = false;
  }
  return c;
}
} // namespace pearl::reverseinput
