#pragma once
// Hands-free tour director: a portable, deterministic layer over Motion::autopilot().
// It never moves the car itself. Each fixed tick it receives the public player pose and the
// autopilot's controls, and returns the controls a calm driver would apply plus a head gaze for
// the camera. Steering always comes from the autopilot, so every route choice is the public
// road graph's own. The only additions are one braking manoeuvre to a full stop on the crest
// of the Street 201 bridge, a look out of the left window while stationary, and a gentle pull
// away. Manual input cancels it immediately; the gaze then eases back to centre.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>

namespace pearl::tour {
constexpr float pi = 3.14159265358979323846f;

// Start of the tour: spawns.txt line 1 (Qanat Quartier), used when the file is unavailable.
constexpr float startX = -386.56f, startZ = -753.32f, startYawDeg = 13.31f;

struct Script {
  Vec3 stop{-349.1f, 0, -858.5f}; // crest of the Street 201 bridge, northbound lane (yaw ~26 deg)
  float triggerRadius = 60;       // the stop is armed only on this approach
  float approachSpeed = 7.7f;   // m/s through the narrow approach and crossing
  float startDecel = 2.1f;        // m/s^2 planned constant deceleration (about 0.21 g). 1.9-2.2 all
                                  // clear the Qanat junction; slower stops meet a traffic queue there.
  float hold = 4.6f;              // seconds fully stationary
  float gazeYaw = -1.69f;         // left, through the side window, along the Qanat canal
  float gazePitch = -.018f;        // slightly down to the water below the parapet
  float gazeIn = .35f, gazeRise = 1.25f, gazeHoldFull = 1.75f, gazeFall = 1.15f;
  float pullAway = 3.5f;          // seconds of gentle throttle when moving off
  float pullThrottle = .34f;      // throttle ceiling while moving off
};

enum class Phase { Off, Approach, Stopping, Holding, Away, Free };

inline float smooth(float t) {
  t = std::clamp(t, 0.f, 1.f);
  return t * t * (3 - 2 * t);
}
// Radial dead zone with rescaling: removes resting stick drift without a jump at the edge.
inline void deadZone(float &x, float &y, float dead) {
  float r = std::hypot(x, y);
  if (r <= dead || r < 1e-6f) {
    x = y = 0;
    return;
  }
  float k = std::min(1.f, (r - dead) / (1 - dead)) / r;
  x *= k;
  y *= k;
}
inline float deadZone(float v, float dead) {
  float a = std::abs(v);
  return a <= dead ? 0.f : std::copysign(std::min(1.f, (a - dead) / (1 - dead)), v);
}
// Critically damped approach (no overshoot), frame-rate independent.
inline float spring(float current, float target, float rate, float dt) {
  return current + (target - current) * (1 - std::exp(-rate * dt));
}
// Any driving input takes over the tour: W/S/A/D, arrows, triggers, handbrake or reverse.
inline bool takeover(const Controls &manual) {
  return manual.throttle > .1f || manual.brake > .1f || std::abs(manual.turn) > .15f ||
         manual.handbrake || manual.reverse;
}

class Director {
 public:
  Script script;
  void start() {
    active_ = true;
    phase_ = Phase::Approach;
    clock_ = phaseClock_ = 0;
    brake_ = throttle_ = pedal_ = decel_ = lastSpeed_ = 0;
  }
  void cancel() {
    active_ = false;
    phase_ = Phase::Off;
  }
  bool active() const { return active_; }
  Phase phase() const { return phase_; }
  float clock() const { return clock_; }
  float yaw() const { return yaw_; }
  float pitch() const { return pitch_; }
  // Centre the head instantly (jumps and resets).
  void centre() { yaw_ = pitch_ = 0; }

