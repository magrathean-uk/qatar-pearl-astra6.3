#pragma once
// Short crossing release (docs/ShortCrossing.md). Pure planar geometry, no
// engine types, so the rule can be checked on its own. Boxes are oriented
// rectangles in the x,z plane: centre, unit forward, half length and width.
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace pearl::shortcrossing {

struct Box { float x = 0, z = 0, fx = 0, fz = -1, hl = 0, hw = 0; };

// Separating-axis gap between two boxes: the largest separation along the
// four edge normals, a lower bound on their distance. Positive means apart
// by at least that much; zero or negative means touching or overlapping.
inline float gap(const Box& a, const Box& b) {
  const float dx = b.x - a.x, dz = b.z - a.z;
  const float ax[4][2] = {{a.fx, a.fz}, {-a.fz, a.fx}, {b.fx, b.fz}, {-b.fz, b.fx}};
  float best = -1e9f;
  for (const auto& n : ax) {
    auto span = [&](const Box& q) {
      return q.hl * std::fabs(q.fx * n[0] + q.fz * n[1]) + q.hw * std::fabs(-q.fz * n[0] + q.fx * n[1]);
    };
    best = std::max(best, std::fabs(dx * n[0] + dz * n[1]) - span(a) - span(b));
  }
  return best;
}

// Headings within 30 degrees of square.
inline bool crossing(const Box& a, const Box& b) { return std::fabs(a.fx * b.fx + a.fz * b.fz) < 0.5f; }

// The car lies wholly to one side of the driver's flank, with its nose
// pointing away from that flank: a tail standing beside the driver.
inline bool tailBeside(const Box& driver, const Box& car) {
  const float rx = -driver.fz, rz = driver.fx;  // driver's right
  int side = 0;
  for (float sl : {-1.0f, 1.0f})
    for (float sw : {-1.0f, 1.0f}) {
      const float cx = car.x + car.fx * car.hl * sl - car.fz * car.hw * sw;
      const float cz = car.z + car.fz * car.hl * sl + car.fx * car.hw * sw;
      const float lat = (cx - driver.x) * rx + (cz - driver.z) * rz;
      const int s = lat > driver.hw ? 1 : lat < -driver.hw ? -1 : 0;
      if (!s || (side && s != side)) return false;
      side = s;
    }
  return float(side) * (car.fx * rx + car.fz * rz) > 0;
}

// The driver's predicted footprints (sweep[0] at the present pose) start more
// than floor apart from the standing car and never close on it by more than
// slack (the settling of a predicted heading), nor come within floor. Each
// interval between footprints is checked at sub intermediate poses as well.
inline bool departs(const Box* sweep, std::size_t n, const Box& car, float floor = 0.2f, float slack = 0.01f, int sub = 4) {
  if (n == 0) return false;
  const float now = gap(sweep[0], car);
  if (!(now > floor)) return false;
  const float need = std::max(floor, now - slack);
  for (std::size_t i = 1; i < n; ++i) {
    const Box& a = sweep[i - 1];
    const Box& b = sweep[i];
    for (int k = 1; k <= sub; ++k) {
      const float t = float(k) / float(sub);
      Box m = a;
      m.x = a.x + (b.x - a.x) * t;
      m.z = a.z + (b.z - a.z) * t;
      const float fx = a.fx + (b.fx - a.fx) * t, fz = a.fz + (b.fz - a.fz) * t, l = std::hypot(fx, fz);
      if (l < 1e-6f) return false;
      m.fx = fx / l; m.fz = fz / l;
      if (gap(m, car) < need) return false;
    }
  }
  return true;
}

}  // namespace pearl::shortcrossing
