#pragma once
// One S or Down reverse drive (src/ReverseInput.hpp, docs/controls.md), shared
// by the Linux replay on Motion (ReverseInputTest.cpp) and the real App driven
// by Cocoa key events (native-driverinput.mm). Ticks are 120 Hz physics steps.
// D provides key(code, down), step(), pose(), controls(), gear(), held() (the
// parked start hold), restart() (Shift-Delete) and blur() (focus lost and regained).
#include "Pearl.hpp"
#include <cmath>
#include <cstdio>
namespace pearl::reversecheck {
enum Code : unsigned short { W = 13, S = 1, R = 15, Space = 49, Down = 125 };
template <class D, class Check> void run(D &d, Check check) {
  auto speed = [&] { return d.pose().speed; };
  auto along = [&](const Pose &a) { return dot(d.pose().p - a.p, forward(a.yaw)); };
  auto ticks = [&](int n) { for (int i = 0; i < n; ++i) d.step(); };
  auto rest = [&](const char *label) { // wait for a full stop, then no creep either way
    for (int i = 0; i < 480 && speed() != 0; ++i) d.step();
    const Pose a = d.pose();
    ticks(240);
    check(a.speed == 0 && speed() == 0 && std::fabs(along(a)) < .01f, label);
  };
  auto backs = [&](const Pose &from, int n, const char *label) { // measured backwards travel
    ticks(n);
    std::fprintf(stderr, "%s: speed=%.3f m/s along=%.3f m gear=%d\n", label, speed(), along(from), d.gear());
    check(speed() < -.5f && along(from) < -.1f && d.gear() == -1, label);
  };

  // R or B tapped at forward speed: the gearbox refuses reverse, so the car
  // coasts in a forward gear with no hold, no handbrake and no brake.
  d.restart();
  d.key(W, true);
  ticks(145);
  d.key(W, false);
  ticks(95);
  check(speed() > 7, "moving approach for the R tap");
  d.key(R, true);
  ticks(6);
  d.key(R, false);
  bool coast = true;
  float was = speed();
  for (int i = 0; i < 120; ++i) {
    d.step();
    coast = coast && d.gear() >= 1 && !d.held() && !d.controls().handbrake && !d.controls().brake &&
            !d.controls().reverse && speed() > 5;
  }
  std::fprintf(stderr, "R tap at %.2f m/s: coasting at %.2f m/s gear=%d\n", was, speed(), d.gear());
  check(coast, "R tapped at speed coasts on in a forward gear, no handbrake");
  d.key(Space, true);
  for (int i = 0; i < 600 && speed() != 0; ++i) d.step();
  d.key(Space, false);
  d.step();
  check(std::fabs(speed()) < .05f && d.gear() >= 1 && !d.held(), "handbrake stop after the R tap, no park latch");
  // A single-tick R at rest is an accepted reverse: releasing it parks.
  d.key(R, true);
  d.step();
  check(d.gear() == -1, "R at rest engages reverse");
  d.key(R, false);
  d.step();
  check(d.held(), "R released after reverse engaged parks");

  d.restart();
  d.step();
  check(d.held() && speed() == 0 && !d.controls().reverse, "Shift-Delete parks with the start hold");
  // Fresh launch: S alone backs up at once and releases the start hold.
  Pose a = d.pose();
  d.key(S, true);
  d.step();
  check(d.controls().reverse && d.controls().throttle == 1 && !d.controls().brake && !d.held(),
        "S alone at rest selects reverse at once");
  backs(a, 59, "S alone backs up from the parked start");
  d.key(S, false);
  d.step();
  check(d.held() && !d.controls().throttle && !d.controls().reverse && !d.controls().brake,
        "releasing S after reversing parks without brake lamps");
  rest("parked after S, no creep");
  // Down alone, the same way.
  a = d.pose();
  d.key(Down, true);
  backs(a, 60, "Down alone backs up from rest");
  d.key(Down, false);
  rest("parked after Down, no creep");

  // From speed, one held S brakes to a complete stop, pauses, then backs up.
  d.key(W, true);
  ticks(150);
  check(speed() > 3, "W drives forwards from the parked hold");
  d.key(W, false);
  d.key(S, true);
  bool braking = true;
  int n = 0;
  for (; n < 600 && speed() != 0; ++n) {
    d.step();
    braking = braking && d.controls().brake == 1 && !d.controls().throttle && !d.controls().reverse;
  }
  const Pose stop = d.pose();
  int pause = 0;
  for (; pause < 240 && !d.controls().reverse; ++pause) {
    braking = braking && speed() == 0 && (d.controls().brake == 1 || d.controls().reverse);
    d.step();
  }
  std::fprintf(stderr, "S held from speed: stop after %d ticks, reverse after %d more\n", n, pause);
  check(braking && stop.speed == 0, "held S brakes normally to a complete stop with lamps");
  check(pause >= 102 && pause <= 120, "stationary pause of 0.85 to 1 s before reverse");
  backs(stop, 60, "held S then backs up");

  // W while rolling backwards brakes to a complete stop before driving forwards.
  d.key(S, false);
  d.key(W, true);
  bool held = true;
  for (n = 0; n < 480 && speed() < 0; ++n) {
    d.step();
    held = held && (speed() > -.05f || (d.controls().brake == 1 && !d.controls().throttle && !d.controls().reverse));
  }
  ticks(60);
  check(held && speed() > .5f && d.gear() >= 1, "W stops the reverse, then drives forwards");
  d.key(W, false);

  // Both pedals, or the handbrake with S, never select reverse.
  d.key(Space, true);
  ticks(180);
  check(speed() == 0, "handbrake stops");
  d.key(S, true);
  bool forwardOnly = true;
  for (int i = 0; i < 120; ++i) {
    d.step();
    forwardOnly = forwardOnly && !d.controls().reverse && d.gear() != -1 && speed() >= 0;
  }
  check(forwardOnly && d.controls().handbrake, "S with the handbrake never reverses");
  d.key(Space, false);
  d.key(W, true);
  forwardOnly = true;
  for (int i = 0; i < 120; ++i) {
    d.step();
    forwardOnly = forwardOnly && !d.controls().reverse && d.gear() != -1 && speed() >= 0;
  }
  check(forwardOnly && d.controls().throttle == 1 && d.controls().brake == 1, "both pedals never reverse");
  d.key(W, false);
  d.key(S, false);

  // Brake to a stop, let go, press again: backs up straight away.
  d.key(W, true);
  ticks(120);
  d.key(W, false);
  d.key(S, true);
  for (n = 0; n < 600 && speed() != 0; ++n) d.step();
  ticks(30);
  d.key(S, false);
  ticks(10);
  a = d.pose();
  d.key(S, true);
  d.step();
  check(d.controls().reverse && d.controls().throttle == 1, "S again after a released brake reverses at once");
  backs(a, 59, "S again after a released brake backs up");
  d.key(S, false);
  rest("parked after the second S");

  // R alone selects reverse and creeps back; R + W stays the explicit reverse.
  a = d.pose();
  d.key(R, true);
  d.step();
  check(d.controls().reverse && !d.controls().throttle && !d.held(), "R alone releases the hold in reverse");
  ticks(119);
  check(speed() < 0 && along(a) < -.05f && d.gear() == -1, "R alone creeps backwards");
  d.key(W, true);
  ticks(60);
  check(d.controls().reverse && d.controls().throttle == 1 && speed() < -1, "R + W reverses");
  d.key(W, false);
  d.key(R, false);
  rest("parked after R");

  // Focus loss mid-reverse forgets the key and parks; a fresh S reverses again.
  // Move forwards first to keep clear of the kerb behind.
  d.key(W, true);
  ticks(150);
  d.key(W, false);
  d.key(Space, true);
  ticks(240);
  d.key(Space, false);
  d.key(S, true);
  ticks(30);
  d.blur();
  d.step();
  check(!d.controls().reverse && !d.controls().throttle && d.held(), "focus loss parks a reversing car");
  rest("parked after focus loss");
  d.key(S, true);
  backs(d.pose(), 60, "fresh S after focus loss backs up");
  d.key(S, false);
  rest("parked after refocus");

  // Shift-Delete during reverse: parked start, no stale reverse.
  d.key(S, true);
  ticks(30);
  d.key(S, false);
  d.restart();
  ticks(120);
  check(d.held() && speed() == 0 && !d.controls().reverse && !d.controls().throttle, "Shift-Delete clears reverse");
  a = d.pose();
  d.key(Down, true);
  backs(a, 60, "Down after Shift-Delete backs up");
  d.key(Down, false);
  rest("parked at the end");
}
} // namespace pearl::reversecheck
