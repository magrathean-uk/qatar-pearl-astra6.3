#pragma once
// Video 03, local vertical datum and cross-sections. See docs/AbrajRoad.md.
// Kept independent of the mesh builder so traffic, signs and planting can sample the same bed.
#include "Pearl.hpp"
#include "GewanSplitter.hpp"
#include <algorithm>

namespace pearl::abraj {
inline constexpr int64_t causeway = 563391868, split = 1034236597, inbound = 151542340,
    outbound = 151542341, eastTrench = 151542337, westTrench = 162348035,
    slipStart = 479801255, slip = 133985043, booths = 618291767,
    safliya = 615999327, street100 = 618658242, approach = 1275262357;

inline bool onBed(int64_t id) {
  return id == safliya || id == slip || id == street100 || id == inbound || id == outbound ||
         id == eastTrench || id == westTrench || id == 617706986;
}
inline bool onForecourt(int64_t id) {
  return id == 489870253 || id == 1034252696 || id == 1051187101;
}
inline bool isMergePair(int64_t a, int64_t b) {
  return (a == slip && b == safliya) || (a == safliya && b == slip);
}

// Height and derivative in metres per east metre. The smoothed survey track is
// tied to the two level approaches. Absolute COLMAP y has an arbitrary origin.
struct Station { float x, h, slope; };
inline constexpr Station profile[] = {
    {-2090, 0, 0}, {-2027, .16f, .0046f}, {-1981.9f, .45f, .0097f},
    {-1939, .94f, .0121f}, {-1884, 1.61f, .0120f}, {-1850, 1.96f, .0080f},
    {-1783, 2.22f, 0}, {-1717, 1.93f, -.0081f}, {-1680, 1.55f, -.0123f},
    {-1648, 1.10f, -.0156f}, {-1596, .29f, -.0140f}, {-1551, 0, 0}
};
inline float interpolate(float h0, float h1, float m0, float m1, float t) {
  float u = 1 - t;
  return h0 + (h1 - h0) * t*t*(3 - 2*t) + t*u*(m0*u - m1*t);
}
inline float bed(float x) {
  if (x <= profile[0].x) return 0;
  Station a = profile[0];
  for (const auto& b : profile) {
    if (x <= b.x) {
      float dx = b.x - a.x;
      return interpolate(a.h, b.h, a.slope * dx, b.slope * dx, (x - a.x) / dx);
    }
    a = b;
  }
  return 0;
}
// The short side turn has two exits and a shared forecourt. Carry its elevation
// round the loop and return to grade before both links to Hayr Al Raeyya.
inline float forecourt(float x) {
  float t = std::clamp((x + 1674.78f) / 54.07f, 0.f, 1.f);
  return bed(-1674.78f) * (1 - t*t*(3 - 2*t));
}
inline float eastAt(const Way& w, float s) {
  for (size_t i = 1; i < w.pts.size(); ++i) {
    Vec3 a = w.pts[i-1], b = w.pts[i];
    float len = std::hypot(b.x-a.x, b.z-a.z);
    if (s <= len) return a.x + (b.x-a.x) * std::clamp(s / std::max(len, .0001f), 0.f, 1.f);
    s -= len;
  }
  return w.pts.empty() ? 0 : w.pts.back().x;
}

// Eastbound carriageways only. Sample a longitudinal line at a common world
// east coordinate, offset in metres perpendicular to the mapped tangent.
inline Vec3 lineAt(const Way& w, float x, float offset) {
  for (size_t i = 1; i < w.pts.size(); ++i) {
    Vec3 a = w.pts[i-1], b = w.pts[i];
    if (x > b.x && i+1 < w.pts.size()) continue;
    const Vec3 d = unit(b-a);
    if (d.x < .01f) continue;
    const float z = a.z + ((x-a.x)*d.z + offset)/d.x;
    return {x, bed(x + d.z * offset), z};
  }
  return {};
}

// The existing shoulder opens into a separate seaward slip. At the island
// nose the through kerb resumes at four metres. See docs/GewanFork.md.
inline float flare(float x) {
  float early = 2.2f * splitter::smooth((x+2108.f)/95.f);
  return early + (8.05f-early)*splitter::smooth((x+2044.f)/45.f);
}
// Normal distance from the mapped line to the seaward kerb, metres.
inline float seawardEdge(int64_t id, float x) {
  if (id == safliya && x < splitter::blue.x-.75f) return 4.f + flare(x);
  if (id == safliya && x < -1923) return 4.f;
  if (id == street100 || id == safliya) return 4.f + 1.4f*std::clamp((x+1923.f)/31.f,0.f,1.f);
  return 0;
}

// The dark strip right of the two through lanes continues as the third
// approach lane. Unlike the through lanes it has a studded seam.
inline constexpr float lane = 3.30f, setback = .45f, streetHalf = 1.5f * lane + setback;

// Street-facing edge of the planted median. A positive distance goes into
// the planting, away from the traffic. Interpolate across the merge fillet.
inline Vec3 medianEdge(const Way& slipWay, const Way& streetWay, float x, float distance = 0) {
  auto before = [&](float east) { return lineAt(slipWay,east,-2.f-distance); };
  auto after = [&](float east) { return lineAt(streetWay,east,-streetHalf-distance); };
  if (x < -1923) return before(x);
  if (x > -1892) return after(x);
  float t = (x+1923)/31;
  return before(-1923)*(1-t) + after(-1892)*t;
}
inline float pavedWidth(int64_t id, float running) {
  switch (id) {
    case street100: return 2 * streetHalf;
    case booths: case safliya: return running + 1.4f;
    case slipStart: case slip: return running + .6f;
    case causeway: case split: case inbound: case eastTrench: case approach: return running + 2 * setback;
    default: return running;
  }
}
} // namespace pearl::abraj