  // One fixed tick. pilot is Motion::autopilot() for this tick. Returns the controls to apply.
  Controls step(const Pose &p, const Controls &pilot, float dt) {
    if (!active_) {
      yaw_ = spring(yaw_, 0, 3.f, dt);
      pitch_ = spring(pitch_, 0, 3.f, dt);
      return pilot;
    }
    clock_ += dt;
    phaseClock_ += dt;
    Controls c = pilot;
    float v = std::max(p.speed, 0.f);
    Vec3 to = script.stop - p.p;
    to.y = 0;
    float along = dot(to, forward(p.yaw)), distance = length(to);
    float gazeYaw = 0, gazePitch = 0;
    float lastSpeed = lastSpeed_;
    lastSpeed_ = v;
    switch (phase_) {
    case Phase::Approach:
      // Take the first crossing at a gentle pace. Keep any earlier braking
      // requested by traffic control and ease off as the bridge comes into view.
      c.throttle = std::min(c.throttle, std::clamp(.14f + .49f * (script.approachSpeed - v), 0.f, .48f));
      if (distance < script.triggerRadius && along > 0 &&
          along < v * v / (2 * script.startDecel) + .5f)
        enter(Phase::Stopping);
      break;
    case Phase::Stopping: {
      // Constant-deceleration guidance to the crest: the needed rate is re-solved every tick and
      // the pedal is trimmed against the measured deceleration, so slope, engine braking and drag
      // are absorbed without a speed table. The pedal never drops below Motion's creep threshold.
      // Below 2 m/s the planned point slides 0.5 m on, so the pedal eases off before the car settles.
      float ease = .5f * std::clamp(1 - v / 2.f, 0.f, 1.f), reach = along + ease;
      float need = reach > .25f ? v * v / (2 * reach) : 3.f;
      float measured = (lastSpeed - v) / dt;
      decel_ = spring(decel_, measured, 12.f, dt);
      pedal_ = std::clamp(pedal_ + .3f * (need - decel_) * dt, .042f, .45f);
      brake_ = slew(brake_, pedal_, .8f, dt);
      c.throttle = 0;
      c.brake = std::max(brake_, pilot.brake);
      if (v < .02f)
        enter(Phase::Holding);
      break;
    }
    case Phase::Holding: {
      brake_ = slew(brake_, .3f, .6f, dt);
      c.throttle = 0;
      c.brake = std::max(brake_, pilot.brake);
      const Script &s = script;
      float t = phaseClock_;
      float up = smooth((t - s.gazeIn) / s.gazeRise);
      float down = smooth((t - s.gazeIn - s.gazeRise - s.gazeHoldFull) / s.gazeFall);
      float g = up * (1 - down);
      gazeYaw = s.gazeYaw * g;
      gazePitch = s.gazePitch * g;
      if (t >= s.hold)
        enter(Phase::Away);
      break;
    }
    case Phase::Away:
      // The driver lifts off the brake and rolls on the throttle; the autopilot keeps its own
      // braking for traffic ahead.
      throttle_ = slew(throttle_, std::min(pilot.throttle, script.pullThrottle), .3f, dt);
      c.throttle = std::min(pilot.throttle, throttle_);
      if (phaseClock_ > script.pullAway)
        enter(Phase::Free);
      break;
    case Phase::Free:
    case Phase::Off:
      break;
    }
    if (phase_ == Phase::Approach || phase_ == Phase::Free)
      gazeYaw = cue(p, -292, -950, -316, -952, 40, .075f) + .04f * std::clamp(pilot.turn, -1.f, 1.f);
    // The explicit gaze profile is already smooth; the spring only removes corners on cue changes.
    float rate = phase_ == Phase::Holding ? 14.f : 2.2f;
    yaw_ = spring(yaw_, gazeYaw, rate, dt);
    pitch_ = spring(pitch_, gazePitch, rate, dt);
    return c;
  }

 private:
  bool active_ = false;
  Phase phase_ = Phase::Off;
  float clock_ = 0, phaseClock_ = 0, brake_ = 0, throttle_ = 0, yaw_ = 0, pitch_ = 0;
  float pedal_ = 0, decel_ = 0, lastSpeed_ = 0;
  void enter(Phase next) {
    phase_ = next;
    phaseClock_ = 0;
    if (next == Phase::Stopping) {
      pedal_ = .08f;
      decel_ = 0;
    }
    if (next == Phase::Away)
      throttle_ = 0;
  }
  static float slew(float from, float to, float rate, float dt) {
    return from + std::clamp(to - from, -rate * dt, rate * dt);
  }
  // Bounded look towards a public turning, weighted by distance; zero away from it.
  static float cue(const Pose &p, float cx, float cz, float lx, float lz, float radius, float limit) {
    float dx = p.p.x - cx, dz = p.p.z - cz;
    float weight = std::exp(-2.f * (dx * dx + dz * dz) / (radius * radius));
    float bearing = std::atan2(lx - p.p.x, -(lz - p.p.z));
    float relative = std::remainder(bearing - p.yaw, 2 * pi);
    return weight * std::clamp(relative, -limit, limit);
  }
};
} // namespace pearl::tour
