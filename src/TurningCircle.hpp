#pragma once
// Ras Saihan turning circle: the surfaced round head of the causeway at the eastern tip of Isola Dana.
// One landmark, not a generator: OSM way 151514601 (stored reversed, so it starts at the end) and its
// highway=turning_circle node 1643270449 at (3266.99, -416.84). Ring sizes from the Qatar Centre for GIS
// still roundend.jpg (docs/TurningCircle.md). Portable C++20, header only, depends on Pearl.hpp.
// Private to the road layer; Motion may include it for an onRoadXZ widening (contains), the road layer
// gates everything on matches(map) so unrelated maps are untouched.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace pearl::turning {

constexpr int64_t kWay = 151514601, kNode = 1643270449;
constexpr float kNodeX = 3266.99f, kNodeZ = -416.84f;   // OSM end of the drive (way vertex 0, the turning_circle node)
constexpr float kPrevX = 3223.95f, kPrevZ = -354.24f;   // way vertex 1: the straight approach line
constexpr float kFitX = 3264.75f, kFitZ = -413.55f;     // centre of the co-centred rings fitted on roundend.jpg
constexpr float kR = 19.3f;        // asphalt pad radius (kerb face)
constexpr float kHalf = 3.1f;      // approach carriageway half width (pearl:width 6.2)
constexpr float kFillet = 10.f;    // tangent entry flare radius at the kerb face
// Offsets outward from the kerb face on the round head (CGIS rings: pale 20.25 and 22.85 m, planted 24.5-26.8 m).
constexpr float kKerbW = 0.24f, kInner = 1.4f, kPavers = 3.2f, kPath = 3.9f, kPlant = 7.5f;
constexpr float kGuard = 0.06f;    // map match tolerance for the two way vertices and the node (m)

struct Axis { float cx, cz, tx, tz, rx, rz; };
// Centre projected onto the approach line (moves the CGIS fit by 2 cm) so the head is symmetric about the driven line.
// t: direction of travel towards the end node, r: right of travel (contract right(yaw)).
inline Axis axis() {
  float dx = kNodeX - kPrevX, dz = kNodeZ - kPrevZ, l = std::hypot(dx, dz); float tx = dx / l, tz = dz / l;
  float s = (kFitX - kPrevX) * tx + (kFitZ - kPrevZ) * tz;
  return {kPrevX + tx * s, kPrevZ + tz * s, tx, tz, -tz, tx};
}
inline void local(float x, float z, float& a, float& l) {
  Axis A = axis(); float dx = x - A.cx, dz = z - A.cz; a = dx * A.tx + dz * A.tz; l = dx * A.rx + dz * A.rz;
}
// Along-axis position of the flare tangent points: the cross-section where the plain carriageway hands over.
inline float aTangent() { return -std::sqrt((kR + kFillet) * (kR + kFillet) - (kHalf + kFillet) * (kHalf + kFillet)); }
// Along-axis position of the OSM end node (about 4 m past the centre).
inline float aNode() { float a, l; local(kNodeX, kNodeZ, a, l); return a; }

// Head pad grown outward by g metres (offset curve of the kerb face), from the tangent cross-section on.
inline bool within(float x, float z, float g) {
  float a, l; local(x, z, a, l); l = std::fabs(l);
  float R = kR + g; if (a * a + l * l <= R * R) return true;
  float aT = aTangent(); if (a < aT) return false;
  float rf = kFillet - g;
  if (rf <= 0) return l <= kHalf + g && a <= 0;
  float a2 = aT * (kR + g) / (kR + kFillet);  // flare meets the circle
  if (a > a2) return false;
  float da = a - aT; if (da > rf) return false;
  return l <= kHalf + kFillet - std::sqrt(rf * rf - da * da);
}
// True only on the widened asphalt of the head, flares included (kerb face, no kerb or footway). Map-free; callers
// must hold matches(map) or the road layer's own guard before trusting it on another map.
inline bool contains(float x, float z) { return within(x, z, 0.f); }

// Operative guard: the real Ras Saihan end is present with the expected end, approach line and turning circle node.
inline bool matches(const MapData& m) {
  bool way = false, node = false;
  for (const Way& w : m.ways) {
    if (w.id == kWay && w.pts.size() >= 2 && w.get("pearl") == "road" &&
        std::hypot(w.pts[0].x - kNodeX, w.pts[0].z - kNodeZ) < kGuard && std::hypot(w.pts[1].x - kPrevX, w.pts[1].z - kPrevZ) < kGuard)
      way = true;
    if (w.get("highway") == "turning_circle" && w.pts.size() == 1 && std::hypot(w.pts[0].x - kNodeX, w.pts[0].z - kNodeZ) < kGuard) node = true;
  }
  return way && node;
}
}  // namespace pearl::turning
