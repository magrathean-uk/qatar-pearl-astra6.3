#pragma once
// What the game remembers between launches from Finder or into a window, and the
// size at which it draws the live view (docs/controls.md). App.mm keeps the values
// in the user defaults. Captures and the benchmark read none of this.
// Portable, header only.
#include "CameraTrack.hpp"
#include "CaptureOptions.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <span>
namespace pearl::appsettings {
inline constexpr int cameras[]{0, 1, 2};             // cockpit, chase, bonnet
inline constexpr int lights[]{0, 1, 2, 3};           // the L cycle, src/CameraTrack.hpp
inline constexpr int rates[]{60, 30};                // frames a second
inline constexpr int angles[]{50, 45, 55, 60};       // vertical field of view, degrees
inline constexpr int heights[]{1440, 1080, 0};       // pixels of a 16:9 picture, 0 for every pixel of the display
inline constexpr int switches[]{0, 1};
static_assert(std::size(lights) == film::sunPresets);
// The first value of each list is the default.
struct Settings {
  int camera = cameras[0], light = lights[0], night = 0, haze = 0, blueSky = 0, muted = 0;
  int rate = rates[0], angle = angles[0], height = heights[0];
};
struct Field {
  const char *name; // as stored
  int Settings::*value;
  std::span<const int> allowed;
};
inline constexpr Field fields[]{
    {"camera", &Settings::camera, cameras},  {"light", &Settings::light, lights},
    {"night", &Settings::night, switches},   {"haze", &Settings::haze, switches},
    {"blueSky", &Settings::blueSky, switches}, {"muted", &Settings::muted, switches},
    {"frameRate", &Settings::rate, rates},   {"fieldOfView", &Settings::angle, angles},
    {"renderHeight", &Settings::height, heights},
};
// A stored value from an older or newer version, or an edited one, may mean nothing here.
inline bool allowed(const Field &f, int value) {
  return std::find(f.allowed.begin(), f.allowed.end(), value) != f.allowed.end();
}
// Puts the stored values into the options of a launch and returns what it starts
// with. An option always wins. One about the view (--camera, --eye, --look, --vfov)
// or the light (--sun, --night, --haze, --blue-sky) describes all of it, so that the
// same command shows the same picture on every Mac.
inline Settings apply(Settings s, capture::Options &o) {
  if (!o.lens) {
    o.camera = s.camera;
    o.vfov = float(s.angle);
  } else
    s.camera = o.camera;
  if (o.night || o.haze || o.blueSky || o.sunSet) {
    s.light = 0;
    s.night = o.night;
    s.haze = o.haze;
    s.blueSky = o.blueSky;
  } else {
    o.night = s.night;
    o.haze = s.haze;
    o.blueSky = s.blueSky;
  }
  if (o.rateGiven)
    s.rate = o.liveFps;
  else
    o.liveFps = s.rate;
  return s;
}
struct Pixels {
  int width = 0, height = 0;
};
// The live view is drawn with at most the pixels of a 16:9 picture of this height and
// is scaled up to the window. The shape of the window stays.
inline Pixels drawn(double width, double height, int limit) {
  const double most = limit * (limit * 16.0 / 9), all = width * height;
  const double scale = limit > 0 && all > most ? std::sqrt(most / all) : 1;
  auto whole = [&](double v) { return std::max(1, int(std::floor(v * scale + 1e-6))); };
  return {whole(width), whole(height)};
}
} // namespace pearl::appsettings
